// The file name is railnetwork.cpp. aiRailNetwork and aiRouter are in the messages of the exe; the other names are ours. Only what
// other files use is declared.
#ifndef MCAI_RAILNETWORK_H
#define MCAI_RAILNETWORK_H

#include "atl/array.h"
#include "data/base.h"
#include "vector/vector2.h"
#include "vector/vector3.h"

class FeedRoadManager;
class aiTrafficControl;
class aiTrafficLight;
class aiWaitNode;
class Matrix34;
class datBaseTokenizer;
class datTagFile;
class phInst;

// A length in steps of 0.1. Our name.
struct aiShortLength {
	float Get() const { return Value * 0.1f; }
	void Set(float length) { Value = (short)(length * 10.0f); }
	float Add(float length) { Value += (short)(length * 10.0f); return Get(); }

	short Value;
};

// A piece of a rail, from one node to another. A road has several of them, one after the other and side by side.
struct aiRail {
	enum { FLAG_FLAT = 2, FLAG_4 = 4, FLAG_SIDEWALK = 8, FLAG_TURN_LEFT = 0x10, FLAG_TURN_RIGHT = 0x20, FLAG_MERGE = 0x40, FLAG_CURVE = 0x80 };	// flat is a guess, the other one is for people, not for cars

	unsigned short StartNode;                            // +0x00
	unsigned short EndNode;                              // +0x02
	short SpeedLimit;                                    // +0x04, times 10
	aiShortLength Occupied;                              // +0x06, times 10, how much of the length the people on it take, a guess
	short Length;                                        // +0x08, times 10
	short Width;                                         // +0x0A, times 10
	unsigned short Left;                                 // +0x0C, the rails beside it, 0xffff for none, a guess
	unsigned short Right;                                // +0x0E
	unsigned short Road;                                 // +0x10
	unsigned char Flags;                                 // +0x12
};

struct aiRailNode {
	enum { FLAG_WAIT = 1, FLAG_CROSSING = 4, FLAG_MARKED = 8 };	// the first: people wait here to cross the street; the second: there is an aiWaitNode for it. Guesses.

	Vector3 Position;                                    // +0x00
	Vector3 Direction;                                   // +0x0C
	unsigned short FirstRail;                            // +0x18
	unsigned char NumRails;                              // +0x1A
	unsigned char Flags;                                 // +0x1B
};

struct aiRoadPoint {
	void Load(datTagFile &file);                         // 0x004FFCC0

	Vector3 Position;                                    // +0x00
	short Unknown0C;
	short Unknown0E;
};

// A road or an intersection.
struct aiRoad {
	aiRoad();                                            // 0x004FFAA0
	~aiRoad();                                           // 0x004FFAF0

	bool Load(datTagFile &file, short version);          // 0x00500300
	void Reset();                                        // 0x00500570
	float GetRadius() const { return LeftRadius; }       // our name
	void SetEllipse(const Vector3 &center, const Vector3 &direction, float leftRadius, float rightRadius);	// 0x004FFC50
	bool IsIntersection() const { return Type == TYPE_INTERSECTION; }	// our name
	bool IsNode() const { return Type == TYPE_INTERSECTION || Type == TYPE_FREEWAY; }

	enum { TYPE_ROAD, TYPE_INTERSECTION, TYPE_FREEWAY = 3, TYPE_RAILROAD };

	enum { FLAG_VISITED = 1, FLAG_CLOSED = 2, FLAG_4 = 4, FLAG_PEDS = 8 };	// a guess, the last one: closed for cars forever

	bool HasRails() const;                               // 0x00500290
	bool HasRail(const aiRail *rail) const;              // 0x004FFB30
	bool IsPedOnly() const;                              // 0x004FFD80, sidewalks but no rails for cars
	void SetFlag(int flag);                              // 0x00500500
	void ClearFlag(int flag);                            // 0x00500530
	void SetTrafficDensity(float density);               // 0x005002D0
	void LimitTrafficDensity(float density);             // 0x005002E0
	int FindLongestRail();                               // 0x004FFDC0, 0xffff without one
	// 0x004FFF90: 1 if the position is behind a curb, 2 if it is more than 2 behind it, else 0. from and to are the piece of the curb.
	int FindCurb(const Vector3 &position, Vector3 &from, Vector3 &to, float &distance) const;
	int FindCurb(const Vector3 &position) const;         // 0x00500580
	bool HasRoom() const;                                // 0x004FFB80, for one more car
	float GetCapacity(const aiRail *rail) const;         // 0x004FFBA0, the length of vehicles that should be on it, a guess
	void Enter(float length);                            // 0x004FFBC0, a vehicle of this length
	void Leave(float length);                            // 0x004FFBD0

	char *Name;                                          // +0x00
	unsigned char Hood;                                  // +0x04, the part of the city
	unsigned char Type;                                  // +0x05
	unsigned char Flags;                                 // +0x06
	unsigned char NumNeighbors;                          // +0x07
	unsigned char NumRails;                              // +0x08
	Vector2 Center;                                      // +0x0C, x and z
	Vector2 Direction;                                   // +0x14
	float LeftRadius;                                    // +0x1C
	float RightRadius;                                   // +0x20
	float TrafficDensity;                                // +0x24
	float Occupied;                                      // +0x28, the length of the vehicles on it
	float Capacity;                                      // +0x2C, how long they should be
	float PedestrianDensity;                             // +0x30
	unsigned short *Rails;                               // +0x34
	unsigned short *Neighbors;                           // +0x38
	unsigned short NumPoints[2];                         // +0x3C, of the curb on each side
	aiRoadPoint *Points[2];                              // +0x40

private:
	void SetHood(const char *name);                      // 0x00500210
	void UpdateCapacity();                               // 0x004FFC00
	void CloseRails();                                   // 0x004FFD00
	void OpenRails();                                    // 0x004FFD40
};

// Something that moves on the roads. It is in the list of the piece of the grid where it is.
class aiObstacle {
public:
	aiObstacle();                                        // 0x004FCCD0
	virtual ~aiObstacle();                               // 0x004FCCF0

	virtual const Matrix34 &GetObstacleMatrix() = 0;
	virtual const Vector3 &GetVelocity() = 0;
	virtual float GetSize(Vector2 &size) = 0;
	virtual phInst *Virtual10() { return 0; }
	virtual int Virtual14() = 0;

	// If a car that drives this way comes closer than the margin. Gets the time until then too, from 0 to 1. A guess.
	bool IsInTheWay(const Vector3 &from, const Vector3 &direction, float distance, const Vector3 &velocity, float margin, float *time);	// 0x004FCD00
	// The corners after this time, as someone sees them who drives in this direction: near left, far left, near right, far right.
	void GetCorners(float time, const Vector3 &direction, float margin, Vector3 &nearLeft, Vector3 &farLeft, Vector3 &nearRight, Vector3 &farRight);	// 0x004FCFB0

	unsigned short Cell;                                 // +0x04, 0xffff in no list
	aiObstacle *Previous;                                // +0x08
	aiObstacle *Next;                                    // +0x0C
};

// The things on the road, by where they are.
class aiObstacleGrid {
public:
	aiObstacleGrid();                                    // 0x004FB090
	~aiObstacleGrid();                                   // 0x004FB0B0

	void Init(const Vector2 &min, const Vector2 &max);   // 0x004FB150
	unsigned short FindCell(int &column, int &row, const Vector3 &position);	// 0x004FB2C0, 0xffff outside
	void Remove(aiObstacle *obstacle);                   // 0x004FB9A0
	unsigned short GetCell(const Vector3 &position);     // 0x004FBA10, 0xffff outside
	void GetNeighbors(unsigned short cell, aiObstacle **lists);	// 0x004FB380, the lists of the cell and those around it, 9
	aiObstacle *GetFirst(unsigned short cell);           // 0x004FB360
	void Update(aiObstacle *obstacle);                   // 0x004FBA30, moves it to another list if it has to
	void GetNeighborsAhead(unsigned short cell, const Vector3 &direction, aiObstacle **lists);	// 0x004FB740, 9 lists, the cells around one that is farther in this direction
	void GetCellsAhead(unsigned short cell, const Vector3 &direction, aiObstacle **lists);	// 0x004FB450, the lists of the cell and those in front of it, 9
	void GetCellsAhead(unsigned short cell, const Vector3 &position, float distance, const Vector3 &direction, aiObstacle **lists);	// 0x004FB580, only up to this distance
	void GetMoreNeighborsAhead(unsigned short cell, const Vector3 &direction, aiObstacle **lists);	// 0x004FB870, those around it and three more in this direction, 12
	void Draw();                                         // empty
	void FUN_004fba90();                                 // walks through all lists and does nothing

private:
	int NumColumns;                                      // +0x00, 20 m each
	int NumRows;                                         // +0x04
	int NumCells;                                        // +0x08
	Vector2 Min;                                         // +0x0C
	Vector2 Max;                                         // +0x14
	aiObstacle **Cells;                                  // +0x1C
};

// Finds the way. It has the roads of each cell of a grid, and for each pair of roads which one is the next on the way.
class aiRouter {
public:
	aiRouter();                                          // 0x00500ED0
	~aiRouter();                                         // 0x00500F30

	float FindDistance(const aiRail *rail, const Vector3 &position); // 0x005006C0
	unsigned short FindRail(const Vector3 &position, float maxDist); // 0x004FF440, 0xffff without one
	// The first roads of the way from a place, or from one road, to another road. 0xffff without one. Our names.
	bool FindFirstRoads(const Vector3 &position, unsigned short to, unsigned short &first, unsigned short &second, unsigned short &third);	// 0x004FF890
	// Starts with the neighbor in this direction.
	bool FindFirstRoads(const Vector3 &position, const Vector3 &direction, unsigned short to, unsigned short &first, unsigned short &second,
		unsigned short &third);                              // 0x004FF8F0
	bool FindNextRoads(unsigned short from, unsigned short to, unsigned short &first, unsigned short &second);	// 0x004FF170
	unsigned short FindNextRoad(unsigned short from, unsigned short to);	// 0x004FF110
	unsigned short FindRoad(const Vector3 &position, bool sidewalks, bool railroads, float maxDist);	// 0x004FF6B0, 0xffff without one. Our name.
	bool FindNodes(const Vector3 &from, const Vector3 &to, unsigned short *nodes);	// 0x00500CB0, the way between two places, with 0xffff at the end. Our name.
	bool FindNextRail(unsigned short from, const Vector3 &position, unsigned short *rail);	// 0x00500610, the way to the position, a guess
	unsigned short RunningOnRail(const Vector3 &position, float maxDist);	// 0x004FF2E0, a railroad near the position, a guess
	bool Load(datTagFile &file);                         // 0x00501010
	int FindRoads(const Vector3 &position, unsigned short *roads, int maxRoads);	// 0x00500820, returns how many. Our name.

	Vector3 Min;                                         // +0x00, the corner of the map
	Vector3 Max;                                         // +0x0C, a guess
	Vector3 Unknown18;
	int CellSize;                                        // +0x24
	unsigned short NumColumns;                           // +0x28
	unsigned short NumRows;                              // +0x2A
	atArray<unsigned short> FirstRoads;                  // +0x2C, the index in CellRoads for each cell
	atArray<unsigned char> RoadCounts;                   // +0x34, for each cell
	int NumCellRoads;                                    // +0x3C
	unsigned short *CellRoads;                           // +0x40
	unsigned short NumRoads;                             // +0x44
	unsigned char **NextRoads;                           // +0x48, for each road half a byte for each other road: which neighbor is the next

	// For StartRoads and GetNextRoad.
	int RoadCount;                                       // +0x4C
	int RoadsDone;                                       // +0x50
	int RoadIndex;                                       // +0x54
	unsigned short *Way;                                 // +0x58, where the nodes go

private:
	bool IsInside(const Vector3 &position) const
	{
		if (position.x < Min.x || position.x >= Max.x || position.z < Min.z || position.z >= Max.z)
			return false;
		return true;
	}
	int GetCell(const Vector3 &position);                // 0x005005B0, -1 outside
	void StartRoads(const Vector3 &position);            // 0x00500DE0
	bool GetNextRoad(unsigned short &road);              // 0x00500740
	void ClearCells();                                   // 0x005007E0
	void Clear();                                        // 0x00500E40
	void SetNumCells(int count);                         // 0x00500F50
	void LoadCells(datTagFile &file);                    // 0x00500FC0
	void SetNextRoad(unsigned short from, unsigned short to, unsigned short next);	// 0x004FF080
	void FindNearRails(const Vector3 &position);         // 0x004FEAA0
	void FindWay(unsigned short rail, float distance);   // 0x004FEC40, recursive
	bool FindWay(unsigned short rail, const Vector3 &position, int maxBranches, float maxDistance);	// 0x004FEE60
	float FindWayDistance(const aiRail *rail, const Vector3 &position, int maxBranches, float maxDistance);	// 0x004FEF70
	// Changes nearest and road if one of the cell is nearer.
	void FindNearestRoad(const Vector3 &position, int cell, bool sidewalks, bool railroads, float &nearest, unsigned short &road);	// 0x004FF5A0
	// Starts with another road than this one.
	bool FindNextRoads(unsigned short from, unsigned short except, unsigned short to, unsigned short &first, unsigned short &second);	// 0x004FF1C0
	unsigned short FindRailAround(const Vector3 &position);	// 0x00500880, in the cells around it, 0xffff without one
};

// The roads of a city, as the traffic sees them.
class aiRailNetwork : public datBase {
public:
	aiRailNetwork();                                     // 0x004FAEA0
	virtual ~aiRailNetwork();                            // 0x004FAF60

	static aiRailNetwork *Get();                         // our name

	bool Load(const char *city, bool overrides, bool);   // 0x004FCC90
	void LoadTrafficControls();                          // 0x004FC2B0, the lights that the race changes
	void Update();                                       // 0x004FBAD0
	void Reset();                                        // 0x004FA270
	void Draw();                                         // empty

	void LimitTrafficDensity();                          // 0x004FA7A0, of all roads
	void SetTrafficDensity(int percent);                 // 0x004FA7E0, the limit

	aiRoad *GetRoad(int index);                          // 0x004F9E80
	aiTrafficLight *GetTrafficLight(int index);          // 0x004F9E90
	aiTrafficControl *GetTrafficControl(int index);      // 0x004F9EA0
	void SetWait(int node, bool wait);                   // 0x004FA230, people wait there to cross the street, a guess
	aiRailNode *GetNode(int index) { return &Nodes[index]; }
	aiRail *GetRail(int index) { return &Rails[index]; }
	aiRouter *GetRouter() { return Router; }
	aiRail *GetRails(int node, unsigned short &count);   // 0x004F9EB0
	aiRoad *FindNearestNeighbor(const aiRoad *road, const Vector3 &position, bool sidewalks);	// 0x004FA4C0
	float GetDistance(const aiRoad *road, const Vector3 &position, bool sidewalks);	// 0x004FA440, to the nearest rail
	bool IsNeighbor(const aiRoad *road, const aiRoad *other);	// 0x004FA310
	bool FindConnection(const aiRoad *from, const aiRoad *to, int *index);	// 0x004FA360, the index of a rail that goes on, or comes from there
	void GetPosition(const aiRail *rail, float part, Vector3 &position);	// 0x004FAA80
	void GetFlatPosition(const aiRail *rail, float part, Vector3 &position);	// 0x004FAB50, without the height, a guess
	int FindRail(const Vector3 &position);               // 0x004F9EE0, less than 0 without one
	int FindNearestRoad(const Vector3 &position);        // 0x004FBBE0, -1 without one
	float FindPart(int rail, const Vector3 &position);   // 0x004FACA0, the part of the rail that is the nearest one, 0 to 1
	void GetDirection(const aiRail *rail, float part, Vector3 &direction);	// 0x004FABF0, not normalized
	float GetDistance(int rail, const Vector3 &position);	// 0x004FA0F0, beside the rail it has a sign, before the start it is squared
	void GetCurve(const aiRail *rail, Vector3 &a, Vector3 &b);	// 0x004FA680, the first two terms of the polynomial for a position
	bool IsStart(const aiRailNode *node);                // 0x004FBDA0, no rail of the road ends there
	void SetNumPlayers(int count);                       // 0x004FBAC0
	void SetPlayer(int index, const Matrix34 &matrix, float speed);      // 0x004FBB20

	int GetIndex(const aiRoad *road) const	// not inlined at 0x004AAA80
	{
		int index = road - Roads;
		return index >= 0 && index < NumRoads ? index : 0xffff;
	}
	unsigned short GetIndex(const aiRailNode *node) const
	{
		int index = node - Nodes;
		return (unsigned short)(index >= 0 && index < NumNodes ? index : 0xffff);
	}
	int GetIndex(const aiRail *rail) const	// not inlined at 0x004E59F0
	{
		int index = rail - Rails;
		return index >= 0 && index < NumRails ? index : 0xffff;
	}

	enum { FLAG_LEFT_LANES = 1 };                        // which side of the street the cars are on, a guess

	char Unknown04[0x20];
	int Flags;                                           // +0x24
	short NumRoads;                                      // +0x28
	aiRoad *Roads;                                       // +0x2C
	short NumNodes;                                      // +0x30
	aiRailNode *Nodes;                                   // +0x34
	short NumRails;                                      // +0x38
	aiRail *Rails;                                       // +0x3C
	short NumTrafficLights;                              // +0x40
	aiTrafficLight *TrafficLights;                       // +0x44
	short NumTrafficControls;                            // +0x48
	aiTrafficControl *TrafficControls;                   // +0x4C
	atArray<short> RoadControls;                         // +0x50, the index in TrafficControls for each road, 0xff for none
	aiObstacleGrid *Obstacles;                           // +0x58
	aiRouter *Router;                                    // +0x5C
	FeedRoadManager *FeedRoads;                          // +0x60
	int Unknown64;
	short NumWaitNodes;                                  // +0x68
	aiWaitNode *WaitNodes;                               // +0x6C

private:
	void SetSpeedLimits(const aiRoad *road, float curveLimit, float limit);	// 0x004F9CF0
	void CreateObstacles();                              // 0x004F9DB0
	void InitRails();                                    // 0x004FA800, the lengths and the speed limits
	int FindRoadAt(const Vector3 &position);             // 0x004FBB50, only if it is within the radius
	void MarkCurves();                                   // 0x004FBC70
	void FindNeighbors();                                // 0x004FBD30, of the rails
	void MarkRoadsWithPeds();                            // 0x004FBD50
	void Test();                                         // 0x004FC5F0
	bool LoadOverridenRoad(datBaseTokenizer &tokenizer);	// 0x004FC130
	bool LoadRailNetworkOverrides(const char *city);     // 0x004FC480
	void SetRoadControls();                              // 0x004FC580
	bool LoadNetwork(const char *city, bool lights);     // 0x004FC600
};

// The distance without the height from a line. FLT_MAX if the height is more than 3 off, or beyond an end that does not count. Our name.
float FindLineDistance(const Vector3 &start, const Vector3 &end, const Vector3 &position, bool beforeStart, bool afterEnd);	// 0x004FA550

// The same for a rail. Our name.
float FindRailDistance(const aiRail *rail, const Vector3 &position, bool beforeStart, bool afterEnd);	// 0x004FAE60

extern aiRailNetwork *RAILNETWORK;

inline aiRailNetwork *aiRailNetwork::Get() { return RAILNETWORK; }
extern bool Unknown0069C7D4;                             // true from the countdown on

#endif
