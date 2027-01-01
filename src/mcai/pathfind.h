// aiPathFind and its methods CalcRoadList and CRLRecurse are in the messages of the exe. The file name and the other names are ours.
#ifndef MCAI_PATHFIND_H
#define MCAI_PATHFIND_H

class aiSteerSegment;
struct aiRoad;

// Finds the way from one intersection to another.
class aiPathFind {
public:
	aiPathFind();

	void Init(aiSteerSegment *segments, aiSteerSegment *found, aiSteerSegment *found2, int maxSegments);
	int CalcRoadList(aiRoad *from, aiRoad *to, float speed, bool unknown00, int first, bool all, bool quitOnError);

private:
	void CRLRecurse(aiRoad *to, int first, int current, bool all);

	aiSteerSegment *Segments;                            // +0x00
	int MaxSegments;                                     // +0x04
	int Last;                                            // +0x08, -1 if there is no way
	aiSteerSegment *Found;                               // +0x0C
	aiSteerSegment *Found2;                              // +0x10
};

#endif
