// The file name and the names of the events are in the exe, the names in this file are ours.
#ifndef MCAUDIO_MCMUSIC_H
#define MCAUDIO_MCMUSIC_H

#include "atl/array.h"
#include "atl/string.h"
#include "data/base.h"
#include "data/wstring.h"
#include "snd_control/control.h"

struct IDirectMusicScript;
class sndBank;

// A list of songs or of lines of speech, by name.
class mcPlaylist {
public:
	mcPlaylist();
	virtual ~mcPlaylist();

	virtual void Clear();
	virtual bool Load(const char *name);
	virtual bool GetName(int index, char *name, int size);
	virtual int GetCount() { return Names.GetCount(); }
	virtual bool GetTitle(wchar_t *, int) { return false; }

	void SetPlays(int plays) { Plays = plays; }
	int GetPlays() const { return Plays; }
	int GetCurrent() const { return Current; }
	bool Play(sndControl *control, int index, bool wait);
	int PlayRandom(sndControl *control, bool wait);
	void AddStreams(sndBank *bank, bool looped);
	void AddAll(mcPlaylist *playlist);
	bool GetCurrentName(char *name, int size);

protected:
	atArray<atString> Names;             // +0x04
	short Current;                       // +0x0C
	int NotPlayed;                       // +0x10, one bit for each name, if there are less than 32
	int Plays;                           // +0x14, how many times more it may be played
};

// A list of the player's own files, with their titles.
class mcMP3Playlist : public mcPlaylist {
public:
	mcMP3Playlist();
	~mcMP3Playlist();

	virtual void Clear();
	virtual bool Load(const char *name);
	virtual bool GetName(int index, char *name, int size);
	virtual int GetCount() { return Count; }
	virtual bool GetTitle(wchar_t *title, int size);

	bool GetTitle(int index, wchar_t *title, int size);
	void Add(const char *file, const char *title);

private:
	int Count;                           // +0x18
	int Unknown1C;                       // +0x1C
	atArray<atWString> Titles;           // +0x20
};

// Passes the race's events on by name.
class mcMusicScript {
public:
	virtual ~mcMusicScript();

	void LoadRace();
	void UnloadRace();
	void RaceIntro();
	void RaceStart();
	void RaceDone();
	void PlayerWon();
	void PlayerCheckpoint();
	void OpponentWon();

private:
	bool SetVariable(const char *name, int value);
	bool Call(const char *routine);

	IDirectMusicScript *Script;          // +0x04
};

// Plays the music of the front end and of the race. Playlist 0 has all songs, 1 has those of the race, from 2 on they are the
// cities' lists, and the negative numbers are the lists of the player's own songs.
class mcMusic : public datBase {
public:
	mcMusic();
	~mcMusic();

	void SetGroup(sndVolumeGroup *group);
	void LoadRace();
	void UnloadRace();
	void Reset();
	void Update();
	void Stop();

	void RaceIntro();
	void RaceStart();
	void PlayerCheckpoint();
	void PlayerWon();
	void OpponentWon();
	void RaceDone();
	void StartRaceMusic();
	void Follow(int opponent);
	void LeaveRace();

	void StartFrontEnd(bool popup, bool second);
	void StopFrontEnd();
	void PauseFrontEnd();
	void StopMovie();
	void FadeFrontEnd(bool second);

	bool GetSongName(char *name, int size);
	bool GetWideSongName(wchar_t *name, int size);
	void SelectPlaylist(int playlist, bool play);
	int GetNumPlaylists();
	int GetNumUserPlaylists();
	int GetPlaylistNumber() const { return PlaylistNumber; }
	const wchar_t *GetUserPlaylistName() { return UserPlaylistNames[-PlaylistNumber - 1]; }	// while PlaylistNumber is less than 0
	void NextSong(bool samePlaylist);
	void PreviousSong(bool samePlaylist);
	void ShowSongName(int player);

	void AddUserPlaylist(const char *fileName);
	void AddUserSong(const char *fileName);

private:
	void PlaySong();
	void PlayNextSong();

	sndControl FrontEndControls[2];      // +0x04
	sndControl *RaceControl;             // +0x74
	sndControl *Control;                 // +0x78, the one that plays the songs
	bool SongStarted;                    // +0x7C
	bool InFrontEnd;                     // +0x7D
	int FrontEndCount;                   // +0x80
	sndBank *FrontEndBank;               // +0x84
	float Fades[2];                      // +0x88
	int Song;                            // +0x90
	mcPlaylist *Playlist;                // +0x94
	mcPlaylist *RacePlaylist;            // +0x98
	int PlaylistNumber;                  // +0x9C
	mcPlaylist *CruisePlaylist;          // +0xA0
	mcPlaylist *RaceMusicPlaylist;       // +0xA4
	mcPlaylist *RaceOverPlaylist;        // +0xA8
	mcPlaylist *AllSongs;                // +0xAC
	atArray<mcPlaylist *> FollowPlaylists;               // +0xB0
	atArray<mcPlaylist *> CityPlaylists;                 // +0xB8
	atArray<mcMP3Playlist *> UserPlaylists;              // +0xC0
	atArray<atWString> UserPlaylistNames;                // +0xC8
	mcMP3Playlist *LooseSongs;           // +0xD0
	sndVolumeGroup *Group;               // +0xD4
	mcMusicScript *Script;               // +0xD8
};

#endif
