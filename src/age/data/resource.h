#ifndef DATA_RESOURCE_H
#define DATA_RESOURCE_H

#define MAKE_MAGIC(a, b, c, d) ((a) | (b) << 8 | (c) << 16 | (d) << 24)

struct coreFileMethods;
class Stream;
class datPager;

// Only the name datResourceHeader and its method Translate are known, from a message in the exe. Every other name here is ours.

// One resource of a loaded file. Its class has a constructor that takes this and turns the offsets it holds into pointers.
struct datResource {
	datResource(char *data, char *base, int size) { Data = data; Base = base; Size = size; Unknown0C = 0; }

	// Turns an offset inside the resource into a pointer.
	template <class T> void Place(T *&pointer) const { if (pointer) pointer = (T *)(Base + (int)pointer); }
	// The same for a reference to a resource, of this file or another. Not a template: the constructors that use it stand at their place
	// in the exe, and the compiler puts functions that use a template for the first time at the end.
	void *Translate(int reference, int magic) const;
	char *GetBase() const { return Base; }

	char *Data;                                          // +0x00
	char *Base;                                          // +0x04, what the offsets inside the resource count from
	int Size;                                            // +0x08
	int Unknown0C;                                       // +0x0C
};

// What to do with a resource of one type once it is in memory. Each class that can be a resource registers one of these.
struct datResourceType {
	datResourceType(int magic, void (*place)(datResource &resource))
	{
		Magic = magic;
		Place = place;
		Unknown08 = 0;
		Next = First;
		First = this;
	}

	int Magic;                                           // +0x00
	void (*Place)(datResource &resource);                // +0x04
	int Unknown08;                                       // +0x08
	datResourceType *Next;                               // +0x0C

	static datResourceType *First;

	static datResourceType *Find(int magic)
	{
		for (datResourceType *type = First; type; type = type->Next)
			if (magic == type->Magic)
				return type;
		return 0;
	}
};

// The start of a resource file (.rsc). A reference to a resource is its number, counted from 1, plus the slot of its file in the upper bits.
class datResourceHeader {
public:
	enum { Slots = 4, NumberMask = 0x3FFF };

	bool IsLoaded() const { return Magic == MAKE_MAGIC('r', 's', 'c', 0); }
	void FUN_00614b00(int slot);
	void *Translate(int number, int magic);
	void *FUN_00614c50(int offset, int magic, char *base);
	int FUN_00614cf0(const void *resource);

	static datResourceHeader *Loaded[Slots];
	static datResourceHeader *GetLoaded(int reference) { return Loaded[reference >> 14]; }	// our name

private:
	friend class datResourceLoader;

	struct Entry {
		int Offset;
		int Magic;
	};

	int Magic;                                           // +0x00
	int Count;                                           // +0x04
	Entry Entries[1];                                    // +0x08, Count and one more that marks the end
};

inline void *datResource::Translate(int reference, int magic) const
{
	if (reference > 0xFFFF)
		return datResourceHeader::Loaded[0]->FUN_00614c50(reference, magic, GetBase());
	return datResourceHeader::GetLoaded(reference)->Translate(reference & datResourceHeader::NumberMask, magic);
}

// The names of the resources in a resource file (.rnt), sorted.
class datResourceNames {
public:
	void FUN_00614d90();
	void FUN_00614dc0(datResourceHeader *header);
	int FUN_00614e80(const char *name, int magic);
	const char *FUN_00614f60(const void *resource, int *magic);

	static datResourceNames *FUN_00614d20(datResourceHeader *header, Stream *stream);

	struct Entry {
		const char *Name;
		int Magic;
		int Number;
	};

	static datResourceNames *First;

private:
	friend void *FUN_00614ef0(const char *name, int magic);
	friend const char *FUN_00615130(const void *resource, int *magic);

	int Unknown00;                                       // +0x00
	int Count;                                           // +0x04
	datResourceHeader *Header;                           // +0x08
	datResourceNames *Next;                              // +0x0C
	int Unknown10[2];                                    // +0x10
	Entry Entries[1];                                    // +0x18
};

// Loads resource files. The game has one, made in mcresource.cpp.
class datResourceLoader {
public:
	void *FUN_00614ad0(int size);
	void FUN_00614af0(void *block);
	datResourceHeader *FUN_00614fc0(const char *name, int slot);
	datResourceHeader *FUN_00615040(datPager *pager, int slot, datResourceHeader *header);
};

// The resource of this name and type, if a resource file holds one.
void *FUN_00614ef0(const char *name, int magic);

// The name and type of a resource, if a resource file holds it.
const char *FUN_00615130(const void *resource, int *magic);

datResourceNames *FUN_006150a0(const char *name, datResourceHeader *header);
datResourceNames *FUN_006150e0(const char *name, datResourceHeader *header, const coreFileMethods *methods);

#endif
