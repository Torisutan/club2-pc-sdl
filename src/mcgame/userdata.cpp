#include "mcgame/userdata.h"

#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/regress.h"

#include <SDL3/SDL.h>
#include <string.h>


static char Folder[datAssetManager::MaxPath];

// What the original left in the folder of the game.
static void TakeOver(const char *from)
{
	static const char *const Patterns[] = { "options.cfg", "*.sav", "*.red", "*.map" };
	for (int i = 0; i < (int)SDL_arraysize(Patterns); i++) {
		int count;
		char **names = SDL_GlobDirectory(from, Patterns[i], SDL_GLOB_CASEINSENSITIVE, &count);
		for (int j = 0; names && j < count; j++) {
			char source[512];
			char copy[512];
			SDL_snprintf(source, sizeof(source), "%s/%s", from, names[j]);
			SDL_snprintf(copy, sizeof(copy), "%s/%s", Folder, names[j]);
			if (!SDL_CopyFile(source, copy))
				Errorf("Cannot copy '%s': %s", source, SDL_GetError());
		}
		SDL_free(names);
	}
}

const char *GetUserdataFolder()
{
	if (Folder[0])
		return Folder;

	const char *root = datAssetManager::GetPath();
	datArgParser::Get("path", 0, &root);
	char original[datAssetManager::MaxPath];
	formatf(original, sizeof(original), "%s/userdata", *root ? root : ".");

	char *path = datRegress::IsActive() ? 0 : SDL_GetPrefPath(0, "Midnight Club 2");
	if (path && strlen(path) < sizeof(Folder)) {
		strcpy(Folder, path);
		Folder[strlen(Folder) - 1] = 0;                  // the slash
		int count = 0;
		SDL_free(SDL_GlobDirectory(Folder, 0, 0, &count));
		if (!count)
			TakeOver(original);
	} else {
		strcpy(Folder, original);
	}
	SDL_free(path);
	return Folder;
}
