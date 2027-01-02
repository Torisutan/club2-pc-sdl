// The file name is in the exe, next to an allocation and the name datPager::FindFind (FindFile).
#include "data/pager.h"
#include "core/file.h"
#include "core/output.h"
#include "data/string.h"
#include <stdio.h>
#include <SDL3/SDL.h>


const unsigned int PageSize = 1 << datPager::PageShift;
enum { MaxRequests = 32 };

enum { REQUEST_WAITING = 1, REQUEST_READING, REQUEST_DONE };

// A read that is waiting or under way.
struct datPagerRequest {
	int State;                           // +0x00
	void *Dest;                          // +0x04, 0 when the request is free
	const datPagerCallback *Callback;    // +0x08
	int Parameter;                       // +0x0C
	datPager *Pager;                     // +0x10
	unsigned int FirstPage;              // +0x14
	int PageCount;                       // +0x18
};

static int CurrentRequest = -1;
static datPagerRequest Requests[MaxRequests];
static SDL_AsyncIOQueue *Queue;
static unsigned int DiscPage;

// The Paging method for a plain file.
// 0x00616580
static bool PageStandardFile(const char *name, corePagingInfo *info, void **handle)
{
	info->Name = StringDuplicate(name, __FILE__, __LINE__);
	info->Offset = 0;
	int file = coreRawOpenFile(name, true);
	if (file >= 0) {
		info->CompressedSize = info->Size = coreRawSeekFile(file, 0, SEEK_END);
		coreRawCloseFile(file);
		*handle = 0;
		return true;
	}
	return false;
}

// 0x006165F0
bool datPager::FindFile(const char *name, datPager &pager, const coreFileMethods *methods)
{
	if (*name == '/' || *name == '\\')
		name++;
	if (!methods)
		methods = CurrentFileMethods;
	bool (*paging)(const char *name, corePagingInfo *info, void **handle) = methods->Paging;
	if (!paging)
		paging = PageStandardFile;
	corePagingInfo info;
	void *handle;
	if (paging && paging(name, &info, &handle)) {
		if (info.CompressedSize == info.Size) {
			pager.FirstPage = info.Offset;
			pager.PageCount = (info.Size + PageSize - 1) / PageSize;
			pager.Handle = (SDL_AsyncIO *)handle;
			pager.Name = info.Name;
			pager.Size = info.Size;
			return true;
		}
		Errorf("datPager::FindFind - file '%s' cannot be compressed", name);
	}
	return false;
}

// 0x006166B0
bool SchedulePageIn(void *dest, datPager *pager, int firstPage, int pageCount, const datPagerCallback *callback, int parameter)
{
	if ((unsigned int)(firstPage + pageCount) > pager->PageCount) {
		Warningf("Attempt to read past end of page file ignored.");
		return false;
	}
	int i;
	for (i = 0; i < MaxRequests; i++)
		if (!Requests[i].Dest)
			break;
	if (i == MaxRequests) {
		Errorf("Too many pageins scheduled, expect screwage...");
		return false;
	}
	datPagerRequest &request = Requests[i];
	request.State = REQUEST_WAITING;
	request.Pager = pager;
	request.FirstPage = firstPage;
	request.PageCount = pageCount;
	request.Dest = dest;
	request.Callback = callback;
	request.Parameter = parameter;
	return true;
}

// Picks the waiting request that is nearest to the last position on the disc.
// 0x006167C0
void datPager::FindNearest()
{
	unsigned int shortest = 0xFFFFFFFF;
	int nearest = -1;
	for (int i = 0; i < MaxRequests; i++) {
		if (Requests[i].State == REQUEST_WAITING) {
			unsigned int page = Requests[i].Pager->FirstPage + Requests[i].FirstPage;
			if (page <= DiscPage && DiscPage - page < shortest) {
				shortest = DiscPage - page;
				nearest = i;
			} else if (DiscPage < page && page - DiscPage < shortest) {
				shortest = page - DiscPage;
				nearest = i;
			}
		}
	}
	CurrentRequest = nearest;
}

// The file may be closed while it is read.
void datPager::CloseFile(SDL_AsyncIO *file)
{
	if (file) {
		if (!Queue)
			Queue = SDL_CreateAsyncIOQueue();
		SDL_CloseAsyncIO(file, false, Queue, 0);
	}
}

void datPager::Cancel(const datPager &pager)
{
	for (int i = 0; i < MaxRequests; i++) {
		datPagerRequest &request = Requests[i];
		if (!request.Dest || request.Pager != &pager)
			continue;
		if (request.State == REQUEST_READING) {
			SDL_AsyncIOOutcome outcome;
			while (!SDL_WaitAsyncIOResult(Queue, &outcome, -1) || outcome.type != SDL_ASYNCIO_TASK_READ)
				;	// a file was closed
			if (pager.FirstPage == 0)
				CloseFile(pager.Handle);
		}
		request.State = REQUEST_DONE;
		request.Dest = 0;
		if (CurrentRequest == i)
			CurrentRequest = -1;
	}
}

// Finishes the current read and starts the next. False when there is nothing left to read.
// 0x006169B0
bool datPager::Update()
{
	if (!Queue)
		Queue = SDL_CreateAsyncIOQueue();
	if (CurrentRequest == -1)
		FindNearest();
	while (CurrentRequest != -1) {
		datPagerRequest &request = Requests[CurrentRequest];
		datPager *pager = request.Pager;
		if (request.State == REQUEST_WAITING) {
			if (pager->FirstPage == 0)
				pager->Handle = SDL_AsyncIOFromFile(coreDiskName(pager->Name), "r");
			// Not past the end of the file: SDL takes a short read for a failure.
			Sint64 offset = (Sint64)(pager->FirstPage + request.FirstPage) << PageShift;
			Sint64 size = pager->Handle ? SDL_min(SDL_GetAsyncIOSize(pager->Handle) - offset, request.PageCount << PageShift) : 0;
			if (size > 0 && SDL_ReadAsyncIO(pager->Handle, request.Dest, offset, size, Queue, 0)) {
				request.State = REQUEST_READING;
			} else {
				Errorf("Cannot read '%s', retrying: %s", pager->Name, SDL_GetError());
				if (pager->FirstPage == 0)
					CloseFile(pager->Handle);
			}
			return true;
		} else if (request.State == REQUEST_READING) {
			SDL_AsyncIOOutcome outcome;
			do {
				if (!SDL_GetAsyncIOResult(Queue, &outcome))
					return true;
			} while (outcome.type != SDL_ASYNCIO_TASK_READ);	// a file was closed
			if (pager->FirstPage == 0)
				CloseFile(pager->Handle);
			if (outcome.result != SDL_ASYNCIO_COMPLETE) {
				Errorf("Cannot read '%s', retrying", pager->Name);
				request.State = REQUEST_WAITING;
				return true;
			}
			if (request.Callback->Function)
				request.Callback->Function(request.Dest, request.Parameter);
			request.State = REQUEST_DONE;
			request.Dest = 0;
			FindNearest();
		}
	}
	return false;
}
