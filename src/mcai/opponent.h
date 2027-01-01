// The file name is opponent.cpp. aiOpponent and Init are in its messages, the names of the settings in FileIO. The other names are ours,
// some of them the same as in mcaudio/mcgame.h.
#ifndef MCAI_OPPONENT_H
#define MCAI_OPPONENT_H

#include "data/fileio.h"
#include "mcai/drivegoal.h"
#include "mcgame/racer.h"

class aiBrain;
class aiCarStuck;
struct mcRaceOpponent;

// A place on the road that opponents keep away from, a guess: an obstacle that is not a car.
class aiOpponentObstacle : public aiObstacle {
public:
	aiOpponentObstacle()
	{
		Matrix.Identity();
		Size.Zero();
	}

	virtual const Matrix34 &GetObstacleMatrix() { return Matrix; }
	virtual const Vector3 &GetVelocity() { return Velocity; }
	virtual float GetSize(Vector2 &size)
	{
		size = Size;
		return sqrtf(Size.y + Size.x);
	}
	virtual int Virtual14() { return 7; }

	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }	// merged by LINK with the one of phInst

	Matrix34 Matrix;                                     // +0x10
	Vector2 Size;                                        // +0x40
	Vector3 Velocity;                                    // +0x48
};

// The obstacles near the way of an opponent.
struct aiObstacleList {
	enum { MaxObstacles = 24 };

	int Count;                                           // +0x00
	aiObstacle *Obstacles[MaxObstacles];                 // +0x04
	float Times[MaxObstacles];                           // +0x64, when the car gets there
};

// Someone who races against the players, driven by the computer.
class aiOpponent : public parFileIO, public mcRacer {
public:
	enum { KIND_RACE, KIND_OPPONENT, KIND_HOOKMAN, KIND_COP, KIND_CTF, KIND_DETONATE };
	enum { NumPathPoints = 12 };

	aiOpponent();
	virtual ~aiOpponent();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/ai"; }
	virtual const char *GetClassName() { return "global"; }

	virtual int Virtual14() { return 1; }
	virtual void Reset();

	bool Init(int index, const char *name, const mcRaceOpponent *data, int paint, bool useResources);
	void Update();
	void UpdateBeforeStart();
	void Respawn();                                      // with a repaired car
	float GetInitialSpeed() const { return InitialSpeed; }


	int Unknown40[4];
	short Index;                                         // +0x050
	bool Enabled;                                        // +0x052, not with DisabledAtStart
	aiCarStuck *Stuck;                                   // +0x054
	aiBrain *Brain;                                      // +0x058
	float UseEarlyStart;                                 // +0x05C
	bool Unknown60;                                      // +0x060, stays on the road, a guess
	int Kind;                                            // +0x064
	float Radius;                                        // +0x068, of the bound of the car
	float Radius2;                                       // +0x06C
	float HalfWidth;                                     // +0x070
	float HalfLength;                                    // +0x074
	aiDriveGoal Goal;                                    // +0x078
	Vector3 Velocity;                                    // +0x0B0
	float Speed;                                         // +0x0BC
	Vector3 Direction;                                   // +0x0C0, where the car drives, without height
	float InitialSpeed;                                  // +0x0CC
	int Teleports;                                       // +0x0D0, how often it was put back on its route
	int NewTeleports;                                    // +0x0D4, since the last checkpoint
	Vector3 Path[NumPathPoints];                         // +0x0D8, the way of the car to its goal
	Vector3 PathDirections[NumPathPoints];               // +0x168
	aiObstacleList Nearby;                               // +0x1F8
	aiObstacleList InWay;                                // +0x2BC, those of them that the car has to drive around
	bool HasTrailer;                                     // +0x380, InWay has the next two
	aiOpponentObstacle Truck;                            // +0x384, a truck with a trailer that turns counts as two obstacles
	aiOpponentObstacle Trailer;                          // +0x3D8

	static float PassingMargin;
	static float ObstructionMargin;
	static int MaxRecursion;
	static float MinTurnSpeed;                           // these three in miles per hour
	static float MaxTurnSpeed;
	static float MaxLinearSpeed;

private:
	void ApplyFriction();
	void UpdateInput();
	void CountTeleports();
	void UpdateBrain();
	void TurnInPlace();
	float GetTurnSpeed(float radius);                    // how fast the car can drive a circle
	void BackToLine();
	float FUN_004b09b0(float radius, float distance);    // the speed now, to be slow enough at the turn
	float GetCornerSpeed(const Vector3 &direction);
	void UpdateStuck();

	// These are in obstacles.cpp.
	void FindObstacles();                                // 0x004C0630
	void AvoidObstacles();                               // 0x004C0B60
	int FindPathPoint(const Vector3 &position);
	float GetPathDistance(const Vector3 &position);
	bool SplitTruck(aiObstacle *obstacle, const Vector3 &direction, float time);
	aiObstacle *FindObstacle(const Vector3 &from, const Vector3 &to, float margin, int except);
	void FindWay(const Vector3 &position, const Vector3 &direction, int obstacle, const Vector3 &nearCorner, const Vector3 &farCorner, bool left, float cost);
};

#endif
