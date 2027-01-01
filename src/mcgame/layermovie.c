#include "mcgame/layermovie.h"

#include "data/args.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/mcdata.h"
#include "mcgame/movieplayer.h"


// 0x00409E20
mcLayerMovie::mcLayerMovie()
{
}

// 0x00409E40
const char *mcLayerMovie::GetName()
{
	return "movie";
}

// 0x00409E50
mcLayerMovie::~mcLayerMovie()
{
}

// 0x00409E60
void mcLayerMovie::Load()
{
	mcMoviePlayer::Create();
	AUDIOMGR->StartMovie();
	if (!mcMoviePlayer::Get()->Play(NextRace.MovieName))
		GAMESTATE->Post(mcGameStateBase::REQUEST_END_MOVIE);
	datArgParser::Get("nowidgets");
	Loaded = true;
}

// 0x00409EB0
void mcLayerMovie::Unload()
{
	mcMoviePlayer::Get()->Stop();
	mcMoviePlayer::Destroy();
	AUDIOMGR->StopMovie();
	mcLayer::Unload();
}
