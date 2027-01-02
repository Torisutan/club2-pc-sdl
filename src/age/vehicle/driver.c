// Names: see driver.h.
#include "driver.h"
#include "sim.h"
#include "core/output.h"
#include "data/parser.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "vehicle/driver.h"
#include "vehicle/sim.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"
#include "vector/sumorder.h"


// 0x0056AF30
vehDriver::~vehDriver()
{
}

// 0x0056AF40
void vehDriver::Reset()
{
	Pose.x = 0.0f;
	Pose.y = 0.0f;
	Pose.z = 0.0f;
	Velocity.Zero();
	Acceleration.Zero();
}

// 0x0056AF80
void vehDriver::Init(vehSim *carSim, const char *name)
{
	InertialCS = carSim->GetICS();
	BodyMatrix = &carSim->GetMatrix();
	SetName(name);
	Unknown08 |= 1;
	Load();
	GetPivot(DriverPivot, name, "driver");
	Flags |= FLAG_ACTIVE;
	DriverMatrix.Dot(DriverPivot, *BodyMatrix);

	char boundName[64];
	formatf(boundName, sizeof(boundName), "%s_%s", name, "driver");
	phArchetype *archetype = phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, 1);
	if (archetype) {
		Vector3 min;
		min.Set(archetype->Bound->Min);
		InvBoundZ = 1.0f / min.z;
		InvBoundY = 1.0f / min.y;
	}
}


// 0x0056B060
void vehDriver::Update()
{
	Vector3 velocity;
	TransformInOrder<231, 132, 132>(DriverMatrix.d, DriverPivot.d, *BodyMatrix);
	InertialCS->GetLocalFilteredVelocity(DriverMatrix.d, velocity);
	Acceleration.Subtract(velocity, Velocity);
	Acceleration.Scale(datTimeManager::GetInvSeconds());
	Velocity = velocity;

	float lift = -(Velocity.Dot(InertialCS->Matrix.b) * LiftVel) - InertialCS->Matrix.b.Dot(Acceleration) * LiftAcc;
	lift = Clamp(lift, LiftMin, LiftMax);
	float slide = -(Velocity.Dot(InertialCS->Matrix.c) * SlideVel) - InertialCS->Matrix.c.Dot(Acceleration) * SlideAcc;
	slide = Clamp(slide, SlideMin, SlideMax);
	float lean = -(InertialCS->AngVelocity.Dot(InertialCS->Matrix.b) * LeanVel) - InertialCS->Matrix.a.Dot(Acceleration) * LeanAcc;
	lean = Clamp(lean, LeanMin, LeanMax);
	Pose.x = Filter * lift + (1.0f - Filter) * Pose.x;
	Pose.y = Filter * slide + (1.0f - Filter) * Pose.y;
	Pose.z = Filter * lean + (1.0f - Filter) * Pose.z;

	DriverPivot.b.y = Pose.x * InvBoundY + 1.0f;
	DriverPivot.c.y = Pose.x * InvBoundZ;
	DriverPivot.b.z = Pose.y * InvBoundY;
	DriverPivot.c.z = Pose.y * InvBoundZ + 1.0f;
	DriverPivot.b.x = Pose.z * InvBoundY;
	DriverPivot.c.x = Pose.z * InvBoundZ;
	Transform3x3InOrder<231, 123, 123>(DriverMatrix.a, DriverPivot.a, *BodyMatrix);
	Transform3x3InOrder<231, 132, 132>(DriverMatrix.b, DriverPivot.b, *BodyMatrix);
	Transform3x3InOrder<231, 123, 123>(DriverMatrix.c, DriverPivot.c, *BodyMatrix);
}

// 0x0056B470
void vehDriver::FileIO(datParser &parser)
{
	parser.AddValue("Filter", &Filter);
	parser.AddValue("LiftVel", &LiftVel);
	parser.AddValue("LiftAcc", &LiftAcc);
	parser.AddValue("LiftMin", &LiftMin);
	parser.AddValue("LiftMax", &LiftMax);
	parser.AddValue("SlideVel", &SlideVel);
	parser.AddValue("SlideAcc", &SlideAcc);
	parser.AddValue("SlideMin", &SlideMin);
	parser.AddValue("SlideMax", &SlideMax);
	parser.AddValue("LeanVel", &LeanVel);
	parser.AddValue("LeanAcc", &LeanAcc);
	parser.AddValue("LeanMin", &LeanMin);
	parser.AddValue("LeanMax", &LeanMax);
}

// 0x0056B5D0
vehDriver::vehDriver()
{
	Flags = 0;
	InertialCS = 0;
	BodyMatrix = 0;
	DriverPivot.Identity();
	DriverMatrix.Identity();
	Filter = 0.1f;
	LiftVel = 0.05f;
	LiftAcc = 0.002f;
	LiftMin = -0.1f;
	LiftMax = 0.15f;
	SlideVel = 0.001f;
	SlideAcc = 0.015f;
	SlideMin = -0.2f;
	SlideMax = 0.1f;
	LeanVel = 0.1f;
	LeanAcc = 0.001f;
	LeanMin = -0.15f;
	LeanMax = 0.15f;
	InvBoundZ = 1.0f;
	InvBoundY = 1.0f;
	Reset();
}
