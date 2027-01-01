// The file names are steersource.h and steersource.cpp. aiSteerSource, RemoveFirstIntersection, GetCurSS, AdvanceSS,
// AddSpheresForSegment and AddSpheresFromSrcNodesToDestNodes are in the messages of the exe; the other names are ours.
#ifndef MCAI_STEERSOURCE_H
#define MCAI_STEERSOURCE_H

#include "mcai/steersphere.h"
#include "core/new.h"
#include "vector/vector3.h"

class aiPathFind;
struct aiRoad;
struct aiShortcut;

void operator delete[](void *block);

// A part of the way of an opponent: a road or a shortcut.
class aiSteerSegment {
public:
	enum { TYPE_NONE, TYPE_ROAD, TYPE_SHORTCUT };

	aiSteerSegment();

	void Clear();
	void SetRoad(aiRoad *road);
	void SetRoad(aiRoad *road, float speed, bool unknown00);
	void SetUnknownRoad();
	void SetShortcut(aiShortcut *shortcut);
	void Copy(const aiSteerSegment &segment);

	void Begin(int firstSphere);
	void AddSphere();
	int GetCurrent() const;
	bool Advance();
	void FUN_005c3560();                                 // empty

	aiRoad *GetRoad() const { return Type == TYPE_ROAD ? Road : 0; }
	aiShortcut *GetShortcut() const { return Type == TYPE_SHORTCUT ? Shortcut : 0; }
	float GetSpeed() const { return Speed >= 0 ? (float)Speed : -1.0f; }

	bool Unknown00;                                      // +0x00
	char Type;                                           // +0x01
	char Speed;                                          // +0x02
	unsigned short FirstSphere;                          // +0x04
	char NumSpheres;                                     // +0x06
	char CurrentSphere;                                  // +0x07, -1 before the first one
	union {
		aiRoad *Road;                                    // +0x08
		aiShortcut *Shortcut;
	};
	aiSteerPlace Place;                                  // +0x0C, of the intersection
};

// The spheres are in a ring.
template <int Size> class aiSteerSphereRing {
public:
	aiSteerSphereRing()
	{
#line 23 "..\\mcai/steersource.h"
		Spheres = NEW aiSteerSphere[Size];
	}
	~aiSteerSphereRing() { delete[] Spheres; }

	aiSteerSphere &operator[](int index) { return Spheres[index % Size]; }

	aiSteerSphere *Spheres;
};

// The way of an opponent: the next roads, and the spheres on them that it steers at.
class aiSteerSource {
public:
	enum { MaxSegments = 33, MaxSpheres = 200, MaxIntersections = 3 };

	aiSteerSource();
	virtual ~aiSteerSource();
	virtual void Reset();
	virtual bool AdvanceSS();

	aiSteerSphere *GetCurSS();
	int FindRoads(aiRoad *from, aiRoad *to, float speed, bool unknown00, int first);
	bool HasRoom() const;
	void AddIntersection(aiRoad *road, aiShortcut *shortcut, float speed, bool unknown00);
	void AddSegment(const aiSteerSegment &segment);
	void Start();
	void FUN_004ac640(const Vector3 &position);
	void FUN_005c3560();                                 // empty

protected:
	aiSteerSegment *GetCurrentSegment();
	void AdvanceSegment();
	void RemoveFirstIntersection();
	void AddSphere(int segment, const aiSteerSphere &sphere);
	void AddIntersectionSphere(int segment);
	void AddShortcutSpheres(int segment);
	void AddSpheresFromSrcNodesToDestNodes(int segment, bool skipFirst, bool singleRail, const aiRoad *road, const unsigned short *from,
		int numFrom, const unsigned short *to, int numTo, float speed);
	void AddRoadSpheres(int segment, aiRoad *road, bool skipFirst, bool singleRail, bool sort, const Vector2 &position, int &numFrom,
		unsigned short *from, int &numTo, unsigned short *to, float speed);
	void AddSpheresBetween(int segment, bool skipFirst, bool sort, const Vector2 &position, aiRoad *previous, aiRoad *road, aiRoad *next,
		float speed);
	void AddFirstSpheres(int segment, aiRoad *road, aiRoad *next, float speed);
	void AddFreewaySpheres(int segment, bool skipFirst, aiRoad *road, const aiSteerPlace &place);
	void AddSpheresForSegment(int index, bool skipFirst, float speed);

	aiSteerSegment Segments[MaxSegments];                // +0x004
	int CurrentSegment;                                  // +0x4A8
	int LastSegment;                                     // +0x4AC
	int NumIntersections;                                // +0x4B0
	int Intersections[MaxIntersections];                 // +0x4B4, their segments
	aiPathFind *PathFind;                                // +0x4C0
	int NumSpheres;                                      // +0x4C4
	int FirstSphere;                                     // +0x4C8
	aiSteerSphereRing<MaxSpheres> Spheres;               // +0x4CC
};

// Our names. Nodes that are on both roads; a way over marked nodes to one of the ends, the number of its rails or -1.
void SetNodeFlags(const aiRoad *road, unsigned char flags, bool on);
int FindSharedNodes(const aiRoad *a, const aiRoad *b, unsigned short *nodes, int maxNodes);	// 0x004AB2E0
int FindNodePath(unsigned short node, const unsigned short *ends, int numEnds, unsigned short *path, int maxNodes);	// 0x004AB3E0

#endif
