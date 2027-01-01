// The class name mcTrainController and its method UpdateMotion are in a message of the exe; the other names are ours, and so is the name of the file.
#ifndef MCAI_TRAINCONTROLLER_H
#define MCAI_TRAINCONTROLLER_H

#include "atl/array.h"
#include "vector/vector3.h"

class mcTrain;
struct aiRail;

// A rail of a track.
class mcTrackPiece {
public:
	mcTrackPiece();                                      // 0x004F9AB0

	void Reset();                                        // 0x004E5AD0, merged with others
	void Set(aiRail *rail, mcTrackPiece *previous, mcTrackPiece *next);	// 0x004F9A10
	const Vector3 &GetStart() const;                     // 0x004F9A30
	const Vector3 &GetEnd() const;                       // 0x004F9A50

	aiRail *Rail;                                        // +0x00
	mcTrackPiece *Previous;                              // +0x04
	mcTrackPiece *Next;                                  // +0x08
};

// The next rail after one, or 0.
aiRail *GetNextRail(const aiRail *rail);                 // 0x004F9A70

// The rails that a train drives on, one after the other.
class mcTrainTrack {
public:
	void Init(aiRail *first);                            // 0x004F9C00
	mcTrackPiece *GetPiece(int index);                   // 0x004F9AC0
	aiRail *GetRail(int index);                          // 0x004F9AD0
	int FindNearest(const Vector3 &position);            // 0x004F9AE0

	atArray<mcTrackPiece> Pieces;
};

// A place on a track.
class mcTrackPosition {
public:
	enum { MOVE_END, MOVE_SAME, MOVE_NEXT, MOVE_LAST };	// what Move returns

	mcTrackPosition();                                   // 0x004F97A0

	void Set(mcTrackPiece *piece, float part);           // 0x004F97C0
	int Move(float distance);                            // 0x004F98D0
	void GetPosition(Vector3 &position) const;           // 0x004F9A00
	void GetPosition(float part, Vector3 &position) const;	// 0x004F9810

	float Part;                                          // +0x00, of the piece, 0 to 1
	float InvLength;                                     // +0x04
	Vector3 CurveA;                                      // +0x08, the position is a polynomial of the third degree
	Vector3 CurveB;                                      // +0x14
	mcTrackPiece *Piece;                                 // +0x20
};

// Moves a train along its track, and stops it at the stations.
class mcTrainController {
public:
	enum { STATE_WAITING, STATE_DRIVING, STATE_STOPPING };

	mcTrainController() {}

	void Init(mcTrain *train, mcTrainTrack *track);      // 0x004F94F0
	void SetPosition(const Vector3 &position);           // 0x004F95B0
	void SetMaxSpeed(float speed) { MaxSpeed = speed; }
	void Update();                                       // 0x004F96A0

private:
	void UpdateSpeed(float seconds);                     // 0x004F9040
	mcTrackPiece *FindPiece(const Vector3 &position);    // 0x004F9080
	bool IsWaitOver();                                   // 0x004F90B0
	void StartWait();                                    // 0x004F90D0
	void PlaceSegments();                                // 0x004F90E0
	void TurnSegments();                                 // 0x004F9130
	void UpdateSounds();                                 // 0x004F9220
	void UpdateVelocities();                             // 0x004F9250
	void SetState(int state);                            // 0x004F92F0
	void StopAt(const Vector3 &position);                // 0x004F9320
	bool Move(float seconds);                            // 0x004F93F0
	void UpdateMotion(float seconds);                    // 0x004F9560
	void Drive();                                        // 0x004F9670

	mcTrain *Train;                                      // +0x00
	mcTrainTrack *Track;                                 // +0x04
	float Speed;                                         // +0x08
	float MaxSpeed;                                      // +0x0C
	float NormalAcceleration;                            // +0x10
	float Acceleration;                                  // +0x14, less than 0 to brake
	int State;                                           // +0x18
	bool Forward;                                        // +0x1C
	Vector3 StopPosition;                                // +0x20
	float BrakeDistance;                                 // +0x2C
	float WaitEnd;                                       // +0x30
	float WaitTime;                                      // +0x34

public:
	atArray<mcTrackPosition> Positions;                  // +0x38, of each segment
	mcTrackPosition Back;                                // +0x40, behind the last one
};

#endif
