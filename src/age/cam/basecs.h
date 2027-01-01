// Names: camBaseCS in OpenMM2, code/midtown2/cam/cambasecs.h (GPL-3.0), the Midtown Madness 2 linker map and the names of the values in the exe.
#ifndef CAM_BASECS_H
#define CAM_BASECS_H

#include "data/fileio.h"
#include "vector/matrix34.h"

class camViewCS;

// A camera.
class camBaseCS : public parFileIO {
public:
	camBaseCS();
	~camBaseCS();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetDirName();
	virtual void Reset() = 0;
	virtual void Update() = 0;
	virtual void MakeActive() {}
	virtual void ForceMatrixDelta(const Vector3 &delta);
	virtual void SetST(float *) {}

	int IsViewCSInTransition() const;

	// Our names.
	float GetBlendTime() const { return BlendTime; }
	float GetBlendGoal() const { return BlendGoal; }
	float GetFOV() const { return CameraFOV; }
	float GetNear() const { return CameraNear; }
	float GetFar() const { return CameraFar; }

	void UpdateView();

	Matrix34 Camera;                                     // +0x0C, these three are our names
	Matrix34 Goal;                                       // +0x3C, where Camera is to go
	const Matrix34 *Target;                              // +0x6C, what the camera follows
	camViewCS *View;                                     // +0x70
	float BlendTime;                                     // +0x74
	float BlendGoal;                                     // +0x78
	float CameraFOV;                                     // +0x7C
	float CameraNear;                                    // +0x80
	float CameraFar;                                     // +0x84
};

#endif
