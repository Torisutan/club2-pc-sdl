// mcPedMover and UpdateControlled are in a message of the exe. The other names are ours.
#ifndef MCPED_PEDMOVER_H
#define MCPED_PEDMOVER_H

#include "mcped/pedpath.h"
#include "vector/vector3.h"

struct aiRail;
class Matrix34;
class mcPed;
class phPolygon;

// Moves a person along the rails of the sidewalks, or on the way that a race gives it. Between two nodes the way is a cubic curve:
// ((A * t + B) * t + Tangent) * t + Start, with t from 0 to 1.
class mcPedMover {
public:
	mcPedMover();
	~mcPedMover();

	void SetControlled(mcControlledPed *controlled);
	void Remove();
	void RemoveControlled();
	bool Start(unsigned short rail, float part);         // somewhere on a rail
	bool StartControlled(mcControlledPed *controlled);
	bool CanRecover() const { return Path.CanRecover(); }
	float GetPart() const { return Part; }
	void SkipStart();                                    // goes to the place where the race begins

	// One for each thing that a person can do.
	void UpdateWaiting();                                // until it may cross the street
	void UpdateScared();
	int UpdateIdle();                                    // 0 while it waits, 1 when the time is over, -1 if there is no time
	void UpdateWalking();
	void UpdateJumping();
	void UpdateReturning();
	void UpdateControlled();

	void TurnAround();
	void StartReturn(const Vector3 &position, const Vector3 &direction);	// goes back to its way after it had to jump

private:
	void ForgetGround();
	aiRail *ChooseNextRail(aiRail *rail);
	void InitCurve();                                    // along the rail
	void InitCurve(const Vector3 &from, const Vector3 &fromDirection, const Vector3 &to, const Vector3 &toDirection);
	void Evaluate(float t, Vector3 &position, Vector3 &direction);
	void EvaluateFlat(float t, Vector3 &position, Vector3 &direction);	// leaves the heights alone
	void UpdateMatrix();
	void Avoid(float part, float distance, const Matrix34 &matrix);	// what is in the way
	bool FindGround(Vector3 &position);

public:
	mcPed *Ped;                                          // +0x00

private:
	float WantedOffset;                                  // +0x04, 0
	float Offset;                                        // +0x08, how far it walks beside the middle of the way
	short Backward;                                      // +0x0C, from the end of the rails to their start
	short Flat;                                          // +0x0E, both ends of the curve have the same height
	aiRail *Rail;                                        // +0x10
	aiRail *NextRail;                                    // +0x14
	unsigned short StartNode;                            // +0x18
	unsigned short EndNode;                              // +0x1A
	float Length;                                        // +0x1C, of the curve
	Vector3 CurveStart;                                  // +0x20
	Vector3 CurveTangent;                                // +0x2C
	Vector3 CurveA;                                      // +0x38
	Vector3 CurveB;                                      // +0x44

public:
	float Part;                                          // +0x50, of the curve that is behind it
	Vector3 Position;                                    // +0x54, on the curve
	Vector3 Direction;                                   // +0x60
	Vector3 Side;                                        // +0x6C, how far it is from the curve
	float InvSpeed;                                      // +0x78, the parts of the curve in a meter
	float Speed;                                         // +0x7C, in meters per second
	float IdleTime;                                      // +0x80, what is left of the time at a node
	mcPedPath Path;                                      // +0x84

private:
	const phPolygon *Ground;                             // +0xA4, the polygon it was on
	const Vector3 *GroundVertices;                       // +0xA8
};

#endif
