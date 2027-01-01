#ifndef DATA_MEMSTREAM_H
#define DATA_MEMSTREAM_H

#include "data/stream.h"

// The memory that a datMemStream reads or writes. Our names.
struct datMemFile {
	char *Data;                          // +0x00
	int Capacity;                        // +0x04
	int Size;                            // +0x08, written so far
};

// A stream over a block of memory. Names: Midtown Madness 2 linker map (memstream.obj).
class datMemStream : public Stream {
public:
	int Read(void *data, int size);
	int Write(const void *data, int size);
	int GetCh();
	int PutCh(unsigned char ch);
	int Close();
	int Size();
	int Capacity();                                      // our name

	// Our names.
	void Open(datMemFile *file) { File = file; Current = file->Data; }
	void Clear() { if (File) File->Size = 0; }

private:
	datMemFile *File;                    // +0x1C
	char *Current;                       // +0x20
};

#endif
