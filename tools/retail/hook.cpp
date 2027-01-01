// The test harness (src/age/data/regress.h) in the retail program: a DLL that the copy made by tools/retail.py imports. Before anything of the
// program runs, the functions that ask datRegress in our source get replacements here. The engine's names stand for their retail addresses.
#include "data/regress.h"
#define private public
#include "data/timer.h"
#include "gfx/dx9pipe.h"
#include "gfx/pipeline.h"
#include "gfx/simple.h"
#include "input/input.h"
#include "input/keyboard.h"
#include "input/winpriv.h"
#include "mcgame/regress.h"
#include <windows.h>
#include <stdio.h>


static char Args[512];

static void Fail(const char *what)
{
	fprintf(stderr, "hook: %s\n", what);
	_exit(2);
}

static void Write(void *at, const void *data, int size)
{
	DWORD old;
	if (!VirtualProtect(at, size, PAGE_EXECUTE_READWRITE, &old))
		Fail("cannot write to the program");
	memcpy(at, data, size);
	VirtualProtect(at, size, old, &old);
}

// The function at an address becomes a jump to ours.
static void Replace(unsigned int address, void *function)
{
	unsigned char jump[5] = { 0xE9 };
	*(int *)(jump + 1) = (int)function - (int)(address + 5);
	Write((void *)address, jump, sizeof(jump));
}

static void ReplaceImport(const char *dll, const char *name, void *function)
{
	char *base = (char *)GetModuleHandle(0);
	IMAGE_NT_HEADERS *header = (IMAGE_NT_HEADERS *)(base + ((IMAGE_DOS_HEADER *)base)->e_lfanew);
	IMAGE_IMPORT_DESCRIPTOR *import = (IMAGE_IMPORT_DESCRIPTOR *)(base + header->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
	void *real = (void *)GetProcAddress(GetModuleHandle(dll), name);
	for (; import->Name; import++) {
		for (void **entry = (void **)(base + import->FirstThunk); *entry; entry++) {
			if (*entry == real) {
				Write(entry, &function, sizeof(function));
				return;
			}
		}
	}
	Fail(name);
}

// Tells when the precision of the x87 changes: 0x007F is single, 0x027F double. The clock is asked all over a frame.
static void CheckPrecision(const char *where)
{
	static unsigned short last;
	unsigned short control;
	__asm fnstcw control
	if (control != last)
		fprintf(stderr, "hook: x87 control word %04X in frame %u, %s\n", control, datRegress::GetFrame(), where);
	last = control;
}

static unsigned int GetTicks()
{
	CheckPrecision("clock");
	return datRegress::GetTicks();
}

static void Sleep_(int milliseconds) { datRegress::Sleep(milliseconds); }

static BOOL WINAPI QueryFrequency(LARGE_INTEGER *value)
{
	value->QuadPart = datRegress::TicksPerMillisecond * 1000;
	return TRUE;
}

static BOOL WINAPI QueryCounter(LARGE_INTEGER *value)
{
	value->QuadPart = datRegress::GetTicks();
	return TRUE;
}

static void UpdateKeyboard()
{
	ioKeyboard::m_Active ^= 1;
	datRegress::GetKeys(ioKeyboard::m_Keys[ioKeyboard::m_Active]);
}

static void UpdateMouse() {}

static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_ACTIVATEAPP)
		gfxPipeline::Flags &= ~gfxPipeline::FLAG_INACTIVE;
	return DefWindowProc(window, message, wParam, lParam);
}

static BOOL WINAPI Show(HWND window, int)
{
	return SetWindowPos(window, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static HWND WINAPI Focus(HWND) { return 0; }

static int WINAPI Message(HWND, LPCSTR text, LPCSTR title, UINT)
{
	fprintf(stderr, "%s%s\n", title, text);
	return IDOK;
}

static int WINAPI Bind(SOCKET socket, const sockaddr *address, int size)
{
	static int (WINAPI *real)(SOCKET, const sockaddr *, int);
	if (!real)
		*(FARPROC *)&real = GetProcAddress(GetModuleHandle("wsock32.dll"), "bind");
	sockaddr_in local = *(const sockaddr_in *)address;
	local.sin_addr.s_addr = 0x0100007F;                  // 127.0.0.1
	return real(socket, (const sockaddr *)&local, size);
}

static HRESULT (WINAPI *RealPresent)(IDirect3DDevice9 *, const RECT *, const RECT *, HWND, const RGNDATA *);

// The same as SaveFrame in gfx/dx9pipe.c.
static HRESULT WINAPI Present(IDirect3DDevice9 *device, const RECT *source, const RECT *target, HWND window, const RGNDATA *region)
{
	IDirect3DSurface9 *back, *copy;
	D3DSURFACE_DESC desc;
	D3DLOCKED_RECT locked;
	if (datRegress::IsShotFrame() && SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back))) {
		back->GetDesc(&desc);
		if (SUCCEEDED(device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &copy, 0))) {
			if (SUCCEEDED(device->GetRenderTargetData(back, copy)) && SUCCEEDED(copy->LockRect(&locked, 0, D3DLOCK_READONLY))) {
				datRegress::SaveShot(desc.Width, desc.Height, locked.pBits, locked.Pitch);
				copy->UnlockRect();
			}
			copy->Release();
		}
		back->Release();
	}
	return RealPresent(device, source, target, window, region);
}

// mcGame::Execute asks at the end of each frame.
static bool WantsToQuit()
{
	CheckPrecision("end of the frame");
	RegressEndFrame();
	if (!RealPresent) {
		void **present = *(void ***)lpD3DDevice + 17;
		void *ours = Present;
		*(void **)&RealPresent = *present;
		Write(present, &ours, sizeof(ours));
	}
	if (gfxPipeline::Flags & gfxPipeline::FLAG_QUIT) {
		gfxPipeline::Flags &= ~gfxPipeline::FLAG_QUIT;
		return gfxQuitCallback();
	}
	return false;
}

// Main gives the address of its arguments to mcConfig::SetArgs.
static void ReplaceArgs()
{
	for (unsigned char *at = (unsigned char *)0x00401190; at < (unsigned char *)0x00401200; at++) {
		const char *text = *(const char **)(at + 1);
		if (*at == 0x68 && text > (const char *)0x0062D000 && text < (const char *)0x0067B000 && strncmp(text, "mc.exe -path", 12) == 0) {
			sprintf(Args, "%s %s", text, datRegress::GetArgs());
			const char *ours = Args;
			Write(at + 1, &ours, sizeof(ours));
			return;
		}
	}
	Fail("the arguments of Main");
}

// Our versions of some functions, linked by tools/swap.py: two counts, pairs of addresses (retail's, ours), the code.
static void LoadSwaps(const char *name)
{
	FILE *file = fopen(name, "rb");
	unsigned int counts[2], pair[2];
	if (!file || fread(counts, sizeof(counts), 1, file) != 1)
		Fail(name);
	for (unsigned int i = 0; i < counts[0]; i++) {
		fread(pair, sizeof(pair), 1, file);
		Replace(pair[0], (void *)pair[1]);
	}
	void *code = VirtualAlloc((void *)0x60000000, counts[1], MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
	if (!code || fread(code, counts[1], 1, file) != 1)
		Fail("cannot place the code");
	fclose(file);
}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if (reason != DLL_PROCESS_ATTACH)
		return TRUE;
	if (!datRegress::IsActive())
		Fail("MC2_REGRESS_OUT is not set");
	ReplaceArgs();
	if (getenv("MC2_REGRESS_SWAP"))
		LoadSwaps(getenv("MC2_REGRESS_SWAP"));
	Replace(0x00611C60, GetTicks);                       // Timer::QuickTicks
	Replace(0x00611C80, Sleep_);                         // Timer::Sleep
	Replace(0x00618780, datRegress::GetMilliseconds);    // coreGetTime
	Replace(0x00603A10, UpdateKeyboard);                 // ioKeyboard::Update
	Replace(0x00603A90, datRegress::GetPresses);         // ioKeyboard::GetBufferedInput
	Replace(0x006046D0, UpdateMouse);                    // ioMouse::Update
	Replace(0x00605860, WindowProc);                     // InputWindowProc
	Replace(0x005ED250, WantsToQuit);                    // gfxWantsToQuit
	ioInput::bUseJoystick = false;
	ReplaceImport("kernel32.dll", "QueryPerformanceFrequency", QueryFrequency);
	ReplaceImport("kernel32.dll", "QueryPerformanceCounter", QueryCounter);
	ReplaceImport("user32.dll", "ShowWindow", Show);
	ReplaceImport("user32.dll", "SetFocus", Focus);
	ReplaceImport("user32.dll", "MessageBoxA", Message);
	ReplaceImport("wsock32.dll", "bind", Bind);
	return TRUE;
}
