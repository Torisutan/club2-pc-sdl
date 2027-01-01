// aiRaceLine and its methods Drifts, OutOfCorridor200 and DistanceFromSegment are in the messages of the exe, and so are Ci, Co, No, pC and
// pNTurn (with m_ before them); vp, vn, up and un are in those of aiBrain. The other names are ours.
#ifndef MCAI_RACELINE_H
#define MCAI_RACELINE_H

#include "mcai/drivegoal.h"
#include "mcai/steersphere.h"

class mcCar;

// The best way through the next places that an opponent drives through: from the car round the corner at Place to the place after it.
// The road has an inner and an outer side at each place, i and o. The curve is a circle; a radius less than 0 turns to the other side.
class aiRaceLine {
public:
	aiRaceLine();                                        // 0x004B7780

	bool IsValid() const { return Valid; }
	void Clear();
	void GetGoal(aiDriveGoal &goal);
	bool TakeUnknown3C();
	// The place next to go through, and the ways from the last place to it (vp) and from it to the one after (vn), with their directions.
	void FUN_004b77c0(const Vector3 &position, const Vector3 &direction, float speed, float handbrakeEarlyTime, const Vector2 &vp,
		const Vector2 &up, float lastRadius, int lastType, const aiSteerPlace &place, int type, const Vector2 &vn,
		const Vector2 &un, float nextRadius, int nextType, bool hasLast, bool hasNext, float height, mcCar *car);
	void FUN_004b5300(const Vector2 &vn, const Vector2 &un, float radius, int type);	// the place after those
	void FUN_004b5610();                                 // the sides of the road
	bool FUN_004b71d0();
	void FUN_004b73f0();                                 // the next places are almost in a line, a guess
	bool FUN_004b74e0();
	bool FUN_004b99e0();
	void FUN_004b53b0(Vector3 &position, const Vector3 &from);	// a point on the way through the corner
	float GetDistance(const Vector3 &position);          // 0x004B7A00, "DistanceFromSegment"
	bool FUN_004b7b00(Vector3 &direction, const Vector3 &position);	// from the position back to the line, a guess

private:
	float GetNextCos(const Vector3 &direction) const { return un.Dot(direction); }	// of the angle to the way after the corner
	void FindStraight(float handbrakeEarlyTime);
	void GetCenter(Vector3 &center, float radius);
	void DrawCircle(float radius, const Vector3 &tangent);	// the drawing is not in the exe, a guess
	float LimitRadius(float radius);
	float GetReturnRadius(float distance, float cosine);
	bool IsOutside(const Vector3 &farEnd, const Vector3 &corner, const Vector3 &position);
	void UpdateUnknown3C();
	bool DistanceFromSegment(const Vector3 &position, const Vector3 &outer, const Vector3 &inner, const Vector3 &nextOuter,
		const Vector3 &nextInner, float &distance);
	bool SetCurve(float radius, bool limit);
	bool FindFreeRadius(float &radius, bool left);
	void OutOfCorridor200(float &radius, Vector3 &center, bool &inside, bool &outside);
	void FindCorridor(bool &innerFound, float &innerRadius, Vector3 &innerTangent, bool &outerFound, float &outerRadius,
		Vector3 &outerTangent);
	void Drifts(bool &innerFound, float &innerRadius, bool &outerFound, float &outerRadius);
	bool ChooseCurve();
	bool FUN_004b88b0();
	bool FUN_004b88f0();
	bool FUN_004b8a60();
	bool FUN_004b8ab0();
	bool FUN_004b8ad0();
	bool FUN_004b8b30();
	void FUN_004b8520();
	void FUN_004b8ee0(float radius, bool drifts, float driftRadius, bool limit);
	bool FUN_004b9550();

public:
	bool Valid;                                          // +0x000
	aiDriveGoal Goal;                                    // +0x004
	bool Unknown3C;                                      // +0x03C
	Vector3 Position;                                    // +0x040, of the car
	Vector3 Direction;                                   // +0x04C
	float Speed;                                         // +0x058
	mcCar *Car;                                          // +0x05C
	bool HasLast;                                        // +0x060
	bool HasNext;                                        // +0x061
	Vector3 vp;                                          // +0x064
	Vector3 up;                                          // +0x070
	float LastRadius;                                    // +0x07C
	int LastType;                                        // +0x080, as aiSteerSphere::Type
	aiSteerPlace Place;                                  // +0x084
	int Type;                                            // +0x09C
	Vector3 vn;                                          // +0x0A0
	Vector3 un;                                          // +0x0AC
	float NextRadius;                                    // +0x0B8
	int NextType;                                        // +0x0BC
	bool HasThird;                                       // +0x0C0, the place after the next
	bool ThirdSameTurn;                                  // +0x0C1, the way turns to the same side there
	float ThirdCos;                                      // +0x0C4
	Vector3 vt;                                          // +0x0C8
	Vector3 ut;                                          // +0x0D4
	float ThirdRadius;                                   // +0x0E0
	int ThirdType;                                       // +0x0E4
	Vector3 Ci;                                          // +0x0E8, the corner
	Vector3 Co;                                          // +0x0F4
	Vector3 Ni;                                          // +0x100, at the next place
	Vector3 No;                                          // +0x10C
	Vector3 Ti;                                          // +0x118, at the third place
	Vector3 To;                                          // +0x124
	Vector3 Pi;                                          // +0x130, at the last place
	Vector3 Po;                                          // +0x13C
	Vector3 pP;                                          // +0x148, across the way before the corner, to the inner side
	Vector3 pN;                                          // +0x154, the same after it
	Vector3 pNTurn;                                      // +0x160, at the next place
	Vector3 pT;                                          // +0x16C
	Vector3 pC;                                          // +0x178, at the corner
	Vector3 NiFar;                                       // +0x184, twice as far from the corner
	Vector3 NoFar;                                       // +0x190
	Vector3 PiFar;                                       // +0x19C
	Vector3 PoFar;                                       // +0x1A8
	bool Left;                                           // +0x1B4, the way turns left, or right: a guess
	float TurnCos;                                       // +0x1B8, 1 if it goes straight on
	bool OuterFound;                                     // +0x1BC, the curve that touches the outer side before the corner
	float OuterRadius;                                   // +0x1C0
	bool InnerFound;                                     // +0x1C4, the inner side
	float InnerRadius;                                   // +0x1C8
	bool CornerFound;                                    // +0x1CC, the curve through the inner corner
	float CornerRadius;                                  // +0x1D0
	bool ExitFound;                                      // +0x1D4, the curve that touches the outer side after the corner
	float ExitRadius;                                    // +0x1D8
	bool OuterDrifts;                                    // +0x1DC, how to turn when it drifts out of the road
	float OuterDriftRadius;                              // +0x1E0
	bool InnerDrifts;                                    // +0x1E4
	float InnerDriftRadius;                              // +0x1E8
	float IdealRadius;                                   // +0x1EC
	float IdealDistance;                                 // +0x1F0, from the car to where the ideal turn begins
	float CurveRadius;                                   // +0x1F4, the one that it takes
	float Height;                                        // +0x1F8

private:
	static const float MaxCurvature;                     // 0x006437B8, of a drift
	static const float SlightTurnCos;
	static const float MinTurnRadius;
};

#endif
