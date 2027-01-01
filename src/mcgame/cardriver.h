// The file names are character.c for the rider; the driver is after it. The names are ours.
#ifndef MCGAME_CARDRIVER_H
#define MCGAME_CARDRIVER_H

#include "ph/inst.h"
#include "ph/material.h"
#include "vehicle/driver.h"

class crAnimFrame;
class crAnimation;
class crRagdoll;
class crRagdollType;
class crSkeleton;
class crSkeletonData;
class gfxModel;
class gfxTexture;
class mcRider;
class mcSoundFx;
class vehCarSim;
class vehInput;

class mcCarDriver : public vehDriver {
public:
	mcCarDriver();                                       // 0x004DEF60
	~mcCarDriver();                                      // 0x004DEF80
};

// The character on a motorcycle for the physics, when he falls.
class mcRiderInst : public phInst {
public:
	mcRiderInst();                                       // 0x004D8710
	virtual ~mcRiderInst();                              // 0x004D8740
	virtual int GetType() const;                         // 0x004D8730
	virtual bool Virtual18(phImpact *impact, phInst *other);	// 0x004D8750

	mcRider *Rider;                                      // +0x40
};

// The character on a motorcycle. The animations have the names of the files.
class mcRider : public vehDriver {
public:
	enum { NONE = -1 };
	enum { STEER_STOP, STEER_SLOW, STEER_MED, STEER_FAST, STEER_DUCK, STEER_BRAKE, STEER_WHEELIE, STEER_BURNOUT, STEER_LOOK_RIGHT,
		STEER_LOOK_LEFT, STEER_REVERSE, STEER_FORWARD, STEER_RIGHT, STEER_LEFT, STEER_AIR_BRAKE, STEER_AIR_ROLL, NUM_STEER };
	enum { REVERSE, IDLE_LEAN_BACK, IDLE_TURN_RIGHT, IDLE_TURN_LEFT, IDLE_FLIP_OFF, RESET, SHIFT, BRAKE, HANDBRAKE, IMPACT_ARM_LEFT,
		IMPACT_ARM_RIGHT, IMPACT_LEG_FLAIL, EJECT_OVER, EJECT_FRONT, EJECT_BACK, EJECT_RIGHT, EJECT_LEFT, FLY_OVER, FLY_FRONT, FLY_BACK,
		FLY_RIGHT, FLY_LEFT, IMPACT_OVER, IMPACT_FRONT, IMPACT_BACK, IMPACT_RIGHT, IMPACT_LEFT, FINISH_OVER, FINISH_FRONT, FINISH_BACK,
		FINISH_RIGHT, FINISH_LEFT, CRASH_FLYING, CRASH_TWITCH, CRASH_CRINGE, CRASH_SIT_UP, NUM_ACTIONS };
	enum { PLAY_ONCE, PLAY_HOLD, PLAY_LOOP, PLAY_BACKWARD };	// what happens at the end
	enum { MaxPaints = 4 };

	mcRider();
	~mcRider();

	virtual void Reset();
	virtual void Update();
	virtual void Virtual28(int);                         // draws him
	virtual void Virtual2C(const Vector3 *impulse);
	virtual bool Virtual30(phImpact *impact, phInst *other);

	void Init(vehCarSim *carSim, vehInput *input, const char *name, const char *type, const char *character, bool isPlayer);	// 0x004D9220
	void InitRagdoll(const char *type);
	void LoadPaints(gfxModel *model, const char *name, bool isPlayer);
	void SetPaint(int paint);                            // 0x004D8F60
	void RestoreTexture();                               // 0x004D8F90
	void SetTexture(gfxModel *model, int paint);         // 0x004D8760
	void SetOwnTexture(gfxModel *model);                 // 0x004D87A0
	void ChangePaint(int paint)
	{
		Paint = paint;
		SetPaint(paint);
	}
	void Play(crAnimation *animation, int mode);         // 0x004D7FF0
	void SetAction(int action, int mode);              // 0x004D8040
	bool MirrorSteering(crAnimFrame &frame, int steer, int nextSteer);	// 0x004D8080
	bool MirrorAction(crAnimFrame &frame);               // 0x004D8110
	void ActivateRagdoll();                              // 0x004D8C10
	void FreeRagdoll();                                  // 0x004D8530

	vehCarSim *CarSim;                                   // +0x0D8
	vehInput *Input;                                     // +0x0DC
	crSkeletonData *SkeletonData;                        // +0x0E0
	crSkeleton *Skeleton;                                // +0x0E4
	short Steer;                                         // +0x0E8, STEER_STOP and so on
	short NextSteer;                                     // +0x0EA, what it blends to, or NONE
	short Unknown0EC;
	short Action;                                        // +0x0EE, or NONE
	crAnimation *SteerAnimations[NUM_STEER];             // +0x0F0
	crAnimation *Animations[NUM_ACTIONS];                // +0x130
	crAnimation *Animation;                              // +0x1C0, that of the action
	short Frame;                                         // +0x1C4
	short FrameStep;                                     // +0x1C6, the part of the way to the next frame
	short PlayMode;                                      // +0x1C8
	gfxModel *Model;                                     // +0x1CC
	int Unknown1D0;
	crRagdoll *Ragdoll;                                  // +0x1D4
	crRagdollType *RagdollType;                          // +0x1D8
	lvlMaterial Material;                                // +0x1DC
	mcSoundFx *WipeoutSound;                             // +0x230
	mcRiderInst *Inst;                                   // +0x234
	bool Unknown238;
	float IdleTime;                                      // +0x23C
	float Lean;                                          // +0x240, -1 to 1
	float LeanRate;                                      // +0x244
	float Blend;                                         // +0x248, from Steer to NextSteer
	float BlendRate;                                     // +0x24C
	int Unknown250;
	int Unknown254;
	Vector3 Up;                                          // +0x258, away from what he hit
	gfxTexture *Paints[MaxPaints];                       // +0x264
	gfxTexture *OwnTexture;                              // +0x274
	gfxTexture *PlayerTexture;                           // +0x278
	char *TextureName;                                   // +0x27C
	gfxTexture *CurrentTexture;                          // +0x280
	int NumPaints;                                       // +0x284
	int Paint;                                           // +0x288
};

#endif
