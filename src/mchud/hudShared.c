// The file name is ours.
#include "mchud/hudShared.h"
#include "mchud/hud.h"


// 0x0049EB70
hudShared::hudShared()
{
	Loaded = false;
}

// 0x0049EB90
hudShared::~hudShared()
{
}

// Empty, like others at this address. The mirror's classes call it, so it is not inline.
// 0x005C3560
void hudShared::AfterLoad()
{
}

// LINK merged what follows with functions of other files.
// 0x004A24E0
const char *hudShared::GetDirName()
{
	return hudHud::GetTuneDirName();
}
