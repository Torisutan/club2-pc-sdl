// aiPathGraph and its methods RewindToPoint and AdvanceCurrentIsect are in the messages of the exe. The other names are ours; Load
// has the names of what it reads.
#ifndef MCAI_PATHGRAPH_H
#define MCAI_PATHGRAPH_H

class Vector3;
class datBaseTokenizer;
class mcRaceBase;
struct aiRoad;

// A way on from a point of the graph.
struct aiPathEdge {
	aiPathEdge();

	float Probability;                                   // +0x00
	unsigned short Shortcut;                             // +0x04
	unsigned short Point;                                // +0x06
};

struct aiPathPoint {
	enum { MaxEdges = 4 };
	enum { NoRoad = 0xffff };

	aiPathPoint();
	~aiPathPoint() {}
	void Copy(const aiPathPoint &point);

	unsigned short Road;                                 // +0x00, an intersection
	bool Unknown02;                                      // +0x02
	float Speed;                                         // +0x04, less than 0 without a limit
	float Unknown08;                                     // +0x08
	unsigned short NumEdges;                             // +0x0C
	aiPathEdge Edges[MaxEdges];                          // +0x10
};

// The intersections that an opponent drives over, with more than one way to go on.
class aiPathGraph {
public:
	aiPathGraph(int numPoints);
	~aiPathGraph();

	void Init(int numPoints);
	bool Load(datBaseTokenizer &tokenizer, mcRaceBase *race);
	void Clear();
	void Clear(int numPoints);
	void Shutdown();
	void Reset();
	void SetPoint(int index, const aiPathPoint &point);

	bool IsAtEnd() const;
	aiPathPoint *GetCurrent() const;
	bool GetCurrentUnknown02() const;
	float GetCurrentSpeed() const;
	aiRoad *GetCurrentIsect() const;
	aiRoad *GetNextIsect() const;
	aiRoad *AdvanceCurrentIsect(int &shortcut);
	void RewindToPoint(const Vector3 &position);

	unsigned short GetStartIndex() const { return NumPoints; }
	unsigned short GetEndIndex() const { return NumPoints + 1; }

	mcRaceBase *Race;                                    // +0x00
	unsigned short MaxPoints;                            // +0x04
	unsigned short NumPoints;                            // +0x06, there are two more: the start and the end
	short LapShortcut;                                   // +0x08, between the last point and the first one
	aiPathPoint *Current;                                // +0x0C
	aiPathPoint *Points;                                 // +0x10
	short NumLaps;                                       // +0x14
	short LapsLeft;                                      // +0x16
	short Passed[10];                                    // +0x18, the last point first
	bool RedoStartCutOnLap;                              // +0x2C

private:
	void ClearPassed();
	void AddPassed(const aiPathPoint *point);
};

#endif
