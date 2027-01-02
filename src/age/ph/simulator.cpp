#include "ph/simulator.h"
#include <math.h>
#include "core/new.h"
#include "data/timemgr.h"
#include "mcbanger/levelsimple.h"
#include "ph/boundforcefield.h"
#include "ph/contactmgr.h"
#include "ph/impact.h"
#include "ph/sleep.h"
#include "vector/mathutil.h"
#include "ph/phmath.h"
#include <float.h>
#include "vector/geometry.h"
#include "vector/matrix44.h"
#include "vector/sumorder.h"
#include "vector/wide.h"


enum { MaxBrokenColliders = 10 };
static const float MaxBreakTurn = 5.0f;                  // 0x0065209C, our name

phSimulator *PHSIM;                                      // 0x006C8EEC

static int NumBrokenColliders;                           // 0x006C8EC0, what the last instance broke into
static phCollider *BrokenColliders[MaxBrokenColliders];  // 0x006C8EC4
extern phInst *BreakInsts[];                             // 0x006C9038, what an instance breaks into, for the level
extern phCollider *BreakColliders[];                     // 0x006C9060

// 0x00580A30
phSimulator::phSimulator()
{
	ContactMgr = NEW phContactMgr;
	phContact::DisableContacts();
	NumSamples = 1;
	SampleSeconds = 0.0f;
	MaxSpeed = 2.5f;
	Unknown24 = 0;
	Collisions = 0;
}

// 0x00580A90
void phSimulator::Init(mcLevelSimple *level)
{
	Level = level;
	UsesSleep = true;
	Unknown24 = NEW int[MaxCollisions];
	Unknown20 = 0;
	Collisions = NEW int[MaxCollisions];
	NumCollisions = 0;
}

// 0x00580AF0
void phSimulator::Reset()
{
	SampleSeconds = 0.0f;
	ContactMgr->Reset();
	NumCollisions = 0;
	Unknown20 = 0;
}

// 0x00580B20
bool phSimulator::AddCollision(int levelIndex)
{
	if (NumCollisions < MaxCollisions && Level->States[levelIndex] == phLevel::STATE_STATIC) {
		Collisions[NumCollisions] = Level->Indices[levelIndex];
		NumCollisions++;
		return true;
	}
	return false;
}

// 0x00580B60
bool phSimulator::MoveActive()
{
	Level->StartUpdate();
	NumActive = Level->NumActive;
	if (SampleSeconds > 0.0f) {
		float seconds = datTimeManager::GetSeconds();
		float invSeconds = datTimeManager::GetInvSeconds();
		int index;
		if (phContact::AreContactsEnabled()) {
			datTimeManager::SetSeconds(SampleSeconds);
			if (phContact::NumStepSamples > 1) {
				float oversampleSeconds = ContactMgr->GetCMSeconds();
				for (int i = phContact::NumStepSamples - 1; i > 0; i--) {
					for (index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
						phCollider *collider = Level->GetActiveCollider(index);
						if (!collider->Sleep || collider->Sleep->IsAwake()) {
							phInertialCS *ics = collider->InertialCS;
							if (ics && ics->HasContacts)
								collider->UpdateOversample(oversampleSeconds);
						}
					}
					oversampleSeconds *= phContact::GetSampleRatio();
					ContactMgr->SetCMOversampleTime(oversampleSeconds);
					ContactMgr->CalcNextOverSamples();
				}
			}
		}

		if (UsesSleep) {
			for (index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
				phSleep *sleep = Level->GetActiveCollider(index)->Sleep;
				if (sleep) {
					sleep->Update();
					if (sleep->IsReady() && !sleep->IsTestedAsleep())
						Level->DeactivateActive(index);
				}
			}
		}

		for (index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
			phCollider *collider = Level->GetActiveCollider(index);
			if (!collider->Sleep || collider->Sleep->IsAwake()) {
				collider->Update();
				collider->ComputeMaxMove();
				collider->ApplyGravity();
			}
		}

		if (phContact::AreContactsEnabled()) {
			ContactMgr->Update();
			datTimeManager::SetSeconds(seconds, invSeconds);
		}
		return false;
	}
	return true;
}

// 0x00580D40
void phSimulator::SolveOneContact(phImpact *impact, int index, float share, bool useContacts)
{
	Vector3 velocityA, velocityB;
	impact->GetVelocities(index, velocityA, velocityB);
	Vector3 velocity;
	velocity.Subtract(velocityA, velocityB);
	phImpactContact &contact = impact->Contacts[index];
	Matrix34 matrixA, matrixB;
	if (impact->ColliderA)
		impact->ColliderA->GetInvMassMatrix(contact, matrixA, true);
	else
		matrixA.Zero();
	if (impact->ColliderB)
		impact->ColliderB->GetInvMassMatrix(contact, matrixB, false);
	else
		matrixB.Zero();

	float speed = velocity.Dot(contact.Normal);
	if (speed >= -0.0001f) {
		contact.Impulse.Zero();
	} else {
		Matrix34 matrix;
		matrix.Add3x3(matrixA, matrixB);
		contact.Impulse = matrix.SolveSVD(-velocity);
		impact->LimitImpulse(index, matrix, velocity, speed, share, MaxSpeed);
	}
	impact->ComputePushes(contact, matrixA, matrixB);
	contact.Impulse.Scale(share);
	contact.IsForce = false;
	if (phContact::AreContactsEnabled() && (impact->ColliderA || impact->ColliderB) && useContacts) {
		Vector3 contactVelocityA, contactVelocityB;
		impact->GetVelocities(index, contactVelocityA, contactVelocityB);
		ContactMgr->CalcImpact(impact, index, contactVelocityA, contactVelocityB);
	}
}

// 0x00581010
bool phSimulator::BreakInst(phImpact *impact, phInstBreakable *inst)
{
	phBreakResult result;
	if (inst->Break(impact, Level, result)) {
		int i, index;
		switch (result.Type) {
		case phBreakResult::SELF:
			index = Level->Indices[inst->LevelIndex];
			BrokenColliders[0] = Level->ActivateStatic(index);
			if (!BrokenColliders[0]) {
				NumBrokenColliders = 0;
				return false;
			}
			NumBrokenColliders = 1;
			break;
		case phBreakResult::LOCAL_PARTS:
			for (i = 0; i < NumBrokenColliders; i++)
				BreakInsts[i]->Matrix.Dot(inst->Matrix);
			[[fallthrough]];
		case phBreakResult::PARTS:
			Level->DisableStatic(Level->Indices[inst->StartLevelIndex]);
			NumBrokenColliders = result.Count < MaxBrokenColliders ? result.Count : MaxBrokenColliders;
			for (i = 0; i < NumBrokenColliders; i++)
				BrokenColliders[i] = Level->GetCollider(Level->AddActiveObject(BreakInsts[i], false));
			break;
		case phBreakResult::COLLIDER:
			Level->DisableStatic(Level->Indices[inst->StartLevelIndex]);
			NumBrokenColliders = result.Count < MaxBrokenColliders ? result.Count : MaxBrokenColliders;
			for (i = 0; i < NumBrokenColliders; i++)
				BrokenColliders[i] = BreakColliders[i];
			break;
		case phBreakResult::GONE:
			Level->DisableStatic(Level->Indices[inst->StartLevelIndex]);
			NumBrokenColliders = 0;
			break;
		default:
			NumBrokenColliders = 0;
			return false;
		}
		if (phContact::AreContactsEnabled())
			ContactMgr->RemoveContacts(0, inst);
		return true;
	}
	NumBrokenColliders = 0;
	return false;
}

// 0x005811C0
void phSimulator::PushPieces(phInst *inst, const Vector3 &impulse, const Vector3 &position)
{
	if (NumBrokenColliders > 0) {
		phArchetype *archetype = inst->GetArchetype();
		phInertialCS ics;
		ics.SetMatrix(BrokenColliders[0]->InertialCS->GetMatrix());
		ics.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		phCollider collider;
		collider.Init(inst, &ics, 0);
		// How the whole object would move.
		Vector3 velocity(impulse);
		velocity.Scale(archetype->GetInvMass());
		Vector3 turn(position);
		turn.Subtract(ics.Matrix.d);
		turn.Cross(impulse);
		Matrix34 transposed(inst->Matrix);
		Matrix34 scaled;
		scaled.a.Scale(transposed.a, archetype->GetInvAngInertia().x);
		scaled.b.Scale(transposed.b, archetype->GetInvAngInertia().y);
		scaled.c.Scale(transposed.c, archetype->GetInvAngInertia().z);
		transposed.Transpose();
		Matrix34 inverse;
		inverse.Dot3x3(transposed, scaled);
		inverse.Transform3x3(turn);
		for (int i = 0; i < NumBrokenColliders; i++) {
			Vector3 push(collider.InertialCS->Matrix.d);
			push.Subtract(BrokenColliders[i]->InertialCS->Matrix.d);
			push.Cross(turn);
			push.Add(velocity);
			push.Scale(BrokenColliders[i]->InertialCS->GetMass());
			BrokenColliders[i]->AddImpulse(push);
			Matrix34 inertia;
			BrokenColliders[i]->InertialCS->GetInertiaMatrix(inertia);
			inertia.Transform3x3(turn, push);
			BrokenColliders[i]->AddAngImpulse(push);
		}
	}
}

// 0x005816C0
void phSimulator::MakeActive(phInst *inst, phInertialCS *inertialCS, phCollider *collider, phImpact *impact)
{
	inertialCS->SetMatrix(inst->Matrix);
	phArchetype *archetype = inst->Archetype;
	inertialCS->Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
	collider->Init(inst, inertialCS, 0);
	impact->ReplaceInst(collider, inst);
	Vector3 velocity;
	inst->GetLocalVelocity(inst->Matrix.d, velocity);
	inertialCS->SetVelocity(velocity);
}

// 0x00581790
bool phSimulator::FindSlideDirections(phImpact *impact)
{
	float total = 0.0f;
	int count = impact->NumContacts;
	for (int i = 0; i < count; i++) {
		phImpactContact &contact = impact->Contacts[i];
		float normal = contact.Impulse.Dot(contact.Normal);
		const Vector3 &n = contact.Normal;
		Vector3 slide(contact.Impulse.x - n.x * normal, contact.Impulse.y - n.y * normal, contact.Impulse.z - n.z * normal);
		float mag = slide.Mag2();
		mag = mag > 1e-6f ? sqrtf(mag) : 0.0f;
		total += mag - fabsf(normal) * contact.Friction;
		if (mag > 1e-12f)
			contact.PushA.AddScaled(contact.Normal, slide, contact.Friction / mag);
		else
			contact.PushA.Set(contact.Normal);
	}
	return total > 0.0f;
}


bool FindBalancedFactors(const float *values, float sum, int count, float *factors, const Vector3 *vectors, Vector3 *total);

bool DistributeForces(const float *xs, float totalX, const float *ys, float totalY, int count, float *forces, float tolerance,
	const float *limits);

// 0x005818A0
bool phSimulator::SolveSliding(phImpact *impact)
{
	int count = impact->NumContacts;
	int i, j;
	if (count == 3) {
		Matrix34 gradient;
		Vector3 speeds;
		for (i = 0; i < 3; i++) {
			Vector3 velocityA, velocity;
			impact->GetVelocities(i, velocityA, velocity);
			velocity.Subtract(velocityA);
			speeds[i] = (impact->Contacts[i].Normal.x * velocity.x + impact->Contacts[i].Normal.z * velocity.z) + impact->Contacts[i].Normal.y * velocity.y;
			Vector3 &row = (&gradient.a)[i];
			for (j = 0; j < 3; j++) {
				Matrix34 matrix;
				Vector3 change;
				impact->GetInvMassMatrix(j, matrix, i);
				Transform3x3InOrder<132, 132, 132>(change, impact->Contacts[j].PushA, matrix);
				row[j] = ((impact->Contacts[i].Normal.x * change.x + impact->Contacts[i].Normal.z * change.z) + impact->Contacts[i].Normal.y * change.y);
			}
		}
		Vector3 sizes(gradient.SolveSVD(speeds));
		if (sizes.x >= 0.0f && sizes.y >= 0.0f && sizes.z >= 0.0f) {
			impact->Contacts[0].Impulse.Scale(impact->Contacts[0].PushA, sizes.x);
			impact->Contacts[1].Impulse.Scale(impact->Contacts[1].PushA, sizes.y);
			impact->Contacts[2].Impulse.Scale(impact->Contacts[2].PushA, sizes.z);
			return true;
		}
		impact->RemoveContact(MinIndex(sizes.x, sizes.y, sizes.z));
		return false;
	}

	Vector3 normal;
	impact->GetNormal(normal, 0, true);
	bool isFlat = true;
	for (i = 0; i < count; i++) {
		if (normal.DotProduct(impact->Contacts[i].Normal) < 0.96f)
			isFlat = false;
	}
	if (isFlat) {
		// All forces have almost the same direction: their sum and their moments around two axes in the plane are known.
		phCollider *collider = impact->ColliderA;
		if (!collider)
			collider = impact->ColliderB;
		Vector3 center;
		center.Set(collider->Matrix->d);
		Vector3 flattest(ORIGIN);
		int flattestIndex = -1;
		float leastRatio = 2.0f;
		Vector3 offset;
		for (i = 0; i < count; i++) {
			if (impact->ColliderA)
				offset.Set(impact->Contacts[i].PositionA);
			else
				offset.Set(impact->Contacts[i].PositionB);
			offset.Subtract(center);
			float distance2 = offset.Mag2();
			float height = offset.Dot(normal);
			float height2 = height * height;
			if (height2 < distance2 * leastRatio) {
				flattestIndex = i;
				leastRatio = height2 / distance2;
				flattest.Set(offset);
			}
		}
		Vector3 axis, side;
		flattest.Cross(normal);
		axis.Normalize(flattest);
		side.Cross(normal, axis);
		Vector3 velocityA, velocity;
		impact->GetVelocities(flattestIndex, velocityA, velocity);
		velocity.Subtract(velocityA);
		Vector3 turn;
		if (impact->ColliderB)
			turn.Set(impact->ColliderB->InertialCS->AngVelocity);
		else
			turn.Zero();
		if (impact->ColliderA)
			turn.Subtract(impact->ColliderA->InertialCS->AngVelocity);
		float speed = velocity.Dot(normal);
		float turnAxis = turn.Dot(axis);
		float turnSide = turn.Dot(side);
		Matrix34 invInertiaA, invInertiaB;
		float invMassA, invMassB;
		if (impact->ColliderA) {
			impact->ColliderA->InertialCS->GetInverseInertiaMatrix(invInertiaA);
			invMassA = impact->ColliderA->InertialCS->InvMass;
		} else {
			invInertiaA.Zero();
			invMassA = 0.0f;
		}
		if (impact->ColliderB) {
			impact->ColliderB->InertialCS->GetInverseInertiaMatrix(invInertiaB);
			invMassB = impact->ColliderB->InertialCS->InvMass;
		} else {
			invInertiaB.Zero();
			invMassB = 0.0f;
		}
		Vector3 centerB(ORIGIN);
		if (impact->ColliderB)
			centerB.Set(impact->ColliderB->Matrix->d);
		float share = 1.0f / count;
		float sumX = 0.0f;
		float sumY = 0.0f;
		float forces[phImpact::MaxContacts], xs[phImpact::MaxContacts], ys[phImpact::MaxContacts], limits[phImpact::MaxContacts];
		for (i = 0; i < impact->NumContacts; i++) {
			Vector3 turnChange, change;
			if (impact->ColliderA) {
				Vector3 torque;
				offset.Subtract(impact->Contacts[i].PositionA, center);
				torque.Cross(offset, impact->Contacts[i].PushA);
				invInertiaA.Transform3x3(torque);
				turnChange.Set(torque);
				change.Scale(impact->Contacts[i].PushA, invMassA);
				Vector3 push;
				push.Cross(torque, offset);
				change.Add(push);
			} else {
				turnChange.Zero();
				change.Zero();
			}
			if (impact->ColliderB) {
				Vector3 torque;
				offset.Subtract(impact->Contacts[i].PositionB, centerB);
				torque.Cross(offset, impact->Contacts[i].PushA);
				invInertiaB.Transform3x3(torque);
				change.AddScaled(impact->Contacts[i].PushA, invMassB);
				Vector3 push;
				push.Cross(torque, offset);
				change.Add(push);
				turnChange.Add(torque);
			}
			limits[i] = 1.0f / Dot132(normal, change);
			xs[i] = Dot132(axis, turnChange) * limits[i];
			ys[i] = side.Dot(turnChange) * limits[i];
			sumX += xs[i];
			sumY += ys[i];
		}
		float meanSpeed = share * speed;
		float totalX = turnAxis - sumX * share * speed;
		float totalY = turnSide - sumY * share * speed;
		if (DistributeForces(xs, totalX, ys, totalY, count, forces, meanSpeed, limits)) {
			float resultX = 0.0f;
			float resultY = 0.0f;
			float resultForce = 0.0f;
			for (i = 0; i < count; i++) {
				resultX += xs[i] * forces[i];
				resultY += ys[i] * forces[i];
				resultForce += forces[i];
			}
			float absX = fabsf(totalX);
			float absY = fabsf(totalY);
			if (fabsf(resultX - totalX) <= absX * 0.04f && fabsf(resultY - totalY) <= absY * 0.04f
				&& fabsf(resultForce) <= (absX + absY) * 0.04f) {
				for (i = 0; i < count; i++) {
					forces[i] = (meanSpeed + forces[i]) * limits[i];
					impact->Contacts[i].Impulse.Scale(impact->Contacts[i].PushA, forces[i]);
				}
				return true;
			}
		}
		if (count > 4) {
			// Without the one that is the least deep.
			float leastDepth = FLT_MAX;
			int index = -1;
			for (i = 0; i < count; i++) {
				if (impact->Contacts[i].Depth < leastDepth) {
					leastDepth = impact->Contacts[i].Depth;
					index = i;
				}
			}
			impact->RemoveContact(index);
			return false;
		}
	} else if (count > 4) {
		// Only the fastest contact stays and three others, as far as possible from it and from each other.
		Vector3 fastest(ORIGIN);
		int first = -1;
		bool isA = impact->ColliderA != 0;
		float mostSpeed = -FLT_MAX;
		for (i = 0; i < count; i++) {
			Vector3 velocityA, velocity;
			impact->GetVelocities(i, velocityA, velocity);
			velocity.Subtract(velocityA);
			float speed = ((velocity.x * impact->Contacts[i].Normal.x + velocity.z * impact->Contacts[i].Normal.z) + velocity.y * impact->Contacts[i].Normal.y);
			if (speed > mostSpeed) {
				mostSpeed = speed;
				first = i;
				if (isA)
					fastest.Set(impact->Contacts[i].PositionA);
				else
					fastest.Set(impact->Contacts[i].PositionB);
			}
		}
		if (isA)
			fastest.Subtract(impact->ColliderA->Matrix->d);
		else
			fastest.Subtract(impact->ColliderB->Matrix->d);

		Vector3 offset, opposite;
		int second = -1;
		float least = FLT_MAX;
		for (i = 0; i < count; i++) {
			if (i != first) {
				if (isA)
					offset.Subtract(impact->Contacts[i].PositionA, impact->ColliderA->Matrix->d);
				else
					offset.Subtract(impact->Contacts[i].PositionB, impact->ColliderB->Matrix->d);
				float distance = Dot132(offset, fastest);
				if (distance < least) {
					second = i;
					least = distance;
					opposite.Set(offset);
				}
			}
		}

		Vector3 across, sideways;
		int third = -1;
		least = FLT_MAX;
		across.Cross(fastest, opposite);
		bool isPlane = Dot123(across, across) > 0.1f;
		for (i = 0; i < count; i++) {
			if (i != first && i != second) {
				if (isA)
					offset.Subtract(impact->Contacts[i].PositionA, impact->ColliderA->Matrix->d);
				else
					offset.Subtract(impact->Contacts[i].PositionB, impact->ColliderB->Matrix->d);
				float distance;
				if (isPlane)
					distance = fabsf(across.Dot(offset));
				else
					distance = fabsf(offset.Dot(fastest)) + fabsf(opposite.Dot(offset));
				if (distance < least) {
					third = i;
					least = distance;
					sideways.Set(offset);
				}
			}
		}

		int fourth = -1;
		least = FLT_MAX;
		for (i = 0; i < count; i++) {
			if (i != first && i != second && i != third) {
				if (isA)
					offset.Subtract(impact->Contacts[i].PositionA, impact->ColliderA->Matrix->d);
				else
					offset.Subtract(impact->Contacts[i].PositionB, impact->ColliderB->Matrix->d);
				float distance = offset.Dot(sideways);
				if (distance < least) {
					fourth = i;
					least = distance;
				}
			}
		}
		for (i = 0; i < impact->NumContacts; i++) {
			if (i != first && i != second && i != third && i != fourth) {
				impact->RemoveContact(i);
				i--;
				if (first > i)
					first--;
				if (second > i)
					second--;
				if (third > i)
					third--;
				if (fourth > i)
					fourth--;
			}
		}
	}

	// Four contacts.
	Matrix44 gradient;
	Vector4 speeds, result;
	speeds.Zero();
	for (i = 0; i < 4; i++) {
		Vector3 velocityA, velocity;
		impact->GetVelocities(i, velocityA, velocity);
		velocity.Subtract(velocityA);
		(&speeds.x)[i] = velocity.DotProduct(impact->Contacts[i].Normal);
		Vector4 &row = (&gradient.a)[i];
		for (j = 0; j < 4; j++) {
			Matrix34 matrix;
			Vector3 change;
			impact->GetInvMassMatrix(j, matrix, i);
			Transform3x3InOrder<231, 132, 132>(change, impact->Contacts[j].PushA, matrix);
			(&row.x)[j] = change.Dot(impact->Contacts[i].Normal);
		}
	}
	Vector4 sizes(gradient.SolveSVD(speeds));
	gradient.Transform(sizes, result);
	bool isSolved = true;
	for (i = 0; i < 4; i++) {
		if (fabsf((&result.x)[i] - (&speeds.x)[i]) > fabsf((&speeds.x)[i]) * 0.04f)
			isSolved = false;
	}
	if (isSolved && sizes.x >= 0.0f && sizes.y >= 0.0f && sizes.z >= 0.0f && sizes.w >= 0.0f) {
		impact->Contacts[0].Impulse.Scale(impact->Contacts[0].PushA, sizes.x);
		impact->Contacts[1].Impulse.Scale(impact->Contacts[1].PushA, sizes.y);
		impact->Contacts[2].Impulse.Scale(impact->Contacts[2].PushA, sizes.z);
		impact->Contacts[3].Impulse.Scale(impact->Contacts[3].PushA, sizes.w);
		return true;
	}
	impact->RemoveContact(MinIndex(sizes.x, sizes.y, sizes.z, sizes.w));
	return false;
}

// 0x005839B0
bool phSimulator::RemoveDoubleContacts(phImpact *impact)
{
	int count = impact->NumContacts;
	bool isChanged = false;
	for (int i = 0; i < count - 1; i++) {
		for (int j = i + 1; j < count; j++) {
			if (impact->Contacts[i].PositionA.Dist2(impact->Contacts[j].PositionA) < 0.0001f
				|| impact->Contacts[i].PositionB.Dist2(impact->Contacts[j].PositionB) < 0.0001f) {
				impact->RemoveContact(j);
				count--;
				j--;
				isChanged = true;
			}
		}
	}
	return isChanged;
}


// 0x00583AB0
bool phSimulator::DistributeImpulse(phImpact *impact, const Vector3 &impulse, const Vector3 &angImpulse, bool isA)
{
	Vector3 offsets[phImpact::MaxContacts];
	float distances[phImpact::MaxContacts];
	float solution[phImpact::MaxContacts];
	Vector3 total(ORIGIN);
	Vector3 center;
	int count = impact->NumContacts;
	int i;
	if (isA) {
		impact->BoundA->GetWorldCentroid(*impact->MatrixA, center);
		for (i = 0; i < count; i++) {
			offsets[i].Subtract(impact->Contacts[i].PositionA, center);
			total.Add(offsets[i]);
		}
	} else {
		impact->BoundB->GetWorldCentroid(*impact->MatrixB, center);
		for (i = 0; i < count; i++) {
			offsets[i].Subtract(impact->Contacts[i].PositionB, center);
			total.Add(offsets[i]);
		}
	}
	Vector3 rest(impulse);
	rest.InvScale((float)count);
	Vector3 share(rest);
	rest.Cross(total);
	rest.Add(angImpulse);
	float impulse2 = impulse.Mag2();
	float tolerance = ::Max(0.001f, ::Min(angImpulse.Mag2(), impulse2 * total.Mag2()) * 1e-6f);
	if (rest.Mag2() > tolerance) {
		// The original compiler unrolled these loops by four, and the order of the sums is not the same in all steps.
		int unrolled = count & ~3;
		for (i = 0; i < count; i++)
			distances[i] = i % 4 == 0 || i >= unrolled ? Dot132(offsets[i], rest) : offsets[i].Dot(rest);
		bool isSolved = false;
		Vector3 axis;
		if (FindBalancedFactors(distances, 0.0f, count, solution, offsets, &axis)) {
			float mag2 = axis.Mag2();
			float sum = 0.0f;
			float sum2 = 0.0f;
			for (i = 0; i < count; i++) {
				sum += solution[i] * distances[i];
				sum2 += solution[i];
			}
			float limit = mag2 * 0.001f;
			if (!(fabsf(sum) > limit || fabsf(sum2) > limit) && mag2 > 1e-12f) {
				axis.Scale(1.0f / mag2);
				rest.Cross(axis);
				for (i = 0; i < count; i++)
					impact->Contacts[i].Impulse.AddScaled(share, rest, solution[i]);
				isSolved = true;
			}
		}
		if (!isSolved) {
			float furthest2 = -FLT_MAX;
			int first = -1;
			for (i = 0; i < count; i++) {
				float distance2 = i % 4 == 0 || i >= unrolled ? Dot132(offsets[i], offsets[i]) : offsets[i].Length2();
				if (distance2 > furthest2) {
					furthest2 = distance2;
					first = i;
				}
			}
			furthest2 = -FLT_MAX;
			int second = -1;
			for (i = 0; i < count; i++) {
				if (i != first) {
					float distance2 = (offsets[i] - offsets[first]).Length2();
					if (distance2 > furthest2) {
						furthest2 = distance2;
						second = i;
					}
				}
			}
			for (i = 0; i < count; i++) {
				if (i != first && i != second) {
					impact->RemoveContact(i);
					if (i < first)
						first--;
					if (i < second)
						second--;
					i--;
					count--;
				}
			}
			return false;
		}
	} else {
		for (i = 0; i < count; i++)
			impact->Contacts[i].Impulse.Set(share);
	}
	if (!isA) {
		for (i = 0; i < count; i++)
			impact->Contacts[i].Impulse.Negate();
	}
	return true;
}

// 0x00584730
bool phSimulator::RemovePullingContacts(phImpact *impact)
{
	int count = impact->NumContacts;
	bool isUnchanged = true;
	for (int i = 0; i < count; i++) {
		const phImpactContact &contact = impact->Contacts[i];
		if (contact.Impulse.Dot(contact.Normal) < 0.0f) {
			impact->RemoveContact(i);
			count--;
			i--;
			isUnchanged = false;
		}
	}
	return isUnchanged;
}

// 0x005847A0
void phSimulator::LimitImpulses(phImpact *impact, bool useContacts)
{
	int count = impact->NumContacts;
	if (count > 1) {
		bool calcContacts = useContacts && phContact::AreContactsEnabled() && (impact->ColliderA || impact->ColliderB);
		for (int i = 0; i < count; i++) {
			phImpactContact &contact = impact->Contacts[i];
			Vector3 velocityA, velocityB;
			impact->GetVelocities(i, velocityA, velocityB);
			Vector3 velocity;
			velocity.Subtract(velocityA, velocityB);
			impact->ScaleImpulse(contact, Dot132(velocity, contact.Normal), MaxSpeed);
			if (calcContacts)
				ContactMgr->CalcImpact(impact, i, velocityA, velocityB);
			else
				contact.IsForce = false;
			Matrix34 matrixA, matrixB;
			if (impact->ColliderA)
				impact->ColliderA->GetInvMassMatrix(contact, matrixA, true);
			else
				matrixA.Zero3x3();
			if (impact->ColliderB)
				impact->ColliderB->GetInvMassMatrix(contact, matrixB, false);
			else
				matrixB.Zero3x3();
			impact->ComputePushes(contact, matrixA, matrixB);
		}
	}
}

// 0x00584970
void phSimulator::BeforeImpact(phImpact *impact)
{
	impact->InstB->BeforeImpact(impact, impact->GetInstA(-1));
	if (impact->InstA) {
		impact->GetInstA(-1)->BeforeImpact(impact, impact->InstB);
	} else {
		phInst *last = 0;
		for (int i = impact->NumContacts - 1; i >= 0; i--) {
			phInst *inst = impact->Contacts[i].Inst;
			if (inst != last) {
				inst->BeforeImpact(impact, impact->InstB);
				last = inst;
			}
		}
	}
}

// 0x00584A00
void phSimulator::AfterImpact(phImpact *impact)
{
	impact->InstB->OnImpact(impact, impact->GetInstA(-1));
	if (impact->InstA) {
		impact->GetInstA(-1)->OnImpact(impact, impact->InstB);
	} else {
		phInst *last = 0;
		for (int i = impact->NumContacts - 1; i >= 0; i--) {
			phInst *inst = impact->Contacts[i].Inst;
			if (inst != last) {
				inst->OnImpact(impact, impact->InstB);
				last = inst;
			}
		}
	}
}


// The damping of the three axes, from the constant part, which is followed by the linear and the square one. Retail stores the first two
// numbers after each step and keeps the third in a register. Our name.
inline void CalcDamping(const phArchetypeDamp *archetype, int constant, const Vector3 &velocity, float &x, float &y, Wide &z)
{
	x = 0.0f;
	y = 0.0f;
	z = 0.0f;
	if (archetype->IsDampingOn(constant + 2)) {
		const Vector3 &square = archetype->Damping[constant + 2];
		x = (Wide((Wide(fabsf(velocity.x)) * velocity.x).Store()) * square.x).Store();
		y = (Wide(fabsf(velocity.y)) * velocity.y * square.y).Store();
		z = Wide((Wide(fabsf(velocity.z)) * velocity.z).Store()) * square.z;
	}
	if (archetype->IsDampingOn(constant + 1)) {
		const Vector3 &linear = archetype->Damping[constant + 1];
		x = (Wide(velocity.x) * linear.x + x).Store();
		y = (Wide(velocity.y) * linear.y + y).Store();
		z = z + (Wide(velocity.z) * linear.z).Store();
	}
	if (archetype->IsDampingOn(constant)) {
		const Vector3 &part = archetype->Damping[constant];
		x = (Wide(velocity.x > 0.0f ? part.x : -part.x) + x).Store();
		y = (Wide(velocity.y > 0.0f ? part.y : -part.y) + y).Store();
		z = z + (velocity.z > 0.0f ? part.z : -part.z);
	}

	// Not more than what stops the object.
	float seconds = datTimeManager::GetSeconds();
	float invSeconds = datTimeManager::GetInvSeconds();
	if (Wide(fabsf(x)) * seconds > fabsf(velocity.x))
		x = (Wide(velocity.x) * invSeconds).Store();
	if (Wide(fabsf(y)) * seconds > fabsf(velocity.y))
		y = (Wide(velocity.y) * invSeconds).Store();
	if (z.Abs() * seconds > fabsf(velocity.z))
		z = Wide(velocity.z) * invSeconds;
}

// Adds a force or torque along the axes of the object. Our name.
inline void AddLocal(Vector3 &sum, float x, float y, Wide z, const Matrix34 &matrix)
{
	float worldX = (z * matrix.c.x + Wide(y) * matrix.b.x + Wide(x) * matrix.a.x).Store();
	float worldY = (z * matrix.c.y + Wide(y) * matrix.b.y + Wide(x) * matrix.a.y).Store();
	Wide worldZ = z * matrix.c.z + Wide(y) * matrix.b.z + Wide(x) * matrix.a.z;
	sum.Set((Wide(worldX) + sum.x).Store(), (Wide(worldY) + sum.y).Store(), (worldZ + sum.z).Store());
}

// 0x00584A90
void phSimulator::ApplyDamping(phArchetypeDamp *archetype, phCollider *collider)
{
	phInertialCS *ics = collider->InertialCS;
	const Matrix34 &matrix = ics->Matrix;
	Vector3 velocity;
	float x, y;
	Wide z(0.0f);

	velocity.Set(WideDot(ics->Velocity, matrix.a).Store(), WideDot(ics->Velocity, matrix.b).Store(), WideDot(ics->Velocity, matrix.c).Store());
	CalcDamping(archetype, phArchetypeDamp::LINEAR_C, velocity, x, y, z);
	float mass = -ics->Mass;
	AddLocal(ics->Force, (Wide(x) * mass).Store(), (Wide(y) * mass).Store(), z * mass, matrix);

	velocity.Set(WideDot(ics->AngVelocity, matrix.a).Store(), WideDot(ics->AngVelocity, matrix.b).Store(), WideDot(ics->AngVelocity, matrix.c).Store());
	CalcDamping(archetype, phArchetypeDamp::ANGULAR_C, velocity, x, y, z);
	AddLocal(ics->Torque, -(Wide(x) * ics->AngInertia.x).Store(), -(Wide(y) * ics->AngInertia.y).Store(), -(z * ics->AngInertia.z), matrix);
}

// 0x00584FE0
bool phSimulator::Update()
{
	bool isPaused = false;
	datTimeManager::SetTempOverSampling(true, NumSamples);
	for (int i = 0; i < NumSamples; i++) {
		isPaused = MoveActive();
		TestCollisions();
		PushActive();
	}
	datTimeManager::SetTempOverSampling(false, NumSamples);
	Level->Virtual04();
	return isPaused;
}

// 0x00585040
phSimulator::~phSimulator()
{
	delete[] Collisions;
	delete[] Unknown24;
	delete ContactMgr;
}

// 0x00585080
bool phSimulator::TryToBreak(phInstBreakable *inst, phImpact *impact, float impulse2)
{
	float total2;
	if (impact)
		total2 = impact->GetTotalImpulse(inst).Length2();
	else
		total2 = impulse2;
	float limit = inst->GetBreakImpulse2();
	if (limit >= 0.0f && total2 > limit && BreakInst(impact, inst))
		return true;
	return false;
}


// 0x00585120
void phSimulator::SolveTwoContacts(phImpact *impact, bool useFriction)
{
	phImpactContact &a = impact->Contacts[0];
	phImpactContact &b = impact->Contacts[1];
	// How an impulse at the second index changes the velocity at the first.
	Matrix34 matrixAA, matrixAB, matrixBA, matrixBB;
	impact->GetInvMassMatrix(0, matrixAA, -1);
	impact->GetInvMassMatrix(0, matrixAB, 1);
	impact->GetInvMassMatrix(1, matrixBA, 0);
	impact->GetInvMassMatrix(1, matrixBB, -1);
	Vector3 velocityA, velocityB;
	impact->GetVelocities(0, velocityA, velocityB);
	Vector3 changeA;
	changeA.Subtract(velocityB, velocityA);
	impact->GetVelocities(1, velocityA, velocityB);
	Vector3 changeB;
	changeB.Subtract(velocityB, velocityA);

	Matrix34 inverse, matrix, product;
	if (inverse.Inverse3x3(matrixBB)) {
		Vector3 change;
		matrix.Dot3x3(inverse, matrixBA);
		Transform3x3InOrder<132, 132, 132>(change, changeB, matrix);
		change.Negate();
		change.Add(changeA);
		product.Dot3x3(matrixAB, matrix);
		matrix.Subtract3x3(matrixAA, product);
		a.Impulse.Set(matrix.SolveSVD(change));
		Transform3x3InOrder<231, 123, 123>(change, a.Impulse, matrixAB);
		change.Negate();
		change.Add(changeB);
		Transform3x3InOrder<132, 132, 132>(b.Impulse, change, inverse);
	} else if (inverse.Inverse3x3(matrixAA)) {
		Vector3 change;
		matrix.Dot3x3(inverse, matrixAB);
		Transform3x3InOrder<231, 123, 123>(change, changeA, matrix);
		change.Negate();
		change.Add(changeB);
		product.Dot3x3(matrixBA, matrix);
		matrix.Subtract3x3(matrixBB, product);
		b.Impulse.Set(matrix.SolveSVD(change));
		Transform3x3InOrder<231, 123, 123>(change, b.Impulse, matrixBA);
		change.Negate();
		change.Add(changeA);
		Transform3x3InOrder<231, 123, 123>(a.Impulse, change, inverse);
	}

	if (FindSlideDirections(impact)) {
		// Friction does not hold them: only along the directions that are now in PushA.
		Vector3 changeAA, changeAB, changeBA, changeBB;
		Transform3x3InOrder<231, 231, 231>(changeAA, a.PushA, matrixAA);
		float a1 = changeAA.Dot(a.Normal);
		Transform3x3InOrder<231, 123, 123>(changeBA, b.PushA, matrixBA);
		float b1 = changeBA.Dot(a.Normal);
		float c1 = -changeA.Dot(a.Normal);
		Transform3x3InOrder<231, 231, 231>(changeAB, a.PushA, matrixAB);
		float a2 = changeAB.Dot(b.Normal);
		Transform3x3InOrder<231, 123, 123>(changeBB, b.PushA, matrixBB);
		float b2 = changeBB.Dot(b.Normal);
		float c2 = -changeB.Dot(b.Normal);
		float x, y;
		if (SolveTwoEquations(a1, b1, c1, a2, b2, c2, &x, &y)
			&& !(fabsf(-x * a1 - y * b1 - c1) > fabsf(c1) * 0.04f)
			&& !(fabsf(-x * a2 - y * b2 - c2) > fabsf(c2) * 0.04f)
			&& x >= 0.0f && y >= 0.0f) {
			a.Impulse.Scale(a.PushA, x);
			b.Impulse.Scale(b.PushA, y);
			return;
		}
		if (a.Depth < b.Depth)
			impact->RemoveContact(0);
		else
			impact->RemoveContact(1);
		SolveOneContact(impact, 0, 1.0f, useFriction);
	} else {
		if (a.Normal.Dot(a.Impulse) >= 0.0f) {
			if (b.Normal.Dot(b.Impulse) >= 0.0f)
				return;
			impact->RemoveContact(1);
			SolveOneContact(impact, 0, 1.0f, useFriction);
		} else {
			impact->RemoveContact(0);
			SolveOneContact(impact, 0, 1.0f, useFriction);
		}
	}
}


// 0x00585970
void phSimulator::SolveManyContacts(phImpact *impact, bool useFriction)
{
	// What the contacts have to do for both objects to move as one.
	Vector3 impulse, angImpulse;
	bool isA = true;
	if (!impact->ColliderA) {
		isA = false;
		phInst *inst = impact->GetInstA(-1);
		inst->GetLocalVelocity(inst->Matrix.d, impulse);
		impulse.Scale(impact->ColliderB->InertialCS->Mass);
		impulse.Subtract(impact->ColliderB->InertialCS->Momentum);
		angImpulse.Negate(impact->ColliderB->InertialCS->AngMomentum);
	} else if (!impact->ColliderB) {
		impact->InstB->GetLocalVelocity(impact->InstB->Matrix.d, impulse);
		impulse.Scale(impact->ColliderA->InertialCS->Mass);
		impulse.Subtract(impact->ColliderA->InertialCS->Momentum);
		angImpulse.Negate(impact->ColliderA->InertialCS->AngMomentum);
	} else {
		Matrix34 inertiaA, inertiaB;
		impact->ColliderA->InertialCS->GetInertiaMatrix(inertiaA);
		impact->ColliderB->InertialCS->GetInertiaMatrix(inertiaB);
		Vector3 velocity(impact->ColliderA->InertialCS->Velocity);
		velocity.Subtract(impact->ColliderB->InertialCS->Velocity);
		Vector3 offset(impact->ColliderB->InertialCS->Matrix.d);
		offset.Subtract(impact->ColliderA->InertialCS->Matrix.d);
		Vector3 momentum(velocity);
		momentum.Cross(offset);
		float mass = impact->GetMass();
		momentum.Scale(mass);
		Vector3 momentumA(impact->ColliderA->InertialCS->AngVelocity);
		Transform3x3InOrder<231, 132, 132>(momentumA, momentumA, inertiaA);
		momentum.Add(momentumA);
		Vector3 momentumB(impact->ColliderB->InertialCS->AngVelocity);
		Transform3x3InOrder<231, 132, 132>(momentumB, momentumB, inertiaB);
		momentum.Add(momentumB);
		Matrix34 inertia;
		inertia.c.z = offset.y * offset.y;
		float z2 = offset.z * offset.z;
		inertia.a.x = inertia.c.z + z2;
		float x2 = offset.x * offset.x;
		inertia.b.y = x2 + z2;
		inertia.c.z += x2;
		inertia.a.y = -(offset.x * offset.y);
		inertia.a.z = -(offset.x * offset.z);
		inertia.b.x = inertia.a.y;
		inertia.b.z = -(offset.y * offset.z);
		inertia.c.x = inertia.a.z;
		inertia.c.y = inertia.b.z;
		inertia.Scale(mass);
		inertia.Add3x3(inertiaA);
		inertia.Add3x3(inertiaB);
		Vector3 angVelocity(inertia.SolveSVD(momentum));
		impulse.Cross(angVelocity, offset);
		impulse.Add(velocity);
		impulse.Scale(-mass);
		Transform3x3InOrder<231, 123, 123>(angImpulse, angVelocity, inertiaA);
		angImpulse.Subtract(momentumA);
	}
	if (DistributeImpulse(impact, impulse, angImpulse, isA)) {
		bool isDone;
		if (FindSlideDirections(impact))
			isDone = SolveSliding(impact);
		else
			isDone = RemovePullingContacts(impact);
		if (isDone)
			return;
	}
	if (impact->NumContacts > 2)
		SolveManyContacts(impact, useFriction);
	else if (impact->NumContacts == 2)
		SolveTwoContacts(impact, useFriction);
	else if (impact->NumContacts == 1)
		SolveOneContact(impact, 0, 1.0f, useFriction);
}


// 0x00585EB0
bool phSimulator::ApplyForce(int levelIndex, Vector3 &force, const Vector3 &position, float mass)
{
	phCollider *collider;
	int index;
	switch (Level->States[levelIndex]) {
	case phLevel::STATE_STATIC: {
		float seconds = datTimeManager::GetSeconds();
		float impulse = force.Length2() * seconds * seconds;
		index = Level->Indices[levelIndex];
		phInstBreakable *inst = (phInstBreakable *)Level->GetStaticInst(index);
		if (!TryToBreak(inst, 0, impulse))
			return false;
		Vector3 whole(force);
		whole.Scale(seconds);
		impulse = sqrtf(impulse);
		Vector3 rest;
		rest.Scale(whole, (impulse - sqrtf(inst->GetBreakImpulse2())) / impulse);
		force.SubtractScaled(rest, datTimeManager::GetInvSeconds());
		float instMass = inst->Archetype->GetMass();
		rest.Scale(instMass / (instMass + mass));
		PushPieces(inst, rest, position);
		force.AddScaled(rest, datTimeManager::GetInvSeconds());
		return true;
	}
	case phLevel::STATE_INACTIVE:
		index = Level->Indices[levelIndex];
		collider = Level->ActivateInactive(index);
		break;
	case phLevel::STATE_ACTIVE:
		collider = Level->GetCollider(levelIndex);
		break;
	default:
		return false;
	}
	if (collider && collider->InertialCS) {
		float colliderMass = collider->InertialCS->Mass;
		float share = colliderMass / (colliderMass + mass);
		force.Scale(share);
		collider->ApplyForce(force, position, true);
		return true;
	}
	return false;
}

// 0x005860C0
void phSimulator::ApplyImpulse(int levelIndex, const Vector3 &impulse, const Vector3 &position, int part)
{
	phCollider *collider;
	int index;
	switch (Level->States[levelIndex]) {
	case phLevel::STATE_STATIC: {
		float impulse2 = impulse.Length2();
		index = Level->Indices[levelIndex];
		phInstBreakable *inst = (phInstBreakable *)Level->GetStaticInst(index);
		if (TryToBreak(inst, 0, impulse2)) {
			float limit = inst->GetBreakImpulse2();
			Vector3 rest(impulse);
			float size = sqrtf(impulse2);
			rest.Scale((size - sqrtf(limit)) / size);
			PushPieces(inst, rest, position);
		} else {
			phBound *bound = inst->Archetype->Bound;
			if (bound->IsForceField())
				((phBoundForceField *)bound)->ApplyImpulse(impulse, position, part);
		}
		return;
	}
	case phLevel::STATE_INACTIVE:
		index = Level->Indices[levelIndex];
		collider = Level->ActivateInactive(index);
		break;
	case phLevel::STATE_ACTIVE:
		collider = Level->GetCollider(levelIndex);
		break;
	default:
		return;
	}
	if (collider && collider->InertialCS)
		collider->ApplyImpulse(impulse, position, part);
}

// 0x00586220
void phSimulator::PushActive()
{
	for (int index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
		phCollider *collider = Level->GetActiveCollider(index);
		if (!collider->Sleep || collider->Sleep->IsAwake()) {
			collider->MoveByPush();
			if (&collider->Inst->Matrix != collider->Matrix)
				collider->Inst->Matrix.Set(*collider->Matrix);
			phArchetype *archetype = collider->Inst->Archetype;
			if (archetype->IsDamped())
				ApplyDamping((phArchetypeDamp *)archetype, collider);
		}
	}
	Level->EndUpdate();
	Level->UpdateAllActive();
}

// 0x00586300
void phSimulator::SolveContacts(phImpact *impact, bool useContacts)
{
	int count = impact->NumContacts;
	if (count > 1 && RemoveDoubleContacts(impact))
		count = impact->NumContacts;
	if (count == 1) {
		SolveOneContact(impact, 0, 1.0f, useContacts);
	} else {
		if (count > 2) {
			SolveManyContacts(impact, useContacts);
			LimitImpulses(impact, useContacts);
		} else {
			SolveTwoContacts(impact, useContacts);
			LimitImpulses(impact, useContacts);
		}
	}
}

// An instance broke: its pieces get what is left of the impulse.
// 0x00586370
void phSimulator::HandleBreak(phInst *inst, phImpact *impact)
{
	float total2 = impact->GetTotalImpulse(inst).Length2();
	int count = impact->NumContacts;
	float scale = 0.0f;
	if (!impact->HasImpulses && total2 > 1e-6f) {
		// The part of the impulse that it took to break it.
		scale = ((phInstBreakable *)inst)->GetBreakImpulse2() / total2;
		for (int i = 0; i < count; i++) {
			phImpactContact &contact = impact->Contacts[i];
			contact.Impulse.Scale(scale);
			contact.PushA.Zero();
			contact.PushB.Zero();
		}
		impact->ApplyImpulses();
	}
	if (NumBrokenColliders > 0) {
		phArchetype *archetype = inst->GetArchetype();
		phInertialCS ics;
		ics.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(), archetype->GetInvAngInertia());
		phCollider collider;
		collider.Init(inst, &ics, 0);
		impact->ReplaceInst(&collider, inst);
		if (scale > 0.999999f)
			scale = 0.0f;
		else if (scale < 1e-6f)
			scale = 1.0f;
		else
			scale = sqrtf(1.0f - scale);
		if (!impact->HasImpulses) {
			collider.TakeInstVelocity();
			SolveContacts(impact, false);
			count = impact->NumContacts;
			for (int i = 0; i < count; i++)
				impact->Contacts[i].Impulse.Scale(scale);
		}
		// How the whole object would move.
		Vector3 velocity(impact->GetTotalImpulse(collider.Inst));
		velocity.Scale(archetype->GetInvMass());
		velocity.Clamp(-100.0f, 100.0f);
		Vector3 turn;
		impact->GetTurn(turn, &collider);
		Matrix34 inverse;
		ics.GetInverseInertiaMatrix(inverse);
		inverse.Transform3x3(turn);
		turn.Clamp(-MaxBreakTurn, MaxBreakTurn);
		impact->ReplaceCollider(&collider, inst);
		Vector3 push;
		if (inst == impact->GetInstA(-1))
			impact->GetPushA(push);
		else
			impact->GetPushB(push);
		for (int i = 0; i < NumBrokenColliders; i++) {
			Vector3 impulse(collider.InertialCS->Matrix.d);
			phCollider *broken = BrokenColliders[i];
			impulse.Subtract(broken->InertialCS->Matrix.d);
			impulse.Cross(turn);
			impulse.Add(velocity);
			impulse.Scale(broken->InertialCS->GetMass());
			broken->AddImpulse(impulse);
			Matrix34 inertia;
			broken->InertialCS->GetInertiaMatrix(inertia);
			inertia.Transform3x3(turn, impulse);
			broken->AddAngImpulse(impulse);
			if (broken->InertialCS)
				broken->InertialCS->Push(push, ORIGIN, 0);
		}
	}
}

// 0x005869B0
void phSimulator::HandleImpact(phImpact *impact)
{
	impact->SetMaterials();
	if (!impact->HasImpulses) {
		for (int i = 0; i < impact->NumContacts; i++)
			impact->Contacts[i].IsForce = false;
		BeforeImpact(impact);
		SolveContacts(impact, true);
	}
	if (impact->NumContacts > 0) {
		AfterImpact(impact);
		impact->ApplyImpulses();
	}
}


// 0x00586A10
void phSimulator::SolveStaticContacts(phImpact *impact)
{
	phCollider collider;
	collider.SetInst(0);
	phInertialCS inertialCS;
	phInst *inst;
	if (impact->ColliderA) {
		inst = impact->InstB;
	} else if (impact->ColliderB) {
		inst = impact->GetInstA(-1);
	} else {
		phInst *instA = impact->GetInstA(-1);
		phInst *instB = impact->InstB;
		bool isAStatic = Level->States[instA->LevelIndex] == phLevel::STATE_STATIC;
		if (isAStatic && Level->States[instB->LevelIndex] == phLevel::STATE_STATIC) {
			// Try the one that breaks more easily first.
			if (((phInstBreakable *)instA)->GetBreakImpulse2() <= ((phInstBreakable *)instB)->GetBreakImpulse2()) {
				inst = instA;
				instA = instB;
			} else {
				inst = instB;
			}
			if (BreakInst(impact, (phInstBreakable *)inst)) {
				MakeActive(inst, &inertialCS, &collider, impact);
				inst = instA;
			} else if (BreakInst(impact, (phInstBreakable *)instA)) {
				MakeActive(instA, &inertialCS, &collider, impact);
			} else {
				impact->NumContacts = 0;
				return;
			}
		} else {
			phInst *other;
			if (isAStatic) {
				inst = instA;
				other = instB;
			} else {
				inst = instB;
				other = instA;
			}
			int index = other->LevelIndex;
			if (Level->States[index] != phLevel::STATE_INACTIVE) {
				if (BreakInst(impact, (phInstBreakable *)inst)) {
					MakeActive(inst, &inertialCS, &collider, impact);
					inst = 0;
				} else {
					impact->NumContacts = 0;
					return;
				}
			} else {
				// A level index where the function wants that of the inactive object.
				Level->ActivateInactive(index);
				impact->ReplaceInst(Level->GetCollider(index), other);
			}
		}
	}
	SolveContacts(impact, false);
	if (impact->NumContacts > 0) {
		phInst *broken = collider.Inst;
		if (broken) {
			impact->ReplaceCollider(&collider, broken);
			HandleBreak(broken, impact);
		}
		if (inst && TryToBreak((phInstBreakable *)inst, impact, 0.0f))
			HandleBreak(inst, impact);
	}
}

// 0x00586C00
void phSimulator::HandleStaticImpact(phImpact *impact)
{
	impact->SetMaterials();
	if (!impact->HasImpulses) {
		for (int i = 0; i < impact->NumContacts; i++)
			impact->Contacts[i].IsForce = false;
		BeforeImpact(impact);
		SolveStaticContacts(impact);
		if (impact->NumContacts > 0) {
			AfterImpact(impact);
			impact->ApplyImpulses();
		}
	} else if (impact->NumContacts > 0) {
		AfterImpact(impact);
		if (impact->ColliderA || impact->ColliderB) {
			impact->ApplyImpulses();
		} else {
			phInst *inst = 0;
			if (impact->BoundA->IsForceField() && Level->States[impact->InstB->LevelIndex] == phLevel::STATE_STATIC)
				inst = impact->InstB;
			else if (impact->BoundB->IsForceField() && Level->States[impact->GetInstA(-1)->LevelIndex] == phLevel::STATE_STATIC)
				inst = impact->GetInstA(-1);
			if (inst && TryToBreak((phInstBreakable *)inst, impact, 0.0f))
				HandleBreak(inst, impact);
		}
	}
}

// 0x00586D00
void phSimulator::FUN_00586d00(phImpact *impact)
{
	for (int i = Unknown20 - 1; i >= 0; i--) {
		int index = Unknown24[i];
		if (!Level->IsNotStatic(index)) {
			phInst *inst = Level->GetStaticInst(index);
			phBound *bound = inst->Archetype->Bound;
			Vector3 center(inst->Matrix.d);
			float radius = bound->GetOverhang();
			int types = inst->Archetype->IncludeFlags & ~9;
			if (Level->CullSphere(center, radius, types)) {
				bool isGone = false;
				int j;
				for (j = Level->NumCulledActive - 1; j >= 0 && !isGone; j--) {
					phCollider *collider = Level->GetCulledCollider(j);
					if (collider->Sleep && (collider->Sleep->IsAsleep() || collider->Sleep->IsReady())) {
						impact->Init(collider, inst, bound);
						impact->UseLastMatrices = true;
						if (impact->FindContacts()) {
							HandleStaticImpact(impact);
							if (Level->IsNotStatic(index))
								isGone = true;
						}
					}
				}
				for (j = Level->NumCulledInactive - 1; j >= 0 && !isGone; j--) {
					phInst *other = Level->GetCulledInactiveInst(j);
					impact->Init(inst, bound, other, other->Archetype->Bound);
					if (impact->FindContacts()) {
						int otherIndex = Level->GetCulledInactive(j);
						phCollider *collider = Level->ActivateInactive(otherIndex);
						impact->ReplaceInst(collider, other);
						HandleStaticImpact(impact);
						if (Level->IsNotStatic(index))
							isGone = true;
					} else {
						Level->GetCulledInactive(j);
					}
				}
			}
		}
	}
	Unknown20 = 0;
}

// 0x00586EB0
void phSimulator::TestStaticCollisions(phImpact *impact)
{
	for (int i = NumCollisions - 1; i >= 0; i--) {
		int index = Collisions[i];
		if (!Level->IsNotStatic(index)) {
			phInst *inst = Level->GetStaticInst(index);
			phBound *bound = inst->Archetype->Bound;
			Vector3 center(inst->Matrix.d);
			float radius = bound->GetOverhang();
			int types = inst->Archetype->IncludeFlags;
			if (Level->CullSphere(center, radius, types)) {
				bool isGone = false;
				int j;
				for (j = Level->NumCulledActive - 1; j >= 0 && !isGone; j--) {
					phCollider *collider = Level->GetCulledCollider(j);
					if (collider->Sleep && (collider->Sleep->IsAsleep() || collider->Sleep->IsReady())) {
						impact->Init(collider, inst, bound);
						impact->UseLastMatrices = true;
						if (impact->FindContacts()) {
							HandleStaticImpact(impact);
							if (Level->IsNotStatic(index))
								isGone = true;
						}
					}
				}
				for (j = Level->NumCulledInactive - 1; j >= 0 && !isGone; j--) {
					phInst *other = Level->GetCulledInactiveInst(j);
					impact->Init(inst, bound, other, other->Archetype->Bound);
					if (impact->FindContacts()) {
						int otherIndex = Level->GetCulledInactive(j);
						phCollider *collider = Level->ActivateInactive(otherIndex);
						impact->ReplaceInst(collider, other);
						HandleStaticImpact(impact);
						if (Level->IsNotStatic(index))
							isGone = true;
					} else {
						Level->GetCulledInactive(j);
					}
				}
				for (j = Level->NumCulledStatic - 1; j >= 0 && !isGone; j--) {
					phInst *other = Level->GetCulledStaticInst(j);
					bool isNew = other != inst;
					if (isNew) {
						// Those that come later in the list test this one.
						for (int k = i - 1; k >= 0; k--) {
							if (Level->GetStaticInst(Collisions[k]) == other)
								isNew = false;
						}
					}
					if (isNew) {
						impact->Init(inst, bound, other, other->Archetype->Bound);
						if (impact->FindContacts()) {
							HandleStaticImpact(impact);
							if (Level->IsNotStatic(index))
								isGone = true;
						}
					}
				}
				// All fixed objects together are one impact.
				impact->Reset();
				impact->SetInstB(inst, bound);
				for (j = Level->NumCulledFixed - 1; j >= 0 && !isGone && !impact->IsFull(); j--) {
					phInst *other = Level->GetCulledFixedInst(j);
					impact->SetInstA(other, other->Archetype->Bound);
					bool isFlipped = impact->SortBounds();
					int first = impact->NumOldContacts;
					impact->FindContacts();
					if (isFlipped)
						impact->Flip(first);
					impact->SetContactInsts();
					impact->StartContacts();
				}
				if (impact->NumContacts > 0) {
					HandleStaticImpact(impact);
				}
			}
		}
	}
	NumCollisions = 0;
}

// 0x005871D0
void phSimulator::TestCollisions()
{
	phImpact impact;
	SampleSeconds = datTimeManager::GetSeconds();
	if (phContact::AreContactsEnabled()) {
		if (phContact::GetNumSamples() <= 1) {
			ContactMgr->SetCMOversampleTime(datTimeManager::GetSeconds());
			phContact::NumStepSamples = 1;
		} else {
			ContactMgr->SetCMOversampleTime(datTimeManager::GetSeconds() * phContact::GetInvSamples());
			phContact::NumStepSamples = phContact::GetNumSamples();
		}
	}
	for (int index = Level->GetFirstActive(); index != phInst::NoLevelIndex; index = Level->GetNextActive()) {
		phCollider *collider = Level->GetActiveCollider(index);
		phSleep *sleep = collider->Sleep;
		if (!sleep || sleep->IsAwake() || sleep->IsTestedAsleep()) {
			Vector3 center;
			float radius;
			collider->GetSphere(center, radius);
			int types = collider->Inst->GetArchetype()->GetIncludeFlags();
			bool isAsleep = sleep && !sleep->IsAwake() && sleep->IsTestedAsleep();
			if (isAsleep)
				types = 0x18;
			if (Level->CullSphere(center, radius, types)) {
				int i;
				for (i = Level->NumCulledActive - 1; i >= 0; i--) {
					phCollider *other = Level->GetCulledCollider(i);
					// Two that are awake are tested once.
					if (collider > other || (other->Sleep && !other->Sleep->IsAwake())) {
						int held;
						if (phContact::AreContactsEnabled() && collider->IsSlow && other->IsSlow
							&& ContactMgr->TestHeldContact(collider, other, held)) {
							ContactMgr->CalcHeldContacts(collider, other, held);
						} else {
							impact.Init(collider, other);
							impact.SetUseLastMatrices(!collider->IsSlow || !other->IsSlow);
							if (impact.FindContacts()) {
								if (phContact::AreContactsEnabled() && collider->IsSlow && other->IsSlow)
									ContactMgr->AddHeldContact(&impact);
								HandleImpact(&impact);
							}
						}
					}
				}
				for (i = Level->NumCulledInactive - 1; i >= 0; i--) {
					phInst *inst = Level->GetCulledInactiveInst(i);
					impact.Init(collider, inst, inst->GetArchetype()->GetBound());
					impact.SetUseLastMatrices(!collider->IsSlow || inst->HasOwnMatrix());
					if (impact.FindContacts()) {
						int inactiveIndex = Level->GetCulledInactive(i);
						impact.SetCollider(Level->ActivateInactive(inactiveIndex));
						HandleImpact(&impact);
					} else {
						Level->GetCulledInactive(i);
					}
				}
				for (i = Level->NumCulledStatic - 1; i >= 0; i--) {
					phInst *inst = Level->GetCulledStaticInst(i);
					if (!isAsleep || inst->HasOwnMatrix()) {
						impact.Init(collider, inst, inst->GetArchetype()->GetBound());
						impact.SetUseLastMatrices(!collider->IsSlow || inst->HasOwnMatrix());
						if (impact.FindContacts())
							HandleStaticImpact(&impact);
					}
				}
				// All fixed objects together are one impact.
				impact.Reset();
				impact.SetColliderB(collider);
				for (i = Level->NumCulledFixed - 1; i >= 0 && !impact.IsFull(); i--) {
					phInst *inst = Level->GetCulledFixedInst(i);
					int held;
					if (phContact::AreContactsEnabled() && collider->IsSlow
						&& ContactMgr->TestHeldContact(collider, inst, held)) {
						ContactMgr->CalcHeldContacts(collider, inst, held);
					} else {
						impact.SetUseLastMatrices(!collider->IsSlow);
						impact.SetInstA(inst, inst->GetArchetype()->GetBound());
						bool isFlipped = impact.SortBounds();
						int first = impact.NumOldContacts;
						bool isHit = impact.FindContacts();
						if (isFlipped)
							impact.Flip(first);
						impact.SetContactInsts();
						impact.StartContacts();
						if (isHit && phContact::AreContactsEnabled() && collider->IsSlow)
							ContactMgr->AddHeldContact(&impact);
					}
				}
				if (impact.NumContacts > 0) {
					HandleImpact(&impact);
				}
			}
		}
	}
	if (Unknown20 > 0)
		FUN_00586d00(&impact);
	if (NumCollisions > 0)
		TestStaticCollisions(&impact);
}
