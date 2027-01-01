#ifndef MCGAME_CARSIM_H
#define MCGAME_CARSIM_H

#include "vehicle/aero.h"
#include "vehicle/chassis.h"
#include "vehicle/splash.h"

class mcCar;
class mcCarDamage;
class mcSlipstreamEffect;
class vehInput;

// The parts that the game adds to a car. carSSTurbo is the name of a file of the exe. The other class names are ours, and only the
// members that vehCarSim needs are here.
class mcCarAero : public vehAero {
public:
	mcCarAero();
	~mcCarAero();

	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual void SetInput(vehSim *carSim, vehInput *input);	// 0x004E5480

	vehInput *Input;                                     // +0x3C
	float DragSlipstream;                                // +0x40
	float NormalDrag;                                    // +0x44, "Drag" in the file
	float ExtraDrag;                                     // +0x48, a pickup changes it
};

class mcCarSplash : public vehSplash {
public:
	mcCarSplash();
	~mcCarSplash();

	virtual void Reset();
	virtual void Update();
	virtual void Activate();
	virtual void FileIO(datParser &parser);

	float StartBuoyancy;                                 // +0x328, "Buoyancy" in the file. The car sinks slowly.
	float MinBuoyancy;                                   // +0x32C
	float SinkRate;                                      // +0x330
	float Delay;                                         // +0x334, seconds before it can float again
};

// Three cheats. NoDamage and CarWeapons are guesses.
extern bool NoDamage;                                    // 0x006993D0
extern bool CarWeapons;                                  // 0x006993D8
extern bool InfiniteNitro;                               // 0x006993D9

class carNitro : public datBase {
public:
	carNitro();
	virtual ~carNitro();

	void Init(int player, mcCar *car, const char *name); // 0x004CEBA0
	void Reset();                                        // 0x004D1EE0
	void Update();
	void Refill();                                       // 0x004D1F00
	void Stop();                                         // 0x004D1F10
	void Activate();                                     // 0x004D1FB0, if there is some left
	bool CanActivate();                                  // 0x004D1F70, if the player has reached it in the career
	void FileIO(datParser &parser);
	// The exe has a copy that is not inlined at 0x0046A380.
	bool HasCharge() const { return (InfiniteNitro || Charges > 0) && !Active; }

	void Start();                                        // 0x004D1F20

	mcCar *Car;                                          // +0x04
	short Player;                                        // +0x08, -1 for an opponent
	short MaxCharges;                                    // +0x0A
	short NitrosMax;                                     // +0x0C, this and the next names are in FileIO
	short Charges;                                       // +0x0E
	float NitroBoostExp;                                 // +0x10
	float NitroBoostAmount;                              // +0x14
	float NitroBoostTime;                                // +0x18, in seconds
	float NitroFOV;                                      // +0x1C
	float FovOutTime;                                    // +0x20
	float FovInTime;                                     // +0x24
	float NormalFOV;                                     // +0x28, always 0
	float FOV;                                           // +0x2C, as in carSSTurbo
	float TimeLeft;                                      // +0x30, 1 at the start, 0 at the end
	int Unknown34;
	float FlameTime;                                     // +0x38
	float FlameSize;                                     // +0x3C
	bool Active;                                         // +0x40
};

// The turbo that a car charges in the slipstream of another one. FileIO names the settings.
class carSSTurbo : public datBase {
public:
	carSSTurbo();
	~carSSTurbo();

	void Init(int player, mcCar *car, const char *name);
	void Reset();
	void Update();
	bool CanActivate();
	void Activate();                                     // if it is charged
	bool FindLeader(float &draft, mcCar *&leader);       // 0x004D4560, the strongest one of another car. Our name.
	void Stop();
	void FileIO(datParser &parser);

	mcCar *Car;                                          // +0x04
	int Player;                                          // +0x08, -1 for an opponent
	float TurboBoostExp;                                 // +0x0C
	float TurboBoostAmount;                              // +0x10
	float TurboRegenTime;                                // +0x14
	float TurboUseTime;                                  // +0x18
	float TurboFalloffTime;                              // +0x1C
	float ChargedFalloffTime;                            // +0x20
	int Unknown24;                                       // +0x24
	float TurboFOV;                                      // +0x28
	float FovOutTime;                                    // +0x2C
	float FovInTime;                                     // +0x30
	float Unknown34;                                     // +0x34, 0 when the turbo starts
	float NormalFOV;                                     // +0x38, always 0
	float FOV;                                           // +0x3C, goes to TurboFOV and back
	float MinSpeed;                                      // +0x40, in miles per hour
	float MaxSpeed;                                      // +0x44
	float LoseChargeSpeed;                               // +0x48, below it the charge goes away faster
	float EnvelopeD1;                                    // +0x4C, the length of the slipstream
	float EnvelopeD2;                                    // +0x50, half its width at the car
	float EnvelopeD3;                                    // +0x54, and at its end
	float BlurOffTime;                                   // +0x58
	float BlurStartAmount;                               // +0x5C
	float Blur;                                          // +0x60, 1 for none
	bool Unknown64;                                      // +0x64
	float Charge;                                        // +0x68, from driving behind another car: 0 to 1
	int Unknown6C;                                       // +0x6C
	bool Active;                                         // +0x70
	bool Charged;                                        // +0x71, was full and can be used
	float FullTime;                                      // +0x74, how long the charge stays full without a slipstream
	float StayFullTime;                                  // +0x78
	float FlameTime;                                     // +0x7C
	float FlameSize;                                     // +0x80
	bool AlwaysCharge;                                   // +0x84
	mcSlipstreamEffect *Effect;                          // +0x88
	float Draft;                                         // +0x8C, the strength of the slipstream that the car is in
	mcCar *Follower;                                     // +0x90
	mcCar *Leader;                                       // +0x94
	bool ShowBlur;                                       // +0x98

private:
	float GetDraft(mcCar *leader);
	void Start();
};

class carAIInfo : public datBase {
public:
	carAIInfo();
	virtual ~carAIInfo();

	void FileIO(datParser &parser);
	float GetHandbrakeEarlyTime() const { return HandbrakeEarlyTime; }	// our name

	// The names are in the files of the races (mcRaceBase::LoadCarAiInfo).
	float TurnConst;                                     // +0x04
	float HandbrakeEarlyTime;                            // +0x08
	float HandbrakeSteerMultiplier;                      // +0x0C
	float MaxBrakeDeceleration;                          // +0x10
	float SteerScalar;                                   // +0x14
	float SteerGamma;                                    // +0x18
	float CarFrictionHandling;                           // +0x1C
	float FrictionMultiplier;                            // +0x20
	float SlidingFrictionFactor;                         // +0x24
};

// The car of the game: a vehChassis with nitro, slipstream turbo, burnouts and wipeouts. GetClassName has the class name, FileIO names
// the settings. The other names are ours. We do not know its folder.
class vehCarSim : public vehChassis {
public:
	enum { MODE_DRIVE, MODE_UNKNOWN1, MODE_UNKNOWN2, MODE_NEUTRAL, MODE_WIPEOUT };
	enum { LOCKED_GYRO = 1, LOCKED_UNKNOWN2 = 2, LOCKED_BURNOUT = 4, LOCKED_BOOST = 8, LOCKED_SLIPSTREAM = 0x10 };

	// InputFlags: these replace what the driver does. GROUND_EFFECT goes with the wheels.
	enum { INPUT_NO_BRAKES = 1, INPUT_FULL_BRAKES = 2, INPUT_NO_THROTTLE = 4, INPUT_FULL_THROTTLE = 8, INPUT_FULL_LEFT = 0x10,
		INPUT_FULL_RIGHT = 0x20, INPUT_SWAP_STEERING = 0x40, INPUT_GROUND_EFFECT = 0x80 };

	vehCarSim();
	~vehCarSim();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual void Reset();
	virtual void Update();
	virtual void UpdateInputs();
	virtual void MakeCollider(const char *name, phInst *inst);
	virtual void MakeAero(const char *name);
	virtual void MakeFluid(const char *name);
	virtual void MakeWheels(const char *name);

	void StandUp();
	float GetSSSFactor(float speed);
	void SetMode(int mode);
	void SetGear(int direction);
	void SetCenterOfMass(const Vector3 &center);
	void SetGroundEffect(float effect);
	void PlaceOnGround();
	void ResetDamage();
	void UpdateSlipstreamLock();
	void UpdateLocks();                                  // from what the player has reached in the career
	float GetBurnout() const { return Burnout; }	// our name
	bool IsBike() const { return WheelCount == 2; }
	void SetFrictionHandling(float friction) { Unknown160 = friction; }	// our name
	mcCarAero *GetAero() const { return (mcCarAero *)Aero; }

	float WheelSpeed;                                    // +0x154, of the driven wheels, positive forwards
	float HillHorsepowerFactor;                          // +0x158
	float CarFrictionHandlingWipeout;
	float Unknown160;
	float LandingDampFactor;
	float AeroDampFactor;
	float MediumLod;                                     // +0x16C
	float LowLod;
	float VeryLowLod;
	float SSSValue;                                      // +0x178, what the steering is multiplied with
	float SSSThreshold;                                  // at this speed and above
	int Unknown180;
	unsigned char Locked;                                // +0x184, what the player can not use yet
	unsigned char BurnoutState;                          // +0x185, 1 when it is at its full strength; 2 prevents it
	float BurnoutThresholdSpeed;                         // +0x188
	float Burnout;                                       // +0x18C, 0 to 1
	float BurnoutIncreaseSpeed;
	float BurnoutDecreaseSpeed;
	float BurnoutDamageAmount;
	float BurnoutBoostSpeed;
	int IsBurningOut;                                    // +0x1A0
	float CenterOfMassZ;
	float CenterOfMassY;                                 // +0x1A8
	float SteeringLimit;
	float AirTime;                                       // +0x1B0, -1 in the frame of the landing
	float StandstillBrake;                               // +0x1B4, grows while the car rolls slowly without throttle
	int Mode;                                            // +0x1B8
	Vector3 Direction;                                   // +0x1BC, where the car points after a wipeout
	int InputFlags;                                      // +0x1C8
	carAIInfo *AIInfo;                                   // +0x1CC
	carNitro *Nitro;
	carSSTurbo *SSTurbo;
	mcCarDamage *Damage;                                 // +0x1D8
};

#endif
