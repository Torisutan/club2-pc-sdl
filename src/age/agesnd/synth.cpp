#include "agesnd/synth.h"
#include "core/new.h"
#include "data/stream.h"
#include "vector/mathutil.h"

#include <math.h>
#include <string.h>


// The ids in .dls files.
enum {
	ID_RIFF = MAKE_MAGIC('R', 'I', 'F', 'F'),
	ID_LIST = MAKE_MAGIC('L', 'I', 'S', 'T'),
	ID_DLS = MAKE_MAGIC('D', 'L', 'S', ' '),
	ID_LINS = MAKE_MAGIC('l', 'i', 'n', 's'),
	ID_INS = MAKE_MAGIC('i', 'n', 's', ' '),
	ID_INSH = MAKE_MAGIC('i', 'n', 's', 'h'),
	ID_LRGN = MAKE_MAGIC('l', 'r', 'g', 'n'),
	ID_RGN = MAKE_MAGIC('r', 'g', 'n', ' '),
	ID_RGN2 = MAKE_MAGIC('r', 'g', 'n', '2'),
	ID_RGNH = MAKE_MAGIC('r', 'g', 'n', 'h'),
	ID_LAR2 = MAKE_MAGIC('l', 'a', 'r', '2'),
	ID_ART2 = MAKE_MAGIC('a', 'r', 't', '2'),
	ID_WLNK = MAKE_MAGIC('w', 'l', 'n', 'k'),
	ID_WSMP = MAKE_MAGIC('w', 's', 'm', 'p'),
	ID_PTBL = MAKE_MAGIC('p', 't', 'b', 'l'),
	ID_WVPL = MAKE_MAGIC('w', 'v', 'p', 'l'),
	ID_FMT = MAKE_MAGIC('f', 'm', 't', ' '),
	ID_DATA = MAKE_MAGIC('d', 'a', 't', 'a')
};

const float Floor = -96.0f;              // decibels, silent from here on
const float Headroom = -0.6f;
const int MiddlePan = 64;
const float DirectLevel = 0.9487f;	// of what the reverb comes on top of
const float ReverbLevel = 0.103f;
const float ReverbTime = 1.0f;	// seconds to fade by 60 decibels

// A connection of an articulation, as source and destination.
#define CONNECTION(source, destination) ((source) << 16 | (destination))

bool sndChunk::Next(const char *&data, size_t &left, sndChunk &chunk)
{
	unsigned int size;

	if (left < 8)
		return false;
	memcpy(&chunk.Id, data, 4);
	memcpy(&size, data + 4, 4);
	if (size > left - 8)
		return false;
	chunk.Data = data + 8;
	chunk.Size = size;
	chunk.List = 0;
	size_t whole = size + 8 + (size & 1);	// the last one may lack the byte that fills it up
	if (whole > left)
		whole = left;
	data += whole;
	left -= whole;
	if (chunk.Id == ID_RIFF || chunk.Id == ID_LIST) {
		if (size < 4)
			return false;
		memcpy(&chunk.List, chunk.Data, 4);
		chunk.Data += 4;
		chunk.Size -= 4;
	}
	return true;
}

bool sndChunk::Find(const char *data, size_t left, unsigned int id, sndChunk &chunk)
{
	while (Next(data, left, chunk)) {
		if (chunk.List == id || (!chunk.List && chunk.Id == id))
			return true;
	}
	return false;
}

static inline float ToDecibels(float level)
{
	return level > 0.0f ? 20.0f * log10f(level) : Floor * 2.0f;
}

static inline float FromDecibels(float decibels)
{
	return powf(10.0f, decibels * 0.05f);
}

// Of a MIDI value, such as the volume of a channel.
static inline float MidiDecibels(int value)
{
	return 2.0f * ToDecibels(value / 127.0f);
}

static inline float Semitones(float count)
{
	return powf(2.0f, count / 12.0f);
}

sndSynth::sndSynth()
{
	Regions = 0;
	RegionCount = 0;
	Unload();
}

sndSynth::~sndSynth()
{
	Unload();
}

void sndSynth::Unload()
{
	delete[] Regions;
	Regions = 0;
	RegionCount = 0;
	Silence();
	for (int i = 0; i < NumChannels; i++) {
		Channel &channel = Channels[i];
		channel.Patch = 0;
		channel.Volume = 100;
		channel.Expression = 127;
		channel.Pan = MiddlePan;
		channel.Wheel = 0;
		channel.Bend = 0;
		channel.Sustain = false;
	}
}

bool sndSynth::Load(const char *data, size_t size)
{
	sndChunk file, instruments, chunk, regions;

	if (!sndChunk::Find(data, size, ID_DLS, file) || !sndChunk::Find(file.Data, file.Size, ID_LINS, instruments))
		return false;
	int count = 0;
	const char *at = instruments.Data;
	size_t left = instruments.Size;
	while (sndChunk::Next(at, left, chunk)) {
		if (chunk.List == ID_INS && sndChunk::Find(chunk.Data, chunk.Size, ID_LRGN, regions)) {
			sndChunk region;
			while (sndChunk::Next(regions.Data, regions.Size, region))
				count++;
		}
	}
	Regions = NEW Region[count];
	at = instruments.Data;
	left = instruments.Size;
	while (sndChunk::Next(at, left, chunk)) {
		if (chunk.List == ID_INS)
			AddInstrument(chunk, file);
	}
	return RegionCount > 0;
}

void sndSynth::ReadArticulation(const sndChunk &list, Articulation &art)
{
	sndChunk lar2, art2;

	if (!sndChunk::Find(list.Data, list.Size, ID_LAR2, lar2) || !sndChunk::Find(lar2.Data, lar2.Size, ID_ART2, art2))
		return;
	unsigned int count = art2.Get<unsigned int>(4);
	size_t at = art2.Get<unsigned int>(0);
	for (; count && at + 12 <= art2.Size; count--, at += 12) {
		int source = art2.Get<unsigned short>(at);
		int control = art2.Get<unsigned short>(at + 2);
		int scale = art2.Get<int>(at + 8);
		float value = scale / 65536.0f;
		float seconds = Semitones(value * 0.01f);	// times are in cents too, from a second

		switch (CONNECTION(source, art2.Get<unsigned short>(at + 4))) {
		case CONNECTION(0, 0x004): art.Pan = value * 0.001f; break;
		case CONNECTION(0, 0x104): art.LfoRate = 440.0f * Semitones((value - 6900.0f) * 0.01f); break;
		case CONNECTION(0, 0x105): art.LfoDelay = seconds; break;
		case CONNECTION(0, 0x206): art.Attack = seconds; break;
		case CONNECTION(0, 0x207): art.Decay = seconds; break;
		case CONNECTION(0, 0x209): art.Release = seconds; break;
		case CONNECTION(0, 0x20A): art.Sustain = Floor * (1.0f - value * 0.001f); break;
		case CONNECTION(0, 0x20C): art.Hold = seconds; break;
		case CONNECTION(0, 0x30A): art.Attack2 = seconds; break;
		case CONNECTION(0, 0x30B): art.Decay2 = seconds; break;
		case CONNECTION(0, 0x30D): art.Release2 = seconds; break;
		case CONNECTION(0, 0x30E): art.Sustain2 = value * 0.001f; break;
		case CONNECTION(1, 0x001): art.LfoGain = value * 0.1f; break;
		case CONNECTION(1, 0x003): (control ? art.LfoWheelPitch : art.LfoPitch) = value; break;
		case CONNECTION(5, 0x003): art.Pitch2 = value; break;
		}
	}
}

void sndSynth::AddInstrument(const sndChunk &instrument, const sndChunk &file)
{
	static const Articulation plain = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 5.0f, 0.01f, 0.0f, 0.0f, 0.0f };
	sndChunk header, regions, chunk, table, pool;

	if (!sndChunk::Find(instrument.Data, instrument.Size, ID_INSH, header) || !sndChunk::Find(instrument.Data, instrument.Size, ID_LRGN, regions)
		|| !sndChunk::Find(file.Data, file.Size, ID_PTBL, table) || !sndChunk::Find(file.Data, file.Size, ID_WVPL, pool))
		return;
	Articulation art = plain;
	ReadArticulation(instrument, art);
	while (sndChunk::Next(regions.Data, regions.Size, chunk)) {
		sndChunk range, link, sample, wave, format, data;
		if ((chunk.List != ID_RGN && chunk.List != ID_RGN2) || !sndChunk::Find(chunk.Data, chunk.Size, ID_RGNH, range)
			|| !sndChunk::Find(chunk.Data, chunk.Size, ID_WLNK, link))
			continue;
		size_t index = link.Get<unsigned int>(8);
		if (index >= table.Get<unsigned int>(4) || index >= table.Size / 4)
			continue;
		size_t offset = table.Get<unsigned int>(table.Get<unsigned int>(0) + index * 4);
		if (offset >= pool.Size)
			continue;
		const char *at = pool.Data + offset;
		size_t left = pool.Size - offset;
		if (!sndChunk::Next(at, left, wave) || !sndChunk::Find(wave.Data, wave.Size, ID_FMT, format) || !sndChunk::Find(wave.Data, wave.Size, ID_DATA, data))
			continue;
		if (format.Get<unsigned short>(0) != 1 || format.Get<unsigned short>(2) != 1 || format.Get<unsigned short>(14) != 16)
			continue;	// all of them have one channel of 16 bits
		if (!sndChunk::Find(chunk.Data, chunk.Size, ID_WSMP, sample) && !sndChunk::Find(wave.Data, wave.Size, ID_WSMP, sample))
			continue;

		Region &region = Regions[RegionCount];
		region.Patch = (header.Get<unsigned int>(4) & 0x80007F7F) << 8 | header.Get<unsigned int>(8) | (header.Get<unsigned int>(4) & 0x80000000);
		region.Low = range.Get<unsigned short>(0);
		region.High = range.Get<unsigned short>(2);
		region.Samples = (const short *)data.Data;
		region.Length = (int)(data.Size / 2);
		region.SampleRate = format.Get<int>(4);
		region.Key = sample.Get<unsigned short>(4) - sample.Get<short>(6) * 0.01f;
		region.Gain = sample.Get<int>(8) / 655360.0f;
		region.LoopStart = 0;
		region.LoopLength = 0;
		if (sample.Get<unsigned int>(16)) {
			size_t loop = sample.Get<unsigned int>(0);
			region.LoopStart = sample.Get<int>(loop + 8);
			region.LoopLength = sample.Get<int>(loop + 12);
			if (region.LoopStart < 0 || region.LoopLength <= 0 || region.LoopStart >= region.Length || region.LoopLength > region.Length - region.LoopStart)
				region.LoopLength = 0;
		}
		region.Art = art;
		ReadArticulation(chunk, region.Art);
		if (region.Length > 0)
			RegionCount++;
	}
}

void sndSynth::SetPatch(int channel, unsigned int patch)
{
	Channels[channel].Patch = patch;
}

// Plays all regions that have the key: some instruments are in layers.
void sndSynth::NoteOn(int channel, int note, int velocity, int length)
{
	for (int i = 0; i < RegionCount; i++) {
		if (Regions[i].Patch == Channels[channel].Patch && note >= Regions[i].Low && note <= Regions[i].High)
			Start(Regions[i], channel, note, velocity, length);
	}
}

// Without a free voice it takes the one that fades for the longest time, or else the oldest.
void sndSynth::Start(const Region &region, int channel, int note, int velocity, int length)
{
	Voice *voice = &Voices[0];
	for (int i = 0; i < MaxVoices; i++) {
		if (!Voices[i].Source) {
			voice = &Voices[i];
			break;
		}
		if (Voices[i].ReleaseAge > voice->ReleaseAge || (Voices[i].ReleaseAge == voice->ReleaseAge && Voices[i].Age > voice->Age))
			voice = &Voices[i];
	}
	voice->Source = &region;
	voice->Channel = channel;
	voice->Note = note;
	voice->Velocity = MidiDecibels(velocity);
	voice->Position = 0.0;
	voice->Age = 0;
	voice->Left = length;
	voice->ReleaseAge = -1;
	voice->LeftGain = -1.0f;	// not set yet
}

void sndSynth::Control(int channel, int control, int value)
{
	switch (control) {
	case 1:
		Channels[channel].Wheel = value;
		break;
	case 7:
		Channels[channel].Volume = value;
		break;
	case 10:
		Channels[channel].Pan = value;
		break;
	case 11:
		Channels[channel].Expression = value;
		break;
	case 64:
		Channels[channel].Sustain = value >= 64;
		break;
	}
}

void sndSynth::Bend(int channel, int value)
{
	Channels[channel].Bend = value - 8192;
}

void sndSynth::Release()
{
	for (int i = 0; i < NumChannels; i++) {
		Channels[i].Sustain = false;
		Channels[i].Bend = 0;
	}
	for (int i = 0; i < MaxVoices; i++)
		Voices[i].Left = 0;
}

void sndSynth::Silence()
{
	memset(Voices, 0, sizeof(Voices));
	memset(Lines, 0, sizeof(Lines));
	LineAt = 0;
}

// Of the envelope, before the end of the note, in decibels.
float sndSynth::GetLevel(const Voice &voice) const
{
	const Articulation &art = voice.Source->Art;
	float time = (float)voice.Age / Rate;

	if (time < art.Attack)
		return ToDecibels(time / art.Attack);
	time -= art.Attack + art.Hold;
	if (time <= 0.0f || art.Sustain == 0.0f)
		return 0.0f;
	return art.Decay > 0.0f ? Max(Floor * time / art.Decay, art.Sustain) : art.Sustain;
}

// What an envelope of the pitch has reached, from 0 to 1.
static float GetPitch(float time, float attack, float decay, float sustain)
{
	if (time < attack)
		return time / attack;
	return decay > 0.0f ? Max(1.0f - (time - attack) / decay, sustain) : sustain;
}

void sndSynth::MixVoice(Voice &voice, float *out, float *send, int count)
{
	const Region &region = *voice.Source;
	const Articulation &art = region.Art;
	const Channel &channel = Channels[voice.Channel];
	float time = (float)voice.Age / Rate;

	float level;
	float pitch = GetPitch(time, art.Attack2, art.Decay2, art.Sustain2);
	if (voice.ReleaseAge < 0 && voice.Left <= 0 && !channel.Sustain) {
		voice.ReleaseAge = 0;
		voice.ReleaseLevel = GetLevel(voice);
		voice.ReleasePitch = pitch;
	}
	if (voice.ReleaseAge >= 0) {
		float since = (float)voice.ReleaseAge / Rate;
		level = art.Release > 0.0f ? voice.ReleaseLevel + Floor * since / art.Release : Floor;
		pitch = art.Release2 > 0.0f ? Max(voice.ReleasePitch - since / art.Release2, 0.0f) : 0.0f;
		voice.ReleaseAge += count;
		if (level <= Floor) {
			voice.Source = 0;
			return;
		}
	}
	else
		level = GetLevel(voice);
	float lfo = time > art.LfoDelay ? sinf((time - art.LfoDelay) * art.LfoRate * (2.0f * 3.1415927f)) : 0.0f;
	level += region.Gain + voice.Velocity + MidiDecibels(channel.Volume) + MidiDecibels(channel.Expression) + lfo * art.LfoGain + Headroom;
	float cents = pitch * art.Pitch2 + lfo * (art.LfoPitch + art.LfoWheelPitch * channel.Wheel / 127.0f) + channel.Bend * (200.0f / 8192.0f);
	double step = (double)region.SampleRate / Rate * Semitones(voice.Note - region.Key + cents * 0.01f);

	step = (int)(step * 4096.0) / 4096.0;
	float gain = FromDecibels(level) / 32768.0f;
	float pan = Clamp(channel.Pan / 127.0f + art.Pan, 0.0f, 1.0f);
	float left = gain * sqrtf(1.0f - pan);
	float right = gain * sqrtf(pan);
	if (voice.LeftGain < 0.0f) {
		voice.LeftGain = left;
		voice.RightGain = right;
	}
	float leftStep = (left - voice.LeftGain) / count;
	float rightStep = (right - voice.RightGain) / count;
	int end = region.LoopLength ? region.LoopStart + region.LoopLength : region.Length;
	for (int i = 0; i < count; i++) {
		int index = (int)voice.Position;
		if (index >= end) {
			if (!region.LoopLength) {
				voice.Source = 0;
				return;
			}
			index = region.LoopStart + (index - region.LoopStart) % region.LoopLength;
			voice.Position = index + (voice.Position - floor(voice.Position));
		}
		int next = index + 1 < end ? index + 1 : region.LoopLength ? region.LoopStart : index;
		float first = region.Samples[index];
		float value = first + (region.Samples[next] - first) * (float)(voice.Position - index);
		voice.LeftGain += leftStep;
		voice.RightGain += rightStep;
		out[i * 2] += value * voice.LeftGain;
		out[i * 2 + 1] += value * voice.RightGain;
		send[i] += value * (voice.LeftGain + voice.RightGain);
		voice.Position += step;
	}
	voice.Age += count;
	voice.Left -= count;
}

void sndSynth::Mix(float *out, int count)
{
	while (count > 0) {
		float send[Step] = {};
		float sound[Step * 2] = {};
		int part = Min(count, (int)Step);
		for (int i = 0; i < MaxVoices; i++) {
			if (Voices[i].Source)
				MixVoice(Voices[i], sound, send, part);
		}
		MixReverb(send, sound, part);
		for (int i = 0; i < part * 2; i++)
			out[i] += sound[i];
		out += part * 2;
		count -= part;
	}
}

// Four delays that feed each other. The reverb of DirectMusic has other echoes, but this loudness and this length.
void sndSynth::MixReverb(const float *send, float *out, int count)
{
	static const int delays[ReverbLines] = { 859, 997, 1129, 1277 };
	float fade[ReverbLines];

	for (int i = 0; i < ReverbLines; i++)
		fade[i] = 0.5f * powf(10.0f, -3.0f * delays[i] / (Rate * ReverbTime));
	for (int i = 0; i < count; i++) {
		float a = Lines[0][(LineAt - delays[0]) & (ReverbLength - 1)];
		float b = Lines[1][(LineAt - delays[1]) & (ReverbLength - 1)];
		float c = Lines[2][(LineAt - delays[2]) & (ReverbLength - 1)];
		float d = Lines[3][(LineAt - delays[3]) & (ReverbLength - 1)];
		float in = send[i] * ReverbLevel + 1e-15f;	// never so small that it gets slow
		Lines[0][LineAt] = in + (a + b + c + d) * fade[0];
		Lines[1][LineAt] = in + (a - b + c - d) * fade[1];
		Lines[2][LineAt] = in + (a + b - c - d) * fade[2];
		Lines[3][LineAt] = in + (a - b - c + d) * fade[3];
		LineAt = (LineAt + 1) & (ReverbLength - 1);
		out[i * 2] = out[i * 2] * DirectLevel + a - c;
		out[i * 2 + 1] = out[i * 2 + 1] * DirectLevel + b - d;
	}
}
