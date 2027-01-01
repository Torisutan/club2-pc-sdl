// Names: crAnimation in OpenMM2, code/midtown2/cr/cranimation.h (GPL-3.0). Load is in a message of the exe. The members and the other
// methods have our names.
#ifndef CRANIMATION_ANIMATION_H
#define CRANIMATION_ANIMATION_H

#include "vector/vector3.h"

class crAnimFrame;
class HashTable;
class Stream;
struct datResource;

// The poses of a skeleton over time.
class crAnimation {
public:
	enum { FLAG_LOOP = 1, FLAG_SHARED_TABLE = 4 };		// the second one says in which table the name is

	crAnimation();
	crAnimation(datResource &resource);
	~crAnimation();

	bool Load(Stream *stream);
	bool Load(const char *dir, const char *name, bool binary);

	// phase goes from 0 to 1. The result is a frame of the animation, or buffer when it lies between two of them.
	const crAnimFrame &GetFrame(crAnimFrame &buffer, float phase) const;

	int GetLastFrame() const { return FrameCount - 1; }	// our name
	void Release() { if (--RefCount == 0) delete this; }	// our name

	static crAnimation *Create(const char *dir, const char *name, bool binary);
	static crAnimation *Create(const char *name, bool binary);

	static float GetRange(int value);	// what 32767 stands for

	static float TranslationRange;

	unsigned short FrameCount;           // +0x00
	unsigned char ValueCount;            // +0x02, in each frame
	unsigned char Flags;                 // +0x03
	float Distance;                      // +0x04, how far the root moves
	crAnimFrame *Frames;                 // +0x08
	int RefCount;                        // +0x0C
	Vector3 Movement;                    // +0x10, of the root

private:
	static HashTable Table;
	static HashTable SharedTable;
};

#endif
