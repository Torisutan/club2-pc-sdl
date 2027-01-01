// The file name and the names are ours.
#include "mcai/scanner.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"


// 0x004BA550
aiScanner::aiScanner()
{
	Offset = 40.0f;
	Radius = 40.0f;
	TurnSpeed = 2.0f;
	Angle = 0.0f;
	Count = 0;
	Position.Set(0.0f, 0.0f, 0.0f);
}

// Merged by LINK with vehStuck::Reset.
// 0x004BA580
void aiScanner::Reset()
{
	Angle = 0.0f;
	Count = 0;
}


// 0x004BA590
void aiScanner::Update(const Matrix34 &matrix, const Vector3 &position)
{
	Angle += TurnSpeed * datTimeManager::GetSeconds();
	if (Angle > 2.0f * PI)
		Angle -= 2.0f * PI;
	Count++;
	// Now and then right behind the car.
	if ((Count & 0x7f) == 0)
		Position.Set(0.0f, 0.0f, Offset);
	else
		Position.Set(Mul(sin(Angle), Offset), 0.0f, -Mul(fabs(cos(Angle)), Offset));
	{
		Vector3 before(Position);
		Position.x = ((before.y * matrix.b.x + before.z * matrix.c.x) + before.x * matrix.a.x) + matrix.d.x;
		Position.y = ((before.x * matrix.a.y + before.y * matrix.b.y) + before.z * matrix.c.y) + matrix.d.y;
		Position.z = ((before.x * matrix.a.z + before.y * matrix.b.z) + before.z * matrix.c.z) + matrix.d.z;
	}
	Position.Add(position);
	Position.Subtract(matrix.d);
}

// 0x004BA690
bool aiScanner::IsInside(const Vector3 &position) const
{
	return Position.FlatDist2(position) < Radius * Radius;
}

// 0x004BA6D0
void aiScanner::Update(const Matrix34 &matrix)
{
	Update(matrix, matrix.d);
}

// LINK merged what follows with functions of other files.
// 0x005C3560
aiScanner::~aiScanner()
{
}
