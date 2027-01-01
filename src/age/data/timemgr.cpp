#include "data/timemgr.h"
#include "core/output.h"
#include "data/replay.h"


float datTimeManager::Seconds = 1.0f / 60.0f;            // 0x006797CC
float datTimeManager::ActualSeconds = 1.0f / 60.0f;
float datTimeManager::InvSeconds = 60.0f;
float datTimeManager::FPS = 60.0f;
float datTimeManager::SampleStep = 1.0f / 60.0f;
float datTimeManager::ClampMax = 0.1f;
float datTimeManager::ClampMin = 0.0001f;
unsigned int datTimeManager::OverSamples = 1;
bool datTimeManager::FirstFrame = true;
float datTimeManager::TimeWarp = 1.0f;
float datTimeManager::UnwarpedSeconds = 1.0f / 60.0f;
float datTimeManager::PrevUnwarpedSeconds = 1.0f / 60.0f;
float datTimeManager::PrevElapsedTime;                   // 0x008602D8
float datTimeManager::SavedSeconds;
float datTimeManager::ElapsedTime;
int datTimeManager::TempOverSamples;
unsigned int datTimeManager::FrameCount;                 // 0x008602EC
bool datTimeManager::PrintFrameCount;
bool datTimeManager::FrameStep;
datTimeManager::EnumTimeMode datTimeManager::Mode;
bool datTimeManager::TempOverSampling;
Timer datTimeManager::Time;

// 0x00613FA0
void datTimeManager::Reset()
{
	FirstFrame = true;
	Seconds = 1.0f / 60.0f;
	InvSeconds = 60.0f;
	ElapsedTime = 0.0f;
	PrevElapsedTime = 0.0f;
	FrameCount = 0;
	TimeWarp = 1.0f;
}

// 0x00613FF0
void datTimeManager::Update()
{
	UnwarpedSeconds = Time.Time();
	PrevUnwarpedSeconds = UnwarpedSeconds;
	float seconds = UnwarpedSeconds * TimeWarp;
	Time.Reset();

	if (datReplay::File && datReplay::Playback) {
		if (Mode == MODE_REALTIME)
			*(int *)&seconds = datReplay::GetInt();
	} else if (Mode == MODE_REALTIME) {
		float value = seconds;
		datReplay::RecordInt(*(int *)&value);
	}

	if (!FirstFrame) {
		PrevElapsedTime = ElapsedTime;
		if (!FrameStep && Mode == MODE_REALTIME) {
			ActualSeconds = seconds;
			ElapsedTime += seconds;
			if (SampleStep != 0.0f) {
				if (seconds < SampleStep) {
					Seconds = seconds;
					OverSamples = 1;
				} else {
					Seconds = SampleStep;
				}
			} else {
				Seconds = seconds;
			}
		} else {
			UnwarpedSeconds = SampleStep;
			ElapsedTime += Seconds = SampleStep * TimeWarp;
			ActualSeconds = Seconds;
		}
	} else {
		ActualSeconds = seconds;
		ElapsedTime += seconds;
		if (Mode == MODE_REALTIME) {
			if (SampleStep != 0.0f)
				Seconds = SampleStep;
			else
				Seconds = 1.0f / FPS;
		} else {
			Seconds = SampleStep;
		}
		UnwarpedSeconds = Seconds;
		FirstFrame = false;
	}

	if (PrintFrameCount && datOutput::OutputSent) {
		Messagef(">>>>>>>>>>>>>>>>>>>>>>>>>> FRAME: %u <<<<<<<<<<<<<<<<<<<<<<<<<<<<\n", FrameCount);
		datOutput::OutputSent = false;
	}
	FrameCount++;

	if (Seconds < ClampMin)
		Seconds = ClampMin;
	else if (Seconds > ClampMax)
		Seconds = ClampMax;
	InvSeconds = 1.0f / Seconds;
}

// 0x00614260
void datTimeManager::SetTempOverSampling(bool on, int samples)
{
	if (on) {
		float seconds = TempOverSampling ? SavedSeconds : Seconds;
		SavedSeconds = seconds;
		TempOverSampling = true;
		TempOverSamples = samples;
		Seconds = seconds / samples;
		InvSeconds = 1.0f / Seconds;
	} else if (TempOverSampling) {
		TempOverSampling = false;
		Seconds = SavedSeconds;
		InvSeconds = 1.0f / SavedSeconds;
	}
}

// 0x006142E0
void datTimeManager::RealTime(float sampleRate)
{
	FPS = 60.0f;
	Mode = MODE_REALTIME;
	SampleStep = sampleRate != 0.0f ? 1.0f / sampleRate : 0.0f;
}

// 0x00614330
void datTimeManager::FixedFrame(float rate, unsigned int samples)
{
	FPS = rate;
	OverSamples = samples;
	Mode = MODE_FIXEDFRAME;
	SampleStep = 1.0f / (samples * rate);
	Seconds = SampleStep;
	InvSeconds = 1.0f / Seconds;
}
