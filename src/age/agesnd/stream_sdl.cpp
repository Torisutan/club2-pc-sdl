#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO
#include "agesnd/stream_sdl.h"
#include "agesnd/mixer.h"
#include "agesnd/system_sdl.h"
#include "core/output.h"

#include <SDL3/SDL.h>
#include <string.h>


datPagerCallback sdlStream::ReadCallback = { sdlStream::OnRead };
sdlStream sdlStream::Streams[MAX_STREAMS];

// 0x005DA840
sdlStream *sdlStream::Get(int number)
{
	return &Streams[number];
}

// 0x005DAE40
void sdlStream::SetVolume(int volume)
{
	Level = sndMixerLevel((volume + 5000) * 0.0002f) * sndMixerCenter;
}

// 0x005DAF80
void sdlStream::Stop()
{
	if (File) {
		datPager::Cancel(Pager);
		if (Pager.FirstPage == 0)
			delete[] Pager.Name;
		if (Converter) {
			drmp3_uninit(&Decoder);
			SDL_DestroyAudioStream(Converter);
			Converter = 0;
		}
		SDL_free(File);
		File = 0;
	}
	Status = STREAM_STOPPED;
}

// 0x005DAFF0
void sdlStream::Pause()
{
	if (Status == STREAM_PLAYING || Status == STREAM_PLAYING_LOOPED)
		Status = Status == STREAM_PLAYING ? STREAM_PAUSED : STREAM_PAUSED_LOOPED;
}

// 0x005DB050
void sdlStream::Resume()
{
	if (Status == STREAM_PAUSED || Status == STREAM_PAUSED_LOOPED)
		Status = Status == STREAM_PAUSED ? STREAM_PLAYING : STREAM_PLAYING_LOOPED;
}

// 0x005DB0F0
void sdlStream::ReadNext()
{
	int count = SDL_min(Pager.PageCount - PagesRead, (unsigned int)ReadPages);

	Reading = SchedulePageIn(File + (PagesRead << datPager::PageShift), &Pager, PagesRead, count, &ReadCallback, this - Streams);
}

// 0x005DB2F0
void sdlStream::Init()
{
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Status = STREAM_STOPPED;
}

// 0x005DB340
void sdlStream::Quit()
{
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Stop();
}

// 0x005DB360
void sdlStream::OnRead(void *data, int stream)
{
	sdlStream *file = Get(stream);

	sndMixer::Lock();
	file->PagesRead = SDL_min(file->PagesRead + ReadPages, file->Pager.PageCount);
	file->Reading = false;
	sndMixer::Unlock();
}

// A looped stream plays once, as in retail.
// 0x005DB3B0
void sdlStream::Play(int status, const char *name)
{
	if (Status != STREAM_STOPPED) {
		Errorf("Stream already playing!");
		return;
	}
	const char *extension = strrchr(name, '.');
	if (!extension || stricmp(extension, ".mp3") != 0 || !sdlSystem::FindFile(name, Pager))
		return;
	File = (char *)SDL_calloc(Pager.PageCount, 1 << datPager::PageShift);	// not in the heap of the game: up to 12 MB
	if (!File) {
		if (Pager.FirstPage == 0)
			delete[] Pager.Name;
		return;
	}
	PagesRead = 0;
	Reading = false;
	Ended = false;
	Status = status;
	ReadNext();
}

// 0x005DB750
int sdlStream::HandleCommand(unsigned short command, int *parameters)
{
	switch (command) {
	case STREAM_PLAY:
		Get(parameters[0])->Play(parameters[1], (char *)&parameters[2]);
		return 1;
	case STREAM_STOP:
		Get(parameters[0])->Stop();
		return 1;
	case STREAM_PAUSE:
		Get(parameters[0])->Pause();
		return 1;
	case STREAM_RESUME:
		Get(parameters[0])->Resume();
		return 1;
	case STREAM_SET_VOLUME:
		Get(parameters[0])->SetVolume(parameters[1]);
		return 1;
	case STREAM_SET_ZIPFILE:
		sdlSystem::SetZipFile((char *)&parameters[2]);
		return 1;
	default:
		Warningf("AgeSnd: Stream: Not a stream command StreamNum = %d, command = %d\n", parameters[0], command);
		return -1;
	}
}

bool sdlStream::CanDecode() const
{
	return PagesRead == Pager.PageCount || Decoder.memory.currentReadPos + ReadAhead <= PagesRead << datPager::PageShift;
}

// False if what was read so far is not enough to start with, such as the start of a long ID3 tag.
// 0x005DB8A0
bool sdlStream::Start()
{
	if (!drmp3_init_memory(&Decoder, File, Pager.Size, 0))
		return false;
	if (!CanDecode()) {	// it may have missed the header, which has the length
		drmp3_uninit(&Decoder);
		return false;
	}
	SDL_AudioSpec from = { SDL_AUDIO_F32, (int)Decoder.channels, (int)Decoder.sampleRate };
	SDL_AudioSpec to = { SDL_AUDIO_F32, 2, sndMixer::Rate };
	Converter = SDL_CreateAudioStream(&from, &to);
	if (!Converter)
		drmp3_uninit(&Decoder);
	return Converter != 0;
}

// 0x005DBB70
void sdlStream::Update()
{
	if (!File)
		return;
	if (Ended) {
		Stop();
		return;
	}
	if (PagesRead && !Converter && !Start() && PagesRead == Pager.PageCount) {
		Errorf("sdlStream::Update() - not an .mp3 file");
		Stop();
		return;
	}
	if (!Reading && PagesRead < Pager.PageCount)
		ReadNext();
}

// 0x005DBDF0
void sdlStream::UpdateAll()
{
	datPager::Update();
	sndMixer::Lock();
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Update();
	sndMixer::Unlock();
}

void sdlStream::MixAll(float *out, int count)
{
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Mix(out, count);
}

// Adds to pairs of left and right.
void sdlStream::Mix(float *out, int count)
{
	float buffer[DRMP3_MAX_SAMPLES_PER_FRAME];

	if (!Converter || (Status != STREAM_PLAYING && Status != STREAM_PLAYING_LOOPED))
		return;
	while (count > 0 && !Ended) {
		int size = SDL_GetAudioStreamData(Converter, buffer, SDL_min(count * 2 * sizeof(float), sizeof(buffer)));
		int got = size / sizeof(float);
		for (int i = 0; i < got; i++)
			*out++ += buffer[i] * Level;
		count -= got / 2;
		if (got > 0)
			continue;
		if (!CanDecode())
			return;	// the disc is too slow
		drmp3_uint64 frames = drmp3_read_pcm_frames_f32(&Decoder, DRMP3_MAX_PCM_FRAMES_PER_MP3_FRAME, buffer);
		if (frames)
			Ended = !SDL_PutAudioStreamData(Converter, buffer, (int)frames * Decoder.channels * sizeof(float));
		else if (!SDL_FlushAudioStream(Converter) || SDL_GetAudioStreamAvailable(Converter) <= 0)
			Ended = true;
	}
}
