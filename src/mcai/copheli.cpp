// The file name, aiCopHeli and UpdatePosition are in the messages of the exe, the other names are ours.
#include "mcai/copheli.h"

#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "gfx/light.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mceffects/mcspotlight.h"
#include "mcgame/car.h"
#include "mcgame/controlledambient.h"
#include "mcgame/racebase.h"
#include "mcgame/racer.h"
#include "mclevel/glows.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "snd_control/bank.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"
#include "vector/vector2.h"


float aiCopHelicopter::FlightHeight = 40.0f;                       // over the target
float aiCopHelicopter::MaxLightRadius = 7.0f;
float aiCopHelicopter::MinLightRadius = 2.0f;
float aiCopHelicopter::FindRadius = 1.5f;                          // around the light: who comes closer is seen
float aiCopHelicopter::SwingSpeed = 1.5f;
float aiCopHelicopter::MinDistance = 10.0f;                        // from the target
float aiCopHelicopter::MaxDistance = 30.0f;
float aiCopHelicopter::Acceleration = 2.1f;
float aiCopHelicopter::TargetAcceleration = 0.3f;
float aiCopHelicopter::MaxHeightDifference = 5.0f;                 // between the light and a racer, for example on a bridge
float aiCopHelicopter::LoseDistance = 20.0f;
float aiCopHelicopter::Drag = 0.005f;
Vector4 aiCopHelicopter::GroundColor(1.0f, 1.0f, 1.0f, 1.0f);
Vector4 aiCopHelicopter::BeamColor(1.0f, 1.0f, 1.0f, 1.0f);

// What a race file says about a helicopter.
class aiHelicopterAmbient : public mcControlledAmbient {
public:
	virtual void Load(datBaseTokenizer &tokenizer);
	virtual void LoadProperties(datBaseTokenizer &tokenizer);
};

// 0x004AD810
void aiHelicopterAmbient::Load(datBaseTokenizer &tokenizer)
{
	mcControlledAmbient::Load(tokenizer, "Helicopter", "NumHelicopterPathNode");
}

// 0x004AD830
void aiHelicopterAmbient::LoadProperties(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("Properties");
	PathType = LoadPathType(tokenizer);
	Unknown82 = tokenizer.GetInt() > 0;
	Unknown81 = tokenizer.GetInt() > 0;
	Speed = tokenizer.GetFloat();
	SameSpeed = tokenizer.GetInt() > 0;
	Unknown84 = tokenizer.CheckIToken("HeliSearching") != false;
}

// 0x004AD8C0
void aiCopHelicopter::SetPosition(const Vector3 &position)
{
	Position.Set(position);
	LastHeight = Position.y;
	Direction.Set(0.0f, 0.0f, 1.0f);
	Speed = 1.0f;
	Target.Set(Position);
	Target.y = 0.0f;
	Target.x -= MinDistance;
	TargetVelocity.Zero();
	Rail = 0;
	Fraction = 0.0f;
	SwingAngle = 0.0f;
	Start = Target;
	LightPosition.Set(Target);
}

// 0x004AD960
void aiCopHelicopter::FindRail()
{
	Start = Target;
	int index = RAILNETWORK->FindRail(Position);
	if (index < 0) {
		Rail = 0;
		return;
	}
	Rail = RAILNETWORK->GetRail(index);
	Fraction = 0.0f;
}

// 0x004AD9B0
void aiCopHelicopter::UpdateLength()
{
	if (Path->Ambient && !Path->IsAtEnd()) {
		InvLength = Start.Dist(Path->GetTarget());
		if (InvLength < 0.0001f)
			InvLength = 1.0f;
		InvLength = 1.0f / InvLength;
	}
}

// 0x004ADA20
bool aiCopHelicopter::FollowRacer()
{
	if (fabsf(HitPosition.y - Pursuit.Racer->GetObstacleMatrix().d.y) > MaxHeightDifference) {
		if (Pursuit.Racer->GetPosition().FlatDist2(LightPosition) > LoseDistance * LoseDistance) {
			Pursuit.Racer = 0;
			Pursuit.Clear();
			State = STATE_RAILS;
			FindRail();
		}
	} else {
		Rail = 0;
		Target = Pursuit.Racer->GetPosition();
		TargetVelocity.Set(Pursuit.Racer->GetVelocity());
		Target.AddScaled(TargetVelocity, 0.025f);
		SwingRadius = 4.0f;
	}
	return true;
}

// 0x004ADB30
bool aiCopHelicopter::UpdateLight()
{
	SwingAngle += datTimeManager::GetSeconds() * SwingSpeed;
	if (SwingAngle > 1000.0f)
		SwingAngle = 0.0f;
	LightPosition.Set(Target);
	Vector3 swing(Mul(sin(SwingAngle), SwingRadius), 0.0f, Mul(cos(SwingAngle), SwingRadius));
	float radius = SwingRadius * 0.3f;
	Vector3 wobble(Mul(sin(SwingAngle * 3.0f), radius), 0.0f, Mul(cos(SwingAngle * 1.8f), radius));
	LightPosition.Add(swing);
	LightPosition.Add(wobble);
	return true;
}

// 0x004ADC20
void aiCopHelicopter::Fly()
{
	float seconds = datTimeManager::GetSeconds();
	Vector2 target(Target.x, Target.z);
	Vector2 position(Position.x, Position.z);
	Vector2 toTarget(target.x - position.x, target.y - position.y);
	Vector3 oldPosition = Position;
	float distance = sqrtf(toTarget.Mag2());
	toTarget.Scale(1.0f / distance);

	Vector2 velocity(Direction.x, Direction.z);
	velocity.Scale(Speed);
	velocity.AddScaled(toTarget, Acceleration * distance * seconds);
	velocity.x += TargetAcceleration * TargetVelocity.x * seconds;
	velocity.y += TargetAcceleration * TargetVelocity.z * seconds;
	Vector2 newPosition;
	newPosition.x = velocity.x * seconds + oldPosition.x;
	newPosition.y = velocity.y * seconds + oldPosition.z;

	// Not too close to the target and not too far away.
	float minDistance = MinDistance;
	float maxDistance = MaxDistance;
	float radius;
	mcAutoCopNode *area = aiCopMgr::FindRespawnImmuneArea(Vector3(newPosition.x, 0.0f, newPosition.y), radius);
	if (area) {
		target.x = area->Position.x;
		target.y = area->Position.z;
		minDistance = radius;
		maxDistance = radius + 1.0f;
	}
	Vector2 offset(newPosition.x - target.x, newPosition.y - target.y);
	distance = sqrtf(offset.Mag2());
	if (distance < minDistance) {
		Unknown24 = Max(Unknown24 - 1, 0);
		offset.Scale(minDistance / distance);
	} else if (distance > maxDistance) {
		offset.Scale(maxDistance / distance);
		Unknown24++;
	}

	if (!Pursuit.Racer && Path && !Path->IsAtEnd()) {
		float height = Path->GetHeightOffset();
		if (height != -1.0f)
			Height = (height - LastHeight) * Fraction + Target.y + LastHeight;
	} else {
		Height = (FlightHeight + Target.y - Position.y) * datTimeManager::GetSeconds() * 0.333f + Position.y;
	}
	Position.Set(target.x, Height, target.y);
	Position.x += offset.x;
	Position.z += offset.y;

	Direction.Subtract(Position, oldPosition);
	Speed = Direction.Mag();
	Direction.Scale(1.0f / Speed);
	Speed /= seconds;
	Speed -= Drag * Speed;
	Speed = Clamp(Speed, 5.0f, 200.0f * MPH);
}

// 0x004ADF60
bool aiCopHelicopter::NextRail()
{
	unsigned short count = 0;
	aiRail *rail = RAILNETWORK->GetRails(Rail->EndNode, count);
	if (!count)
		return false;
	Rail = rail;
	return true;
}

// 0x004ADFA0
void aiCopHelicopter::Draw()
{
	Matrix34 matrix;
	matrix.d = Position;
	matrix.c = Direction;
	matrix.b.Set(0.0f, 1.0f, 0.0f);
	matrix.a.Cross(matrix.c, matrix.b);
	matrix.a.Normalize();
	matrix.c.Cross(matrix.b, matrix.a);
	const float maxSpeed = 250.0f * MPH;
	float fraction = Speed * (1.0f / maxSpeed);
	matrix.Rotate(matrix.a, fraction * 0.75f);	// leans forward

	bool zTest = gfxRenderState::GetZTestEnable();
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxRenderState::SetZTestEnable(true);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetLighting(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::DisableAllLights();
	gfxLight light;
	light.Direction = LightEnd - Position;
	light.Direction.Normalize();
	light.Direction.Scale(-1.0f);
	light.Diffuse.Set(0.1f, 0.1f, 0.3f, 1.0f);
	gfxRenderState::SetAmbient(0xff000000);
	gfxRenderState::SetLight(0, &light);
	gfxRenderState::LightEnable(0, true);
	if (Model)
		Model->Draw(matrix);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::SetZTestEnable(zTest);
}


// 0x004AE200
void aiCopHelicopter::DrawLight()
{
	if (!Enabled)
		return;
	Matrix34 matrix;
	matrix.Identity();
	matrix.LookAt(Position, LightEnd);
	Matrix34 lightMatrix = matrix;
	matrix.a.Scale(20.0f);
	matrix.b.Scale(20.0f);
	matrix.c.Scale(100.0f);

	Vector3 beam;
	beam = LightEnd - Position;
	beam.Scale(HitFraction);
	float length = beam.Length();
	float width = length * 0.1f;
	Vector3 camera = (const Vector3 &)gfxRenderState::GetCamera().d;

	// The beam from the side: a picture that turns to the camera.
	Matrix34 glow;
	glow.b = LightEnd - Position;
	glow.b.Normalize();
	glow.c = camera;
	glow.a.Cross(glow.b, glow.c);
	glow.c.Cross(glow.b, glow.a);
	glow.Normalize();
	glow.d = Position;
	gfxRenderState::SetWorld(glow);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 0x80);
	gfxRenderState::SetTexture(GlowTexture);
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxRenderState::SetZWriteEnable(false);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(BeamColor);
	float side = length * (0.4f / 3.0f);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(-side, 0.0f, 0.0f);
	vglTexCoord2f(0.0f, 1.0f - HitFraction);
	vgl_VERTEX_VCT1(-side, length, 0.0f);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(side, 0.0f, 0.0f);
	vglTexCoord2f(1.0f, 1.0f - HitFraction);
	vgl_VERTEX_VCT1(side, length, 0.0f);
	vglEnd();
	gfxRenderState::SetZWriteEnable(zWrite);
	GLOWS->DrawBeam(lightMatrix, GroundColor);

	Matrix34 cone;
	cone.c = lightMatrix.c;
	cone.d = lightMatrix.d;
	cone.a.Cross(cone.c, HitNormal);
	cone.b.Cross(HitNormal, cone.a);
	cone.b.Normalize();
	cone.a.Normalize();
	cone.a.Scale(width * 2.0f);
	cone.b.Scale(width * 2.0f);
	cone.c.Scale(length + 0.25f);
	Beam->Width = width;
	Beam->Length = length;
	Beam->Add(cone, 0);
}

// 0x004AE8E0
void aiCopHelicopter::Load(datBaseTokenizer &tokenizer)
{
	Ambient->Load(tokenizer);
	Path->Init(Ambient);
	State = STATE_PATH;
	UpdateLength();
}

// 0x004AE920
void aiCopHelicopter::Enable()
{
	Enabled = true;
}

// 0x004AE950
aiCopHelicopter::~aiCopHelicopter()
{
	delete Sound;
	BANKMGR->Unload("helicopter");
	if (Beam) {
		delete Beam;
		Beam = 0;
	}
	gfxReleaseTexture(GlowTexture);
	gfxReleaseModel(Model);
	delete Ambient;
	Ambient = 0;
	delete Path;
	Path = 0;
}


// 0x004AE9F0
void aiCopHelicopter::Search()
{
	if (Pursuit.Racer) {
		if (!CalledCops) {
			aiCopMgr::CallCops(0, &Pursuit);
			CalledCops = true;
		} else {
			AUDIOMGR->FUN_0052b3e0(true);
		}
	} else {
		for (int i = 0; i < RACERS->Count; i++) {
			mcRacer *racer = RACERS->Racers[i];
			if (racer) {
				const Vector3 &position = racer->Car->GetSim()->GetICS()->GetMatrix().d;
				if (fabsf(position.y - HitPosition.y) < MaxHeightDifference) {
					float dx = position.x - LightPosition.x;
					float dz = position.z - LightPosition.z;
					float radius = FindRadius + LightRadius;
					if (dx * dx + dz * dz < radius * radius) {
						Pursuit.Racer = racer;
						Pursuit.Level = 0;
						AUDIOMGR->FUN_0052b280(0);
						AUDIOMGR->FUN_0052b3b0(true);
						CalledCops = false;
					}
				}
			}
		}
	}

	LightEnd = LightPosition;
	LightEnd.Subtract(Position);
	LightEnd.Scale(1.25f);
	LightEnd.Add(Position);
	phSegment up;
	up.Set(LightEnd, Position);
	phSegment down;
	down.Set(Position, LightEnd);
	bool found = false;
	HitFraction = 2.0f;
	phIntersection intersection;
	if (PHLEVEL->TestSegment(&up, &intersection, 0, 0x11)) {
		HitPosition = intersection.Position;
		HitFraction = 1.0f - intersection.Distance;
		found = true;
	}
	if (PHLEVEL->TestSegment(&down, &intersection, 0, 0x11) && intersection.Distance < HitFraction) {
		HitPosition = intersection.Position;
		HitFraction = intersection.Distance;
		HitNormal = intersection.Normal;
	} else if (!found) {
		HitPosition = Target;
		HitFraction = 1.0f;
		HitNormal.Set(0.0f, 1.0f, 0.0f);
	}
}

// 0x004AECE0
void aiCopHelicopter::ReturnToPath()
{
	Start = Target;
	Path->GoToNearest(Start);
	UpdateLength();
	Fraction = 0.0f;
}

// 0x004AED20
bool aiCopHelicopter::UpdatePosition()
{
	Fraction += 0.1f / (Rail->Length * 0.1f);
	if (Fraction >= 1.0f) {
		if (NextRail()) {
			Start = Target;
			Fraction = 0.0f;
		} else {
			Errorf("aiCopHeli:UpdatePosition - ran to end of rail");
			Fraction = 1.1f;
		}
	}
	Target.Lerp(Fraction, Start, RAILNETWORK->GetNode(Rail->EndNode)->Position);
	TargetVelocity.Zero();
	return true;
}

// 0x004AEDE0
void aiCopHelicopter::SetState(int state)
{
	State = state;
	switch (state) {
	case STATE_PATH:
		ReturnToPath();
		break;
	case STATE_RAILS:
		FindRail();
		break;
	}
}

// 0x004AEE00
bool aiCopHelicopter::UpdatePath()
{
	if (Path && !Path->IsAtEnd()) {
		float seconds = datTimeManager::GetSeconds();
		float distance = Path->GetSpeed() * seconds * MPH;
		Fraction += distance * InvLength;
		if (Fraction >= 1.0f) {
			Start = Target;
			LastHeight = Height;
			Path->Next();
			Fraction = 0.0f;
			UpdateLength();
		}
		if (!Path->IsAtEnd())
			Target.Lerp(Fraction, Start, Path->GetTarget());
		return true;
	}
	SetState(STATE_RAILS);
	return false;
}

// 0x004AEEF0
void aiCopHelicopter::Reset()
{
	Position.Zero();
	Position.y += FlightHeight;
	SetPosition(Position);
	LastHeight = Height = Position.y;
	LightRadius = (MaxLightRadius + MinLightRadius) * 0.5f;
	CalledCops = false;
	Pursuit.Clear();
	Enabled = true;
	if (Path) {
		Path->Reset();
		if (Path->Ambient)
			SetPosition(Path->GetStart());
		UpdateLength();
		if (Ambient->Unknown82)
			Enabled = false;
		State = STATE_PATH;
	} else {
		Rail = 0;
		InvLength = 1.0f;
		SetState(STATE_RAILS);
	}
}

// 0x004AEFB0
void aiCopHelicopter::UpdateTarget()
{
	LastTargetVelocity.Set(TargetVelocity);
	if (Pursuit.Racer) {
		FollowRacer();
		return;
	}
	switch (State) {
	case STATE_PATH:
		UpdatePath();
		break;
	case STATE_RAILS:
		UpdatePosition();
		break;
	}
	SwingRadius = 7.0f;
}

// 0x004AF010
aiCopHelicopter::aiCopHelicopter()
{
	Ambient = NEW aiHelicopterAmbient;
	Path = NEW mcControlledPath;
	Reset();
	Beam = NEW mcSpotlightBeam;
	float length = FlightHeight * 2.0f;
	Beam->Init(length * 0.1f, length, 32, 4, "searchlight");
	ConeModel = gfxGetModel("searchlight_cone", 0, 0x112);
	if (ConeModel) {
		gfxReleaseModel(Beam->Model);
		Beam->Model = ConeModel;
	}
	Model = gfxGetModel("heli", 0, 0x112);
	Unknown24 = 0;
	Beam->ResetLayers();
	Beam->Unknown008 = false;
	GlowTexture = gfxGetTexture("fx_glowcone", true, false);
	BeamColor.Set(0.52f, 0.6f, 1.0f, 0.26f);
	GroundColor.Set(0.52f, 0.6f, 1.0f, 1.0f);
	BANKMGR->Load("helicopter", sndBank::Samples, false, false);
	Sound = NEW snd3DControl("helicopter:helicopter");
	Sound->SetGroup(AUDIOMGR->TrafficGroup);
	Sound->SetRadius(80.0f, 240.0f);
	Height = FlightHeight;
	LastHeight = FlightHeight;
	State = STATE_RAILS;
	FindRail();
}

// 0x004AF240
void aiCopHelicopter::Move()
{
	UpdateTarget();
	Fly();
	if (!UpdateLight())
		LoseRacer();
}

// 0x004AF290
void aiCopHelicopter::Update()
{
	if (!Enabled) {
		Sound->Stop();
		return;
	}
	Search();
	Move();
	if (Sound->IsIdle())
		Sound->Play();
	Sound->SetPosition(Position);
}

// This constructor is between the code of the helicopters and that of the hookmen.
// 0x004AF2F0
mcAutoCopNode::mcAutoCopNode()
{
	Radius2 = 1.0f;
	Position.Zero();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcAutoCopNode::~mcAutoCopNode()
{
}
