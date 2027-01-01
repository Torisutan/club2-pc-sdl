// The file name, the class name and CalculateIsectRoadIndex are from texts in the exe. StartRoundRobin and StartCrossTraffic are named
// after the messages of the triggers, the values after the names in the .tlc files; the other names are ours.
#ifndef MCAI_TRAFFICCONTROL_H
#define MCAI_TRAFFICCONTROL_H

struct aiRail;
class aiTrafficLight;
class datTagFile;

// The traffic lights of an intersection. They are green one after the other, or two at the same time if the ways do not cross.
class aiTrafficControl {
public:
	enum { MaxCrossTraffic = 4, MaxRails = 256 };

	aiTrafficControl();                                  // 0x00501980
	~aiTrafficControl();                                 // 0x005019D0

	bool Load(datTagFile &file, int version);            // 0x00501A00
	void Init();                                         // 0x005027B0
	void Update(float seconds);                          // 0x005024B0

	// The light is the one that is green once the time is over.
	void StartRoundRobin(float greenPeriod, int light, float forceGreenTimer);	// 0x00502370
	void StartCrossTraffic(float greenPeriod, int light, float forceGreenTimer);	// 0x00502400

	short Count;                                         // +0x00
	unsigned short *Indices;                             // +0x04, of the lights in the network
	short Current;                                       // +0x08, the green one
	float Timer;                                         // +0x0C, until the next change
	bool IsYellow;                                       // +0x10
	float GreenPeriod;                                   // +0x14, -1 to change once more, -2 to stay
	float ForceGreenTimer;                               // +0x18, -1 for none
	unsigned short ForcedGreenLight;                     // +0x1C, 0xffff for none
	unsigned short Intersection;                         // +0x1E, the road
	short CrossTraffic;                                  // +0x20, the pair that is green, 1 or 2; 0 for round robin, -1 if the ways cross
	short CrossLights[MaxCrossTraffic];                  // +0x22, the first two are a pair and so are the others

private:
	void ForceGreenLight(int light);                     // 0x005019E0
	void SetPairBefore(unsigned short light);            // 0x00501A40
	void SetCurrentBefore(unsigned short light);         // 0x00501A80
	void Synchronize();                                  // 0x00501AC0, so that the forced light gets green in time
	void StopCrossTraffic();                             // 0x00501C60
	void FindPairs();                                    // 0x00501C70
	void CalculateIsectRoadIndex();                      // 0x00501FB0
	void ShowPair(unsigned short pair);                           // 0x005020E0
	void ShowLight(unsigned short light);                // 0x00502170
	static bool DoRailsCross(const aiRail *a, const aiRail *b);	// 0x005021C0
	bool FindRails(const aiTrafficLight *light, const aiRail **rails, int &count) const;	// 0x00502290, those over the intersection
	bool CheckPair(short pair);                          // 0x00502670, false if the ways cross
	bool CheckPairs();                                   // 0x00502760
};

// A node where people wait, and for how long. Used without traffic lights, a guess.
class aiWaitNode {
public:
	aiWaitNode();                                        // 0x005020A0
	void Init(unsigned short node);                      // 0x005020B0
	void Reset();                                        // 0x005020C0

	unsigned short Node;                                 // +0x00
	float Timer;                                         // +0x04
};

#endif
