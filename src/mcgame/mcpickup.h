// All names are ours, and so is the file name, but those of the members that are in the files (mcpickup.cpp) and those of the kinds.
#ifndef MCGAME_MCPICKUP_H
#define MCGAME_MCPICKUP_H

#include "atl/bitset.h"
#include "vector/vector3.h"

class mcRacer;

// Tells when some time has passed.
class mcPickUpTimer {
public:
	mcPickUpTimer();                                     // 0x00451080

	bool IsDone();                                       // 0x00529DC0
	void Start();                                        // 0x00529DE0
	void SetInterval(float interval);                    // 0x005D8860

private:
	float EndTime;                                       // +0x00
	float Interval;                                      // +0x04, in seconds
};

// Something that lies on the street. The names of the kinds are in the exe.
class mcPickUp {
public:
	enum { KIND_POWERUP, KIND_FLAG, KIND_FLAG_RETURN, KIND_RESPAWN, NumKinds };
	enum { STATE_WAITING, STATE_THERE, STATE_TAKEN, STATE_GONE };

	mcPickUp();                                          // 0x0052A1A0
	virtual ~mcPickUp();                                 // 0x00529DF0

	virtual void Update();                               // 0x00529E80
	virtual bool Test(mcRacer *racer);                   // 0x00529EC0, whether the car has just come close
	virtual void SetState(int state);                    // 0x00529F50
	virtual void Draw();                                 // 0x0052A0A0

	void Init();                                         // 0x0052A040
	void Reset(int seed);                                // 0x0052A020
	void Take();                                         // 0x00529F60, it comes back after SpawnInterval
	void PutBack();                                      // 0x00529F90
	void ChoosePowerUp(int seed);                        // 0x00529FA0, one of PowerUps
	void SetKind(int kind);                              // 0x005D8860
	void SetRadius(float radius);                        // 0x00529E10
	void SetSpawnInterval(float interval);               // 0x0052A010
	void AllowPowerUp(int powerup, bool allow);          // 0x00529E30

	int Kind;                                            // +0x04
	bool ResetOnLap;                                     // +0x08
	bool OnlyLastLap;                                    // +0x09
	bool MysteryPowerUp;                                 // +0x0A
	bool DisableInAIGame;                                // +0x0B, not with opponents
	float SpawnInterval;                                 // +0x0C, in seconds, less than 0 if it does not come back
	int PowerUp;                                         // +0x10, the one that is there now, NoPowerup of mcCarPickups for none
	int State;                                           // +0x14
	mcPickUpTimer Timer;                                 // +0x18
	Vector3 Position;                                    // +0x20
	float Height;                                        // +0x2C
	float Radius;                                        // +0x30
	float Radius2;                                       // +0x34
	atBitSet PowerUps;                                   // +0x38, those that can be there
	bool OnGround;                                       // +0x40, there is something under it
	bool GroundTested;                                   // +0x41
	mcPickUp *Next;                                      // +0x44, in the same cell of mcPickUpManager
};

#endif
