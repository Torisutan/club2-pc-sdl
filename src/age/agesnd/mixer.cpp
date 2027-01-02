#include "agesnd/mixer.h"
#include "agesnd/sfx_sdl.h"
#include "agesnd/song_sdl.h"
#include "agesnd/stream_sdl.h"
#include "core/output.h"
#include "vector/mathutil.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <string.h>


static SDL_AudioStream *Device;

static void SDLCALL MixSounds(void *, SDL_AudioStream *stream, int needed, int)
{
	float buffer[512 * 2];

	while (needed > 0) {
		memset(buffer, 0, sizeof(buffer));
		sdlSfx::MixAll(buffer, 512);
		sdlStream::MixAll(buffer, 512);
		sdlSong::MixAll(buffer, 512);
		for (int i = 0; i < 512 * 2; i++)
			buffer[i] = Clamp(buffer[i], -1.0f, 1.0f);
		SDL_PutAudioStreamData(stream, buffer, sizeof(buffer));
		needed -= sizeof(buffer);
	}
}

bool sndMixer::Init()
{
	static const SDL_AudioSpec format = { SDL_AUDIO_F32, 2, Rate };

	if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
		Errorf("sndMixer::Init - %s", SDL_GetError());
		return false;
	}
	Device = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, MixSounds, 0);
	if (!Device) {
		Errorf("sndMixer::Init - %s", SDL_GetError());
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		return false;
	}
	SDL_ResumeAudioStreamDevice(Device);
	return true;
}

void sndMixer::Quit()
{
	if (Device) {
		SDL_DestroyAudioStream(Device);
		Device = 0;
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
	}
}

void sndMixer::Lock()
{
	SDL_LockAudioStream(Device);
}

void sndMixer::Unlock()
{
	SDL_UnlockAudioStream(Device);
}

void sndMixerSample::Start(const short *data, int length, int loopStart)
{
	Data = data;
	Length = length;
	LoopStart = loopStart < length ? loopStart : 0;
	Position = 0.0;
	Playing = length > 0;
}

int sndMixerSample::Get(int index) const
{
	if (index < Length)
		return Data[index];
	if (LoopStart < 0)
		return 0;
	return Data[LoopStart + (index - Length) % (Length - LoopStart)];
}

// A slower sound goes in straight lines from sample to sample. A faster one takes the mean of all samples in a step.
void sndMixerSample::Mix(float *out, int count)
{
	for (; Playing && count; count--) {
		int first = (int)Position;
		double value;
		if (Step <= 1.0)
			value = Get(first) + (Get(first + 1) - Get(first)) * (Position - first);
		else {
			double end = Position + Step;
			value = 0.0;
			for (int i = first; i < end; i++)
				value += Get(i) * (SDL_min(i + 1.0, end) - SDL_max(i, Position));
			value /= Step;
		}
		*out++ += (float)value * Left * (1.0f / 32768.0f);
		*out++ += (float)value * Right * (1.0f / 32768.0f);
		Position += Step;
		while (Position >= Length && Playing) {
			if (LoopStart >= 0)
				Position -= Length - LoopStart;
			else
				Playing = false;
		}
	}
}

float sndMixerLevel(float volume)
{
	return powf(volume, 5.0f / 3.0f);
}
