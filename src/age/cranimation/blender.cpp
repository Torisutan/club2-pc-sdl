// The file name is in the exe, next to the allocation.
// #line gives the allocation its original line number, which the exe holds.
#include "cranimation/blender.h"
#include "cranimation/skeleton.h"
#include "cranimation/skeldata.h"
#include "core/new.h"


// 0x005DD520
crBlender::crBlender(crSkeleton *skeleton, int slotCount, int, bool autoPose)
{
	Skeleton = skeleton;
	Unknown0C = 0;
	SlotCount = slotCount;
#line 21
	Slots = NEW crBlenderSlot[slotCount];
	AutoPose = autoPose;
	Updating = false;
	Blending = false;
}

// 0x005DD5A0
crBlender::~crBlender()
{
	delete[] Slots;
}

// 0x005DD300
void crBlender::Reset()
{
	for (int i = 0; i < SlotCount; i++)
		Slots[i].Reset();
	Updating = false;
	Blending = false;
}

// 0x005DD340
void crBlender::UpdateSlots()
{
	if (Updating)
		return;
	Updating = true;
	for (int i = 0; i < SlotCount; i++)
		if (Slots[i].IsActive())
			Slots[i].Update();
	Updating = false;
}

// 0x005DD390
void crBlender::Blend(crAnimFrame *frame)
{
	if (Blending) {
		if (frame)
			*frame = Frame;
		return;
	}
	Blending = true;
	if (!frame) {
		if (Skeleton)
			Frame.Init((Skeleton->Data->BoneCount + 1) * 3);
		Frame.Zero();
	}

	// What is below a slot that covers everything does not matter.
	int first;
	for (first = SlotCount - 1; first > 0; first--)
		if (!Slots[first].IsTransparent())
			break;

	if (!frame) {
		for (int i = first; i < SlotCount; i++)
			Slots[i].Blend(Frame);
	} else {
		for (int i = first; i < SlotCount; i++)
			Slots[i].Blend(*frame);
		Frame = *frame;
	}
	Blending = false;
}

// 0x005DD480
void crBlender::Pose()
{
	if (Skeleton)
		Frame.Pose(*Skeleton, true);
}

// 0x005DD4A0
bool crBlender::IsTransparent() const
{
	for (int i = 0; i < SlotCount; i++)
		if (!Slots[i].IsTransparent())
			return false;
	return true;
}

// 0x005DD4E0
bool crBlender::IsVisible() const
{
	for (int i = 0; i < SlotCount; i++)
		if (Slots[i].IsVisible())
			return true;
	return false;
}

// 0x005DD5F0
void crBlender::Update()
{
	UpdateSlots();
	Blend(0);
	if (AutoPose)
		Pose();
}
