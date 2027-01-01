// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/timer.h"
#include "ui/base.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x00565EE0
void uiTimer::Start()
{
	State = Starting;
}

// 0x00565EF0
void uiTimer::Stop()
{
	State = Stopped;
}

// 0x00565F00
void uiTimer::SetRestartOnInput(bool on)
{
	RestartOnInput = on;
}

// 0x00565F60
uiTimer::~uiTimer()
{
}

// 0x00566010
void uiTimer::Update()
{
	uiWidget::Update();
	if (IsActive()) {
		float time = uiBase::GetTime();
		switch (State) {
		case Starting:
			StartTime = time;
			State = Running;
			SendEvent(uiTimerStarted, 0);
			break;
		case Running:
			if (StartTime + Duration < time) {
				SendEvent(uiTimerExpired, 0);
				if (Repeat) {
					StartTime = time;
					State = Running;
					SendEvent(uiTimerStarted, 0);
				} else
					State = Stopped;
			}
			break;
		}
	}
}

// 0x00566110
void uiTimer::SetDuration(const datRef<uiEventData> &data, int unused)
{
	if (Duration != static_cast<uiDurationEventData &>(*data).Duration) {
		Duration = static_cast<uiDurationEventData &>(*data).Duration;
		SendEvent(uiTimerDurationSet, data);
	}
}

// 0x00566170
void uiTimer::Create(float duration, bool repeat, bool start)
{
	Duration = duration;
	Repeat = repeat;
#line 57
	DurationData = NEW uiDurationEventData;
	if (start)
		Start();
	AddToMaster(50000);
}

// 0x005661F0
void uiTimer::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiTimerStart:
			Start();
			return;
		case uiTimerSetDuration:
			if (object)
				SetDuration(object, 0);
			break;
		}
		if (RestartOnInput == true && event & uiInputEvent)
			Start();
		uiWidget::HandleEvent(sender, event, data);
	} else
		uiWidget::HandleEvent(sender, event, data);
}

// 0x00566290
void uiTimer::SetDuration(float duration, int unused)
{
	DurationData->Duration = duration;
	SetDuration(datRef<uiEventData>(DurationData), 0);
}

// 0x005662D0
uiTimer::uiTimer(const char *name, float duration, bool repeat, bool start, const uiRef<uiMaster> &master)
	: uiWidget(name, master, true, true), State(Stopped), StartTime(0.0f), RestartOnInput(false)
{
	Create(duration, repeat, start);
}
