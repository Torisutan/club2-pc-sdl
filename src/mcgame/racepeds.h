// The file name is racepeds.cpp. ControlledPed and the names of the states are in the race files, the other names are ours.
#ifndef MCGAME_RACEPEDS_H
#define MCGAME_RACEPEDS_H

#include "vector/vector3.h"

class datBaseTokenizer;

// A person that a race brings with it, and the way it walks.
struct mcControlledPed {
	// What it does at a node, by the names in the race files. Walking, Set, Go and Default are the same, and so are Start and Ready.
	enum {
		STATE_STANDING = 10,
		STATE_WALKING,
		STATE_DRAW_GUN,
		STATE_WAVE_OFF,
		STATE_START,
		STATE_CELEBRATE,
		STATE_LOOK,
		STATE_WOW
	};
	enum { MaxVariants = 10, RandomVariant = -1 };

	struct Node {
		Vector3 Position;
		Vector3 Direction;                               // +0x0C
		float IdleTime;                                  // +0x18
		int IdleAnim;                                    // +0x1C, a state
	};

	mcControlledPed();
	~mcControlledPed();

	void Load(datBaseTokenizer &tokenizer);
	int GetState(const char *name);

	char Model[0x10];
	int NumVariants;                                     // +0x10, as many people
	int Variants[MaxVariants];                           // +0x14
	bool TriggerControlled;                              // +0x3C
	bool Loop;                                           // +0x3D
	bool Recover;                                        // +0x3E
	int NumNodes;                                        // +0x40
	Node *Nodes;                                         // +0x44, the first is where it starts
};

#endif
