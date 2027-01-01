// Names: camTransitionCS in OpenMM2, code/midtown2/cam/camtransitioncs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_TRANSITIONCS_H
#define CAM_TRANSITIONCS_H

#include "cam/basecs.h"

// Goes from one camera to another. The member names are ours.
class camTransitionCS : public camBaseCS {
public:
	camTransitionCS();
	~camTransitionCS();

	virtual void Reset();
	virtual void Update();
	virtual void ForceMatrixDelta(const Vector3 &delta);

	void NewTransition(camBaseCS *from, camBaseCS *to);
	void NextTransition(camBaseCS *next);

	camBaseCS *From;                                     // +0x88
	camBaseCS *To;                                       // +0x8C
	camBaseCS *Next;                                     // +0x90, after To
	float Amount;                                        // +0x94, 0 is From, 1 is To
	float Goal;                                          // +0x98
	float Time;                                          // +0x9C

private:
	void StartTransition();
	void StartNextTransition();
	void ReverseTransition();
};

#endif
