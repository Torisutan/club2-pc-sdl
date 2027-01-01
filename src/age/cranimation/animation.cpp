// The file name is in the exe, next to its allocations.
#include "cranimation/animation.h"
#include "cranimation/frame.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/string.h"
#include "vector/mathutil.h"
#include <malloc.h>
#include <math.h>
#include <new.h>


// #line gives an allocation its original line number, which the exe holds.

static void PlaceAnimation(datResource &resource);

float crAnimation::TranslationRange = 50.0f;
static datResourceType AnimationType(MAKE_MAGIC('A', 'N', 'I', '0'), PlaceAnimation);

HashTable crAnimation::Table(101);
HashTable crAnimation::SharedTable(101);

// 0x005DC9A0
crAnimation::crAnimation()
{
	FrameCount = 0;
	ValueCount = 0;
	Distance = 0.0f;
	Movement.Set(0.0f, 0.0f, 0.0f);
	Frames = 0;
	Flags = 1;
	RefCount = 1;
}

// 0x005DC9D0
float crAnimation::GetRange(int value)
{
	if (value < 3)
		return TranslationRange;
	return PI;
}

// 0x005DC9F0
const crAnimFrame &crAnimation::GetFrame(crAnimFrame &buffer, float phase) const
{
	if (FrameCount == 1 || phase <= 0.0f || phase >= 1.0f && Flags & FLAG_LOOP)
		return Frames[0];
	if (phase >= 1.0f)
		return Frames[FrameCount - 1];

	float position = phase * (FrameCount - !(Flags & FLAG_LOOP));
	int frame = (int)position;
	int next = frame + 1;
	if (next == FrameCount)
		return buffer.Blend(position - frame, Frames[frame], Frames[0]);
	return buffer.Blend(position - frame, Frames[frame], Frames[frame + 1]);
}

// 0x005DCAD0
crAnimation::~crAnimation()
{
	delete[] Frames;
	HashTable &table = Flags & FLAG_SHARED_TABLE ? SharedTable : Table;
	table.FUN_00612470(this);
}

// 0x005DCB30
int PackValue(float value, int index)
{
	float range = crAnimation::GetRange(index);
	if (value > range)
		Warningf("crAnimation.cpp, Pack Value<%f> > Range<%f>", value, range);
	return (int)(value / range * 32767.0f);
}

// 0x005DCB90
bool crAnimation::Load(Stream *stream)
{
	int flags, frameCount, valueCount;
	stream->ReadInt(&flags, 1);
	stream->ReadInt(&frameCount, 1);
	FrameCount = frameCount;
	stream->ReadInt(&valueCount, 1);
	ValueCount = valueCount;
	stream->ReadFloat(&Movement.x, 3);
	Distance = Movement.Mag();
	if (flags & 1)
		Flags |= FLAG_LOOP;
	else
		Flags &= ~FLAG_LOOP;

#line 194
	Frames = NEW crAnimFrame[FrameCount];
	for (int i = 0; i < FrameCount; i++) {
		Frames[i].Init(ValueCount);
		short *values = Frames[i].Values;
		for (int j = 0; j < ValueCount; j++) {
			float value;
			stream->ReadFloat(&value, 1);
			values[j] = PackValue(value, j);
		}
	}
	stream->Close();
	return true;
}

// How a compressed file stores one value: a constant, or a part of the scale in one of the integers of a frame.
struct crPackedValue {
	float Scale;
	float Base;
	short Index;                         // -1 for a constant
};

// 0x005DCD00
bool crAnimation::Load(const char *dir, const char *name, bool binary)
{
	Stream *stream = ASSETP->Open(dir, name, "anim", binary, true);
	if (!stream)
		return false;

	int magic = -1;
	int flags = 0;
	bool compressed = false;
	stream->ReadInt(&magic, 1);
	if (magic == MAKE_MAGIC('c', 'm', 'p', 0)) {
		compressed = true;
	} else if (magic == MAKE_MAGIC('a', 'n', 'i', 0)) {
		stream->ReadInt(&flags, 1);
	} else if (magic == MAKE_MAGIC('A', 'N', 'I', '1')) {
		return Load(stream);
	} else if (magic) {
		Errorf("crAnimation::Load(%s)- unsupported format identifier", name);
		stream->Close();
		return false;
	}

	int frameCount, valueCount;
	stream->ReadInt(&frameCount, 1);
	FrameCount = frameCount;
	stream->ReadInt(&valueCount, 1);
	ValueCount = valueCount;
	if (flags & 1) {
		stream->ReadFloat(&Movement.x, 1);
		stream->ReadFloat(&Movement.y, 1);
		stream->ReadFloat(&Movement.z, 1);
		if (fabsf(Movement.x) > fabsf(Movement.z))
			Distance = Movement.x;
		else
			Distance = Movement.z;
	} else {
		stream->ReadFloat(&Distance, 1);
		Movement.Set(0.0f, 0.0f, Distance);
	}
	if (stream->GetCh())
		Flags |= FLAG_LOOP;
	else
		Flags &= ~FLAG_LOOP;

	if (compressed) {
		crPackedValue *packed = (crPackedValue *)_alloca(ValueCount * sizeof(crPackedValue));
		int i;
		short unused, size;
		for (i = 0; i < ValueCount; i++) {
			stream->ReadFloat(&packed[i].Scale, 1);
			stream->ReadFloat(&packed[i].Base, 1);
			stream->ReadShort(&packed[i].Index, 1);
			stream->ReadShort(&unused, 1);
		}
		stream->ReadShort(&size, 1);
		unsigned int *bits = (unsigned int *)_alloca(size * sizeof(unsigned int));

#line 282
		Frames = NEW crAnimFrame[FrameCount];
		for (i = 0; i < FrameCount; i++) {
			Frames[i].Init(ValueCount);
			short *values = Frames[i].Values;
			stream->ReadInt(bits, size);
			for (int j = 0; j < ValueCount; j += 3) {
				if (packed[j].Index > -1) {
					unsigned int value = bits[packed[j].Index];
					values[j] = PackValue((value & 0x7FF) * packed[j].Scale * (1.0f / 2047.0f) + packed[j].Base, j);
					values[j + 1] = PackValue((value >> 11 & 0x3FF) * packed[j + 1].Scale * (1.0f / 1023.0f) + packed[j + 1].Base, j);
					values[j + 2] = PackValue((value >> 21) * packed[j + 2].Scale * (1.0f / 2047.0f) + packed[j + 2].Base, j);
				} else {
					values[j] = PackValue(packed[j].Base, j);
					values[j + 1] = PackValue(packed[j + 1].Base, j);
					values[j + 2] = PackValue(packed[j + 2].Base, j);
				}
			}
		}
	} else {
#line 303
		Frames = NEW crAnimFrame[FrameCount];
		for (int i = 0; i < FrameCount; i++) {
			Frames[i].Init(ValueCount);
			short *values = Frames[i].Values;
			for (int j = 0; j < ValueCount; j++) {
				float value;
				stream->ReadFloat(&value, 1);
				values[j] = PackValue(value, j);
			}
		}
	}
	stream->Close();
	return true;
}

// 0x005DD1B0
crAnimation::crAnimation(datResource &resource)
{
	resource.Place(Frames);
	for (int i = 0; i < FrameCount; i++)
		new (&Frames[i]) crAnimFrame(resource);
}

// 0x005DD1F0
static void PlaceAnimation(datResource &resource)
{
	new (resource.Data) crAnimation(resource);
}

// 0x005DD210
crAnimation *crAnimation::Create(const char *dir, const char *name, bool binary)
{
	crAnimation *resource = (crAnimation *)FUN_00614ef0(name, MAKE_MAGIC('A', 'N', 'I', '0'));
	if (resource)
		return resource;

	crAnimation *animation = (crAnimation *)Table.Access(name);
	if (!animation) {
#line 115
		animation = NEW crAnimation;
		if (!animation->Load(dir, name, binary)) {
			delete animation;
			animation = 0;
		} else {
			char scale[64];
			formatf(scale, sizeof(scale), "-scale=%f", TranslationRange);
			Table.Insert(name, animation);
		}
	} else {
		animation->RefCount++;
	}
	return animation;
}

// 0x005DD2E0
crAnimation *crAnimation::Create(const char *name, bool binary)
{
	return Create("anim", name, binary);
}
