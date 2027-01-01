// The file name is ambienttraffic.cpp. The class name is in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTTRAFFIC_H
#define MCAI_AMBIENTTRAFFIC_H

#include "atl/array.h"
#include "data/fileio.h"
#include "mcai/vehicledensity.h"
#include "mcgame/controlledambient.h"

class Vector3;
class aiAmbientVehicle;
class aiAmbientVehicleType;
class aiMergeMgr;
class aiObstacle;
struct aiRail;
struct aiRoad;
class mcRaceBase;

// The driver of a vehicle that the race brings with it.
class aiRaceVehicle {
public:
	enum {
		STATE_NONE,
		STATE_PLACED,
		STATE_WAITING,                                   // for a trigger
		STATE_ACTIVE,                                    // CONTROLLED_ACTIVE in a message; it goes on to one of the next two at once
		STATE_START,
		STATE_DRIVING,
		STATE_END,                                       // of the way, it goes on to one of the last ones
		STATE_LEAVE,                                     // it becomes a normal car of the traffic
		STATE_LEFT,
		STATE_STOPPED
	};

	aiRaceVehicle();                                     // 0x004F5560
	virtual ~aiRaceVehicle();                            // 0x004F5590
	virtual void Update();                               // 0x004F5720

	void Init(aiAmbientVehicle *vehicle, const mcControlledAmbient *ambient);	// 0x004F57E0
	void Reset();                                        // 0x004F5790
	void Trigger();                                      // 0x004F5660, lets it start if it waits for a trigger

	void SetAmbient(const mcControlledAmbient *ambient);
	void SetVehicle(aiAmbientVehicle *vehicle);
	void SetState(int state);
	bool Start();
	bool Place();
	bool IsAtEnd();
	void EndPath();
	void Leave();
	bool FindRail(int &rail, float maxDist);             // the nearest one, false if there is none

	aiAmbientVehicle *Vehicle;                           // +0x04
	const mcControlledAmbient *Ambient;                  // +0x08
	int State;                                           // +0x0C
	mcControlledPath Path;                               // +0x10
	bool IsPathDone;                                     // +0x28
};

// The vehicles that belong to a race.
class aiRaceVehiclePool {
public:
	aiRaceVehiclePool() { Reset(); Types = 0; Vehicles = 0; }
	~aiRaceVehiclePool() { Destroy(); }

	void Reset();                                        // 0x004E5AD0

	void ResetNext();                                    // 0x004E5AC0
	void Init(int count, aiAmbientTable *table, atArray<aiAmbientVehicleType *> *types);	// 0x004E8F20
	void Destroy();                                      // 0x004E7CD0
	int Add(aiRaceVehicle *raceVehicle, const mcControlledAmbient *ambient);	// 0x004E8FB0, returns the index
	int GetCount() const { return Vehicles ? Vehicles->GetCount() : 0; }
	aiAmbientVehicle *GetVehicles();                     // inline, in ambienttraffic.cpp
	aiAmbientVehicleType *GetType(int index);            // 0x004E6510

	int Next;                                            // +0x00
	int Unknown04;
	int Step;                                            // +0x08, how many each frame
	atArray<aiAmbientVehicle> *Vehicles;                 // +0x0C
	atArray<aiAmbientVehicleType *> *Types;              // +0x10
	aiAmbientTable *Table;                               // +0x14
};

class aiAmbientTraffic;

// Where the next vehicles come from.
class aiAmbientCreator {
public:
	enum { MaxRoads = 16 };

	aiAmbientCreator();                                  // 0x004E6500

	bool IsFull();                                       // 0x004E5A20
	void SetNumRoads(unsigned char count);               // 0x004E5A40
	void Reset();                                        // 0x004E5A50
	void SetType(unsigned char road, int type);          // 0x004E5AA0
	void NextPass();                                     // 0x004E5AB0
	void ChooseTypes(aiAmbientTraffic *traffic);         // 0x004E7480

	int NextRoad;                                        // +0x00, of the list of the FeedRoadManager
	int RoadsPerFrame;                                   // +0x04, a guess
	int NumPasses;                                       // +0x08
	int NumCreated;                                      // +0x0C, a guess
	int NumRailsLeft;                                    // +0x10, -1 if the last road was done. It goes on with the next frame
	int LastRail;                                        // +0x14, of that road, or -1
	unsigned char NumRoads;                              // +0x18, kinds of roads
	int Types[MaxRoads];                                 // +0x1C, for each kind of road the one that comes next
	int MaxCreated;                                      // +0x5C, a guess
	int MaxLaneChanges;                                  // +0x60, for each frame
	int NumLaneChanges;                                  // +0x64
};

class aiAmbientTraffic : public parFileIO {
public:
	enum { NumDistances = 3 };

	aiAmbientTraffic();                                  // 0x004E8BA0
	virtual ~aiAmbientTraffic();                         // 0x004E8D60
	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/traffic"; }
	virtual const char *GetClassName() { return "tune"; }

	static aiAmbientTraffic *Create();                   // 0x004E9070
	static void Destroy();

	bool Load(const char *city, int);                    // 0x004E7F80
	void Reset();
	void Update();
	void FUN_004e63d0(int unknown);                      // 5 in a network game, else 4

	void FUN_004e63f0(float scale);                      // sets three distances, larger for a smaller field of view
	void FUN_004e72e0();                                 // the normal ones

	void SetNumRaceVehicles(int count);                  // 0x004E90C0
	void AddRaceVehicles(mcRaceBase *race);              // 0x004E9120

	// What the host tells the others. ActivateVehicle returns less than 0, the others false if it cannot be done.
	int ActivateVehicle(int index, int type, unsigned short rail, float position, int variant);	// 0x004E6BD0
	bool SetVehiclePosition(int index, const Vector3 &position);	// 0x004E5C60
	bool SetNextRail(int index, unsigned short rail, unsigned short nextRail); // 0x004E5DB0
	bool ChangeLanes(int index, unsigned short fromRail, unsigned short toRail, float targetT);	// 0x004E5D00
	bool Deactivate(int index);                          // 0x004E72C0
	void NetworkingPostQuit(int peer);                   // 0x004E5B20, named in a message

	// Both let go of the vehicles that belong to a race.
	void FUN_004e7f30();
	void FUN_004e6540();

	int GetVehicleIndex(const aiAmbientVehicle *vehicle);	// named in a message
	int GetDistanceClass(const Vector3 &position);       // from the camera, 0 is near and 3 is far
	int GetPlayerDistanceClass(const Vector3 &position); // from the nearest player
	aiAmbientVehicleType *GetType(int index);
	int GetNumTypes();
	int ChooseType(unsigned char road, int numTypes);    // -1 without one
	int ChooseType(const aiRoad *road, int numTypes);    // 0x004E7630

	void ClearCounts();
	bool ChangeLanes(aiAmbientVehicle *vehicle, unsigned short rail, float part);
	bool Deactivate(aiAmbientVehicle *vehicle);
	void LoadRaceTypes(mcRaceBase *race);
	void DestroyTypes();
	void UpdateRaceVehicles(aiRaceVehiclePool &pool, atArray<aiRaceVehicle> &vehicles);
	void BreakLoose(aiAmbientVehicle *vehicle);
	void MakeWay(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &direction);
	bool IsFree(const aiRail *rail, float part, const aiAmbientVehicleType *type);	// 0x004E5FE0
	void TryToChangeLanes(aiAmbientVehicle *vehicles, int index, const Vector3 &direction, unsigned short rail, float angle, float part);

	bool FindPlace(unsigned short rail, float &part, const aiAmbientVehicleType *type, bool hidden);	// 0x004E6850
	void MakeWayForPlayer();

	bool LoadTypes(const char *city);                    // 0x004E74D0
	void ChooseTypes();                                  // 0x004E7CC0
	bool CreateVehicle(int type, unsigned short road, bool hidden);	// 0x004E76C0
	void CreateVehicles(int count, bool isFirst);        // 0x004E8140, the first ones can be where the players look
	void ChangeSomeLanes(aiAmbientVehicle *vehicles, int count, int first, int step, aiAmbientCreator &creator);	// 0x004E7910
	void UpdateAll(aiAmbientVehicle *vehicles, int count, int &nextLaneChange, int &first, int step, int &next, int maxFar,
		float seconds, float &farSeconds);               // 0x004E8440

	void UpdateVehicle(aiAmbientVehicle *vehicle, float seconds);	// 0x004F6740
	bool TryToDeactivate(aiAmbientVehicle *vehicle);     // 0x004F67D0, false if someone could see it, a guess
	// The near ones, and of those that are far a few each frame.
	void UpdateVehicles(aiAmbientVehicle *vehicles, int count, int &next, int maxFar, float seconds, float &farSeconds);	// 0x004F6940
	void UpdateVehicles(aiAmbientVehicle *vehicles, int count, int &first, int, int &next, int maxFar, float seconds, float &farSeconds);	// 0x004F6A50

	// The first obstacle that is near the position, and near the line.
	static aiObstacle *FindObstacle(aiAmbientVehicle *vehicle, const Vector3 &position, const Vector3 &start,
		const Vector3 &direction, float distance, float width);
	static bool FadeIn(unsigned char &alpha);

	atArray<aiRaceVehicle> RaceVehicles;                 // +0x0C
	aiRaceVehiclePool RacePool;                          // +0x14
	bool HasRaceVehicles;                                // +0x2C
	atArray<aiAmbientVehicleType *> Types;               // +0x30
	aiAmbientTable Table;                                // +0x38
	float Spacing;                                       // +0x58, between new vehicles, a guess
	int NumToCreate;                                     // +0x5C, a guess
	int MaxActive[4];                                    // +0x60, by the number of local players, the last ones for other games
	int NumActive;                                       // +0x70
	int NextFar;                                         // +0x74, the next of the far ones that moves
	int MaxFar;                                          // +0x78, how many of them move each frame
	float FarSeconds;                                    // +0x7C, for them
	unsigned char Unknown80;
	unsigned char Unknown81;
	int Unknown84;
	int Unknown88;
	unsigned char Frame;                                 // +0x8C
	bool Unknown8D;
	bool Unknown8E;
	bool Unknown8F;
	float Unknown90;
	aiAmbientCreator Creator;                            // +0x94
	int Counts[NumDistances];                            // +0xFC
	short NumVehicles;                                   // +0x108
	aiAmbientVehicle *Vehicles;                          // +0x10C
	aiMergeMgr *MergeMgr;                                // +0x110
	int Unknown114;
	int Unknown118;
	int Step;                                            // +0x11C, how many of Vehicles each frame
	int NextLaneChange;                                  // +0x120, the first one that may change lanes
	float ViewDistances[NumDistances];                   // +0x124, squared
	float PlayerDistances[NumDistances];                 // +0x130, squared
};

extern aiAmbientTraffic *TRAFFIC;

#endif
