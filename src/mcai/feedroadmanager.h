// The file name is FeedRoadManager.cpp, the class name follows it. The other names are ours.
#ifndef MCAI_FEEDROADMANAGER_H
#define MCAI_FEEDROADMANAGER_H

#include "atl/array.h"
#include "vector/vector2.h"

class Matrix34;
struct aiRoad;

// Where a player looks: people and cars come and go where that player does not see it. There are three circles. The first is around the
// player, someone new appears outside of it but inside of the second. Who is outside of the third goes away.
class aiFeedView {
public:
	enum { ZONE_NEAR, ZONE_FAR, ZONE_LEAVE, NumZones };

	aiFeedView();                                        // 0x00503080

	virtual bool CanFeed(const Vector2 &position, float radius);	// +0x04, overloads are the other way round in the vtable
	virtual bool CanFeed(const aiRoad *road);            // +0x00
	virtual bool ContainsCircle(int zone, const Vector2 &position, float radius);	// +0x08, all of it
	virtual bool IsOutside(int zone, const Vector2 &position, float radius);	// +0x10
	virtual bool IsOutside(int zone, const Vector2 &position);	// +0x0C
	virtual bool Contains(int zone, const Vector2 &position);	// +0x14
	virtual bool IsVisible(const Vector2 &position);     // +0x1C
	virtual bool IsVisible(const Vector2 &from, const Vector2 &to);	// +0x18, a line
	virtual bool Crosses(int zone, const Vector2 &from, const Vector2 &to);	// +0x20, if the line comes into the circle

	void Set(const Matrix34 &matrix);                    // 0x005030E0, for people
	void Set(const Matrix34 &matrix, float speed);       // 0x005030B0, for cars: they look ahead

	struct Zone {
		void Set(float x, float z, float radius) { Center.x = x; Center.y = z; Radius = radius; }

		Vector2 Center;
		float Radius;
	};

	Zone Zones[NumZones];                                // +0x04
	float Speed;                                         // +0x28

private:
	void SetTrafficZones();                              // 0x00502C90
	void SetPedZones();                                  // 0x00502CD0
	void Transform(int zone, const Matrix34 &matrix);    // 0x00502D00
};

// Finds the roads around the players on which someone can appear.
class FeedRoadManager {
public:
	enum { TRAFFIC, PEDS };
	enum { MaxPlayers = 8, NumLists = 1 };

	FeedRoadManager(int kind);                           // 0x005018A0
	virtual ~FeedRoadManager();                          // 0x00501660
	virtual void FindAll();                              // 0x005016E0, those that the players see too
	virtual void Update() { FindNext(); }                // 0x006157B0, the linker merged it with others
	virtual void FindFreeways();                         // 0x005015D0, which players are on one
	virtual void FindNext();                             // 0x005017D0, a few for each call
	virtual void Test(const aiRoad *road, bool &isVisible, bool &, bool &, bool &isTested);	// 0x00501510

	bool IsPassDone();                                   // 0x005012E0, it has looked at all roads
	aiFeedView *GetView(int index);                      // 0x00501300
	void SetPlayer(int index, const Matrix34 &matrix, float speed);	// 0x00501310
	void SetPlayer(int index, const Matrix34 &matrix);   // 0x00501330
	bool CanUse(const aiRoad *road);                     // 0x00501350
	int GetRoad();                                       // 0x00501470, by chance, -1 without one
	bool HasRoads();                                     // 0x005014E0
	void NextPass();                                     // 0x005017A0
	void Reset();                                        // 0x005017C0

	int Kind;                                            // +0x04
	bool OnFreeway[MaxPlayers];                          // +0x08
	int Unknown10;                                       // +0x10, 8 and not used
	aiFeedView *Views;                                   // +0x14
	int NumPlayers;                                      // +0x18
	atArray<int> Roads[NumLists];                        // +0x1C
	int NumTested;                                       // +0x24, always 0
	int MaxTested;                                       // +0x28
	int Current;                                         // +0x2C, the next road
	int Pass;                                            // +0x30
	int MaxVisible;                                      // +0x34, for each call

private:
	int GetRandomRoad(int list);                         // 0x00501400
	void Clear(int list);                                // 0x005015A0
	void Add(int list, int road);                        // 0x00501690
	void Clear();                                        // 0x005016D0
};

#endif
