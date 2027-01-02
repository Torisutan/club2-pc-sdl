#ifndef DATA_PAGER_H
#define DATA_PAGER_H

struct coreFileMethods;
struct SDL_AsyncIO;

// What to call when a read is done. The names in this file are ours, except for datPager and FindFile.
struct datPagerCallback {
	void (*Function)(void *data, int parameter);
};

// A page file, which is read in pages of 2 KB while the game runs, from an archive or a file of its own.
class datPager {
public:
	enum { PageShift = 11 };

	static bool FindFile(const char *name, datPager &pager, const coreFileMethods *methods);

	static bool Update();
	static void CloseFile(SDL_AsyncIO *file);
	static void Cancel(const datPager &pager);	// nothing is written to what it was to read into any more

	int FirstPage;                                       // +0x00, 0 for a file of its own
	unsigned int PageCount;                              // +0x04
	SDL_AsyncIO *Handle;                                        // +0x08
	char *Name;                                          // +0x0C
	int Size;                                            // in bytes; retail has only the pages

private:
	static void FindNearest();
};

// Schedules a read of whole pages. False if that is not possible.
bool SchedulePageIn(void *dest, datPager *pager, int firstPage, int pageCount, const datPagerCallback *callback, int parameter);

#endif
