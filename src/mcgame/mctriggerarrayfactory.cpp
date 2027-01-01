// Reads the triggers of a race. The file name is in the exe, the names are ours.
#include "mcgame/triggerarrayfactory.h"

#include "core/output.h"
#include "data/tokenizer.h"
#include "mcai/railnetwork.h"
#include "mcgame/trigger.h"
#include "mcgame/triggerevent.h"


// 0x00515AA0
void InitTriggerEvent(mcTriggerEvent *event, const mcTriggerEventData *data)
{
	event->Type = data->Type;
	event->StartTime = data->GetStartTime();
}

// 0x00515AC0
void mcTriggerArrayFactory::Init(atArray<mcTrigger *> &triggers, int count)
{
	Triggers = &triggers;
	triggers.Clear();
	triggers.Resize(count);
}

// 0x00515AF0
void mcTriggerArrayFactory::Append(mcTrigger *trigger)
{
	Triggers->Append(trigger);
}

// 0x00515B30
bool AddTriggerEvent(atArray<mcTriggerEvent *> &events, const mcTriggerEventData *data)
{
	mcTriggerEvent *event = 0;
	switch (data->Kind) {
	case mcTriggerEventData::KIND_TRAFFIC: {
		Displayf(" Got a TLC Event ");
		aiTrafficControl *control = RAILNETWORK->GetTrafficControl(data->Index);
		mcTrafficTriggerEvent *traffic = NEW mcTrafficTriggerEvent(control);
		traffic->Sequence = (int)data->Sequence;
		traffic->LightTime = data->GetLightTime();
		event = traffic;
		break;
	}
	case mcTriggerEventData::KIND_PED: {
		Displayf(" Got an Ped  Event ");
		mcPedTriggerEvent *ped = NEW mcPedTriggerEvent;
		ped->Index = data->Index;
		event = ped;
		break;
	}
	case mcTriggerEventData::KIND_AMBIENT: {
		Displayf(" Got an Ambient Vehicle  Event ");
		mcAmbientTriggerEvent *ambient = NEW mcAmbientTriggerEvent;
		ambient->Index = data->Index;
		event = ambient;
		break;
	}
	case mcTriggerEventData::KIND_BANGER: {
		Displayf(" Got a Banger Event ");
		mcBangerTriggerEvent *banger = NEW mcBangerTriggerEvent;
		banger->Index = data->Index;
		event = banger;
		break;
	}
	case mcTriggerEventData::KIND_OPPONENT: {
		Displayf(" Got an Opponent Trigger Event ");
		mcOpponentTriggerEvent *opponent = NEW mcOpponentTriggerEvent;
		opponent->Index = data->Index;
		event = opponent;
		break;
	}
	case mcTriggerEventData::KIND_SOUND: {
		Displayf(" Got a Sound Trigger Event ");
		mcSoundTriggerEvent *sound = NEW mcSoundTriggerEvent;
		sound->Index = data->Index;
		event = sound;
		break;
	}
	case mcTriggerEventData::KIND_COP_HELICOPTER: {
		Displayf(" Got a CopHeli Trigger Event ");
		mcCopHeliTriggerEvent *helicopter = NEW mcCopHeliTriggerEvent;
		helicopter->Index = data->Index;
		event = helicopter;
		break;
	}
	default:
		Errorf("AddTriggerEvent Unknown Data to trigger ,Id %d not recognized", data->Kind);
		break;
	}
	InitTriggerEvent(event, data);
	events.Append(event);
	return false;
}

// 0x00515DB0
bool mcTriggerArrayFactory::LoadEvents(datBaseTokenizer &tokenizer, atArray<mcTriggerEvent *> &events)
{
	tokenizer.MatchIToken("NumTriggerEvent");
	int count = tokenizer.GetInt();
	events.Clear();
	events.Resize(count);
	mcTriggerEventData data;
	for (int i = 0; i < count; i++) {
		tokenizer.MatchIToken("Event");
		data.Kind = tokenizer.GetInt();
		data.Index = tokenizer.GetInt();
		data.Type = tokenizer.GetInt();
		data.StartTime = tokenizer.GetFloat();
		data.Sequence = tokenizer.GetFloat();
		data.LightTime = tokenizer.GetFloat();
		AddTriggerEvent(events, &data);
	}
	return true;
}

// 0x00515E80
void mcTriggerArrayFactory::LoadLine(datBaseTokenizer &tokenizer)
{
	mcTrigger *trigger = NEW mcTriggerLine;
	trigger->Load(this, tokenizer);
	Append(trigger);
}

// 0x00515EC0
void mcTriggerArrayFactory::LoadCircle(datBaseTokenizer &tokenizer)
{
	mcTrigger *trigger = NEW mcTriggerRadius;
	trigger->Load(this, tokenizer);
	Append(trigger);
}

// 0x00515F10
void mcTriggerArrayFactory::LoadTimer(datBaseTokenizer &tokenizer)
{
	mcTrigger *trigger = NEW mcTriggerTimer;
	trigger->Load(this, tokenizer);
	Append(trigger);
}

// 0x00515F50
bool mcTriggerArrayFactory::Load(datBaseTokenizer &tokenizer, int count, atArray<mcTrigger *> &triggers)
{
	Init(triggers, count);
	if (count) {
		for (int i = 0; i < count; i++) {
			tokenizer.MatchIToken("Trigger");
			tokenizer.MatchIToken("{");
			if (tokenizer.CheckIToken("Line"))
				LoadLine(tokenizer);
			if (tokenizer.CheckIToken("Circle"))
				LoadCircle(tokenizer);
			if (tokenizer.CheckIToken("Timer"))
				LoadTimer(tokenizer);
			tokenizer.MatchIToken("}");
		}
	}
	return true;
}
