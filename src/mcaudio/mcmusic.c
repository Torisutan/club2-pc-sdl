#include "mcaudio/mcmusic.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcgame.h"
#include "mcgame/const.h"
#include "mcaudio/mcvolumegroup.h"
#include "agesnd/stream.h"
#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/random.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "mcgame/mcdata.h"
#include "mcgame/pausemenu.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mchud/popup.h"
#include "snd_control/bank.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

#include <string.h>


// In memory/allocator.c. core/new.h only has the one for single objects.
void operator delete[](void *block);

// 0x0052DC70
void mcMusic::SetGroup(sndVolumeGroup *group)
{
	Group = group;
}

// 0x0052DC80
void mcMusic::Stop()
{
	Playlist = 0;
	if (Control)
		Control->Stop();
}

// 0x0052DCA0
void mcMusic::RaceIntro()
{
	if (Script)
		Script->RaceIntro();
}

// 0x0052DCB0
void mcMusic::RaceStart()
{
	if (Script)
		Script->RaceStart();
}

// 0x0052DCC0
void mcMusic::PlayerCheckpoint()
{
	if (Script)
		Script->PlayerCheckpoint();
}

// 0x0052DCD0
void mcMusic::PlayerWon()
{
	if (Playlist == RaceMusicPlaylist) {
		RacePlaylist = 0;
		Playlist = RaceOverPlaylist;
		Fades[0] = 1.0f;
	}
	if (Script) {
		Script->PlayerWon();
		Script->RaceDone();
	}
}

// 0x0052DD20
void mcMusic::OpponentWon()
{
	if (Playlist == RaceMusicPlaylist) {
		RacePlaylist = 0;
		Playlist = RaceOverPlaylist;
		Fades[0] = 1.0f;
	}
	if (Script) {
		Script->OpponentWon();
		Script->RaceDone();
	}
}

// 0x0052DD70
void mcMusic::RaceDone()
{
	if (Script)
		Script->RaceDone();
}

// 0x0052DD80
bool mcMusic::GetWideSongName(wchar_t *name, int size)
{
	if (Playlist && Song != -1 && Playlist->GetCount() > 0 && !(Control && Group->GetVolume() < 0.0001f))
		return Playlist->GetTitle(name, size);
	return false;
}

// 0x0052DDD0
void mcMusic::StartFrontEnd(bool popup, bool second)
{
	FrontEndCount++;
	InFrontEnd = true;
	Playlist = 0;
	RacePlaylist = 0;
	FrontEndControls[0].SetGroup(Group);
	FrontEndControls[1].SetGroup(Group);
	Control = 0;
	sndSound *sound = BANKMGR->FindSound(FrontEndCount & 1 ? "Sequence:fe_hard_04" : "Sequence:fe_hard_02");
	FrontEndControls[0].SetSound(sound);
	sound = BANKMGR->FindSound("Sequence:fe_hard_03");
	FrontEndControls[1].SetSound(sound);
	Fades[0] = 0.0f;
	Fades[1] = 0.0f;
	if (second)
		FrontEndControls[1].Play();
	else
		FrontEndControls[0].Play();
}

// 0x0052DE90
void mcMusic::StopFrontEnd()
{
	InFrontEnd = false;
	FrontEndControls[0].Stop();
	FrontEndControls[1].Stop();
	Playlist = 0;
	RacePlaylist = 0;
}

// 0x0052DEC0
void mcMusic::PauseFrontEnd()
{
	FrontEndControls[0].Stop();
	FrontEndControls[1].Stop();
}

// 0x0052DEE0
void mcMusic::StopMovie()
{
	FrontEndControls[0].SetSound("Sequence:fe_hard_01");
	FrontEndControls[0].Play();
	FrontEndControls[0].SetVolume(0.7f);
}

// 0x0052DF10
void mcMusic::FadeFrontEnd(bool second)
{
	if (second) {
		Fades[0] = 1.0f;
		Fades[1] = 0.0f;
		FrontEndControls[1].SetVolume(1.0f);
		FrontEndControls[1].Play();
	} else {
		Fades[1] = 1.0f;
		Fades[0] = 0.0f;
		FrontEndControls[0].SetVolume(1.0f);
		FrontEndControls[0].Play();
	}
}

// 0x0052DF70
bool mcPlaylist::GetCurrentName(char *name, int size)
{
	return GetName(Current, name, size);
}

// 0x0052DF90
bool mcPlaylist::Play(sndControl *control, int index, bool wait)
{
	if (!control || index >= GetCount())
		return false;

	Current = index;
	if (GetCount() < 32)
		NotPlayed ^= 1 << index;
	control->Stop();

	char name[256];
	if (GetName(index, name, sizeof(name))) {
		if (strchr(name, ':')) {
			if (!strncmp("Stream:", name, 7)) {
				unsigned int start, size;
				strcat(name, ".mp3");
				if (!sndStream::FindFile(name + 7, &start, &size))
					return false;
			}
			control->SetSound(name);
		} else {
			char stream[256];
			unsigned int start, size;
			strcpy(stream, "Stream:");
			strcat(stream, name);
			strcat(stream, ".mp3");
			if (!sndStream::FindFile(stream + 7, &start, &size))
				return false;
			stream[strlen(stream) - 4] = 0;
			control->SetSound(stream);
		}
	}
	if (!wait)
		control->Play();
	return true;
}

// 0x0052E1D0
void mcMusic::PlaySong()
{
	if (!Control)
		return;
	if (!Playlist) {
		Control->Stop();
		return;
	}
	Control->SetVolume(1.0f);
	if (Song >= Playlist->GetCount())
		Song = 0;
	if (Song < 0) {
		Control->Stop();
		return;
	}
	SongStarted = false;
	Playlist->Play(Control, Song, false);
}

// 0x0052E240
void mcMusic::SelectPlaylist(int playlist, bool play)
{
	if (PlaylistNumber == playlist)
		return;

	AUDIOMGR->FadeMusic = false;
	if (UserPlaylists.GetCount() && playlist < 0) {
		PlaylistNumber = playlist;
		Playlist = UserPlaylists[-playlist - 1];
	} else if (playlist == 0) {
		PlaylistNumber = 0;
		Playlist = AllSongs;
	} else if (playlist == 1) {
		PlaylistNumber = playlist;
		Playlist = RacePlaylist;
	} else if (playlist <= CityPlaylists.GetCount() + 1 && CityPlaylists[playlist - 2] && CityPlaylists[playlist - 2]->GetCount()) {
		PlaylistNumber = playlist;
		Playlist = CityPlaylists[playlist - 2];
	} else {
		return;
	}
	if (play) {
		Song = 0;
		PlaySong();
	}
}

// 0x0052E320
int mcMusic::GetNumPlaylists()
{
	return CityPlaylists.GetCount() + 2;
}

// 0x0052E330
int mcMusic::GetNumUserPlaylists()
{
	return UserPlaylists.GetCount();
}

// 0x0052E340
bool mcMusic::GetSongName(char *name, int size)
{
	strncpy(name, "music_Off", size);
	if (Playlist && Song != -1 && !(Control && Group->GetVolume() < 0.0001f))
		return Playlist->GetCurrentName(name, size);
	return true;
}

// 0x0052E3B0
void mcMusic::ShowSongName(int player)
{
	mcHud *hud = PLAYERMGR->GetPlayer(player)->GetHud();
	if (!hud)
		return;
	hudSplashMgr *text = hud->Splash;
	if (!text)
		return;

	wchar_t title[100];
	if (GetWideSongName(title, 90)) {
		text->SetText(hudSplashMgr::SONG_NAME, title);
	} else {
		char name[128];
		if (!GetSongName(name, sizeof(name)))
			return;
		char *slash = strchr(name, '\\');
		if (!slash)
			slash = strchr(name, '/');
		if (slash)
			*slash = '_';
		slash = strchr(name, '\\');
		if (!slash)
			slash = strchr(name, '/');
		if (slash)
			*slash = 0;
		text->SetText(hudSplashMgr::SONG_NAME, STRINGTABLE.Get(name)->Text);
	}
	text->Start(hudSplashMgr::SONG_NAME);
}

// 0x0052E4A0
void mcPlaylist::AddStreams(sndBank *bank, bool looped)
{
	for (int i = 0; i < Names.GetCount(); i++) {
		if (Names[i])
			bank->AddStream(Names[i], looped);
	}
}

// 0x0052E500
bool mcPlaylist::GetName(int index, char *name, int size)
{
	if (index < Names.GetCount() && index >= 0) {
		strncpy(name, Names[index], size);
		return true;
	}
	return false;
}

// 0x0052E550
int mcPlaylist::PlayRandom(sndControl *control, bool wait)
{
	int tries = 2;
	int index = 0;
	do {
		if (!Plays)
			return 0;
		Plays--;
		if (GetCount()) {
			if (GetCount() == 1) {
				index = 0;
			} else if (GetCount() == 2) {
				Current ^= 1;
				index = Current;
			} else if (GetCount() >= 32) {
				do
					index = LocalRandom.irand() % GetCount();
				while (index == Current);
			} else {
				if (!NotPlayed)
					NotPlayed = (1 << GetCount()) - 1;
				do
					index = LocalRandom.irand() % GetCount();
				while (!(NotPlayed & (1 << index)));
			}
		}
	} while (!Play(control, index, wait) && --tries);
	return index;
}

// 0x0052E690
bool mcMP3Playlist::GetName(int index, char *name, int size)
{
	if (index < 0)
		return false;
	if (index >= Count)
		return false;
	strcpy(name, "Direct:");
	return mcPlaylist::GetName(index, name + 7, size - 7);
}


// 0x0052E6D0
bool mcMP3Playlist::GetTitle(int index, wchar_t *title, int size)
{
	if (index < 0)
		return false;
	if (index >= Count)
		return false;
	if (index < Titles.GetCount()) {
		int length = Titles[index].GetLength();
		if (length >= size)
			length = size - 1;
		memcpy(title, (const wchar_t *)Titles[index], length * sizeof(wchar_t));
		title[length] = 0;
		return true;
	}
	return false;
}

// 0x0052E8E0
mcMusic::mcMusic()
{
	Script = 0;
	Group = 0;
	RaceControl = 0;
	Control = 0;
	CruisePlaylist = 0;
	RaceMusicPlaylist = 0;
	RaceOverPlaylist = 0;
	AllSongs = 0;
	Playlist = 0;
	RacePlaylist = 0;
	PlaylistNumber = 1;
	LooseSongs = 0;
	Song = 0;
	InFrontEnd = false;
	FrontEndCount = 0;

	FrontEndBank = BANKMGR->Add("fe_hard", sndBank::Sequences);
	if (FrontEndBank) {
		for (int i = 1; i <= 4; i++) {
			char name[32];
			formatf(name, sizeof(name), "fe_hard_0%d", i);
			FrontEndBank->AddSequence(name, "fe_hard", 1);
		}
	}
}

// 0x0052EA10
mcMusic::~mcMusic()
{
	delete CruisePlaylist;
	delete RaceMusicPlaylist;
	delete RaceOverPlaylist;
	delete AllSongs;
	delete RaceControl;
	delete Script;
	BANKMGR->Unload("fe_hard");
	BANKMGR->Unload("stream");
}

// 0x0052EB20
void mcMusic::UnloadRace()
{
	Control = 0;
	Playlist = 0;
	RacePlaylist = 0;
	delete RaceControl;
	RaceControl = 0;

	int i;
	for (i = 0; i < FollowPlaylists.GetCount(); i++) {
		delete FollowPlaylists[i];
		FollowPlaylists[i] = 0;
	}
	FollowPlaylists.Resize(0);
	for (i = 0; i < CityPlaylists.GetCount(); i++) {
		delete CityPlaylists[i];
		CityPlaylists[i] = 0;
	}
	CityPlaylists.Resize(0);
	for (i = 0; i < UserPlaylists.GetCount(); i++)
		delete UserPlaylists[i];
	UserPlaylists.Resize(0);
	UserPlaylistNames.Resize(0);
	LooseSongs = 0;

	delete AllSongs;
	AllSongs = 0;
	delete CruisePlaylist;
	CruisePlaylist = 0;
	delete RaceMusicPlaylist;
	RaceMusicPlaylist = 0;
	delete RaceOverPlaylist;
	RaceOverPlaylist = 0;
	if (Script)
		Script->UnloadRace();
	BANKMGR->Unload("stream");
	AUDIOMGR->Update();
}

// 0x0052ED70
void mcMusic::NextSong(bool samePlaylist)
{
	if (!Control)
		return;

	AUDIOMGR->FadeMusic = false;
	int count = Playlist ? Playlist->GetCount() : 0;
	Song++;
	if (Song >= count) {
		int playlist = PlaylistNumber;
		if (playlist >= 0 && !samePlaylist) {
			playlist++;
			if (playlist >= GetNumPlaylists()) {
				playlist = -GetNumUserPlaylists();
				Song = -1;
			} else {
				Song = 0;
			}
			SelectPlaylist(playlist, false);
		} else {
			Song = -1;
		}
	}
	PlaySong();

	int player = 0;
	if (CurrentRace.Unknown159)
		player = CurrentRace.Unknown15C;
	ShowSongName(player);
}

// 0x0052EE30
void mcMusic::PreviousSong(bool samePlaylist)
{
	if (!Control)
		return;

	AUDIOMGR->FadeMusic = false;
	Song--;
	if (Song < 0) {
		int playlist = PlaylistNumber;
		if (playlist >= 0 && !samePlaylist) {
			if (playlist != 0 || Song < -1) {
				playlist--;
				if (playlist < GetNumUserPlaylists())
					playlist = GetNumPlaylists() - 1;
				SelectPlaylist(playlist, false);
				Song = Playlist ? Playlist->GetCount() - 1 : -1;
			}
		} else if (Song < -1) {
			Song = Playlist ? Playlist->GetCount() - 1 : -1;
		}
	}
	PlaySong();
	ShowSongName(CurrentRace.GetPlayer());
}

// 0x0052EEF0
void mcMusic::PlayNextSong()
{
	if (Playlist && Control) {
		Control->Stop();
		if (Song != -1) {
			Control->SetVolume(1.0f);
			SongStarted = false;
			Song = Playlist->PlayRandom(Control, false);
		}
	}
}

// 0x0052EF40
void mcMusic::Update()
{
	if (InFrontEnd) {
		for (int i = 0; i < 2; i++) {
			float &fade = Fades[i];
			if (fade > 0.0f) {
				fade -= datTimeManager::GetSeconds() * 0.1f;
				if (fade <= 0.1f) {
					FrontEndControls[i].Stop();
					fade = 0.0f;
				} else {
					FrontEndControls[i].SetVolume(fade);
				}
			}
		}
	}

	if (Control && !Control->IsPaused() && Control->GetVolume() > 0.0001f) {
		if (Playlist) {
			if (!Control->IsPlaying()) {
				if (SongStarted && !PAUSEMENU->OptionsPopup->Active) {
					if (PlaylistNumber < 0)
						NextSong(true);
					else
						PlayNextSong();
				} else {
					PlaySong();
				}
			} else if (Control->HasStarted()) {
				SongStarted = true;
			}
		}
		float &fade = Fades[0];
		if (RaceControl && fade > 0.0f) {
			fade -= datTimeManager::GetSeconds() * 0.5f;
			if (fade <= 0.05f) {
				RaceControl->Stop();
				fade = 0.0f;
			} else {
				RaceControl->SetVolume(fade);
			}
		}
	}
}

// 0x0052F0C0
mcPlaylist::mcPlaylist()
{
	Current = 0;
	NotPlayed = 0;
	Plays = 100000;
}

// 0x0052F0F0
void mcPlaylist::Clear()
{
	Names.Resize(0);
}

// 0x0052F100
void mcMP3Playlist::Clear()
{
	Count = 0;
	Unknown1C = 0;
	Titles.Resize(0);
	mcPlaylist::Clear();
}

// 0x0052F120
bool mcMP3Playlist::GetTitle(wchar_t *title, int size)
{
	return GetTitle(Current, title, size);
}

// 0x0052F200
void mcMusic::Reset()
{
	RacePlaylist = CruisePlaylist;
	if (UserPlaylists.GetCount() && PlaylistNumber < 0) {
		Playlist = UserPlaylists[-PlaylistNumber - 1];
	} else if (PlaylistNumber >= 2 && PlaylistNumber <= CityPlaylists.GetCount() + 1 && CityPlaylists[PlaylistNumber - 2]
		&& CityPlaylists[PlaylistNumber - 2]->GetCount()) {
		Playlist = CityPlaylists[PlaylistNumber - 2];
	} else if (PlaylistNumber == 0) {
		Playlist = AllSongs;
	} else {
		PlaylistNumber = 1;
		Playlist = RacePlaylist;
	}

	if (SongStarted && PlaylistNumber != 1)
		PlaySong();
	else
		PlayNextSong();
}

// 0x0052F2D0
void mcMusic::StartRaceMusic()
{
	if (Playlist == RacePlaylist && RaceMusicPlaylist) {
		RacePlaylist = RaceMusicPlaylist;
		Playlist = RaceMusicPlaylist;
		PlayNextSong();
	}
	if (Script)
		Script->RaceIntro();
}

// 0x0052F310
void mcMusic::Follow(int opponent)
{
	mcPlaylist *playlist = FollowPlaylists[opponent];
	if (playlist) {
		if (Playlist == RacePlaylist) {
			RacePlaylist = playlist;
			Playlist = playlist;
			PlayNextSong();
		} else {
			RacePlaylist = playlist;
		}
	}
}

// 0x0052F350
void mcMusic::LeaveRace()
{
	if (Playlist == RacePlaylist) {
		if (RacePlaylist != CruisePlaylist) {
			RacePlaylist = CruisePlaylist;
			Playlist = CruisePlaylist;
			PlayNextSong();
		}
	} else {
		RacePlaylist = CruisePlaylist;
	}
}

// 0x0052F390
mcPlaylist::~mcPlaylist()
{
	Clear();
}

// 0x0052F3E0
bool mcPlaylist::Load(const char *name)
{
	char path[256];
	char token[128];
	char line[256];
	bool everything = false;
	strncpy(path, name, sizeof(path) - 1);
	char *slash = strchr(path, '\\');
	while (slash) {
		*slash = '/';
		slash = strchr(path, '\\');
	}

	Stream *stream = 0;
	if (!datArgParser::Get("tuneplaylists")) {
		if (strrchr(path, '/'))
			strcpy(strrchr(path, '/') + 1, "everything");
		else
			strcpy(path, "everything");
		stream = ASSETP->Open("tune/audio/playlist", path, "plist", false, true);
		if (stream)
			everything = true;
	}
	if (!stream)
		stream = ASSETP->Open("tune/audio/playlist", name, "play", false, true);
	if (stream) {
		datTokenizer tokenizer("playlist", stream);
		if (everything) {
			strcpy(path, name);
			slash = strchr(path, '\\');
			while (slash) {
				*slash = '/';
				slash = strchr(path, '\\');
			}
			char *file = strrchr(path, '/');
			if (file)
				file++;
			else
				file = path;
			strcat(file, ".play");

			bool found = false;
			while (tokenizer.GetToken(token, sizeof(token))) {
				if (!_stricmp(file, token)) {
					found = true;
					break;
				}
			}
			if (!found) {
				stream->Close();
				return false;
			}
		}

		tokenizer.MatchToken("num_songs:");
		int count = tokenizer.GetInt();
		for (int i = 0; i < count;) {
			if (tokenizer.GetLine(line, sizeof(line)) <= 0)
				break;
			char *start = line;
			while (*start && *start <= ' ')
				start++;
			if (*start) {
				char *end = start;
				while (*end && *end > ' ' && *end != '#')
					end++;
				*end = 0;
				if (start != end) {
					Names.Append(atString(start));
					ReplaceSpaces((char *)(const char *)Names.Last());
					i++;
				}
			}
		}
		stream->Close();
		return true;
	}
	return false;
}

// 0x0052F740
void mcPlaylist::AddAll(mcPlaylist *playlist)
{
	if (!playlist)
		return;
	for (int i = 0; i < playlist->GetCount(); i++) {
		char name[128];
		if (playlist->GetName(i, name, sizeof(name))) {
			bool found = false;
			for (int j = 0; j < Names.GetCount() && !found; j++) {
				if (!_stricmp(name, Names[j]))
					found = true;
			}
			if (!found)
				Names.Append(atString(name));
		}
	}
}

// 0x0052F890
mcMP3Playlist::mcMP3Playlist()
{
	Count = 0;
	Unknown1C = 0;
}

// 0x0052F8C0
mcMP3Playlist::~mcMP3Playlist()
{
	Clear();
}

// 0x0052F910
void mcMP3Playlist::Add(const char *file, const char *title)
{
	Names.Append(atString(file));
	if (title) {
		Titles.Append(atWString(title));
		Count++;
	} else {
#line 1642
		char *copy = StringDuplicate(file, __FILE__, __LINE__);
		char *name = strrchr(copy, '\\');
		char *slash = strrchr(copy, '/');
		if (name < slash)
			name = slash;
		if (!name)
			name = copy;
		else
			name++;
		char *extension = strstr(name, ".mp3");
		if (extension)
			*extension = 0;
		Titles.Append(atWString(name));
		delete[] copy;
		Count++;
	}
}

// 0x0052FA20
void mcMusic::AddUserPlaylist(const char *fileName)
{
#line 815
	mcMP3Playlist *playlist = NEW mcMP3Playlist;
	playlist->Load(fileName);

	const char *name = strrchr(fileName, '\\');
	const char *slash = strrchr(fileName, '/');
	if (slash > name)
		name = slash;
	if (!name)
		name = fileName;
	else
		name++;

	char title[256];
	unsigned int length = strlen(name) - 4;
	if (length >= sizeof(title) - 1)
		length = sizeof(title) - 1;
	strncpy(title, name, length);
	title[length] = 0;
	UserPlaylistNames.Append(atWString(title));
	UserPlaylists.Append(playlist);
}

// 0x0052FB40
void mcMusic::AddUserSong(const char *fileName)
{
	if (!LooseSongs) {
#line 846
		LooseSongs = NEW mcMP3Playlist;
		UserPlaylistNames.Append(atWString("MP3"));
		UserPlaylists.Append(LooseSongs);
	}
	LooseSongs->Add(fileName, 0);
}

// 0x0052FC40
bool mcMP3Playlist::Load(const char *name)
{
	Count = 0;
	Unknown1C = 0;

	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	Stream *stream = ASSETP->Open(name, "", false, true);
	CurrentFileMethods = methods;
	if (!stream)
		return false;

	datTokenizer tokenizer("playlist", stream);
	char line[256];
	char title[256];
	if (tokenizer.GetLine(line, sizeof(line)) > 0) {
		bool extended = !strcmp("#EXTM3U", line);
		bool hasTitle = false;
		if (!extended || tokenizer.GetLine(line, sizeof(line)) > 0) {
			do {
				if (extended && !strncmp(line, "#EXTINF:", 8)) {
					if (!hasTitle) {
						char *comma = strchr(line, ',');
						if (comma)
							comma++;
						strncpy(title, comma, sizeof(title));
						title[sizeof(title) - 1] = 0;
						hasTitle = true;
					}
				} else {
					char *end = &line[strlen(line) - 1];
					while (end != line && *end <= ' ')
						*end-- = 0;
					if (end != line) {
						if (hasTitle)
							Add(line, title);
						else
							Add(line, 0);
						hasTitle = false;
					}
				}
			} while (tokenizer.GetLine(line, sizeof(line)) > 0);
		}
	}
	stream->Close();
	return true;
}

// 0x0052FE10
static void AddUserFile(const char *name, bool isFolder, void *data)
{
	if (isFolder)
		return;
	if (strlen(name) <= 4)
		return;

	char path[1024];
	strcpy(path, ".\\userdata\\mp3\\");
	strncat(path, name, sizeof(path) - 16);
	path[sizeof(path) - 1] = 0;
	if (!_stricmp(&path[strlen(path) - 4], ".m3u"))
		((mcMusic *)data)->AddUserPlaylist(path);
	else if (!_stricmp(&path[strlen(path) - 4], ".mp3"))
		((mcMusic *)data)->AddUserSong(path);
}

// 0x0052FF10
void mcMusic::LoadRace()
{
	SongStarted = false;
	bool career = GameMode == MODE_CAREER;
	sndBank *bank = BANKMGR->Add("stream", sndBank::Streams);
#line 165
	CruisePlaylist = NEW mcPlaylist;
	RaceMusicPlaylist = 0;
	RaceOverPlaylist = 0;

	int city = CurrentRace.City;
	mcRaceBase *race = RACEMGR->Race;
	int opponents = race->FUN_004857c0();
	char name[64];
	switch (race->Type) {
	case 0:
		break;
	case 1: {
		FollowPlaylists.SetCount(opponents);
		int i;
		for (i = 0; i < opponents; i++) {
			formatf(name, sizeof(name), "%s/follow_music", race->FUN_004857f0(i));
#line 184
			FollowPlaylists[i] = NEW mcPlaylist;
			if (!FollowPlaylists[i]->Load(name)) {
				delete FollowPlaylists[i];
				FollowPlaylists[i] = 0;
			} else {
				FollowPlaylists[i]->AddStreams(bank, true);
			}
		}
		for (i = 0; i < CityData[city].NumHookmen; i++) {
			if (PROGRESSMGR->IsHookmanBeaten(city, i, true)) {
				formatf(name, sizeof(name), "%s/music", CityData[city].HookmanNames[i]);
				CruisePlaylist->Load(name);
			}
		}
		formatf(name, sizeof(name), "%s_cruise_music", CityNames[city]);
		CruisePlaylist->Load(name);
		if (PlaylistNumber >= 0)
			PlaylistNumber = 1;
		break;
	}
	default:
		if (career) {
			formatf(name, sizeof(name), "%s_music", CurrentRace.RaceName);
#line 224
			RaceMusicPlaylist = NEW mcPlaylist;
			RaceMusicPlaylist->Load(name);
			if (!RaceMusicPlaylist->GetCount() && opponents) {
				const char *opponent = race->FUN_004857f0(0);
				if (opponent) {
					formatf(name, sizeof(name), "%s/career_music", opponent);
					RaceMusicPlaylist->Load(name);
				}
			}
			if (!RaceMusicPlaylist->GetCount()) {
				delete RaceMusicPlaylist;
				RaceMusicPlaylist = 0;
			} else {
				RaceMusicPlaylist->AddStreams(bank, true);
				if (PlaylistNumber >= 0)
					PlaylistNumber = 1;
			}
		}
		formatf(name, sizeof(name), "%s_raceover_music", CityNames[city]);
#line 273
		RaceOverPlaylist = NEW mcPlaylist;
		if (!RaceOverPlaylist->Load(name)) {
			delete RaceOverPlaylist;
			RaceOverPlaylist = 0;
		} else {
			RaceOverPlaylist->AddStreams(bank, true);
		}
		break;
	}

	if (CruisePlaylist && CruisePlaylist->GetCount()) {
		CruisePlaylist->AddStreams(bank, false);
	} else {
		delete CruisePlaylist;
		CruisePlaylist = 0;
	}

	int lastCity = PROGRESSMGR->Progress.GetLastCity(0);
	if (lastCity < city)
		lastCity = city;
	if (lastCity >= 3)
		lastCity = 2;
	CityPlaylists.SetCount(lastCity + 1);
	for (int i = 0; i < lastCity + 1; i++) {
#line 305
		CityPlaylists[i] = NEW mcPlaylist;
		if (i < lastCity || AllCitiesOpen == 1) {
			formatf(name, sizeof(name), "%s_music", CityNames[i]);
			CityPlaylists[i]->Load(name);
		} else {
			for (int j = 0; j < CityData[i].NumHookmen; j++) {
				if (PROGRESSMGR->IsHookmanBeaten(i, j, false)) {
					formatf(name, sizeof(name), "%s/music", CityData[i].HookmanNames[j]);
					CityPlaylists[i]->Load(name);
				}
			}
			formatf(name, sizeof(name), "%s_cruise_music", CityNames[i]);
			CityPlaylists[i]->Load(name);
		}
		if (!CityPlaylists[i]->GetCount()) {
			delete CityPlaylists[i];
			CityPlaylists[i] = 0;
		} else {
			CityPlaylists[i]->AddStreams(bank, false);
		}
	}

	ASSETP->EnumFiles(".\\userdata\\mp3", AddUserFile, this, true);

#line 366
	AllSongs = NEW mcPlaylist;
	for (int k = 0; k < CityPlaylists.GetCount(); k++)
		AllSongs->AddAll(CityPlaylists[k]);

	if (PlaylistNumber > CityPlaylists.GetCount() + 1)
		PlaylistNumber = 1;
	if (PlaylistNumber == 1 && !CruisePlaylist && !RaceMusicPlaylist)
		PlaylistNumber = 0;
	if (PlaylistNumber < 0)
		RacePlaylist = UserPlaylists[-PlaylistNumber - 1];
	else if (PlaylistNumber == 0)
		RacePlaylist = AllSongs;
	else if (PlaylistNumber == 1)
		RacePlaylist = CruisePlaylist;
	else
		RacePlaylist = CityPlaylists[PlaylistNumber - 2];
	Playlist = RacePlaylist;

#line 400
	RaceControl = NEW sndControl;
	RaceControl->SetGroup(Group);
	Control = RaceControl;
	if (Song != -1) {
		if (Playlist && Playlist->GetCount() > 1)
			Song = LocalRandom.irand() % Playlist->GetCount();
		else
			Song = 0;
	}
	Playlist = 0;
	if (Script)
		Script->LoadRace();
}
