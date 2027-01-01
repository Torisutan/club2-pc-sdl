// The class, its names and the name of the file are ours.
#ifndef DATA_TAGFILE_H
#define DATA_TAGFILE_H

class Stream;

// A file "TSV1" made of blocks. Each has a tag, its size and its data, and a tag of 0 ends the file.
class datTagFile {
public:
	datTagFile();
	~datTagFile();

	Stream *Open(Stream *file);
	Stream *Open(const char *name);
	Stream *Open(const char *dir, const char *name, const char *extension);
	void Close();

	// Skips what is left of the block before. False at the end of the file.
	bool NextTag(unsigned short &tag, int &size);

	Stream *GetFile() { return File; }

private:
	Stream *File;                        // +0x00
	bool Writing;                        // +0x04
	bool CloseAtEnd;                     // +0x05
	int NextOffset;                      // +0x08, where the next tag is
};

#endif
