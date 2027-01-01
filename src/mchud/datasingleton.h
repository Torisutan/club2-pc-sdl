// The file name is in the exe, with the line of the allocation. The names in it are ours.
#ifndef MCHUD_DATASINGLETON_H
#define MCHUD_DATASINGLETON_H

#include "core/new.h"

#ifndef DATASINGLETON_FILE
#define DATASINGLETON_FILE "e:\\source\\mc2\\mc2\\src\\mchud\\datasingleton.h"
#endif

// One object of a class, shared by everyone who has a member of this type. The first one makes it, the last one frees it.
template <class T> class DataSingleton {
public:
#line 17 DATASINGLETON_FILE
	DataSingleton()
	{
		if (!Instance)
			Instance = NEW T;
		RefCount++;
	}
	~DataSingleton()
	{
		if (--RefCount == 0) {
			delete Instance;
			Instance = 0;
		}
	}

	T *operator->() const { return Instance; }

private:
	static T *Instance;
	static int RefCount;
};

template <class T> T *DataSingleton<T>::Instance = 0;
template <class T> int DataSingleton<T>::RefCount = 0;

#endif
