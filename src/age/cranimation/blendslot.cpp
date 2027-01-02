// The code sits after blender.cpp in the exe. crBlender::crBlender does not know which registers the constructor below keeps, so
// this was another file. Its name is ours.
#include "cranimation/blender.h"
#include "cranimation/animation.h"
#include "data/callback.h"
#include "data/timemgr.h"
#include <SDL3/SDL_stdinc.h>
#include <math.h>


// 0x005DD620
void crBlenderSlot::Reset()
{
	Animation = 0;
	Frame = 0;
	Blender = 0;
	Active = false;
	Paused = false;
	Finished = false;
	Phase = 0.0f;
	Speed = 1.0f;
	BlendInEnd = 0.0f;
	BlendOutStart = 1.0f;
	Weight = 1.0f;
	FirstBone = 0;
	LastBone = -1;
	Unknown30 = false;
	Unknown31 = false;
	Loop = false;
	Hold = false;
	Locked = false;
	Callback = 0;
}

// 0x005DD670
crBlenderSlot::~crBlenderSlot()
{
	delete Callback;
}

// 0x005DD680
bool crBlenderSlot::IsTransparent() const
{
	if (!Active || Unknown31 || Weight != 1.0f || Phase < BlendInEnd || Phase > BlendOutStart || FirstBone != 0 || LastBone != -1)
		return true;
	if (Blender)
		return Blender->IsTransparent();
	return false;
}

// 0x005DD6D0
bool crBlenderSlot::IsVisible() const
{
	if (!Active || 0.0f == Weight)
		return false;
	if (Animation) {
		if (BlendInEnd > 0.0f && Phase == 0.0f)
			return false;
		if (BlendOutStart < 1.0f && Phase == 1.0f)
			return false;
	} else if (Blender)
		return Blender->IsVisible();
	return true;
}

// 0x005DD740
void crBlenderSlot::Blend(crAnimFrame &frame)
{
	if (!IsVisible())
		return;

	int count = frame.Count;
	crTempAnimFrame temp(count, (short *)alloca(crAnimFrame::RoundUp(count) * sizeof(short)));
	if (Animation) {
		float weight = Phase < BlendInEnd ? Phase / BlendInEnd
			: Phase > BlendOutStart ? 1.0f - (Phase - BlendOutStart) / (1.0f - BlendOutStart) : 1.0f;
		weight *= Weight;
		// At phase 0 and 1 GetFrame only returns the frame, without a copy, so this blends with whatever is in temp.
		Animation->GetFrame(temp, Phase);
		frame.Blend(weight, frame, temp, FirstBone, LastBone);
	} else if (Frame) {
		temp = *Frame;
		frame.Blend(Weight, frame, temp, FirstBone, LastBone);
	} else if (Blender) {
		if (Weight == 1.0f && !Unknown30 && !Unknown31 && FirstBone == 0 && LastBone == -1)
			Blender->Blend(&frame);
		else {
			temp = frame;
			Blender->Blend(&temp);
			frame.Blend(Weight, frame, temp, FirstBone, LastBone);
		}
	}
}

// 0x005DD890
void crBlenderSlot::Stop()
{
	if (IsUsed()) {
		Active = false;
		if (Callback)
			Callback->Call(0);
		Callback = 0;
	}
}

// 0x005DD8D0
crBlenderSlot::crBlenderSlot()
{
	Unknown0C = 0;
	Reset();
}

// 0x005DD8E0
void crBlenderSlot::Update()
{
	Finished = false;
	if (!Active || Paused)
		return;

	if (Animation) {
		Phase += Speed / Animation->FrameCount * datTimeManager::GetSeconds() * 30.0f;
		if (Phase >= 1.0f) {
			Finished = true;
			if (Loop) {
				Phase = fmodf(Phase, 1.0f);
				BlendInEnd = 0.0f;
				BlendOutStart = 1.0f;
			} else if (Hold)
				Phase = 0.999f;
			else
				Stop();
		} else if (Phase < 0.0f) {
			Finished = true;
			if (Loop)
				Phase = fmodf(Phase + 100.0f, 1.0f);
			else if (Hold)
				Phase = 0.0f;
			else
				Stop();
		}
	} else if (Frame)
		Phase = 0.0f;
	else if (Blender) {
		Phase = 0.0f;
		Blender->UpdateSlots();
	}
}

// 0x005DD9D0
bool crBlenderSlot::Play(const crAnimation *animation)
{
	if (Locked)
		return false;
	if (IsUsed())
		Stop();
	Reset();
	Animation = animation;
	Active = true;
	return true;
}
