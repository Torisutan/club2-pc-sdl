#include "agesnd/song.h"
#include "agesnd/system.h"
#include "core/new.h"


sndSong *sndSong::Songs;
int sndSong::Count;

// 0x005D88F0
sndSong *sndSong::Get(int number)
{
	return &Songs[number];
}

// 0x005D8900
int sndSong::GetCount()
{
	return Count;
}

// #line gives an allocation its original line number, which the exe holds.
// 0x005D8910
void sndSong::Init(int count)
{
#line 21
	Songs = NEW sndSong[count];
	Count = count;
}

// 0x005D8940
void sndSong::Reset()
{
	for (int i = 0; i < Count; i++) {
		Songs[i].Status = SONG_STOPPED;
		Songs[i].Number = i;
	}
}

// 0x005D8980
void sndSong::Quit()
{
	delete[] Songs;
}

// 0x005D8990
void sndSong::Load(int bank, int attributes, const char *name)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = bank;
	strcpy(sndSystem::Parameters.Text, name);
	sndSystem::AddCommand(SONG_COMMAND, SONG_LOAD, sndSystem::Parameters.Int, sndTextCommandSize(name));

	sndSystem::Parameters.Int[1] = 0x10;
	sndSystem::Parameters.Int[2] = attributes;
	sndSystem::AddCommand(SONG_COMMAND, SONG_SET_ATTR, sndSystem::Parameters.Int);
}

// 0x005D8A10
void sndSong::Unload()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SONG_COMMAND, SONG_UNLOAD, sndSystem::Parameters.Int);
}

// 0x005D8A30
void sndSong::Play()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SONG_COMMAND, SONG_PLAY, sndSystem::Parameters.Int);
	Status = SONG_PENDING;
}

// 0x005D8A60
void sndSong::Pause()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SONG_COMMAND, SONG_PAUSE, sndSystem::Parameters.Int);
}

// 0x005D8A80
void sndSong::Resume()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SONG_COMMAND, SONG_RESUME, sndSystem::Parameters.Int);
}

// 0x005D8AA0
void sndSong::Stop()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SONG_COMMAND, SONG_STOP, sndSystem::Parameters.Int);
}

// 0x005D8AC0
void sndSong::SetVolume(float volume)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = sndDriverVolume(volume);
	sndSystem::AddCommand(SONG_COMMAND, SONG_SET_VOLUME, sndSystem::Parameters.Int);
}

// 0x005D8B00
int sndSong::IsPlaying()
{
	return Status == SONG_PLAYING || Status == SONG_PLAYING_LOOPED || Status == SONG_PENDING;
}

// 0x005D8B20
int sndSong::IsPaused()
{
	return Status == SONG_PAUSED || Status == SONG_PAUSED_LOOPED;
}

// 0x005D8290
int sndSong::GetStatus()
{
	return Status;
}

// 0x005D82B0
void sndSong::SetStatus(int status)
{
	Status = status;
}

// 0x005D8B40
void sndSong::StopAll()
{
	for (int i = 0; i < Count; i++)
		Songs[i].Stop();
}
