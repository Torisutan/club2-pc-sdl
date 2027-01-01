// The two steer sources that the states use. The names are ours. The code is at 0x004C2F10 to 0x004C410F. Only what the states use is
// declared.
#ifndef MCAI_STEERSOURCES_H
#define MCAI_STEERSOURCES_H

#include "mcai/steersource.h"

class aiPathGraph;

// The way to another car.
class aiSteerSourceChase : public aiSteerSource {
public:
	aiSteerSourceChase();                                // 0x004C2F10
	virtual ~aiSteerSourceChase();
	virtual void Reset();                                // 0x004C3E80

	void Clear();                                        // 0x004C2F90
	void SetTarget(const Vector3 &position, const Vector3 &direction, const Vector3 &target);	// 0x004C2FB0
	void SetTarget(const Vector3 &position, const Vector3 &direction, aiRoad *from, aiRoad *to);	// 0x004C3060
	bool UpdateRoadPath();                               // 0x004C3380, "UpdateRoadPath"
	bool IsShortcutWorth(const Vector2 &target, const aiRoad *from, const aiRoad *to, float length) const;	// 0x004C3110
	void AddTarget();                                    // 0x004C3270

	bool HasTarget;                                      // +0x4D0
	Vector3 Position;                                    // +0x4D4
	Vector3 Target;                                      // +0x4E0
	Vector3 Direction;                                   // +0x4EC
	aiRoad *From;                                        // +0x4F8
	aiRoad *To;                                          // +0x4FC
	bool Unknown500;
	bool Unknown501;
	aiShortcut *LastShortcut;                            // +0x504, the one that it is on
	aiShortcut *NextShortcut;                            // +0x508
	int Unknown50C;
};

// The way along the path graph of an opponent.
class aiSteerSourceGraph : public aiSteerSource {
public:
	aiSteerSourceGraph(aiPathGraph *pathGraph);          // 0x004C4040
	virtual void Reset();                                // 0x004C3FD0
	virtual bool AdvanceSS();                            // 0x004C3FF0

	void SetPathGraph(aiPathGraph *pathGraph);           // 0x004C3E90
	void Rewind(const Vector3 &position);                // 0x004C4010
	bool AddIntersections(bool first);                   // 0x004C3EA0, as many as there is room for

	aiPathGraph *PathGraph;                              // +0x4D0
};

#endif
