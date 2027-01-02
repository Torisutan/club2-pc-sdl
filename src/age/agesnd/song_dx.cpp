// The file name is ours. dmusici.h needs PlatformSDK/Include/prerelease of the compiler on the include path.
#include "agesnd/song_dx.h"
#include "core/output.h"
#include "data/unicode.h"
#include "vector/mathutil.h"

#include <initguid.h>	// the GUIDs of DirectMusic are defined here
#include <dmusici.h>
#include <math.h>
#include <string.h>

extern HWND hwndMain;


IDirectMusicLoader8 *dxSong::Loader;
IDirectMusicPerformance8 *dxSong::Performance;
dxSong dxSong::Songs[MAX_SONGS];

// 0x005DBE10
dxSong *dxSong::Get(int number)
{
	return &Songs[number];
}

// 0x005DBE20
void dxSong::Quit()
{
	if (Performance) {
		Performance->CloseDown();
		if (Performance) {
			Performance->Release();
			Performance = 0;
		}
	}
	if (Loader) {
		Loader->Release();
		Loader = 0;
	}
}

// 0x005DBE70
void dxSong::CreateAudioPath()
{
	if (Performance->CreateStandardAudioPath(DMUS_APATH_SHARED_STEREOPLUSREVERB, 64, TRUE, &AudioPath) < 0)
		Errorf("Failed to create AudioPath for song %d", Number);
}

// 0x005DBEB0
int dxSong::UnLoad(int number)
{
	if (Performance->StopEx(Segment, 0, 0) < 0)
		Errorf("dxSong::UnLoad(): Failed to stop segment! Song %d (%s).", Number, FileName);
	if (Performance->StopEx(State, 0, 0) < 0)
		Errorf("dxSong::UnLoad(): Failed to stop segment state! Song %d (%s).", Number, FileName);
	if (!Loaded) {
		Warningf("dxSong::UnLoad: Can't unload song %d - was never loaded or still loading!", number);
		return -1;
	}
	if (Loader->ReleaseObjectByUnknown(Segment) < 0)
		Errorf("dxSong::UnLoad -- DM Loader unable to release segment!");
	if (State) {
		State->Release();
		State = 0;
	}
	if (Segment) {
		Segment->Release();
		Segment = 0;
	}
	Loaded = false;
	FileName[0] = 0;
	Directory[0] = 0;
	Status = SONG_FREE;
	return 1;
}

// 0x005DBFC0
void dxSong::Stop()
{
	WantedStatus = SONG_STOPPED;
	if (Segment) {
		if (Performance->Stop(Segment, State, 0, 0) < 0) {
			Errorf("Agesnd: dxSong: Couldn't Stop Song %d", Number);
			return;
		}
		Status = SONG_STOPPED;
		if (Segment->SetStartPoint(0) < 0)
			Errorf("Agesnd: dxSong(%d): Couldn't SetStartPoint(0)!", Number);
	}
}

// 0x005DC040
void dxSong::StopNow()
{
	Performance->StopEx(0, 0, 0);
	Status = SONG_STOPPED;
}

// 0x005DC070
void dxSong::Play()
{
	WantedStatus = SONG_PLAYING;
	if (Segment && Loaded) {
		if (Status != SONG_PLAYING && Status != SONG_PLAYING_LOOPED) {
			IDirectMusicSegmentState *state;

			Displayf("dxSong::Play(): Playing song %d (%s)", Number, FileName);
			if (Performance->PlaySegmentEx(Segment, 0, 0, DMUS_SEGF_CONTROL | DMUS_SEGF_SECONDARY, 0, &state, 0, AudioPath) < 0) {
				Errorf("Agesnd: dxSong: Couldn't Play Song %d", Number);
				return;
			}
			if (state->QueryInterface(IID_IDirectMusicSegmentState8, (void **)&State) < 0) {
				Errorf("Agesnd: dxSong::Play(): Failed to get IDirectMusicSegmentState8 interface! (song %d)", Number);
				return;
			}
			state->Release();
			Status = SONG_PENDING;
			return;
		}
		Warningf("Agesnd: dxSong::Play(): Song %d already playing!", Number);
		return;
	}
	Warningf("Agesnd: dxSong: Couldn't Play Song %d, was never loaded", Number);
}

// 0x005DC190
void dxSong::Pause()
{
	WantedStatus = SONG_STOPPED;
	if (Status == SONG_PLAYING) {
		if (!Segment) {
			Errorf("Agesnd: dxSong: Couldn't Pause Song %d, was never loaded", Number);
			return;
		}
		MUSIC_TIME time;
		if (Performance->GetTime(0, &time) < 0) {
			Errorf("Agesnd: dxSong(%d): Pause(): Couldn't get performance time!\n", Number);
			return;
		}
		MUSIC_TIME length;
		if (Segment->GetLength(&length) < 0)
			Errorf("Agesnd: dxSong(%d): Pause(): Couldn't get segment length!\n", Number);
		Stop();
		if (Segment->SetStartPoint(time % length) < 0)
			Errorf("Agesnd: dxSong(%d): Pause(): Couldn't set segment start point!\n", Number);
		Status = WantedStatus = SONG_PAUSED;
	}
}

// 0x005DC280
bool dxSong::Update()
{
	if (Segment) {
		HRESULT result = Performance->IsPlaying(Segment, State);
		if (result == S_OK)
			Status = SONG_PLAYING;
		else if (result == S_FALSE) {
			if (Status != SONG_PAUSED && Status != SONG_PENDING && Status != SONG_LOADED && Status != SONG_LOAD_PENDING)
				Status = SONG_STOPPED;
		}
	}
	else if (Status != SONG_LOAD_PENDING)
		Status = SONG_FREE;
	return Status == SONG_PLAYING || Status == SONG_PENDING;
}

// 0x005DC310
void dxSong::SetVolume(int volume)
{
	float level = (volume + 5000) * 0.0002f;
	int decibels = (int)(level > 0.00001 ? Mul(log10(level), 2000.0) : -9600.0f);
	if (decibels < -9600)
		decibels = -9600;
	AudioPath->SetVolume(decibels, 0);
}

// 0x005DC380
void dxSong::SetTempo(unsigned int tempo)
{
	Tempo = tempo * (1.0f / 120.0f);
	Performance->SetGlobalParam(GUID_PerfMasterTempo, &Tempo, sizeof(Tempo));
}

// 0x005DC3C0
int dxSong::GetStatus()
{
	return Status;
}

// 0x005DC3D0
void dxSong::Init()
{
	HWND window = hwndMain;

	if (CoCreateInstance(CLSID_DirectMusicLoader, 0, CLSCTX_INPROC | CLSCTX_LOCAL_SERVER, IID_IDirectMusicLoader8, (void **)&Loader) < 0)
		Quitf("CoCreateInstance failed");
	if (CoCreateInstance(CLSID_DirectMusicPerformance, 0, CLSCTX_INPROC, IID_IDirectMusicPerformance8, (void **)&Performance) < 0)
		Quitf("CoCreateInstance failed");
	HRESULT result = Performance->InitAudio(0, 0, window, DMUS_APATH_SHARED_STEREOPLUSREVERB, 128, DMUS_AUDIOF_BUFFERS, 0);
	if (result < 0)
		Errorf("DirectX Performance InitAudio failed (code=%d)", result);
	for (int i = 0; i < MAX_SONGS; i++) {
		Songs[i].Number = i;
		Songs[i].Status = SONG_FREE;
		Songs[i].WantedStatus = SONG_STOPPED;
		Songs[i].Loaded = false;
		Songs[i].Segment = 0;
		Songs[i].State = 0;
		Songs[i].FileName[0] = 0;
		Songs[i].Directory[0] = 0;
		Songs[i].CreateAudioPath();
	}
}

// 0x005DC4B0
void dxSong::StopAll()
{
	Displayf("dxSong: Calling for hard stop of all songs!");
	for (int i = 0; i < MAX_SONGS; i++)
		Get(i)->StopNow();
	if (Loader) {
		Displayf("Clearing DirectMusic cache and collecting garbage...");
		Loader->ClearCache(GUID_DirectMusicAllTypes);
		Loader->CollectGarbage();
	}
}

// 0x005DC510
unsigned long __stdcall dxSong::LoadThread(void *parameter)
{
	USES_UNICODE;
	int error = 0;

	CoInitialize(0);
	dxSong *song = (dxSong *)parameter;
	if (Loader->SetSearchDirectory(GUID_DirectMusicAllTypes, song->Directory, FALSE) < 0) {
		Errorf("dxSong: SetSearchDirectory() failed!");
		error = 1;
	}
	else if (Loader->LoadObjectFromFile(CLSID_DirectMusicSegment, IID_IDirectMusicSegment8, song->FileName, (void **)&song->Segment) < 0) {
		Errorf("Couldn't open segment %s.", ASCII_COPY(song->FileName));
		error = 1;
	}
	else if (song->Segment->Download(Performance) < 0) {
		Errorf("Couldn't Download segment %s", ASCII_COPY(song->FileName));
		error = 1;
	}
	else {
		song->Status = SONG_STOPPED;
		song->Loaded = true;
		if (song->WantedStatus == SONG_PLAYING)
			song->Play();
	}
	if (error) {
		song->Status = SONG_FREE;
		song->WantedStatus = SONG_STOPPED;
	}
	CoUninitialize();
	return error;
}

// 0x005DC660
void dxSong::Resume()
{
	WantedStatus = SONG_PLAYING;
	if (!Segment)
		Errorf("Agesnd: dxSong: Couldn't Resume Song %d, was never loaded", Number);
	else if (!Update())
		Play();
}

// 0x005DC6A0
int dxSong::Load(int bank, int number, const char *name)
{
	USES_UNICODE;
	char path[260];

	if (Status != SONG_FREE) {
		Errorf("dxSong::Load -- Song %d already loded!", number);
		return -1;
	}
	Status = SONG_LOAD_PENDING;
	WantedStatus = SONG_STOPPED;
	strcpy(path, name);
	int length = strlen(path);
	while (length && path[length] != '\\')
		length--;
	path[length] = 0;
	const wchar_t *directory = UNICODE_COPY(path);
	const wchar_t *file = UNICODE_COPY(length ? &path[length + 1] : name);
	wcscpy(Directory, directory);
	wcscpy(FileName, file);

	DWORD id = 0;
	HANDLE thread = CreateThread(0, 0, LoadThread, this, CREATE_SUSPENDED, &id);
	if (!thread)
		Printf("dxSong::Load CreateThread - error code %d\n", GetLastError());
	SetThreadPriority(thread, GetThreadPriority(GetCurrentThread()));
	ResumeThread(thread);
	return 1;
}

// 0x005DC850
int dxSong::HandleCommand(unsigned short command, int *parameters)
{
	switch (command) {
	case SONG_LOAD:
		Get(parameters[0])->Load(parameters[1], parameters[0], (char *)&parameters[2]);
		return 1;
	case SONG_UNLOAD:
		Get(parameters[0])->UnLoad(parameters[0]);
		return 1;
	case SONG_PLAY:
		Get(parameters[0])->Play();
		return 1;
	case SONG_STOP:
		Get(parameters[0])->Stop();
		return 1;
	case SONG_PAUSE:
		Get(parameters[0])->Pause();
		return 1;
	case SONG_RESUME:
		Get(parameters[0])->Resume();
		return 1;
	case SONG_SET_VOLUME:
		Get(parameters[0])->SetVolume(parameters[1]);
		return 1;
	case SONG_SET_TEMPO:
		Get(parameters[0])->SetTempo(parameters[1]);
		break;
	case SONG_SET_ATTR:
		break;
	default:
		Errorf("AgeSnd: dxSong: Not a dxSong command %d", parameters[0]);
		return -1;
	}
	return 1;
}
