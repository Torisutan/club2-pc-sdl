// The least of the options of the game that the audio code needs. All names are ours.
#ifndef MCAUDIO_MCOPTIONS_H
#define MCAUDIO_MCOPTIONS_H

class mcOptions {
public:
	enum { Stereo, Surround, Mono, FourSpeakers };	// what these modes are is a guess

	void UpdateVolumes(bool changed);

	int Unknown00[11];
	float VolumeSettings[4];   // +0x02C, as set in the menu
	int Speakers;              // +0x03C
	int Unknown40[112];
	float Volumes[4];          // +0x200, the squares of the settings
	bool VolumesChanged;       // +0x210
};

extern mcOptions Options;

#endif
