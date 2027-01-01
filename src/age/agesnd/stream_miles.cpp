#include "agesnd/stream_miles.h"
#include "agesnd/system_miles.h"
#include "core/output.h"

#include <prerelease/dsound.h>
#include <string.h>


enum { MONO_ADPCM = 0x696a, STEREO_ADPCM = 0x696b };	// the values of Format that need decoding

float milesStream::LeftVolume = 1.0f;
float milesStream::RightVolume = 1.0f;

HDIGDRIVER milesStream::Driver;
unsigned short milesStream::Steps[StepCount * 8][2];
milesStream milesStream::Streams[MAX_STREAMS];
bool milesStream::SecondHalfFilled;
bool milesStream::FirstHalfFilled;

static datPagerCallback ReadCallback = { milesStream::OnRead };

// The tables of IMA ADPCM.
static int StepSizes[] = {
	7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143,
	157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552,
	1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487,
	12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767
};
static const char StepChanges[] = { -1, -1, -1, -1, 2, 4, 6, 8 };

// 0x005DA810
milesStream::milesStream()
{
	Buffer = 0;
	Stream = 0;
}

// 0x005DA840
milesStream *milesStream::Get(int number)
{
	return &Streams[number];
}

// 0x005DA850
void milesStream::FinishRead(void *data)
{
	ReadDone = true;
}

// 0x005DA860
void milesStream::InitDecoder()
{
	unsigned short *step = Steps[0];

	for (int i = 0; i < StepCount; i++) {
		int size = StepSizes[i];
		for (int j = 0; j < 8; j++) {
			int difference = size >> 3;
			if (j & 4)
				difference += size;
			if (j & 2)
				difference += size >> 1;
			if (j & 1)
				difference += size >> 2;
			*step++ = difference;
			int next = i + StepChanges[j];
			if (next < 0)
				next = 0;
			else if (next > StepCount - 1)
				next = StepCount - 1;
			*step++ = next << 3;
		}
	}
}

// 0x005DAA40
void milesStream::DecodeHalf(int half, int stereo, char *data, int end)
{
	void *first;
	void *second;
	DWORD firstSize;
	DWORD secondSize;
	int blockCount = ChunkSize * 2 / 256 << stereo;
	int byte = 0;
	const char *loopData = 0;

	if (half == 1)
		Buffer->Lock(HalfSize, HalfSize, &first, &firstSize, &second, &secondSize, 0);
	else if (half == 0)
		Buffer->Lock(0, HalfSize, &first, &firstSize, &second, &secondSize, 0);
	else
		Buffer->Lock(0, 0, &first, &firstSize, &second, &secondSize, DSBLOCK_ENTIREBUFFER);
	const char *in;
	if (data == 0) {
		in = Data;
		if (end != milesRingBuffer::NoEnd)
			loopData = Data + end;
	}
	else
		in = data;
	short *out = (short *)first;
	for (; blockCount; blockCount--) {
		int step;
		int sample;
		if (in == loopData) {
			State[0] = LoopState[0];
			State[1] = LoopState[1];
		}
		if (stereo && (blockCount & 1)) {
			step = State[1].Step << 3;
			sample = State[1].Sample;
			out -= 255;
		}
		else {
			step = State[0].Step << 3;
			sample = State[0].Sample;
		}
		int low = 0;
		for (int i = 0; i < 256 >> stereo; i++) {
			int code;
			if (low)
				code = byte & 15;
			else {
				byte = *in++;
				code = (byte >> 4) & 15;
			}
			low = !low;
			step += code & 7;
			int difference = Steps[step][0];
			step = Steps[step][1];
			if (code & 8)
				sample -= difference;
			else
				sample += difference;
			if (sample > 32767)
				sample = 32767;
			else if (sample < -32768)
				sample = -32768;
			*out++ = sample;
			if (stereo)
				out++;
		}
		step >>= 3;
		if (stereo & blockCount & 1) {
			State[1].Sample = sample;
			State[1].Step = step;
			out--;
		}
		else {
			State[0].Sample = sample;
			State[0].Step = step;
		}
	}
	Buffer->Unlock(first, firstSize, second, secondSize);
}

// 0x005DAC80
void milesStream::CopyHalf(int half, char *data)
{
	void *first;
	void *second;
	DWORD firstSize;
	DWORD secondSize;

	if (half == 1)
		Buffer->Lock(HalfSize, HalfSize, &first, &firstSize, &second, &secondSize, 0);
	else if (half == 0)
		Buffer->Lock(0, HalfSize, &first, &firstSize, &second, &secondSize, 0);
	else
		Buffer->Lock(0, 0, &first, &firstSize, &second, &secondSize, DSBLOCK_ENTIREBUFFER);
	if (data == 0)
		memcpy(first, Data, HalfSize);
	else
		memcpy(first, data, firstSize);
	Buffer->Unlock(first, firstSize, second, secondSize);
}

// 0x005DAD60
void milesStream::ClearHalf(int half)
{
	void *first;
	void *second;
	DWORD firstSize;
	DWORD secondSize;

	if (half)
		Buffer->Lock(HalfSize, HalfSize, &first, &firstSize, &second, &secondSize, 0);
	else
		Buffer->Lock(0, HalfSize, &first, &firstSize, &second, &secondSize, 0);
	memset(first, 0, HalfSize);
	Buffer->Unlock(first, firstSize, second, secondSize);
}

// 0x005DAE00
bool milesStream::IsDSBufferStopped()
{
	bool stopped = false;
	DWORD status;

	if (Buffer) {
		if (Buffer->GetStatus(&status) >= 0)
			stopped = !(status & DSBSTATUS_PLAYING);
		else
			Errorf("milesStream::IsDSBufferStopped() - Unable to query DS Buffer status!\n");
	}
	return stopped;
}

// 0x005DAE40
void milesStream::SetVolume(int volume)
{
	Volume = volume;
	if (Buffer || Stream) {
		float level = (volume + 5000) * 0.0002f;
		if (Stream)
			AIL_set_stream_volume_pan(Stream, level, 0.5f);
		if (Buffer)
			Buffer->SetVolume(milesDecibels(level * ((LeftVolume + RightVolume) * 0.5f)));
	}
}

// 0x005DAEF0
void milesStream::SetPan(int pan)
{
	Pan = pan - 64;
	if (Buffer) {
		float side = fabsf(Pan * 10000 / 64 * 0.0001f);
		int level;
		if (1.0 - side > 0.00001)
			level = (int)((float)log10(1.0f - side) * 2000.0f);
		else
			level = -10000;
		if (Pan > 0)
			level = -level;
		Buffer->SetPan(level);
	}
}

// 0x005DAF80
void milesStream::Stop()
{
	if (Stream) {
		AIL_close_stream(Stream);
		Stream = 0;
	}
	if (Buffer) {
		DWORD status;
		Buffer->Stop();
		do {
			Buffer->GetStatus(&status);
		} while (status & DSBSTATUS_PLAYING);
		Buffer->Release();
		Buffer = 0;
	}
	Status = STREAM_STOPPED;
}

// 0x005DAFF0
void milesStream::Pause()
{
	if ((Status == STREAM_PLAYING || Status == STREAM_PLAYING_LOOPED) && (Stream || Buffer)) {
		Status = Status == STREAM_PLAYING ? STREAM_PAUSED : STREAM_PAUSED_LOOPED;
		if (Stream)
			AIL_pause_stream(Stream, 1);
		if (Buffer)
			Buffer->Stop();
	}
}

// 0x005DB050
void milesStream::Resume()
{
	if ((Status == STREAM_PAUSED || Status == STREAM_PAUSED_LOOPED) && (Stream || Buffer)) {
		Status = Status == STREAM_PAUSED ? STREAM_PLAYING : STREAM_PLAYING_LOOPED;
		if (Stream)
			AIL_pause_stream(Stream, 0);
		if (Buffer) {
			if (InMemory)
				Buffer->Play(0, 0, Status == STREAM_PLAYING_LOOPED ? DSBPLAY_LOOPING : 0);
			else
				Buffer->Play(0, 0, DSBPLAY_LOOPING);
		}
	}
}

// 0x005DB0D0
int milesStream::SetZipFile(const char *name)
{
	return milesSystem::SetZipFile(name);
}

// 0x005DB0E0
void milesStream::RemoveZipFile()
{
	milesSystem::RemoveZipFile();
}


// 0x005DB0F0
void milesStream::ReadNext(bool first)
{
	int offset = Offset;
	int page = (offset >> datPager::PageShift) + (first ? 0 : 1);
	int pageCount = first ? sizeof(ReadBuffer) >> datPager::PageShift : ChunkSize >> datPager::PageShift;

	if (LastRead && Status == STREAM_PLAYING_LOOPED)
		ReadSkip = offset - (offset & ~(HeaderSize - 1));
	else
		ReadSkip = 0;
	if (page + pageCount >= Pager.PageCount) {
		if (!FUN_006166b0(ReadBuffer, &Pager, page, Pager.PageCount - page, &ReadCallback, (int)this))
			Errorf("AgeSnd: Stream: datPager error!\n");
		ReadCount = Size - Offset;
		LastRead = true;
	}
	else {
		if (!FUN_006166b0(ReadBuffer, &Pager, page, pageCount, &ReadCallback, (int)this))
			Errorf("AgeSnd: Stream: datPager error!\n");
		ReadCount = pageCount << datPager::PageShift;
		LastRead = false;
	}
	ReadCount -= ReadSkip;
	Offset += ReadCount;
	if (first)
		Offset -= HeaderSize;
	if (Offset == Size)
		Offset = LoopStart;
}

// 0x005DB230
void milesRingBuffer::SetEnd()
{
	if (EndOffset == NoEnd)
		EndOffset = WriteOffset;
}

// 0x005DB250
bool milesRingBuffer::IsAtEnd()
{
	return EndOffset == ReadOffset;
}

// How far it is to the end in the data that is about to be read, or NoEnd.
// 0x005DB270
int milesRingBuffer::GetEnd(int size, bool wrapped)
{
	int end = NoEnd;

	if (!wrapped) {
		if (EndOffset != NoEnd && EndOffset >= ReadOffset && EndOffset < ReadOffset + size)
			end = EndOffset - ReadOffset;
	}
	else if (EndOffset != NoEnd) {
		if (EndOffset >= ReadOffset)
			end = EndOffset - ReadOffset;
		else if (EndOffset < ReadOffset + size - BufferSize)
			end = EndOffset - ReadOffset + BufferSize;
	}
	if (end != NoEnd)
		EndOffset = NoEnd;
	return end;
}

// 0x005DB2F0
void milesStream::Init(HDIGDRIVER driver)
{
	Driver = driver;
	InitDecoder();
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Status = STREAM_STOPPED;
	LeftVolume = 1.0f;
	RightVolume = 1.0f;
}

// 0x005DB340
void milesStream::Quit()
{
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Stop();
}

// 0x005DB360
void milesStream::OnRead(void *data, int stream)
{
	((milesStream *)stream)->FinishRead(data);
}

// 0x005DB370
void milesStream::SetMasterVolume(float left, float right)
{
	LeftVolume = left;
	RightVolume = right;
	for (int i = 0; i < MAX_STREAMS; i++)
		Get(i)->SetVolume(Get(i)->Volume);
}

// 0x005DB3B0
void milesStream::Play(int status, const char *name)
{
	char path[1024] = "";

	if (Status != STREAM_STOPPED) {
		Errorf("Stream already playing!");
		return;
	}
	Buffer = 0;
	Ring.Reset();
	State[0].Step = 0;
	State[0].Sample = 0;
	State[1].Step = 0;
	State[1].Sample = 0;
	strncpy(path, name, sizeof(path) - 1);
	path[sizeof(path) - 1] = 0;
	for (char *c = path; *c; c++) {
		if (*c == '/')
			*c = '\\';
	}
	char *extension = strrchr(path, '.');
	if (extension && stricmp(extension, ".mp3") == 0) {
		Stream = AIL_open_stream(Driver, path, 0);
		if (Stream) {
			AIL_start_stream(Stream);
			SetVolume(Volume);
			Status = status;
		}
	}
}

// 0x005DB4E0
void milesStream::FillHalf(int half, int end)
{
	DWORD status;

	Buffer->GetStatus(&status);
	if (half == 0) {
		if (!(status & DSBSTATUS_PLAYING))
			FirstHalfFilled = true;
	}
	else if (half == 1) {
		if (!(status & DSBSTATUS_PLAYING))
			SecondHalfFilled = true;
	}
	if (Format == MONO_ADPCM || Format == STEREO_ADPCM)
		DecodeHalf(half, Format - MONO_ADPCM, 0, end);
	else
		CopyHalf(half, 0);
	if (!(status & DSBSTATUS_PLAYING) && FirstHalfFilled && SecondHalfFilled) {
		Buffer->Play(0, 0, DSBPLAY_LOOPING);
		FirstHalfFilled = false;
		SecondHalfFilled = false;
	}
}

// 0x005DB5A0
int milesRingBuffer::Read(char *data, int size, int *end)
{
	if (Count < size)
		size = Count;
	if (ReadOffset < WriteOffset) {
		memcpy(data, Buffer + ReadOffset, size);
		if (end)
			*end = GetEnd(size, false);
		ReadOffset += size;
	}
	else {
		int rest = BufferSize - ReadOffset;
		if (size <= rest) {
			memcpy(data, Buffer + ReadOffset, size);
			if (end)
				*end = GetEnd(size, false);
		}
		else {
			memcpy(data, Buffer + ReadOffset, rest);
			memcpy(data + rest, Buffer, size - rest);
			if (end)
				*end = GetEnd(size, true);
		}
		ReadOffset = (ReadOffset + size) % BufferSize;
	}
	Count -= size;
	return size;
}

// 0x005DB690
bool milesRingBuffer::Write(const char *data, int size, bool end)
{
	if (BufferSize - Count < size)
		return false;
	if (WriteOffset < ReadOffset) {
		memcpy(Buffer + WriteOffset, data, size);
		WriteOffset += size;
	}
	else {
		int rest = BufferSize - WriteOffset;
		if (size <= rest)
			memcpy(Buffer + WriteOffset, data, size);
		else {
			memcpy(Buffer + WriteOffset, data, rest);
			memcpy(Buffer, data + rest, size - rest);
		}
		WriteOffset = (WriteOffset + size) % BufferSize;
	}
	if (end)
		SetEnd();
	Count += size;
	return true;
}

// 0x005DB750
int milesStream::HandleCommand(unsigned short command, int *parameters)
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
	case STREAM_SET_PAN:
		Get(parameters[0])->SetPan(parameters[1]);
		return 1;
	case STREAM_SET_ZIPFILE:
		SetZipFile((char *)&parameters[2]);
		return 1;
	case STREAM_UNMOUNT_ZIP:
		RemoveZipFile();
		return 1;
	default:
		Warningf("AgeSnd: Stream: Not a stream command StreamNum = %d, command = %d\n", parameters[0], command);
		return -1;
	}
}

// 0x005DB8A0
void milesStream::Start()
{
	if (Status == STREAM_STOPPED) {
		HeaderPending = false;
		return;
	}
	const FileHeader *header = (FileHeader *)ReadBuffer;
	if (header->Magic != 'AMTS') {
		Errorf("Bad magic number. Not a Rockstar, San Diego stream file?\n");
		return;
	}
	if (header->Rate != 24000 && header->Rate != 48000) {
		Errorf("Currently, only 24kHz and 48kHz streams are supported -- not %d Hz :)", header->Rate);
		return;
	}
	Size = header->Size;
	Unknown30820 = header->Unknown1C;
	Format = header->Format;
	LoopState[0] = header->LoopState[0];
	LoopState[1] = header->LoopState[1];
	if (header->Looped)
		LoopStart = header->LoopStart;
	else
		LoopStart = 0;

	WAVEFORMATEX format;
	format.nAvgBytesPerSec = header->Rate * header->ChannelCount * 2;
	format.nChannels = header->ChannelCount;
	format.nSamplesPerSec = header->Rate;
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nBlockAlign = header->ChannelCount * 2;
	format.wBitsPerSample = 16;
	format.cbSize = 0;

	// What made the buffer from this is gone.
	DSBUFFERDESC description;
	memset(&description, 0, sizeof(description));
	description.dwSize = sizeof(description);
	description.lpwfxFormat = &format;

	HalfSize = (ReadSize >> (2 - format.nChannels)) / (48000 / format.nSamplesPerSec);
	if (Size <= ReadSize)
		InMemory = true;
	else
		InMemory = false;
	SetVolume(Volume);
	if (InMemory) {
		if (Format == MONO_ADPCM || Format == STEREO_ADPCM) {
			ChunkSize = Size;
			DecodeHalf(2, Format - MONO_ADPCM, ReadBuffer + HeaderSize, milesRingBuffer::NoEnd);
		}
		else
			CopyHalf(2, ReadBuffer + HeaderSize);
		Buffer->Play(0, 0, Status == STREAM_PLAYING_LOOPED ? DSBPLAY_LOOPING : 0);
		return;
	}
	if (Format == MONO_ADPCM || Format == STEREO_ADPCM) {
		ChunkSize = HalfSize / 4;
		State[0].Step = 0;
		State[0].Sample = 0;
		State[1].Step = 0;
		State[1].Sample = 0;
	}
	else
		ChunkSize = HalfSize;
	ReadCount = 0;
	ReadSkip = 0;
	Half = 0;
	LastRead = false;
	Ring.Write(ReadBuffer + HeaderSize, ReadSize, false);
	for (int i = 0; i < 2; i++) {
		if (Ring.GetCount() >= ChunkSize) {
			Ring.Read(Data, ChunkSize, 0);
			FillHalf(Half, milesRingBuffer::NoEnd);
			Half = !Half;
		}
	}
	ReadNext(false);
	EndCount = 0;
	SetVolume(Volume);
	SetPan(Pan + 64);
}

// 0x005DBB70
void milesStream::Update()
{
	if (Stream && (Status == STREAM_PLAYING || Status == STREAM_PLAYING_LOOPED)) {
		int status = AIL_stream_status(Stream);
		if (status != SMP_PLAYINGBUTRELEASED && status != SMP_PLAYING)
			Stop();
	}
	datPager::Update();
	if (HeaderPending && ReadDone) {
		ReadDone = false;
		Start();
		HeaderPending = false;
	}
	if (!Buffer)
		return;
	if (InMemory) {
		if (Status == STREAM_STOPPED || (Status != STREAM_PAUSED && Status != STREAM_PAUSED_LOOPED && IsDSBufferStopped())) {
			Buffer->Release();
			Buffer = 0;
			Status = STREAM_STOPPED;
		}
		return;
	}

	DWORD position;
	Buffer->GetCurrentPosition(&position, 0);
	if (((int)position < HalfSize && Half) || ((int)position >= HalfSize && !Half)) {
		if (Status == STREAM_STOPPING) {
			ClearHalf(Half);
			EndCount++;
			if (EndCount == 2)
				Stop();
			Half = !Half;
			return;
		}
		int end;
		int count = Ring.Read(Data, ChunkSize, &end);
		if (count) {
			if ((end != milesRingBuffer::NoEnd || Ring.IsAtEnd()) && Status != STREAM_PLAYING_LOOPED) {
				if (Ring.IsAtEnd())
					end = count;
				memset(Data + end, 0, sizeof(Data) - end);
				Status = STREAM_STOPPING;
			}
			FillHalf(Half, end);
			Half = !Half;
		}
		else
			Warningf("milesStream::Update() - not enough data in ring buffer, about to choke!\n");
	}
	if (ReadDone && Ring.GetFree() >= ChunkSize) {
		ReadDone = false;
		if (!Ring.Write(ReadBuffer + ReadSkip, ReadCount, LastRead))
			Errorf("Not enough room in ring buffer for %d bytes!\n", ReadCount);
		if (!LastRead || Status == STREAM_PLAYING_LOOPED)
			ReadNext(false);
	}
}

// 0x005DBDF0
void milesStream::UpdateAll()
{
	for (int i = 0; i < MAX_STREAMS; i++)
		Streams[i].Update();
}
