// Names: Stream in OpenMM2, code/midtown2/stream/stream.h (GPL-3.0), and the Midtown Madness 2 linker map (stream.obj).
// OpenMemory, GetName, HighestStream and memFile are our names.
#include "data/stream.h"
#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>


int memReadFile(int handle, void *data, int size);
int memCloseFile(int handle);
int memSizeFile(int handle);

// For a stream over a block of memory. All of it is in the buffer from the start, so there is never more to read.
coreFileMethods memFile = { 0, 0, memReadFile, 0, 0, memCloseFile, 0, memSizeFile, 0, 0 };

// What Open and Create use without a table of functions.
coreFileMethods *CurrentFileMethods = &coreFileStandard;	// 0x00679810
coreFileMethods *CreateFileMethods = &coreFileStandard;

bool (*Stream::OpenCallback)(const char *name, bool readOnly);	// 0x00860AD8
int Stream::HighestStream = -1;
Stream Stream::Streams[MaxStreams];
char Stream::Buffers[MaxStreams][StreamBufferSize];

// Lists the files that are still open when the program ends.
class CoreFileDumper {
public:
	~CoreFileDumper() { Stream::DumpOpenFiles(); }
};

CoreFileDumper __CoreFileDumper;

// 0x00617AC0
void Stream::SetOpenCallback(bool (*callback)(const char *name, bool readOnly))
{
	OpenCallback = callback;
}

// 0x00617AD0
void Stream::DumpOpenFiles()
{
	for (int i = 0; i < MaxStreams; i++)
		if (Streams[i].Methods)
			Displayf("%d. HANDLE=%x", i, Streams[i].Handle);
}

// 0x00617B10
int Stream::Tell()
{
	return CurrentFileOffset + CurrentBufferOffset;
}

// 0x00617B20
int Stream::Flush()
{
	int result = 0;
	if (CurrentBufferSize)
		result = CurrentBufferSize != CurrentBufferOffset && Methods->Seek ? Methods->Seek(Handle, CurrentFileOffset + CurrentBufferOffset, SEEK_SET) : 0;
	else if (CurrentBufferOffset && Methods->Write)
		result = Methods->Write(Handle, Buffer, CurrentBufferOffset);
	CurrentFileOffset += CurrentBufferOffset;
	CurrentBufferOffset = CurrentBufferSize = 0;
	if (Methods->Flush)
		result = Methods->Flush(Handle);
	return result;
}

// 0x004AF3A0
int memReadFile(int handle, void *data, int size)
{
	return 0;
}

// The handle of a memory stream is the address of the stream. The lowest bit says that the stream owns the memory.
// 0x00617BA0
int memCloseFile(int handle)
{
	if (handle & 1)
		delete ((Stream *)(handle & ~1))->Buffer;
	((Stream *)(handle & ~1))->Buffer = 0;
	return 0;
}

// 0x00617BD0
int memSizeFile(int handle)
{
	return ((Stream *)(handle & ~1))->BufferSize;
}

// 0x00617BE0
Stream *Stream::AllocStream(const char *name, int handle, const coreFileMethods *methods)
{
	for (int i = 0; i < MaxStreams; i++) {
		if (!Streams[i].Methods) {
			Streams[i].Handle = handle;
			Streams[i].Methods = methods;
			Streams[i].CurrentFileOffset = 0;
			Streams[i].CurrentBufferOffset = 0;
			Streams[i].CurrentBufferSize = 0;
			Streams[i].BufferSize = StreamBufferSize;
			Streams[i].Buffer = Buffers[i];
			if (i > HighestStream)
				HighestStream = i;
			return &Streams[i];
		}
	}
	DumpOpenFiles();
	Errorf("Out of file handles.");
	return 0;
}

// 0x00617C70
Stream *Stream::Open(const char *name, bool readOnly)
{
	const coreFileMethods *methods = readOnly ? CurrentFileMethods : CreateFileMethods;
	int handle = methods->Open(name, readOnly);
	if (handle < 0)
		return 0;
	if (OpenCallback && !OpenCallback(name, readOnly)) {
		methods->Close(handle);
		return 0;
	}
	return AllocStream(name, handle, methods);
}

// 0x00617CD0
Stream *Stream::Create(const char *name)
{
	int handle = CreateFileMethods->Create(name);
	if (handle >= 0)
		return AllocStream(name, handle, CreateFileMethods);
	return 0;
}

// 0x00617D00
Stream *Stream::Open(const char *name, const coreFileMethods *methods, bool readOnly)
{
	int handle = methods->Open(name, readOnly);
	if (handle < 0)
		return 0;
	if (OpenCallback && !OpenCallback(name, readOnly)) {
		methods->Close(handle);
		return 0;
	}
	return AllocStream(name, handle, methods);
}


// 0x00617D50
int Stream::Read(void *data, int size)
{
	int total = 0;
	if (!CurrentBufferSize && CurrentBufferOffset && Flush() < 0)
		return -1;
	int copied = 0;
	if (size > CurrentBufferSize - CurrentBufferOffset) {
		if (CurrentBufferSize != CurrentBufferOffset) {
			memcpy(data, Buffer + CurrentBufferOffset, CurrentBufferSize - CurrentBufferOffset);
			data = (char *)data + (CurrentBufferSize - CurrentBufferOffset);
			size -= CurrentBufferSize - CurrentBufferOffset;
			copied = CurrentBufferSize - CurrentBufferOffset;
			total = CurrentBufferSize - CurrentBufferOffset;
			CurrentBufferOffset = CurrentBufferSize;
		}
		CurrentFileOffset += CurrentBufferOffset;
		if (size >= BufferSize) {
			int count = Methods->Read(Handle, data, size);
			CurrentBufferOffset = CurrentBufferSize = 0;
			if (count < 0)
				return -1;
			CurrentFileOffset += count;
			return copied + count;
		}
		CurrentBufferSize = Methods->Read(Handle, Buffer, BufferSize);
		CurrentBufferOffset = 0;
		if (CurrentBufferSize < 0) {
			CurrentBufferSize = CurrentBufferOffset = 0;
			return -1;
		}
	}
	if (size > CurrentBufferSize - CurrentBufferOffset)
		size = CurrentBufferSize - CurrentBufferOffset;
	if (size)
		memcpy(data, Buffer + CurrentBufferOffset, size);
	CurrentBufferOffset += size;
	return total + size;
}

// 0x00617E70
int Stream::Write(const void *data, int size)
{
	int total = size;
	if (CurrentBufferSize && Flush() < 0)
		return -1;
	if (size >= BufferSize) {
		if (Flush() < 0)
			return -1;
		int count = Methods->Write(Handle, data, size);
		if (count < 0)
			return -1;
		CurrentFileOffset += count;
		return count;
	}
	if (size >= BufferSize - CurrentBufferOffset) {
		memcpy(Buffer + CurrentBufferOffset, data, BufferSize - CurrentBufferOffset);
		data = (const char *)data + (BufferSize - CurrentBufferOffset);
		size -= BufferSize - CurrentBufferOffset;
		CurrentBufferOffset = BufferSize;
		if (Flush() < 0)
			return -1;
	}
	memcpy(Buffer + CurrentBufferOffset, data, size);
	CurrentBufferOffset += size;
	return total;
}

// 0x00617F50
int Stream::GetCh()
{
	unsigned char ch;
	return Read(&ch, 1) == 1 ? ch : -1;
}

// 0x00617F70
int Stream::PutCh(unsigned char ch)
{
	return Write(&ch, 1) == 1 ? ch : -1;
}

// 0x00617F90
int Stream::Seek(int offset)
{
	if (!Methods->Seek)
		return CurrentBufferOffset = offset;
	if (Flush() < 0)
		return -1;
	CurrentFileOffset = offset;
	return Methods->Seek(Handle, offset, SEEK_SET);
}

// 0x00617FE0
int Stream::Close()
{
	if (!CurrentBufferSize && CurrentBufferOffset)
		Flush();
	Methods->Close(Handle);
	Handle = -1;
	Methods = 0;
	return 0;
}

// 0x00618020
int Stream::Size()
{
	if (Methods->Size)
		return Methods->Size(Handle);
	if (Flush() < 0)
		return -1;
	int position = Methods->Seek(Handle, 0, SEEK_CUR);
	int size = Methods->Seek(Handle, 0, SEEK_END);
	Methods->Seek(Handle, position, SEEK_SET);
	return size;
}

// 0x00618080
void fprintf(Stream *stream, const char *format, ...)
{
	char buffer[1024];
	va_list args;
	va_start(args, format);
	int length = vsprintf(buffer, format, args);
	stream->Write(buffer, length < 0 ? 0 : length);
	va_end(args);
}

// 0x006180D0
Stream *Stream::OpenMemory(const char *name, void *data, int size, bool ownsData)
{
	Stream *stream = AllocStream(name, 0, &memFile);
	stream->Handle = (int)stream | (ownsData ? 1 : 0);
	stream->Buffer = (char *)data;
	stream->BufferSize = size;
	stream->CurrentBufferSize = size;
	return stream;
}

// 0x00618100
int fgets(char *buffer, int size, Stream *stream)
{
	int length = 0;
	size--;
	while (size > 0) {
		int ch = stream->FastGetCh();
		if (ch == -1)
			break;
		*buffer++ = (char)ch;
		size--;
		length++;
		if (ch == '\n')
			break;
	}
	*buffer = 0;
	return length;
}

// Reads the whole file into memory.
// 0x00618160
Stream *Stream::PreLoad(Stream *stream)
{
	if (!stream)
		return 0;
	int size = stream->Size();
	char *data = NEW char[size];
	stream->Read(data, size);
	char name[128];
	strcpy(name, "PreLoaded ");
	strcat(name, stream->GetName());
	stream->Close();
	return OpenMemory(name, data, size, true);
}
