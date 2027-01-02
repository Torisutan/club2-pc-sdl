// The file name is banger.cpp. mcBanger, mcBangerFixed and the names of the values of a birth rule are in the exe; the other names are ours.
#ifndef MCBANGER_BANGER_H
#define MCBANGER_BANGER_H

#include "mcai/railnetwork.h"
#include "mcbanger/bangertype.h"
#include "mclevel/propmodel.h"
#include "ph/inst.h"
#include "swptx/birth.h"

class crAnimation;
class crBlender;
class crSkeleton;
class mcBanger;
class mcCarDamage;

// Particles that come out of a banger.
class mcBangerBirthRule : public swPtxBirthRule {
public:
	mcBangerBirthRule();
	~mcBangerBirthRule();

	virtual const char *GetClassName();
	virtual const char *GetDirName() { return "tune/effects"; }
	virtual void FileIO(datParser &parser);

	static mcBangerBirthRule *Get(const char *name);
	bool Release();
	Vector3 GetPosition() const { return Position; }
	int GetCount(float strength) const                   // of the particles for an impact
	{
		float rate = EmitRate;
		if (ImpactStrengthAffectsSpawnRate)
			return (int)(rate * strength);
		return (int)rate;
	}

	bool InheritMatrix;                                  // +0x1954
	bool SprayAfterBroken;                               // +0x1955
	bool InheritCollisionVelocity;                       // +0x1956
	bool RecieveAmbientLighting;                         // +0x1957
	bool ImpactStrengthAffectsSpawnRate;                 // +0x1958
	float MinForceToSpawn;                               // +0x195C
	float Emissive;                                      // +0x1960
	bool AlwaysOn;                                       // +0x1964
	int RefCount;                                        // +0x1968
	Vector3 Position;                                    // +0x196C
	float SpewTimeLimit;                                 // +0x1978, 0 for none
	float EmitRate;                                      // +0x197C

private:
	static HashTable Table;
};

// The model of a banger and what it is.
class mcBangerModel {
public:
	mcBangerModel();
	~mcBangerModel();

	void Init(const char *city, mcBangerType *type, const char *name);
	mcBangerType *GetType() const { return Type; }
	const char *GetName() const { return Type->Name; }

	mcPropModel Prop;                                    // +0x00
	mcBangerType *Type;                                  // +0x24
};

// One that nothing can touch.
class mcBangerGfx {
public:
	mcBangerGfx();
	~mcBangerGfx();

	void Init(const char *name, mcBangerType *type);
	void Reset();
	void InitLights();

	Matrix34 Matrix;                                     // +0x00
	mcBangerModel Model;                                 // +0x30
};

// One that never moves.
class mcBangerFixed : public phInst, public aiObstacle {
public:
	mcBangerFixed();
	virtual ~mcBangerFixed();

	virtual int GetType() const { return 4; }
	virtual bool OnImpact(phImpact *impact, phInst *other);
	virtual const Matrix34 &GetObstacleMatrix();
	virtual const Vector3 &GetVelocity();
	virtual float GetSize(Vector2 &size);
	virtual int Virtual14() { return 3; }

	void Init(const char *name, mcBangerType *type);
	void Reset();
	void Remove();
	void InitLights();

	mcBangerModel Model;                                 // +0x50
	float Size;                                          // +0x78

private:
	void PlayBumpSound(float impulse);
	void AddParticles(int index, float strength);
};

// The bones of a banger with an animation.
class mcBangerAnimation {
public:
	mcBangerAnimation();
	~mcBangerAnimation();

	void Init(mcBanger *banger, int index);
	void Update(mcBanger *banger);
	void Play(crAnimation *animation);                   // or stops, for 0
	void Reset(mcBanger *banger);

	Matrix34 Root;                                       // +0x00
	Matrix34 *Matrices;                                  // +0x30
	crSkeleton *Skeleton;                                // +0x34
	crBlender *Blender;                                  // +0x38
	int Index;                                           // +0x3C, so that not all of a type move the same
};

// One of the pieces after it broke.
class mcBangerPart : public phInst {
public:
	enum { PART = 5 };

	mcBangerPart();
	virtual ~mcBangerPart();

	virtual int GetType() const { return PART; }
	virtual void Activated(phLevel *level);

	mcPropModel Prop;                                    // +0x40
	Vector3 Offset;                                      // +0x64
	mcBanger *Parent;                                    // +0x70
};

// Something that a car can knock over or break.
class mcBanger : public phInstBreakable {
public:
	enum { BANGER = 3 };
	enum { FLAG_BROKEN = 1, FLAG_GONE = 2 };

	mcBanger();
	virtual ~mcBanger();

	virtual int GetType() const { return BANGER; }
	virtual const Matrix34 &GetMatrix() const;
	virtual bool BeforeImpact(phImpact *impact, phInst *other);
	virtual bool OnImpact(phImpact *impact, phInst *other) { return true; }
	virtual void Activated(phLevel *level);
	virtual float GetBreakImpulse2() const;
	virtual bool Break(phImpact *impact, phLevel *level, phBreakResult &result);

	void Init(const char *name, mcBangerType *type);
	void Reset();                                        // puts it back where it was
	void Update(bool addParticles);
	void Remove(bool delete_);
	void InitLights();                                   // 0x00474420
	bool IsPlayerNear(float distance2) const;
	bool CanPutBack() const;
	void GetStartMatrix(Matrix34 &matrix) const;
	float GetTimeSinceBreak() const;
	void PlayImpactSound(phImpact *impact, phInst *inst);	// 0x00474660
	bool UpdatePart(const mcBangerPart *part);

	// phInst::BreakTime: when it broke, in 1/30 seconds. PartCount: how many parts it has. BreakFlags: the flags.
	// phInstBreakable::StartHeight to StartAngles: where it stood, with the height and the angles packed.
	mcBangerModel Model;                                 // +0x50
	mcBangerPart *Parts;                                 // +0x78
	mcBangerAnimation *Animation;                        // +0x7C

private:
	void PlayBreakSound(float time);
	void AddParticles(int index, float strength);
	void AddSparks(float strength);
};

// One that belongs to a race, with animations.
class mcRaceBanger : public mcBanger {
public:
	enum { MaxAnimations = 4 };

	mcRaceBanger();
	virtual ~mcRaceBanger();

	void LoadAnimation(int index, const char *name);
	void PlayAnimation(int index);                       // from 1 on, 0 for that of the type, less than 0 stops

	crAnimation *Animations[MaxAnimations];              // +0x80
};

class swPtxPool;
extern swPtxPool *BANGERPTX;                             // 0x00697B84, the particles of all bangers

#endif
