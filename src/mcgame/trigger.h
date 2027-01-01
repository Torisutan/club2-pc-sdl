// The names are ours; mcTriggerRadius follows its message. The code is at 0x00515FF0 to 0x0051642F (mcTrigger), to 0x0051653F
// (mcTriggerRadius), and 0x00516960 to 0x00516D6F (the other two).
#ifndef MCGAME_TRIGGER_H
#define MCGAME_TRIGGER_H

#include "atl/array.h"
#include "data/base.h"
#include "vector/vector3.h"

class datBaseTokenizer;
class mcRacer;
class mcTriggerArrayFactory;
class mcTriggerEvent;

// A place where something happens as soon as a racer gets there. What happens is a list of events.
class mcTrigger : public datBase {
public:
	enum { STATE_WAITING, STATE_ACTIVE, STATE_DONE };

	mcTrigger();                                         // 0x00516350
	virtual ~mcTrigger();                                // 0x00516380
	virtual void Init();                                 // 0x00516120
	virtual void Shutdown();                             // 0x00516150
	virtual void Draw() = 0;                             // of a place that did not start yet, for debugging
	virtual bool Test(mcRacer *racer) = 0;               // starts the trigger if the racer is there
	virtual bool OpponentLapDone(int opponent, int lapsLeft);	// 0x005160F0
	virtual void Restart(int opponent);                  // 0x005163E0
	virtual bool IsForLap(int opponent, int lapsLeft);   // 0x005163B0
	virtual bool Update();                               // 0x005161B0
	virtual void Start(bool fromNow);                        // 0x00516250
	virtual bool Load(mcTriggerArrayFactory *factory, datBaseTokenizer &tokenizer);	// 0x00515FF0
	virtual void Reset();                                // 0x005162A0
	virtual void SetNumAmbients(int count);              // 0x005162D0
	virtual void SetDone() { State = STATE_DONE; }       // 0x00515970
	virtual void SetWaiting() { State = STATE_WAITING; }	// 0x00515980
	virtual void LoadEvents(mcTriggerArrayFactory *factory, datBaseTokenizer &tokenizer);	// 0x005160D0
	virtual bool LoadPlace(datBaseTokenizer &tokenizer) = 0;
	virtual bool LoadTriggerBy(datBaseTokenizer &tokenizer);	// 0x00516020

	atArray<mcTriggerEvent *> Events;                    // +0x04
	int State;                                           // +0x0C
	bool Repeat;                                         // +0x10
	bool PlayerTriggered;                                // +0x11, a player can set it off
	int OpponentTriggered;                               // +0x14, the opponent that can set it off, -1 for each
	int ResetProp;                                       // +0x18, in what lap it can be set off again: NEVER, ALWAYS or a lap

private:
	enum { NEVER = -1, ALWAYS = -2 };

	bool IsNitroOnly();                                  // 0x00516310, no other trigger works a second time
};

// A circle on the road.
class mcTriggerRadius : public mcTrigger {
public:
	virtual ~mcTriggerRadius();                          // 0x00516430

	virtual void Draw();                                 // 0x00516480
	virtual bool Test(mcRacer *racer);                   // 0x005164A0
	virtual bool LoadPlace(datBaseTokenizer &tokenizer);	// 0x00516450

	float Radius;                                        // +0x1C
	Vector3 Center;                                      // +0x20
};

// A line across the road.
class mcTriggerLine : public mcTrigger {
public:
	mcTriggerLine();                                     // 0x00516960
	virtual ~mcTriggerLine();                            // 0x00516990

	virtual void Draw();                                 // 0x00516A60
	virtual bool Test(mcRacer *racer);                   // 0x005169E0
	virtual bool LoadPlace(datBaseTokenizer &tokenizer);	// 0x005169A0

	Vector3 From;                                        // +0x1C
	Vector3 To;                                          // +0x28
	bool OneWay;                                         // +0x34
};

// Not a place: it starts with the race.
class mcTriggerTimer : public mcTrigger {
public:
	mcTriggerTimer();                                    // 0x00516D00
	virtual ~mcTriggerTimer();                           // 0x00516D20

	virtual void Draw() {}
	virtual bool Test(mcRacer *) { return true; }
	virtual bool LoadPlace(datBaseTokenizer &tokenizer);	// 0x00516D30

	float Time;                                          // +0x1C, read but not used
};

#endif
