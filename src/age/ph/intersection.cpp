#include "ph/intersection.h"
#include "vector/sumorder.h"


// 0x005D25B0
void phIntersection::Transform(const Matrix34 &matrix)
{
	Transform3x3InOrder<231, 123, 132>(Position, Position, matrix);
	Position.Add(matrix.d);
	Transform3x3InOrder<132, 231, 231>(Normal, Normal, matrix);
}

// 0x005D2660
void phIntersection::Set(const Vector3 &position, const Vector3 &normal, float distance, float depth, int index, bool isFront, unsigned short part)
{
	Position.Set(position);
	Normal.Set(normal);
	Distance = distance;
	Depth = depth;
	Index = index;
	IsFront = isFront;
	Part = part;
}
