// The file name is CameraMan.cpp. The motion types are names of the exe; the other names are ours.
#ifndef MCGAME_CAMERAMAN_H
#define MCGAME_CAMERAMAN_H

#include "cam/pointcs.h"

class camViewCS;
class mcCar;
class phInst;

// The size of a camera that must keep free of the walls, and what a wall is.
extern float CameraRadius;
extern float LargeCameraRadius;
extern int CameraIncludeFlags;

// Moves from from to to, and stops at a wall. False if there was none.
bool ProbeCamera(const phInst *ignore, Vector3 &out, const Vector3 &from, const Vector3 &to, float radius, int includeFlags);
bool ProbeLargeCamera(const phInst *ignore, Vector3 &out, const Vector3 &from, const Vector3 &to);
bool ProbeCamera(const phInst *ignore, Vector3 &out, const Vector3 &from, const Vector3 &to);

inline float DistSquared(const Vector3 &a, const Vector3 &b)
{
	float x = a.x - b.x;
	float y = a.y - b.y;
	float z = a.z - b.z;
	return x * x + y * y + z * z;
}

// A line that the camera moves on, next to the car.
class mcCameraDolly {
public:
	mcCameraDolly();

	void Reset();
	void Set(const Vector3 &start, const Vector3 &end);
	void GetPoint(Vector3 &point, float position) const;
	void SetPosition(const Vector3 &target, float margin);       // margin: how far ahead or behind the target it starts, a part of the length
	void Update(const Vector3 &target, float seconds);
	float GetHeight(float distance) const;                       // over the line, more when the target is near

	Vector3 Start;                                       // +0x00
	Vector3 Direction;                                   // +0x0C
	float Length;                                        // +0x18
	float Position;                                      // +0x1C, 0 to 1
	float Goal;                                          // +0x20, the nearest one to the target
	float StartDot;                                      // +0x24
	float MaxHeight;                                     // +0x28
	float Unknown2C;
	float HeightDistance;                                // +0x30
	bool AtGoal;                                         // +0x34
	bool MoveToGoal;                                     // +0x35, not at once
	float MaxSpeed;                                      // +0x38
};

// Goes round a point.
class mcCameraRevolve {
public:
	mcCameraRevolve();

	void SetPosition(const Vector3 &position);
	void SetSpeed(float speed);
	void Update(float seconds);
	void Set(const Vector3 &center, const Vector3 &position, float speed);
	void Set(const Vector3 &center, float radius, float speed);

	Vector3 Center;                                      // +0x00
	Vector3 Position;                                    // +0x0C
	float Speed;                                         // +0x18
	float Radius;                                        // +0x1C
	bool Reverse;                                        // +0x20
};

// Over a road, on the half of an ellipsoid.
class mcCameraEllipsoid {
public:
	mcCameraEllipsoid() { Radius = 35.0f; Height = 5.0f; Probed = false; }

	void GetPoint(const Matrix34 &target, const phInst *ignore, const Matrix34 *matrix, Vector3 &point);

	float Radius;                                        // +0x00
	float Height;                                        // +0x04
	Vector3 Center;                                      // +0x08
	bool Probed;                                         // +0x14
};

// How a camera moves, and all that it needs for that.
class mcCameraShot {
public:
	enum {
		kFixedCamMotionType,
		kRotationOnlyCamMotionType,
		kDollyCamMotionType,
		kFreeCamMotionType,
		kPovCamMotionType,
		kFollowTargetMotionType,
		kEllipsoidCamMotionType,
		kRevolveCamMotionType
	};

	mcCameraShot() { Reset(); }

	void Print(const char *caption) const;
	void Reset();
	bool IsOnCar() const { return MotionType == kPovCamMotionType || MotionType == kFollowTargetMotionType; }

	int Road;                                            // +0x00, 0xFFFF for none
	Vector3 Position;                                    // +0x04
	mcCameraDolly Dolly;                                 // +0x10
	float Zoom;                                          // +0x4C
	Vector3 FollowOffset;                                // +0x50
	Vector3 FollowTarget;                                // +0x5C
	int MotionType;                                      // +0x68
	bool AutoZoom;                                       // +0x6C
	int Unknown70;
	int Unknown74;
	mcCameraEllipsoid Ellipsoid;                         // +0x78
	mcCameraRevolve Revolve;                             // +0x90
	Matrix34 EllipsoidMatrix;                            // +0xB4
	bool BackOff;                                        // +0xE4, away from the car
	float BackOffDist;                                   // +0xE8
};

// A camera that is moved from outside.
class mcManCS : public camPointCS {
public:
	virtual void Update() {}
};

// Holds the camera of the replay.
class mcCameraMan {
public:
	mcCameraMan();
	virtual ~mcCameraMan();

	void Init(int index, mcCar *car, camViewCS *view);
	void Reset();
	bool IsInRange() const;
	bool FUN_004bd000() const;                           // always false, merged with others
	const Vector3 &GetPosition() const { return Camera->Camera.d; }
	void SetShot(const mcCameraShot &shot);
	void Update(float seconds);

private:
	void LookAt(const Vector3 &from, const Vector3 &to);
	void UpdateRevolve();
	void SetFOV(float fov);
	bool IsMoving() const;
	bool UpdateMove();
	void UsePovCamera();
	void UpdatePov();
	void UpdateZoom();
	void UpdateFollow();

public:
	int Index;                                           // +0x04, of the player
	mcCar *Car;                                          // +0x08
	camViewCS *View;                                     // +0x0C
	camPointCS *Camera;                                  // +0x10
	camPointCS *PointCamera;                             // +0x14, the only one
	float MaxDist2;                                      // +0x18
	mcCameraShot Shot;                                   // +0x1C
	float MoveSpeed;                                     // +0x108
	float MoveAcceleration;                              // +0x10C
	float MaxMoveSpeed;                                  // +0x110
	bool Moving;                                         // +0x114
	float MoveDist;                                      // +0x118
	Vector3 MoveGoal;                                    // +0x11C
	Vector3 PovOffset;                                   // +0x128
	Vector3 PovTarget;                                   // +0x134
	float MinFollowDist2;                                // +0x140
};

#endif
