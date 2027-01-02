#include "agesnd/song_sdl.h"
#include "agesnd/mixer.h"
#include "core/file.h"
#include "core/output.h"
#include "data/stream.h"
#include "vector/mathutil.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>


// The ids in .sgt files.
enum {
	ID_DMSG = MAKE_MAGIC('D', 'M', 'S', 'G'),
	ID_SEGH = MAKE_MAGIC('s', 'e', 'g', 'h'),
	ID_TRKL = MAKE_MAGIC('t', 'r', 'k', 'l'),
	ID_DMTK = MAKE_MAGIC('D', 'M', 'T', 'K'),
	ID_TETR = MAKE_MAGIC('t', 'e', 't', 'r'),
	ID_SEQT = MAKE_MAGIC('s', 'e', 'q', 't'),
	ID_EVTL = MAKE_MAGIC('e', 'v', 't', 'l'),
	ID_CURL = MAKE_MAGIC('c', 'u', 'r', 'l'),
	ID_DMBT = MAKE_MAGIC('D', 'M', 'B', 'T'),
	ID_LBDL = MAKE_MAGIC('l', 'b', 'd', 'l'),
	ID_LBND = MAKE_MAGIC('l', 'b', 'n', 'd'),
	ID_BD2H = MAKE_MAGIC('b', 'd', '2', 'h'),
	ID_DMBD = MAKE_MAGIC('D', 'M', 'B', 'D'),
	ID_LBIL = MAKE_MAGIC('l', 'b', 'i', 'l'),
	ID_LBIN = MAKE_MAGIC('l', 'b', 'i', 'n'),
	ID_BINS = MAKE_MAGIC('b', 'i', 'n', 's'),
	ID_DMRF = MAKE_MAGIC('D', 'M', 'R', 'F'),
	ID_FILE = MAKE_MAGIC('f', 'i', 'l', 'e')
};

enum { PATCH = 0, NOTE = 0x90, CONTROL = 0xB0, BEND = 0xE0 };	// types of events
enum { TicksPerQuarter = 768 };

sdlSong sdlSong::Songs[MAX_SONGS];

// 0x005DBE10
sdlSong *sdlSong::Get(int number)
{
	return &Songs[number];
}

// 0x005DC3D0
void sdlSong::Init()
{
	static const SDL_AudioSpec from = { SDL_AUDIO_F32, 2, sndSynth::Rate };
	static const SDL_AudioSpec to = { SDL_AUDIO_F32, 2, sndMixer::Rate };

	for (int i = 0; i < MAX_SONGS; i++) {
		Songs[i].Status = SONG_FREE;
		Songs[i].WantedStatus = SONG_STOPPED;
		Songs[i].Level = 1.0f;
		Songs[i].Converter = SDL_CreateAudioStream(&from, &to);
	}
}

// 0x005DBE20
void sdlSong::Quit()
{
	for (int i = 0; i < MAX_SONGS; i++) {
		Songs[i].Free();
		SDL_DestroyAudioStream(Songs[i].Converter);
		Songs[i].Converter = 0;
	}
}

// 0x005DC4B0
void sdlSong::StopAll()
{
	Displayf("sdlSong: Calling for hard stop of all songs!");
	for (int i = 0; i < MAX_SONGS; i++) {
		Songs[i].Stop();
		sndMixer::Lock();
		Songs[i].Synth.Silence();
		sndMixer::Unlock();
	}
}

void sdlSong::Free()
{
	SDL_WaitThread(Thread, 0);
	Thread = 0;
	sndMixer::Lock();
	Status = SONG_FREE;
	Synth.Unload();
	SDL_ClearAudioStream(Converter);
	sndMixer::Unlock();
	SDL_free(Bank);
	Bank = 0;
	SDL_free(Events);
	Events = 0;
	EventCount = 0;
	EventSize = 0;
}

// 0x005DBEB0
int sdlSong::UnLoad(int number)
{
	if (Status == SONG_FREE || Status == SONG_LOAD_PENDING) {
		Warningf("sdlSong::UnLoad: Can't unload song %d - was never loaded or still loading!", number);
		return -1;
	}
	Free();
	return 1;
}

// 0x005DC6A0
int sdlSong::Load(int number, const char *name)
{
	if (Status != SONG_FREE) {
		Errorf("sdlSong::Load -- Song %d already loded!", number);
		return -1;
	}
	Free();
	SDL_strlcpy(FileName, name, sizeof(FileName));
	WantedStatus = SONG_STOPPED;
	Status = SONG_LOAD_PENDING;
	Thread = SDL_CreateThread(LoadThread, "sdlSong", this);
	if (!Thread) {
		Errorf("sdlSong::Load - %s", SDL_GetError());
		Status = SONG_FREE;
	}
	return 1;
}

// 0x005DC510
int sdlSong::LoadThread(void *parameter)
{
	sdlSong *song = (sdlSong *)parameter;
	bool read = song->Read();

	SDL_free(song->File);
	song->File = 0;
	sndMixer::Lock();
	if (read) {
		song->Status = SONG_STOPPED;
		if (song->WantedStatus == SONG_PLAYING)
			song->Play();
	}
	else {
		song->Status = SONG_FREE;
		song->WantedStatus = SONG_STOPPED;
	}
	sndMixer::Unlock();
	return 0;
}

bool sdlSong::Read()
{
	char bank[MaxPath];
	size_t size;
	sndChunk segment;

	File = (char *)SDL_LoadFile(coreDiskName(FileName), &size);
	if (!File || !sndChunk::Find(File, size, ID_DMSG, segment)) {
		Errorf("Couldn't open segment %s.", FileName);
		return false;
	}
	SDL_strlcpy(bank, FileName, sizeof(bank));
	char *name = bank;
	for (char *p = bank; *p; p++) {
		if (*p == '\\' || *p == '/')
			name = p + 1;
	}
	*name = 0;
	if (!ReadTracks(segment, name, (int)(bank + sizeof(bank) - name))) {
		Errorf("Couldn't read segment %s", FileName);
		return false;
	}
	if (!*name)
		return true;	// has no instruments: silent
	Bank = (char *)SDL_LoadFile(coreDiskName(bank), &size);
	if (!Bank || !Synth.Load(Bank, size)) {
		Errorf("Couldn't load the instruments %s", bank);
		return false;
	}
	return true;
}

// Sets bank to the name of the file with the instruments.
bool sdlSong::ReadTracks(const sndChunk &segment, char *bank, int size)
{
	sndChunk header, tracks, track, chunk;

	if (!sndChunk::Find(segment.Data, segment.Size, ID_SEGH, header) || !sndChunk::Find(segment.Data, segment.Size, ID_TRKL, tracks))
		return false;
	Length = header.Get<int>(4);
	LoopStart = header.Get<int>(12);
	LoopEnd = header.Get<int>(16);
	if (!header.Get<int>(0))
		LoopEnd = 0;
	else if (!LoopEnd)
		LoopEnd = Length;
	if (Length <= 0 || LoopStart < 0 || LoopEnd < 0 || (LoopEnd && LoopStart >= LoopEnd))
		return false;
	double tempo = 120.0;
	while (sndChunk::Next(tracks.Data, tracks.Size, track)) {
		if (track.List != ID_DMTK)
			continue;
		if (sndChunk::Find(track.Data, track.Size, ID_TETR, chunk))
			tempo = chunk.Get<double>(12);	// all of them have one tempo
		if (sndChunk::Find(track.Data, track.Size, ID_SEQT, chunk))
			ReadSequence(chunk);
		if (sndChunk::Find(track.Data, track.Size, ID_DMBT, chunk))
			ReadBand(chunk, bank, size);
	}
	if (!(tempo >= 1.0 && tempo <= 1000.0))
		return false;
	TicksPerSample = tempo * TicksPerQuarter / (60.0 * sndSynth::Rate);
	SDL_qsort(Events, EventCount, sizeof(Event), [](const void *a, const void *b) {
		const Event *first = (const Event *)a;
		const Event *second = (const Event *)b;
		if (first->Time != second->Time)
			return first->Time < second->Time ? -1 : 1;
		return (first->Type == NOTE) - (second->Type == NOTE);	// notes start with what was set at that time
	});
	return true;
}

void sdlSong::ReadBand(const sndChunk &track, char *bank, int size)
{
	sndChunk bands, band, header, instruments, instrument, data, reference, file;

	if (!sndChunk::Find(track.Data, track.Size, ID_LBDL, bands) || !sndChunk::Find(bands.Data, bands.Size, ID_LBND, band)
		|| !sndChunk::Find(band.Data, band.Size, ID_BD2H, header) || !sndChunk::Find(band.Data, band.Size, ID_DMBD, band) || !sndChunk::Find(band.Data, band.Size, ID_LBIL, instruments))
		return;
	int time = header.Get<int>(4);	// some songs set a volume before it, which does not last
	while (sndChunk::Next(instruments.Data, instruments.Size, instrument)) {
		if (instrument.List != ID_LBIN || !sndChunk::Find(instrument.Data, instrument.Size, ID_BINS, data))
			continue;
		int channel = data.Get<int>(24);
		int flags = data.Get<int>(28);
		unsigned int patch = data.Get<unsigned int>(0);
		if (channel < 0 || channel >= sndSynth::NumChannels)
			continue;
		if (Event *event = AddEvent(-1, PATCH, channel)) {
			event->Value1 = (unsigned short)patch;
			event->Value2 = (unsigned short)(patch >> 16);
		}
		if (flags & 0x20) {
			if (Event *event = AddEvent(time, CONTROL, channel)) {
				event->Value1 = 10;
				event->Value2 = data.Get<unsigned char>(32);
			}
		}
		if (flags & 0x40) {
			if (Event *event = AddEvent(time, CONTROL, channel)) {
				event->Value1 = 7;
				event->Value2 = data.Get<unsigned char>(33);
			}
		}
		if (!*bank && sndChunk::Find(instrument.Data, instrument.Size, ID_DMRF, reference)
			&& sndChunk::Find(reference.Data, reference.Size, ID_FILE, file)) {
			int i = 0;
			for (; i < size - 1 && file.Get<unsigned short>(i * 2); i++)
				bank[i] = (char)file.Get<unsigned short>(i * 2);	// UTF-16, but the names are plain
			bank[i] = 0;
		}
	}
}

void sdlSong::ReadSequence(const sndChunk &sequence)
{
	enum { NoteSize = 20, CurveSize = 32, SmoothStep = 16 };
	sndChunk chunk;

	if (sndChunk::Find(sequence.Data, sequence.Size, ID_EVTL, chunk) && chunk.Get<int>(0) == NoteSize) {
		for (size_t at = 4; at + NoteSize <= chunk.Size; at += NoteSize) {
			Event *event = AddEvent(Max(chunk.Get<int>(at) + chunk.Get<short>(at + 12), 0), chunk.Get<unsigned char>(at + 14), chunk.Get<int>(at + 8));
			if (!event)
				continue;
			event->Length = chunk.Get<int>(at + 4);
			event->Value1 = chunk.Get<unsigned char>(at + 15);
			event->Value2 = chunk.Get<unsigned char>(at + 16);
		}
	}
	if (sndChunk::Find(sequence.Data, sequence.Size, ID_CURL, chunk) && chunk.Get<int>(0) == CurveSize) {
		for (size_t at = 4; at + CurveSize <= chunk.Size; at += CurveSize) {
			int start = chunk.Get<int>(at) + chunk.Get<short>(at + 16);
			int length = chunk.Get<unsigned char>(at + 25) == 4 ? chunk.Get<int>(at + 4) : 0;	// the others jump to their end
			int from = chunk.Get<short>(at + 18);
			int to = chunk.Get<short>(at + 20);
			bool bend = chunk.Get<unsigned char>(at + 24) == 3;
			for (int time = length > 0 ? 0 : length; time <= length; time += SmoothStep) {
				Event *event = AddEvent(Max(start + time, 0), bend ? BEND : CONTROL, chunk.Get<int>(at + 12));
				if (!event)
					break;
				float part = length > 0 ? 0.5f - 0.5f * cosf(3.1415927f * time / length) : 1.0f;
				event->Value1 = chunk.Get<unsigned char>(at + 26);
				event->Value2 = (unsigned short)(from + (to - from) * part);
			}
		}
	}
}

// 0 if there is no such channel, or no memory.
sdlSong::Event *sdlSong::AddEvent(int time, int type, int channel)
{
	if (channel < 0 || channel >= sndSynth::NumChannels)
		return 0;
	if (EventCount == EventSize) {
		int size = EventSize ? EventSize * 2 : 256;
		Event *events = (Event *)SDL_realloc(Events, size * sizeof(Event));
		if (!events)
			return 0;
		Events = events;
		EventSize = size;
	}
	Event *event = &Events[EventCount++];
	memset(event, 0, sizeof(*event));
	event->Time = time;
	event->Type = (unsigned char)type;
	event->Channel = (unsigned char)channel;
	return event;
}

// 0x005DC070
void sdlSong::Play()
{
	sndMixer::Lock();
	WantedStatus = SONG_PLAYING;
	if (Status == SONG_FREE || Status == SONG_LOAD_PENDING)
		Warningf("Agesnd: sdlSong: Couldn't Play Song %d, was never loaded", (int)(this - Songs));
	else if (Status == SONG_PLAYING)
		Warningf("Agesnd: sdlSong::Play(): Song %d already playing!", (int)(this - Songs));
	else {
		if (Status != SONG_PAUSED) {
			Time = -1.0;
			NextEvent = 0;
		}
		Status = SONG_PLAYING;
	}
	sndMixer::Unlock();
}

// What sounds fades as its instruments say.
// 0x005DBFC0
void sdlSong::Stop()
{
	sndMixer::Lock();
	WantedStatus = SONG_STOPPED;
	if (Status == SONG_PLAYING || Status == SONG_PAUSED)
		Status = SONG_STOPPED;
	Synth.Release();
	sndMixer::Unlock();
}

// 0x005DC190
void sdlSong::Pause()
{
	sndMixer::Lock();
	WantedStatus = SONG_STOPPED;
	if (Status == SONG_PLAYING) {
		Synth.Release();
		Status = WantedStatus = SONG_PAUSED;
	}
	sndMixer::Unlock();
}

// 0x005DC660
void sdlSong::Resume()
{
	WantedStatus = SONG_PLAYING;
	if (Status == SONG_FREE)
		Errorf("Agesnd: sdlSong: Couldn't Resume Song %d, was never loaded", (int)(this - Songs));
	else if (Status != SONG_LOAD_PENDING && Status != SONG_PLAYING)
		Play();
}

// 0x005DC310
void sdlSong::SetVolume(int volume)
{
	Level = Clamp((volume + 5000) * 0.0002f, 0.0f, 1.0f);
}

// 0x005DC850
int sdlSong::HandleCommand(unsigned short command, int *parameters)
{
	switch (command) {
	case SONG_LOAD:
		Get(parameters[0])->Load(parameters[0], (char *)&parameters[2]);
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
	case SONG_SET_TEMPO:	// nothing sends it
	case SONG_SET_ATTR:
		return 1;
	default:
		Errorf("AgeSnd: sdlSong: Not a sdlSong command %d", parameters[0]);
		return -1;
	}
}

void sdlSong::MixAll(float *out, int count)
{
	for (int i = 0; i < MAX_SONGS; i++) {
		if (Songs[i].Status != SONG_FREE && Songs[i].Status != SONG_LOAD_PENDING)
			Songs[i].Mix(out, count);
	}
}

// Adds to pairs of left and right.
void sdlSong::Mix(float *out, int count)
{
	float buffer[256 * 2];

	while (count > 0) {
		int got = SDL_GetAudioStreamData(Converter, buffer, SDL_min(count * 2 * sizeof(float), sizeof(buffer))) / sizeof(float);
		for (int i = 0; i < got; i++)
			*out++ += buffer[i] * Level;
		count -= got / 2;
		if (got > 0)
			continue;
		memset(buffer, 0, sizeof(buffer));
		Render(buffer, 256);
		if (!SDL_PutAudioStreamData(Converter, buffer, sizeof(buffer)))
			return;
	}
}

void sdlSong::Render(float *out, int count)
{
	while (count > 0) {
		int part = count;
		if (Status == SONG_PLAYING) {
			for (; NextEvent < EventCount && Events[NextEvent].Time <= Time; NextEvent++) {
				const Event &event = Events[NextEvent];
				if (event.Type == PATCH)
					Synth.SetPatch(event.Channel, event.Value1 | event.Value2 << 16);
				else if (event.Type == NOTE)
					Synth.NoteOn(event.Channel, event.Value1, event.Value2, (int)(event.Length / TicksPerSample));
				else if (event.Type == CONTROL)
					Synth.Control(event.Channel, event.Value1, event.Value2);
				else if (event.Type == BEND)
					Synth.Bend(event.Channel, event.Value2);
			}
			int end = LoopEnd ? LoopEnd : Length;
			if (Time < 0.0)
				Time = 0.0;
			if (Time >= end) {
				if (!LoopEnd) {
					Status = SONG_STOPPED;
					continue;
				}
				Time += LoopStart - LoopEnd;
				for (NextEvent = 0; NextEvent < EventCount && Events[NextEvent].Time < LoopStart; NextEvent++)
					;
				continue;
			}
			double next = NextEvent < EventCount && Events[NextEvent].Time < end ? Events[NextEvent].Time : end;
			part = (int)Min((int)ceil((next - Time) / TicksPerSample), count);
			if (part < 1)
				part = 1;
			Time += part * TicksPerSample;
		}
		Synth.Mix(out, part);
		for (int i = 0; i < part * 2; i++)
			out[i] = Clamp(out[i], -1.0f, 1.0f);	// as the synthesizer of DirectMusic
		out += part * 2;
		count -= part;
	}
}
