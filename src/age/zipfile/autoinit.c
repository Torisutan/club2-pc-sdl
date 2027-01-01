// zipAutoInit: Midtown Madness 2 linker map (autoinit.obj).
#include "autoinit.h"
#include "zipfile.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"


// Opens the archives of the command line: -archive name name
// 0x005FDD50
void zipAutoInit()
{
	if (datArgParser::Get("logopen"))
		zipFile::SetLogOpen(true, false);

	const char *archive;
	if (datArgParser::Get("archive", 0, &archive)) {
		for (int i = 0; datArgParser::Get("archive", i, &archive); i++) {
#line 22
			zipFile *file = NEW zipFile;
			if (file->Init(archive)) {
				datAssetManager::SetPath("");
			} else {
				Errorf("Failed to load archive '%s'", archive);
				delete file;
			}
		}
	}
}
