#ifndef DATA_STREAM_H
#define DATA_STREAM_H

// The first four bytes of many files.
#define MAKE_MAGIC(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)

struct coreFileMethods;

// Member names: Stream in OpenMM2, code/midtown2/stream/stream.h (GPL-3.0). The inline functions have our names.
class Stream {
public:
	static Stream *Open(const char *name, bool readOnly);
	static Stream *Open(const char *name, const coreFileMethods *methods, bool readOnly);
	static Stream *Create(const char *name);
	static Stream *OpenMemory(const char *name, void *data, int size, bool ownsData);	// our name
	static Stream *PreLoad(Stream *stream);
	static void DumpOpenFiles();
	static void SetOpenCallback(bool (*callback)(const char *name, bool readOnly));	// our name
	int Read(void *data, int size);
	int Write(const void *data, int size);
	int GetCh();
	int PutCh(unsigned char ch);
	int ReadByte(void *data, int count) { return Read(data, count); }
	int ReadShort(void *data, int count) { return Read(data, count << 1) >> 1; }
	int ReadInt(void *data, int count) { return Read(data, count << 2) >> 2; }
	int ReadFloat(void *data, int count) { return Read(data, count << 2) >> 2; }
	int WriteShort(const void *data, int count) { return Write(data, count << 1) >> 1; }
	int WriteInt(const void *data, int count) { return Write(data, count << 2) >> 2; }
	int FastGetCh() { return CurrentBufferOffset < CurrentBufferSize ? (unsigned char)Buffer[CurrentBufferOffset++] : GetCh(); }
	int FastPutCh(char ch)
	{
		if (!CurrentBufferSize && CurrentBufferOffset < BufferSize)
			return Buffer[CurrentBufferOffset++] = ch;
		return PutCh(ch);
	}
	int Seek(int offset);
	int Tell();
	int Flush();
	int Close();
	int Size();
	const char *GetName() { return "unavailable"; }	// our name

	static bool (*OpenCallback)(const char *name, bool readOnly);	// our name

private:
	enum { MaxStreams = 12, StreamBufferSize = 4096 };

	friend int memCloseFile(int handle);
	friend int memSizeFile(int handle);
	static Stream *AllocStream(const char *name, int handle, const coreFileMethods *methods);

	static Stream Streams[MaxStreams];
	static char Buffers[MaxStreams][StreamBufferSize];
	static int HighestStream;         // our name

	const coreFileMethods *Methods;      // +0x00
	int Handle;                          // +0x04
	char *Buffer;                        // +0x08
	int CurrentFileOffset;               // +0x0C
	int CurrentBufferOffset;             // +0x10
	int CurrentBufferSize;               // +0x14, bytes read ahead, 0 when writing
	int BufferSize;                      // +0x18
};

[[gnu::format(printf, 2, 3)]] void fprintf(Stream *stream, const char *format, ...);
int fgets(char *buffer, int size, Stream *stream);

#endif
