#ifndef CORE_NEW_H
#define CORE_NEW_H

void *operator new(unsigned int size, const char *file, int line);
// Without a declaration of operator delete[] the compiler calls this one for arrays too, as nearly all files of the exe do.
// The few that call operator delete[] (0x00577380) declare it themselves.
void operator delete(void *block);

#define NEW new(__FILE__, __LINE__)

extern void (*EnterStringHeap)();
extern void (*LeaveStringHeap)();

#endif
