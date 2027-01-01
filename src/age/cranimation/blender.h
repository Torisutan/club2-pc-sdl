// The file name is in the exe. Every name here is ours, after the pattern of crAnimation and crSkeleton.
#ifndef CRANIMATION_BLENDER_H
#define CRANIMATION_BLENDER_H

#include "cranimation/frame.h"

class crAnimation;
class crBlender;
class datCallback;

// One layer of a blender: an animation, a frame or another blender.
class crBlenderSlot {
public:
	crBlenderSlot();
	~crBlenderSlot();

	void Reset();
	bool Play(const crAnimation *animation);
	void Stop();
	void Update();
	bool IsTransparent() const;
	bool IsActive() const { return Active; }
	bool IsVisible() const;
	void SetPhase(float phase) { Phase = phase; }
	void SetSpeed(float speed) { Speed = speed; }
	void Blend(crAnimFrame &frame);

private:
	bool IsUsed() const { return Animation || Frame || Blender; }

public:
	const crAnimation *Animation;        // +0x00
	const crAnimFrame *Frame;            // +0x04
	crBlender *Blender;                  // +0x08
	int Unknown0C;                       // +0x0C
	bool Active;                         // +0x10
	bool Paused;                         // +0x11
	bool Finished;                       // +0x12, the animation passed one of its ends in the last update
	float Phase;                         // +0x14, 0 to 1
	float Speed;                         // +0x18
	float BlendInEnd;                    // +0x1C, phases where the full weight starts and ends
	float BlendOutStart;                 // +0x20
	float Weight;                        // +0x24
	int FirstBone;                       // +0x28
	int LastBone;                        // +0x2C, -1 for all
	bool Unknown30;                      // +0x30
	bool Unknown31;                      // +0x31
	bool Loop;                           // +0x32
	bool Hold;                           // +0x33, stay at the end instead of stopping
	bool Locked;                         // +0x34, refuse another animation
	datCallback *Callback;               // +0x38, called when the slot stops
};

// Blends its slots, the first at the bottom, and poses a skeleton with the result.
class crBlender {
public:
	crBlender(crSkeleton *skeleton, int slotCount, int unused, bool autoPose);
	~crBlender();

	void Reset();
	void Update();
	void UpdateSlots();
	void Blend(crAnimFrame *frame);
	void Pose();
	bool IsTransparent() const;
	bool IsVisible() const;

	crSkeleton *Skeleton;                // +0x00
	crAnimFrame Frame;                   // +0x04
	int Unknown0C;                       // +0x0C
	int SlotCount;                       // +0x10
	crBlenderSlot *Slots;                // +0x14
	bool AutoPose;                       // +0x18
	bool Updating;                       // +0x19, against blenders that contain each other
	bool Blending;                       // +0x1A
};

#endif
