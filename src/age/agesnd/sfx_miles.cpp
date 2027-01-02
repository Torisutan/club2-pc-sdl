#include "agesnd/sfx_miles.h"
#include "agesnd/system_miles.h"
#include "core/output.h"

#include <math.h>
#include <string.h>


HPROVIDER milesSfx::DefaultProvider;
HDIGDRIVER milesSfx::Driver;
HPROVIDER milesSfx::Provider;
milesSfx milesSfx::Sfx[MAX_VOICES];

// 0x005D9AB0
milesSfx *milesSfx::Get(int index)
{
	return &Sfx[index];
}

// 0x005D9AC0
void milesSfx::Init(HDIGDRIVER driver)
{
	HPROVIDER provider;
	char *name;

	Driver = driver;
	Provider = 0;
	DefaultProvider = 0;
	HPROENUM next = HPROENUM_FIRST;
	while (AIL_enumerate_3D_providers(&next, &provider, &name)) {
		if (strcmp(name, "Miles Fast 2D Positional Audio") == 0) {
			if (AIL_open_3D_provider(provider) == M3D_NOERR) {
				DefaultProvider = provider;
				AIL_set_3D_rolloff_factor(provider, 0.0f);
			}
			else
				DefaultProvider = 0;
		}
	}
	for (int i = 0; i < MAX_VOICES; i++) {
		memset(Sfx[i].Voices, 0, sizeof(Sfx[i].Voices));
		Sfx[i].Number = -1;
		Sfx[i].Bank = -1;
	}
}

// 0x005D9B90
void milesSfx::SetProvider(HPROVIDER provider)
{
	HPROENUM next = HPROENUM_FIRST;
	HPROVIDER found;
	char *name;

	while (AIL_enumerate_3D_providers(&next, &found, &name)) {
		if (provider == found) {
			if (Provider && Provider != DefaultProvider)
				AIL_close_3D_provider(Provider);
			if (DefaultProvider == found)
				Provider = found;
			else if (AIL_open_3D_provider(found) == M3D_NOERR) {
				Provider = found;
				AIL_set_3D_rolloff_factor(found, 0.0f);
			}
			else
				Provider = 0;
		}
	}
}

// 0x005D9C50
void milesSfx::Stop(bool release)
{
	int i;

	Status = SFX_STOPPED;
	for (i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample)
			AIL_stop_sample(Voices[i].Sample);
		else if (Voices[i].Sample3D)
			AIL_stop_3D_sample(Voices[i].Sample3D);
	}
	if (release) {
		for (i = 0; i < MaxVoices; i++) {
			if (Voices[i].Sample) {
				AIL_release_sample_handle(Voices[i].Sample);
				Voices[i].Sample = 0;
			}
			else if (Voices[i].Sample3D) {
				AIL_release_3D_sample_handle(Voices[i].Sample3D);
				Voices[i].Sample3D = 0;
			}
		}
	}
	Number = -1;
	if (release)
		Bank = -1;
}

// 0x005D9D00
void milesSfx::StopBank(int bank)
{
	for (int i = 0; i < MAX_VOICES; i++) {
		if (Sfx[i].Bank == bank) {
			Warningf("Calling for hard stop of sound effect in bank %d", bank);
			Get(i)->Stop(true);
		}
	}
}

// 0x005D9D50
void milesSfx::Pause()
{
	if (Status == SFX_PLAYING || Status == SFX_PLAYING_LOOPED) {
		Status = Status == SFX_PLAYING ? SFX_PAUSED : SFX_PAUSED_LOOPED;
		for (int i = 0; i < MaxVoices; i++) {
			if (Voices[i].Sample)
				AIL_stop_sample(Voices[i].Sample);
			else if (Voices[i].Sample3D)
				AIL_stop_3D_sample(Voices[i].Sample3D);
		}
	}
}

// 0x005D9DB0
void milesSfx::Resume()
{
	if (Status == SFX_PAUSED || Status == SFX_PAUSED_LOOPED) {
		Status = Status == SFX_PAUSED ? SFX_PLAYING : SFX_PLAYING_LOOPED;
		for (int i = 0; i < MaxVoices; i++) {
			if (Voices[i].Sample)
				AIL_resume_sample(Voices[i].Sample);
			else if (Voices[i].Sample3D)
				AIL_resume_3D_sample(Voices[i].Sample3D);
		}
	}
}

// 0x005D9E10
void milesSfx::SetVolume(int volume)
{
	for (int i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample || Voices[i].Sample3D) {
			float level = milesSystem::MasterVolume
				* (Voices[i].Data->Volume * Voices[i].Program->Volume * Voices[i].Split->Volume * (1.0f / (127 * 127 * 127)));
			level = level * (volume + 5000) * 0.0002f;
			if (Voices[i].Sample)
				AIL_set_sample_volume_pan(Voices[i].Sample, level, 0.5f);
			else {
				level = sqrtf(level);
				if (level < 0.0f)
					level = 0.0f;
				else if (level > 1.0f)
					level = 1.0f;
				AIL_set_3D_sample_volume(Voices[i].Sample3D, level);
			}
		}
	}
}

// 0x005D9EF0
void milesSfx::SetPitch(int pitch)
{
	for (int i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample || Voices[i].Sample3D) {
			int cents = (Voices[i].Split->Transpose - Voices[i].Data->Note + Voices[i].Program->Transpose + Note) * 100
				+ Voices[i].Data->FineTune + Voices[i].Split->FineTune + pitch + Voices[i].Program->FineTune;
			unsigned int rate = (unsigned int)Mul(pow(2.0, cents * (1.0f / 1200.0f)), Voices[i].Data->Format.Format.nSamplesPerSec);
			if (rate < 100)
				rate = 100;
			else if (rate > 200000)
				rate = 200000;
			if (Voices[i].Sample)
				AIL_set_sample_playback_rate(Voices[i].Sample, rate);
			if (Voices[i].Sample3D)
				AIL_set_3D_sample_playback_rate(Voices[i].Sample3D, rate);
		}
	}
}

// 0x005D9FE0
void milesSfx::SetPosition(float x, float y, float z, int relative)
{
	for (int i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample3D)
			AIL_set_3D_position(Voices[i].Sample3D, x, y, -z);
	}
}

// 0x005DA030
void milesSfx::SetRadius(float inner, float outer)
{
	for (int i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample3D)
			AIL_set_3D_sample_distances(Voices[i].Sample3D, outer, inner);
	}
}

// 0x005DA080
int milesSfx::GetStatus()
{
	return Status;
}

// 0x005DA090
short milesSfx::GetNumber()
{
	return Number;
}

// 0x005DA0A0
bool milesSfx::Update()
{
	bool playing = false;

	for (int i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample) {
			int status = AIL_sample_status(Voices[i].Sample);
			if (status == SMP_PLAYING || status == SMP_PLAYINGBUTRELEASED)
				playing = true;
			else if (Status != SFX_PAUSED && Status != SFX_PAUSED_LOOPED) {
				AIL_release_sample_handle(Voices[i].Sample);
				Voices[i].Sample = 0;
			}
		}
		else if (Voices[i].Sample3D) {
			int status = AIL_3D_sample_status(Voices[i].Sample3D);
			if (status == SMP_PLAYING || status == SMP_PLAYINGBUTRELEASED)
				playing = true;
			else if (Status != SFX_PAUSED && Status != SFX_PAUSED_LOOPED) {
				AIL_release_3D_sample_handle(Voices[i].Sample3D);
				Voices[i].Sample3D = 0;
			}
		}
	}
	if (!playing && Status != SFX_PAUSED && Status != SFX_PAUSED_LOOPED) {
		Status = SFX_STOPPED;
		Number = -1;
		Bank = -1;
	}
	return playing;
}

// 0x005DA170
int milesSfx::Find(int number)
{
	for (int i = 0; i < MAX_VOICES; i++) {
		if (Sfx[i].Number == number)
			return i;
	}
	return -1;
}

// 0x005DA1A0
int milesSfx::AllocateVoice(int number)
{
	int i;

	for (i = 0; i < MAX_VOICES; i++) {
		if (Sfx[i].Number == -1) {
			Sfx[i].Number = number;
			return i;
		}
	}
	for (i = 0; i < MAX_VOICES; i++) {
		if (!Sfx[i].Update()) {
			Sfx[i].Number = number;
			return i;
		}
	}
	Quitf("sndControl::AllocateVoice - no free voice available");
	return -1;
}

// 0x005DA220
void milesSfx::Quit()
{
	for (int i = 0; i < MAX_VOICES; i++)
		Sfx[i].Stop(false);
}

// 0x005DA240
void milesSfx::PlayMidi(int bank, unsigned int program, unsigned int note, unsigned int volume, int pan, int positional, int pitch)
{
	int i;

	for (i = 0; i < MaxVoices; i++) {
		if (Voices[i].Sample) {
			AIL_release_sample_handle(Voices[i].Sample);
			Voices[i].Sample = 0;
		}
		else if (Voices[i].Sample3D) {
			AIL_release_3D_sample_handle(Voices[i].Sample3D);
			Voices[i].Sample3D = 0;
		}
	}
	if (milesSystem::Banks[bank].Status != SYSTEM_BANK_LOADED) {
		Errorf("milesSfx::PlayMidi(): Bank %d not loaded!", bank);
		Number = -1;
		return;
	}
	if (program >= milesSystem::Banks[bank].Header->ProgramCount) {
		Errorf("milesSfx::PlayMidi(): Invalid program number %d!", program);
		Number = -1;
	}
	else {
		milesProgram *data = milesSystem::Banks[bank].Header->Programs[program];
		int splitCount = data->SplitCount;
		for (i = 0; i < splitCount; i++) {
			milesSplit *split = data->Splits[i];
			if (note >= split->LowNote && note <= split->HighNote) {
				int count = split->SampleCount;
				int j;

				Status = SFX_PLAYING;
				Note = note;
				Bank = bank;
				if (count > MaxVoices)
					count = MaxVoices;
				for (j = 0; j < count; j++) {
					milesSample *sample = split->Samples[j];
					Voices[j].Program = data;
					Voices[j].Split = split;
					Voices[j].Data = sample;
					if (positional) {
						H3DSAMPLE handle = 0;
						if (Provider) {
							handle = AIL_allocate_3D_sample_handle(Provider);
							if (!handle && DefaultProvider)
								handle = AIL_allocate_3D_sample_handle(DefaultProvider);
						}
						if (!handle) {
							Errorf("milesSfx::PlayMidi(): Failed to get 3d sample handle! %s", AIL_last_error());
							continue;
						}
						Voices[j].Sample3D = handle;

						AILSOUNDINFO info;
						info.format = WAVE_FORMAT_PCM;
						info.data_ptr = sample->Data;
						info.data_len = sample->Size;
						info.rate = 44100;
						info.bits = 16;
						info.channels = 1;
						AIL_set_3D_sample_info(handle, &info);
						if (sample->Looped) {
							AIL_set_3D_sample_loop_block(handle, (int)(sample->LoopStart * (sample->Format.Format.wBitsPerSample * 0.125f)), -1);
							AIL_set_3D_sample_loop_count(handle, 0);
							Status = SFX_PLAYING_LOOPED;
						}
						AIL_set_3D_sample_distances(handle, 100000.0f, 1.0f);
					}
					else {
						HSAMPLE handle = AIL_allocate_sample_handle(Driver);
						if (!handle) {
							Errorf("milesSfx::PlayMidi(): Failed to get sample handle! %s", AIL_last_error());
							continue;
						}
						Voices[j].Sample = handle;
						AIL_init_sample(handle);
						AIL_set_sample_address(handle, sample->Data, sample->Size);
						AIL_set_sample_type(handle, DIG_F_MONO_16, 0);
						if (sample->Looped) {
							Status = SFX_PLAYING_LOOPED;
							AIL_set_sample_loop_block(handle, 0, -1);
							AIL_set_sample_loop_count(handle, 0);
						}
					}
				}
				SetPitch(pitch);
				SetVolume(volume * 5000 / 127 - 5000);
				for (j = 0; j < count; j++) {
					if (Voices[j].Sample)
						AIL_start_sample(Voices[j].Sample);
					else if (Voices[j].Sample3D)
						AIL_start_3D_sample(Voices[j].Sample3D);
				}
				return;
			}
		}
	}
}

// 0x005DA560
int milesSfx::HandleCommand(unsigned short command, int *parameters)
{
	int number = parameters[0];
	int index = Find(number);

	switch (command) {
	case SFX_PLAY:
		if (index != -1)
			break;
		// fall through
	case SFX_LOAD:
		AllocateVoice(number);
		return 1;
	case SFX_PLAY_MIDI:
		index = AllocateVoice(number);
		if (index == -1)
			break;
		Get(index)->PlayMidi(parameters[1], parameters[2], parameters[3], 127, 63, parameters[4], 0);
		return 1;
	case SFX_PLAY_MIDI_EX:
		index = AllocateVoice(number);
		if (index == -1)
			break;
		Get(index)->PlayMidi(parameters[1], parameters[2], parameters[3], parameters[4], parameters[5], parameters[6], 0);
		return 1;
	case SFX_PLAY_MIDI_EXP:
		index = AllocateVoice(number);
		if (index == -1)
			break;
		Get(index)->PlayMidi(parameters[1], parameters[2], parameters[3], parameters[4], parameters[5], parameters[7], parameters[6]);
		return 1;
	case SFX_STOP:
		if (index == -1)
			break;
		Get(index)->Stop(false);
		return 1;
	case SFX_PAUSE:
		if (index == -1)
			break;
		Get(index)->Pause();
		return 1;
	case SFX_RESUME:
		if (index == -1)
			break;
		Get(index)->Resume();
		return 1;
	case SFX_SET_VOLUME:
		if (index == -1)
			break;
		Get(index)->SetVolume(parameters[1]);
		return 1;
	case SFX_SET_PITCH:
		if (index == -1)
			break;
		Get(index)->SetPitch(parameters[1]);
		return 1;
	case SFX_SET_POSITION:
		if (index == -1)
			break;
		Get(index)->SetPosition(parameters[1] * 0.001f, parameters[2] * 0.001f, parameters[3] * 0.001f, parameters[4]);
		return 1;
	case SFX_SET_RADIUS:
		if (index == -1)
			break;
		Get(index)->SetRadius(parameters[1] * 0.001f, parameters[2] * 0.001f);
		return 1;
	case SFX_SET_REVERB_VOLUME:
		if (index == -1)
			break;
		Get(index)->SetReverbVolume(parameters[1]);
		return 1;
	case SFX_SET_PROVIDER:
		if (parameters[1] == 0)
			SetProvider(parameters[2]);
		break;
	case SFX_ATTACH_BANK:
	case SFX_SET_PAN:
		break;
	default:
		return -1;
	}
	return 1;
}
