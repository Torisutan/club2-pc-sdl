#ifndef DATA_PAGER_H
#define DATA_PAGER_H

struct coreFileMethods;

// What to call when a read is done. The names in this file are ours, except for datPager and FindFile.
struct datPagerCallback {
	void (*Function)(void *data, int parameter);
};

// A page file, which is read in pages of 2 KB while the game runs, from the disc or from a file on the hard disk.
class datPager {
public:
	enum { PageShift = 11 };

	static bool FindFile(const char *name, datPager &pager, const coreFileMethods *methods);

	static void Init();
	static void Reset();
	static void Shutdown();
	static bool Update();

	int FirstPage;                                       // +0x00, 0 for a file of its own
	unsigned int PageCount;                              // +0x04
	void *Handle;                                        // +0x08, -1 for the disc
	char *Name;                                          // +0x0C

private:
	static void FindNearest();
};

// Schedules a read of whole pages. False if that is not possible.
bool FUN_006166b0(void *dest, datPager *pager, int firstPage, int pageCount, const datPagerCallback *callback, int parameter);

#endif
