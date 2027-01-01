// The file name and the text keywords are in the exe, the names in this file are ours.
#ifndef MCAUDIO_SIRENSOUND_H
#define MCAUDIO_SIRENSOUND_H

#include "data/base.h"

class datParser;
class snd3DControl;
class sndVolumeGroup;
class Vector3;

// The sirens of one city.
struct mcSirenData {
	const char *Bank;
	int NumVariants;
	const char *LongSound;     // a number is added when there are variants
	const char *RapidSound;    // 0 when the siren never changes
	const char *HiLowSound;
};

// The siren of a police car.
class mcSirenSound : public datBase {
public:
	mcSirenSound(int city);
	~mcSirenSound();

	void Init(sndVolumeGroup *group);
	void Reset();
	void Update();
	void SetPosition(const Vector3 &position);
	void SetDoppler(bool on);
	void FileIO(datParser &parser);

	bool IsOn() const { return On; }
	void SetOn(bool on) { On = on; }
	void SetBroken() { Broken = true; }

private:
	enum { Long, Rapid, HiLow };
	enum { MaxCities = 14 };

	const mcSirenData *Data;   // +0x04
	bool On;                   // +0x08
	int Mode;                  // +0x0C
	snd3DControl *Control;     // +0x10
	char LongName[32];         // +0x14
	int Variant;               // +0x34
	float LongVolume;          // +0x38
	float RapidVolume;         // +0x3C
	float HiLowVolume;         // +0x40
	float ModeTime;            // +0x44, until the next mode
	float ReverbClosest;       // +0x48
	float ReverbFurthest;      // +0x4C
	bool Broken;               // +0x50, the pitch falls until it is silent
	float Frequency;           // +0x54

	static mcSirenData Cities[MaxCities];
	static unsigned int Count;
};

#endif
