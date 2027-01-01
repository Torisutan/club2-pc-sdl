// The name is ours.
#ifndef MCGAME_USERDATA_H
#define MCGAME_USERDATA_H

#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"

// The folder for save games, options and races. Every file that uses it has its own copy, which LINK merged at 0x0040E0B0.
static const char *GetUserdataFolder(char *path, int size)
{
	const char *root;
	if (datArgParser::Get("path", 0, &root))
		formatf(path, size, "%s/userdata", root);
	else if (datAssetManager::GetPath()[0])
		formatf(path, size, "%s/userdata", datAssetManager::GetPath());
	else
		formatf(path, size, "userdata");
	return path;
}

#endif
