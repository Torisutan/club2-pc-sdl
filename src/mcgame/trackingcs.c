#include "mcgame/trackingcs.h"

#include <math.h>
#include "data/parser.h"
#include "vector/mathutil.h"
#include "vehicle/transmission.h"


// 0x0046EFA0
mcTrackCS::mcTrackCS()
{
	TrackTo.Set(0.0f, 1.5f, 0.5f);
	Offset.Set(0.0f, 0.2f, 6.0f);
	CollideHeight = 0.5f;
	AppXRot = 8.0f;
	AppYPos = 5.0f;
	MinAppXZPos = 2.4f;
	MaxAppXZPos = 7.0f;
	MinSpeed = 1.0f;
	MaxSpeed = 20.0f;
	AppInc = 3.0f;
	AppDec = 8.0f;
	HillLerp = 0.15f;
	BlendTime = 0.33f;
	SSSpeedMin = 15.0f;
	SSSpeedMax = 55.0f;
	SSFovMin = 40.0f;
	SSFovMax = 60.0f;
	SSDistScale = 0.7f;
	SSDistMin = 5.0f;
	SSDistMax = 7.0f;
	SSFilter = 0.1f;
	JoltAmplitude = 0.2f;
	CollideFlags = 0x11;
	SSSpeed = 0.0f;
}

// 0x0046F0C0
mcTrackCS::~mcTrackCS()
{
}

// 0x0046F0D0
void mcTrackCS::AfterLoad()
{
	camTrackCS::AfterLoad();
	if (SSDistMin == 0.0f)
		SSDistMin = GetMinDist();
	if (SSDistMax == 0.0f)
		SSDistMax = GetMaxDist();
}

// 0x0046F120
void mcTrackCS::Reset()
{
	CameraFOV = GetSSFovMin();
	camTrackCS::Reset();
	float speed = 0.0f;
	if (Sim && Sim->Transmission->CurrentGear)
		speed = Sim->GetSpeed();
	SSSpeed = speed;
}

// 0x0046F170
void mcTrackCS::Update()
{
	vehCarSim *sim = GetSim();
	float speed = sim->GetSpeed();
	if (!sim->Transmission->CurrentGear)
		speed = 0.0f;
	SSSpeed = (1.0f - SSFilter) * SSSpeed + SSFilter * speed;
	float amount = EaseIn(Ramp(SSSpeed, SSSpeedMin, SSSpeedMax));

	float fov = Lerp(amount, SSFovMin, SSFovMax);
	if (sim->SSTurbo)
		fov += sim->SSTurbo->FOV;
	if (sim->Nitro)
		fov += sim->Nitro->FOV;
	CameraFOV = fov;

	float scale = Lerp(amount, 1.0f, SSDistScale);
	MinDist = GetSSDistMin() * scale;
	MaxDist = GetSSDistMax() * scale;
	if (speed < 50.0f * MPH)
		CollideFlags |= 0x20000;
	else
		CollideFlags &= ~0x20000;
	camTrackCS::Update();
}

// 0x0046F2D0
void mcTrackCS::SetDistances()
{
	float distance = fabsf(Offset.z);
	SSDistMin = distance * 0.9f;
	SSDistMax = distance * 1.25f;
}

// 0x0046F300
void mcTrackCS::FileIO(datParser &parser)
{
	parser.AddValue("BlendTime", &BlendTime);
	parser.AddValue("BlendGoal", &BlendGoal);
	parser.AddValue("ApproachOn", &ApproachOn);
	parser.AddValue("AppAppOn", &AppAppOn);
	parser.AddValue("AppRot", &AppRot);
	parser.AddValue("AppXRot", &AppXRot);
	parser.AddValue("AppYPos", &AppYPos);
	parser.AddValue("AppApp", &AppApp);
	parser.AddValue("AppRotMin", &AppRotMin);
	parser.AddValue("AppPosMin", &AppPosMin);
	parser.AddValue("LookAbove", &LookAbove);
	parser.AddValue("TrackTo", &TrackTo);
	parser.AddValue("LookAt", &LookAt);
	parser.AddValue("Offset", &Offset);
	parser.AddValue("CollideType", &CollideType);
	parser.AddValue("CollideHeight", &CollideHeight);
	parser.AddValue("MinMaxOn", &MinMaxOn);
	parser.AddValue("TrackBreak", &TrackBreak);
	parser.AddValue("MinAppXZPos", &MinAppXZPos);
	parser.AddValue("MaxAppXZPos", &MaxAppXZPos);
	parser.AddValue("MinSpeed", &MinSpeed);
	parser.AddValue("MaxSpeed", &MaxSpeed);
	parser.AddValue("AppInc", &AppInc);
	parser.AddValue("AppDec", &AppDec);
	parser.AddValue("MinHardSteer", &MinHardSteer);
	parser.AddValue("DriftDelay", &DriftDelay);
	parser.AddValue("VertOffset", &VertOffset);
	parser.AddValue("FrontRate", &FrontRate);
	parser.AddValue("RearRate", &RearRate);
	parser.AddValue("FlipDelay", &FlipDelay);
	parser.AddValue("SteerOn", &SteerOn);
	parser.AddValue("SteerMin", &SteerMin);
	parser.AddValue("SteerAmt", &SteerAmt);
	parser.AddValue("HillMin", &HillMin);
	parser.AddValue("HillMax", &HillMax);
	parser.AddValue("HillLerp", &HillLerp);
	parser.AddValue("ReverseOn", &ReverseOn);
	parser.AddValue("RevDelay", &RevDelay);
	parser.AddValue("RevOnApp", &RevOnApp);
	parser.AddValue("RevOffApp", &RevOffApp);
	parser.AddValue("JoltDuration", &JoltDuration);
	parser.AddValue("JoltAmplitude", &JoltAmplitude);
	parser.AddValue("SSSpeedMin", &SSSpeedMin);
	parser.AddValue("SSSpeedMax", &SSSpeedMax);
	parser.AddValue("SSFovMin", &SSFovMin);
	parser.AddValue("SSFovMax", &SSFovMax);
	parser.AddValue("SSDistScale", &SSDistScale);
	parser.AddValue("SSDistMin", &SSDistMin);
	parser.AddValue("SSDistMax", &SSDistMax);
	parser.AddValue("SSFilter", &SSFilter);
}
