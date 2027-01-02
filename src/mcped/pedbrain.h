// All names are ours. The states from 10 on are those of mcControlledPed.
#ifndef MCPED_PEDBRAIN_H
#define MCPED_PEDBRAIN_H

#include <math.h>
#include "vector/vector3.h"

class crAnimation;
class crAnimFrame;
class mcPed;
class mcPedModelType;
class phIntersection;

// Plays the animations of a person.
class mcPedAnimator {
public:
	mcPedAnimator();                                     // 0x00542C30
	~mcPedAnimator();                                    // empty

	void Reset();                                        // 0x005427F0
	void Play(int animation, bool loop, int frame, bool ownMovement);           // 0x00542810
	void Update(mcPedModelType *type);                   // 0x00542840
	void InitSpeeds();                                   // 0x005428F0, a guess

	int GetFrame() const { return (int)floorf(Frame); }

	int Animation;                                       // +0x00
	bool Loop;                                           // +0x04
	char OwnMovement;                                    // +0x05, the mover moves the person, not the animation
	short Finished;                                      // +0x06, or began again
	float Speed;                                         // +0x08, in frames per update
	float Frame;                                         // +0x0C
};

// Decides what a person does.
class mcPedBrain {
public:
	enum {
		STATE_NONE,
		STATE_WAITING,                                   // to cross a street
		STATE_WALKING,
		STATE_RUNNING,
		STATE_SCARED,                                    // looks at a car that comes near
		STATE_JUMPING,                                   // out of the way
		STATE_RETURNING,                                 // to its way
		STATE_RAGDOLL,
		STATE_LYING,
		STATE_STANDING = 10,
		STATE_CONTROLLED,                                // walks on the way that the race gives it
		STATE_DRAW_GUN,
		STATE_WAVE_OFF,
		STATE_START,
		STATE_CELEBRATE,
		STATE_LOOK,
		STATE_WOW
	};

	// What the car of the nearest player does.
	enum { DANGER_NONE, DANGER_NEAR, DANGER_LEFT, DANGER_AHEAD, DANGER_RIGHT, DANGER_TOUCHING };

	mcPedBrain();
	~mcPedBrain();

	void Reset();
	void Init(mcPed *ped);
	void Update();
	void HitGround();                                    // once the ragdoll is on the ground
	float GetSavedPart() const { return SavedPart; }
	void StartLying();                                   // once the ragdoll lies still

private:
	float GetWalkSpeed(const crAnimation *animation);    // in meters per second
	void GetFallVelocity(Vector3 &velocity, const crAnimation *animation);	// after the first quarter of the animation
	bool FindJumpTarget(const crAnimation *animation, phIntersection *intersection);	// whether something is in the way
	int FindDanger();

	void SavePosition();
	void SaveStandingPosition();
	void StartIdle(int animation, bool loop, bool ownMovement);
	void PlayRandom(const int *animations, int count);

	void StartWaiting();
	void UpdateWaiting();
	void StartWalking();
	void UpdateWalking();
	void UpdateRunning();                                // 0x00545700
	void StartRunning();
	void StartScared();
	void UpdateScared();
	void StartJumping();
	void UpdateJumping();
	void StartReturning();
	void UpdateReturning();
	void StartRagdoll();
	void UpdateRagdoll();
	void StartControlled();
	void UpdateControlled();
	void StartStanding();
	void UpdateStanding();
	void UpdateStart();
	void UpdateRandom();

public:
	mcPed *Ped;                                          // +0x00

private:
	int Danger;                                          // +0x04
	float DangerTime;                                    // +0x08, since when

public:
	int State;                                           // +0x0C
	int NextState;                                       // +0x10, STATE_NONE to stay in this one

private:
	Vector3 SavedPosition;                               // +0x14, on the curve, before it had to jump
	Vector3 SavedDirection;                              // +0x20

	float SavedPart;                                     // +0x2C

public:
	bool Returning;                                      // +0x30, to SavedPosition

private:
	float StateTime;                                     // +0x34, since the last change
	const int *Animations;                               // +0x38, for PlayRandom
	int NumAnimations;                                   // +0x3C
	int Player;                                          // +0x40, the nearest one
};

#endif
