// The class name is in the messages of the exe. The file name and all other names are ours.
#ifndef DATA_SHIPLIST_H
#define DATA_SHIPLIST_H

// A text file with the name of every file that the game opened, in sections (":NAME"). It says what goes on the disc and in what order.
class datShiplist {
public:
	static void Init(const char *name, char *heap, int heapSize);
	static void SetSection(const char *name);

	static int Disabled;   // nothing is recorded while this is not 0

private:
	struct Entry {
		Entry *Next;
		char Name[1];      // as long as needed
	};

	static void Write();
	static void AddEntry(const char *name);
	static void AddFile(const char *name);
	static bool FileOpened(const char *name, bool readOnly);
	static void Load();

	static Entry *Section;
	static char FileName[128];
	static bool (*PreviousCallback)(const char *name, bool readOnly);
	static int HeapSize;
	static char *Heap;
	static int FolderLength;
	static char *HeapTop;
};

#endif
