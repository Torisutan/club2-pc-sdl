// The file name is ours. For the names see the header.
#include "mcped/pedbrain.h"

#include <float.h>
#include "cranimation/animation.h"
#include "cranimation/frame.h"
#include "cranimation/ragdoll.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/playermgr.h"
#include "mcped/ped.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "snd_control/control3d.h"
#include "vector/mathutil.h"


#define NUM(array) (sizeof(array) / sizeof(array[0]))

// The animations for a state. The brain takes any of them.
static const int StandAnimations[] = { mcPedModelData::ANIM_STAND };	// 0x0064EC98
static const int ScaredAnimations[] = { mcPedModelData::ANIM_ALERT, mcPedModelData::ANIM_WAVE_OFF, mcPedModelData::ANIM_DRAW_GUN };
static const int JumpAnimations[] = { mcPedModelData::ANIM_JUMP_LEFT, mcPedModelData::ANIM_JUMP_RIGHT };
static const int JumpLeftAnimations[] = { 6, 8, 10, 12, 14, 16 };	// see FindPedAnimation for the numbers
static const int JumpRightAnimations[] = { 7, 9, 11, 13, 15, 17 };
static const int HitAnimations[] = { 19, 18 };           // 0x0064ECE0
static const int CelebrateAnimations[] = { mcPedModelData::ANIM_STAND, mcPedModelData::ANIM_STAND, mcPedModelData::ANIM_STAND, 27, 28, 31 };
static const int LookAnimations[] = { 29 };              // 0x0064ED00
static const int WowAnimations[] = { 30 };               // 0x0064ED04

static float JumpSpeedFactor = 1.25f;                    // 0x00673704, when nothing is in the way

inline void mcPedBrain::SavePosition()
{
	SavedPosition = Ped->Mover.Position;
	SavedDirection = Ped->Mover.Direction;
	SavedPart = Ped->Mover.GetPart();
}

inline void mcPedBrain::SaveStandingPosition()
{
	SavedPosition = Ped->Mover.Position;
	SavedDirection = Ped->Mover.Direction;
	SavedPart = 0.0f;
}


static float MinDangerSpeed = 0.0f;                      // 0x006736E0

static float MaxDangerSpeed = 50.0f;

static float MinSeeDistance = 3.0f;

static float MaxSeeDistance = 50.0f;

static float MinJumpDistance = 2.5f;                     // 0x006736F0

static float MaxJumpDistance = 40.0f;

static float AheadWidth = 0.5f;

static float MinCosine = 0.9f;

static float MaxCosine = 0.98f;

// 0x005461C0
int mcPedBrain::FindDanger()
{
	if (!PLAYERMGR->IsValid(Player))
		return DANGER_NONE;
	const mcCar *car = PLAYERMGR->GetPlayer(Player)->GetCar();
	if (car->GetSim()->Mode == 1)
		return DANGER_NONE;

	float t;
	if (MinDangerSpeed == MaxDangerSpeed) {
		t = 1.0f;
	} else {
		float random = Ped->GetRandom();
		t = ((random * 0.25f + 1.0f) * car->Sim->GetSpeed() - MinDangerSpeed) / (MaxDangerSpeed - MinDangerSpeed);
		if (t < 0.0f)
			t = 0.0f;
	}
	float jumpDistance = (MaxJumpDistance - MinJumpDistance) * t + MinJumpDistance;
	float cosine = (MaxCosine - MinCosine) * t + MinCosine;
	Vector3 offset;
	offset.Subtract(Ped->Model.GetPosition(), car->Sim->GetInst()->GetPosition());
	float distance = Mag(offset.z, offset.x);
	if (distance < (MaxSeeDistance - MinSeeDistance) * t + MinSeeDistance) {
		Vector3 velocity;
		if (car->Sim->GetICS())
			car->Sim->GetICS()->GetLocalVelocity(Ped->Model.GetPosition(), velocity, 0);
		else
			velocity.Zero();
		Vector3 relative;
		relative.Scale(Ped->Mover.Direction, Ped->Mover.Speed);
		if (velocity.Mag2() < 1.0f) {
			velocity = -car->GetBackward();
		} else {
			relative.Subtract(velocity);
			velocity.Scale(velocity.InvLength());
		}
		if (relative.DotProduct(offset) * (-1.0f / distance) >= 0.0f) {
			float invMag = offset.InvLength();
			if (velocity.Dot(offset) * invMag > cosine) {
				if (distance < jumpDistance) {
					Vector3 right(velocity.z, 0.0f, -velocity.x);
					float side = right.Dot(offset);
					if (fabsf(side) < AheadWidth)
						return DANGER_AHEAD;
					if (side < 0.0f)
						return DANGER_LEFT;
					return DANGER_RIGHT;
				}
				return DANGER_NEAR;
			}
			if (distance < MinJumpDistance)
				return DANGER_TOUCHING;
			if (distance < MinSeeDistance)
				return DANGER_NEAR;
		}
	}
	return DANGER_NONE;
}

// 0x00546520
mcPedBrain::mcPedBrain()
{
	Ped = 0;
	Reset();
}

// 0x005453C0
void mcPedBrain::Reset()
{
	Danger = DANGER_NONE;
	DangerTime = 0.0f;
	State = STATE_NONE;
	NextState = STATE_NONE;
	StateTime = 0.0f;
	SavedPart = 0.0f;
	Returning = false;
	Player = 0;
	Animations = 0;
	NumAnimations = 0;
	SavedPosition.Zero();
	SavedDirection.Zero();
}

// 0x00545400
void mcPedBrain::Init(mcPed *ped)
{
	Ped = ped;
	Reset();
}

// 0x00545410
void mcPedBrain::HitGround()
{
	if (State == STATE_RAGDOLL) {
		if (Ped->Animator.Animation != mcPedModelData::ANIM_HIT_GROUND) {
			Ped->Animator.Play(mcPedModelData::ANIM_HIT_GROUND, false, 0, true);
			Ped->Mover.Speed = 0.0f;
		} else if (Ped->Inst.Ragdoll) {
			Ped->Inst.Ragdoll->Archetype->SetIncludeFlags(2, false);
		}
	}
}

// 0x00545460
float mcPedBrain::GetWalkSpeed(const crAnimation *animation)
{
	int count = animation->FrameCount;
	Vector3 start = animation->Frames[0].GetVector(0);
	Vector3 end = animation->Frames[count - 1].GetVector(0);
	float scale = 1.0f / (count * datTimeManager::GetSeconds());
	return end.FlatDist(start) * (Ped->Animator.Speed * scale);
}

// 0x005454E0
void mcPedBrain::GetFallVelocity(Vector3 &velocity, const crAnimation *animation)
{
	int count = animation->FrameCount / 4;
	if (count > 0) {
		Vector3 start = animation->Frames[0].GetVector(0);
		Vector3 end = animation->Frames[count - 1].GetVector(0);
		end.Subtract(start);
		float scale = 30.0f / count;
		Vector3 move;
		move.Scale(end, scale);
		move.y *= 2.0f;
		velocity.Set(move);
	} else {
		velocity.Set(ORIGIN);
	}
}

// 0x005455B0
void mcPedBrain::StartWaiting()
{
	Ped->Animator.Play(StandAnimations[Random.irand(NUM(StandAnimations))], true, 0, true);
	Ped->Mover.Speed = 0.0f;
	SavePosition();
}

// 0x00545630
void mcPedBrain::UpdateWaiting()
{
	Ped->Mover.UpdateWaiting();
	if (Danger > DANGER_NONE)
		NextState = STATE_SCARED;
}

// 0x00545650
void mcPedBrain::StartWalking()
{
	Ped->Animator.Play(mcPedModelData::ANIM_WALK, true, 0, true);
	float speed = 5.0f * MPH;
	const crAnimation *animation = Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_WALK);
	if (animation)
		speed = GetWalkSpeed(animation);
	Ped->Animator.Play(mcPedModelData::ANIM_WALK, true, Random.irand(Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_WALK)->FrameCount),
		true);
	Ped->Mover.Speed = speed;
}

// 0x00545700
void mcPedBrain::UpdateWalking()
{
	Ped->Mover.UpdateWalking();
	Ped->Inst.UpdatePosition();
	if (Danger > DANGER_NONE)
		NextState = STATE_SCARED;
	SavePosition();
}

// 0x00545770
void mcPedBrain::StartRunning()
{
	Ped->Animator.Play(mcPedModelData::ANIM_RUN, true, 0, true);
	float speed = 5.0f * MPH;
	const crAnimation *animation = Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_RUN);
	if (animation)
		speed = GetWalkSpeed(animation);
	Ped->Animator.Play(mcPedModelData::ANIM_RUN, true, Random.irand(Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_RUN)->FrameCount),
		true);
	Ped->Mover.Speed = speed;
}

// The same code as UpdateWalking, so the linker kept only one of them.
// 0x00545700
void mcPedBrain::UpdateRunning()
{
	Ped->Mover.UpdateWalking();
	Ped->Inst.UpdatePosition();
	if (Danger > DANGER_NONE)
		NextState = STATE_SCARED;
	SavePosition();
}

// 0x00545820
void mcPedBrain::StartScared()
{
	int animation = ScaredAnimations[Random.irand(NUM(ScaredAnimations))];
	if (Ped->Model.GetType()->Data->GetAnimation(animation)->FrameCount <= 1)
		animation = mcPedModelData::ANIM_ALERT;
	Ped->Animator.Play(animation, true, Random.irand(Ped->Model.GetType()->Data->GetAnimation(animation)->FrameCount), true);
	Ped->Mover.Speed = 0.0f;

	const mcCar *car;
	if (PLAYERMGR->IsValid(Player))
		car = PLAYERMGR->GetPlayer(Player)->GetCar();
	else
		car = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C)->GetCar();
	Vector3 direction;
	direction.Subtract(car->Sim->GetInst()->GetPosition(), Ped->Model.GetPosition());
	direction.Normalize();
	Ped->Mover.Direction.Set(direction.x, 0.0f, direction.z);
}

// 0x00545950
void mcPedBrain::UpdateScared()
{
	if (Danger == DANGER_NEAR) {
		if (StateTime > 5.0f && !Ped->Controlled && !Returning) {
			Ped->Mover.TurnAround();
			NextState = STATE_WALKING;
		}
	} else if (Danger > DANGER_NEAR) {
		NextState = STATE_JUMPING;
	} else if (Danger == DANGER_NONE) {
		if (Ped->Controlled)
			NextState = Ped->Mover.Path.IsRoute() ? STATE_CONTROLLED : STATE_STANDING;
		else
			NextState = Returning == true ? STATE_RETURNING : STATE_WALKING;
	}
	Ped->Mover.UpdateScared();
	Ped->Inst.UpdatePosition();
}

// 0x005459F0
void mcPedBrain::UpdateJumping()
{
	if (Ped->Animator.Finished) {
		if (Ped->Animator.Animation != mcPedModelData::ANIM_ALERT) {
			Ped->Animator.Play(mcPedModelData::ANIM_ALERT, false,
				Random.irand(Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_ALERT)->FrameCount), true);
			Ped->Mover.Speed = 0.0f;
		} else if (Danger == DANGER_NONE) {
			NextState = STATE_RETURNING;
		}
	} else {
		Ped->Mover.UpdateJumping();
	}
	Ped->Inst.UpdatePosition();
}

// 0x00545AB0
void mcPedBrain::UpdateReturning()
{
	Ped->Mover.UpdateReturning();
	Ped->Inst.UpdatePosition();
	if (Danger > DANGER_NONE)
		NextState = STATE_SCARED;
}

// 0x00545AE0
void mcPedBrain::StartRagdoll()
{
	mcPedModelType *type = Ped->Model.GetType();
	snd3DControl *sound = type->ImpactSound;
	if (sound) {
		sound->SetPosition(Ped->Model.GetPosition());
		sound->Play();
	}
	AUDIOMGR->FUN_0052b310(Player, type->Female == 1);
	Ped->Animator.Play(HitAnimations[Random.irand(NUM(HitAnimations))], false, 0, true);
	Ped->Mover.Speed = 0.0f;
	if (Ped->Inst.Ragdoll) {
		Vector3 velocity;
		GetFallVelocity(velocity, type->Data->GetAnimation(Ped->Animator.Animation));
		velocity.Dot3x3(Ped->Inst.Ragdoll->InertialCS->GetMatrix());
		Ped->Inst.Ragdoll->InertialCS->SetVelocity(velocity);
	}
}

// 0x00545C40
void mcPedBrain::UpdateRagdoll()
{
	Ped->Inst.UpdateRagdoll();
}

// 0x00545C50
void mcPedBrain::StartLying()
{
	if (Ped->Controlled)
		Ped->DeactivateControlled();
	else
		Ped->Deactivate();
}

// 0x00545C70
void mcPedBrain::StartControlled()
{
	float speed = 5.0f * MPH;
	const crAnimation *animation = Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_WALK);
	if (animation)
		speed = GetWalkSpeed(animation);
	Ped->Mover.Speed = speed;
	Ped->Animator.Play(mcPedModelData::ANIM_WALK, true, Random.irand(Ped->Model.GetType()->Data->GetAnimation(mcPedModelData::ANIM_WALK)->FrameCount),
		true);
}

// 0x00545D00
void mcPedBrain::UpdateControlled()
{
	Ped->Mover.UpdateControlled();
	Ped->Inst.UpdatePosition();
	if (Ped->Mover.CanRecover() && Danger > DANGER_NONE)
		NextState = STATE_SCARED;
	SavePosition();
}

// 0x00545D80
void mcPedBrain::StartStanding()
{
	Ped->Animator.Play(StandAnimations[Random.irand(NUM(StandAnimations))], true, 0, true);
	Ped->Mover.Speed = 0.0f;
	SaveStandingPosition();
}

// 0x00545E00
void mcPedBrain::UpdateStanding()
{
	int result = Ped->Mover.UpdateIdle();
	if (Ped->Mover.CanRecover() && Danger > DANGER_NONE) {
		NextState = STATE_SCARED;
	} else if (result == -1 || (result == 1 && Ped->Animator.Finished)) {
		if (Ped->Mover.Path.IsAtEnd())
			Ped->DeactivateControlled();
		else if (Ped->Mover.Path.IsRoute())
			NextState = STATE_CONTROLLED;
	}
	SaveStandingPosition();
}

// 0x00545EC0
void mcPedBrain::StartIdle(int animation, bool loop, bool ownMovement)
{
	Ped->Animator.Play(animation, loop, 0, ownMovement);
	Ped->Mover.Speed = 0.0f;
	SaveStandingPosition();
}

// 0x00545F30
void mcPedBrain::UpdateStart()
{
	int animation = Ped->Animator.Animation;
	if (Ped->Animator.Finished && animation == mcPedModelData::ANIM_READY) {
		Ped->Animator.Play(mcPedModelData::ANIM_START, true, 0, false);
	} else if (animation == mcPedModelData::ANIM_GO) {
		int result = Ped->Mover.UpdateIdle();
		if (result == -1 || (result == 1 && Ped->Animator.Finished)) {
			if (Ped->Mover.Path.IsAtEnd())
				Ped->DeactivateControlled();
			else if (Ped->Mover.Path.IsRoute())
				NextState = STATE_CONTROLLED;
		}
		SaveStandingPosition();
	}
}

// 0x00545FF0
void mcPedBrain::PlayRandom(const int *animations, int count)
{
	Animations = animations;
	NumAnimations = count;
	int animation = Animations[Random.irand(0, count - 1)];
	int frame = 0;
	if (Ped->Model.GetType()->Data->GetAnimation(animation))
		frame = Random.irand(0, Ped->Model.GetType()->Data->GetAnimation(animation)->FrameCount - 1);
	Ped->Animator.Play(animation, true, frame, true);
	Ped->Mover.Speed = 0.0f;
	SaveStandingPosition();
}

// 0x005460E0
void mcPedBrain::UpdateRandom()
{
	int result = Ped->Mover.UpdateIdle();
	if (Ped->Mover.CanRecover() && Danger > DANGER_NONE) {
		NextState = STATE_SCARED;
	} else if (result == -1 || (result == 1 && Ped->Animator.Finished && Ped->Animator.Loop)) {
		if (Ped->Mover.Path.IsAtEnd())
			Ped->DeactivateControlled();
		else if (Ped->Mover.Path.IsRoute())
			NextState = STATE_CONTROLLED;
	}
	if (Ped->Animator.Finished)
		PlayRandom(Animations, NumAnimations);
	SaveStandingPosition();
}

// 0x00546530
bool mcPedBrain::FindJumpTarget(const crAnimation *animation, phIntersection *intersection)
{
	int count = animation->FrameCount;
	Vector3 start = animation->Frames[0].GetVector(0);
	Vector3 end = animation->Frames[count - 1].GetVector(0);
	phSegment segment;
	segment.Set(start, end);
	segment.StartPos.Dot(Ped->Model.Matrix);
	segment.EndPos.Dot(Ped->Model.Matrix);
	return PHLEVEL->TestSegment(&segment, intersection, &Ped->Inst, 0x11);
}

// 0x005466D0
void mcPedBrain::StartJumping()
{
	const mcPedModelType *type = Ped->Model.GetType();
	int side = 1;
	int animation;
	if (Danger == DANGER_RIGHT) {
		AUDIOMGR->FUN_0052b320(Player, type->Female == 1);
		animation = JumpRightAnimations[Random.irand(NUM(JumpRightAnimations))];
		side = -1;
	} else if (Danger == DANGER_LEFT) {
		AUDIOMGR->FUN_0052b320(Player, type->Female == 1);
		animation = JumpLeftAnimations[Random.irand(NUM(JumpLeftAnimations))];
	} else {
		AUDIOMGR->FUN_0052b320(Player, type->Female == 1);
		int index = Random.irand(NUM(JumpAnimations));
		animation = JumpAnimations[index];
		if (index == 1)
			side = -1;
	}
	Ped->Animator.Play(animation, false, 0, true);
	float speed = 5.0f * MPH;
	const crAnimation *jump = type->Data->GetAnimation(animation);
	if (jump) {
		speed = GetWalkSpeed(jump);
		phIntersection intersection;
		if (FindJumpTarget(jump, &intersection))
			speed = intersection.Distance * speed * 0.9f;
		else
			speed *= JumpSpeedFactor;
	}
	if (side < 0)
		speed = -speed;
	Ped->Mover.Speed = speed;
}

// 0x00546860
void mcPedBrain::StartReturning()
{
	Ped->Mover.StartReturn(SavedPosition, SavedDirection);
	if (Ped->Controlled)
		StartControlled();
	else
		StartWalking();
	Returning = true;
}

// 0x005468A0
void mcPedBrain::Update()
{
	if (!PLAYERMGR->IsValid(Player) || (PLAYERMGR->GetNumPlayers() && Danger == DANGER_NONE)) {
		float nearest = FLT_MAX;
		for (int i = PLAYERMGR->GetNumPlayers() - 1; i >= 0; i--) {
			if (PLAYERMGR->IsValid(i)) {
				Vector3 offset;
				offset.Subtract(PLAYERMGR->GetPlayer(i)->GetMatrix().d, Ped->Model.GetPosition());
				float distance = offset.Mag2();
				if (distance < nearest) {
					nearest = distance;
					Player = i;
				}
			}
		}
	}

	if (NextState != STATE_NONE && NextState != State) {
		State = NextState;
		NextState = STATE_NONE;
		switch (State) {
		case STATE_WAITING:
			StartWaiting();
			break;
		case STATE_WALKING:
			StartWalking();
			break;
		case STATE_RUNNING:
			StartRunning();
			break;
		case STATE_SCARED:
			StartScared();
			break;
		case STATE_JUMPING:
			StartJumping();
			break;
		case STATE_RETURNING:
			StartReturning();
			break;
		case STATE_RAGDOLL:
			StartRagdoll();
			break;
		case STATE_LYING:
			StartLying();
			break;
		case STATE_CONTROLLED:
			StartControlled();
			break;
		case STATE_STANDING:
			StartStanding();
			break;
		case STATE_DRAW_GUN:
			StartIdle(mcPedModelData::ANIM_DRAW_GUN, false, true);
			break;
		case STATE_WAVE_OFF:
			StartIdle(mcPedModelData::ANIM_WAVE_OFF, false, true);
			break;
		case STATE_START:
			StartIdle(mcPedModelData::ANIM_READY, false, false);
			break;
		case STATE_CELEBRATE:
			PlayRandom(CelebrateAnimations, NUM(CelebrateAnimations));
			break;
		case STATE_LOOK:
			PlayRandom(LookAnimations, NUM(LookAnimations));
			break;
		case STATE_WOW:
			PlayRandom(WowAnimations, NUM(WowAnimations));
			break;
		}
		StateTime = 0.0f;
	} else {
		switch (State) {
		case STATE_WAITING:
			UpdateWaiting();
			break;
		case STATE_WALKING:
			UpdateWalking();
			break;
		case STATE_RUNNING:
			UpdateRunning();
			break;
		case STATE_SCARED:
			UpdateScared();
			break;
		case STATE_JUMPING:
			UpdateJumping();
			break;
		case STATE_RETURNING:
			UpdateReturning();
			break;
		case STATE_RAGDOLL:
			UpdateRagdoll();
			break;
		case STATE_CONTROLLED:
			UpdateControlled();
			break;
		case STATE_STANDING:
		case STATE_DRAW_GUN:
		case STATE_WAVE_OFF:
			UpdateStanding();
			break;
		case STATE_START:
			UpdateStart();
			break;
		case STATE_CELEBRATE:
		case STATE_LOOK:
		case STATE_WOW:
			UpdateRandom();
			break;
		}
		StateTime += datTimeManager::GetSeconds();
	}

	int danger = FindDanger();
	if (danger != Danger && (danger != DANGER_NONE || DangerTime > 1.0f)) {
		Danger = danger;
		DangerTime = 0.0f;
	}
	if (Danger > DANGER_NONE)
		DangerTime += datTimeManager::GetSeconds();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcPedBrain::~mcPedBrain()
{
}
