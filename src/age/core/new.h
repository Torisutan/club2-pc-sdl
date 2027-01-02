#ifndef CORE_NEW_H
#define CORE_NEW_H

void *operator new(unsigned int size, const char *file, int line);
void *operator new[](unsigned int size, const char *file, int line);
void operator delete(void *block) noexcept;
void operator delete[](void *block) noexcept;

#define NEW new(__FILE__, __LINE__)

extern void (*EnterStringHeap)();
extern void (*LeaveStringHeap)();

#endif
