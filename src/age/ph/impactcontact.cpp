// The file name is ours: this is between phIntersection and the material manager in the exe, not in the file of phImpact.
#include "ph/impact.h"


// 0x005D26C0
int phImpactContact::GetPart(bool isA, Vector3 &normal) const
{
	if (isA) {
		normal.Set(Normal);
		return PartA;
	}
	normal.Negate(Normal);
	return PartB;
}
