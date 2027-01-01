// The file name is in the exe, next to the allocation. All other names are ours.
#include "ui/bitmap.h"
#include "ui/string.h"
#include "core/new.h"


uiString *uiBitmap::Folder;

// 0x00567090
void uiBitmap::InitClass()
{
// The original line number, which the exe holds.
#line 97
	Folder = NEW uiString(0);
}

// 0x005670C0
void uiBitmap::KillClass()
{
	delete Folder;
	Folder = 0;
}
