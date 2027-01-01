// The file name TrainSegment.cpp is in the exe. The names in it are ours.
#include "mcai/train.h"

#include "core/new.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mceffects/carreflection.h"
#include "mclevel/glows.h"
#include "mclevel/level.h"
#include "mclevel/light.h"
#include "ph/bound.h"
#include "ph/level.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"
#include "vector/vector2.h"


float TrainSegmentGap = 0.73f;                           // 0x00662D68, between two carriages

// 0x004F6FB0
mcTrainSegment::mcTrainSegment()
{
	Inst = 0;
	TrainType = 0;
	Sound = 0;
	ReverseDraw = false;
}

// 0x004F6FF0
const Vector3 &mcTrainSegment::GetPosition()
{
	return Matrix.d;
}

// 0x004F7000, merged with mcTriggerMgr::Init
const Vector3 &mcTrainSegment::GetCenter()
{
	return GetPosition();
}

// 0x004F7010
float mcTrainSegment::GetRadius()
{
	return HalfLength;
}

// 0x004F7020
int mcTrainSegment::Virtual14()
{
	return 5;
}

// 0x004F7030
void mcTrainSegment::UpdateMatrix()
{
	Matrix.Set(Inst->Matrix);
	Matrix.d.AddScaled(Matrix.c, -GetRadius());
}

// 0x004F70B0
void mcTrainSegment::AddToLevel()
{
	PHLEVEL->AddStaticObject(Inst, false);
	PHLEVEL->UpdateObject(Inst->LevelIndex);
	UpdateMatrix();
	RAILNETWORK->Obstacles->Update(this);
}

// 0x004F7100
void mcTrainSegment::RemoveFromLevel()
{
	if (Inst->LevelIndex != phInst::NoLevelIndex)
		PHLEVEL->DeleteObject(Inst->LevelIndex);
	RAILNETWORK->Obstacles->Remove(this);
}

// 0x004F7140
void mcTrainSegment::Shutdown()
{
	TrainType = 0;
	RemoveFromLevel();
	delete Inst;
	Inst = 0;
	delete Sound;
	Sound = 0;
}

// 0x004F7180
float mcTrainSegment::GetSpace()
{
	float space = TrainSegmentGap;
	space += GetRadius() * 2.0f;
	return space;
}

// 0x004F71A0
void mcTrainSegment::Update()
{
	PHLEVEL->UpdateObject(Inst->LevelIndex);
	UpdateMatrix();
	RAILNETWORK->Obstacles->Update(this);
	if (Sound) {
		Sound->SetPosition(Inst->Matrix.d);
		if (Sound->IsIdle())
			Sound->Play();
	}
}

// 0x004F7210
void mcTrainSegment::Draw(int pass)
{
	Vector4 sphere(GetObstacleMatrix().d.x, GetObstacleMatrix().d.y, GetObstacleMatrix().d.z, GetRadius() + 0.5f);
	if (!gfxPipeline::m_Viewport->TestSphere(sphere) && pass != 0x40)
		return;

	Matrix34 reversed;
	if (ReverseDraw) {
		// The other way round, at the same place.
		reversed.MakeRotateY(PI);
		reversed.d.Zero();
		reversed.d.Scale(reversed.c, TrainType->GetHalfLength() * 2.0f);
		reversed.Dot(Inst->Matrix);
		gfxRenderState::SetWorld(reversed);
	} else {
		gfxRenderState::SetWorld(Inst->Matrix);
	}

	bool lighting = gfxRenderState::GetLighting();
	gfxRenderState::SetLighting(true);
	mcLight::TurnOffAll();
	LEVEL->GetVehicleLight(Inst->Matrix.d);
	LEVEL->GetLight(Inst->Matrix.d, 1.0f, 1);
	Vector4 light = LEVEL->FUN_00519330(4, Inst->Matrix.d);
	light.Set(light.x + 0.1f, light.y + 0.1f, light.z + 0.1f, light.w);
	gfxRenderState::SetAmbient(PackColor(light));
	mcCarReflection::Begin(mcCarReflection::MODE_WINDOWS);
	TrainType->Models[mcTrainType::MODEL_BODY]->Draw(TrainType->Models[mcTrainType::MODEL_BODY]->Shaders, 0);
	mcCarReflection::End();
	gfxRenderState::SetAmbient(0xffffffff);
	if (TrainType->Models[mcTrainType::MODEL_HEADLIGHTS])
		TrainType->Models[mcTrainType::MODEL_HEADLIGHTS]->Draw(TrainType->Models[mcTrainType::MODEL_HEADLIGHTS]->Shaders, 0);

	if (TrainType->HasGlow) {
		Matrix34 glow;
		glow = TrainType->Glow;
		if (ReverseDraw)
			glow.Dot(reversed);
		else
			glow.Dot(Inst->Matrix);
		GLOWS->AddGlow(glow, Vector4(1.0f, 1.0f, 1.0f, 1.0f), 1.5f, true, glowInstance::STAR | glowInstance::SOFT_GLOW | glowInstance::STRIPE,
			2.0f, 10.0f, Inst->Matrix.d.y);
	}
	gfxRenderState::SetLighting(lighting);
}

// 0x004F74A0
void mcTrainSegment::SetSound(const char *name)
{
#line 250 "TrainSegment.cpp"
	Sound = NEW snd3DControl(name);
	Sound->SetRadius(20.0f, 110.0f);
	Sound->SetGroup(AUDIOMGR->TrafficGroup);
}

// 0x004F7500
void mcTrainSegment::SetSoundSpeed(float speed)
{
	if (Sound)
		Sound->SetFrequency(speed * (1.0f / 70.0f) + 0.5f);
}

// 0x004F7530
void mcTrainSegment::SetVelocity(const Vector3 &velocity)
{
	Inst->Velocity = velocity;
}

// 0x004F7550
const Vector3 &mcTrainSegment::GetVelocity()
{
	return Inst->Velocity;
}

// 0x004F7560
float mcTrainSegment::GetSize(Vector2 &size)
{
	size.x = TrainType->HalfWidth;
	size.y = TrainType->GetHalfLength();
	return GetRadius();
}

// 0x004F75A0
mcTrainInst::mcTrainInst()
{
	Velocity.Zero();
	LastMatrix.Identity();
}

// 0x004F75F0
int mcTrainInst::GetType() const
{
	return 12;
}

// 0x004F7600
float mcTrainInst::Virtual20() const
{
	return -1.0f;
}

// 0x004F7610
void mcTrainInst::GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const
{
	velocity.Set(Velocity);
}

// 0x004F7640
const Matrix34 &mcTrainInst::GetMatrix() const
{
	return LastMatrix;
}

// 0x004F7670
mcTrainSegment::~mcTrainSegment()
{
	Shutdown();
}

// 0x004F76A0
void mcTrainSegment::Init(mcTrainType *type)
{
	Unlink();
	Type = type;
	TrainType = type;
#line 54 "TrainSegment.cpp"
	Inst = NEW mcTrainInst;
	Inst->SetArchetype(TrainType->Archetype);
	Inst->Matrix.Identity();
	PHLEVEL->AddStaticObject(Inst, false);
	RAILNETWORK->Obstacles->Update(this);
	Matrix.Set(Inst->Matrix);
	phBound *bound = Inst->Archetype->Bound;
	HalfLength = (bound->Max.z - bound->Min.z) * 0.5f;
}

// 0x004F77B0
void mcTrainSegment::Reset()
{
	RemoveFromLevel();
	AddToLevel();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcTrainSegment::DrawDebug()
{
}
