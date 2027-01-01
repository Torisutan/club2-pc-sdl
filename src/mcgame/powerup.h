// The file name is not known, the code is at 0x004DF550 to 0x004E0E00. The class name is ours, after mcPowerUpMgr; the names of the
// kinds are in the exe, from the text that each shows. Only what other files use is declared.
#ifndef MCGAME_POWERUP_H
#define MCGAME_POWERUP_H

#include "vector/vector3.h"

class Matrix34;
class datParser;
class mcCar;
class mcExplosion;
struct txtStringData;

// What a car can pick up in a battle and use against the others. There is one object for each kind.
class mcPowerUp {
public:
	mcPowerUp(const char *name);                         // 0x004DF550
	virtual ~mcPowerUp();                                // empty; its deleting destructor is 0x004E16B0

	// All names are ours. First it is shot, if it is one of those; it is active on the car that it hits.
	virtual bool Virtual04() { return true; }
	virtual void Taken(mcCar *car) {}
	virtual bool Activate(mcCar *car, int) { return false; }
	virtual void Deactivate(mcCar *car) {}
	virtual bool StartShooting(mcCar *car, bool backwards) { return true; }
	virtual void StopShooting(mcCar *car) {}
	virtual void UpdateShooting(mcCar *car);             // 0x004E0D90
	virtual void Update(mcCar *car) {}
	virtual void DrawShooting(mcCar *car, bool backwards);	// 0x004E1170
	virtual void Draw(mcCar *car, const Vector3 *position);	// 0x004DF660, position: 0 for that of the car
	virtual void DrawEnd(mcCar *car, const Vector3 *position, float fade);	// 0x004DF9D0, after it was active

	void FileIO(datParser &parser);                      // 0x004DFAA0
	void Shoot(mcCar *from, mcCar *to, int powerup);     // 0x004DF5D0

	// Lightning from a car to where it shoots, or in a sphere around there.
	void DrawBolt(const Matrix34 &matrix, const Vector3 &position, float time, bool hit);	// 0x004E0E00

	float GetActiveTime() const { return ActiveTime; }
	float GetShootTime() const { return ShootTime; }

	int Kind;                                            // +0x04
	bool ActivateOnBump;                                 // +0x08, this and the next names are in FileIO
	bool Unknown09;                                      // it is used as soon as a car picks it up, a guess
	float ActiveTime;                                    // +0x0C
	bool Shootable;                                      // +0x10
	float ShootTime;                                     // +0x14
	float ShootRange;                                    // +0x18
	float Unknown1C;
	bool DrawIcon;                                       // +0x20
	const txtStringData *Text;                           // +0x24, the name
};

class mcPowerUpNitro : public mcPowerUp {
public:
	mcPowerUpNitro();                                    // 0x004DFB40

	virtual void Taken(mcCar *car);                      // 0x004DFB70
};

class mcPowerUpIce : public mcPowerUp {
public:
	mcPowerUpIce();                                      // 0x004DFBA0

	virtual bool Activate(mcCar *car, int);              // 0x004DFBD0
	virtual void Deactivate(mcCar *car);                 // 0x004DFBF0
};

class mcPowerUpReverseSteer : public mcPowerUp {
public:
	mcPowerUpReverseSteer();                             // 0x004DFC10

	virtual bool Activate(mcCar *car, int);              // 0x004DFC40
	virtual void Deactivate(mcCar *car);                 // 0x004DFBF0, merged with that of mcPowerUpIce
};

class mcPowerUpSwapPosition : public mcPowerUp {
public:
	mcPowerUpSwapPosition();                             // 0x004DFC60

	virtual void Deactivate(mcCar *car);                 // 0x004E14C0
};

class mcPowerUpStealth : public mcPowerUp {
public:
	mcPowerUpStealth();                                  // 0x004DFC80

	virtual bool Virtual04() { return false; }
	virtual bool Activate(mcCar *car, int);              // 0x004DFD20
	virtual void Deactivate(mcCar *car);                 // 0x004DFD60
	virtual void Update(mcCar *car);                     // 0x004DFCA0
};

class mcPowerUpDisruptor : public mcPowerUp {
public:
	mcPowerUpDisruptor();                                // 0x004DFD90

	virtual bool Activate(mcCar *car, int);              // 0x004DFDC0
	virtual void Deactivate(mcCar *car);                 // 0x004DFDF0
	virtual void Draw(mcCar *car, const Vector3 *position);	// 0x004DFE30
};

class mcPowerUpShield : public mcPowerUp {
public:
	mcPowerUpShield();                                   // 0x004DFE40

	virtual ~mcPowerUpShield();                          // 0x004DFEF0

	virtual bool Activate(mcCar *car, int);              // 0x004E08E0
	virtual void Deactivate(mcCar *car);                 // 0x004E0910
	virtual void Update(mcCar *car);                     // 0x004DFF40
	virtual void Draw(mcCar *car, const Vector3 *position);	// 0x004E0230

	enum { MaxHits = 8 };

	// A ring on the shield where something hit it.
	struct Hit {
		Hit() : Position(0.0f, 0.0f, 1.0f), Time(100.0f), Size(1.0f), Duration(1.0f) {}

		Vector3 Position;                            // on the car
		float Time;                                  // +0x0C, seconds since then
		float Size;                                  // +0x10
		float Duration;                              // +0x14
	};

	Hit Hits[MaxHits];                                   // +0x28
	int NextHit;                                         // +0xE8
	float Flash;                                         // +0xEC, 1 after a hit, a guess
	float LastHitTime;                                   // +0xF0
};

class mcPowerUpQuadDamage : public mcPowerUp {
public:
	mcPowerUpQuadDamage();                               // 0x004E0930

	virtual bool Activate(mcCar *car, int);              // 0x004E0950
	virtual void Deactivate(mcCar *car);                 // 0x004E0970
};

class mcPowerUpBouncy : public mcPowerUp {
public:
	mcPowerUpBouncy();                                   // 0x004E0990

	virtual bool Activate(mcCar *car, int);              // 0x004E09C0
	virtual void Deactivate(mcCar *car);                 // 0x004E0A30
};

class mcPowerUpGo : public mcPowerUp {
public:
	mcPowerUpGo();                                       // 0x004E0A90

	virtual bool Activate(mcCar *car, int);              // 0x004E0AC0
	virtual void Deactivate(mcCar *car);                 // 0x004DFBF0, merged with that of mcPowerUpIce
};

class mcPowerUpStop : public mcPowerUp {
public:
	mcPowerUpStop();                                     // 0x004E0AF0

	virtual bool Activate(mcCar *car, int);              // 0x004E0B20
	virtual void Deactivate(mcCar *car);                 // 0x004DFBF0, merged with that of mcPowerUpIce
};

class mcPowerUpPulse : public mcPowerUp {
public:
	mcPowerUpPulse();                                    // 0x004E0B40

	virtual bool Virtual04() { return false; }
	virtual bool Activate(mcCar *car, int);              // 0x004E0B80
	virtual void Update(mcCar *car);                     // 0x004E0C00

	float ForceCoef;                                     // +0x28, these four are for mcForceFieldManager::GetActiveForceField
	float MinForceRadius;                                // +0x2C
	float MinRadius;                                     // +0x30
	float MaxRadius;                                     // +0x34
	float Height;                                        // +0x38, over the car
	mcExplosion *Explosion;                              // +0x3C
};

class mcPowerUpDecoy : public mcPowerUp {
public:
	mcPowerUpDecoy();                                    // 0x004E0C90
};

class mcPowerUpGuns : public mcPowerUp {
public:
	mcPowerUpGuns();                                     // 0x004E0CB0

	virtual bool Activate(mcCar *car, int) { return false; }
	virtual bool StartShooting(mcCar *car, bool backwards);	// 0x004E0CE0
	virtual void UpdateShooting(mcCar *car);             // 0x004E0D10
	virtual void DrawShooting(mcCar *car, bool backwards) {}
};

class mcPowerUpMissile : public mcPowerUp {
public:
	mcPowerUpMissile();                                  // 0x004E0D40

	virtual bool Activate(mcCar *car, int) { return false; }
	virtual bool StartShooting(mcCar *car, bool backwards);	// 0x004E0D70
	virtual void DrawShooting(mcCar *car, bool backwards) {}
};

// The names of the kinds in the files. After them come "(dontuse)" and "InvalidPowerup". 0x00662E88, our name.
extern const char *PowerUpNames[];

#endif
