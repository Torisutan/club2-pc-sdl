// The file name is MovieDirector.cpp. The class names are from the exe ("mcMovieDirector::OnRaceReset() ... ", "mcReplayViewChoice::Reset()"),
// and so are OnRaceReset, RandomizeCamChoiceTable and Reset; the other names are ours.
#ifndef MCGAME_MOVIEDIRECTOR_H
#define MCGAME_MOVIEDIRECTOR_H

#include "atl/array.h"
#include "mcgame/cameraman.h"

class camViewCS;
class mcCar;
struct mcCheckpoint;

// When the car goes through the last checkpoint.
class mcFinishInfo {
public:
	mcFinishInfo();

	void Set(float time, const Matrix34 &car, const Matrix34 &last, mcCheckpoint *checkpoint);

	mcCheckpoint *Checkpoint;                            // +0x00
	float Time;                                          // +0x04
	Matrix34 Car;                                        // +0x08
	Matrix34 LastCar;                                    // +0x38, where it was in the last frame
};

// How long a camera is used, and how long the car can be out of its sight.
class mcCameraTimer {
public:
	mcCameraTimer();

	void Update(bool run, float seconds);
	void Update(float seconds, bool run);
	void Update(float seconds);
	void Reset();
	void SetVisible(bool visible) { Visible = visible; }
	void SetTimes(float min, float max) { MinTime = min; MaxTime = max; }

	float MaxDist2;                                      // +0x00
	float MinDist2;                                      // +0x04
	float MinTime;                                       // +0x08
	float MaxTime;                                       // +0x0C
	float FinishTime;                                    // +0x10, before the finish: then its camera is used
	float LastFinishTime;                                // +0x14, the same if the camera has just changed
	float MaxHiddenTime;                                 // +0x18
	float HiddenTime;                                    // +0x1C
	float Time;                                          // +0x20
	bool Visible;                                        // +0x24, the car
	float SideDist;                                      // +0x28, of a camera from the car
	float BackDist;                                      // +0x2C
	int Unknown30;
	int FollowOffset;                                    // +0x34, the next one of FollowOffsets
	bool Reverse;                                        // +0x38, for the next revolving camera
};

// The order in which the kinds of cameras are used.
class mcReplayViewChoice {
public:
	enum { VIEW_DOLLY, VIEW_DOLLY1, VIEW_DOLLY2, VIEW_POINT, VIEW_ELLIPSOID, VIEW_POV, VIEW_FOLLOW };

	struct Choice {
		Choice() {}
		void Set(int view) { View = view; Count = 0; }

		int View;
		int Count;                                   // how often it was used
	};

	mcReplayViewChoice();

	int GetNext();
	void Accept();                                       // the last one was good
	void RandomizeCamChoiceTable();
	void Reset();
	void Init();

	atArray<Choice> Choices;                             // +0x00
	int Current;                                         // +0x08
	int Last;                                            // +0x0C
};

// Chooses the cameras of the replay.
class mcMovieDirector {
public:
	mcMovieDirector();
	virtual ~mcMovieDirector();

	void Init(int index, mcCar *car, camViewCS *view);
	void OnRaceReset();
	void UpdateRace();
	void UpdateReplay(float seconds);
	void UpdateReplayPaused();

private:
	void UpdateKey();
	void UpdateMode();
	bool IsFinishNear() const;
	void SetCameraTimes();
	void Freeze();
	void Resume();
	bool IsSpecialCameraOver() const;
	bool IsCameraBlocked(bool ignoreCar) const;
	bool IsCameraBad(bool &blocked) const;
	bool ChooseFollowCamera(int offset);
	void EndFreeze();
	void UseShot();
	bool CanSeeCar(const Vector3 &position) const;
	void UpdateFreeze(float seconds);
	bool StartSpecialCamera();
	void StartFinishCamera();
	void UpdateCamera(float seconds);
	void ChooseCamera();
	void ChangeCamera();
	void Update(float seconds);

	// The next ones are in another file, at 0x00472DF0.
	bool ValidateDollyParam(mcCameraDolly &dolly, const Vector3 &position);
	bool FormSideDolly(Vector3 direction, mcCameraDolly &dolly);
	bool FormRoadDolly(int road, mcCameraDolly &dolly);
	bool FormProbedCameraPosition(Vector3 &position);
	bool FormRoadEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid);
	bool FormFreeEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid);
	bool FormIntersectionDolly(int road, mcCameraDolly &dolly);
	bool FormPointCamera(int road, Vector3 &position, const Vector3 &target);
	bool FormEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid);
	bool FindLargestSphere(Vector3 &position, float &radius);
	bool FormAnyRoadDolly(int road, mcCameraDolly &dolly);
	bool FormDollyCamera(int road, mcCameraDolly &dolly);

	static const int FirstPart;                          // 0
	static const float CameraHeight;                     // over the road
	static const float PointHeight;                      // over a point of a road
	static const float MaxRoadDist;
	static const float EllipsoidRadius;                  // the largest

	static bool SpecialCameraAllowed;
	static float SpecialCameraDelay;                     // till the next one
	static int NumDirectors;

public:
	float Time;                                          // +0x04
	int MaxSpecialCameras;                               // +0x08, in a race
	int NumSpecialCameras;                               // +0x0C, so far
	int Index;                                           // +0x10, of the player
	int NumCameras;                                      // +0x14, so far
	int Road;                                            // +0x18, where the car is, 0xFFFF for none
	bool FinishCameraOn;                                 // +0x1C
	bool HasFinish;                                      // +0x1D
	bool SpecialCameraOn;                                // +0x1E
	bool Frozen;                                         // +0x1F
	float FreezeTime;                                    // +0x20
	bool Unknown24;
	int ChangeNow;                                       // +0x28, the user wants another camera
	bool Unknown2C;
	mcCar *Car;                                          // +0x30
	camViewCS *View;                                     // +0x34
	mcCameraMan *CameraMan;                              // +0x38
	mcCameraShot Shot;                                   // +0x3C, the next one
	mcCameraTimer Timer;                                 // +0x128
	mcFinishInfo Finish;                                 // +0x164
	mcReplayViewChoice ViewChoice;                       // +0x1CC
};

#endif
