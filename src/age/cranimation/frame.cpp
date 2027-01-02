// The file name is in the exe, next to the allocation.
#include "cranimation/frame.h"
#include "cranimation/animation.h"
#include "cranimation/skeleton.h"
#include "cranimation/skeldata.h"
#include "core/new.h"
#include <math.h>
#include <stdlib.h>



// Sine for 512 steps of a full turn, and a quarter more for the cosine.
enum { SineSteps = 512, SineCount = SineSteps + SineSteps / 4 + 1 };
static float SineTable[SineCount];

struct SineTableInit {
	SineTableInit();
};

static SineTableInit InitSineTable;

// An angle is 65536 to the turn. The table gives two neighbours to interpolate between.
// 0x005DDA10
static void CosSin(unsigned short angle, float &cosine, float &sine)
{
	int step = angle >> 7;
	float t = (angle & 127) * (1.0f / 128.0f);
	float cos0 = SineTable[step + SineSteps / 4];
	float sin0 = SineTable[step];
	float sin1 = SineTable[step + 1];
	float cos1 = SineTable[step + SineSteps / 4 + 1];
	cosine = cos0 + (cos1 - cos0) * t;
	sine = sin0 + (sin1 - sin0) * t;
}

// Runs before the device exists, when the original still computes in double precision.
// 0x005DDA80
SineTableInit::SineTableInit()
{
	for (int i = 0; i < SineCount; i++)
		SineTable[i] = (float)sin(i * (double)(2.0f * PI / SineSteps));
}

// The empty constructor of the exe is at 0x0040BD60, because LINK merged it with others.
// 0x0040BD60
crAnimFrame::crAnimFrame()
{
	Count = 0;
	Values = 0;
}

// 0x005DDAC0
crAnimFrame::~crAnimFrame()
{
	delete[] Values;
}

// 0x005DDAD0
void crAnimFrame::Init(int count)
{
	if (Values) {
		Count = (unsigned short)count;
		return;
	}
	Count = (unsigned short)count;
	Size = (unsigned short)RoundUp(count);
	Values = NEW short[Size];
}

// Interpolates the short way around. The weights add up to 0x4000.
// 0x005DDB20
static short BlendAngle(int weightA, int weightB, int a, int b)
{
	int difference = a - b;
	if (difference > 0x7FFF)
		a -= 0x10000;
	else if (difference < -0x8000)
		a += 0x10000;
	return (short)((a * weightA + b * weightB) >> 14);
}

// 0x005DDB60
crAnimFrame &crAnimFrame::operator=(const crAnimFrame &frame)
{
	Count = frame.Count;
	for (int i = 0; i < Count; i++)
		Values[i] = frame.Values[i];
	return *this;
}

// Copies the bones that are turned by at least angle.
// 0x005DDB90
void crAnimFrame::CopyAbove(const crAnimFrame &frame, float angle)
{
	int limit = (int)(angle * (32767.0f / PI));
	for (int i = 0; i < Count; i += 3) {
		if (abs(frame.Values[i]) >= limit || abs(frame.Values[i + 1]) >= limit || abs(frame.Values[i + 2]) >= limit) {
			Values[i] = frame.Values[i];
			Values[i + 1] = frame.Values[i + 1];
			Values[i + 2] = frame.Values[i + 2];
		}
	}
}

inline void Swap(short &a, short &b)
{
	short value = a;
	a = b;
	b = value;
}

// 0x005DDC30
void crAnimFrame::Mirror(const crSkeletonData *skeleton)
{
	Values[0] = (short)(-Values[0]);
	int count = skeleton ? (skeleton->BoneCount + 1) * 3 : Count;
	for (int i = 4; i < count; i += 3) {
		Values[i] = (short)(-Values[i]);
		Values[i + 1] = (short)(-Values[i + 1]);
	}

	if (skeleton) {
		for (int i = 0; i < skeleton->BoneCount; i++) {
			int mirror = skeleton->Bones[i].Mirror;
			int index = skeleton->Bones[i].Index;
			if (mirror != -1 && mirror >= index) {
				Swap(Values[mirror * 3 + 3], Values[index * 3 + 3]);
				Swap(Values[mirror * 3 + 4], Values[index * 3 + 4]);
				Swap(Values[mirror * 3 + 5], Values[index * 3 + 5]);
			}
		}
	}
}

// 0x005DDD30
void crAnimFrame::Zero()
{
	for (int i = 0; i < Count; i++)
		Values[i] = 0;
}

// Turns around z, then y, then x.
// 0x005DDD60
static void MakeRotation(Matrix34 &m, const short *angles)
{
	float cosX, sinX, cosY, sinY, cosZ, sinZ;
	CosSin(angles[0], cosX, sinX);
	CosSin(angles[1], cosY, sinY);
	CosSin(angles[2], cosZ, sinZ);
	m.a.x = cosZ * cosY;
	m.a.y = sinZ;
	m.a.z = -(cosZ * sinY);
	m.b.x = sinY * sinX - sinZ * cosY * cosX;
	m.b.y = cosZ * cosX;
	m.b.z = sinZ * sinY * cosX + cosY * sinX;
	m.c.x = sinZ * cosY * sinX + sinY * cosX;
	m.c.y = -(cosZ * sinX);
	m.c.z = cosY * cosX - sinZ * sinY * sinX;
}

// 0x005DDE40
void crAnimFrame::Pose(crSkeleton &skeleton, bool translate) const
{
	int count = skeleton.Data->BoneCount;
	for (int i = 0; i < count; i++) {
		crBone &bone = skeleton.Bones[i];
		MakeRotation(bone.Local, &Values[i * 3 + 3]);
	}
	if (translate) {
		float scale = crAnimation::TranslationRange * (1.0f / 32767.0f);
		skeleton.Bones[0].Local.d.Set(Values[0] * scale, Values[1] * scale, Values[2] * scale);
	}
}

// 0x005DDEF0
Vector3 crAnimFrame::GetVector(int index) const
{
	float scale = crAnimation::GetRange(index * 3) * (1.0f / 32767.0f);
	const short *values = &Values[index * 3];
	return Vector3(values[0] * scale, values[1] * scale, values[2] * scale);
}

// 0x005DDF60
crTempAnimFrame::crTempAnimFrame(int count, short *values)
{
	Count = (unsigned short)count;
	Size = (unsigned short)RoundUp(count);
	Values = values;
}

// 0x005DDF90
crTempAnimFrame::~crTempAnimFrame()
{
	Values = 0;
}

// 0x005DDFC0
crAnimFrame &crAnimFrame::Blend(float weight, const crAnimFrame &a, const crAnimFrame &b)
{
	if (weight == 0.0f)
		return *this = a;
	if (weight == 1.0f)
		return *this = b;

	Count = a.Count;
	int weightB = (int)(weight * 16384.0f);
	int weightA = 16384 - weightB;
	int count = a.Count;
	const short *valuesA = a.Values;
	const short *valuesB = b.Values;
	short *values = Values;
	do
		*values++ = (short)((*valuesB++ * weightB + *valuesA++ * weightA) >> 14);
	while (--count);

	// The root can turn all the way around.
	Values[3] = BlendAngle(weightA, weightB, a.Values[3], b.Values[3]);
	Values[4] = BlendAngle(weightA, weightB, a.Values[4], b.Values[4]);
	Values[5] = BlendAngle(weightA, weightB, a.Values[5], b.Values[5]);
	return *this;
}

// 0x005DE0F0
crAnimFrame &crAnimFrame::Blend(float weight, const crAnimFrame &a, const crAnimFrame &b, int first, int last)
{
	if (last == -1)
		return Blend(weight, a, b);

	first = first * 3 + 3;
	last = last * 3 + 6;
	if (first == 0 && last == Count)
		return Blend(weight, a, b);

	Count = a.Count;
	int weightB = (int)(weight * 16384.0f);
	int weightA = 16384 - weightB;
	int count = last - first;
	short *values = Values + first;
	const short *valuesA = a.Values + first;
	const short *valuesB = b.Values + first;
	do
		*values++ = (short)((*valuesB++ * weightB + *valuesA++ * weightA) >> 14);
	while (--count);

	if (first <= 3) {
		Values[3] = BlendAngle(weightA, weightB, a.Values[3], b.Values[3]);
		Values[4] = BlendAngle(weightA, weightB, a.Values[4], b.Values[4]);
		Values[5] = BlendAngle(weightA, weightB, a.Values[5], b.Values[5]);
	}
	return *this;
}
