// The file name is ours, see the header.
#include "mcgame/preracecam.h"

#include "core/output.h"
#include "data/timemgr.h"
#include "mcgame/mcdata.h"
#include "data/string.h"
#include "gfx/pipeline.h"


// When the camera jumps farther than this from one frame to the next, there is nothing to smooth.
static const float MaxDistance = 0.5f;
static const float MaxAngle = 0.5f;

// What the largest value in the animations of the camera stands for.
static const float CameraRange = 400.0f;

// 0x00496EA0, a picture of the start of the flight with the name of the race. It is in docs/wip/preracecam.cpp.
void TakeScreenShot();

static bool ScreenShotTaken;                             // 0x00698494

// 0x00496C80
void mcPreRaceCamFilter::Set(float previous, float current, float next)
{
	float scale = 1.0f / (previous + current + next);
	Weights[0] = previous * scale;
	Weights[1] = current * scale;
	Weights[2] = next * scale;
}

// 0x00496CB0
mcPreRaceCamFilter::mcPreRaceCamFilter()
{
	Set(0.5f, 1.0f, 0.5f);
}

// 0x00496CD0
void mcPreRaceCamFilter::Apply(Vector3 &position, Vector3 &angles, const crAnimFrame *const *frames) const
{
	position.Zero();
	angles.Zero();
	for (int i = 0; i < 3; i++) {
		position.AddScaled(frames[i]->GetVector(0), Weights[i]);
		angles.AddScaled(frames[i]->GetVector(1), Weights[i]);
	}
}

// 0x00496DA0
void mcPreRaceCamAnim::Init(crAnimation *animation)
{
	Animation = animation;
	Frame.Init(animation->ValueCount);
}

// 0x00496DC0
void mcPreRaceCamAnim::Skip()
{
	Time = Animation->FrameCount - 1;
}

// 0x00496DE0
bool mcPreRaceCamAnim::IsDone() const
{
	if (Animation->FrameCount - 1 < Time)
		return true;
	return false;
}

// 0x00496E10
const crAnimFrame *mcPreRaceCamAnim::GetFrame(float time) const
{
	return &Animation->Frames[(int)time];
}

// 0x00496E30
int mcPreRaceCamAnim::GetFrameCount() const
{
	return Animation->FrameCount;
}

// 0x00496E40
void mcPreRaceCamAnim::Update()
{
	if (!GAMESTATE->SimulationPaused)
		Time += datTimeManager::GetSeconds() * 30.0f;
}

// 0x00496E60
void mcPreRaceCam::Reset()
{
	State = STATE_STOPPED;
	Camera.Identity();
}


// 0x00496EA0
void TakeScreenShot()
{
	char name[130];
	char dir[40] = "c:\\";
	formatf(name, sizeof(name), "%s%s.bmp", dir, CurrentRace.RaceName);
	RequestScreenShot(name);
}

// 0x00496EF0
void mcPreRaceCam::GetSmoothed(float time, const mcPreRaceCamAnim *animation, Vector3 &position, Vector3 &angles) const
{
	const crAnimFrame *frames[3];
	if (time < 1.0f) {
		frames[0] = animation->GetFrame(time);
		frames[1] = frames[0];
		frames[2] = animation->GetFrame(time + 1.0f);
	} else if (animation->GetFrameCount() - 1 <= time) {
		frames[0] = animation->GetFrame(time - 1.0f);
		frames[1] = animation->GetFrame(time);
		frames[2] = frames[1];
	} else {
		frames[0] = animation->GetFrame(time - 1.0f);
		frames[1] = animation->GetFrame(time);
		frames[2] = animation->GetFrame(time + 1.0f);
	}
	Vector3 currentPosition = animation->GetFrame(time)->GetVector(0);
	Vector3 currentAngles = animation->GetFrame(time)->GetVector(1);
	for (int i = 0; i < 3; i++) {
		float distance = currentPosition.Dist(frames[i]->GetVector(0));
		float angle = currentAngles.Dist(frames[i]->GetVector(1));
		if (distance > MaxDistance || angle > MaxAngle)
			frames[i] = animation->GetFrame(time);
	}
	Filter.Apply(position, angles, frames);
}

// 0x004970B0
bool mcPreRaceCam::IsDone() const
{
	return State == STATE_DONE ? true : false;
}

// 0x004970C0
void mcPreRaceCam::SetPosDir(const Vector3 &position, const Vector3 &direction)
{
	float angle = (float)atan2(-direction.x, -direction.z);
	PosDir.Identity();
	PosDir.RotateY(angle);
	Vector3 offset(position);
	PosDir.d.Add(offset);
}

// 0x00497160
void mcPreRaceCamAnim::Release()
{
	Time = 0.0f;
	crAnimation *animation = Animation;
	if (animation && --animation->RefCount == 0)
		delete animation;
	Animation = 0;
	Unknown18 = 0;
}

// 0x00497190
void mcPreRaceCam::Release()
{
	int count = Animations.GetCount();
	for (int i = 0; i < count; i++)
		Animations[i].Release();
	Animations.Clear();
	Displayf("mcPreRaceCam  got Release");
}

// 0x00497210
void mcPreRaceCam::Start()
{
	State = STATE_FLYING;
	int count = Animations.GetCount();
	for (int i = 0; i < count; i++)
		Animations[i].Start();
}

// 0x00497250
void mcPreRaceCam::GetBlended(const mcPreRaceCamAnim *animation, Vector3 &position, Vector3 &angles) const
{
	float time = animation->Time;
	float part = time - (int)time;
	Vector3 position1, angles1;
	GetSmoothed(time, animation, position1, angles1);
	float next = time + 1.0f;
	if (next < animation->GetFrameCount()) {
		float distance, angle;
		{
			Vector3 currentPosition = animation->GetFrame(time)->GetVector(0);
			Vector3 currentAngles = animation->GetFrame(time)->GetVector(1);
			Vector3 nextPosition = animation->GetFrame(next)->GetVector(0);
			Vector3 nextAngles = animation->GetFrame(next)->GetVector(1);
			distance = currentPosition.Dist(nextPosition);
			angle = currentAngles.Dist(nextAngles);
		}
		if (distance < MaxDistance && angle < MaxAngle) {
			Vector3 position2, angles2;
			GetSmoothed(next, animation, position2, angles2);
			position.Lerp(part, position1, position2);
			angles.Lerp(part, angles1, angles2);
			return;
		}
	}
	Displayf(" Did not Blend frame %f", time);
	position = position1;
	angles = angles1;
}

// 0x004974A0
void mcPreRaceCam::FUN_004974a0()
{
	switch (State) {
	case STATE_FLYING:
		int count = Animations.GetCount();
		if (!ScreenShotTaken && count > 0 && CurrentRace.FlythroughScreenShot) {
			TakeScreenShot();
			ScreenShotTaken = true;
		}
		bool done = true;
		for (int i = 0; i < count; i++) {
			if (!Animations[i].IsDone()) {
				done = false;
				Vector3 position, angles;
				GetBlended(&Animations[i], position, angles);
				position.x *= CameraRange / crAnimation::TranslationRange;
				position.y *= CameraRange / crAnimation::TranslationRange;
				position.z *= CameraRange / crAnimation::TranslationRange;
				Camera.Identity();
				Camera.d.Set(position);
				Camera.FromEulersXYZ(angles);
				if (Animations[i].Transform)
					Camera.Dot(PosDir);
				Animations[i].Update();
			}
		}
		if (done) {
			if (ScreenShotTaken && CurrentRace.FlythroughScreenShot)
				GAMESTATE->Post(mcGameStateBase::REQUEST_QUIT);
			State = STATE_DONE;
		}
		break;
	}
}

// 0x00497610
float mcPreRaceCam::GetLength()
{
	int frames = 0;
	int count = Animations.GetCount();
	for (int i = 0; i < count; i++) {
		int length = Animations[i].GetFrameCount();
		if (length > frames)
			frames = length;
	}
	return frames * (1.0f / 30.0f);
}

// 0x00497760
mcPreRaceCam::mcPreRaceCam()
{
	PosDir.Identity();
	State = STATE_STOPPED;
}

// 0x004977F0
mcPreRaceCam::~mcPreRaceCam()
{
	Displayf("mcPreRaceCam  got destroyed");
}

// 0x00497840
void mcPreRaceCam::SetNumAnimations(int count)
{
	Release();
	Animations.Resize(count);
}

// 0x00497860
void mcPreRaceCam::AddAnimation(const char *name, bool transform)
{
	float range = crAnimation::TranslationRange;
	crAnimation::TranslationRange = CameraRange;
	crAnimation *animation = crAnimation::Create(name, false);
	if (!animation)
		Quitf("%s Animation for pre race camera not found ", name);
	Animations.Append().Init(animation);
	Animations.Last().Transform = transform;
	crAnimation::TranslationRange = range;
}

// 0x00497900
void mcPreRaceCam::Skip()
{
	int count = Animations.GetCount();
	for (int i = 0; i < count; i++)
		Animations[i].Skip();
	FUN_004974a0();
}

// Setting the time to 0. The exe has one copy for this and other functions with the same code.
// 0x00573CA0
void mcPreRaceCamAnim::Start()
{
	Time = 0.0f;
}
