// What happens when a trigger is set off: the base class. The names are ours, and so is the file name.
#include "mcgame/triggerevent.h"

#include "mcgame/racestate.h"


// 0x00516540
void mcTriggerEvent::ResetTime()
{
	Time = StartTime;
}

// 0x00516550
mcTriggerEvent::mcTriggerEvent()
{
	Type = 0;
	StartTime = 0.0f;
	Done = 1;
	ResetTime();
}

// 0x00516570
void mcTriggerEvent::Start(bool fromNow)
{
	Done = 0;
	ResetTime();
	if (fromNow)
		Time += RACESTATE->Time;
}

// 0x005C3560
void mcTriggerEvent::FireTrigger()
{
}
