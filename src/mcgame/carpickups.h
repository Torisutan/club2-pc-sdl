// The code is at 0x004CEB90 to 0x004CF70F. The file name and the names are ours.
#ifndef MCGAME_CARPICKUPS_H
#define MCGAME_CARPICKUPS_H

#include "data/base.h"
#include "vector/vector3.h"

class mcCar;
class mcForceField;
class mcPowerUp;

// The things that a car has picked up: a flag, and the power-ups of a battle.
class mcCarPickups : public datBase {
public:
	// The names are in the exe.
	enum { PowerupStealthMode = 4, PowerupShield = 6, NoPowerup = 16 };
	enum { MODE_2 = 2, MODE_3 = 3 };                     // of the race: 2 uses a power-up at once, 3 passes it on to the next car

	mcCarPickups();
	virtual ~mcCarPickups();

	void Init(int player, mcCar *car, const char *name); // 0x004CEBA0, merged by LINK with carNitro::Init
	void Reset();                                        // 0x004CEF20
	void Update();                                       // 0x004CEF70
	bool CanLoseFlag() const { return FlagRace && FlagDelay <= 0.0f; }	// not inlined at 0x004687A0
	bool IsFlagDelayOver() const { return FlagDelay <= 0.0f; }	// not inlined at 0x00468780
	void TakeFlag();                                     // 0x004CEE00, with the delay
	void ReturnFlag();                                   // 0x004CEE10
	void LoseFlag();                                     // 0x004CEE20
	bool TryLoseFlag();                                  // 0x004CF450
	void DropFlag();                                     // 0x004CEE30
	int GetActivePowerup();                              // 0x004CEC60
	bool CanUsePowerup();                                // 0x004CEC80
	void Draw();                                         // 0x004CEE40
	bool TakePowerup(int powerup, bool replace, const Vector3 *position);	// 0x004CF1B0
	void UsePowerup(bool backwards);                     // 0x004CF530, the meaning of the parameter is a guess

	void Deactivate();                                   // 0x004CEC00
	void ShootPlayer(mcCar *target, int powerup);        // 0x004CEDD0
	void SwapAndTriggerPickup(int player, int target, int powerup);	// 0x004CF3C0, player: less than 0 for nobody
	mcCar *FindTarget(float range, float width);         // 0x004CF2C0, the nearest car in front or behind
	void Bump(float impulse, const Vector3 &direction, int racer);	// 0x004CF5C0, less than 0 if it was no car

private:
	void Activate(int powerup);                          // 0x004CEBC0
	void Hit(int powerup);                               // 0x004CECB0, a shield holds it off
	float GetDistance(mcCar *car, float width);          // 0x004CECF0
	void ShowText(int powerup);                          // 0x004CEEA0
	void Trigger();                                      // 0x004CF160, uses the one that waits
	void Shoot(bool backwards);                          // 0x004CF4B0
	void PassOn(int racer, int powerup);                 // 0x004CF550

public:
	float GetTargetTime() const { return TargetTime; }

	mcCar *Car;                                          // +0x04
	short Player;                                        // +0x08, with 0x80 for an opponent
	int WeaponMode;                                      // +0x0C, of the race
	float Time;                                          // +0x10, how long it stays active
	float FrontDampCoef;                                 // +0x14, of the suspension, for the time after mcPowerUpBouncy
	float BackDampCoef;                                  // +0x18
	union {                                              // +0x1C, for the power-up that is in use
		int IncludeFlags;                            // the ones that the car had, for mcPowerUpStealth
		mcForceField *ForceField;                    // of mcPowerUpPulse
		int ShootsBackwards;                         // for mcPowerUpGuns
	};
	mcCar *Target;                                       // +0x20, a guess
	float TargetTime;                                    // +0x24
	bool Backwards;                                      // +0x28
	bool HasFlag;                                        // +0x29
	bool LosesFlag;                                      // +0x2A, the car has to drop it
	float FlagDelay;                                     // +0x2C, until another car can take the flag
	bool FlagRace;                                       // +0x30, the type of the race is 10
	int Powerup;                                         // +0x34, waiting to be used
	Vector3 Position;                                    // +0x38, where it is drawn
	float MoveTime;                                      // +0x44, on its way to the car
	mcPowerUp *Last;                                     // +0x48, fades out
	Vector3 LastPosition;                                // +0x4C
	float LastFade;                                      // +0x58
	mcPowerUp *Active;                                   // +0x5C, not 0 while one is in use
	bool Shooting;                                       // +0x60
};

#endif
