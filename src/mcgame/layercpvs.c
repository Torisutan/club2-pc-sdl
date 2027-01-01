#include "mcgame/layercpvs.h"

#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/string.h"
#include "gfx/cpv.h"
#include "mcgame/mcdata.h"
#include "mclevel/level.h"
#include "zipfile/zipfile.h"


// 0x0040AB60
mcLayerCpvs::mcLayerCpvs()
{
	Unknown14 = 0;
	Unknown18 = 0;
}

// 0x0040AB80
const char *mcLayerCpvs::GetName()
{
	return "cpvs";
}

// 0x0040AB90
mcLayerCpvs::~mcLayerCpvs()
{
}

// 0x0040ABA0
void mcLayerCpvs::Unload()
{
	LEVEL->FreeCpvs();
	gfxFreeCpvBuffer();
	mcLayer::Unload();
}

// 0x0040ABE0
void mcLayerCpvs::Load()
{
	gfxCreateCpvBuffer(0x482480);
	if (CurrentRace.UseCpvs) {
		const char *root = 0;
		datArgParser::Get("path", 0, &root);

		char path[256];
		formatf(path, sizeof(path), "%s/city/%s/%s_%s/%s_%s_%s_cpvs.dat", root, CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay], WeatherNames[CurrentRace.Weather],
			CityNames[CurrentRace.City], TimeOfDayNames[CurrentRace.TimeOfDay], WeatherNames[CurrentRace.Weather]);

		// The archive lies beside the others on the disk.
		coreFileMethods *methods = CurrentFileMethods;
		CurrentFileMethods = &coreFileStandard;
		Stream *stream = Stream::Open(path, true);
		CurrentFileMethods = methods;

		if (stream) {
			int size = stream->Size();
#line 100
			char *data = NEW char[size];
			stream->Read(data, size);
			stream->Close();

#line 105
			zipFile *archive = NEW zipFile;
			coreFileMethods *oldMethods = CurrentFileMethods;
#line 108
			char *oldPath = StringDuplicate(datAssetManager::GetPath(), __FILE__, __LINE__);
			CurrentFileMethods = zipFile::GetMethods();
			datAssetManager::SetPath("");
			archive->Init("City Cpvs", data, size);
			LEVEL->LoadCpvs();
			delete archive;
			datAssetManager::SetPath(oldPath);
			delete oldPath;
			CurrentFileMethods = oldMethods;
			delete data;
		}
	}
	Displayf("Used CPV buffer size = %x\n", gfxCpvBufferUsed);
	Loaded = true;
}
