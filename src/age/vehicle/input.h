#ifndef VEHICLE_INPUT_H
#define VEHICLE_INPUT_H

#include "data/fileio.h"

class phImpact;
class phInst;

// What the driver of a vehicle wants: the base class for a player's controller and for the computer's drivers. The class name is
// from the exe, the other names are ours.
class vehInput : public parFileIO {
public:
	vehInput(short player);
	~vehInput();

	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehInput"; }
	virtual void Reset();
	virtual void Update() {}
	virtual void Impact(const phImpact *, const phInst *) {}
	virtual void ApplySettings(int) {}
	virtual int Virtual30() { return 0; }
	virtual void SetPlayer(int player) { Player = (short)player; }

	void SetThrottle(float throttle) { Throttle = throttle; }
	void SetBrakes(float brakes) { Brakes = brakes; }
	void SetHandbrake(float handbrake) { Handbrake = handbrake; }
	void SetSteering(float steering) { Steering = steering; }
	float GetSteering() const { return Steering; }
	short GetFlag(short flag) const { return Flags & flag; }
	float GetPitch() const { return Pitch; } // our names
	float GetRoll() const { return Roll; }
	void SetPitch(float pitch) { Pitch = pitch; }
	void SetRoll(float roll) { Roll = roll; }

	short Device;                                        // +0x0C, which of three methods of the player's class reads the controller
	short Player;                                        // +0x0E
	float Throttle;                                      // +0x10
	float Brakes;                                        // +0x14
	float Handbrake;                                     // +0x18
	float Steering;                                      // +0x1C
	float Pitch;                                         // +0x20
	float Roll;                                          // +0x24
	short Gear;                                          // +0x28
	short Flags;                                         // +0x2A
	};

#endif
