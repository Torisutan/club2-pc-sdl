// The triggers of a race: what they have in common. The names are ours, and so is the file name.
#include "mcgame/trigger.h"

#include "core/output.h"
#include "data/tokenizer.h"
#include "mcgame/racestate.h"
#include "mcgame/triggerarrayfactory.h"
#include "mcgame/triggerevent.h"


// 0x00515FF0
bool mcTrigger::Load(mcTriggerArrayFactory *factory, datBaseTokenizer &tokenizer)
{
	LoadPlace(tokenizer);
	LoadTriggerBy(tokenizer);
	LoadEvents(factory, tokenizer);
	return true;
}

// 0x00516020
bool mcTrigger::LoadTriggerBy(datBaseTokenizer &tokenizer)
{
	if (!tokenizer.CheckIToken("TriggerBy"))
		return false;
	tokenizer.MatchIToken("{");
	tokenizer.MatchIToken("PlayerTriggered");
	PlayerTriggered = tokenizer.GetInt() > 0;
	tokenizer.MatchIToken("OpponentTriggered");
	OpponentTriggered = tokenizer.GetInt();
	if (tokenizer.CheckIToken("ResetProp"))
		ResetProp = tokenizer.GetInt();
	else
		ResetProp = NEVER;
	tokenizer.MatchIToken("}");
	return true;
}

// 0x005160D0
void mcTrigger::LoadEvents(mcTriggerArrayFactory *factory, datBaseTokenizer &tokenizer)
{
	Shutdown();
	factory->LoadEvents(tokenizer, Events);
}

// 0x005160F0
bool mcTrigger::OpponentLapDone(int opponent, int lapsLeft)
{
	if (!IsForLap(opponent, lapsLeft))
		return false;
	Reset();
	return true;
}

// 0x00516120
void mcTrigger::Init()
{
	State = STATE_WAITING;
	ResetProp = NEVER;
	Events.Clear();
}

// 0x00516150
void mcTrigger::Shutdown()
{
	int count = Events.GetCount();
	for (int i = 0; i < count; i++) {
		delete Events[i];
		Events[i] = 0;
	}
	Events.Clear();
}

// 0x005161B0
bool mcTrigger::Update()
{
	float time = RACESTATE->Time;
	bool done = true;
	if (State == STATE_ACTIVE) {
		int count = Events.GetCount();
		for (int i = 0; i < count; i++) {
			if (Events[i]->Done != 1)
				Events[i]->Update(time);
			if (Events[i]->Done != 1)
				done = false;
		}
	}
	if (done) {
		if (!Repeat)
			SetDone();
		else
			SetWaiting();
	}
	return !done;
}

// 0x00516250
void mcTrigger::Start(bool fromNow)
{
	if (State == STATE_WAITING) {
		int count = Events.GetCount();
		State = STATE_ACTIVE;
		for (int i = 0; i < count; i++)
			Events[i]->Start(fromNow);
	} else {
		Warningf(" The Trigger is already active ");
	}
}

// 0x005162A0
void mcTrigger::Reset()
{
	int count = Events.GetCount();
	State = STATE_WAITING;
	for (int i = 0; i < count; i++)
		Events[i]->Reset();
}

// 0x005162D0
void mcTrigger::SetNumAmbients(int count)
{
	int numEvents = Events.GetCount();
	for (int i = 0; i < numEvents; i++) {
		if (Events[i]->GetKind() == mcTriggerEvent::KIND_AMBIENT)
			((mcAmbientTriggerEvent *)Events[i])->FirstVehicle = count;
	}
}

// 0x00516310
bool mcTrigger::IsNitroOnly()
{
	int count = Events.GetCount();
	for (int i = 0; i < count; i++) {
		if (Events[i]->GetKind() != mcTriggerEvent::KIND_OPPONENT || Events[i]->Type != mcOpponentTriggerEvent::NITRO)
			return false;
	}
	return true;
}

// 0x00516350
mcTrigger::mcTrigger()
{
	Init();
	Repeat = false;
	PlayerTriggered = true;
	OpponentTriggered = -2;
}

// 0x00516380
mcTrigger::~mcTrigger()
{
	Shutdown();
}

// 0x005163B0
bool mcTrigger::IsForLap(int opponent, int lapsLeft)
{
	if (OpponentTriggered != opponent)
		return false;
	if (ResetProp == NEVER)
		return false;
	if (ResetProp != ALWAYS && ResetProp != lapsLeft + 1)
		return false;
	return IsNitroOnly();
}

// 0x005163E0
void mcTrigger::Restart(int opponent)
{
	if (OpponentTriggered == opponent && IsNitroOnly())
		Reset();
}
