// The file name and the text keywords are in the exe, the other names in this file are ours.
#ifndef MCAUDIO_MCSOUNDREF_H
#define MCAUDIO_MCSOUNDREF_H

#include "atl/array.h"
#include "data/base.h"
#include "vector/vector4.h"

class datBaseTokenizer;
class mcSoundFxArea;

// A sound file that a level names, and the spheres where it is heard.
class mcSoundRef : public datBase {
public:
	mcSoundRef();
	~mcSoundRef();

	void Load(datBaseTokenizer &tokenizer, const char *path);
	void Stop();
	void Update();

private:
	char *Name;                          // +0x04
	char *FileName;                      // +0x08
	atArray<Vector4> Bounds;             // +0x0C
	mcSoundFxArea *Sound;                // +0x14
};

// All of them in a level.
class mcSoundRefs : public datBase {
public:
	mcSoundRefs();
	~mcSoundRefs();

	void Load(datBaseTokenizer &tokenizer, const char *path, int count);
	void Stop();
	void Update();

private:
	atArray<mcSoundRef> Refs;            // +0x04
};

#endif
