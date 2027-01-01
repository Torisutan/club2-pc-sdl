// The code is around 0x004CFC40. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARDAMAGE_H
#define MCGAME_CARDAMAGE_H

#include "vector/vector3.h"
#include "vector/vector4.h"
#include "vehicle/damage.h"

class mcCar;
class phCollider;
class phImpact;
class phInst;
class vehSim;

// The damage of a car as it goes over the network.
struct mcDamageState {
	float Damage;                                        // +0x00
	bool OutOfControl;                                   // +0x04, a guess
	bool DamagedOut;                                     // +0x05
	bool Explodes;                                       // +0x06
	signed char Player;                                  // +0x07, who did it, or -1. This and the next two are for the results.
	int Unknown08;                                       // +0x08
	signed char Unknown0C;                               // +0x0C
};

class mcCarDamage : public vehDamage {
public:
	mcCarDamage();
	~mcCarDamage();

	virtual void FileIO(datParser &parser);
	virtual void Reset();
	virtual void Update();
	virtual void Virtual28(phImpact *impact, phInst *inst);	// 0x004D0630, a collision
	virtual void AddDamage(float damage);                // 0x004CFD10
	virtual float GetScale(const phCollider *other) const;	// 0x004CF910, for the damage that another object does

	void Init(mcCar *car, const char *name);             // 0x004CFC40
	void Repair();                                       // 0x004CF720
	// 0x004CFE20, a blow. Our names. With byForce, the damage goes with the force and only a FatalBlow destroys the car.
	void Hit(const Vector3 &position, const Vector3 &impulse, phCollider *other, bool byForce, bool fromBelow);
	void Explode();                                      // 0x004CF740, sparks and a sound
	void SetState(const mcDamageState &state, const Vector3 &position);	// 0x004CF7A0

	float GetDamage() const { return Damage; }
	float GetMaxDamage() const { return MaxDamage; }
	bool IsBurning() const                               // our name
	{
		float damage = Damage;
		if (damage >= MaxDamage * (9.0f / 11.0f))
			return true;
		return false;
	}

	mcCar *Car;                                          // +0x10
	vehSim *Sim;                                         // +0x14
	float MaxDamage;                                     // +0x18, the names up to RegenerateRate and those of the sparks are in FileIO
	float MedDamage;                                     // +0x1C
	float ImpactThreshold;                               // +0x20
	float WipeoutThreshold;                              // +0x24
	float WeightxferThreshold;                           // +0x28
	float ExplodeThreshold;                              // +0x2C
	float JoltThreshold;                                 // +0x30
	float FatalBlow;                                     // +0x34
	float RegenerateRate;                                // +0x38
	float WipeoutDelay;                                  // +0x3C
	float DamageOutDelay;                                // +0x40
	bool Unknown44;
	float DamageScale;                                   // +0x48, for AddDamage
	float Unknown4C;                                     // +0x4C, for a blow of another car
	float Unknown50;                                     // +0x50, of the damage that this car does to others
	float SendDelay;                                     // +0x54, before the damage goes over the network again, a guess
	float Damage;                                        // +0x58
	float NewDamage;                                     // +0x5C, a guess
	float Unknown60;                                     // +0x60, seconds until the car is whole again, a guess
	float ExplodeImpulse;                                // +0x64
	float LastImpulse;                                   // +0x68
	Vector3 LastPosition;                                // +0x6C, on the car
	Vector4 SparkStartColor;                             // +0x78
	Vector4 SparkEndColor;                               // +0x88
	Vector3 SparkVelVar;                                 // +0x98
	Vector3 RoofSparkVelVar;                             // +0xA4
	float SparkLifeTime;                                 // +0xB0
	float SparkEmitMod;                                  // +0xB4
	float SparkSize;                                     // +0xB8
	int BottomOutCap;                                    // +0xBC
	bool IsBike;                                         // +0xC0, set by the races for the flag and the bomb
	bool ExplodeNext;                                    // +0xC1, the next Update explodes the car
	bool Exploded;                                       // +0xC2
	bool HitFromRight;                                   // +0xC3, a guess
	unsigned short Collisions;                           // +0xC4, a bit for each player that the car touches
};

#endif
