// The file is memory.obj of the Midtown Madness 2 linker map, which has only variables there. The names are ours.
#ifndef DATA_MEMORY_H
#define DATA_MEMORY_H

// alignment is a power of 2. The start of the real block is stored in front of the result.
void *AllocateAligned(int size, int alignment, const char *file, int line);
void FreeAligned(void *block);

// Functions of the heap. The first two take a line's title and a bucket, or -1 for all of them.
extern void (*datDisplayUsed)(const char *title);
extern int (*datGetUsed)(int bucket);

// Hooks for a heap that can tell which blocks were allocated since the last mark.
extern void (*datMarkAllocations)();
extern void (*datReportLeaks)();

// Fills new memory with FillPattern, or gives each byte the low byte of its own address.
void FillMemory(void *block, int size);

extern void *(*AllocateHook)(int size, int alignment);
extern void (*FreeHook)(void *block);
extern bool FillAllocations;
extern unsigned int FillPattern;
extern bool FillWithAddress;

#endif
