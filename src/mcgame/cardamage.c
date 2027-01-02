// The file name and the names of the functions are ours.
#include "mcgame/cardamage.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mceffects/mceffects.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "mcgame/cardriver.h"
#include "mcgame/carmodel.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "ph/collider.h"
#include "vehicle/feedback.h"
#include "vehicle/gyro.h"
#include "mcai/distance.h"
#include "input/forcefeedback.h"
#include "mcbanger/forcefield.h"
#include "mceffects/chunks.h"
#include "mcgame/carpickups.h"
#include "mcgame/carstuck.h"
#include "mcgame/control.h"
#include "mcgame/player.h"
#include "mcgame/playercamera.h"
#include "mcgame/racebase.h"
#include "ph/impact.h"
#include "vector/mathutil.h"
#include "vehicle/wheel.h"
#include "vector/sumorder.h"


bool NoDamage;                                           // 0x006993D0

// 0x004CF710
mcCarDamage::~mcCarDamage()
{
}

// 0x004CF720
void mcCarDamage::Repair()
{
	Damage = 0.0f;
	NewDamage = 0.0f;
	if (Car && Car->Model)
		Car->GetModel()->ResetDamage();
}

// 0x004CF740
void mcCarDamage::Explode()
{
	Unknown60 = DamageOutDelay;
	Exploded = true;
	FUN_00508dd0(Car->Matrix, 0.2f, 4.0f, 0.0f, 7);
	Car->GetAudio()->FUN_004d6820();
	if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
		Car->GetFeedback()->Play(3);
}

// 0x004CF7A0
void mcCarDamage::SetState(const mcDamageState &state, const Vector3 &position)
{
	if (state.Damage > MedDamage && Damage < MedDamage)
		Car->GetModel()->UnknownA160 = HitFromRight;
	NewDamage = Damage = state.Damage;
	if (state.DamagedOut) {
		if (Car->Driver) {
			Vector3 impulse = position;
			Car->Driver->Virtual2C(&impulse);
		}
		if (Car->GetSim()->Mode != vehCarSim::MODE_NEUTRAL) {
			Car->GetSim()->SetMode(vehCarSim::MODE_UNKNOWN2);
			Car->GetAudio()->FUN_004d67e0();
			if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
				Car->GetFeedback()->Play(7);
			Unknown60 = DamageOutDelay * 0.5f;
		}
		Damage = MaxDamage;
		NewDamage = MaxDamage;
		if (state.Explodes)
			Explode();
	} else if (state.OutOfControl) {
		if (Car->Driver) {
			Vector3 impulse = position;
			Car->Driver->Virtual2C(&impulse);
		}
		if (Car->GetSim()->Mode != vehCarSim::MODE_NEUTRAL) {
			Car->GetSim()->SetMode(vehCarSim::MODE_WIPEOUT);
			Unknown60 = WipeoutDelay;
		}
	}
	if (state.Player != -1) {
		mcCarModelType *type = Car->GetModel()->GetType();
		type->Panels[state.Player].Health = state.Unknown08;
		type->PanelStates[state.Player] = state.Unknown0C;
	}
}

// 0x004CF910
float mcCarDamage::GetScale(const phCollider *other) const
{
	if (other && other->Inst && (other->Inst->Archetype->TypeFlags & 0xc00))
		return ((mcCar *)other->Inst)->GetDamage()->Unknown50 * Unknown4C * DamageScale;
	return DamageScale;
}

// 0x004CF940
void mcCarDamage::FileIO(datParser &parser)
{
	parser.AddValue("MaxDamage", &MaxDamage);
	parser.AddValue("MedDamage", &MedDamage);
	parser.AddValue("ImpactThreshold", &ImpactThreshold);
	parser.AddValue("WipeoutThreshold", &WipeoutThreshold);
	parser.AddValue("WeightxferThreshold", &WeightxferThreshold);
	parser.AddValue("ExplodeThreshold", &ExplodeThreshold);
	parser.AddValue("JoltThreshold", &JoltThreshold);
	parser.AddValue("FatalBlow", &FatalBlow);
	parser.AddValue("WipeoutDelay", &WipeoutDelay);
	parser.AddValue("DamageOutDelay", &DamageOutDelay);
	parser.AddValue("RegenerateRate", &RegenerateRate);
	parser.AddValue("ExplodeImpulse", &ExplodeImpulse);
	parser.AddValue("SparkStartColor", &SparkStartColor);
	parser.AddValue("SparkEndColor", &SparkEndColor);
	parser.AddValue("SparkVelVar", &SparkVelVar);
	parser.AddValue("SparkLifeTime", &SparkLifeTime);
	parser.AddValue("SparkEmitMod", &SparkEmitMod);
	parser.AddValue("SparkSize", &SparkSize);
	parser.AddValue("RoofSparkVelVar", &RoofSparkVelVar);
	parser.AddValue("BottomOutCap", &BottomOutCap);
}

// 0x004CFB20
void mcCarDamage::Update()
{
	LastImpulse = 0.0f;
	Collisions = 0;
	if (ExplodeNext) {
		mcDamageState state;
		state.Damage = 0.0f;
		state.OutOfControl = false;
		state.Unknown08 = 0;
		state.Unknown0C = 0;
		state.DamagedOut = true;
		state.Player = -1;
		state.Explodes = true;
		SetState(state, Vector3(0.0f, 1.0f, 0.0f));
		ExplodeNext = false;
	}
	if (SendDelay > 0.0f)
		SendDelay -= datTimeManager::GetSeconds();
	if (Unknown60 > 0.0f) {
		if (Exploded == true && !Car->GetModel()->GetType()->AllBroken && Unknown60 < DamageOutDelay - 0.25f)
			Car->GetModel()->GetType()->BreakAll();
		Unknown60 -= datTimeManager::GetSeconds();
		if (Unknown60 < 0.0f) {
			Unknown60 = 0.0f;
			Exploded = false;
			datTimeManager::SetTimeWarp(1.0f);
		}
	}
}

// 0x004CFC40
void mcCarDamage::Init(mcCar *car, const char *name)
{
	Car = car;
	Sim = car->Sim;
	SetName(name);
	float mass = Car->Sim->GetICS()->GetMass();
	Unknown08 |= 1;
	MaxDamage = mass * 250.0f;
	MedDamage = mass * 125.0f;
	ImpactThreshold = mass;
	WeightxferThreshold = mass * 1.5f;
	WipeoutThreshold = mass * 2.0f;
	FatalBlow = mass * 5.0f;
	ExplodeThreshold = mass * 10.0f;
	JoltThreshold = mass * 10.0f;
	vehDamage::Init(name);
}

// 0x004CFCD0
void mcCarDamage::Reset()
{
	Repair();
	vehDamage::Reset();
	Unknown60 = 0.0f;
	Damage = 0.0f;
	NewDamage = 0.0f;
	Exploded = false;
	Collisions = 0;
	DamageScale = 1.0f;
	Unknown4C = 1.0f;
	Unknown50 = 1.0f;
	SendDelay = 0.0f;
}

// 0x004CFD10
void mcCarDamage::AddDamage(float damage)
{
	mcDamageState state;
	state.OutOfControl = false;
	state.DamagedOut = false;
	state.Explodes = false;
	state.Player = -1;
	state.Unknown08 = 0;
	state.Unknown0C = 0;
	state.Damage = damage * DamageScale + NewDamage;
	if (state.Damage >= MaxDamage)
		state.Damage = MaxDamage - 1.0f;
	if (NETMGR->IsActive()) {
		if (Car->Player == NETMGR->GetMyIndex()) {
			if (state.Damage - Damage > 20000.0f && SendDelay <= 0.0f) {
				NETMGR->SendPlayerDamage(Car->Player, state, Vector3(0.0f, 0.0f, 1.0f));
				SendDelay = 1.0f;
			}
		}
	} else {
		SetState(state, Vector3(0.0f, 0.0f, 1.0f));
	}
	NewDamage = state.Damage;
}

// 0x004CFE20
void mcCarDamage::Hit(const Vector3 &position, const Vector3 &impulse, phCollider *other, bool byForce, bool fromBelow)
{
	float force = impulse.Length();
	float up = impulse.Dot(Car->Matrix.b);
	if (up > 0.0f && !fromBelow) {
		force -= up;
		if (force < 0.0f)
			force = 0.0f;
	}
	Matrix34 inverse;
	inverse.Inverse(Car->Matrix);
	LastPosition.Dot(position, inverse);
	LastImpulse = force;
	force = GetScale(other) * force * 0.33333f;

	mcCarModel *model = Car->GetModel();
	mcCarModelType *type = model->GetType();
	mcDamageState state;
	state.Damage = NewDamage;
	state.OutOfControl = false;
	state.DamagedOut = false;
	state.Explodes = false;
	state.Player = -1;
	state.Unknown08 = 0;
	state.Unknown0C = 0;
	if (force > 500.0f && Car->Matrix.b.y < -0.7f) {
		type->PanelStates[mcCarModelType::PANEL_TOP] = mcCarModelType::PANEL_OFF;
		force *= 3.0f;
	}
	if (force > ImpactThreshold) {
		Matrix34 matrix = *model->Matrix;
		Vector3 offset;
		offset.Subtract(position, Car->Matrix.d);
		if (offset.Dot(Car->Matrix.a) < 0.0f)
			HitFromRight = false;
		else
			HitFromRight = true;
		if (byForce)
			state.Damage += force;
		else
			state.Damage += MaxDamage * 0.02f;
		if (force > WipeoutThreshold) {
			bool wipeout;
			if (IsBike && other && other->Inst && (other->Inst->Archetype->TypeFlags & 0xc00))
				wipeout = false;
			else
				wipeout = true;
			if (!Car->IsOpponent && Car->GetSim()->IsBike() && WipeoutThreshold * 1.8f < force) {
				Displayf("player motorcycle wipeout override");
				wipeout = true;
				Displayf("dforc %f, WipeoutThreshold %f, should %d", force, WipeoutThreshold, wipeout);
			}
			if (wipeout) {
				if (Car->GetSim()->IsBike())
					state.OutOfControl = true;
				Car->GetSim()->Aero->Scale = Car->GetSim()->AeroDampFactor;
			}
		}
		if (force > WeightxferThreshold && Car->Gyro->RollSign)
			Car->Gyro->RollSign = 99;
		if (state.Damage >= MaxDamage) {
			if (!(force > FatalBlow) && byForce) {
				state.Damage = MaxDamage - 1.0f;
			} else {
				state.DamagedOut = true;
				if ((force > ExplodeThreshold || !byForce) && !Car->GetSim()->Fluid->IsActive() && !Exploded)
					state.Explodes = true;
			}
		}

		int nearest = -1;
		float nearestDist2 = 1000000.0f;
		if (MaxDamage * (0.4f / 1.1f) < state.Damage) {
			for (int i = 0; i < 10; i++) {
				if (type->PanelStates[i] < mcCarModelType::PANEL_OFF) {
					Matrix34 panel = type->Panels[i].Pivot;
					Matrix34 global;
					global.Dot(panel, matrix);
					float x = position.x - global.d.x;
					float z = position.z - global.d.z;
					float dist2 = x * x + z * z;
					type->PanelDistances[i] = dist2;
					if (dist2 < nearestDist2) {
						nearestDist2 = dist2;
						nearest = i;
					}
				}
			}
			if (nearest != -1 && nearestDist2 < 1.25f) {
				if ((nearest == mcCarModelType::PANEL_BUMPER_FRONT || nearest == mcCarModelType::PANEL_LEFT_FRONT
					|| nearest == mcCarModelType::PANEL_RIGHT_FRONT) && force > 7500.0f) {
					if (type->HeadlightStates[0] == 0 && type->HeadlightStates[1] == 0)
						type->HeadlightStates[Random.irand() & 1] = 1;
					else if (type->HeadlightStates[0] == 1)
						type->HeadlightStates[0] = 2;
					else if (type->HeadlightStates[1] == 1)
						type->HeadlightStates[1] = 2;
				}
				int health = type->Panels[nearest].Health - (int)force;
				state.Player = (signed char)nearest;
				state.Unknown08 = health;
				state.Unknown0C = (signed char)type->PanelStates[nearest];
				if (state.Unknown08 < 0) {
					state.Unknown08 = 15000;
					state.Unknown0C++;
				} else if (state.Unknown08 < 1000) {
					state.Unknown08 = 1000;
				}
			}
		}
		if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
			Car->GetFeedback()->Play(1);
	}

	if (NETMGR->IsActive()) {
		if (Car->Player == NETMGR->GetMyIndex()) {
			if ((state.Damage - Damage > 20000.0f && SendDelay <= 0.0f) || state.DamagedOut || state.OutOfControl) {
				NETMGR->SendPlayerDamage(Car->Player, state, impulse);
				SendDelay = 1.0f;
			}
		}
	} else {
		SetState(state, impulse);
	}
	NewDamage = state.Damage;
}

// 0x004D0500
mcCarDamage::mcCarDamage()
{
	Car = 0;
	Sim = 0;
	Damage = 0.0f;
	NewDamage = 0.0f;
	MedDamage = 100000.0f;
	MaxDamage = 200000.0f;
	ImpactThreshold = 1000.0f;
	WipeoutThreshold = 2500.0f;
	WeightxferThreshold = 1500.0f;
	ExplodeThreshold = 10000.0f;
	JoltThreshold = 10000.0f;
	FatalBlow = 2000.0f;
	RegenerateRate = 1000.0f;
	WipeoutDelay = 2.0f;
	DamageOutDelay = 3.0f;
	Unknown44 = true;
	ExplodeImpulse = 24000.0f;
	SparkStartColor.Set(0.8f, 0.7f, 0.5f, 1.0f);
	SparkEndColor.Set(0.8f, 0.7f, 0.5f, 0.0f);
	SparkVelVar.Set(1.0f, 6.0f, 1.0f);
	RoofSparkVelVar.Set(2.0f, 0.0f, 2.0f);
	SparkLifeTime = 1.0f;
	SparkEmitMod = 1.0f;
	SparkSize = 0.205f;
	BottomOutCap = 50;
	Exploded = false;
	ExplodeNext = false;
	IsBike = true;
	Collisions = 0;
	Reset();
}

// 0x004D0630
void mcCarDamage::Virtual28(phImpact *impact, phInst *inst)
{
	if (!(Damage < MaxDamage))
		return;
	Vector3 center = Sim->CenterOfMass;
	center.y = 0.001f;
	((vehCarSim *)Sim)->SetCenterOfMass(center);
	if (Car->Stuck)
		Car->Stuck->Impact(impact, inst);

	Vector3 position;
	phCollider *collider, *other;
	int part, otherPart;
	if (impact->ColliderA != Car->Sim->Collider && impact->GetInstA(-1) != Car) {
		collider = impact->ColliderB;
		other = impact->ColliderA;
		position.Set(impact->Contacts[0].PositionB);
		part = impact->Contacts[0].PartB;
		otherPart = impact->Contacts[0].PartA;
	} else {
		collider = impact->ColliderA;
		other = impact->ColliderB;
		position.Set(impact->Contacts[0].PositionA);
		part = impact->Contacts[0].PartA;
		otherPart = impact->Contacts[0].PartB;
	}
	int racer = -1;
	int otherRacer = -1;
	if (collider && (collider->Inst->Archetype->TypeFlags & 0xc00)) {
		racer = (collider->Inst->Flags >> 4) - 1;
		if (racer >= 0 && (collider->Inst->Archetype->TypeFlags & 0x400))
			racer |= 0x80;
	}
	if (other && (other->Inst->Archetype->TypeFlags & 0xc00)) {
		otherRacer = (other->Inst->Flags >> 4) - 1;
		if (otherRacer >= 0 && (other->Inst->Archetype->TypeFlags & 0x400))
			otherRacer |= 0x80;
		if (otherRacer >= 0 && otherRacer < CurrentRace.NumPlayers)
			Collisions |= 1 << otherRacer;
	}

	Vector3 velocity(0.0f, 0.0f, 0.0f);
	Vector3 otherVelocity(0.0f, 0.0f, 0.0f);
	Matrix34 matrix(Car->Matrix);
	if (collider && collider->InertialCS)
		collider->InertialCS->GetLocalVelocity(position, velocity, part);
	if (other && other->InertialCS)
		other->InertialCS->GetLocalVelocity(position, otherVelocity, otherPart);
	float speed = sqrtf(Dot132(velocity, velocity));
	float groundY = -100000.0f;
	for (int i = 0; i < Car->Sim->WheelCount; i++) {
		if (Car->Sim->Wheels[i].OnGround) {
			groundY = Car->Sim->Wheels[i].ContactMatrix.d.y;
			break;
		}
	}
	Vector3 impulse = impact->GetTotalImpulse(Car);
	float force = impulse.Mag();

	static float forceDelay = 0.0f;                      // 0x006629F0
	if (force > 1000.0f && forceDelay <= 0.0f)
		forceDelay = 0.15f;
	if (forceDelay > 0.0f) {
		ioForceFeedback *device = &FORCEFEEDBACK;
		forceDelay -= datTimeManager::GetSeconds();
		float strength = force * (1.0f / 30000.0f);
		if (device->IsConnected(SelectedStick))
			device->PlayFrontalCollision(SelectedStick, (int)(strength * 10000.0f));
	}

	if (force > JoltThreshold && racer != -1 && !(racer & 0x80)) {
		mcPlayerCamera *camera = GetPlayer(racer)->GetCamera();
		for (int i = 0; i < mcPlayerCamera::NUM_CAMERAS; i++) {
			if (camera && camera->View->Current == camera->Cameras[i]) {
				camera->Cameras[i]->StartJolt();
				break;
			}
		}
		if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
			Car->GetFeedback()->Play(1);
		int numContacts = impact->NumContacts;
		for (int j = 0; j < numContacts; j++) {
			position = impact->Contacts[j].PositionA;
			CHUNKMGR->Add(30 / numContacts, 2.0f, position, Vector3(0.0f, 2.5f, 0.0f), Vector3(4.0f, 2.5f, 4.0f), 1.0f, 1.0f, 7);
		}
	}

	Vector3 normal = impact->Contacts[0].Normal;
	int count;
	for (count = 1; count < impact->NumContacts; count++)
		normal.Add(impact->Contacts[count].Normal);
	if (count > 1) {
		float length = normal.Mag();
		if (length > 0.001f)
			normal.Scale(1.0f / length);
		else
			normal = impact->Contacts[0].Normal;
	}

	int onGround = Sim->OnGround();
	vehCarSim *carSim = (vehCarSim *)Sim;
	if (carSim->LandingDampFactor > 1.0f) {
		const Vector3 &carUp = Car->Matrix.b;
		if (onGround > 0 && -normal.Dot(carUp) > (45.0f * 0.01745f))
			carSim->Aero->Scale = carSim->LandingDampFactor;
	}

	if (force > 30.0f) {
		if (matrix.b.y < 0.1f) {
			int sparks = (int)speed;
			if (sparks > 25)
				sparks = 25;
			int numContacts = impact->NumContacts;
			for (int i = 0; i < numContacts; i++) {
				position = impact->Contacts[i].PositionA;
				if (Car->Pickups->GetActivePowerup() != mcCarPickups::PowerupShield) {
					FUN_005052b0(sparks / numContacts, position, Vector3(velocity.x, velocity.y + 3.0f, velocity.z), RoofSparkVelVar,
						SparkStartColor, SparkEndColor, SparkLifeTime, position.y - velocity.y * datTimeManager::GetSeconds() * 2.0f, SparkSize);
				}
			}
		}

		Vector3 relative;
		if (other)
			relative = Sim->GetICS()->Velocity - other->InertialCS->Velocity;
		else
			relative = Sim->GetICS()->Velocity;
		float relativeSpeed = relative.Mag();
		if (relativeSpeed > 5.0f) {
			float slide = Dot132(relative, normal) / relativeSpeed;
			float limit = normal.y > 0.5f ? 0.7f : 0.6f;
			mcCarAudio *audio = Car->GetAudio();
			if (slide < limit && slide > -limit) {
				if (audio)
					audio->Hit(force, true, true, false, -1);
				float energy = (float)(fabs(Dot132(velocity, velocity) - otherVelocity.Mag2()) * SparkEmitMod);
				velocity.Scale(0.8f);
				int sparks = (int)(energy * 0.01f);
				if (sparks > 50)
					sparks = 50;
				Vector3 velocityVar = SparkVelVar;
				if (LocalRandom.irand(10) == 0)
					velocityVar.Scale(2.0f);
				int numContacts = impact->NumContacts;
				for (int i = 0; i < numContacts; i++) {
					position = impact->Contacts[i].PositionA;
					if (Car->Pickups->GetActivePowerup() != mcCarPickups::PowerupShield) {
						FUN_005052b0(sparks / numContacts, position - velocity * datTimeManager::GetSeconds() * 2.0f, velocity,
							velocityVar, SparkStartColor, SparkEndColor, SparkLifeTime, groundY, SparkSize);
					}
				}
				if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
					Car->GetFeedback()->Play(2);
			} else if (audio) {
				bool onRoof = false;
				if (matrix.b.y < 0.7f)
					onRoof = true;
				const Vector3 &own = Sim->GetICS()->Velocity;
				float ownSpeed = sqrtf(Dot123(own, own));
				if (ownSpeed - 0.000001f <= relativeSpeed && relativeSpeed <= ownSpeed + 0.000001f)
					audio->Hit(force, false, true, onRoof, otherRacer);
				else
					audio->Hit(force, false, false, onRoof, otherRacer);
			}
		}
	}

	if (Car->Pickups)
		Car->Pickups->Bump(force, impulse, otherRacer);
	bool isForceField = false;
	if (inst->GetType() == mcForceField::FORCE_FIELD) {
		isForceField = true;
		if (!((mcForceField *)inst)->UnknownFC)
			return;
		float distance = sqrtf(((inst->Matrix.d.x - Car->Matrix.d.x) * (inst->Matrix.d.x - Car->Matrix.d.x) + (inst->Matrix.d.z - Car->Matrix.d.z) * (inst->Matrix.d.z - Car->Matrix.d.z)) + (inst->Matrix.d.y - Car->Matrix.d.y) * (inst->Matrix.d.y - Car->Matrix.d.y));
		float strength = Clamp(1.0f - distance * 0.05f, 0.0f, 1.0f) * 3.2f;
		impulse.Scale(impulse.InvMag());
		impulse.Scale(GetMaxDamage() * GetScale(other) * strength);
	}
	if (NoDamage != true)
		Hit(position, impulse, other, true, isForceField);
}

