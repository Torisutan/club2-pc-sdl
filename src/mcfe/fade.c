// The file name is ours.
#include "mcfe/fade.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"


// 0x004461D0
mcFeFadeTiming::mcFeFadeTiming()
{
	InitialAnimDelay = 1.0f;
	ShowOrHideAnimLength = 1.0f;
}

// 0x004461E0
void mcFeFadeTiming::FileIO(datParser &parser, const char *name)
{
	char key[100];
	formatf(key, sizeof(key), "%s.InitalAnimDelay", name);
	parser.AddValue(key, &InitialAnimDelay);
	formatf(key, sizeof(key), "%s.ShowOrHideAnimLength", name);
	parser.AddValue(key, &ShowOrHideAnimLength);
}

// 0x00446250
mcFeFade::mcFeFade(const mcFeFadeTiming *timing)
{
	Value = 1.0f;
	Start = 0.0f;
	Duration = 1.0f;
	State = Still;
	Timing = timing;
	SwitchReady = false;
}

// 0x00446280
void mcFeFade::SetTiming(const mcFeFadeTiming *timing)
{
	Timing = timing;
}

// 0x00446290
bool mcFeFade::IsMoving()
{
	return State == Showing || State == Hiding;
}

// 0x004462B0
bool mcFeFade::IsSwitchReady()
{
	return SwitchReady;
}

// 0x004462C0
void mcFeFade::Show(bool atOnce)
{
	float time = datTimeManager::GetElapsedTime();
	State = Showing;
	Duration = Timing->ShowOrHideAnimLength;
	if (atOnce)
		Start = time - Duration;
	else
		Start = time - Duration * Value;
}

// 0x00446300
void mcFeFade::Show()
{
	float time = datTimeManager::GetElapsedTime();
	State = Showing;
	Duration = Timing->ShowOrHideAnimLength;
	Start = time + Timing->InitialAnimDelay;
}

// 0x00446320
void mcFeFade::Hide(bool atOnce)
{
	float time = datTimeManager::GetElapsedTime();
	State = Hiding;
	Duration = Timing->ShowOrHideAnimLength;
	if (atOnce)
		Start = time - Duration;
	else
		Start = time - Duration * (1.0f - Value);
}

// 0x00446360
void mcFeFade::SwitchIn()
{
	float time = datTimeManager::GetElapsedTime();
	State = SwitchingIn;
	Duration = Timing->ShowOrHideAnimLength * 0.5f;
	Start = time - Duration * Value;
}

// 0x00446390
void mcFeFade::Switch()
{
	float time = datTimeManager::GetElapsedTime();
	State = SwitchingOut;
	Duration = Timing->ShowOrHideAnimLength * 0.5f;
	Start = time - Duration * (1.0f - Value);
}

// 0x004463C0
void mcFeFade::Update()
{
	float time = datTimeManager::GetElapsedTime();
	SwitchReady = false;
	if (State == Showing || State == Hiding) {
		Value = Max(0.0f, Min(1.0f, (time - Start) / Duration));
		if (State == Hiding)
			Value = 1.0f - Value;
		if (time >= Start + Duration)
			State = Still;
	}
	if (State == SwitchingOut) {
		Value = 1.0f - Max(0.0f, Min(1.0f, (time - Start) / Duration));
		if (time >= Start + Duration) {
			SwitchIn();
			SwitchReady = true;
		}
	}
	if (State == SwitchingIn) {
		Value = Max(0.0f, Min(1.0f, (time - Start) / Duration));
		if (time >= Start + Duration)
			State = Still;
	}
}
