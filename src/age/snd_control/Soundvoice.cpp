#include "snd_control/Soundvoice.h"
#include "snd_control/bank.h"
#include "snd_control/manager.h"
#include "snd_control/sound.h"
#include "agesnd/sfx.h"
#include "agesnd/song.h"
#include "agesnd/stream.h"
#include "agesnd/system.h"
#include "core/new.h"
#include "core/output.h"
#include "data/string.h"
#include "vector/mathutil.h"

#include <math.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

char *sndVoiceSong::Path;
char *sndVoiceStream::Path;

sndVoice sndVoice::FreeSongs;
sndVoice sndVoice::FreeSfx;
sndVoice sndVoice::StoppingStreams;
sndVoice sndVoice::StoppingSongs;
sndVoice sndVoice::LoadingSongs;
sndVoice sndVoice::FreeStreams;
sndVoice sndVoice::Used;

static inline float Log2(float a)
{
	return logf(a) / 0.6931472f;
}

// The driver takes MIDI values.
static inline int MidiValue(float a, int low, int high)
{
	return low - (int)(a * (low - high));
}

// 0x005D6A60
sndVoice::sndVoice()
{
	Next = this;
	Previous = this;
}

// 0x005D6A70
void sndVoice::Play(sndSound *, float, float, float, bool)
{
	Errorf("virtual sndVoice::Play used");
}

// 0x005D6A80
void sndVoice::PlayFile(const char *, float, float, float, bool)
{
}

// 0x005D6A90
void sndVoice::Stop()
{
	Errorf("virtual sndVoice::Stop used");
}

// 0x005D6AA0
void sndVoice::Release()
{
	Errorf("virtual sndVoice::Release used");
}

// 0x005D6AB0
void sndVoice::SetPosition(float, float, float)
{
}

// 0x005D6AB0
void sndVoice::SetRelativePosition(float, float, float)
{
}

// 0x005D6AC0
int sndVoice::IsPlaying()
{
	Errorf("virtual sndVoice::IsPlaying used");
	return 0;
}

// 0x005D6AE0
sndVoice::sndVoice(sndVoice *list)
{
	if (list) {
		Next = list->Next;
		if (Next)
			Next->Previous = this;
		list->Next = this;
	} else {
		Next = 0;
	}
	Previous = list;
}

// 0x005D6B20
sndVoice::~sndVoice()
{
	if (Next)
		Next->Previous = Previous;
	if (Previous)
		Previous->Next = Next;
}

// Takes the last voice of a list, the one that has been there longest.
// 0x005D6B50
sndVoice *sndVoice::Allocate(sndVoice *list)
{
	sndVoice *voice = list->Previous;
	if (voice == list)
		return 0;
	if (voice) {
		list->Previous = voice->Previous;
		voice->Previous->Next = list;
		if (Used.Next)
			Used.Next->Previous = voice;
		voice->Next = Used.Next;
		voice->Previous = &Used;
		Used.Next = voice;
	}
	return voice;
}

// 0x005D6BA0
void sndVoice::Move(sndVoice *voice, sndVoice *list)
{
	if (voice->Next)
		voice->Next->Previous = voice->Previous;
	if (voice->Previous)
		voice->Previous->Next = voice->Next;
	if (list->Next)
		list->Next->Previous = voice;
	voice->Next = list->Next;
	voice->Previous = list;
	list->Next = voice;
}

// 0x005D6BE0
sndVoiceSfx::sndVoiceSfx(sndVoice *list, sndSfx *sfx) : sndVoice(list)
{
	Sfx = sfx;
}

// 0x005D6C00
void sndVoiceSfx::Init(int count)
{
	if (sndManager::Instance->IsEnabled()) {
		for (int i = 0; i < count; i++)
#line 164
			NEW sndVoiceSfx(&FreeSfx, sndSfx::Get(i));
	}
}

// 0x005D6C60
void sndVoiceSfx::Quit()
{
	while (FreeSfx.Next != &FreeSfx)
		delete FreeSfx.Next;
}

// 0x005D6C90
sndVoice *sndVoiceSfx::GetSfxRef()
{
	sndVoice *voice = Allocate(&FreeSfx);
	if (!voice && sndManager::Instance->IsEnabled())
		Warningf("sndVoiceSfx::GetSfxRef out of free sounds");
	return voice;
}

// 0x005D6CD0
void sndVoiceSfx::Release()
{
	Move(this, &FreeSfx);
}

// 0x005D6CE0
void sndVoiceSfx::Play(sndSound *sound, float volume, float pan, float frequency, bool positional)
{
	sndSoundSfx *sfx = (sndSoundSfx *)sound;
	int slot = sfx->Slot;
	if (slot == -1) {
		Errorf("sndVoiceSfx::Play - delayed bank loading not supported for sfx (%s)", sfx->GetName());
		return;
	}

	if (frequency != 1.0f) {
		float octaves = Log2(frequency);
		Sfx->PlayMidiExPitch(slot, sfx->Program, sfx->Note, MidiValue(volume, 1, 127), MidiValue(pan, 64, 127),
			(int)(octaves * 1200.0f), positional);
	} else {
		Sfx->PlayMidiEx(slot, sfx->Program, sfx->Note, MidiValue(volume, 1, 127), MidiValue(pan, 64, 127), positional);
	}
}

// 0x005D6DD0
void sndVoiceSfx::Stop()
{
	Sfx->Stop();
}

// 0x005D6DE0
void sndVoiceSfx::SetVolume(float volume)
{
	Sfx->SetVolume(volume);
}

// 0x005D6DF0
void sndVoiceSfx::SetFrequency(float frequency)
{
	Sfx->SetPitch(Log2(frequency));
}

// 0x005D6E10
void sndVoiceSfx::SetPan(float pan)
{
	Sfx->SetPan(Clamp(pan, 0.0f, 1.0f));
}

// 0x005D6E80
void sndVoiceSfx::SetSurroundPan(int angle)
{
	if (angle < 0)
		angle = 0;
	else if (angle > 359)
		angle = 359;
	Sfx->SetSurroundPan(angle);
}

// 0x005D6EB0
void sndVoiceSfx::SetReverb(float volume)
{
	Sfx->SetReverbVolume(volume);
}

// 0x005D6EC0
void sndVoiceSfx::SetPosition(float x, float y, float z)
{
	Sfx->SetPosition(x, y, z, false);
}

// 0x005D6EE0
void sndVoiceSfx::SetRelativePosition(float x, float y, float z)
{
	Sfx->SetPosition(x, y, z, true);
}

// 0x005D6F00
void sndVoiceSfx::SetRadius(float inner, float outer)
{
	Sfx->SetRadius(inner, outer);
}

// 0x005D6F10
int sndVoiceSfx::IsPlaying()
{
	return Sfx->IsPlaying() || Sfx->IsPaused();
}

// 0x005D6F40
void sndVoiceSfx::Load(const char *name)
{
	Sfx->Load(name);
}

// 0x005D6F50
sndVoiceSong::sndVoiceSong(sndVoice *list, sndSong *song) : sndVoice(list)
{
	Song = song;
	Bank = 0;
	LoadState = NotLoading;
	Released = false;
}

// 0x005D6F80
void sndVoiceSong::Init(int count, const char *path)
{
#line 304
	Path = StringDuplicate(path, __FILE__, __LINE__);
	if (sndManager::Instance->IsEnabled()) {
		for (int i = 0; i < count; i++)
#line 310
			NEW sndVoiceSong(&FreeSongs, sndSong::Get(i));
	}
}

// 0x005D7000
void sndVoiceSong::Quit()
{
	while (FreeSongs.Next != &FreeSongs)
		delete FreeSongs.Next;
	while (LoadingSongs.Next != &LoadingSongs)
		delete LoadingSongs.Next;
	while (StoppingSongs.Next != &StoppingSongs)
		delete StoppingSongs.Next;
}

inline void sndVoiceSong::CancelLoading()
{
	LoadState = NotLoading;
	Released = false;
	Bank->RemoveUser();
	Bank = 0;
	Move(this, &FreeSongs);
}

// Returns true while there are songs to load.
// 0x005D7080
bool sndVoiceSong::UpdateLoading()
{
	bool loading = false;
	sndVoice *previous = &LoadingSongs;
	for (sndVoice *next = LoadingSongs.Next; next != &LoadingSongs; next = previous->Next) {
		sndVoiceSong *voice = (sndVoiceSong *)next;
		if (voice->LoadState == Waiting) {
			voice->LoadState = BankReady;
			previous = voice;
			loading = true;
		} else if (voice->LoadState == BankReady) {
			if (voice->Released) {
				voice->CancelLoading();
			} else {
				voice->Song->Load(voice->Bank->GetSlot(), 0x26, voice->FileName);
				voice->LoadState = Loading;
				previous = voice;
				loading = true;
			}
		} else if (voice->Song->GetStatus() == SONG_LOAD_PENDING || voice->Song->GetStatus() == SONG_FREE) {
			if (voice->LoadState > MaxLoadUpdates && voice->Song->GetStatus() == SONG_FREE) {
				Errorf("sndVoiceSong : sequence not loaded");
				voice->CancelLoading();
			} else {
				voice->LoadState++;
				previous = voice;
				loading = true;
			}
		} else {
			voice->LoadState = NotLoading;
			if (voice->Released) {
				voice->Release();
			} else if (voice->Paused) {
				voice->Song->Pause();
				Move(voice, &Used);
			} else {
				voice->Song->Play();
				Move(voice, &Used);
			}
		}
	}
	return loading;
}

// Returns true while there are songs that the driver has not removed yet.
// 0x005D71B0
bool sndVoiceSong::UpdateStopping()
{
	bool stopping = false;
	sndVoice *previous = &StoppingSongs;
	for (sndVoice *voice = StoppingSongs.Next; voice != &StoppingSongs; voice = previous->Next) {
		if (((sndVoiceSong *)voice)->Song->GetStatus() == SONG_FREE) {
			Move(voice, &FreeSongs);
		} else {
			previous = voice;
			stopping = true;
		}
	}
	return stopping;
}

// 0x005D7200
sndVoice *sndVoiceSong::GetSongRef()
{
	sndVoiceSong *voice = (sndVoiceSong *)Allocate(&FreeSongs);
	if (!voice) {
		if (sndManager::Instance->IsEnabled())
			Errorf("sndVoiceSong::GetSongRef out of free songs");
	} else {
		voice->LoadState = NotLoading;
		voice->Bank = 0;
		voice->Paused = false;
	}
	return voice;
}

// 0x005D7240
void sndVoiceSong::Release()
{
	if (LoadState) {
		Released = true;
		return;
	}
	Song->Unload();
	if (Bank) {
		Released = false;
		Bank->RemoveUser();
		Bank = 0;
	}
	Move(this, &StoppingSongs);
}

// 0x005D7280
void sndVoiceSong::Play(sndSound *sound, float, float, float, bool)
{
	if (sound && !LoadState && Song->GetStatus() != SONG_LOAD_PENDING && Song->GetStatus() != SONG_PENDING) {
		formatf(FileName, sizeof(FileName), "%s%s.sgt", Path, sound->GetName());
		Paused = false;
		sndBank *bank = ((sndSoundSong *)sound)->Bank;
		if (Bank != bank)
			bank->AddUser(false);
		Bank = bank;
		LoadState = Waiting;
		Move(this, &LoadingSongs);
	}
}

// 0x005D7310
bool sndVoiceSong::Pause()
{
	Paused = true;
	Song->Pause();
	return true;
}

// 0x005D7320
void sndVoiceSong::Resume()
{
	Paused = false;
	Song->Resume();
}

// 0x005D7330
void sndVoiceSong::Stop()
{
	Paused = false;
	Song->Stop();
}

// 0x005D7340
void sndVoiceSong::SetVolume(float volume)
{
	Song->SetVolume(volume);
}

// 0x005D7350
int sndVoiceSong::IsPlaying()
{
	return LoadState || Song->IsPlaying() || Song->GetStatus() == SONG_LOAD_PENDING || Song->IsPaused();
}

// 0x005D7390
int sndVoiceSong::IsLoading()
{
	return LoadState != NotLoading;
}

// 0x005D73A0
sndVoiceStream::sndVoiceStream(sndVoice *list, sndStream *stream) : sndVoice(list)
{
	File = stream;
}

// 0x005D73C0
void sndVoiceStream::Init(int count, const char *path)
{
#line 613
	Path = StringDuplicate(path, __FILE__, __LINE__);
	if (sndManager::Instance->IsEnabled()) {
		for (int i = count - 1; i >= 0; i--)
#line 620
			NEW sndVoiceStream(&FreeStreams, sndStream::Get(i));
	}
}

// 0x005D7430
void sndVoiceStream::Quit()
{
	while (FreeStreams.Next != &FreeStreams)
		delete FreeStreams.Next;
	while (StoppingStreams.Next != &StoppingStreams)
		delete StoppingStreams.Next;
}

// 0x005D7480
sndVoice *sndVoiceStream::GetStreamRef()
{
	sndVoice *voice = Allocate(&FreeStreams);
	if (!voice && sndManager::Instance->IsEnabled())
		Warningf("sndVoiceStream::GetStreamRef out of free streams");
	return voice;
}

// Returns true while there are streams that the driver has not stopped yet.
// 0x005D74C0
bool sndVoiceStream::UpdateStopping()
{
	bool stopping = false;
	sndVoice *previous = &StoppingStreams;
	for (sndVoice *voice = StoppingStreams.Next; voice != &StoppingStreams; voice = previous->Next) {
		sndVoiceStream *stream = (sndVoiceStream *)voice;
		if (!stream->File->IsPlaying() && !stream->File->IsPaused()) {
			Move(voice, &FreeStreams);
		} else {
			previous = voice;
			stopping = true;
		}
	}
	return stopping;
}

// 0x005D7520
void sndVoiceStream::Release()
{
	if (!File->IsPlaying() && !File->IsPaused()) {
		Move(this, &FreeStreams);
	} else {
		File->Stop();
		Move(this, &StoppingStreams);
	}
}

// 0x005D7570
void sndVoiceStream::Play(sndSound *sound, float volume, float pan, float, bool)
{
	char name[256];
	strcpy(name, Path);
	strcat(name, sound->GetName());
	strcat(name, ".mp3");

	if (sound->IsLooped())
		File->Play(volume, STREAM_PLAYING_LOOPED, name);
	else
		File->Play(volume, STREAM_PLAYING, name);
	sndSystem::Update();
	SetPan(pan);
	sndSystem::Update();
}

// 0x005D7650
void sndVoiceStream::PlayFile(const char *name, float volume, float pan, float, bool)
{
	char path[256];
	strcpy(path, name);

	File->Play(volume, STREAM_PLAYING, path);
	sndSystem::Update();
	SetPan(pan);
	sndSystem::Update();
}

// 0x005D76B0
bool sndVoiceStream::Pause()
{
	File->Pause();
	return true;
}

// 0x005D76C0
void sndVoiceStream::Resume()
{
	File->Resume();
}

// 0x005D76D0
void sndVoiceStream::Stop()
{
	File->Stop();
}

// 0x005D76E0
void sndVoiceStream::SetVolume(float volume)
{
	File->SetVolume(volume);
}

// 0x005D76F0
int sndVoiceStream::IsPlaying()
{
	return File->IsPlaying() || File->GetStatus() == STREAM_STOPPING || File->IsPaused();
}

// 0x005D7730
int sndVoiceStream::GetPosition()
{
	return File->GetPosition();
}

// 0x005D7760
void sndVoice::Init(int sfxCount, int songCount, int streamCount, const char *streamPath, const char *songPath)
{
	sndVoiceSfx::Init(sfxCount);
	sndVoiceSong::Init(songCount, songPath);
	sndVoiceStream::Init(streamCount, streamPath);
}

// 0x005D7790
void sndVoice::Quit()
{
	sndVoiceStream::Quit();
	sndVoiceSong::Quit();
	sndVoiceSfx::Quit();
}

// 0x005D77A0
sndVoiceSfx::~sndVoiceSfx()
{
	Stop();
}

// 0x005D77C0
sndVoiceSong::~sndVoiceSong()
{
	Stop();
}

// 0x005D77E0
sndVoiceStream::~sndVoiceStream()
{
	Stop();
}
