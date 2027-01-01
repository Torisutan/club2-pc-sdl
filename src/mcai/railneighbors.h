// The file name is ours.
#ifndef MCAI_RAILNEIGHBORS_H
#define MCAI_RAILNEIGHBORS_H

class aiRailNetwork;
struct aiRail;
struct aiRoad;

// Finds the rails beside each rail. Our name.
class aiRailNeighbors {
public:
	aiRailNeighbors();                                   // 0x00502870
	void Find();                                         // 0x00502C60

private:
	bool GetDistance(const aiRail *rail, const aiRail *other, float &distance) const;	// 0x00502890, the shorter one of those at the ends
	void Find(const aiRoad *road, int index);            // 0x005029A0
	void Find(const aiRoad *road);                       // 0x00502C30

	aiRailNetwork *Network;                              // +0x00
	float MaxDistance;                                   // +0x04
};

#endif
