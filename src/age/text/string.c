#include "text/string.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringtable.h"


// 0x005E26A0
txtString::txtString()
{
	Data = 0;
}

// 0x005E26B0
void txtString::Set(const char *identifier)
{
	Data = STRINGTABLE.Get(identifier);
}

// 0x005E26D0
void txtString::Draw(float x, float y, txtFormat *format, bool measureOnly)
{
	Data->GetFont()->Draw(x + Data->OffsetX, y + Data->OffsetY, Data->Text, Data->Scale[0], Data->Scale[1], format, measureOnly, 0);
}

// 0x005E2730
void txtString::Measure(int &width, int &height, const txtFormat *format)
{
	Data->GetFont()->Measure(width, height, Data->Text, Data->Scale[0], Data->Scale[1], format);
}
