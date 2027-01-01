#ifndef DATA_TIMEMGR_H
#define DATA_TIMEMGR_H

#include "data/timer.h"

class datTimeManager {
public:
	enum EnumTimeMode { MODE_REALTIME, MODE_FIXEDFRAME };

	static void Reset();
	static void Update();
	static void SetTempOverSampling(bool on, int samples);
	static void RealTime(float sampleRate);
	static void FixedFrame(float rate, unsigned int samples);
	static float GetSeconds() { return Seconds; }
	static void SetSeconds(float seconds) { Seconds = seconds; InvSeconds = 1.0f / seconds; }	// our name
	static void SetSeconds(float seconds, float invSeconds) { Seconds = seconds; InvSeconds = invSeconds; }	// our name
	// The part of the frame that is left, with a timer that was started at its beginning. Our name.
	static float GetTimeLeft(const Timer &timer) { return (GetSeconds() - timer.Time()) / Seconds; }
	static void SetClampMax(float seconds) { ClampMax = seconds; }
	static void SetClampMin(float seconds) { ClampMin = seconds; }
	static float GetInvSeconds() { return InvSeconds; }
	static float GetActualSeconds() { return ActualSeconds; }	// our name
	static float GetTimeWarp() { return TimeWarp; }	// our name
	static void SetTimeWarp(float warp) { TimeWarp = warp; }	// our name
	static float GetElapsedTime() { return ElapsedTime; }
	static void SetElapsedTime(float time) { ElapsedTime = time; }	// our name
	static float GetUnwarpedSeconds() { return PrevUnwarpedSeconds; }	// our name

	static unsigned int GetFrameCount() { return FrameCount; }	// our name

private:
	static float Seconds;
	static float ActualSeconds;
	static float InvSeconds;
	static float FPS;
	static float SampleStep;
	static float ClampMax;
	static float ClampMin;
	static unsigned int OverSamples;
	static bool FirstFrame;
	static float TimeWarp;
	static float UnwarpedSeconds;
	static float PrevUnwarpedSeconds;
	static float PrevElapsedTime;
	static float SavedSeconds;
	static float ElapsedTime;
	static int TempOverSamples;
	static unsigned int FrameCount;
	static bool PrintFrameCount;
	static bool FrameStep;
	static EnumTimeMode Mode;
	static bool TempOverSampling;
	static Timer Time;
};

#endif
