// The streams of the driver for the PC: an .mp3 file through Miles, or a file of our own through a DirectSound buffer. Nothing in
// the game makes that buffer any more. The class name and the names of Update and IsDSBufferStopped are in the exe; the file name
// and the other names are ours. ReadNext (0x005DB0F0) is in docs/wip/stream_miles.cpp.
#ifndef AGESND_STREAM_MILES_H
#define AGESND_STREAM_MILES_H

#include "agesnd/agesnd.h"
#include "agesnd/miles.h"
#include "data/pager.h"

struct IDirectSoundBuffer;

// What is read from the disc and not yet played.
class milesRingBuffer {
public:
	enum { BufferSize = 0x30000, NoEnd = 0x7fffffff };

	milesRingBuffer() { Count = 0; ReadOffset = 0; WriteOffset = 0; EndOffset = NoEnd; }

	void SetEnd();
	bool IsAtEnd();
	int GetEnd(int size, bool wrapped);
	int Read(char *data, int size, int *end);
	bool Write(const char *data, int size, bool end);

	int GetFree() const { return BufferSize - Count; }
	int GetCount() const { return Count; }
	void Reset() { WriteOffset = 0; ReadOffset = 0; Count = 0; EndOffset = NoEnd; }

private:
	char Buffer[BufferSize];             // +0x00000
	int Count;                           // +0x30000
	int ReadOffset;                      // +0x30004
	int WriteOffset;                     // +0x30008
	int EndOffset;                       // +0x3000C, where the last part of the file ends
};

class milesStream {
public:
	milesStream();

	static void Init(HDIGDRIVER driver);
	static void Quit();
	static milesStream *Get(int number);
	static void SetMasterVolume(float left, float right);
	static int HandleCommand(unsigned short command, int *parameters);
	static void UpdateAll();
	static void OnRead(void *data, int stream);

	int GetStatus() const { return Status; }

private:
	enum { ReadSize = 0x18000, HeaderSize = 0x800, StepCount = 89 };

	// How far the decoder is with one channel.
	struct DecoderState {
		short Sample;                    // +0x00
		char Step;                       // +0x02
	};

	// The start of a file. The members without a name are not used.
	struct FileHeader {
		int Magic;                       // +0x00, 'STSM'
		int Format;                      // +0x04
		int Unknown08;                   // +0x08
		unsigned int Rate;               // +0x0C
		int Unknown10;                   // +0x10
		int ChannelCount;                // +0x14
		int Size;                        // +0x18
		int Unknown1C;                   // +0x1C
		int Looped;                      // +0x20
		int LoopStart;                   // +0x24
		DecoderState LoopState[2];       // +0x28
	};

	static void InitDecoder();
	static int SetZipFile(const char *name);
	static void RemoveZipFile();

	void Play(int status, const char *name);
	void Stop();
	void Pause();
	void Resume();
	void SetVolume(int volume);
	void SetPan(int pan);
	void Update();
	void Start();
	void ReadNext(bool first);
	void FinishRead(void *data);
	bool IsDSBufferStopped();
	void ClearHalf(int half);
	void CopyHalf(int half, char *data);
	void DecodeHalf(int half, int stereo, char *data, int end);
	void FillHalf(int half, int end);

	HSTREAM Stream;                      // +0x00000, of an .mp3 file
	datPager Pager;                      // +0x00004
	char Data[ReadSize];                 // +0x00014, what goes into the sound buffer next
	char ReadBuffer[HeaderSize + ReadSize];	// +0x18014, the first read brings the header
	int Size;                            // +0x30814
	int EndCount;                        // +0x30818
	int Offset;                          // +0x3081C, in the file
	int Unknown30820;                    // +0x30820
	int Half;                            // +0x30824, of the sound buffer, that is filled next
	int ReadCount;                       // +0x30828
	int ReadSkip;                        // +0x3082C
	bool HeaderPending;                  // +0x30830
	bool ReadDone;                       // +0x30831
	bool LastRead;                       // +0x30832
	bool InMemory;                       // +0x30833, the whole file fits in the sound buffer
	int Status;                          // +0x30834, an AudioStatus
	int Format;                          // +0x30838
	int ChunkSize;                       // +0x3083C, of the data for one half
	int HalfSize;                        // +0x30840
	int Volume;                          // +0x30844
	int Pan;                             // +0x30848
	int LoopStart;                       // +0x3084C
	DecoderState State[2];               // +0x30850
	DecoderState LoopState[2];           // +0x30858
	IDirectSoundBuffer *Buffer;          // +0x30860
	milesRingBuffer Ring;                // +0x30864

	static HDIGDRIVER Driver;
	static unsigned short Steps[StepCount * 8][2];	// the difference and the next row, times eight
	static milesStream Streams[MAX_STREAMS];
	static bool SecondHalfFilled;
	static bool FirstHalfFilled;
	static float LeftVolume;
	static float RightVolume;
};

#endif
