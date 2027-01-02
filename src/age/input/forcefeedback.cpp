// Names: see forcefeedback.h.
#include "forcefeedback.h"
#include "forcedevices.h"
#include "dinput8.h"
#include "vector/vector3.h"
#include <math.h>


ioForceFeedback *FORCEFEEDBACK;                          // 0x0085D3F8

static ioForceDevices Devices;

// 0x00600590
void ioForceFeedback::Clear()
{
	for (int effect = 0; effect < ioForce::MaxEffects; effect++) {
		for (int channel = 0; channel < MaxChannels; channel++) {
			Condition.Effects[channel][effect] = NULL;
			Condition.Playing[channel][effect] = false;
			Constant.Effects[channel][effect] = NULL;
			Constant.Playing[channel][effect] = false;
			Periodic.Effects[channel][effect] = NULL;
			Periodic.Playing[channel][effect] = false;
			Unknown2144.Effects[channel][effect] = NULL;
			Unknown2144.Playing[channel][effect] = false;
		}
	}

	for (int i = 0; i < MaxChannels; i++) {
		ResumeDamper[i] = false;
		ResumeSpring[i] = false;
		Airborne[i] = false;
		ZeroMemory(ResumeForces[i], sizeof(ResumeForces[i]));
	}
}

// 0x00600630
void ioForceFeedback::Begin(HWND window)
{
	Devices.SetWindow(window);
	for (int i = 0; i < MaxChannels; i++) {
		if (ioForceDevices::IsConnected(i))
			Devices.SetAxisRanges(i);
	}
}

// 0x00600670
void ioForceFeedback::InitSineTable()
{
	for (int i = 0; i < 360; i++) {
		double angle = (double)i * PI;
		double sine = sin(angle * (1.0 / 180.0));
		SineTable[i] = (int)(sine * 1000.0);
	}
}

// 0x006006C0
bool ioForceFeedback::IsConnected(int channel)
{
	return ioForceDevices::IsConnected(channel);
}

// 0x006006D0
bool ioForceFeedback::IsPlaying(int channel, int type)
{
	switch (type) {
	case SPRING:
		if (Condition.Playing[channel][CONDITION_SPRING])
			return true;
		break;
	case CONSTANT:
		if (Constant.Playing[channel][CONSTANT_CONSTANT])
			return true;
		break;
	case DAMPER:
		if (Condition.Playing[channel][CONDITION_DAMPER])
			return true;
		break;
	case SIDE_COLLISION:
		if (Constant.Playing[channel][CONSTANT_SIDE_COLLISION])
			return true;
		break;
	case FRONTAL_COLLISION:
		if (Periodic.Playing[channel][PERIODIC_FRONTAL_COLLISION])
			return true;
		break;
	case DIRT_ROAD:
		if (Periodic.Playing[channel][PERIODIC_DIRT_ROAD])
			return true;
		break;
	case BUMPY_ROAD:
		if (Periodic.Playing[channel][PERIODIC_BUMPY_ROAD])
			return true;
		break;
	case SLIPPERY_ROAD:
		if (Condition.Playing[channel][CONDITION_SLIPPERY_ROAD])
			return true;
		break;
	case SURFACE:
		if (Periodic.Playing[channel][PERIODIC_SURFACE])
			return true;
		break;
	case AIRBORNE:
		if (Airborne[channel] == true)
			return true;
		break;
	}
	return false;
}

// 0x006007F0
void ioForceFeedback::StopSpring(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, SPRING);
}

// 0x00600810
bool ioForceFeedback::IsSameSpring(int channel, int offset, int saturation, int coefficient)
{
	return SpringForce[channel].Offset == offset && SpringForce[channel].Saturation == saturation
		&& SpringForce[channel].Coefficient == coefficient;
}

// 0x00600860
bool ioForceFeedback::IsSameConstant(int channel, int magnitude)
{
	return ConstantForce[channel].Magnitude == magnitude;
}

// 0x00600880
void ioForceFeedback::StopDamper(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, DAMPER);
}

// 0x006008A0
bool ioForceFeedback::IsSameDamper(int channel, int coefficient)
{
	return DamperForce[channel] == coefficient;
}

// 0x006008C0
bool ioForceFeedback::IsSameFrontalCollision(int channel, int magnitude)
{
	return FrontalCollisionForce[channel] == magnitude;
}

// 0x006008E0
bool ioForceFeedback::IsSameDirtRoad(int channel, int magnitude)
{
	return DirtRoadForce[channel] == magnitude;
}

// 0x00600900
bool ioForceFeedback::IsSameBumpyRoad(int channel, int magnitude)
{
	return BumpyRoadForce[channel] == magnitude;
}

// 0x00600920
bool ioForceFeedback::IsSameSlipperyRoad(int channel, int magnitude)
{
	return SlipperyRoadForce[channel] == magnitude;
}

// 0x00600940
bool ioForceFeedback::IsSameSurface(int channel, int type, int magnitude, int period)
{
	return SurfaceForce[channel].Type == type && SurfaceForce[channel].Magnitude == magnitude
		&& SurfaceForce[channel].Period == period;
}

// 0x00600990
ioForceFeedback::ioForceFeedback(HWND window)
{
	Clear();
	Begin(window);
	InitSineTable();
}

// 0x006009F0
void ioForceFeedback::PlaySpring(int channel, int offset, int saturation, int coefficient)
{
	if (IsPlaying(channel, SLIPPERY_ROAD))
		return;

	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, SPRING)) {
				if (!IsSameSpring(channel, offset, saturation, coefficient)) {
					if (SUCCEEDED(Condition.Update(channel, CONDITION_SPRING, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 1,
						offset, coefficient, coefficient, saturation, saturation, 0, 0))) {
						SpringForce[channel].Offset = offset;
						SpringForce[channel].Saturation = saturation;
						SpringForce[channel].Coefficient = coefficient;
					}
				}
			} else if (!Condition.Effects[channel][CONDITION_SPRING]) {
				if (SUCCEEDED(Condition.Create(channel, CONDITION_SPRING, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 1,
					offset, coefficient, coefficient, saturation, saturation, 0, 0, GUID_Spring))) {
					SpringForce[channel].Offset = offset;
					SpringForce[channel].Saturation = saturation;
					SpringForce[channel].Coefficient = coefficient;
				}
				Condition.Start(channel, CONDITION_SPRING, &ioForceDevices::Devices[channel]);
			} else if (IsSameSpring(channel, offset, saturation, coefficient)) {
				Condition.Start(channel, CONDITION_SPRING, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Condition.Update(channel, CONDITION_SPRING, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 1,
					offset, coefficient, coefficient, saturation, saturation, 0, 0))) {
					SpringForce[channel].Offset = offset;
					SpringForce[channel].Saturation = saturation;
					SpringForce[channel].Coefficient = coefficient;
				}
				Condition.Start(channel, CONDITION_SPRING, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00600C50
void ioForceFeedback::PlayConstant(int channel, int magnitude)
{
	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, CONSTANT)) {
				if (!IsSameConstant(channel, magnitude)) {
					if (SUCCEEDED(Constant.Update(channel, CONSTANT_CONSTANT, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						magnitude, 0, 0, 0, 0, 0)))
						ConstantForce[channel].Magnitude = magnitude;
				}
			} else if (!Constant.Effects[channel][CONSTANT_CONSTANT]) {
				if (SUCCEEDED(Constant.Create(channel, CONSTANT_CONSTANT, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 0, 0, 0, GUID_ConstantForce)))
					ConstantForce[channel].Magnitude = magnitude;
				Constant.Start(channel, CONSTANT_CONSTANT, &ioForceDevices::Devices[channel]);
			} else if (IsSameConstant(channel, magnitude)) {
				Constant.Start(channel, CONSTANT_CONSTANT, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Constant.Update(channel, CONSTANT_CONSTANT, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 0, 0, 0)))
					ConstantForce[channel].Magnitude = magnitude;
				Constant.Start(channel, CONSTANT_CONSTANT, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00600E20
void ioForceFeedback::PlayConstant(int channel, int magnitude, int direction)
{
	PlayConstant(channel, SineTable[direction % 360] * magnitude / 1000);
}

// 0x00600E60
void ioForceFeedback::PlayDamper(int channel, int coefficient)
{
	if (IsPlaying(channel, SLIPPERY_ROAD))
		return;

	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, DAMPER)) {
				if (!IsSameDamper(channel, coefficient)) {
					if (SUCCEEDED(Condition.Update(channel, CONDITION_DAMPER, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						0, coefficient, coefficient, DI_FFNOMINALMAX, DI_FFNOMINALMAX, 0, 0)))
						DamperForce[channel] = coefficient;
				}
			} else if (!Condition.Effects[channel][CONDITION_DAMPER]) {
				if (SUCCEEDED(Condition.Create(channel, CONDITION_DAMPER, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					0, coefficient, coefficient, DI_FFNOMINALMAX, DI_FFNOMINALMAX, 0, 0, GUID_Damper)))
					DamperForce[channel] = coefficient;
				Condition.Start(channel, CONDITION_DAMPER, &ioForceDevices::Devices[channel]);
			} else if (IsSameDamper(channel, coefficient)) {
				Condition.Start(channel, CONDITION_DAMPER, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Condition.Update(channel, CONDITION_DAMPER, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					0, coefficient, coefficient, DI_FFNOMINALMAX, DI_FFNOMINALMAX, 0, 0)))
					DamperForce[channel] = coefficient;
				Condition.Start(channel, CONDITION_DAMPER, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00601050
void ioForceFeedback::PlayFrontalCollision(int channel, int magnitude)
{
	if (ioForceDevices::IsConnected(channel)) {
		if (ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, FRONTAL_COLLISION)) {
				if (IsSameFrontalCollision(channel, magnitude)) {
					Periodic.Start(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel]);
				} else {
					if (SUCCEEDED(Periodic.Update(channel, PERIODIC_FRONTAL_COLLISION, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, 150000, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						magnitude, 0, 0, 75000, 0, 0, 0, 0, 20000)))
						FrontalCollisionForce[channel] = magnitude;
					Periodic.Start(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel]);
				}
			} else if (!Periodic.Effects[channel][PERIODIC_FRONTAL_COLLISION]) {
				if (SUCCEEDED(Periodic.Create(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, 150000, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 75000, 0, 0, 0, 0, 20000, GUID_Square)))
					FrontalCollisionForce[channel] = magnitude;
				Periodic.Start(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel]);
			} else if (IsSameFrontalCollision(channel, magnitude)) {
				Periodic.Start(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Periodic.Update(channel, PERIODIC_FRONTAL_COLLISION, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, 150000, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					DI_FFNOMINALMAX, 0, 0, 75000, 0, 0, 0, 0, 20000)))
					FrontalCollisionForce[channel] = magnitude;
				Periodic.Start(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00601270
void ioForceFeedback::PlayDirtRoad(int channel, int magnitude)
{
	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, DIRT_ROAD)) {
				if (!IsSameDirtRoad(channel, magnitude)) {
					if (SUCCEEDED(Periodic.Update(channel, PERIODIC_DIRT_ROAD, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						magnitude, 0, 0, 65000, 0, 0, 0, 0, 0)))
						DirtRoadForce[channel] = magnitude;
				}
			} else if (!Periodic.Effects[channel][PERIODIC_DIRT_ROAD]) {
				if (SUCCEEDED(Periodic.Create(channel, PERIODIC_DIRT_ROAD, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 65000, 0, 0, 0, 0, 0, GUID_Sine)))
					DirtRoadForce[channel] = magnitude;
				Periodic.Start(channel, PERIODIC_DIRT_ROAD, &ioForceDevices::Devices[channel]);
			} else if (IsSameDirtRoad(channel, magnitude)) {
				Periodic.Start(channel, PERIODIC_DIRT_ROAD, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Periodic.Update(channel, PERIODIC_DIRT_ROAD, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 65000, 0, 0, 0, 0, 0)))
					DirtRoadForce[channel] = magnitude;
				Periodic.Start(channel, PERIODIC_DIRT_ROAD, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00601460
void ioForceFeedback::PlayBumpyRoad(int channel, int magnitude)
{
	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, BUMPY_ROAD)) {
				if (!IsSameBumpyRoad(channel, magnitude)) {
					if (SUCCEEDED(Periodic.Update(channel, PERIODIC_BUMPY_ROAD, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						magnitude, 0, 0, 100000, 0, 0, 0, 0, 0)))
						BumpyRoadForce[channel] = magnitude;
				}
			} else if (!Periodic.Effects[channel][PERIODIC_BUMPY_ROAD]) {
				if (SUCCEEDED(Periodic.Create(channel, PERIODIC_BUMPY_ROAD, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 100000, 0, 0, 0, 0, 0, GUID_Square)))
					BumpyRoadForce[channel] = magnitude;
				Periodic.Start(channel, PERIODIC_BUMPY_ROAD, &ioForceDevices::Devices[channel]);
			} else if (IsSameBumpyRoad(channel, magnitude)) {
				Periodic.Start(channel, PERIODIC_BUMPY_ROAD, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Periodic.Update(channel, PERIODIC_BUMPY_ROAD, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, 100000, 0, 0, 0, 0, 0)))
					BumpyRoadForce[channel] = magnitude;
				Periodic.Start(channel, PERIODIC_BUMPY_ROAD, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00601650
void ioForceFeedback::PlaySlipperyRoad(int channel, int magnitude)
{
	if (IsPlaying(channel, DAMPER)) {
		StopDamper(channel);
		Condition.Playing[channel][CONDITION_DAMPER] = false;
		ResumeDamper[channel] = true;
	}
	if (IsPlaying(channel, SPRING)) {
		StopSpring(channel);
		Condition.Playing[channel][CONDITION_SPRING] = false;
		ResumeSpring[channel] = true;
	}

	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			if (IsPlaying(channel, SLIPPERY_ROAD)) {
				if (!IsSameSlipperyRoad(channel, magnitude)) {
					if (SUCCEEDED(Condition.Update(channel, CONDITION_SLIPPERY_ROAD, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						0, -magnitude, -magnitude, DI_FFNOMINALMAX, DI_FFNOMINALMAX, 0, 0)))
						SlipperyRoadForce[channel] = magnitude;
				}
			} else if (!Condition.Effects[channel][CONDITION_SLIPPERY_ROAD]) {
				if (SUCCEEDED(Condition.Create(channel, CONDITION_SLIPPERY_ROAD, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					0, -magnitude, -magnitude, DI_FFNOMINALMAX, DI_FFNOMINALMAX, 0, 0, GUID_Damper)))
					SlipperyRoadForce[channel] = magnitude;
				Condition.Start(channel, CONDITION_SLIPPERY_ROAD, &ioForceDevices::Devices[channel]);
			} else if (IsSameSlipperyRoad(channel, magnitude)) {
				Condition.Start(channel, CONDITION_SLIPPERY_ROAD, &ioForceDevices::Devices[channel]);
			} else {
				if (SUCCEEDED(Condition.Update(channel, CONDITION_SLIPPERY_ROAD, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					0, -magnitude, -magnitude, DI_FFNOMINALMAX, DI_FFNOMINALMAX, 0, 0)))
					SlipperyRoadForce[channel] = magnitude;
				Condition.Start(channel, CONDITION_SLIPPERY_ROAD, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00601880
void ioForceFeedback::PlaySurface(int channel, int type, int magnitude, int period)
{
	const GUID *shape = NULL;
	HRESULT result;

	if (period > 150)
		period = 150;

	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			switch (type) {
			case SURFACE_SINE:
				shape = &GUID_Sine;
				break;
			case SURFACE_SQUARE:
				shape = &GUID_Square;
				break;
			case SURFACE_TRIANGLE:
				shape = &GUID_Triangle;
				break;
			case SURFACE_SAWTOOTH_UP:
				shape = &GUID_SawtoothUp;
				break;
			case SURFACE_SAWTOOTH_DOWN:
				shape = &GUID_SawtoothDown;
				break;
			}

			if (IsPlaying(channel, SURFACE)) {
				if (!IsSameSurface(channel, type, magnitude, period)) {
					if (type != SurfaceForce[channel].Type) {
						Periodic.Unload(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
						result = Periodic.Create(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
							DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
							magnitude, 0, 0, period * 1000, 0, 0, 0, 0, 0, *shape);
						Periodic.Start(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
					} else {
						result = Periodic.Update(channel, PERIODIC_SURFACE, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
							DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
							magnitude, 0, 0, period * 1000, 0, 0, 0, 0, 0);
					}
					if (SUCCEEDED(result)) {
						SurfaceForce[channel].Type = type;
						SurfaceForce[channel].Magnitude = magnitude;
						SurfaceForce[channel].Period = period;
					}
				}
			} else if (!Periodic.Effects[channel][PERIODIC_SURFACE]) {
				if (SUCCEEDED(Periodic.Create(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
					DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
					magnitude, 0, 0, period * 1000, 0, 0, 0, 0, 0, *shape))) {
					SurfaceForce[channel].Type = type;
					SurfaceForce[channel].Magnitude = magnitude;
					SurfaceForce[channel].Period = period;
				}
				Periodic.Start(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
			} else if (IsSameSurface(channel, type, magnitude, period)) {
				Periodic.Start(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
			} else {
				if (type != SurfaceForce[channel].Type) {
					Periodic.Unload(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
					result = Periodic.Create(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel], DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						magnitude, 0, 0, period * 1000, 0, 0, 0, 0, 0, *shape);
				} else {
					result = Periodic.Update(channel, PERIODIC_SURFACE, DIEFF_CARTESIAN | DIEFF_OBJECTOFFSETS, INFINITE, 0, DI_FFNOMINALMAX,
						DIEB_NOTRIGGER, 0, ioForceDevices::ForceAxes[channel], DIJOFS_X, DIJOFS_Y, 1, 0,
						magnitude, 0, 0, period * 1000, 0, 0, 0, 0, 0);
				}
				if (SUCCEEDED(result)) {
					SurfaceForce[channel].Type = type;
					SurfaceForce[channel].Magnitude = magnitude;
					SurfaceForce[channel].Period = period;
				}
				Periodic.Start(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x00601C60
void ioForceFeedback::Stop(int channel, int type)
{
	switch (type) {
	case SPRING:
		if (IsPlaying(channel, SPRING)) {
			Condition.Stop(channel, CONDITION_SPRING, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop spring force but none is");
			DebugPrint("currently playing.\n");
		}
		break;
	case CONSTANT:
		if (IsPlaying(channel, CONSTANT)) {
			Constant.Stop(channel, CONSTANT_CONSTANT, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop constant force but none is");
			DebugPrint("currently playing.\n");
		}
		break;
	case DAMPER:
		if (IsPlaying(channel, DAMPER)) {
			Condition.Stop(channel, CONDITION_DAMPER, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop damper force but none is");
			DebugPrint("currently playing.\n");
		}
		break;
	case SIDE_COLLISION:
		if (IsPlaying(channel, SIDE_COLLISION)) {
			Constant.Stop(channel, CONSTANT_SIDE_COLLISION, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop side collision force but");
			DebugPrint("none is currently playing.\n");
		}
		break;
	case FRONTAL_COLLISION:
		if (IsPlaying(channel, FRONTAL_COLLISION)) {
			Periodic.Stop(channel, PERIODIC_FRONTAL_COLLISION, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop frontal collision force but");
			DebugPrint("none is currently playing.\n");
		}
		break;
	case DIRT_ROAD:
		if (IsPlaying(channel, DIRT_ROAD)) {
			Periodic.Stop(channel, PERIODIC_DIRT_ROAD, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop dirt road effect but none is");
			DebugPrint("currently playing.\n");
		}
		break;
	case BUMPY_ROAD:
		if (IsPlaying(channel, BUMPY_ROAD)) {
			Periodic.Stop(channel, PERIODIC_BUMPY_ROAD, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop bumpy road effect but none");
			DebugPrint("is currently playing.\n");
		}
		break;
	case SLIPPERY_ROAD:
		if (IsPlaying(channel, SLIPPERY_ROAD)) {
			Condition.Stop(channel, CONDITION_SLIPPERY_ROAD, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop slippery road effect but");
			DebugPrint("none is currently playing.\n");
		}
		if (ResumeDamper[channel]) {
			PlayDamper(channel, DamperForce[channel]);
			Condition.Playing[channel][CONDITION_DAMPER] = true;
			ResumeDamper[channel] = false;
		}
		if (ResumeSpring[channel]) {
			PlaySpring(channel, SpringForce[channel].Offset, SpringForce[channel].Saturation, SpringForce[channel].Coefficient);
			Condition.Playing[channel][CONDITION_SPRING] = true;
			ResumeSpring[channel] = false;
		}
		break;
	case SURFACE:
		if (IsPlaying(channel, SURFACE)) {
			Periodic.Stop(channel, PERIODIC_SURFACE, &ioForceDevices::Devices[channel]);
		} else {
			DebugPrint("WARNING: trying to stop surface effect but none is");
			DebugPrint("currently playing.\n");
		}
		break;
	case AIRBORNE:
		if (IsPlaying(channel, AIRBORNE)) {
			Airborne[channel] = false;
			if (ResumeForces[channel][SPRING] == true)
				PlaySpring(channel, SpringForce[channel].Offset, SpringForce[channel].Saturation, SpringForce[channel].Coefficient);
			if (ResumeForces[channel][CONSTANT] == true)
				PlayConstant(channel, ConstantForce[channel].Magnitude, ConstantForce[channel].Direction);
			if (ResumeForces[channel][DAMPER] == true)
				PlayDamper(channel, DamperForce[channel]);
			if (ResumeForces[channel][DIRT_ROAD] == true)
				PlayDirtRoad(channel, DirtRoadForce[channel]);
			if (ResumeForces[channel][BUMPY_ROAD] == true)
				PlayBumpyRoad(channel, BumpyRoadForce[channel]);
			if (ResumeForces[channel][SLIPPERY_ROAD] == true)
				PlaySlipperyRoad(channel, SlipperyRoadForce[channel]);
			if (ResumeForces[channel][SURFACE] == true)
				PlaySurface(channel, SurfaceForce[channel].Type, SurfaceForce[channel].Magnitude, SurfaceForce[channel].Period);
			ZeroMemory(ResumeForces[channel], sizeof(ResumeForces[channel]));
		} else {
			DebugPrint("WARNING: trying to stop car airborne effect but none");
			DebugPrint("is currently playing.\n");
		}
		break;
	}
}

// 0x006020F0
void ioForceFeedback::StopConstant(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, CONSTANT);
}

// 0x00602110
void ioForceFeedback::StopDirtRoad(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, DIRT_ROAD);
}

// 0x00602130
void ioForceFeedback::StopBumpyRoad(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, BUMPY_ROAD);
}

// 0x00602150
void ioForceFeedback::StopSlipperyRoad(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, SLIPPERY_ROAD);
}

// 0x00602170
void ioForceFeedback::StopSurface(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, SURFACE);
}

// 0x00602190
void ioForceFeedback::PlayAirborne(int channel)
{
	if (ioForceDevices::IsConnected(channel)) {
		if (!Airborne[channel] && ioForceDevices::ForceAxes[channel]) {
			Airborne[channel] = true;
			if (IsPlaying(channel, SPRING)) {
				StopSpring(channel);
				ResumeForces[channel][SPRING] = true;
			}
			if (IsPlaying(channel, CONSTANT)) {
				StopConstant(channel);
				ResumeForces[channel][CONSTANT] = true;
			}
			if (IsPlaying(channel, DAMPER)) {
				StopDamper(channel);
				ResumeForces[channel][DAMPER] = true;
			}
			if (IsPlaying(channel, DIRT_ROAD)) {
				StopDirtRoad(channel);
				ResumeForces[channel][DIRT_ROAD] = true;
			}
			if (IsPlaying(channel, BUMPY_ROAD)) {
				StopBumpyRoad(channel);
				ResumeForces[channel][BUMPY_ROAD] = true;
			}
			if (IsPlaying(channel, SLIPPERY_ROAD)) {
				StopSlipperyRoad(channel);
				ResumeForces[channel][SLIPPERY_ROAD] = true;
			}
			if (IsPlaying(channel, SURFACE)) {
				StopSurface(channel);
				ResumeForces[channel][SURFACE] = true;
			}
		}
	} else {
		DebugPrint("ERROR: trying to play a force on channel %d but no");
		DebugPrint("wheel/joystick opened.\n", channel);
	}
}

// 0x006022D0
void ioForceFeedback::StopAirborne(int channel)
{
	if (ioForceDevices::ForceAxes[channel])
		Stop(channel, AIRBORNE);
}
