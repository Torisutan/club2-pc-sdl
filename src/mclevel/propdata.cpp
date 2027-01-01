#include "mclevel/propdata.h"
#include <new.h>
#include "gfx/model.h"


// 0x00525E80
mcPropData::mcPropData()
{
	for (int i = 0; i < NUM_LODS; i++)
		Models[i] = 0;
	Center.Zero();
	Radius = 0.0f;
	NumLights = 0;
}

// 0x00525EA0
void mcPropData::InitLight(int index, const char *name)
{
	mcLightType *light = &Lights[index];
	new (light) mcLightType;
	light->Init(name);
}

// 0x00525ED0
void mcPropData::Free()
{
	int i;
	for (i = 0; i < NUM_LODS; i++) {
		if (Models[i])
			gfxReleaseModel(Models[i]);
	}
	if (NumLights) {
		for (i = 0; i < NumLights; i++)
			Lights[i].~mcLightType();
	}
}
