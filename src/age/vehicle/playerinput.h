#ifndef VEHICLE_PLAYERINPUT_H
#define VEHICLE_PLAYERINPUT_H

#include "input.h"

class vehChassis;

// The controller of a player, with a fixed layout of the buttons. The input class of the game replaces the three methods for the devices
// with its own. The names are ours.
class vehPlayerInput : public vehInput {
public:
	enum { DEVICE_MOUSE, DEVICE_KEYBOARD, DEVICE_PAD };
	enum { PEDALS_FREE, PEDALS_FORWARD, PEDALS_REVERSE, PEDALS_BRAKE_FORWARD, PEDALS_BRAKE_REVERSE };

	vehPlayerInput(short player);
	~vehPlayerInput();

	virtual void Reset();
	virtual void Update();
	virtual void UpdateMouse();
	virtual void UpdateKeyboard();
	virtual void UpdatePad();
	virtual void Virtual44() {}
	virtual void PlayForces() {}
	virtual void Playback();
	virtual void Record();

	void SetCarSim(vehChassis *carSim);

	vehChassis *CarSim;                                  // +0x2C
	bool OnePedal;                                       // +0x30, one axis for the throttle and the brakes
	bool PedalOnLeftStick;                               // +0x31
	float ThrottleTime;                                  // +0x34, since the throttle went down
	int Unknown38;                                       // +0x38
	int PedalState;                                      // +0x3C

protected:
	void UpdatePedal(float value);

	static float SmoothSteering(float steering, float goal);

	static float SteeringRate;
};

#endif
