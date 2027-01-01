// The file name is input.c. The names are ours, except for the settings in FileIO: the class has the GetClassName of vehInput.
#ifndef MCGAME_INPUT_H
#define MCGAME_INPUT_H

#include <wchar.h>
#include "vehicle/playerinput.h"

class mcCar;
class mcControl;

// The input of a player as it goes over the network.
struct mcInputState {
	mcInputState()
	{
		Flags = 0;
		Throttle = 0;
		Brakes = 0;
		Handbrake = 0;
		Steering = 0;
		Gear = 0;
		Pitch = 0;
		Roll = 0;
		Direction = 0;
	}

	void SetThrottle(float value);
	void SetBrakes(float value);
	void SetHandbrake(float value);
	void SetSteering(float value);
	void SetPitch(float value);
	void SetRoll(float value);
	float GetThrottle() const { return Throttle * (1.0f / 255.0f); }
	float GetBrakes() const { return Brakes * (1.0f / 255.0f); }
	float GetHandbrake() const { return Handbrake * (1.0f / 255.0f); }
	float GetSteering() const { return Steering * (1.0f / 127.0f); }
	float GetPitch() const { return Pitch * (1.0f / 127.0f); }
	float GetRoll() const { return Roll * (1.0f / 127.0f); }

	short Flags;                                         // +0x00
	unsigned char Throttle;                              // +0x02
	unsigned char Brakes;                                // +0x03
	unsigned char Handbrake;                             // +0x04
	signed char Steering;                                // +0x05
	unsigned char Gear;                                  // +0x06
	signed char Pitch;                                   // +0x07
	signed char Roll;                                    // +0x08
	signed char Direction;                               // +0x09
};

// The controller of a player, with the bindings that the player has chosen.
class mcInput : public vehPlayerInput {
public:
	// Of Flags
	enum {
		FLAG_WEIGHT_TRANSFER = 0x1,
		FLAG_HEADLIGHTS = 0x2,
		FLAG_TURBO = 0x4,
		FLAG_NITRO = 0x8,
		FLAG_POWERUP = 0x10,
		FLAG_POWERUP_BACKWARDS = 0x20,
		FLAG_HORN = 0x40,
		FLAG_DRIFT = 0x80,                           // the steering went to one side at once
		FLAG_SHIFT_UP = 0x100,
		FLAG_SHIFT_DOWN = 0x200,
		FLAG_LOOK_BACK = 0x400
	};

	mcInput(int player, int transmissionMode, int controller);
	~mcInput();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "vehInput"; }
	virtual void Reset();
	virtual void Virtual2C(int);
	virtual void SetPlayer(int player);
	virtual void UpdateMouse() { UpdateKeyboard(); }
	virtual void UpdateKeyboard();
	virtual void UpdatePad() { UpdateKeyboard(); }
	virtual void Virtual48();
	virtual void Playback();
	virtual void Record();

	void Init(mcCar *car, const char *name);
	void SetState(const mcInputState &state);
	const wchar_t *GetHeadlightsInputText();
	void SetFlag(int flag, bool on)
	{
		if (on)
			Flags |= flag;
		else
			Flags &= ~flag;
	}
	mcControl *GetControl() const { return Control; }

	int Unknown40;                                       // +0x40, 0 to 3, changed with the zoom of the map
	int Unknown44;                                       // +0x44
	int TransmissionMode;                                // +0x48
	float Unknown4C;                                     // +0x4C
	mcCar *Car;                                          // +0x50
	int Direction;                                       // +0x54, -1 for reverse, 1 for forward
	float LastSteering;                                  // +0x58
	float WheelSlipScale;                                // +0x5C, these four are for the wheel with force feedback
	float WheelSlipForce;                                // +0x60
	float WheelSpring;                                   // +0x64
	float WheelDamper;                                   // +0x68
	float SteerRate;                                     // +0x6C
	float HandbrakeRate;                                 // +0x70
	float DriftRate;                                     // +0x74
	float SSSValue;                                      // +0x78
	float SSSThreshold;                                  // +0x7C
	mcControl *Control;                                  // +0x80
	mcInputState State;                                  // +0x84
	bool StateValid;                                     // +0x8E

private:
	void UpdateLookBack(int, int);
	void UpdatePedals(float value, float *throttle, float *brakes, int *direction);
	float GetSSSFactor(float speed);
	void Synchronize();
};

#endif
