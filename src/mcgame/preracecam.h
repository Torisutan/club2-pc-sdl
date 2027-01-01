// mcPreRaceCam is in the messages of the exe, the other names are ours, and so is the name of the file.
#ifndef MCGAME_PRERACECAM_H
#define MCGAME_PRERACECAM_H

#include "atl/array.h"
#include "cam/carcs.h"
#include "cranimation/animation.h"
#include "cranimation/frame.h"

// A piece of the way of the camera: an animation with the position and the angles of the camera.
class mcPreRaceCamAnim {
public:
	mcPreRaceCamAnim() { Time = 0.0f; Transform = false; Animation = 0; }
	virtual ~mcPreRaceCamAnim() { Release(); }

	void Init(crAnimation *animation);
	void Release();
	void Start();
	void Skip();
	void Update();
	bool IsDone() const;
	int GetFrameCount() const;
	const crAnimFrame *GetFrame(float time) const;

	crAnimation *Animation;                              // +0x04
	float Time;                                          // +0x08, in frames
	bool Transform;                                      // +0x0C, the way is relative to PosDir of the camera
	crAnimFrame Frame;                                   // +0x10, not used
	int Unknown18;
};

// Smooths the way of the camera: how much the frame before, the current one and the next one count.
class mcPreRaceCamFilter {
public:
	mcPreRaceCamFilter();

	void Set(float previous, float current, float next);
	void Apply(Vector3 &position, Vector3 &angles, const crAnimFrame *const *frames) const;

	float Weights[3];
	int Unknown0C;
};

// A camera that flies over the city before the race.
class mcPreRaceCam : public camCarCS {
public:
	enum { STATE_STOPPED, STATE_FLYING, STATE_DONE };

	mcPreRaceCam();
	~mcPreRaceCam();

	virtual void Reset();
	virtual void Update() {}

	void Release();
	void Start();
	void Skip();
	void FUN_004974a0();                                 // the next step of the flight
	bool IsDone() const;
	float GetLength();                                   // in seconds
	void SetPosDir(const Vector3 &position, const Vector3 &direction);
	void SetNumAnimations(int count);
	void AddAnimation(const char *name, bool transform);

private:
	void GetSmoothed(float time, const mcPreRaceCamAnim *animation, Vector3 &position, Vector3 &angles) const;
	void GetBlended(const mcPreRaceCamAnim *animation, Vector3 &position, Vector3 &angles) const;

	Matrix34 PosDir;                                     // +0x104
	mcPreRaceCamFilter Filter;                           // +0x134
	int State;                                           // +0x144
	atArray<mcPreRaceCamAnim> Animations;                // +0x148
};

#endif
