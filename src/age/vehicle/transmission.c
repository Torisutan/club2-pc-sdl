// Class, method and some member names: vehTransmission in OpenMM2, code/midtown2/veh/vehtransmission.h (GPL-3.0),
// and the Midtown Madness 2 linker map. The members that FileIO does not name are ours.
#include "transmission.h"
#include "drivetrain.h"
#include "engine.h"
#include "wheel.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "vector/vector3.h"


// Both names are ours. The second is a speed of one mile per hour.
const float MetersPerMile = 1609.344f;
static float MetersPerMinute = MetersPerMile * (1.0f / 60.0f);

// 0x00567970
vehTransmission::vehTransmission()
{
	Engine = 0;
	Drivetrain = 0;

	ManualRatios[GEAR_REVERSE] = -10.0f;
	AutoRatios[GEAR_REVERSE] = -10.0f;
	UpshiftRPM[GEAR_REVERSE] = 0.0f;
	DownshiftMinRPM[GEAR_REVERSE] = 0.0f;
	DownshiftMaxRPM[GEAR_REVERSE] = 0.0f;

	ManualRatios[GEAR_NEUTRAL] = 0.0f;
	AutoRatios[GEAR_NEUTRAL] = 0.0f;
	UpshiftRPM[GEAR_NEUTRAL] = 0.0f;
	DownshiftMinRPM[GEAR_NEUTRAL] = 0.0f;
	DownshiftMaxRPM[GEAR_NEUTRAL] = 0.0f;

	for (int i = GEAR_FIRST; i < MaxGears; i++) {
		ManualRatios[i] = 30.0f / i;
		AutoRatios[i] = 30.0f / i;
		UpshiftRPM[i] = 6000.0f;
		DownshiftMinRPM[i] = 2000.0f;
		DownshiftMaxRPM[i] = 2000.0f;
	}

	ManualNumGears = 7;
	AutoNumGears = 6;
	Mode = MODE_AUTOMATIC;
	GearChangeTime = 0.8f;
	UpshiftBias = 0.05f;
	DownshiftBiasMin = 0.05f;
	DownshiftBiasMax = 0.3f;
	MaxDownshifts = 7;
	GearBias = 0.5f;
	Reverse = 30.0f;
	Low = 25.0f;
	High = 100.0f;
	Reset();
}

// 0x00567780
vehTransmission::~vehTransmission()
{
}

// 0x00567790
void vehTransmission::Reset()
{
	CurrentGear = GEAR_FIRST;
	GearTime = 0.0f;
	ShiftDirection = 1;
	Disengaged = false;
}

// 0x00567A80
void vehTransmission::ComputeConstants()
{
	int i;

	AutoRatios[GEAR_REVERSE] = -GearRatioFromMPH(Reverse);
	AutoRatios[GEAR_NEUTRAL] = 0.0f;
	AutoRatios[GEAR_FIRST] = GearRatioFromMPH(Low);
	AutoRatios[AutoNumGears - 1] = GearRatioFromMPH(High);

	// A geometric series from Low to High. GearBias moves the gears in between closer to High.
	int forward = AutoNumGears - 2;
	if (forward > 2) {
		float step = (float)pow(AutoRatios[AutoNumGears - 1] / AutoRatios[GEAR_FIRST], 1.0f / (forward - 1));
		for (i = 1; i < forward - 1; i++)
			AutoRatios[i + 2] = Mul(pow(step, i - GearBias * ((float)(i - forward + 1) * i) / (forward - 1)), AutoRatios[GEAR_FIRST]);
	}

	for (i = GEAR_FIRST; i < AutoNumGears - 1; i++) {
		float ratio = AutoRatios[i + 1] / AutoRatios[i];

		// Shift up where the next gear gives as much power as this one.
		float low = Engine->OptRPM;
		float high = Engine->MaxRPM;
		if (ratio * Engine->OptRPM < high)
			high = Engine->OptRPM / ratio;
		while (high - low > 1.0f) {
			float rpm = (low + high) * 0.5f;
			float speed = rpm * (2.0f * PI / 60.0f);
			if (Engine->CalcPowerAtFullThrottle(speed) < Engine->CalcPowerAtFullThrottle(speed * ratio))
				high = rpm;
			else
				low = rpm;
		}

		float rpm = (low + high) * 0.5f;
		UpshiftRPM[i] = (1.0f - UpshiftBias) * rpm;
		DownshiftMinRPM[i + 1] = (1.0f - DownshiftBiasMin) * rpm * ratio;
		DownshiftMaxRPM[i + 1] = (1.0f - DownshiftBiasMax) * rpm * ratio;
	}
	UpshiftRPM[AutoNumGears - 1] = Engine->MaxRPM;
	DownshiftMinRPM[GEAR_FIRST] = 0.0f;
	DownshiftMaxRPM[GEAR_FIRST] = 0.0f;

	ManualRatios[GEAR_REVERSE] = -GearRatioFromMPH(Reverse);
	ManualRatios[GEAR_NEUTRAL] = 0.0f;
	ManualRatios[GEAR_FIRST] = GearRatioFromMPH(Low);
	ManualRatios[ManualNumGears - 1] = GearRatioFromMPH(High);
	forward = ManualNumGears - 2;
	if (forward > 2) {
		float step = (float)pow(ManualRatios[ManualNumGears - 1] / ManualRatios[GEAR_FIRST], 1.0f / (forward - 1));
		for (i = 1; i < forward - 1; i++)
			ManualRatios[i + 2] = Mul(pow(step, i - GearBias * ((float)(i - forward + 1) * i) / (forward - 1)), ManualRatios[GEAR_FIRST]);
	}
}

// 0x005677B0
float vehTransmission::GearRatioFromMPH(float mph)
{
	float wheelRPM = MetersPerMinute * mph * (0.5f / PI);
	if (Drivetrain->WheelCount > 0)
		wheelRPM /= Drivetrain->Wheels[0]->Radius;
	return Engine->OptRPM / wheelRPM;
}

// 0x00567DB0
int vehTransmission::Upshift()
{
	if (Mode == MODE_MANUAL) {
		if (CurrentGear < ManualNumGears - 1)
			SetCurrentGear(CurrentGear + 1);
	} else if (Mode == MODE_AUTOMATIC) {
		if (CurrentGear < GEAR_FIRST)
			SetCurrentGear(CurrentGear + 1);
	}
	return CurrentGear;
}

// 0x00567DE0
int vehTransmission::Downshift()
{
	if (Mode == MODE_MANUAL) {
		if (CurrentGear > GEAR_FIRST)
			SetCurrentGear(CurrentGear - 1);
	} else if (Mode == MODE_AUTOMATIC) {
		if (CurrentGear >= GEAR_FIRST)
			SetCurrentGear(GEAR_NEUTRAL);
		else if (CurrentGear >= GEAR_NEUTRAL)
			SetCurrentGear(GEAR_REVERSE);
	}
	return CurrentGear;
}

// 0x00567E30
void vehTransmission::Update()
{
	if (Mode == MODE_AUTOMATIC && CurrentGear > GEAR_NEUTRAL && GearTime > GearChangeTime && !ShiftDirection) {
		bool grip = false;
		bool onGround = false;
		for (int i = 0; i < Drivetrain->WheelCount; i++) {
			vehWheel *wheel = Drivetrain->Wheels[i];
			if (wheel->Slip < 0.9f)
				grip = true;
			if (wheel->OnGround)
				onGround = true;
		}

		if (CurrentGear < AutoNumGears - 1 && Engine->CurrentRPM > UpshiftRPM[CurrentGear] && onGround == true && grip == true && !Disengaged) {
			SetCurrentGear(CurrentGear + 1);
		} else {
			int shifts = MaxDownshifts;
			while (CurrentGear > GEAR_FIRST && --shifts >= 0) {
				float rpm = Engine->ThrottleInput != 0.0f ? DownshiftMinRPM[CurrentGear] : DownshiftMaxRPM[CurrentGear];
				if (rpm > Engine->CurrentRPM && onGround == true)
					SetCurrentGear(CurrentGear - 1);
				else
					break;
			}
		}
	}
	GearTime += datTimeManager::GetSeconds();
}

// Called with 0 by the engine when a gear change is over. No known name.
// 0x005677E0
void vehTransmission::FUN_005677e0(int direction)
{
	ShiftDirection = direction;
	if (direction)
		GearTime = 0.0f;
}

// 0x00567F60
void vehTransmission::SetReverse()
{
	SetCurrentGear(GEAR_REVERSE);
}

// 0x00567F70
void vehTransmission::SetNeutral()
{
	SetCurrentGear(GEAR_NEUTRAL);
}

// 0x00567F80
void vehTransmission::SetForward()
{
	if (CurrentGear == GEAR_REVERSE || CurrentGear == GEAR_NEUTRAL)
		SetCurrentGear(GEAR_FIRST);
}

// 0x00567800
int vehTransmission::SetCurrentGear(int gear)
{
	if (gear != CurrentGear && (Mode != MODE_AUTOMATIC || gear < AutoNumGears)) {
		if (gear > GEAR_FIRST) {
			GearTime = 0.0f;
			if (gear > CurrentGear)
				FUN_005677e0(1);
			else if (gear < CurrentGear)
				FUN_005677e0(-1);
		}
		CurrentGear = gear;
	}
	return CurrentGear;
}

// 0x00567850
void vehTransmission::FileIO(datParser &parser)
{
	parser.AddValue("ManualNumGears", &ManualNumGears);
	parser.AddValue("AutoNumGears", &AutoNumGears);
	parser.AddValue("Reverse", &Reverse);
	parser.AddValue("Low", &Low);
	parser.AddValue("High", &High);
	parser.AddValue("GearBias", &GearBias);
	parser.AddValue("UpshiftBias", &UpshiftBias);
	parser.AddValue("DownshiftBiasMin", &DownshiftBiasMin);
	parser.AddValue("DownshiftBiasMax", &DownshiftBiasMax);
	parser.AddValue("MaxDownshifts", &MaxDownshifts);
	parser.AddValue("GearChangeTime", &GearChangeTime);
}

// 0x004069C0
void vehTransmission::Init(vehSim *carSim)
{
}
