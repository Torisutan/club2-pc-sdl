#include "mcgame/cameraman.h"

#include "cam/viewcs.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "mcai/ambienttraffic.h"
#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "ph/collider.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// Of other files. The first is a distance, the other two go with the field of view.
extern float Unknown00699860;
extern float Unknown006C39A0;
extern bool Unknown006C2618;
extern const float Unknown00646D28;                      // 200, what the first one is without a zoom
extern const float Unknown0064E94C;                      // 90, the same for the second one

float CameraRadius = 0.499f;                             // 0x006627E8
float LargeCameraRadius = 1.0f;                          // 0x006627EC
static float MaxFOV = 75.0f;                             // 0x006627F0
static float MinFOV = 8.0f;                              // 0x006627F4
static float RevolveFactor = 0.13f;                      // 0x006627F8
int CameraIncludeFlags = 0x10D0B;                        // 0x006627FC

// 0x00471280
void mcCameraDolly::GetPoint(Vector3 &point, float position) const
{
	point.AddScaled(Start, Direction, position * Length);
}

// 0x004712B0
void mcCameraRevolve::SetPosition(const Vector3 &position)
{
	Position = position;
	Radius = Position.Dist(Center);
}

// 0x00471300
void mcCameraRevolve::SetSpeed(float speed)
{
	Speed = speed;
}

// 0x00471310
void mcCameraRevolve::Update(float seconds)
{
	float distance = seconds * Speed;
	float angle = distance / Radius * RevolveFactor;
	if (Reverse)
		angle = -angle;
	Matrix34 matrix;
	matrix.Identity();
	matrix.MakeRotateY(angle);
	Vector3 offset = Position - Center;
	matrix.Transform(offset);
	Position = offset + Center;
}

// 0x00471450
void mcCameraDolly::Reset()
{
	Position = 0.0f;
	Goal = 0.0f;
	MaxHeight = 0.5f;
	Unknown2C = 5.0f;
	HeightDistance = 7.0f;
	AtGoal = false;
	MoveToGoal = false;
	MaxSpeed = 300.0f * MPH;
}

// 0x00471480
void mcCameraDolly::SetPosition(const Vector3 &target, float margin)
{
	float distance = Direction.Dot(target) - StartDot;
	if (distance < 0.0f)
		distance = 0.0f;
	else if (distance > Length)
		distance = Length;
	float goal = distance / Length;
	float low = Max(goal - margin, 0.0f);
	float high = Min(goal + margin, 1.0f);
	MoveToGoal = true;
	AtGoal = false;
	if (fabs(goal - low) > fabs(goal - high))
		Position = low;
	else
		Position = high;
}

// 0x00471540
void mcCameraDolly::Update(const Vector3 &target, float seconds)
{
	float distance = Direction.Dot(target) - StartDot;
	if (distance < 0.0f)
		distance = 0.0f;
	else if (distance > Length)
		distance = Length;
	if (MoveToGoal && !AtGoal) {
		float invLength = 1.0f / Length;
		float goal = distance * invLength;
		Goal = goal;
		float step = invLength * MaxSpeed * seconds;
		float offset = Abs(Position - goal);
		if (offset < step || offset < 0.005f) {
			Position = goal;
			AtGoal = true;
		} else {
			AtGoal = false;
			if (goal > Position)
				Position += step;
			else
				Position -= step;
		}
	} else {
		Goal = distance / Length;
		Position = Goal;
		AtGoal = true;
	}
}

// 0x00471630
float mcCameraDolly::GetHeight(float distance) const
{
	if (distance < HeightDistance)
		return Max(MaxHeight, HeightDistance - distance);
	return MaxHeight;
}

// 0x00471670
void mcCameraShot::Print(const char *caption) const
{
	char names[8][40] = {
		"kFixedCamMotionType",
		"kRotationOnlyCamMotionType",
		"kDollyCamMotionType",
		"kFreeCamMotionType",
		"kPovCamMotionType",
		"kFollowTargetMotionType",
		"kEllipsoidCamMotionType",
		"kRevolveCamMotionType"
	};
	Displayf("%s %s", caption, names[MotionType]);
}

// 0x004718A0
void mcCameraShot::Reset()
{
	MotionType = kRotationOnlyCamMotionType;
	AutoZoom = true;
	Road = 0xffff;
	Unknown70 = 3;
	Unknown74 = 3;
	Zoom = 1.0f;
	Position.Zero();
	Dolly.Reset();
	FollowOffset.Set(0.0f, 3.0f, -10.0f);
	FollowTarget.Set(0.0f, 1.0f, 0.0f);
	EllipsoidMatrix.Identity();
	EllipsoidMatrix.MakeRotateY(PI);
	BackOff = false;
	BackOffDist = LargeCameraRadius;
}

// 0x00471940
void mcCameraMan::Init(int index, mcCar *car, camViewCS *view)
{
	Index = index;
	Car = car;
	View = view;
	View->SetCam(Camera);
	MaxDist2 = 150.0f * 150.0f;
}

// 0x00471970
void mcCameraMan::Reset()
{
	Index = 0xffff;
	Car = 0;
	View = 0;
	Shot.Reset();
	MoveSpeed = 0.0f;
	Moving = false;
	MoveDist = 1.0f;
	MoveAcceleration = 15.0f;
	MaxMoveSpeed = 300.0f * MPH;
}

// 0x004719C0
bool mcCameraMan::IsInRange() const
{
	if (DistSquared(Car->Matrix.d, View->Current->Camera.d) < MaxDist2)
		return true;
	return false;
}

// 0x00471B60
void mcCameraMan::LookAt(const Vector3 &from, const Vector3 &to)
{
	// Not straight up or down
	Vector3 target = to;
	if (fabs(from.x - target.x) < 0.001f)
		target.x += 0.001f;
	if (fabs(from.z - target.z) < 0.001f)
		target.z += 0.001f;
	Camera->Camera.LookAt(from, target);
}

// 0x00471BE0
void mcCameraMan::UpdateRevolve()
{
	Shot.Revolve.Update(1.0f / 30.0f);
	Vector3 position = Shot.Revolve.Position;
	LookAt(position, Car->Matrix.d);
}

// 0x00471C30
void mcCameraMan::SetFOV(float fov)
{
	if (Camera->CameraFOV != fov) {
		float zoom = (MaxFOV - fov) / MaxFOV;
		Camera->CameraFOV = fov;
		Unknown006C2618 = false;
		float extra = 150.0f * zoom;
		Unknown00699860 = Unknown00646D28 + extra;
		Unknown006C39A0 = Unknown0064E94C + extra;
		if (!(fov > 30.0f))
			Unknown006C2618 = true;
		TRAFFIC->FUN_004e63f0(2.5f - zoom);
	}
}

// 0x00471CC0
bool ProbeCamera(const phInst *ignore, Vector3 &out, const Vector3 &from, const Vector3 &to, float radius, int includeFlags)
{
	phIntersection intersection;
	if (PHLEVEL->TestSweptSphere(from, to, radius, &intersection, ignore, includeFlags, true)) {
		out.AddScaled(intersection.Position, intersection.Normal, radius);
		return true;
	}
	out = to;
	return false;
}

// 0x00471D50
bool mcCameraMan::IsMoving() const
{
	return Moving;
}


// 0x00471D60
bool mcCameraMan::UpdateMove()
{
	float seconds = datTimeManager::GetSeconds();
	if (MoveSpeed < MaxMoveSpeed)
		MoveSpeed = Min(MaxMoveSpeed, seconds * MoveAcceleration + MoveSpeed);
	Matrix34 &camera = View->Current->Camera;
	Vector3 offset;
	offset.Subtract(MoveGoal, camera.d);
	float distance = offset.Mag();
	if (distance > MoveDist) {
		Vector3 position;
		position.Scale(offset, (seconds * MoveSpeed) / distance);
		position.Add(camera.d);
		camera.LookAt(position, Car->Matrix.d);
		return true;
	}
	Moving = false;
	return true;
}

// 0x00471E70
void mcCameraRevolve::Set(const Vector3 &center, const Vector3 &position, float speed)
{
	Center = center;
	SetPosition(position);
	SetSpeed(speed);
}

// 0x00471EA0
void mcCameraRevolve::Set(const Vector3 &center, float radius, float speed)
{
	Center = center;
	Radius = radius;
	Position.AddScaled(Center, Vector3(0.0f, 0.0f, -1.0f), radius);
	SetSpeed(speed);
}

// 0x00471F00
mcCameraDolly::mcCameraDolly()
{
	Start.Zero();
	Direction.Set(0.0f, 0.0f, 1.0f);
	Length = 1.0f;
	StartDot = 0.0f;
	Reset();
}

// 0x00471F30
void mcCameraDolly::Set(const Vector3 &start, const Vector3 &end)
{
	Start = start;
	Direction = end - start;
	Length = Direction.Mag();
	Direction.InvScale(Length);
	StartDot = Direction.Dot(Start);
	Reset();
}

// 0x00471FF0
mcCameraMan::~mcCameraMan()
{
	delete PointCamera;
	PointCamera = 0;
	Reset();
}

// 0x00472020
void mcCameraMan::UsePovCamera()
{
	Shot.MotionType = mcCameraShot::kPovCamMotionType;
	Car->GetModel()->VisibleInOwnView = 0;
	Car->GetSim()->SSTurbo->ShowBlur = true;
	SetFOV(60.0f);
}

// 0x00472060
void mcCameraMan::UpdatePov()
{
	if (Car->GetModel()->VisibleInOwnView > 0) {
		UsePovCamera();
		Warningf("m_poCar->GetModel()->IsVisibileInOwnViewport() is not turned off , The Car should not be drawn");
	}
	const Matrix34 &matrix = Car->Sim->GetMatrix();
	Vector3 from = matrix.d;
	if (matrix.b.y < 0.99f) {
		from.AddScaled(matrix.b, 0.75f);
		from.y += 1.0f;
	} else {
		from.y += 1.6f;
	}
	Vector3 position = from;
	phIntersection intersection;
	if (PHLEVEL->TestSphere(position, 1.0f, &intersection, Car->Sim->GetInst(), CameraIncludeFlags))
		position.AddScaled(intersection.Normal, intersection.Depth);
	Matrix34 &camera = Camera->Camera;
	camera = matrix;
	camera.d = position;
	Vector3 target;
	target.Set(matrix.d);
	target.SubtractScaled(matrix.c, 5.0f);
	LookAt(position, target);
}

// 0x00472220
void mcCameraMan::UpdateZoom()
{
	if (!Shot.AutoZoom) {
		SetFOV(60.0f / Shot.Zoom);
		return;
	}
	float distance = Car->Matrix.d.Dist(Camera->Camera.d);
	Unrounded wave = sin(distance * (1.0f / 12.0f));
	float fov = (MaxFOV + 15.0f) / (distance * 0.2345f + 1.0f) + (105.0f - Min(120.0f, distance)) * 0.3f;
	fov += distance * 0.05f;
	fov += Mul(wave, 1.7f);
	fov /= Shot.Zoom;
	if (fov < MinFOV)
		fov = MinFOV;
	else if (fov > MaxFOV)
		fov = MaxFOV;
	SetFOV(fov);
}

// 0x00472330
bool ProbeLargeCamera(const phInst *ignore, Vector3 &out, const Vector3 &from, const Vector3 &to)
{
	return ProbeCamera(ignore, out, from, to, LargeCameraRadius, CameraIncludeFlags);
}

// 0x00472360
bool ProbeCamera(const phInst *ignore, Vector3 &out, const Vector3 &from, const Vector3 &to)
{
	return ProbeCamera(ignore, out, from, to, CameraRadius, CameraIncludeFlags);
}

// 0x00472390
mcCameraRevolve::mcCameraRevolve()
{
	Reverse = false;
	Set(Vector3(0.0f, 0.0f, 0.0f), 1.0f, 1.0f);
}


// 0x004723D0
void mcCameraEllipsoid::GetPoint(const Matrix34 &target, const phInst *ignore, const Matrix34 *matrix, Vector3 &point)
{
	Vector3 offset(target.d.x - Center.x, 0.0f, target.d.z - Center.z);
	float radius2 = Radius * Radius;
	bool outside = offset.x * offset.x + offset.z * offset.z > radius2;
	if (outside) {
		offset.Normalize();
		offset.Scale(Radius);
	}
	if (matrix)
		TransformInOrder<231, 123, 123>(offset, offset, *matrix);
	float height = 0.0f;
	if (!outside) {
		float rest = radius2 - (offset.x * offset.x + offset.z * offset.z);
		if (rest < 0.0f)
			rest = 0.0f;
		height = sqrtf(rest / radius2) * Height;
	}
	Vector3 to;
	to.x = offset.x + Center.x;
	to.z = offset.z + Center.z;
	to.y = height + Center.y;
	Vector3 from = target.d;
	from.AddScaled(target.b, 0.5f);
	from.y += 1.5f;
	Vector3 position = from;
	Probed = ProbeLargeCamera(ignore, point, position, to);
	if (Probed)
		Displayf("Ellispsoid Param Got Probed");
}

// 0x00472580
void mcCameraMan::SetShot(const mcCameraShot &shot)
{
	Shot = shot;
	Unknown00699860 = Unknown00646D28;
	Car->GetSim()->SSTurbo->ShowBlur = Shot.IsOnCar();
	if (Shot.MotionType == mcCameraShot::kPovCamMotionType)
		UsePovCamera();
	else
		Car->GetModel()->VisibleInOwnView = 1;
	if (Camera != View->Current)
		View->SetCam(Camera);
	if (!IsMoving())
		Camera->Camera.d = shot.Position;
	if (!Shot.IsOnCar())
		MaxDist2 = 135.0f * 135.0f;
	else
		MaxDist2 = 0.0f;
}

// 0x00472650
void mcCameraMan::UpdateFollow()
{
	Matrix34 matrix = M34_IDENTITY;
	const Matrix34 &car = Car->Sim->GetMatrix();
	bool moving = false;
	if (Car->Sim->GetSpeed() > 15.0f * MPH) {
		Vector3 direction = Car->Sim->Collider->InertialCS->Velocity;
		direction.y = 0.0f;
		if (direction.Mag() > 2.001f) {
			moving = true;
			direction.Normalize();
			Vector3 ahead;
			ahead.AddScaled(car.d, direction, 3.0f);
			matrix.LookAt(car.d, ahead);
		}
	}
	if (!moving)
		matrix = car;

	Vector3 position = car.d;
	if (car.b.y < 0.99f) {
		position.AddScaled(car.b, 0.75f);
		position.y += 1.0f;
	} else {
		position.y += 1.6f;
	}
	Vector3 from;
	{
		Vector3 goal = Shot.FollowOffset;
		goal.y = 0.0f;
		TransformInOrder<132, 132, 132>(goal, goal, matrix);
		goal.y += Shot.FollowOffset.y;
		if (ProbeCamera(Car, from, position, goal))
			Warningf("The Follow Cam start got probed ");
	}

	Vector3 target = Shot.FollowTarget;
	target.y = 0.0f;
	TransformInOrder<132, 132, 132>(target, target, matrix);
	target.y += Shot.FollowTarget.y;
	Vector3 camera;
	ProbeCamera(Car, camera, target, from);
	if ((camera - car.d).Length2() > MinFollowDist2) {
		LookAt(camera, target);
		SetFOV(60.0f);
	} else {
		UsePovCamera();
	}
}

// 0x00472A10
void mcCameraMan::Update(float seconds)
{
	Car->GetModel()->VisibleInOwnView = Shot.MotionType != mcCameraShot::kPovCamMotionType;
	if (View->Current != Camera)
		View->SetCam(Camera);
	Camera->Target = 0;
	if (IsMoving()) {
		UpdateMove();
		return;
	}

	switch (Shot.MotionType) {
	case mcCameraShot::kDollyCamMotionType:
		{
			Matrix34 &camera = Camera->Camera;
			mcCameraDolly &dolly = Shot.Dolly;
			dolly.Update(Car->Matrix.d, seconds);
			float position = dolly.Position;
			if (position < 0.0f)
				position = 0.0f;
			else if (position > 1.0f)
				position = 1.0f;
			dolly.GetPoint(camera.d, position);
			float distance = camera.d.FlatDist(Car->Matrix.d);
			camera.d.y += dolly.GetHeight(distance);
			LookAt(camera.d, Car->Matrix.d);
		}
		break;
	case mcCameraShot::kFollowTargetMotionType:
		UpdateFollow();
		break;
	case mcCameraShot::kPovCamMotionType:
		UpdatePov();
		break;
	case mcCameraShot::kRevolveCamMotionType:
		UpdateRevolve();
		break;
	case mcCameraShot::kEllipsoidCamMotionType:
		{
			phInst *inst = Car->Sim->GetInst();
			Vector3 position;
			if (Shot.Ellipsoid.Probed)
				position = Camera->Camera.d;
			else
				Shot.Ellipsoid.GetPoint(inst->Matrix, Car, &Shot.EllipsoidMatrix, position);
			LookAt(position, Car->Matrix.d);
		}
		break;
	case mcCameraShot::kFixedCamMotionType:
		{
			Vector3 above = Camera->Camera.d;
			above.y += 10.0f;
			Vector3 top;
			ProbeCamera(Car, top, Camera->Camera.d, above, CameraRadius, 0x10001);
			Vector3 position;
			ProbeLargeCamera(Car, position, top, Camera->Camera.d);
			Camera->Camera.d = position;
		}
		break;
	default:
		{
			Matrix34 &camera = Camera->Camera;
			if (Shot.BackOff) {
				Vector3 direction = Shot.Position - Car->Sim->GetMatrix().d;
				direction.Normalize();
				camera.d.AddScaled(Shot.Position, direction, Shot.BackOffDist);
			}
			LookAt(camera.d, Car->Matrix.d);
		}
		break;
	}
	UpdateZoom();
}

// 0x00472D20
mcCameraMan::mcCameraMan()
{
	PointCamera = NEW mcManCS;
	Camera = PointCamera;
	PovOffset.Set(0.0f, 1.38f, 1.16f);
	PovTarget.Set(0.0f, 0.538f, -1.289f);
	MinFollowDist2 = 4.0f;
	Reset();
}

// LINK merged what follows with functions of other files.
// 0x004BD000
bool mcCameraMan::FUN_004bd000() const
{
	return false;
}
