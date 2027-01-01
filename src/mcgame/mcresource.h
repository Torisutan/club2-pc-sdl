// The file name is mcresource.cpp. The names are ours. Only what other files use is declared.
#ifndef MCGAME_MCRESOURCE_H
#define MCGAME_MCRESOURCE_H

#include "data/resource.h"

class mcResourceLoader : public datResourceLoader {
public:
	// Reads the file again into the memory of the old one.
	datResourceHeader *Reload(datResourceHeader *header, const char *name, int slot);	// 0x0053CA40
	// The same into memory of the given size.
	datResourceHeader *Reload(datResourceHeader *memory, int size, const char *name, int slot);	// 0x0053CAC0
};

// In which slot the resource files of the game are loaded.
enum { RESOURCE_CITY, RESOURCE_CITY2, RESOURCE_AMBIENTS, RESOURCE_RACE };

void CreateResourceLoader();
void DestroyResourceLoader();
mcResourceLoader *GetResourceLoader();

#endif
