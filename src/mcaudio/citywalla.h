// The file name is in the exe, the names in this file are ours.
#ifndef MCAUDIO_CITYWALLA_H
#define MCAUDIO_CITYWALLA_H

#include "atl/array.h"

class mcPlaylist;
class sndBank;
class sndControl;

// The voices of the crowd in each part of the city.
class mcCityWalla {
public:
	mcCityWalla();
	~mcCityWalla();

	void LoadRace(sndBank *bank);
	void UnloadRace();
	void Reset();
	void Stop();
	void Update();

private:
	atArray<mcPlaylist *> Playlists;     // +0x00
	sndControl *Control;                 // +0x08
	int Unknown0C;                       // +0x0C
	float Unknown10;                     // +0x10, seconds since the player left the part of the city of Hood
	int Hood;                            // +0x14, whose crowd speaks, -1 for none
};

#endif
