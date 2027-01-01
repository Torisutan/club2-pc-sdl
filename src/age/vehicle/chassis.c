// Names: see chassis.h. #line gives an allocation its original line number, which the exe holds.
#include "chassis.h"
#include "aero.h"
#include "axle.h"
#include "bound.h"
#include "collider.h"
#include "drivetrain.h"
#include "engine.h"
#include "manager.h"
#include "splash.h"
#include "suspension.h"
#include "transmission.h"
#include "wheel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/level.h"
#include "ph/mathinertia.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <string.h>
#include "vehicle/chassis.h"
#include "vehicle/aero.h"
#include "vehicle/axle.h"
#include "vehicle/bound.h"
#include "vehicle/collider.h"
#include "vehicle/drivetrain.h"
#include "vehicle/engine.h"
#include "vehicle/manager.h"
#include "vehicle/splash.h"
#include "vehicle/suspension.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"


#define DEG_TO_RAD 0.01745f

bool vehChassis::UpdatePushes;

// 0x00568CA0
vehChassis::vehChassis()
{
	Aero = 0;
	Fluid = 0;
	Engine = 0;
	Transmission = 0;
	DrivetrainCount = 0;
	Drivetrains = 0;
	Freetrain = 0;
	WheelCount = 0;
	WheelFrontLeft = 0;
	WheelFrontRight = 0;
	WheelBackLeft = 0;
	WheelBackRight = 0;
	WheelExtraLeft = 0;
	WheelExtraRight = 0;
	AxleCount = 0;
	AxleFront = 0;
	AxleBack = 0;
	SuspensionCount = 0;
	ShaftBackLeft = 0;
	ShaftBackRight = 0;
	ArmFrontLeft = 0;
	ArmFrontRight = 0;
	ArmBackLeft = 0;
	ArmBackRight = 0;
	ShockFrontLeft = 0;
	ShockFrontRight = 0;
	ShockBackLeft = 0;
	ShockBackRight = 0;
	DrivetrainType = DRIVETRAIN_REAR;
	AirGravity = 0.0f;
	BoundElasticity = 0.5f;
	BoundFriction = 0.75f;
	Mass = 2000.0f;
	BoundGravity = 2.0f;
	InertiaBox.Set(0.0f, 0.0f, 0.0f);
	Size.Set(2.0f, 1.0f, 3.0f);
	ProbeFlags = phLevel::AllTypes;
	ProbeCenter.Set(0.0f, 0.0f, 0.0f);
	ProbeRadius = 0.0f;
}

// 0x00568DD0
vehChassis::~vehChassis()
{
	if (Collider->LevelIndex != phInst::NoLevelIndex && PHLEVEL)
		PHLEVEL->DeleteObject(Collider->LevelIndex);
	delete Aero;
	delete Fluid;
	delete Engine;
	delete Transmission;
	delete[] Wheels;
	delete[] Drivetrains;
	delete[] Axles;
	delete[] Suspensions;
	delete Collider->InertialCS;
	delete Collider;
}

// 0x00568EE0
void vehChassis::Reset()
{
	vehSim::Reset();
	Aero->Reset();
	Fluid->Reset();
	Engine->Reset();
	Transmission->Reset();

	int i;
	for (i = 0; i < DrivetrainCount; i++)
		Drivetrains[i].Reset();
	for (i = 0; i < WheelCount; i++)
		Wheels[i].Reset();
	for (i = 0; i < AxleCount; i++)
		Axles[i].Reset();
	for (i = 0; i < SuspensionCount; i++)
		Suspensions[i].Reset();

	Matrix34 matrix;
	matrix.d = ResetPosition;
	matrix.FromEulersZXY(ResetRotation);
	if (PHLEVEL) {
		int levelIndex = Collider->LevelIndex;
		if (levelIndex != phInst::NoLevelIndex) {
			if (PHLEVEL->IsRemoved(levelIndex))
				PHLEVEL->EnableObject(levelIndex, 0);
			PHLEVEL->MoveActive(levelIndex, matrix);
		}
	}

	phInertialCS *inertialCS = Collider->InertialCS;
	if (inertialCS) {
		inertialCS->SetVelocity(ResetVelocity);
		inertialCS->SetAngVelocity(ResetAngVelocity);
	}
}

// 0x00569040
void vehChassis::MakeCollider(const char *name, phInst *inst)
{
#line 154
	Collider = NEW vehCollider(this);

	char boundName[64];
	strcpy(boundName, name);
	strcat(boundName, "_bound");
	phBound *bound = vehBound::Load(boundName);
	if (bound) {
		Collider->Bound = bound;
		bound->GetSize(Size);
		Size.y = bound->Max.y;
	} else
		Errorf("vehChassis::MakeCollider(): File %s not found", boundName);

	if (InertiaBox.x == 0.0f && InertiaBox.y == 0.0f && InertiaBox.z == 0.0f) {
		InertiaBox.Scale(Size, 1.25f);
		Unknown48.Set(1.25f, 1.25f, 1.25f);
	}

#line 178
	phInertialCS *inertialCS = NEW phInertialCS;
	inertialCS->MaxAngSpeed.Set(2.0f * PI);
	inertialCS->MaxSpeed = 111.75f;
	inertialCS->InitBoxMass(Mass, InertiaBox.x, InertiaBox.y, InertiaBox.z);
	inertialCS->Reset();
	Collider->InertialCS = inertialCS;

	phArchetype *archetype = phArchetypeMgr::GetInstance()->CreateArchetype(bound, boundName, false, phArchetype::ARCHETYPE_PHYS,
		phArchetype::DefaultDensity);
	archetype->SetMass(inertialCS->GetMass());
	archetype->SetAngInertia(inertialCS->AngInertia);
	archetype->SetTypeFlags(0x40, true);
	inst->SetArchetype(archetype);
	inst->Matrix.Identity3x3();
	inst->Matrix.d.Set(0.0f, 0.0f, 0.0f);
	phCollider *collider = Collider;
	collider->Init(inst, inertialCS, 0);
	if (PHLEVEL)
		PHLEVEL->AddActiveObject(collider, false);
}

// 0x005692B0
void vehChassis::MakeAero(const char *name)
{
#line 208
	Aero = NEW vehAero;
	Aero->Init(this);
}

// 0x00569300
void vehChassis::MakeFluid(const char *name)
{
#line 216
	Fluid = NEW vehSplash;
	Fluid->Init(this, Collider->Bound->Min, Collider->Bound->Max);
}

// 0x00569350
void vehChassis::MakeEngine(const char *name)
{
#line 221
	Engine = NEW vehEngine;
	Engine->Init(this, name, "engine");
}

// 0x005693A0
void vehChassis::MakeTransmission(const char *name)
{
#line 225
	Transmission = NEW vehTransmission;
	Transmission->Init(this);
}

// 0x005693F0
void vehChassis::MakeDrivetrains(const char *name)
{
#line 295
	Drivetrains = NEW vehDrivetrain[2];
	Drivetrains[0].Init(this, Transmission, Engine);
	DrivetrainCount++;
	Freetrain = &Drivetrains[1];
	Freetrain->Init(this, 0, 0);
	DrivetrainCount++;
}

// 0x005694E0
void vehChassis::MakeAxles(const char *name)
{
#line 307
	Axles = NEW vehAxle[2];
	if (WheelFrontLeft && WheelFrontRight) {
		AxleFront = &Axles[AxleCount];
		AxleFront->Init(this, name, "axle0", WheelFrontLeft, WheelFrontRight);
		AxleCount++;
	}
	if (WheelBackLeft && WheelBackRight) {
		AxleBack = &Axles[AxleCount];
		AxleBack->Init(this, name, "axle1", WheelBackLeft, WheelBackRight);
		AxleCount++;
	}
}

// 0x00569610
void vehChassis::MakeSuspensions(const char *name)
{
#line 326
	Suspensions = NEW vehSuspension[CountPivots(name, "shock", 6) + CountPivots(name, "arm", 6) + CountPivots(name, "shaft", 6)];

	if (PivotExists(name, "shock0")) {
		ShockFrontLeft = &Suspensions[SuspensionCount];
		ShockFrontLeft->Init(this, name, "shock0", WheelFrontLeft);
		SuspensionCount++;
	}
	if (PivotExists(name, "shock1")) {
		ShockFrontRight = &Suspensions[SuspensionCount];
		ShockFrontRight->Init(this, name, "shock1", WheelFrontRight);
		SuspensionCount++;
	}
	if (PivotExists(name, "shock2")) {
		ShockBackLeft = &Suspensions[SuspensionCount];
		ShockBackLeft->Init(this, name, "shock2", WheelBackLeft);
		SuspensionCount++;
	}
	if (PivotExists(name, "shock3")) {
		ShockBackRight = &Suspensions[SuspensionCount];
		ShockBackRight->Init(this, name, "shock3", WheelBackRight);
		SuspensionCount++;
	}
	if (PivotExists(name, "arm0")) {
		ArmFrontLeft = &Suspensions[SuspensionCount];
		ArmFrontLeft->Init(this, name, "arm0", WheelFrontLeft);
		SuspensionCount++;
	}
	if (PivotExists(name, "arm1")) {
		ArmFrontRight = &Suspensions[SuspensionCount];
		ArmFrontRight->Init(this, name, "arm1", WheelFrontRight);
		SuspensionCount++;
	}
	if (PivotExists(name, "arm2")) {
		ArmBackLeft = &Suspensions[SuspensionCount];
		ArmBackLeft->Init(this, name, "arm2", WheelBackLeft);
		SuspensionCount++;
	}
	if (PivotExists(name, "arm3")) {
		ArmBackRight = &Suspensions[SuspensionCount];
		ArmBackRight->Init(this, name, "arm3", WheelBackRight);
		SuspensionCount++;
	}
	if (PivotExists(name, "shaft2")) {
		ShaftBackLeft = &Suspensions[SuspensionCount];
		ShaftBackLeft->Init(this, name, "shaft2", WheelBackLeft);
		SuspensionCount++;
	}
	if (PivotExists(name, "shaft3")) {
		ShaftBackRight = &Suspensions[SuspensionCount];
		ShaftBackRight->Init(this, name, "shaft3", WheelBackRight);
		SuspensionCount++;
	}
}

// 0x00569960
void vehChassis::ConnectDrivetrains()
{
	if (Engine) {
		Engine->Transmission = Transmission;
		Engine->Drivetrain = &Drivetrains[0];
	}
	if (Transmission) {
		Transmission->Engine = Engine;
		Transmission->Drivetrain = &Drivetrains[0];
	}
	Drivetrains[0].WheelCount = 0;
	Freetrain->WheelCount = 0;
	if (!WheelCount)
		return;

	switch (DrivetrainType) {
	case DRIVETRAIN_REAR:
		Freetrain->AddWheel(WheelFrontLeft);
		if (WheelFrontRight)
			Freetrain->AddWheel(WheelFrontRight);
		Drivetrains[0].AddWheel(WheelBackLeft);
		if (WheelBackRight)
			Drivetrains[0].AddWheel(WheelBackRight);
		if (WheelExtraLeft)
			Drivetrains[0].AddWheel(WheelExtraLeft);
		if (WheelExtraRight)
			Drivetrains[0].AddWheel(WheelExtraRight);
		break;
	case DRIVETRAIN_FRONT:
		Freetrain->AddWheel(WheelBackLeft);
		Freetrain->AddWheel(WheelBackRight);
		Drivetrains[0].AddWheel(WheelFrontLeft);
		Drivetrains[0].AddWheel(WheelFrontRight);
		break;
	case DRIVETRAIN_ALL:
		Drivetrains[0].AddWheel(WheelFrontLeft);
		Drivetrains[0].AddWheel(WheelFrontRight);
		if (WheelBackLeft)
			Drivetrains[0].AddWheel(WheelBackLeft);
		if (WheelBackRight)
			Drivetrains[0].AddWheel(WheelBackRight);
		if (WheelExtraLeft)
			Drivetrains[0].AddWheel(WheelExtraLeft);
		if (WheelExtraRight)
			Drivetrains[0].AddWheel(WheelExtraRight);
		break;
	}
}

// 0x00569AB0
void vehChassis::Init(const char *name)
{
	SetName(name);
	Unknown08 |= 1;
	parFileIO::Load();
}

// 0x00569AE0
void vehChassis::AfterLoad()
{
	if (WheelFrontRight)
		WheelFrontRight->CopyVars(WheelFrontLeft);
	if (WheelBackRight)
		WheelBackRight->CopyVars(WheelBackLeft);
	if (WheelExtraLeft)
		WheelBackRight->CopyVars(WheelBackLeft);
	if (WheelExtraRight)
		WheelBackRight->CopyVars(WheelBackLeft);
	ConnectDrivetrains();

	if (Size.x == 0.0f || Size.y == 0.0f || Size.z == 0.0f) {
		GetBound()->GetSize(Size);
		Size.y = GetBound()->Max.y;
	}
	if (InertiaBox.x == 0.0f)
		InertiaBox.x = Size.x * 1.25f;
	if (InertiaBox.y == 0.0f)
		InertiaBox.y = Size.y * 1.25f;
	if (InertiaBox.z == 0.0f)
		InertiaBox.z = Size.z * 1.25f;
	GetICS()->InitBoxMass(Mass, InertiaBox.x, InertiaBox.y, InertiaBox.z);

	Vector3 angInertia;
	ComputeBoxAngInertia(Mass, Size.x, Size.y, Size.z, angInertia);
	Unknown48 = GetICS()->AngInertia;
	Unknown48.Divide(angInertia);

	((vehBound *)GetBound())->SetFriction(BoundFriction);
	((vehBound *)GetBound())->SetElasticity(BoundElasticity);
	GetBound()->SetCentroid(-ModelOffset);

	phArchetype *archetype = Collider->Inst->Archetype;
	archetype->SetGravityScale(BoundGravity);
	archetype->SetMass(GetICS()->GetMass());
	archetype->SetAngInertia(GetICS()->AngInertia);

	Engine->ComputeConstants();
	Transmission->ComputeConstants();
	if (AxleFront)
		AxleFront->ComputeConstants();
	if (AxleBack)
		AxleBack->ComputeConstants();
	if (WheelFrontLeft)
		WheelFrontLeft->ComputeConstants();
	if (WheelBackLeft)
		WheelBackLeft->ComputeConstants();
	if (WheelFrontRight)
		WheelFrontRight->ComputeConstants();
	if (WheelBackRight)
		WheelBackRight->ComputeConstants();
	if (WheelExtraLeft) {
		WheelExtraLeft->ComputeConstants();
		float load = (WheelBackLeft->NormalLoad + WheelExtraLeft->NormalLoad) * 0.5f;
		WheelExtraLeft->SetNormalLoad(load);
		WheelBackLeft->SetNormalLoad(load);
	}
	if (WheelExtraRight) {
		WheelExtraRight->ComputeConstants();
		float load = (WheelBackRight->NormalLoad + WheelExtraRight->NormalLoad) * 0.5f;
		WheelExtraRight->SetNormalLoad(load);
		WheelBackRight->SetNormalLoad(load);
	}

	// Both ends of all probes, in the space of the car.
	Vector3 points[MaxWheels * 2];
	int count = 0;
	for (int i = 0; i < WheelCount; i++) {
		vehWheel *wheel = &Wheels[i];
		Vector3 top, bottom;
		top.AddScaled(wheel->Center, YAXIS, wheel->SuspensionLimit + 0.5f);
		bottom.AddScaled(wheel->Center, YAXIS, -(wheel->Radius * 1.414f + wheel->SuspensionExtent));
		if (wheel->ProbeInnerSide) {
			top.AddScalar(wheel->InnerOffset);
			bottom.AddScalar(wheel->InnerOffset);
		}
		points[count++] = top;
		points[count++] = bottom;
	}
	Vector3 min, max;
	ComputeBoundSphere(count, points, sizeof(Vector3), &min, &max, &ProbeCenter, &ProbeRadius);
	ProbeExtent = ProbeCenter - min;
	Vector3 extent;
	extent.Subtract(max, ProbeCenter);
	ProbeExtent.TakeMax(extent);
}

// 0x0056A030
int vehChassis::OnGround()
{
	int count = 0;
	for (int i = 0; i < WheelCount; i++) {
		if (Wheels[i].OnGround)
			count++;
	}
	return count;
}

// 0x0056A060
int vehChassis::BottomedOut()
{
	int count = 0;
	for (int i = 0; i < WheelCount; i++) {
		if (Wheels[i].BottomedOut)
			count++;
	}
	return count;
}


// 0x0056A090
void vehChassis::UpdateInputs()
{
	float steering = Steering;
	float brakes = Brakes;
	float throttle = Throttle;
	float handbrake = Handbrake < 0.0f ? -Handbrake : 0.0f;
	WheelFrontLeft->SetInputs(steering, brakes, handbrake);
	if (WheelFrontRight)
		WheelFrontRight->SetInputs(steering, brakes, handbrake);

	handbrake = Max(Handbrake, 0.0f);
	WheelBackLeft->SetInputs(-steering, brakes, (Steering > 0.0f ? 1.0f - Steering : 1.0f) * handbrake);
	if (WheelBackRight)
		WheelBackRight->SetInputs(-steering, brakes, (Steering < 0.0f ? Steering + 1.0f : 1.0f) * handbrake);
	if (WheelExtraLeft)
		WheelExtraLeft->SetInputs(-steering, brakes, (Steering < 0.0f ? Steering + 1.0f : 1.0f) * handbrake);
	if (WheelExtraRight)
		WheelExtraRight->SetInputs(-steering, brakes, (Steering < 0.0f ? Steering + 1.0f : 1.0f) * handbrake);

	Transmission->Disengaged = false;
	if (Throttle <= 0.01f && Speed <= 1.0f)
		HoldStill = true;
	else if (Throttle > 0.01f || Speed > 2.0f)
		HoldStill = false;

	if (HoldStill) {
		WheelFrontLeft->FUN_0056e720(1.0f);
		WheelBackLeft->FUN_0056e720(1.0f);
		if (WheelFrontRight)
			WheelFrontRight->FUN_0056e720(1.0f);
		if (WheelBackRight)
			WheelBackRight->FUN_0056e720(1.0f);
		if (WheelExtraLeft)
			WheelExtraLeft->FUN_0056e720(1.0f);
		if (WheelExtraRight)
			WheelExtraRight->FUN_0056e720(1.0f);
	}

	if (throttle > 0.95f && brakes > 0.95f
		&& (Transmission->CurrentGear == vehTransmission::GEAR_FIRST || Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)) {
		if (Drivetrains[0].WheelCount == WheelCount) {
			Transmission->Disengaged = true;
			Transmission->FUN_005677e0(1);
		} else {
			int i;
			if (Freetrain) {
				for (i = 0; i < Freetrain->WheelCount; i++)
					Freetrain->Wheels[i]->FUN_0056e720(1.0f);
			}
			for (i = 0; i < Drivetrains[0].WheelCount; i++)
				Drivetrains[0].Wheels[i]->FUN_0056e720(0.0f);
		}
	}

	Engine->ThrottleInput = throttle;
	if (Engine->BoostTimer > 0.0f && (Brakes > 0.0f || Handbrake > 0.0f || Throttle <= 0.0f))
		Engine->StopBoost();
}

// 0x0056A410
void vehChassis::ProbeGround()
{
	if (!PHLEVEL)
		return;
	if (WheelCount <= 0)
		return;

	const phInst *inst = Collider->Inst;
	const phSegment *probes[MaxWheels];
	phIntersection *contacts[MaxWheels];
	int i;
	for (i = 0; i < WheelCount; i++) {
		probes[i] = &Wheels[i].Probe;
		contacts[i] = &Wheels[i].Contact;
	}

	Matrix34 matrix;
	matrix.Set(Collider->Inst->Matrix);
	Vector3 center;
	center.Set(ProbeCenter);
	center.Dot(matrix);
	matrix.d = ProbeExtent;
	PHLEVEL->TestSegments(WheelCount, probes, &center, ProbeRadius, &matrix, contacts, inst, ProbeFlags);

	for (i = 0; i < WheelCount; i++)
		Wheels[i].Hit = contacts[i]->Inst != 0;
}

// 0x0056A5E0
void vehChassis::Update()
{
	vehSim::Update();
}

// 0x0056A5F0
void vehChassis::UpdateForces()
{
	vehSim::UpdateForces();
	if (vehManager::GetInstance())
		return;

	UpdateInputs();
	Engine->Update();
	Transmission->Update();
	Aero->Update();
	Fluid->Update();

	int i;
	for (i = 0; i < WheelCount; i++)
		Wheels[i].FUN_0056d870();
	if (PHLEVEL) {
		for (i = 0; i < WheelCount; i++) {
			vehWheel *wheel = &Wheels[i];
			wheel->Hit = PHLEVEL->TestSegment(&wheel->Probe, &wheel->Contact, wheel->CarSim->GetInst(), phLevel::AllTypes);
		}
	}
	Drivetrains[0].Update();
	if (Freetrain && Freetrain->WheelCount)
		Freetrain->Update();
	for (i = 0; i < WheelCount; i++)
		Wheels[i].Update();
	for (i = 0; i < AxleCount; i++)
		Axles[i].Update();
	for (i = 0; i < SuspensionCount; i++)
		Suspensions[i].Update();
	if (UpdatePushes)
		ApplyPush();
}


// 0x0056A760
void vehChassis::ApplyPush()
{
	if (BottomedOut() <= 0)
		return;

	const Vector3 &push = Collider->InertialCS->LastPush;
	Collider->Inst->Matrix.d.Add(push);
	if (Engine->EngineVisualMatrixPtr)
		Engine->EngineVisualMatrixPtr->d.Add(push);

	int i;
	for (i = 0; i < WheelCount; i++)
		Wheels[i].WheelMatrix.d.Add(push);
	for (i = 0; i < AxleCount; i++)
		Axles[i].AxleMatrix.d.Add(push);
	for (i = 0; i < SuspensionCount; i++)
		Suspensions[i].SuspensionMatrix.d.Add(push);
}

// 0x0056A880
void vehChassis::FileIO(datParser &parser)
{
	parser.AddValue("Mass", &Mass);
	parser.AddValue("Size", &Size);
	parser.AddValue("InertiaBox", &InertiaBox);
	parser.AddValue("CenterOfMass", &CenterOfMass);
	parser.AddValue("ModelOffset", &ModelOffset);
	parser.AddValue("BoundFriction", &BoundFriction);
	parser.AddValue("BoundElasticity", &BoundElasticity);
	parser.AddValue("BoundGravity", &BoundGravity);
	parser.AddValue("AirGravity", &AirGravity);
	parser.AddValue("DrivetrainType", &DrivetrainType);
	Aero->FileIO(*parser.AddParser("Aero"));
	Fluid->FileIO(*parser.AddParser("Fluid"));
	Engine->FileIO(*parser.AddParser("Engine"));
	Transmission->FileIO(*parser.AddParser("Trans"));
	Drivetrains[0].FileIO(*parser.AddParser("Drivetrain"));
	if (Freetrain)
		Freetrain->FileIO(*parser.AddParser("Freetrain"));
	if (WheelFrontLeft)
		WheelFrontLeft->FileIO(*parser.AddParser("WheelFront"));
	if (WheelBackLeft)
		WheelBackLeft->FileIO(*parser.AddParser("WheelBack"));
	if (AxleFront)
		AxleFront->FileIO(*parser.AddParser("AxleFront"));
	if (AxleBack)
		AxleBack->FileIO(*parser.AddParser("AxleBack"));
}

// 0x0056AAE0
void vehChassis::MakeWheels(const char *name)
{
#line 237
	Wheels = NEW vehWheel[CountPivots(name, "whl", MaxWheels)];
	if (PivotExists(name, "whl0")) {
		WheelFrontLeft = &Wheels[WheelCount];
		WheelFrontLeft->Init(this, name, "whl0", Collider->InertialCS);
		WheelFrontLeft->SteeringLimit = 30.0f * DEG_TO_RAD;
		char boundName[64];
		formatf(boundName, sizeof(boundName), "%s_whl0", name);
		phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, phArchetype::ARCHETYPE_PHYS);
		WheelCount++;
	}
	if (PivotExists(name, "whl1")) {
		WheelFrontRight = &Wheels[WheelCount];
		WheelFrontRight->Init(this, name, "whl1", Collider->InertialCS);
		WheelFrontLeft->SteeringLimit = 30.0f * DEG_TO_RAD;
		char boundName[64];
		formatf(boundName, sizeof(boundName), "%s_whl1", name);
		phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, phArchetype::ARCHETYPE_PHYS);
		WheelCount++;
	}
	if (PivotExists(name, "whl2")) {
		WheelBackLeft = &Wheels[WheelCount];
		WheelBackLeft->Init(this, name, "whl2", Collider->InertialCS);
		char boundName[64];
		formatf(boundName, sizeof(boundName), "%s_whl2", name);
		phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, phArchetype::ARCHETYPE_PHYS);
		WheelCount++;
	}
	if (PivotExists(name, "whl3")) {
		WheelBackRight = &Wheels[WheelCount];
		WheelBackRight->Init(this, name, "whl3", Collider->InertialCS);
		char boundName[64];
		formatf(boundName, sizeof(boundName), "%s_whl3", name);
		phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, phArchetype::ARCHETYPE_PHYS);
		WheelCount++;
	}
	if (PivotExists(name, "whl4")) {
		WheelExtraLeft = &Wheels[WheelCount];
		WheelExtraLeft->Init(this, name, "whl4", Collider->InertialCS);
		char boundName[64];
		formatf(boundName, sizeof(boundName), "%s_whl4", name);
		phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, phArchetype::ARCHETYPE_PHYS);
		WheelCount++;
	}
	if (PivotExists(name, "whl5")) {
		WheelExtraRight = &Wheels[WheelCount];
		WheelExtraRight->Init(this, name, "whl5", Collider->InertialCS);
		char boundName[64];
		formatf(boundName, sizeof(boundName), "%s_whl5", name);
		phArchetypeMgr::GetInstance()->GetArchetype(boundName, true, 0, phArchetype::ARCHETYPE_PHYS);
		WheelCount++;
	}
}
