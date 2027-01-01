// Names: camPointCS in OpenMM2, code/midtown2/cam/campointcs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_POINTCS_H
#define CAM_POINTCS_H

#include "cam/basecs.h"

// Stands still and looks at its target.
class camPointCS : public camBaseCS {
public:
	camPointCS();

	virtual const char *GetClassName() { return "camPointCS"; }
	virtual void Reset() {}
	virtual void Update();

	Vector3 Unknown88;                                   // +0x88
};

#endif
