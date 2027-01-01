// The file mctriggerarrayfactory.cpp is named in the exe, the class name is a guess from it. The other names are ours. The code is at
// 0x00515AC0 to 0x00515FE0.
#ifndef MCGAME_TRIGGERARRAYFACTORY_H
#define MCGAME_TRIGGERARRAYFACTORY_H

#include "atl/array.h"
#include "data/base.h"

class datBaseTokenizer;
class mcTrigger;
class mcTriggerEvent;

// An event as it is in the file.
class mcTriggerEventData : public datBase {
public:
	// What happens. The race editor uses the same numbers for its points.
	enum {
		KIND_AMBIENT = 10,
		KIND_BANGER = 11,
		KIND_OPPONENT = 15,
		KIND_TRAFFIC = 19,
		KIND_PED = 35,
		KIND_COP_HELICOPTER = 41,
		KIND_SOUND = 46
	};

	float GetLightTime() const { return LightTime; }
	float GetStartTime() const { return StartTime; }

	int Kind;                                            // +0x04
	int Index;                                           // +0x08
	int Type;                                            // +0x0C, mcTriggerEvent::Type
	float Sequence;                                      // +0x10, these two are for traffic lights
	float LightTime;                                     // +0x14
	float StartTime;                                     // +0x18
};

// Reads the triggers of a race from its file.
class mcTriggerArrayFactory {
public:
	bool Load(datBaseTokenizer &tokenizer, int count, atArray<mcTrigger *> &triggers);	// 0x00515F50
	bool LoadEvents(datBaseTokenizer &tokenizer, atArray<mcTriggerEvent *> &events);	// 0x00515DB0

private:
	void Init(atArray<mcTrigger *> &triggers, int count);	// 0x00515AC0
	void Append(mcTrigger *trigger);                     // 0x00515AF0
	void LoadLine(datBaseTokenizer &tokenizer);          // 0x00515E80
	void LoadCircle(datBaseTokenizer &tokenizer);        // 0x00515EC0
	void LoadTimer(datBaseTokenizer &tokenizer);         // 0x00515F10

	atArray<mcTrigger *> *Triggers;                      // +0x00, where the new ones go
};

#endif
