#ifndef CORE_NEW_H
#define CORE_NEW_H

void *operator new(unsigned int size, const char *file, int line);
void *operator new[](unsigned int size, const char *file, int line);
void operator delete(void *block) noexcept;
void operator delete[](void *block) noexcept;

// For a constructor that throws, which none does: the compilers want them.
inline void operator delete(void *block, const char *, int) noexcept { operator delete(block); }
inline void operator delete[](void *block, const char *, int) noexcept { operator delete[](block); }

#define NEW new(__FILE__, __LINE__)

extern void (*EnterStringHeap)();
extern void (*LeaveStringHeap)();

#endif
