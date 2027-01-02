#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "mcgame/racemgr.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/tokenizer.h"
#include "vector/mathutil.h"

#include <float.h>
#include "data/random.h"


// With the option pathProb every choice of a way is this one. Our name.
static float PathProbability = -1.0f;

// 0x004ACD00
aiPathEdge::aiPathEdge()
{
	Probability = -1.0f;
	Shortcut = 0xffff;
	Point = 0xffff;
}


// 0x004AD010
aiRoad *aiPathGraph::AdvanceCurrentIsect(int &shortcut)
{
	shortcut = 0xffff;
	if (!Current) {
		Errorf("aiPathGraph - AdvanceCurrentIsect called, but there is no current path point");
		return 0;
	}

	float choice = Random.frand();
	if (PathProbability >= 0.0f)
		choice = PathProbability;
	if (Current == &Points[NumPoints - 1])
		Displayf("lastIsect");
	AddPassed(GetCurrent());

	bool toEnd = Current->NumEdges == 1 && Current->Edges[0].Point == GetEndIndex();
	bool moreLaps = LapsLeft > 0;
	if (Current->NumEdges && !(toEnd && moreLaps)) {
		aiPathPoint *point = Current;
		for (int i = 0; i < Current->NumEdges; i++) {
			choice -= point->Edges[i].Probability;
			if (choice <= 0.0f) {
				Current = &Points[point->Edges[i].Point];
				shortcut = point->Edges[i].Shortcut;
				return GetCurrentIsect();
			}
		}
		Quitf("aiPathGraph::AdvanceCurrentIsect - path choices don't add to 1");
		Displayf("aiPathGraph:AdvanceCurrentIsect - reached end of graph");
		return 0;
	}
	if (moreLaps) {
		Displayf("aiPathGraph:AdvanceCurrentIsect - completed lap, remaining %d", LapsLeft);
		if (Points[GetStartIndex()].NumEdges == 1)
			Current = &Points[Points[GetStartIndex()].Edges[0].Point];
		else
			Current = Points;
		if (LapShortcut >= 0)
			shortcut = LapShortcut;
		LapsLeft--;
		return GetCurrentIsect();
	}
	Current = 0;
	return GetCurrentIsect();
}

// 0x004AD220
aiPathPoint::aiPathPoint()
{
	Unknown08 = Speed = -1.0f;
	Road = NoRoad;
	Unknown02 = false;
	NumEdges = 0xffff;
}

// 0x004ACD20
void aiPathPoint::Copy(const aiPathPoint &point)
{
	Unknown02 = point.Unknown02;
	Road = point.Road;
	Speed = point.Speed;
	Unknown08 = point.Unknown08;
	NumEdges = point.NumEdges;
	for (int i = 0; i < NumEdges; i++) {
		Edges[i].Probability = point.Edges[i].Probability;
		Edges[i].Shortcut = point.Edges[i].Shortcut;
		Edges[i].Point = point.Edges[i].Point;
	}
}

// 0x004ACD80
void aiPathGraph::Clear()
{
	if (MaxPoints > 0) {
		for (int i = 0; i < NumPoints + 2; i++) {
			Points[i].NumEdges = 0;
			Points[i].Road = aiPathPoint::NoRoad;
		}
	}
}

// 0x004ACDD0
void aiPathGraph::Clear(int numPoints)
{
	if (MaxPoints > 0) {
		for (int i = 0; i < numPoints + 2; i++) {
			Points[i].NumEdges = 0;
			Points[i].Road = aiPathPoint::NoRoad;
		}
	}
}

// 0x004ACE10
void aiPathGraph::ClearPassed()
{
	for (int i = 0; i < 10; i++)
		Passed[i] = -1;
}

// 0x004ACE30
void aiPathGraph::AddPassed(const aiPathPoint *point)
{
	if (point) {
		int index = point - Points;
		for (int i = 9; i > 0; i--)
			Passed[i] = Passed[i - 1];
		Passed[0] = (short)index;
	}
}

// 0x004ACE80
void aiPathGraph::RewindToPoint(const Vector3 &position)
{
	Vector2 position2;
	position2.x = position.x;
	position2.y = position.z;
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	for (int i = 0; i < 10; i++) {
		if (Passed[i] >= 0) {
			aiRoad *isect = RAILNETWORK->GetRoad(Points[Passed[i]].Road);
			float distance = position2.Dist2(isect->Center);
			if (distance < nearestDistance) {
				nearest = Passed[i];
				nearestDistance = distance;
			}
		}
	}
	if (nearest >= 0)
		Current = &Points[nearest];
	else
		Errorf("aiPathGraph:RewindToPoint - no passed points found");
}

// 0x004ACF50
bool aiPathGraph::IsAtEnd() const
{
	if (Current && (Current->NumEdges || LapsLeft))
		return false;
	return true;
}

// 0x004ACF70
aiPathPoint *aiPathGraph::GetCurrent() const
{
	return Current && Current->Road != aiPathPoint::NoRoad ? Current : 0;
}

// 0x004ACF90
bool aiPathGraph::GetCurrentUnknown02() const
{
	aiPathPoint *point = GetCurrent();
	return point ? point->Unknown02 : false;
}

// 0x004ACFA0
float aiPathGraph::GetCurrentSpeed() const
{
	aiPathPoint *point = GetCurrent();
	return point ? point->Speed : 250.0f * MPH;
}

// 0x004ACFC0
aiRoad *aiPathGraph::GetCurrentIsect() const
{
	aiPathPoint *point = GetCurrent();
	return point ? RAILNETWORK->GetRoad(point->Road) : 0;
}

// 0x004ACFE0
aiRoad *aiPathGraph::GetNextIsect() const
{
	aiPathEdge &edge = Current->Edges[0];
	return RAILNETWORK->GetRoad(Points[edge.Point].Road);
}

// 0x004AD1F0
void aiPathGraph::SetPoint(int index, const aiPathPoint &point)
{
	Points[index].Copy(point);
	NumPoints = (unsigned short)(index + 1);
}

// 0x004AD260
void aiPathGraph::Init(int numPoints)
{
	if (numPoints > 0) {
		MaxPoints = (unsigned short)(numPoints + 2);
		Points = NEW aiPathPoint[MaxPoints];
	} else {
		MaxPoints = 0;
		Points = 0;
	}
	NumPoints = (unsigned short)numPoints;
	LapsLeft = 0;
	NumLaps = 1;
	RedoStartCutOnLap = false;
}

// 0x004AD2E0
void aiPathGraph::Reset()
{
	if (NumPoints)
		Current = &Points[Points[NumPoints].NumEdges ? NumPoints : 0];
	else
		Current = 0;
	LapsLeft = NumLaps - 1;
	ClearPassed();
}

// 0x004AD340
void aiPathGraph::Shutdown()
{
	NumPoints = 0;
	Current = 0;
	ClearPassed();
}


// 0x004AD350
bool aiPathGraph::Load(datBaseTokenizer &tokenizer, mcRaceBase *race)
{
	bool redoStartCutOnLap = false;
	if (tokenizer.CheckIToken("RedoStartCutOnLap"))
		redoStartCutOnLap = tokenizer.GetInt() > 0;
	int numLaps = 1;
	if (tokenizer.CheckIToken("NumOfLaps"))
		numLaps = tokenizer.GetInt();

	Race = race;
	Shutdown();
	NumPoints = (unsigned short)tokenizer.MatchInt("numWaypoints");
	if (MaxPoints == 0)
		Init(NumPoints);
	Clear();
	NumLaps = (short)numLaps;
	RedoStartCutOnLap = redoStartCutOnLap;

	for (int i = 0; i < NumPoints; i++) {
		tokenizer.MatchIToken("waypoint");
		Points[i].Road = (unsigned short)tokenizer.GetInt();
		unsigned short unknown02 = (unsigned short)tokenizer.GetInt();
		Points[i].Unknown02 = unknown02 > 0;
		float speed = tokenizer.GetFloat();
		Points[i].Speed = speed < 0.01f ? -1.0f : speed * MPH;
		Points[i].Unknown08 = tokenizer.GetFloat();
	}

	int numEdges = tokenizer.MatchInt("numEdges");
	for (int j = 0; j < numEdges; j++) {
		tokenizer.MatchIToken("edge");
		int value = tokenizer.GetInt();
		unsigned short from = value < 0 ? GetStartIndex() : (unsigned short)value;
		value = tokenizer.GetInt();
		unsigned short to = value < 0 ? GetEndIndex() : (unsigned short)value;
		float probability = tokenizer.GetFloat();
		int shortcut = tokenizer.GetInt();
		bool added = false;
		for (int edge = 0; edge < aiPathPoint::MaxEdges && !added; edge++) {
			if (Points[from].Edges[edge].Point == 0xffff) {
				Points[from].NumEdges++;
				Points[from].Edges[edge].Point = to;
				Points[from].Edges[edge].Probability = probability;
				if (shortcut != -1)
					Points[from].Edges[edge].Shortcut = (unsigned short)shortcut;
				else
					Points[from].Edges[edge].Shortcut = 0xffff;
				added = true;
			}
		}
	}

	if (NumLaps > 1) {
		// From the last point to the first one of the next lap, with the shortcuts of the end and of the start.
		aiPathPoint *start = &Points[GetStartIndex()];
		aiPathPoint *first;
		aiPathPoint *last = 0;
		bool hasStartCut;
		bool hasEndCut = false;
		if (start->NumEdges == 0) {
			first = &Points[0];
			hasStartCut = false;
		} else {
			first = &Points[start->Edges[0].Point];
			hasStartCut = true;
		}
		for (int i = 0; i < NumPoints; i++) {
			if (Points[i].NumEdges == 0 || (Points[i].NumEdges == 1 && Points[i].Edges[0].Point == GetEndIndex()))
				last = &Points[i];
		}
		int firstRoad = first->Road;
		int lastRoad = last->Road;
		if (last->NumEdges == 1 && last->Edges[0].Point == GetEndIndex())
			hasEndCut = true;
		if (hasStartCut) {
			if (RedoStartCutOnLap) {
				if (hasEndCut)
					LapShortcut = (short)Race->AddShortcut(last->Edges[0].Shortcut, start->Edges[0].Shortcut, lastRoad, firstRoad);
				else
					LapShortcut = (short)Race->AddShortcut(start->Edges[0].Shortcut, -1, lastRoad, firstRoad);
			} else if (hasEndCut) {
				LapShortcut = (short)Race->AddShortcut(last->Edges[0].Shortcut, -1, lastRoad, firstRoad);
			}
		} else if (hasEndCut) {
			LapShortcut = (short)Race->AddShortcut(last->Edges[0].Shortcut, -1, lastRoad, firstRoad);
		}
	}
	return true;
}

// 0x004AD780
aiPathGraph::aiPathGraph(int numPoints)
{
	MaxPoints = 0;
	Race = 0;
	Current = 0;
	LapShortcut = -1;
	datArgParser::Get("pathProb", 0, PathProbability);
	Init(numPoints);
	Shutdown();
}

// 0x004AD7C0
aiPathGraph::~aiPathGraph()
{
	delete[] Points;
}
