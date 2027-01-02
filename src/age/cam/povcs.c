#include "cam/povcs.h"
#include "data/parser.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vehicle/sim.h"
#include "vector/sumorder.h"


// 0x0057B870
camPovCS::camPovCS()
{
	LastPosition.Zero();
	ApproachOn = 1;
	AppAppOn = 1;
	AppRot = 28.0f;
	AppXZPos = 28.0f;
	AppYPos = 28.0f;
	Sim = 0;
	Angle = 0.0f;
	Pitch = 0.0f;
	AppRotMin = 0.0f;
	AppPosMin = 0.0f;
	LookAt = 0.0f;
	Resetting = 0;
	Unknown104 = 0;
	BlendTime = 1.2f;
	CameraFOV = 60.0f;
	CameraNear = 3.0f;
	CameraFar = 1600.0f;
	MinDist = 1.74f;
	MaxDist = 1.8f;
	BlendGoal = 1.0f;
	AppApp = 0.7f;
	Offset.Set(0.0f, 1.6f, 0.7f);
	ReverseOffset.Set(0.0f, 1.7f, 0.75f);
	POVJitterAmp = 0.0f;
	Yaw = 0.0f;
	CollideFlags = 31;
	CollideRadius = 1.0f;
}

// 0x0057B990
camPovCS::~camPovCS()
{
}

// 0x0057B9A0
void camPovCS::Reset()
{
	Resetting = 1;
	LastPosition = Target->d;
	JoltTime = 0.0f;
}

// 0x0057B9E0
void camPovCS::FileIO(datParser &parser)
{
	camAppCS::FileIO(parser);
	parser.AddValue("Offset", &Offset);
	parser.AddValue("ReverseOffset", &ReverseOffset);
	parser.AddValue("Pitch", &Pitch);
	parser.AddValue("POVJitterAmp", &POVJitterAmp);
	parser.AddValue("JoltDuration", &JoltDuration);
	parser.AddValue("JoltAmplitude", &JoltAmplitude);
	parser.AddValue("CollideRadius", &CollideRadius);
}

// 0x0057BAB0
void camPovCS::AfterLoad()
{
	CameraNear = 0.1f;
}

// 0x0057BAE0
void camPovCS::UpdatePOV()
{
	Goal.Identity();
	Goal.d = ReverseOn == -1 ? ReverseOffset : Offset;
	Goal.Dot(*Target);

	float pitch = ReverseOn == -1 ? -Pitch : Pitch;
	if (pitch != 0.0f)
		Goal.Rotate(Goal.a, pitch);

	float angle = ReverseOn == -1 ? PI : Angle;
	if (Yaw != 0.0f)
		angle = Yaw;
	if (angle != 0.0f)
		Goal.Rotate(Goal.b, angle);

	if (Target)
		TransformInOrder<231, 123, 123>(LookAtPosition, TrackTo, *Target);
	ApproachIt();

	phIntersection intersection;
	if (PHLEVEL->TestSphere(Camera.d, CollideRadius, &intersection, Sim->GetInst(), CollideFlags))
		Camera.d.AddScaled(intersection.Normal, intersection.Depth);
}

// 0x0057BC70
void camPovCS::Update()
{
	UpdatePOV();
	UpdateJolt();
	if (Resetting)
		Resetting = 0;
}
