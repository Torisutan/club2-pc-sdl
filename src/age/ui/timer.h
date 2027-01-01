// The file name and uiTimer are in the exe. Every other name here is ours.
#ifndef UI_TIMER_H
#define UI_TIMER_H

#include "core/new.h"
#include "ui/widget.h"

enum {
	uiTimerStart = uiCommand | 4000,
	uiTimerSetDuration = uiCommand | 4020,
	uiTimerStarted = uiNotice | 4000,
	uiTimerExpired = uiNotice | 4010,
	uiTimerDurationSet = uiNotice | 4020
};

class uiDurationEventData : public uiEventData {
public:
	uiDurationEventData() { Duration = 0.0f; }

#line 49 "..\\ui/timer.h"
	virtual datRef<uiEventData> New() { return NEW uiDurationEventData; }

	float Duration;                      // +0x08
};

// Sends an event after some time.
class uiTimer : public uiWidget {
public:
	uiTimer(const char *name, float duration, bool repeat, bool start, const uiRef<uiMaster> &master);
	~uiTimer();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual const char *GetClassName() { return "uiTimer"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiTimer", name)) return true; return uiWidget::IsClass(name); }

	void Start();
	void Stop();
	void SetRestartOnInput(bool on);
	void SetDuration(const datRef<uiEventData> &data, int unused);
	void SetDuration(float duration, int unused);

private:
	enum { Starting, Running, Stopped };

	void Create(float duration, bool repeat, bool start);

	int State;                           // +0x48
	float Duration;                      // +0x4C, in seconds
	float StartTime;                     // +0x50
	bool Repeat;                         // +0x54
	bool RestartOnInput;                 // +0x55
	datRef<uiDurationEventData> DurationData;              // +0x58
};

#endif
