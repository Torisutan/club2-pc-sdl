// What happens when a trigger is set off. mcTrafficTriggerEvent and FireTrigger are in a message of the exe, the other names are ours.
// The code is at 0x00516540 to 0x0051695F, the small inline functions at 0x005159B0 to 0x00515A9F.
#ifndef MCGAME_TRIGGEREVENT_H
#define MCGAME_TRIGGEREVENT_H

class aiTrafficControl;

class mcTriggerEvent {
public:
	enum { KIND_AMBIENT, KIND_BANGER, KIND_TRAFFIC, KIND_OPPONENT, KIND_SOUND, KIND_COP_HELICOPTER };

	mcTriggerEvent();                                    // 0x00516550
	virtual ~mcTriggerEvent() {}                         // 0x005159C0

	virtual void FireTrigger() = 0;                      // 0x005C3560
	virtual void Update(float time) = 0;                 // fires it when its time has come
	virtual void SetDone() { Done = 1; }                 // 0x005159B0
	virtual void Start(bool fromNow);                    // 0x00516570
	virtual void Reset() = 0;
	virtual int GetKind() = 0;

	int Type;                                            // +0x04, for some kinds
	float StartTime;                                     // +0x08
	float Time;                                          // +0x0C, when it happens, or how long until then
	int Done;                                            // +0x10

protected:
	void ResetTime();                                    // 0x00516540
};

// Switches the traffic lights of an intersection.
class mcTrafficTriggerEvent : public mcTriggerEvent {
public:
	enum { CROSS_TRAFFIC, ROUND_ROBIN };

	mcTrafficTriggerEvent(aiTrafficControl *control) { Control = control; }	// 0x005159E0

	virtual void FireTrigger();                          // 0x005165A0
	virtual void Update(float time);                     // 0x00516670
	virtual void Reset();                                // 0x00516950
	virtual int GetKind() { return KIND_TRAFFIC; }

	aiTrafficControl *Control;                           // +0x14
	int Sequence;                                        // +0x18
	float LightTime;                                     // +0x1C
};

// Lets a vehicle of the race drive off.
class mcAmbientTriggerEvent : public mcTriggerEvent {
public:
	mcAmbientTriggerEvent() { Index = -1; FirstVehicle = 0; }	// 0x00515A00

	virtual void FireTrigger();                          // 0x005166A0
	virtual void Update(float time);
	virtual void Reset();
	virtual int GetKind() { return KIND_AMBIENT; }

	int Index;                                           // +0x14
	int FirstVehicle;                                    // +0x18, the ones of the race come after the trains, a guess
};

// Plays the animation of a banger.
class mcBangerTriggerEvent : public mcTriggerEvent {
public:
	mcBangerTriggerEvent() { Index = -1; }               // 0x00515A20

	virtual void FireTrigger();                          // 0x005166F0
	virtual void Update(float time);                     // 0x00516730
	virtual void Reset();
	virtual int GetKind() { return KIND_BANGER; }

	int Index;                                           // +0x14
};

// Tells an opponent what to do.
class mcOpponentTriggerEvent : public mcTriggerEvent {
public:
	enum { PATROL_ROUTE = 3, NITRO = 4 };	// Type

	mcOpponentTriggerEvent() { Index = -1; }             // 0x00515A40

	virtual void FireTrigger();                          // 0x00516780
	virtual void Update(float time);
	virtual void Reset();                                // 0x00516800
	virtual int GetKind() { return KIND_OPPONENT; }

	int Index;                                           // +0x14

private:
	bool IsValid();                                      // 0x00516760
};

// Plays a sound of the race.
class mcSoundTriggerEvent : public mcTriggerEvent {
public:
	mcSoundTriggerEvent() { Index = -1; }                // 0x00515A60

	virtual void FireTrigger();                          // 0x00516840
	virtual void Update(float time);
	virtual void Reset();                                // 0x00516880
	virtual int GetKind() { return KIND_SOUND; }

	int Index;                                           // +0x14
};

// Lets a police helicopter start.
class mcCopHeliTriggerEvent : public mcTriggerEvent {
public:
	mcCopHeliTriggerEvent() { Index = -1; }              // 0x00515A80

	virtual void FireTrigger();                          // 0x005168B0
	virtual void Update(float time);
	virtual void Reset();
	virtual int GetKind() { return KIND_COP_HELICOPTER; }

	int Index;                                           // +0x14
};

// Lets a person walk.
class mcPedTriggerEvent : public mcTriggerEvent {
public:
	mcPedTriggerEvent();                                 // 0x005168F0

	virtual void FireTrigger();                          // 0x00516910
	virtual void Update(float time);
	virtual void Reset();
	virtual int GetKind() { return KIND_AMBIENT; }       // the same as for vehicles, as in the exe

	int Index;                                           // +0x14
};

#endif
