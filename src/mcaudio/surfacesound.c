#include "mcaudio/surfacesound.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"

#include <string.h>


static const char *const sSurfaceNames[mcSurfaceSoundList::MaxSurfaces] = {
	"dirt", "dust", "grass", "leaf", "smoke", "snow", "splash", "rock", "grate", "wood", "railroad", "cobble", "stairs"
};

mcSurfaceSoundList *mcSurfaceSoundList::Instance;

// 0x0052BF10
mcSurfaceSoundListEntry::mcSurfaceSoundListEntry()
{
	DriveSample[0] = 0;
	SkidSample[0] = 0;
	OneShotSample[0] = 0;
	SkidVolume = 1.0f;
}

// 0x0052BF40
const char *mcSurfaceSoundListEntry::GetClassName()
{
	return "mcSurfaceSoundListEntry";
}

// 0x0052BF50
mcSurfaceSoundListEntry::~mcSurfaceSoundListEntry()
{
}

// 0x0052BF70
void mcSurfaceSoundListEntry::FileIO(datParser &parser)
{
	parser.AddString("DriveSample", DriveSample, NameSize);
	parser.AddString("SkidSample", SkidSample, NameSize);
	parser.AddValue("SkidVolume", &SkidVolume);
	parser.AddString("OneShotSample", OneShotSample, NameSize);
}

// 0x0052C110
void mcSurfaceSoundList::Create()
{
#line 70
	Instance = NEW mcSurfaceSoundList;
	Instance->Load(0);
}

// 0x0052C150
void mcSurfaceSoundList::Destroy()
{
	delete Instance;
	Instance = 0;
}

// 0x0052BFF0
mcSurfaceSoundList::mcSurfaceSoundList()
{
	memset(Entries, 0, sizeof(Entries));
}

// 0x0052C030
void mcSurfaceSoundList::Load(const char *variant)
{
	for (int i = 0; i < MaxSurfaces; i++) {
#line 86
		mcSurfaceSoundListEntry *entry = NEW mcSurfaceSoundListEntry;
		bool loaded = false;
		if (variant) {
			char name[64];
			formatf(name, sizeof(name), "%s_%s", sSurfaceNames[i], variant);
			entry->SetName(name);
			loaded = entry->parFileIO::Load();
		}
		entry->SetName(sSurfaceNames[i]);
		if (!loaded)
			entry->parFileIO::Load();
		Entries[i] = entry;
	}
}

// 0x0052C010
mcSurfaceSoundList::~mcSurfaceSoundList()
{
	for (int i = 0; i < MaxSurfaces; i++)
		delete Entries[i];
}

// 0x0052C0D0
mcSurfaceSoundListEntry *mcSurfaceSoundList::Get(int surface)
{
	if (surface >= 0 && surface < MaxSurfaces)
		return Entries[surface];
	return 0;
}
