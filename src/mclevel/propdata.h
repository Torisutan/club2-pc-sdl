// The code is between hood.cpp, conditions and citymodel.cpp in the exe. All names are ours.
#ifndef MCLEVEL_PROPDATA_H
#define MCLEVEL_PROPDATA_H

#include "mclevel/light.h"
#include "vector/vector3.h"

class gfxModel;

// The models and lights of an object, from a text file or a resource (PRP0).
struct mcPropData {
	enum { NUM_LODS = 2 };

	mcPropData();                                        // 0x00525E80

	int GetNumLights() const { return NumLights; }

	void InitLight(int index, const char *name);         // 0x00525EA0
	void Free();                                         // 0x00525ED0

	gfxModel *Models[NUM_LODS];                          // +0x00, the best one first
	Vector3 Center;                                      // +0x08
	float Radius;                                        // +0x14
	int NumLights;                                       // +0x18
	mcLightType Lights[0];                               // +0x1C, NumLights
};

#endif
