// The overlap of two convex polygons in a plane, found by walking around both at once. The file name and all names are ours.
#include "ph/polyintersect.h"


enum { MaxPoints = 4 };

static int NumB;                         // 0x006CE240
static float NextDistance;               // 0x006CE244, of the polygon that moves from the edge of the other one
static int NumLeftB;                     // 0x006CE248
static int NumSteps;                     // 0x006CE24C
static int NumLeftA;                     // 0x006CE250
static int NumResults;                   // 0x006CE254
static int IndexB;                       // 0x006CE258
static float OtherNextDistance;          // 0x006CE25C
static const Vector2 *PointsA;           // 0x006CE260
static float Distance;                   // 0x006CE264
static phPolyIntersection *Results;      // 0x006CE268
static float OffsetsB[MaxPoints];        // 0x006CE26C
static int IndexA;                       // 0x006CE27C
static int OverlapState;                 // 0x006CE280
static float OtherDistance;              // 0x006CE284
static float OffsetsA[MaxPoints];        // 0x006CE288
static const Vector2 *PointsB;           // 0x006CE298
static int NumA;                         // 0x006CE29C
static bool MovesA;                      // 0x006CE2A0
static Vector2 EdgesA[MaxPoints];        // 0x006CE2A4
static Vector2 EdgesB[MaxPoints];        // 0x006CE2C4

// Of a point to the line of an edge, not divided by the length of the edge.
inline float ComputeDistance(const Vector2 &point, const Vector2 &edge, float offset)
{
	return edge.x * point.y - edge.y * point.x - offset;
}


// 0x005D2AF0
inline void SwapPolygons()
{
	MovesA = !MovesA;
	NextDistance = OtherNextDistance;
	Distance = OtherDistance;
}

// 0x005D2B20
void ComputeEdges(int num, const Vector2 *points, Vector2 *edges, float *offsets)
{
	const Vector2 *next = points;
	const Vector2 *point = &points[num - 1];
	Vector2 *edge = &edges[num - 1];
	float *offset = &offsets[num - 1];
	for (int i = num; i > 0; i--) {
		edge->Set(*next);
		edge->Subtract(*point);
		*offset = edge->x * point->y - edge->y * point->x;
		next = point;
		point--;
		edge--;
		offset--;
	}
}

// 0x005D2B90
void Advance()
{
	if (MovesA) {
		IndexA++;
		NumLeftA--;
		if (IndexA >= NumA)
			IndexA = 0;
	} else {
		IndexB++;
		NumLeftB--;
		if (IndexB >= NumB)
			IndexB = 0;
	}
	if (NumResults > 0 && (NumLeftA < 0 || NumLeftB < 0))
		OverlapState = 4;
}

// 0x005D2C10
float ComputeNextDistance(bool ofA)
{
	if (!ofA) {
		int next = IndexB + 1;
		if (next >= NumB)
			next = 0;
		return ComputeDistance(PointsB[next], EdgesA[IndexA], OffsetsA[IndexA]);
	}
	int next = IndexA + 1;
	if (next >= NumA)
		next = 0;
	return ComputeDistance(PointsA[next], EdgesB[IndexB], OffsetsB[IndexB]);
}

// 0x005D2CA0
void UpdateNextDistance()
{
	NextDistance = ComputeNextDistance(MovesA);
}

// 0x005D2CC0
void UpdateOtherNextDistance()
{
	OtherNextDistance = ComputeNextDistance(!MovesA);
}

// 0x005D2CE0
void UpdateOtherDistance()
{
	if (!MovesA)
		OtherDistance = ComputeDistance(PointsA[IndexA], EdgesB[IndexB], OffsetsB[IndexB]);
	else
		OtherDistance = ComputeDistance(PointsB[IndexB], EdgesA[IndexA], OffsetsA[IndexA]);
}

// 0x005D2D60
void AddCrossing()
{
	if (NumResults > 0 && Results[0].Type == phPolyIntersection::CROSSING && IndexA == Results[0].IndexA && IndexB == Results[0].IndexB) {
		OverlapState = 4;
		return;
	}
	if (NumResults == 0) {
		NumLeftA = NumA;
		NumLeftB = NumB;
	}
	phPolyIntersection &result = Results[NumResults];
	if (!MovesA) {
		result.TA = OtherDistance / (OtherDistance - OtherNextDistance);
		result.TB = Distance / (Distance - NextDistance);
	} else {
		result.TA = Distance / (Distance - NextDistance);
		result.TB = OtherDistance / (OtherDistance - OtherNextDistance);
	}
	result.Type = phPolyIntersection::CROSSING;
	result.IndexA = IndexA;
	result.IndexB = IndexB;
	NumResults++;
}


// 0x005D2E30
void AddVertex(bool ofB)
{
	if (NumResults == 0) {
		NumLeftA = NumA;
		NumLeftB = NumB;
	}
	phPolyIntersection &result = Results[NumResults];
	if (!ofB) {
		if (NumResults > 0 && Results[0].Type == phPolyIntersection::VERTEXA && Results[0].IndexA == IndexA) {
			OverlapState = 4;
			return;
		}
		result.Type = phPolyIntersection::VERTEXA;
		result.IndexA = IndexA;
		NumResults++;
	} else {
		if (NumResults > 0 && Results[0].Type == phPolyIntersection::VERTEXB && Results[0].IndexB == IndexB) {
			OverlapState = 4;
			return;
		}
		result.Type = phPolyIntersection::VERTEXB;
		result.IndexB = IndexB;
		NumResults++;
	}
}

// 0x005D2EC0
void SetSingleResult(int type)
{
	Results[0].Type = type;
	Results[0].IndexA = IndexA;
	Results[0].IndexB = IndexB;
}

void AddVertex(bool ofB);	// 0x005D2E30, not exact yet: docs/wip/polyintersect.cpp


// 0x005D2EE0
void AddAllVertices(bool ofB)
{
	if (!ofB) {
		for (IndexA = 0; IndexA < NumA; IndexA++)
			AddVertex(false);
	} else {
		for (IndexB = 0; IndexB < NumB; IndexB++)
			AddVertex(true);
	}
}

// 0x005D2F40
void AddOtherVertex()
{
	AddVertex(MovesA);
}

// 0x005D2F50
void AddMovingVertex()
{
	AddVertex(!MovesA);
}

// 0x005D2F70
int phIntersectPolygons(int numA, const Vector2 *pointsA, int numB, const Vector2 *pointsB, phPolyIntersection *results)
{
	PointsA = pointsA;
	PointsB = pointsB;
	NumA = numA;
	NumLeftA = numA;
	NumB = numB;
	NumLeftB = numB;
	Results = results;
	ComputeEdges(numA, pointsA, EdgesA, OffsetsA);
	ComputeEdges(numB, pointsB, EdgesB, OffsetsB);
	MovesA = false;
	NumSteps = (numB + numA) * 2;
	NumResults = 0;
	IndexA = 0;
	IndexB = 0;
	OtherNextDistance = ComputeDistance(pointsA[1], EdgesB[0], OffsetsB[0]);
	NextDistance = ComputeDistance(pointsB[1], EdgesA[0], OffsetsA[0]);
	OtherDistance = ComputeDistance(pointsA[0], EdgesB[0], OffsetsB[0]);
	Distance = ComputeDistance(pointsB[0], EdgesA[0], OffsetsA[0]);
	if (NextDistance >= 0.0f) {
		if (OtherNextDistance < 0.0f) {
			if (OtherDistance > 0.0f && Distance < 0.0f) {
				if (NextDistance == 0.0f) {
					OverlapState = 3;
				} else {
					OverlapState = 2;
					AddCrossing();
				}
			} else {
				OverlapState = 0;
			}
		} else {
			if (NextDistance < Distance) {
				OverlapState = 0;
			} else if (OtherNextDistance < OtherDistance) {
				OverlapState = 0;
				SwapPolygons();
			} else {
				OverlapState = 0;
			}
		}
	} else if (OtherNextDistance >= 0.0f) {
		if (OtherDistance < 0.0f && Distance > 0.0f) {
			if (OtherNextDistance == 0.0f) {
				OverlapState = 3;
			} else {
				OverlapState = 2;
				AddCrossing();
			}
		} else {
			OverlapState = 0;
		}
		NextDistance = OtherNextDistance;
		Distance = OtherDistance;
		MovesA = true;
	} else {
		OverlapState = 1;
		if (OtherDistance < OtherNextDistance) {
			NextDistance = OtherNextDistance;
			Distance = OtherDistance;
			MovesA = true;
		}
	}
	for (;;) {
		switch (OverlapState) {
		case 0:
		{
			bool isNearing = NextDistance < Distance;
			for (;;) {
				if (--NumSteps <= 0) {
					AddAllVertices(MovesA);
					OverlapState = 4;
					break;
				}
				Advance();
				Distance = NextDistance;
				UpdateNextDistance();
				if (NextDistance < 0.0f) {
					UpdateOtherDistance();
					UpdateOtherNextDistance();
					if (OtherDistance >= 0.0f) {
						isNearing = false;
						SwapPolygons();
					} else {
						if (OtherNextDistance <= 0.0f) {
							if (OtherNextDistance == 0.0f)
								OverlapState = 3;
							else
								OverlapState = 1;
						} else {
							OverlapState = 2;
							if (Distance > 0.0f)
								AddCrossing();
							else
								AddMovingVertex();
						}
						SwapPolygons();
						break;
					}
				} else if (isNearing) {
					if (NextDistance >= Distance) {
						OverlapState = 4;
						if (NextDistance == Distance)
							SetSingleResult(-1);
						else
							SetSingleResult(MovesA ? -2 : -3);
						break;
					}
				} else {
					isNearing = NextDistance < Distance;
				}
			}
			break;
		}
		case 1:
			for (;;) {
				if (--NumSteps <= 0) {
					AddAllVertices(!MovesA);
					OverlapState = 4;
					break;
				}
				Advance();
				Distance = NextDistance;
				UpdateOtherNextDistance();
				if (OtherNextDistance >= 0.0f) {
					UpdateOtherDistance();
					OverlapState = 0;
					SwapPolygons();
					break;
				}
				UpdateNextDistance();
				if (NextDistance < 0.0f)
					continue;
				UpdateOtherDistance();
				if (OtherDistance > 0.0f) {
					if (NextDistance == 0.0f) {
						OverlapState = 3;
					} else {
						OverlapState = 2;
						AddCrossing();
					}
					break;
				}
				if (OtherDistance == 0.0f) {
					if (NextDistance > 0.0f) {
						OverlapState = 2;
						AddOtherVertex();
						break;
					}
				} else {
					OverlapState = 0;
					break;
				}
			}
			break;
		case 2:
			Advance();
			while (OverlapState != 4) {
				Distance = NextDistance;
				UpdateNextDistance();
				if (NextDistance < 0.0f) {
					UpdateOtherNextDistance();
					if (OtherNextDistance > 0.0f) {
						if (Distance > 0.0f) {
							UpdateOtherDistance();
							AddCrossing();
						} else {
							AddMovingVertex();
						}
					} else {
						OverlapState = 3;
					}
					SwapPolygons();
					break;
				}
				Advance();
			}
			break;
		case 3:
			Advance();
			while (OverlapState != 4) {
				Distance = NextDistance;
				UpdateOtherNextDistance();
				AddMovingVertex();
				if (OverlapState == 4)
					break;
				if (OtherNextDistance >= 0.0f) {
					OverlapState = 2;
					SwapPolygons();
					break;
				}
				UpdateNextDistance();
				if (NextDistance > 0.0f) {
					OverlapState = 2;
					if (Distance < 0.0f) {
						UpdateOtherDistance();
						AddCrossing();
					}
					break;
				}
				Advance();
			}
			break;
		case 4:
			return NumResults;
		}
	}
}

