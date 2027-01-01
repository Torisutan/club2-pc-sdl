// parFileIO is asFileIO of Midtown Madness 2 (names: OpenMM2, code/midtown2/arts7/asfileio.h, GPL-3.0).
// The file name is in the exe, next to the allocation.
#include "data/fileio.h"
#include "core/new.h"
#include "data/parser.h"
#include "data/string.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x005E32B0
parFileIO::~parFileIO()
{
	if (Name) {
		delete[] Name;
		Name = 0;
	}
}

// 0x005E32E0
bool parFileIO::Save()
{
	const char *name = Name;
	const char *type = GetClassName();
	if (!name)
		name = "default";
	BeforeSave();
	datParser parser(type);
	FileIO(parser);
	return parser.Save(GetDirName(), name, type, false);
}

// 0x005E3350
bool parFileIO::Load()
{
	const char *name = Name;
	const char *type = GetClassName();
	if (!name)
		name = "default";
	datParser parser(type);
	FileIO(parser);
	bool loaded = parser.Load(GetDirName(), name, type);
	AfterLoad();
	return loaded;
}

// 0x005E33B0
void parFileIO::SetName(const char *name)
{
	if (Name)
		delete[] Name;
#line 135
	Name = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x005E33F0
const char *parFileIO::GetClassName()
{
	return "parFileIO";
}

// 0x005E3400
parFileIO::parFileIO()
{
	Name = 0;
	Unknown08 = 0;
}

// Not inline: a class derived from this one calls it.
// 0x004069C0
void parFileIO::FileIO(datParser &parser)
{
}
