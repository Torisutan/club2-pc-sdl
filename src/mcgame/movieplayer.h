// The class name and Play are in a message of the exe, the file name is movieplayer.cpp. The other names are ours.
#ifndef MCGAME_MOVIEPLAYER_H
#define MCGAME_MOVIEPLAYER_H

#include "data/base.h"
#include "gfx/binkplayer.h"

class txtSubtitles;

// Shows the movies before the front end and those between the races.
class mcMoviePlayer : public datBase {
public:
	mcMoviePlayer();
	virtual ~mcMoviePlayer();

	static mcMoviePlayer *Create();
	static void Destroy();
	static mcMoviePlayer *Get();

	bool Play(const char *name);
	void Stop();
	void Update();
	void Draw();
	bool IsFinished() { return Finished; }

private:
	static int FrameCount;                               // 0x006957B8, of this movie
	static mcMoviePlayer *Instance;                      // 0x006957BC

	txtSubtitles *Subtitles;                             // +0x04
	binkPlayer Player;                                   // +0x08
	bool HasSubtitles;                                   // +0x18
	bool FullScreen;                                     // +0x19, always, stretches the movie to the size of the screen
	bool Unknown1A;                                      // +0x1A
	bool Playing;                                        // +0x1B
	bool Finished;                                       // +0x1C
	bool Unknown1D;                                      // +0x1D
	float Time;                                          // +0x20, since the start
	gfxTexture *Texture;                                 // +0x24, for FullScreen
	int Width;                                           // +0x28
	int Height;                                          // +0x2C
};

#endif
