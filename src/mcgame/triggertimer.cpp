// A trigger that starts with the race. The names are ours, and so is the file name.
#include "mcgame/trigger.h"

#include "data/tokenizer.h"


// 0x00516D00
mcTriggerTimer::mcTriggerTimer()
{
	Time = 0.0f;
}

// 0x00516D20
mcTriggerTimer::~mcTriggerTimer()
{
}

// 0x00516D30
bool mcTriggerTimer::LoadPlace(datBaseTokenizer &tokenizer)
{
	Time = tokenizer.GetFloat();
	return true;
}
