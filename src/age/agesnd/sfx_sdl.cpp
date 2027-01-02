#include "agesnd/sfx_sdl.h"
#include "agesnd/system_sdl.h"
#include "core/output.h"

#include <math.h>


sdlSfx sdlSfx::Sfx[MAX_VOICES];

// 0x005D9AB0
sdlSfx *sdlSfx::Get(int index)
{
	return &Sfx[index];
}

// 0x005D9AC0
void sdlSfx::Init()
{
	for (int i = 0; i < MAX_VOICES; i++) {
		Sfx[i].VoiceCount = 0;
		Sfx[i].Number = -1;
		Sfx[i].Bank = -1;
	}
}

void sdlSfx::MixAll(float *out, int count)
{
	for (int i = 0; i < MAX_VOICES; i++) {
		for (int j = 0; j < Sfx[i].VoiceCount; j++)
			Sfx[i].Voices[j].Sample.Mix(out, count);
	}
}

// 0x005D9C50
void sdlSfx::Stop(bool release)
{
	Status = SFX_STOPPED;
	for (int i = 0; i < VoiceCount; i++)
		Voices[i].Sample.Stop();
	Number = -1;
	if (release) {
		VoiceCount = 0;
		Bank = -1;
	}
}

// 0x005D9D00
void sdlSfx::StopBank(int bank)
{
	sndMixer::Lock();
	for (int i = 0; i < MAX_VOICES; i++) {
		if (Sfx[i].Bank == bank) {
			Warningf("Calling for hard stop of sound effect in bank %d", bank);
			Get(i)->Stop(true);
		}
	}
	sndMixer::Unlock();
}

// 0x005D9D50
void sdlSfx::Pause()
{
	if (Status == SFX_PLAYING || Status == SFX_PLAYING_LOOPED) {
		Status = Status == SFX_PLAYING ? SFX_PAUSED : SFX_PAUSED_LOOPED;
		for (int i = 0; i < VoiceCount; i++)
			Voices[i].Sample.Stop();
	}
}

// 0x005D9DB0
void sdlSfx::Resume()
{
	if (Status == SFX_PAUSED || Status == SFX_PAUSED_LOOPED) {
		Status = Status == SFX_PAUSED ? SFX_PLAYING : SFX_PLAYING_LOOPED;
		for (int i = 0; i < VoiceCount; i++)
			Voices[i].Sample.Resume();
	}
}

// 0x005D9E10
void sdlSfx::SetVolume(int volume)
{
	for (int i = 0; i < VoiceCount; i++) {
		float level = sdlSystem::MasterVolume
			* (Voices[i].Data->Volume * Voices[i].Program->Volume * Voices[i].Split->Volume * (1.0f / (127 * 127 * 127)));
		level = level * (volume + 5000) * 0.0002f;
		if (Positional)
			level = sqrtf(level);
		Voices[i].Volume = Clamp(level, 0.0f, 1.0f);
	}
	SetLevels();
}

// A sound with a position is as loud at any distance up to the outer radius; snd3DControl makes it quieter. The angle to the
// side is heard, and that it is behind.
void sdlSfx::SetLevels()
{
	float left;
	float right;

	if (!Positional) {
		left = sndMixerCenter;
		right = sndMixerCenter;
	}
	else {
		float distance = Position.Mag();
		if (distance > OuterRadius) {
			left = 0.0f;
			right = 0.0f;
		}
		else {
			right = distance > 0.0f ? 0.5f + asinf(Clamp(Position.x / distance, -1.0f, 1.0f)) / PI : 0.5f;
			left = 1.0f - right;
			if (Position.z > 0.0f) {
				left *= 0.75f;
				right *= 0.75f;
			}
		}
	}
	for (int i = 0; i < VoiceCount; i++) {
		float level = sndMixerLevel(Voices[i].Volume);
		Voices[i].Sample.SetLevels(level * left, level * right);
	}
}

// 0x005D9EF0
void sdlSfx::SetPitch(int pitch)
{
	for (int i = 0; i < VoiceCount; i++) {
		int cents = (Voices[i].Split->Transpose - Voices[i].Data->Note + Voices[i].Program->Transpose + Note) * 100
			+ Voices[i].Data->FineTune + Voices[i].Split->FineTune + pitch + Voices[i].Program->FineTune;
		unsigned int rate = (unsigned int)Mul(pow(2.0, cents * (1.0f / 1200.0f)), Voices[i].Data->Format.Format.nSamplesPerSec);
		if (rate < 100)
			rate = 100;
		else if (rate > 200000)
			rate = 200000;
		Voices[i].Sample.SetRate(rate);
	}
}

// 0x005D9FE0
void sdlSfx::SetPosition(float x, float y, float z, int relative)
{
	Position.Set(x, y, z);
	SetLevels();
}

// 0x005DA030
void sdlSfx::SetRadius(float inner, float outer)
{
	OuterRadius = outer;
	SetLevels();
}

// 0x004069C0
void sdlSfx::SetReverbVolume(int volume)
{
}

// 0x005DA080
int sdlSfx::GetStatus()
{
	return Status;
}

// 0x005DA090
short sdlSfx::GetNumber()
{
	return Number;
}

// 0x005DA0A0
bool sdlSfx::Update()
{
	bool playing = false;

	for (int i = 0; i < VoiceCount; i++) {
		if (Voices[i].Sample.IsPlaying())
			playing = true;
	}
	if (!playing && Status != SFX_PAUSED && Status != SFX_PAUSED_LOOPED) {
		Status = SFX_STOPPED;
		Number = -1;
		Bank = -1;
	}
	return playing;
}

// 0x005DA170
int sdlSfx::Find(int number)
{
	for (int i = 0; i < MAX_VOICES; i++) {
		if (Sfx[i].Number == number)
			return i;
	}
	return -1;
}

// 0x005DA1A0
int sdlSfx::AllocateVoice(int number)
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
void sdlSfx::Quit()
{
	for (int i = 0; i < MAX_VOICES; i++)
		Sfx[i].Stop(false);
}

// 0x005DA240
void sdlSfx::PlayMidi(int bank, unsigned int program, unsigned int note, unsigned int volume, int pan, int positional, int pitch)
{

	VoiceCount = 0;
	if (sdlSystem::Banks[bank].Status != SYSTEM_BANK_LOADED) {
		Errorf("sdlSfx::PlayMidi(): Bank %d not loaded!", bank);
		Number = -1;
		return;
	}
	if (program >= sdlSystem::Banks[bank].Header->ProgramCount) {
		Errorf("sdlSfx::PlayMidi(): Invalid program number %d!", program);
		Number = -1;
	}
	else {
		sdlProgram *data = sdlSystem::Banks[bank].Header->Programs[program];
		int splitCount = data->SplitCount;
		for (int i = 0; i < splitCount; i++) {
			sdlSplit *split = data->Splits[i];
			if (note >= split->LowNote && note <= split->HighNote) {
				int count = split->SampleCount;
				int j;

				Status = SFX_PLAYING;
				Note = note;
				Bank = bank;
				if (count > MaxVoices)
					count = MaxVoices;
				for (j = 0; j < count; j++) {
					sdlSample *sample = split->Samples[j];
					int loopStart = -1;
					Voices[j].Program = data;
					Voices[j].Split = split;
					Voices[j].Data = sample;
					if (sample->Looped) {
						loopStart = positional ? sample->LoopStart : 0;
						Status = SFX_PLAYING_LOOPED;
					}
					Voices[j].Sample.Start((short *)sample->Data, sample->Size / sizeof(short), loopStart);
				}
				VoiceCount = count;
				Positional = positional != 0;
				Position.Zero();
				OuterRadius = 100000.0f;
				SetPitch(pitch);
				SetVolume(volume * 5000 / 127 - 5000);
				return;
			}
		}
	}
}

// 0x005DA560
int sdlSfx::HandleCommand(unsigned short command, int *parameters)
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
	case SFX_ATTACH_BANK:
	case SFX_SET_PAN:
		break;
	default:
		return -1;
	}
	return 1;
}
