// Names: camViewCS in OpenMM2, code/midtown2/cam/camviewcs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_VIEWCS_H
#define CAM_VIEWCS_H

#include "data/callback.h"
#include "data/fileio.h"

class camBaseCS;
class camTransitionCS;
class gfxViewport;

// The cameras of a view, and the change from one to another. Most member names are ours.
class camViewCS : public parFileIO {
public:
	// How the change goes. TransitionNone is for the camera of a transition.
	enum TransitionType { TransitionNone, TransitionEaseIn, TransitionEaseOut, TransitionEaseBoth, TransitionCut };

	camViewCS();
	~camViewCS();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName();
	virtual void Reset();
	virtual void Update();
	virtual void SetView();

	void SetViewport(gfxViewport *viewport);
	void SetTransition(camTransitionCS *transition);
	void SetCam(camBaseCS *camera);
	int NewCam(camBaseCS *camera, int type, float time, datCallback callback);
	float GetClipNear() const { return ClipNear; }
	float GetClipFar() const { return ClipFar; }
	int IsActive(const camBaseCS *camera) const;

	int Unknown0C;                                       // +0x0C
	short Type;                                          // +0x10
	float Time;                                          // +0x14
	datCallback Callback;                                // +0x18, called at the end of a transition
	gfxViewport *Viewport;                               // +0x28
	camBaseCS *Current;                                  // +0x2C
	camBaseCS *Next;                                     // +0x30
	camTransitionCS *Transition;                         // +0x34
	bool UseGlobalClip;                                  // +0x38
	float ClipFar;                                       // +0x3C
	float ClipNear;                                      // +0x40
	bool Unknown44;                                      // +0x44
};

#endif
