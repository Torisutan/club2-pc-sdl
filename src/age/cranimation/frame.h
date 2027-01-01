// Names: crAnimFrame in OpenMM2, code/midtown2/cr/cranimframe.h (GPL-3.0), and the Midtown Madness 2 linker map.
// The values are short here, not float. CopyAbove, GetVector, crTempAnimFrame and the data members have our names.
#ifndef CRANIMATION_FRAME_H
#define CRANIMATION_FRAME_H

class crSkeleton;
class crSkeletonData;
class Vector3;
struct datResource;

// One pose of a skeleton: the position of the root, then three angles for each bone.
// 32767 stands for crAnimation::TranslationRange or for PI.
class crAnimFrame {
public:
	crAnimFrame();
	crAnimFrame(datResource &resource);
	~crAnimFrame();
	crAnimFrame &operator=(const crAnimFrame &frame);

	void Init(int count);
	void Zero();
	void Mirror(const crSkeletonData *skeleton);
	void CopyAbove(const crAnimFrame &frame, float angle);
	void Pose(crSkeleton &skeleton, bool translate) const;
	Vector3 GetVector(int index) const;                  // the position of the root for 0, or the angles of a bone

	// Goes from a (weight 0) to b (weight 1). The second version changes only the bones first to last; first 0 includes the
	// position, and last -1 means all bones.
	crAnimFrame &Blend(float weight, const crAnimFrame &a, const crAnimFrame &b);
	crAnimFrame &Blend(float weight, const crAnimFrame &a, const crAnimFrame &b, int first, int last);

	static int RoundUp(int count) { return (count + 7) & ~7; }

	unsigned short Count;                // +0x00
	unsigned short Size;                 // +0x02, Count rounded up
	short *Values;                       // +0x04
};

// A frame whose values are on the stack.
class crTempAnimFrame : public crAnimFrame {
public:
	crTempAnimFrame(int count, short *values);
	~crTempAnimFrame();

	crTempAnimFrame &operator=(const crAnimFrame &frame) { crAnimFrame::operator=(frame); return *this; }	// a guess
};

#endif
