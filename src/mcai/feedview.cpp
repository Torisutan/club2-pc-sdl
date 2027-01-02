// All names are ours, and so is the name of the file.
#include "mcai/feedroadmanager.h"

#include "mcai/railnetwork.h"
#include "vector/matrix34.h"
#include "vector/sumorder.h"
#include <math.h>


float NearRadius = 175.0f;                               // 0x00662DA8
float FarRadius = 275.0f;                                // 0x00662DAC
float LeaveRadius = 350.0f;                              // 0x00662DB0
float LookAheadTime = 1.5f;                              // 0x00662DB4


// 0x00502C90
void aiFeedView::SetTrafficZones()
{
	float ahead = -(LookAheadTime * Speed);
	Zones[ZONE_NEAR].Set(0.0f, 0.0f, NearRadius);
	Zones[ZONE_FAR].Set(0.0f, ahead, FarRadius);
	Zones[ZONE_LEAVE].Set(0.0f, ahead, LeaveRadius);
}

// 0x00502CD0
void aiFeedView::SetPedZones()
{
	Zones[ZONE_NEAR].Center.Set(0.0f, 0.0f);
	Zones[ZONE_NEAR].Radius = 75.0f;
	Zones[ZONE_FAR].Center.Set(0.0f, -112.5f);
	Zones[ZONE_FAR].Radius = 150.0f;
	Zones[ZONE_LEAVE].Center.Set(0.0f, -112.5f);
	Zones[ZONE_LEAVE].Radius = 225.0f;
}

// 0x00502D00
void aiFeedView::Transform(int zone, const Matrix34 &matrix)
{
	Vector3 center(Zones[zone].Center.x, 0.0f, Zones[zone].Center.y);
	TransformInOrder<132, 132, 132>(center, center, matrix);
	Zones[zone].Center.Set(center.x, center.z);
}

// 0x00502D70
bool aiFeedView::CanFeed(const aiRoad *road)
{
	return CanFeed(road->Center, road->GetRadius());
}

// 0x00502D90
bool aiFeedView::CanFeed(const Vector2 &position, float radius)
{
	if (!IsOutside(ZONE_FAR, position, radius) && !ContainsCircle(ZONE_NEAR, position, radius))
		return true;
	return false;
}

// 0x00502DD0
bool aiFeedView::ContainsCircle(int zone, const Vector2 &position, float radius)
{
	float distance = Zones[zone].Radius - radius;
	if (distance < 0.0f)
		return false;
	if (Zones[zone].Center.Dist2(position) <= distance * distance)
		return true;
	return false;
}


// 0x00502E30
bool aiFeedView::IsOutside(int zone, const Vector2 &position, float radius)
{
	if (Zones[zone].Center.Dist2(position) > (Zones[zone].Radius + radius) * (Zones[zone].Radius + radius))
		return true;
	return false;
}

// 0x00502E80
bool aiFeedView::Contains(int zone, const Vector2 &position)
{
	const Zone &circle = Zones[zone];
	if (circle.Center.Dist2(position) <= circle.Radius * circle.Radius)
		return true;
	return false;
}

// 0x00502ED0
bool aiFeedView::IsOutside(int zone, const Vector2 &position)
{
	const Zone &circle = Zones[zone];
	if (circle.Center.Dist2(position) > circle.Radius * circle.Radius)
		return true;
	return false;
}

// 0x00502F20
bool aiFeedView::IsVisible(const Vector2 &position)
{
	if (Contains(ZONE_FAR, position) && IsOutside(ZONE_NEAR, position))
		return true;
	return false;
}

// 0x00502F50
bool aiFeedView::IsVisible(const Vector2 &from, const Vector2 &to)
{
	if ((Crosses(ZONE_FAR, from, to) || Crosses(ZONE_FAR, to, from)) && (!Contains(ZONE_NEAR, from) || !Contains(ZONE_NEAR, to)))
		return true;
	return false;
}


// 0x00502FB0
bool aiFeedView::Crosses(int zone, const Vector2 &from, const Vector2 &to)
{
	const Zone &circle = Zones[zone];
	Vector2 offset, direction;
	offset.Subtract(circle.Center, from);
	direction.Subtract(to, from);
	float part = (direction.x * offset.x + direction.y * offset.y) / direction.Mag2();
	if (fabsf(part) <= 1.0f) {
		Vector2 point;
		point.Set(from.x + direction.x * part, from.y + direction.y * part);
		if (point.Dist2(circle.Center) < circle.Radius * circle.Radius)
			return true;
	}
	return false;
}


// 0x00503080
aiFeedView::aiFeedView()
{
	for (int i = 0; i < NumZones; i++)
		Zones[i].Radius = 0.0f;
	Speed = 0.0f;
	SetTrafficZones();
}

// 0x005030B0
void aiFeedView::Set(const Matrix34 &matrix, float speed)
{
	Speed = speed;
	SetTrafficZones();
	for (int i = 0; i < NumZones; i++)
		Transform(i, matrix);
}

// 0x005030E0
void aiFeedView::Set(const Matrix34 &matrix)
{
	SetPedZones();
	for (int i = 0; i < NumZones; i++)
		Transform(i, matrix);
}
