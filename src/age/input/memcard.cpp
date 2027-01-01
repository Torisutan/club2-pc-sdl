// Names: see memcard.h.
#include "memcard.h"


// What the card functions of the PC return.
enum { NO_CARD = -99 };

// The operation that runs, 0 for none. Each has a range of numbers for its steps.
static int State;
static int Result;

// The parameters of the operation. Nothing in this file sets them.
static int Unknown0085FB10;
static int Unknown0085FB18;
static int Unknown0085FB1C;
static char FileName[64];
static int Unknown0085FB64;
static int File;
static int Unknown0085FB80;
static bool Unknown0085FB84;

// 0x00604130
static void FUN_00604130()
{
	State = 0;
	Result = 1;
}

// 0x00604150
static void FUN_00604150()
{
	State = 0;
	Result = 0;
}

// The next functions stand for calls to the card. LINK merged those that are the same.
// 0x00604160
bool FUN_00604160(const char *name, int *result)
{
	*result = NO_CARD;
	Unknown0085FB10 = 0;
	return true;
}

// 0x00604160
bool FUN_00604160(int file, int *result)
{
	*result = NO_CARD;
	Unknown0085FB10 = 0;
	return true;
}

// 0x00604180
bool FUN_00604180(const char *name, int, int *result)
{
	*result = NO_CARD;
	Unknown0085FB10 = 0;
	return true;
}

// 0x006041A0
bool FUN_006041a0(int file, int, int, int *result)
{
	*result = NO_CARD;
	Unknown0085FB10 = 0;
	return true;
}

// 0x006041C0
static void FUN_006041c0()
{
	if (State == 120) {
		int result;
		if (FUN_00604160(FileName, &result)) {
			State = 0;
			Result = result == 1;
		}
	}
}

// 0x00604200
static void FUN_00604200()
{
	if (State == 150) {
		if (FUN_00604180(FileName, Unknown0085FB84, &Result))
			State = 0;
	}
}

// 0x00604240
static void FUN_00604240()
{
	if (State == 160) {
		if (FUN_00604160(FileName, &Result))
			State = 0;
	}
}

// 0x00604270
static void FUN_00604270()
{
	if (State == 180) {
		if (FUN_006041a0(File, Unknown0085FB18, Unknown0085FB1C, &Result))
			State = 0;
	}
}

// 0x006042B0
static void FUN_006042b0()
{
	if (State == 170) {
		if (FUN_006041a0(File, Unknown0085FB18, Unknown0085FB1C, &Result))
			State = 0;
	}
}

// 0x006042F0
static void FUN_006042f0()
{
	if (State == 190) {
		if (FUN_006041a0(File, Unknown0085FB64, Unknown0085FB80, &Result))
			State = 0;
	}
}

// 0x00604330
static void FUN_00604330()
{
	if (State == 200) {
		if (FUN_00604160(File, &Result))
			State = 0;
	}
}

// 0x00604360
bool FUN_00604360(int *result)
{
	int oldState = State;

	// The empty branches are operations that do nothing on the PC.
	if (State >= 10 && State < 14) {
	} else if (State >= 20 && State < 24) {
		FUN_00604150();
	} else if (State >= 30 && State < 32) {
	} else if (State >= 40 && State < 45) {
	} else if (State >= 50 && State < 55) {
	} else if (State >= 60 && State < 65) {
	} else if (State >= 70 && State < 72) {
	} else if (State >= 80 && State < 82) {
		FUN_00604130();
	} else if (State >= 140 && State < 142) {
		FUN_00604130();
	} else if (State >= 110 && State < 112) {
	} else if (State >= 100 && State < 106) {
		FUN_00604150();
	} else if (State >= 130 && State < 133) {
		FUN_00604150();
	} else if (State >= 120 && State < 122) {
		FUN_006041c0();
	} else if (State >= 150 && State < 151) {
		FUN_00604200();
	} else if (State >= 160 && State < 161) {
		FUN_00604240();
	} else if (State >= 200 && State < 201) {
		FUN_00604330();
	} else if (State >= 170 && State < 171) {
		FUN_006042b0();
	} else if (State >= 180 && State < 181) {
		FUN_00604270();
	} else if (State >= 190 && State < 191) {
		FUN_006042f0();
	}

	if (State == 0) {
		if (oldState)
			*result = Result;
		return true;
	}
	return false;
}
