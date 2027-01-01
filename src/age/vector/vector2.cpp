#include "vector/vector2.h"
#include "core/output.h"


// 0x00611B30
void Vector2::Print(const char *caption) const
{
	Printf("%s: %f,%f\n", caption, x, y);
}
