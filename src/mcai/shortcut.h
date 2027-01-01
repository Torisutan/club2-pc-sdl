// The code is in racebase.c. SourceIntersection and DestinationIntersection are in the files of the races, the other names are ours.
#ifndef MCAI_SHORTCUT_H
#define MCAI_SHORTCUT_H

#include "vector/vector2.h"

class datBaseTokenizer;

struct aiShortcutPoint {
	aiShortcutPoint() {}

	bool Unknown00;
	Vector2 Position;                                    // +0x04
	float Radius;                                        // +0x0C
	float Speed;                                         // +0x10
};

// A way that is not on the roads.
struct aiShortcut {
	aiShortcut() { Points = 0; }
	~aiShortcut() { delete[] Points; }

	void Copy(const aiShortcut &shortcut);
	void Load(datBaseTokenizer &tokenizer);
	void ComputeLength();

	int SourceIntersection;                              // +0x00
	int DestinationIntersection;                         // +0x04
	int NumPoints;                                       // +0x08
	float Length;                                        // +0x0C
	aiShortcutPoint *Points;                             // +0x10
};

#endif
