#include <SDL3/SDL_timer.h>
#include <SDL3/SDL_video.h>
#include "data/regress.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


const unsigned int FNV_START = 0x811C9DC5;

int datRegress::State;
unsigned int datRegress::Frame;
unsigned int datRegress::NumFrames = 3600;
unsigned long long datRegress::Time;
unsigned int datRegress::Hash = FNV_START;
unsigned int datRegress::PartHash;
datRegress::Line datRegress::Lines[MaxLines];
int datRegress::NumLines;
unsigned int datRegress::Shots[MaxShots];
int datRegress::NumShots;

static FILE *Out;
static FILE *Clock;
static bool Turns;
static char Parts[4096];                                 // of the line, after the hash
static int PartsLength;

static const struct {
	const char *Name;
	unsigned char Code;                                  // as in input/keyboard.h
} Keys[] = {
	{ "ESC", 0x01 }, { "TAB", 0x0F }, { "ENTER", 0x1C }, { "LCTRL", 0x1D }, { "LSHIFT", 0x2A }, { "LALT", 0x38 }, { "SPACE", 0x39 },
	{ "UP", 0xC8 }, { "LEFT", 0xCB }, { "RIGHT", 0xCD }, { "DOWN", 0xD0 }, { "A", 0x1E }, { "C", 0x2E }, { "S", 0x1F }, { "X", 0x2D }, { "Z", 0x2C }
};

static unsigned int AddHash(unsigned int hash, const void *data, int size)
{
	const unsigned char *bytes = (const unsigned char *)data;
	for (int i = 0; i < size; i++)
		hash = (hash ^ bytes[i]) * 16777619;
	return hash;
}

static void Fail(const char *what, const char *detail)
{
	fprintf(stderr, "regress: %s: %s\n", what, detail);
	_Exit(2);
}

void datRegress::LoadScript(const char *name)
{
	FILE *file = fopen(name, "r");
	if (!file)
		Fail("cannot open", name);
	char text[256];
	while (fgets(text, sizeof(text), file)) {
		char *comment = strchr(text, '#');
		if (comment)
			*comment = 0;
		char keys[200];
		if (NumLines == MaxLines)
			Fail("too many lines", name);
		Line &line = Lines[NumLines];
		int count = sscanf(text, "%u %u %199s", &line.First, &line.Last, keys);
		if (count <= 0)
			continue;
		if (count != 3)
			Fail("not understood", text);
		for (char *key = strtok(keys, ","); key; key = strtok(0, ",")) {
			int i = 0;
			while (i < (int)(sizeof(::Keys) / sizeof(::Keys[0])) && strcmp(key, ::Keys[i].Name) != 0)
				i++;
			if (i == sizeof(::Keys) / sizeof(::Keys[0]) || line.NumKeys == sizeof(line.Keys))
				Fail("not a key, or too many", key);
			line.Keys[line.NumKeys++] = ::Keys[i].Code;
		}
		NumLines++;
	}
	fclose(file);
}

void datRegress::WaitForTurn()
{
	if (!Turns)
		return;
	printf("regress: turn %llu\n", Time);
	fflush(stdout);
	char text[8];
	if (!fgets(text, sizeof(text), stdin))
		Fail("no turn", "stdin has ended");
}

void datRegress::NotePacket(const void *data, int size)
{
	static FILE *file;
	if (!Turns || (!file && !(file = fopen("packets.txt", "w"))))
		return;
	fprintf(file, "%u ", Frame);
	for (int i = 0; i < size; i++)
		fprintf(file, "%02x", ((const unsigned char *)data)[i]);
	fprintf(file, "\n");
	fflush(file);
}

// The first call comes from a static object: the timers start before Main.
void datRegress::Init()
{
	State = -1;
	const char *name = getenv("MC2_REGRESS_OUT");
	if (!name)
		return;
	State = 1;
	setvbuf(stderr, 0, _IONBF, 0);                       // _exit does not write what a buffer holds
	Out = fopen(name, "w");
	if (!Out)
		Fail("cannot write", name);
	if ((name = getenv("MC2_REGRESS_FRAMES")) != 0)
		NumFrames = atoi(name);
	if ((name = getenv("MC2_REGRESS_INPUT")) != 0)
		LoadScript(name);
	if ((name = getenv("MC2_REGRESS_CLOCK")) != 0 && (Clock = fopen(name, "w")) == 0)
		Fail("cannot write", name);
	const char *shots = getenv("MC2_REGRESS_SHOTS");
	while (shots && NumShots < MaxShots) {
		Shots[NumShots++] = atoi(shots);
		shots = strchr(shots, ',');
		if (shots)
			shots++;
	}
	Turns = getenv("MC2_REGRESS_TURNS") != 0;
	WaitForTurn();
}

bool datRegress::IsActive()
{
	if (State == 0)
		Init();
	return State > 0;
}

unsigned long long datRegress::GetTicks()
{
	return Time;
}

unsigned int datRegress::GetMilliseconds()
{
	return 100000 + (unsigned int)(Time / TicksPerMillisecond);
}

void datRegress::Sleep(int milliseconds)
{
	Time += (unsigned long long)milliseconds * TicksPerMillisecond;
	WaitForTurn();
}

void datRegress::GetKeys(unsigned char *keys)
{
	memset(keys, 0, 256);
	for (int i = 0; i < NumLines; i++) {
		if (Frame >= Lines[i].First && Frame <= Lines[i].Last) {
			for (int j = 0; j < Lines[i].NumKeys; j++)
				keys[Lines[i].Keys[j]] = 0x80;
		}
	}
}

int datRegress::GetPresses(char *codes, int size)
{
	static unsigned int next;
	int length = 0;
	if (Frame < next)
		return 0;
	next = Frame + 1;
	for (int i = 0; i < NumLines; i++) {
		for (int j = 0; Lines[i].First == Frame && j < Lines[i].NumKeys; j++) {
			if (length < size)
				codes[length++] = Lines[i].Keys[j];
		}
	}
	return length;
}

const char *datRegress::GetArgs()
{
	const char *args = getenv("MC2_REGRESS_ARGS");
	return args ? args : "";
}

bool datRegress::IsShotFrame()
{
	for (int i = 0; i < NumShots; i++)
		if (Shots[i] == Frame)
			return true;
	return false;
}

void datRegress::SaveShot(int width, int height, const void *pixels, int pitch)
{
	char name[32];
	sprintf(name, "%u.bmp", Frame);
	FILE *file = fopen(name, "wb");
	if (!file)
		Fail("cannot write", name);
	unsigned int size = width * height * 4;
	unsigned int header[13] = { 54 + size, 0, 54, 40, (unsigned int)width, (unsigned int)-height, 32 << 16 | 1, 0, size };
	fwrite("BM", 2, 1, file);
	fwrite(header, sizeof(header), 1, file);
	for (int y = 0; y < height; y++)
		fwrite((const char *)pixels + y * pitch, width * 4, 1, file);
	fclose(file);
}

void datRegress::Begin(const char *name)
{
	PartHash = FNV_START;
	Note("%s=", name);
}

void datRegress::Add(const void *data, int size)
{
	PartHash = AddHash(PartHash, data, size);
}

void datRegress::End()
{
	PartsLength--;                                       // the space behind the name
	Note("%08x", PartHash);
	Hash = AddHash(Hash, &PartHash, sizeof(PartHash));
}

void datRegress::Note(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	int length = _vsnprintf(Parts + PartsLength, sizeof(Parts) - PartsLength - 1, format, args);
	va_end(args);
	if (length < 0)
		Fail("line too long", format);
	PartsLength += length;
	Parts[PartsLength++] = ' ';
}

void datRegress::EndFrame()
{
	if (PartsLength)
		PartsLength--;
	fprintf(Out, "%u %08x %.*s\n", Frame, Hash, PartsLength, Parts);
	fflush(Out);
	PartsLength = 0;
	Hash = FNV_START;
	Frame++;
	Time += TicksPerFrame;
	if (Clock) {
		static Uint64 next;
		Uint64 now = SDL_GetTicksNS();
		if (now < next)
			SDL_DelayPrecise(next - now);
		next = SDL_max(now, next) + SDL_NS_PER_SECOND / 60;
		fprintf(Clock, "%u %u\n", Frame, (unsigned int)SDL_GetTicks());
	}
	if (Frame >= NumFrames) {
		fclose(Out);
		if (Clock)
			fclose(Clock);
		fflush(stdout);
		SDL_GL_DestroyContext(SDL_GL_GetCurrentContext());	// else the driver waits seconds for its thread
		_Exit(0);
	}
	WaitForTurn();
}
