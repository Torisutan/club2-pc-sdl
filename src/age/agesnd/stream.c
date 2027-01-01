#include "agesnd/stream.h"
#include "agesnd/system.h"
#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "data/pager.h"
#include "zipfile/zipfile.h"


int sndStream::Unknown6D09F0;
int sndStream::Count;
sndStream *sndStream::Streams;

// 0x005D7FE0
sndStream *sndStream::Get(int number)
{
	return &Streams[number];
}

// 0x005D8000
int sndStream::GetCount()
{
	return Count;
}

// 0x005D8010
void sndStream::SetZipFile(const char *name)
{
	sndSystem::Parameters.Int[0] = 1;
	sndSystem::Parameters.Int[1] = 0;
	strcpy(sndSystem::Parameters.Text, name);
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_SET_ZIPFILE, sndSystem::Parameters.Int, sndTextCommandSize(name));
}

// 0x005D8070
bool sndStream::FindFile(const char *name, unsigned int *start, unsigned int *size)
{
	bool found = false;
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = zipFile::GetMethods();
	datPager pager;
	if (datPager::FindFile(name, pager, 0)) {
		*start = pager.FirstPage << datPager::PageShift;
		*size = pager.PageCount << datPager::PageShift;
		found = true;
	}
	CurrentFileMethods = methods;
	return found;
}

// #line gives an allocation its original line number, which the exe holds.
// 0x005D80E0
void sndStream::Init(int count)
{
#line 326
	Streams = NEW sndStream[count];
	Count = count;
	Unknown6D09F0 = 0;
}

// 0x005D8120
void sndStream::Reset()
{
	for (int i = 0; i < Count; i++) {
		Streams[i].Number = i;
		Streams[i].Status = STREAM_STOPPED;
		Streams[i].Position = 0;
	}
}

// 0x005D8170
void sndStream::Quit()
{
	delete[] Streams;
}

// 0x005D8180
void sndStream::Pause()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = 0;
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_PAUSE, sndSystem::Parameters.Int);
}

// 0x005D81B0
void sndStream::Resume()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = 0;
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_RESUME, sndSystem::Parameters.Int);
}

// 0x005D81E0
void sndStream::Stop()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = 0;
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_STOP, sndSystem::Parameters.Int);
}

// 0x005D8210
void sndStream::SetVolume(float volume)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = sndDriverVolume(volume);
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_SET_VOLUME, sndSystem::Parameters.Int);
}

// 0x005D8250
int sndStream::IsPlaying()
{
	return Status == STREAM_PLAYING || Status == STREAM_PLAYING_LOOPED || Status == STREAM_STOPPING || Status == STREAM_PENDING;
}

// 0x005D8270
int sndStream::IsPaused()
{
	return Status == STREAM_PAUSED || Status == STREAM_PAUSED_LOOPED;
}

// 0x005D8290
int sndStream::GetStatus()
{
	return Status;
}

// 0x005D82A0
int sndStream::GetPosition()
{
	return Position;
}

// 0x005D82B0
void sndStream::SetStatus(int status)
{
	Status = status;
}

// 0x005D82C0
void sndStream::StopAll()
{
	for (int i = 0; i < Count; i++)
		Streams[i].Stop();
}

// 0x005D82F0
void sndStream::Play(float volume, int mode, const char *name)
{
	if (IsPlaying() || IsPaused())
		Warningf("sndStream: Stream already playing or paused, this is bad but I'll do it anyway");

	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = sndDriverVolume(volume);
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_SET_VOLUME, sndSystem::Parameters.Int);

	sndSystem::Parameters.Int[1] = mode;
	Position = 0;
	strcpy(sndSystem::Parameters.Text, name);
	sndSystem::AddCommand(STREAM_COMMAND, STREAM_PLAY, sndSystem::Parameters.Int, sndTextCommandSize(name));
	Position = 0;
	Status = STREAM_PENDING;
}
