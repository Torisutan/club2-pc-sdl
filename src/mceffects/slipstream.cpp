// The trails behind a car in a slipstream, and the smoke of a burnout. The file name and the names are ours.
#include "mceffects/slipstream.h"
#include "mceffects/swptx.h"

#include "data/parser.h"
#include "gfx/texture.h"
#include "swptx/birth.h"
#include "swptx/system.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "mcgame/car.h"
#include "mcgame/carsim.h"
#include "model/getpivot.h"
#include "vehicle/wheel.h"
#include "vector/sumorder.h"
#include <math.h>


// 0x00513F10
mcSlipstreamEffect::~mcSlipstreamEffect()
{
	gfxReleaseTexture(TrailTexture);
	gfxReleaseTexture(SmokeTexture);
	Smoke->Rule->Release();
	if (Smoke)
		SWPTX->Remove(Smoke);
}

// 0x00513F50
void mcSlipstreamEffect::FileIO(datParser &parser)
{
	parser.AddValue("smokeSize", &SmokeSize);
	parser.AddValue("smokeStartColor", &SmokeStartColor);
	parser.AddValue("smokeEndColor", &SmokeEndColor);
}

// 0x00513FA0
void mcSlipstreamEffect::Reset()
{
	Alpha = 0.0f;
	Smoke->Reset();
}

// 0x00513FC0
void mcSlipstreamEffect::Init(vehCarSim *carSim)
{
	CarSim = carSim;
	Smoke = SWPTX->Add("tune/effects/burnout", NumParticles);
	Unknown118 = 0;
	TrailTexture = 0;
	TrailTexture = gfxGetTexture("fx_smoke_turbocharge", true, 0);
	SmokeTexture = 0;
	SmokeTexture = gfxGetTexture("fx_smoke_particle", true, 0);
	if (SmokeTexture)
		Smoke->Rule->SetTexture(SmokeTexture, 1, 1);
	Unknown11C = 0;
	Alpha = 0.0f;
}

// 0x00514050
void mcSlipstreamEffect::AddTrail(const Matrix34 &matrix)
{
	Trails[NumTrails].Set(matrix);
	NumTrails++;
}

// 0x005140C0
void mcSlipstreamEffect::SetAlpha(float alpha)
{
	if (alpha < 0.0f)
		Alpha = 0.0f;
	else if (alpha > 1.0f)
		Alpha = 1.0f;
	else
		Alpha = alpha;
}


// 0x00514110
void mcSlipstreamEffect::UpdateSmoke()
{
	if (!SWPTX->Birth)
		return;

	if (CarSim->IsBurningOut)
		BurnoutTime = 0.034f;
	BurnoutTime -= datTimeManager::GetSeconds();

	phInertialCS *ics = CarSim->GetICS();
	Vector3 center;
	center.Set(ics->Matrix.d);
	if (CarSim->DrivetrainType == vehChassis::DRIVETRAIN_FRONT)
		center.Subtract(ics->Matrix.c * 2.5f);
	Vector3 velocity;
	ics->GetLocalVelocity(CarSim->WheelFrontLeft->WheelMatrix.d, velocity, 0);
	float age = fabsf(BurnoutTime - 0.034f);
	if (age > 1.0f)
		age = 1.0f;
	float amount = (1.0f - age) * 0.5f;
	float speed = velocity.Mag();
	float factor = speed * 0.1f;
	if (speed > 10.0f) {
		factor = 1.0f;
		velocity.Scale(10.0f / speed);
	}
	if (amount > 0.0f) {
		for (int i = 0; i < NumParticles; i++) {
			swPtxParticle *particle = Smoke->GetParticle(i);
			float distance = (center - particle->Position).Mag();
			if (distance < 2.0f)
				particle->Velocity.Lerp((1.0f - distance * 0.5f) * factor, particle->Velocity, velocity);
		}
	}

	if (BurnoutTime <= 0.0f)
		return;
	if (Unknown118 == 0) {
		vehWheel *left, *right;
		Vector3 offset;
		offset.Set(-0.1f, -0.5f, 0.3f);
		Transform3x3InOrder<231, 132, 132>(offset, offset, CarSim->GetInst()->Matrix);
		Vector3 position;
		position.Set(0.0f, 0.0f, 0.0f);
		if (CarSim->WheelCount == 4) {
			if (CarSim->DrivetrainType == vehChassis::DRIVETRAIN_REAR || CarSim->DrivetrainType == vehChassis::DRIVETRAIN_ALL) {
				left = CarSim->WheelBackLeft;
				right = CarSim->WheelBackRight;
				TransformInOrder<231, 132, 132>(position, position, CarSim->Wheels[2].WheelMatrix);
			} else if (CarSim->DrivetrainType == vehChassis::DRIVETRAIN_FRONT) {
				left = CarSim->WheelFrontLeft;
				right = CarSim->WheelFrontRight;
				TransformInOrder<231, 132, 132>(position, position, CarSim->Wheels[0].WheelMatrix);
			} else {
				left = 0;
				right = 0;
			}
		} else if (CarSim->WheelCount == 2) {
			left = right = CarSim->WheelBackLeft;
			TransformInOrder<231, 132, 132>(position, position, CarSim->Wheels[1].WheelMatrix);
		} else {
			left = 0;
			right = 0;
		}
		position.Add(offset);
		Vector3 wheelVelocity;
		CarSim->GetICS()->GetLocalFilteredVelocity2(position, wheelVelocity);
		TextureOffset = fmodf((datTimeManager::GetSeconds() * 0.025f) * sqrtf((wheelVelocity.x * wheelVelocity.x + wheelVelocity.y * wheelVelocity.y) + wheelVelocity.z * wheelVelocity.z) + TextureOffset, 1.0f);
		CarSim->GetICS()->GetLocalFilteredVelocity2(position, wheelVelocity);

		Matrix34 leftMatrix;
		leftMatrix = left->WheelMatrix;
		Matrix34 rightMatrix;
		rightMatrix = right->WheelMatrix;
		rightMatrix.a.Scale(-1.0f);
		bool isBike = false;
		if (CarSim->IsBike())
			isBike = true;
		Vector3 slip;
		CarSim->GetICS()->GetLocalVelocity(left->Center, slip, 0);
		float births = slip.Mag() * datTimeManager::GetSeconds() * (1.0f / 30.0f);
		if (births < 0.5f)
			births = 0.5f;
		births += BirthCount;
		int count = (int)births;
		BirthCount = births - count;
		while (count > 0) {
			Vector3 point;
			point.Set(0.0f, -left->Radius, 0.0f);
			if (!isBike)
				point.RotateX(LocalRandom.frand() * (PI * 2.0f));
			TransformInOrder<132, 231, 231>(point, point, left->WheelMatrix);
			Smoke->Position = point;
			Smoke->BirthRotated(1, leftMatrix);
			Vector3 point2;
			point2.Set(0.0f, -right->Radius, 0.0f);
			if (!isBike)
				point2.RotateX(LocalRandom.frand() * (PI * 2.0f));
			{
				Vector3 before(point2);
				point2.x = ((before.x * right->WheelMatrix.a.x + before.z * right->WheelMatrix.c.x) + before.y * right->WheelMatrix.b.x) + right->WheelMatrix.d.x;
				point2.y = ((before.y * right->WheelMatrix.b.y + before.z * right->WheelMatrix.c.y) + before.x * right->WheelMatrix.a.y) + right->WheelMatrix.d.y;
				point2.z = ((before.y * right->WheelMatrix.b.z + before.z * right->WheelMatrix.c.z) + before.x * right->WheelMatrix.a.z) + right->WheelMatrix.d.z;
			}
			Smoke->Position = point2;
			Smoke->BirthRotated(1, rightMatrix);
			count--;
		}
	}
	Unknown118++;
	if (Unknown118 == 7)
		Unknown118 = 0;
}

// 0x00514780
mcSlipstreamEffect::mcSlipstreamEffect()
{
	Smoke = 0;
	BurnoutTime = 0.0f;
	BirthCount = 0.0f;
	AlwaysOn = false;
	NumTrails = 0;
	TrailTexture = 0;
	SmokeTexture = 0;
	SmokeStartColor.Set(0.5f, 0.5f, 0.54f, 0.96f);
	SmokeEndColor.Set(0.0f, 0.0f, 0.46f, 0.2f);
	SmokeSize = 0.2f;
	for (int i = 0; i < MaxTrails; i++)
		Next[i] = 0;
	TextureOffset = 0.0f;
	Unknown0D7C = 0;
	TrailLength = 32;
}

// 0x00514810
void mcSlipstreamEffect::LoadModels(const char *carName)
{
	Matrix34 matrix;
	char pivot[32];
	for (int i = 0; i < MaxTrails; i++) {
		formatf(pivot, sizeof(pivot), "smoke%d", i);
		if (PivotExists(carName, pivot)) {
			GetPivot(matrix, carName, pivot);
			AddTrail(matrix);
		}
	}

	char name[64];
	int count = 0;
	for (int i = 0; i < MaxTrails; i++) {
		formatf(name, sizeof(name), "%s_smoke_turbocharge%d_H", carName, i);
		Models[count] = gfxGetModel("model", name, 0, 0x142);
		if (Models[count])
			count++;
	}
	NumModels = count;
	for (int i = 0; i < NumModels; i++) {
		float smallest = 1000000.0f;
		Vector3 &point = ModelPoints[i];
		for (int j = 0; j < Models[i]->GetVertexCount(); j++) {
			Vector3 position;
			Models[i]->GetVertex(position, j);
			if (position.z < smallest)
				point = position;
		}
	}
}


// 0x00514960
void mcSlipstreamEffect::Update(mcSlipstreamEffect *effect)
{
	UpdateSmoke();
	Unknown11C++;
	Vector3 position;
	for (int i = 0; i < NumTrails; i++) {
		position = Trails[i].d;
		position.Dot(*CarSim->Collider->Matrix);
		Positions[i][Next[i]].Set(position);
		Next[i]++;
		if (Next[i] >= TrailLength)
			Next[i] = 0;
	}
	Vector3 velocity;
	CarSim->GetICS()->GetLocalFilteredVelocity2(position, velocity);
	float speed = velocity.Mag();
	TextureOffset = fmodf(speed * datTimeManager::GetSeconds() * 0.025f + TextureOffset, 1.0f);
	Unknown0D7C = effect;
}


static unsigned int TrailColors[mcSlipstreamEffect::MaxTrailLength];	// 0x006C2428

// 0x00514AE0
void mcSlipstreamEffect::Draw()
{
	carSSTurbo *turbo = CarSim->SSTurbo;
	if (turbo->Follower && turbo->Follower->IsOpponent && turbo->Car && turbo->Car->IsOpponent)
		return;
	if (AlwaysOn)
		Alpha = 1.0f;
	if (TrailLength < 4)
		return;
	if (Alpha < 0.01f)
		return;

	gfxRenderState::Default();
	gfxRenderState::SetCull(gfxCullClockwise);
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	Vector3 up;
	up.Scale((const Vector3 &)camera.b, SmokeSize);
	Vector3 side;
	side.Scale((const Vector3 &)camera.a, SmokeSize);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetTexture(TrailTexture);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	bool lighting = gfxRenderState::GetLighting();
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetLighting(false);

	float step = -1.0f / TrailLength;
	Vector4 start;
	start.Set(SmokeStartColor);
	start.w *= Alpha;
	Vector4 change;
	change.x = (SmokeEndColor.x - start.x) / TrailLength;
	change.y = (SmokeEndColor.y - start.y) / TrailLength;
	change.z = (SmokeEndColor.z - start.z) / TrailLength;
	change.w = (SmokeEndColor.w - start.w) / TrailLength;
	Vector4 color;
	color = start;
	float offset = TextureOffset;
	for (int i = 0; i < TrailLength; i++) {
		TrailColors[i] = PackColor(color);
		offset += step;
		color.Add(change);
		if (color.w < 0.0f)
			color.w = 0.0f;
	}

	for (int i = 0; i < NumTrails; i++) {
		vglBegin(gfxTriangleStrip, TrailLength * 2);
		vglColor4f(start.x, start.y, start.z, 0.0f);
		int index = Next[i] - 1;
		for (int j = 0; j < TrailLength; j++) {
			if (index < 0)
				index = TrailLength - 1;
			vglTexCoord2f(offset, 0.0f);
			vgl_VERTEX_VCT1(Positions[i][index] + up);
			vglTexCoord2f(offset, 1.0f);
			vgl_VERTEX_VCT1(Positions[i][index] - up);
			index--;
			vglColor(TrailColors[j]);
		}
		vglEnd();

		vglBegin(gfxTriangleStrip, TrailLength * 2);
		vglColor4f(start.x, start.y, start.z, 0.0f);
		index = Next[i] - 1;
		for (int j = 0; j < TrailLength; j++) {
			if (index < 0)
				index = TrailLength - 1;
			vglTexCoord2f(offset, 0.0f);
			vgl_VERTEX_VCT1(Positions[i][index] + side);
			vglTexCoord2f(offset, 1.0f);
			vgl_VERTEX_VCT1(Positions[i][index] - side);
			index--;
			vglColor(TrailColors[j]);
		}
		vglEnd();
	}

	gfxRenderState::SetFog(true);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::SetBlendSet(blendSet, 128);
	gfxRenderState::SetLighting(lighting);
}

