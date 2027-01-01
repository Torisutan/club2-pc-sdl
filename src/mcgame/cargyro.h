// The names are ours, and those of the files; FileIO names the settings. The code is at 0x004DC040 to 0x004DEF5F.
#ifndef MCGAME_CARGYRO_H
#define MCGAME_CARGYRO_H

#include "vehicle/gyro.h"

class vehCarSim;
class vehInput;

// What the gyros of the game add to the flags of vehGyro. The bike has the lean to the side for 0x80000.
enum { GYRO_FLAG_TWO_WHEELS = 0x80000, GYRO_FLAG_WHEELIE = 0x100000 };

// Turns a car with the hand brake and in the air, and lets it drive on two wheels and on the back wheels.
class mcCarGyro : public vehGyro {
public:
	mcCarGyro();                                         // 0x004DC040
	~mcCarGyro();                                        // 0x004DC100

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual void Reset();
	virtual void Update();

	void Init(vehCarSim *carSim, const char *name);      // 0x004DC110

	vehInput *Input;                                     // +0x40
	float DriftThrottle;                                 // +0x44, follows the hand brake, slower when they are released
	float AirTime;                                       // +0x48
	short LeanDelay;                                     // +0x4C, in frames
	float RollLimit;                                     // +0x50
	float RollDamp;                                      // +0x54
	float LeanTorque;                                    // +0x58, Lean in the file
	float LeanLimit;                                     // +0x5C
	float LeanDamp;                                      // +0x60
	float LeanImpulseUp;                                 // +0x64
	float LeanImpulseDown;                               // +0x68
	float LeanSpeedMin;                                  // +0x6C
	float WheelieTorque;                                 // +0x70, Wheelie in the file
	float DriftThrust;                                   // +0x74
	float DriftDecay;                                    // +0x78
	float TurnFactor;                                    // +0x7C
	float BurnoutTurn;                                   // +0x80
	float TwoWheelSteerLimit;                            // +0x84, of the front wheels while the car is on two wheels
	float TwoWheelLeanAngle;                             // +0x88, times 90 degrees
	float TwoWheelCOG;                                   // +0x8C
	float TwoWheelDrag;                                  // +0x90
};

// The same for a motorcycle, which it also keeps upright.
class mcBikeGyro : public vehGyro {
public:
	mcBikeGyro();                                        // 0x004DD650
	~mcBikeGyro();                                       // 0x004DD710

	virtual void FileIO(datParser &parser);
	virtual void Reset();
	virtual void Update();

	void Init(vehCarSim *carSim, const char *name);      // 0x004DD720

	vehInput *Input;                                     // +0x40
	float DriftThrottle;                                 // +0x44
	float WobbleTime;                                    // +0x48, -1 when it does not wobble
	float BoostTime;                                     // +0x4C, what is left of it
	float LeanTorque;                                    // +0x50, Lean in the file
	float LeanAngle;                                     // +0x54
	float WheelieTorque;                                 // +0x58, Wheelie in the file
	float WheelieAngle;                                  // +0x5C, times 90 degrees
	float WheelieBoostAcceleration;                      // +0x60
	float WheelieBoostDuration;                          // +0x64
	float BrakeWobbleFrequency;                          // +0x68
	float BrakeWobbleAmplitude;                          // +0x6C
	float BurnoutTurn;                                   // +0x70
	float BurnoutLean;                                   // +0x74
	float ReverseAcceleration;                           // +0x78
	float ReverseLimit;                                  // +0x7C
	float DriftThrust;                                   // +0x80
	float DriftDecay;                                    // +0x84
	float LeanFactor;                                    // +0x88
	float TurnFactor;                                    // +0x8C
	float LeanOffsetCG;                                  // +0x90
	float LeanBikeLimit;                                 // +0x94
	float LeanGasLimit;                                  // +0x98
	float LeanBrakeLimit;                                // +0x9C
	float LeanSkidLimit;                                 // +0xA0
};

#endif
