// The file name is in the exe; the names are ours.
#include "mcai/railnetwork.h"

#include <float.h>
#include <SDL3/SDL_stdinc.h>
#include <string.h>

#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "mcgame/mcdata.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"


// 0x004FFAA0
aiRoad::aiRoad()
{
	Name = 0;
	Type = TYPE_ROAD;
	Flags = 0;
	NumRails = 0;
	Rails = 0;
	NumNeighbors = 0;
	Neighbors = 0;
	Center.Zero();
	Direction.Set(1.0f, 0.0f);
	LeftRadius = 0.0f;
	RightRadius = 0.0f;
	Hood = 255;
	TrafficDensity = 0.0f;
	Occupied = 0.0f;
	Capacity = 0.0f;
	PedestrianDensity = 0.0f;
	NumPoints[0] = NumPoints[1] = 0;
	Points[0] = Points[1] = 0;
}

// 0x004FFAF0
aiRoad::~aiRoad()
{
	delete[] Rails;
	delete[] Points[0];
	delete[] Points[1];
	delete[] Neighbors;
	delete[] Name;
}

// 0x004FFB30
bool aiRoad::HasRail(const aiRail *rail) const
{
	unsigned short count = NumRails;
	for (unsigned short i = 0; i < count; i++) {
		if (rail == RAILNETWORK->GetRail(Rails[i]))
			return true;
	}
	return false;
}

// 0x004FFB80
bool aiRoad::HasRoom() const
{
	if (Capacity - Occupied < 2.75f)
		return false;
	return true;
}

// 0x004FFBA0
float aiRoad::GetCapacity(const aiRail *rail) const
{
	return rail->Length * TrafficDensity * 0.1f;
}

// 0x004FFBC0
void aiRoad::Enter(float length)
{
	Occupied += length;
}

// 0x004FFBD0
void aiRoad::Leave(float length)
{
	Occupied -= length;
	if (Occupied < 0.0f)
		Occupied = 0.0f;
}

// 0x004FFC00
void aiRoad::UpdateCapacity()
{
	float length = 0.0f;
	for (int i = 0; i < NumRails; i++)
		length += RAILNETWORK->GetRail(Rails[i])->Length * 0.1f;
	Capacity = length * TrafficDensity;
}

// 0x004FFC50
void aiRoad::SetEllipse(const Vector3 &center, const Vector3 &direction, float leftRadius, float rightRadius)
{
	Center.x = center.x;
	Center.y = center.z;
	Direction.x = direction.x;
	Direction.y = direction.z;
	Direction.Normalize();
	LeftRadius = leftRadius;
	RightRadius = rightRadius;
}

// 0x004FFCC0
void aiRoadPoint::Load(datTagFile &file)
{
	file.GetFile()->Read(&Position, sizeof(Position));
	file.GetFile()->Read(&Unknown0C, sizeof(Unknown0C));
	file.GetFile()->Read(&Unknown0E, sizeof(Unknown0E));
}

// 0x004FFD00
void aiRoad::CloseRails()
{
	for (int i = 0; i < NumRails; i++)
		RAILNETWORK->GetRail(Rails[i])->Flags |= aiRail::FLAG_4;
}

// 0x004FFD40
void aiRoad::OpenRails()
{
	if (Flags & FLAG_PEDS)
		return;
	for (int i = 0; i < NumRails; i++)
		RAILNETWORK->GetRail(Rails[i])->Flags &= ~aiRail::FLAG_4;
}

// 0x004FFD80
bool aiRoad::IsPedOnly() const
{
	int count = NumRails;
	for (int i = 0; i < count; i++) {
		if (!(RAILNETWORK->GetRail(Rails[i])->Flags & aiRail::FLAG_SIDEWALK))
			return false;
	}
	return true;
}

// 0x004FFDC0
int aiRoad::FindLongestRail()
{
	int longest = 0xffff;
	float length = 0.0f;
	int count = NumRails;
	for (int i = 0; i < count; i++) {
		const aiRail *rail = RAILNETWORK->GetRail(Rails[i]);
		if (rail->Length > (short)(length * 10.0f)) {
			length = rail->Length * 0.1f;
			longest = Rails[i];
		}
	}
	return longest;
}

// 0x004FFF90
int aiRoad::FindCurb(const Vector3 &position, Vector3 &from, Vector3 &to, float &distance) const
{
	distance = FLT_MAX;
	for (int side = 0; side < 2; side++) {
		for (int i = 0; i < NumPoints[side] - 1; i++) {
			float part = FindTValueLineToPoint(Points[side][i].Position, Points[side][i + 1].Position - Points[side][i].Position, position);
			if (part < 0.0f || part > 1.0f)
				continue;
			if (position.FlatDist2(Points[side][i].Position) < 16.0f || position.FlatDist2(Points[side][i + 1].Position) < 16.0f)
				continue;
			if ((float)fabs(position.y - Lerp(part, Points[side][i].Position.y, Points[side][i + 1].Position.y)) > 3.0f)
				continue;
			Vector3 direction = Points[side][i + 1].Position;
			direction.Subtract(Points[side][i].Position);
			direction.Normalize();
			Vector3 offset = position;
			offset.Subtract(Points[side][i].Position);
			float behind = direction.CrossY(offset);
			if (behind < 0.0f && behind > -30.0f) {
				from = Points[side][i].Position;
				to = Points[side][i + 1].Position;
				distance = behind;
				if (behind < -2.0f)
					return 2;
				return 1;
			}
			if (behind < distance)
				distance = behind;
		}
	}
	return 0;
}

// The first place of the letter, -1 without one.
// 0x005001E0
int FindChar(const char *text, char letter)
{
	for (int i = 0; text[i]; i++) {
		if (text[i] == letter)
			return i;
	}
	return -1;
}

// The name of the part of the city goes up to the second _.
// 0x00500210
void aiRoad::SetHood(const char *name)
{
	int first = FindChar(name, '_');
	int second = FindChar(name + first + 1, '_');
	int length = second + first + 1;
	char *hood = (char *)alloca(length + 1);
	strncpy(hood, name, length);
	hood[length] = 0;
	Hood = mcConfig::LookupHood(CurrentRace.City, hood);
	if (Hood == 255) {
		Errorf("road '%s' hood lookup failed", name);
		Hood = 0;
	}
}

// 0x00500290
bool aiRoad::HasRails() const
{
	int count = NumRails;
	for (int i = 0; i < count; i++) {
		if (!(RAILNETWORK->GetRail(Rails[i])->Flags & aiRail::FLAG_SIDEWALK))
			return true;
	}
	return false;
}

// 0x005002D0
void aiRoad::SetTrafficDensity(float density)
{
	TrafficDensity = density;
	UpdateCapacity();
}

// 0x005002E0
void aiRoad::LimitTrafficDensity(float density)
{
	if (TrafficDensity - density > 0.001f)
		SetTrafficDensity(density);
}

// 0x00500300
bool aiRoad::Load(datTagFile &file, short version)
{
	short count = 0;
	file.GetFile()->Read(&count, sizeof(count));
	Name = NEW char[count + 1];
	file.GetFile()->Read(Name, count + 1);
	SetHood(Name);
	file.GetFile()->Read(&Type, sizeof(Type));
	file.GetFile()->Read(&Center, sizeof(Center));
	file.GetFile()->Read(&LeftRadius, sizeof(LeftRadius));
	RightRadius = LeftRadius;
	file.GetFile()->Read(&count, sizeof(count));
	NumRails = (unsigned char)count;
	if (NumRails) {
		Rails = NEW unsigned short[NumRails];
		file.GetFile()->Read(Rails, NumRails * sizeof(unsigned short));
	}
	file.GetFile()->Read(&count, sizeof(count));
	NumNeighbors = (unsigned char)count;
	if (NumNeighbors) {
		Neighbors = NEW unsigned short[NumNeighbors];
		file.GetFile()->Read(Neighbors, NumNeighbors * sizeof(unsigned short));
	}
	if (version == 2) {
		file.GetFile()->Read(&count, sizeof(count));
		NumPoints[0] = count;
		if (NumPoints[0]) {
			Points[0] = NEW aiRoadPoint[NumPoints[0]];
			for (int i = 0; i < NumPoints[0]; i++)
				Points[0][i].Load(file);
		}
		file.GetFile()->Read(&count, sizeof(count));
		NumPoints[1] = count;
		if (NumPoints[1]) {
			Points[1] = NEW aiRoadPoint[NumPoints[1]];
			for (int i = 0; i < NumPoints[1]; i++)
				Points[1][i].Load(file);
		}
	}
	SetTrafficDensity(0.08f);
	PedestrianDensity = 0.05f;
	return true;
}

// 0x00500500
void aiRoad::SetFlag(int flag)
{
	Flags |= flag;
	if (flag == FLAG_4 || flag == FLAG_CLOSED || flag == FLAG_PEDS)
		CloseRails();
}

// 0x00500530
void aiRoad::ClearFlag(int flag)
{
	Flags &= ~flag;
	if ((flag == FLAG_CLOSED && !(Flags & FLAG_4)) || (flag == FLAG_4 && !(Flags & FLAG_CLOSED)))
		OpenRails();
}

// 0x00500570
void aiRoad::Reset()
{
	ClearFlag(FLAG_VISITED);
	Occupied = 0.0f;
}

// 0x00500580
int aiRoad::FindCurb(const Vector3 &position) const
{
	Vector3 from, to;
	float distance;
	return FindCurb(position, from, to, distance);
}
