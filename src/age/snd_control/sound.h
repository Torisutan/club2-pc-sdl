// The file name and all names in it are ours. The code of these classes is between that of bank.cpp in the exe.
#ifndef SND_CONTROL_SOUND_H
#define SND_CONTROL_SOUND_H

#include "atl/string.h"

class sndBank;

// Something with a name in a sound bank that a voice can play.
class sndSound {
public:
	enum { Sfx, Song, Stream };

	sndSound();
	virtual ~sndSound() {}

	virtual void AddUser() { UserCount++; }
	virtual void RemoveUser() { UserCount--; }
	virtual int GetUserCount() { return UserCount; }
	virtual void Unknown10() { Unknown08++; }
	virtual int GetType() = 0;
	virtual int IsLooped() = 0;
	virtual const char *GetName() = 0;

private:
	int UserCount;                       // +0x04
	int Unknown08;                       // +0x08
};

// A note of a program in a bank of samples.
class sndSoundSfx : public sndSound {
public:
	virtual ~sndSoundSfx() {}

	virtual int GetType() { return Sfx; }
	virtual int IsLooped() { return Looped; }
	virtual const char *GetName() { return Name; }

	void SetName(const char *name) { Name = name; }
	void SetFile(const char *file);

	int Program;                         // +0x0C
	int Note;                            // +0x10
	int Slot;                            // +0x14, of the bank in the driver, or -1
	int Looped;                          // +0x18
	int Unknown1C;                       // +0x1C
	atString Name;                       // +0x20
	atString File;                       // +0x28
};

// A sequence that plays the samples of another bank.
class sndSoundSong : public sndSound {
public:
	virtual ~sndSoundSong() {}

	virtual int GetType() { return Song; }
	virtual int IsLooped() { return 1; }
	virtual const char *GetName() { return Name; }

	void Set(sndBank *bank, const char *name);

	atString Name;                       // +0x0C
	sndBank *Bank;                       // +0x14
};

// A sound that is read from disk while it plays.
class sndSoundStream : public sndSound {
public:
	sndSoundStream() { Looped = true; }
	virtual ~sndSoundStream() {}

	virtual int GetType() { return Stream; }
	virtual int IsLooped() { return Looped; }
	virtual const char *GetName() { return Name; }

	atString Name;                       // +0x0C
	bool Looped;                         // +0x14
};

#endif
