// The file name is ours: the code is between pedmodel.cpp and the instances for the physics in the exe.
#include "mcped/pedbrain.h"

#include <string.h>
#include "cranimation/animation.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "mcfe/cheatcodes.h"
#include "mcped/pedmodel.h"



// 0x005427F0
void mcPedAnimator::Reset()
{
	Animation = mcPedModelData::ANIM_STAND;
	Loop = false;
	OwnMovement = false;
	Frame = 0.0f;
	Finished = false;
}

// 0x00542810
void mcPedAnimator::Play(int animation, bool loop, int frame, bool ownMovement)
{
	Animation = animation;
	Frame = frame;
	Loop = loop;
	OwnMovement = ownMovement;
	Finished = false;
}

// 0x00542840
void mcPedAnimator::Update(mcPedModelType *type)
{
	const crAnimation *animation = type->Data->GetAnimation(Animation);
	Speed = datTimeManager::GetSeconds() * 30.0f;
	if (animation) {
		float step = Speed;
		float count = animation->FrameCount;
		if (count < Speed)
			step = count;
		if (Speed + Frame >= count) {
			if (Loop)
				Frame = step + Frame - count;
			Finished = true;
		} else {
			Finished = false;
			Frame = step + Frame;
		}
	}
}

// 0x005428F0
void mcPedAnimator::InitSpeeds()
{
	if (gfxPipeline::GetFrameInterval() == 1)	// 60 instead of 30 frames per second
		Speed = 0.5f;
	else
		Speed = 1.0f;
	if (Unknown006C38D4)
		Speed += Speed;
}

// The number of an animation in a file for a person, or -1.
// 0x00542920
int FindPedAnimation(const char *name)
{
	if (strcmp(name, "standpose_center:") == 0)
		return 0;
	if (strcmp(name, "stn_idle:") == 0)
		return 24;
	if (strcmp(name, "walk:") == 0)
		return 3;
	if (strcmp(name, "run:") == 0)
		return 4;
	if (strcmp(name, "stn_alert:") == 0)
		return 5;
	if (strcmp(name, "waveoff:") == 0)
		return 25;
	if (strcmp(name, "drawgun:") == 0)
		return 26;
	if (strcmp(name, "avoidl:") == 0)
		return 6;
	if (strcmp(name, "avoidr:") == 0)
		return 7;
	if (strcmp(name, "avoidl_hop:") == 0)
		return 8;
	if (strcmp(name, "avoidr_hop:") == 0)
		return 9;
	if (strcmp(name, "avoidl_step:") == 0)
		return 10;
	if (strcmp(name, "avoidr_step:") == 0)
		return 11;
	if (strcmp(name, "avoidl_bstep:") == 0)
		return 12;
	if (strcmp(name, "avoidr_bstep:") == 0)
		return 13;
	if (strcmp(name, "avoidl_jump:") == 0)
		return 14;
	if (strcmp(name, "avoidr_jump:") == 0)
		return 15;
	if (strcmp(name, "avoidl_spin:") == 0)
		return 16;
	if (strcmp(name, "avoidr_spin:") == 0)
		return 17;
	if (strcmp(name, "hit_under:") == 0)
		return 18;
	if (strcmp(name, "hit_over:") == 0)
		return 19;
	if (strcmp(name, "hit_ground:") == 0)
		return 20;
	if (strcmp(name, "ready:") == 0)
		return 21;
	if (strcmp(name, "set:") == 0)
		return 22;
	if (strcmp(name, "go:") == 0)
		return 23;
	if (strcmp(name, "stn_cheer:") == 0)
		return 27;
	if (strcmp(name, "stn_clap:") == 0)
		return 28;
	if (strcmp(name, "stn_look:") == 0)
		return 29;
	if (strcmp(name, "stn_wow:") == 0)
		return 30;
	if (strcmp(name, "stn_yell:") == 0)
		return 31;
	return -1;
}

// 0x00542C30
mcPedAnimator::mcPedAnimator()
{
	InitSpeeds();
	Reset();
}

// LINK merged what follows with functions of other files.
// 0x005C3560
mcPedAnimator::~mcPedAnimator()
{
}
