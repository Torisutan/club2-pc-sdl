// The file name is in the exe, next to an allocation and the name datPager::FindFind (FindFile).
#include "data/pager.h"
#include "core/file.h"
#include "core/output.h"
#include "data/string.h"
#include <stdio.h>
#include <windows.h>


const unsigned int PageSize = 1 << datPager::PageShift;
enum { MaxRequests = 32 };

enum { REQUEST_WAITING = 1, REQUEST_READING, REQUEST_DONE };
enum { READ_DONE, READ_BUSY, READ_FAILED };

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

static int FreeRequests = MaxRequests;
static int CurrentRequest = -1;
static datPagerRequest Requests[MaxRequests];
static HANDLE DiscHandle;
static int BytesScheduled;
static OVERLAPPED Overlapped;
static unsigned int DiscPage;
static bool UsesFiles;

// 0x006164C0
void datPager::Init()
{
	FreeRequests = MaxRequests;
	DWORD drives = GetLogicalDrives();
	char device[] = "\\\\.\\A:\\";
	while (drives) {
		if (GetDriveType(device + 4) == DRIVE_CDROM)
			break;
		drives >>= 1;
		device[4]++;
	}
	device[6] = 0;
	Displayf("First CDROM is drive '%s'", device);
	DiscHandle = CreateFile(device, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED, 0);
	if (DiscHandle == INVALID_HANDLE_VALUE)
		Errorf("Cannot open CDROM drive (Not NT or 2000?).");
	DiscPage = 0;
	CurrentRequest = -1;
	UsesFiles = false;
}

// The Paging method for a plain file.
// 0x00616580
static bool PageStandardFile(const char *name, corePagingInfo *info, int *handle)
{
#line 198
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
	bool (*paging)(const char *name, corePagingInfo *info, int *handle) = methods->Paging;
	if (!paging)
		paging = PageStandardFile;
	corePagingInfo info;
	int handle;
	if (paging && paging(name, &info, &handle)) {
		if (info.CompressedSize == info.Size) {
			pager.FirstPage = info.Offset;
			pager.PageCount = (info.Size + PageSize - 1) / PageSize;
			pager.Handle = (void *)handle;
			pager.Name = info.Name;
			if (handle == -1)
				UsesFiles = true;
			else if (UsesFiles)
				Quitf("Cannot mix CD and local assets with pager!");
			return true;
		}
		Errorf("datPager::FindFind - file '%s' cannot be compressed", name);
	}
	return false;
}

// 0x006166B0
bool FUN_006166b0(void *dest, datPager *pager, int firstPage, int pageCount, const datPagerCallback *callback, int parameter)
{
	if (firstPage + pageCount > pager->PageCount) {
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
	BytesScheduled += pageCount << datPager::PageShift;
	request.Dest = dest;
	request.Callback = callback;
	request.Parameter = parameter;
	FreeRequests--;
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

// 0x00616980
void datPager::Reset()
{
	for (int i = 0; i < MaxRequests; i++) {
		Requests[i].State = REQUEST_DONE;
		Requests[i].Dest = 0;
	}
	FreeRequests = MaxRequests;
}

// Finishes the current read and starts the next. False when there is nothing left to read.
// 0x006169B0
bool datPager::Update()
{
	if (CurrentRequest == -1)
		FindNearest();
	while (CurrentRequest != -1) {
		datPagerRequest &request = Requests[CurrentRequest];
		if (request.State == REQUEST_WAITING) {
			DWORD read;
			datPager *pager = request.Pager;
			if (pager->Handle == INVALID_HANDLE_VALUE) {
				Overlapped.Offset = (request.Pager->FirstPage + request.FirstPage) << PageShift;
				Overlapped.OffsetHigh = 0;
				ReadFile(DiscHandle, request.Dest, request.PageCount << PageShift, &read, &Overlapped);
				request.State = REQUEST_READING;
				return true;
			} else {
				if (pager->FirstPage == 0)
					pager->Handle = CreateFile(pager->Name, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING,
						FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING | FILE_FLAG_OVERLAPPED, 0);
				Overlapped.Offset = (request.Pager->FirstPage + request.FirstPage) << PageShift;
				Overlapped.OffsetHigh = 0;
				ReadFile(request.Pager->Handle, request.Dest, request.PageCount << PageShift, &read, &Overlapped);
				request.State = REQUEST_READING;
				return true;
			}
		} else if (request.State == REQUEST_READING) {
			HANDLE file = request.Pager->Handle == INVALID_HANDLE_VALUE ? DiscHandle : request.Pager->Handle;
			DWORD read = 0;
			int status = GetOverlappedResult(file, &Overlapped, &read, FALSE) ? READ_DONE : READ_BUSY;
			if (status != READ_DONE && GetLastError() != ERROR_IO_PENDING && GetLastError() != ERROR_IO_INCOMPLETE) {
				Errorf("Dammit, GetLastError = %d, retrying", GetLastError());
				request.State = REQUEST_WAITING;
				status = READ_FAILED;
			}
			if (status == READ_DONE) {
				if (request.Pager->FirstPage == 0)
					CloseHandle(request.Pager->Handle);
				if (request.Callback->Function)
					request.Callback->Function(request.Dest, request.Parameter);
				request.State = REQUEST_DONE;
				request.Dest = 0;
				FreeRequests++;
				FindNearest();
			} else if (status == READ_BUSY) {
				return true;
			}
		}
	}
	return false;
}

// 0x00616B70
void datPager::Shutdown()
{
	Reset();
	CloseHandle(DiscHandle);
}
