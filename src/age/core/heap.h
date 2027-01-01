// Starts and stops the engine: the arguments, the graphics and the heap of the game. heap.c is a file name in the exe,
// the names of the functions are ours.
#ifndef CORE_HEAP_H
#define CORE_HEAP_H

// heapSize is in megabytes. The heap becomes the current one.
void InitHeap(const char *path, int heapSize, bool setRes, bool hierarchical, bool addExtension);
void InitArchives(const char *archive);
void ShutdownArchives();
void ShutdownHeap();

#endif
