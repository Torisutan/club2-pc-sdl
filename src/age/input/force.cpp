// Names: see force.h.
#include "force.h"
#include "dinput8.h"


// 0x00602790
void ioForce::Clear()
{
	for (int channel = 0; channel < MaxChannels; channel++) {
		for (int effect = 0; effect < MaxEffects; effect++) {
			Playing[channel][effect] = false;
			Effects[channel][effect] = NULL;
		}
	}
}

// 0x006027C0
HRESULT ioForce::Start(int channel, int effect, IDirectInputDevice8A **device)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect]) {
		DebugPrint("Starting force on channel %d\n", channel);

		(*device)->Acquire();
		result = Effects[channel][effect]->Start(1, 0);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to start force effect on channel %d\n", channel);
		} else {
			Playing[channel][effect] = true;
		}
	} else {
		DebugPrint("ERROR: Trying to start force effect on channel %d but we have an invalid effectid\n", channel);
	}

	return result;
}

// 0x00602850
HRESULT ioForce::Stop(int channel, int effect, IDirectInputDevice8A **device)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect]) {
		DebugPrint("Stopping force on channel %d\n", channel);

		(*device)->Acquire();
		result = Effects[channel][effect]->Stop();
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to stop force effect on channel %d\n", channel);
		} else {
			Playing[channel][effect] = false;
		}
	} else {
		DebugPrint("ERROR: Trying to stop force effect on channel %d but we have an invalid effectid\n", channel);
	}

	return result;
}

// 0x006028D0
HRESULT ioForce::Unload(int channel, int effect, IDirectInputDevice8A **device)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect]) {
		DebugPrint("Unloading force on channel %d\n", channel);

		(*device)->Acquire();
		result = Effects[channel][effect]->Unload();
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to unload force effect on channel %d\n", channel);
		} else {
			Playing[channel][effect] = false;
			Effects[channel][effect] = NULL;
		}
	} else {
		DebugPrint("ERROR: Trying to unload force effect on channel %d but we have an invalid effectid\n", channel);
	}

	return result;
}

// 0x00602960
ioForce::ioForce()
{
	Clear();
}

// 0x00602F70
ioPeriodicForce::ioPeriodicForce()
{
}

// 0x00602970
HRESULT ioPeriodicForce::Create(int channel, int effect, IDirectInputDevice8A **device, DWORD flags, DWORD duration, DWORD samplePeriod, DWORD gain,
	DWORD triggerButton, DWORD triggerRepeat, DWORD axisCount, DWORD axis0, DWORD axis1, LONG direction0, LONG direction1,
	DWORD magnitude, LONG offset, DWORD phase, DWORD period, DWORD startDelay,
	DWORD attackLevel, DWORD attackTime, DWORD fadeLevel, DWORD fadeTime, const GUID &type)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect])
		Unload(channel, effect, device);

	if (*device) {
		DWORD axes[2] = { axis0, axis1 };
		LONG directions[2] = { direction0, direction1 };

		DIPERIODIC periodic;
		periodic.dwMagnitude = magnitude;
		periodic.lOffset = offset;
		periodic.dwPhase = phase;
		periodic.dwPeriod = period;

		DIENVELOPE envelope;
		envelope.dwSize = sizeof(DIENVELOPE);
		envelope.dwAttackLevel = attackLevel;
		envelope.dwAttackTime = attackTime;
		envelope.dwFadeLevel = fadeLevel;
		envelope.dwFadeTime = fadeTime;

		DIEFFECT parameters;
		ZeroMemory(&parameters, sizeof(DIEFFECT));
		parameters.dwSize = sizeof(DIEFFECT);
		parameters.dwFlags = flags;
		parameters.dwDuration = duration;
		parameters.dwSamplePeriod = samplePeriod;
		parameters.dwGain = gain;
		parameters.dwTriggerButton = triggerButton;
		parameters.dwTriggerRepeatInterval = triggerRepeat;
		parameters.cAxes = axisCount;
		parameters.rgdwAxes = axes;
		parameters.rglDirection = directions;
		parameters.lpEnvelope = &envelope;
		parameters.cbTypeSpecificParams = sizeof(DIPERIODIC);
		parameters.lpvTypeSpecificParams = &periodic;
		parameters.dwStartDelay = startDelay;

		result = (*device)->CreateEffect(type, &parameters, &Effects[channel][effect], NULL);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to create periodic effect on channel %d\n", channel);
			return result;
		}
	}

	if (!Effects[channel][effect])
		return E_FAIL;

	return result;
}

// 0x00602B20
HRESULT ioPeriodicForce::Update(int channel, int effect, DWORD flags, DWORD duration, DWORD samplePeriod, DWORD gain,
	DWORD triggerButton, DWORD triggerRepeat, DWORD axisCount, DWORD axis0, DWORD axis1, LONG direction0, LONG direction1,
	DWORD magnitude, LONG offset, DWORD phase, DWORD period, DWORD startDelay,
	DWORD attackLevel, DWORD attackTime, DWORD fadeLevel, DWORD fadeTime)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect]) {
		DWORD axes[2] = { axis0, axis1 };
		LONG directions[2] = { direction0, direction1 };

		DIPERIODIC periodic;
		periodic.dwMagnitude = magnitude;
		periodic.lOffset = offset;
		periodic.dwPhase = phase;
		periodic.dwPeriod = period;

		DIENVELOPE envelope;
		envelope.dwSize = sizeof(DIENVELOPE);
		envelope.dwAttackLevel = attackLevel;
		envelope.dwAttackTime = attackTime;
		envelope.dwFadeLevel = fadeLevel;
		envelope.dwFadeTime = fadeTime;

		DIEFFECT parameters;
		ZeroMemory(&parameters, sizeof(DIEFFECT));
		parameters.dwSize = sizeof(DIEFFECT);
		parameters.dwFlags = flags;
		parameters.dwDuration = duration;
		parameters.dwSamplePeriod = samplePeriod;
		parameters.dwGain = gain;
		parameters.dwTriggerButton = triggerButton;
		parameters.dwTriggerRepeatInterval = triggerRepeat;
		parameters.cAxes = axisCount;
		parameters.rgdwAxes = axes;
		parameters.rglDirection = directions;
		parameters.lpEnvelope = &envelope;
		parameters.cbTypeSpecificParams = sizeof(DIPERIODIC);
		parameters.lpvTypeSpecificParams = &periodic;
		parameters.dwStartDelay = startDelay;

		result = Effects[channel][effect]->SetParameters(&parameters, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to update periodic force on channel %d\n", channel);
			return result;
		}
	}

	return result;
}

// 0x00602F70
ioConstantForce::ioConstantForce()
{
}

// 0x00602C90
HRESULT ioConstantForce::Create(int channel, int effect, IDirectInputDevice8A **device, DWORD flags, DWORD duration, DWORD samplePeriod, DWORD gain,
	DWORD triggerButton, DWORD triggerRepeat, DWORD axisCount, DWORD axis0, DWORD axis1, LONG direction0, LONG direction1,
	LONG magnitude, DWORD startDelay,
	DWORD attackLevel, DWORD attackTime, DWORD fadeLevel, DWORD fadeTime, const GUID &type)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect])
		Unload(channel, effect, device);

	if (*device) {
		DWORD axes[2] = { axis0, axis1 };
		LONG directions[2] = { direction0, direction1 };

		DICONSTANTFORCE constant;
		constant.lMagnitude = magnitude;

		DIENVELOPE envelope;
		envelope.dwSize = sizeof(DIENVELOPE);
		envelope.dwAttackLevel = attackLevel;
		envelope.dwAttackTime = attackTime;
		envelope.dwFadeLevel = fadeLevel;
		envelope.dwFadeTime = fadeTime;

		DIEFFECT parameters;
		ZeroMemory(&parameters, sizeof(DIEFFECT));
		parameters.dwSize = sizeof(DIEFFECT);
		parameters.dwFlags = flags;
		parameters.dwDuration = duration;
		parameters.dwSamplePeriod = samplePeriod;
		parameters.dwGain = gain;
		parameters.dwTriggerButton = triggerButton;
		parameters.dwTriggerRepeatInterval = triggerRepeat;
		parameters.cAxes = axisCount;
		parameters.rgdwAxes = axes;
		parameters.rglDirection = directions;
		parameters.lpEnvelope = &envelope;
		parameters.cbTypeSpecificParams = sizeof(DICONSTANTFORCE);
		parameters.lpvTypeSpecificParams = &constant;
		parameters.dwStartDelay = startDelay;

		result = (*device)->CreateEffect(type, &parameters, &Effects[channel][effect], NULL);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to create constant effect on channel %d\n", channel);
			return result;
		}
	}

	if (!Effects[channel][effect])
		return E_FAIL;

	return result;
}

// 0x00602E20
HRESULT ioConstantForce::Update(int channel, int effect, DWORD flags, DWORD duration, DWORD samplePeriod, DWORD gain,
	DWORD triggerButton, DWORD triggerRepeat, DWORD axisCount, DWORD axis0, DWORD axis1, LONG direction0, LONG direction1,
	LONG magnitude, DWORD startDelay,
	DWORD attackLevel, DWORD attackTime, DWORD fadeLevel, DWORD fadeTime)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect]) {
		DWORD axes[2] = { axis0, axis1 };
		LONG directions[2] = { direction0, direction1 };

		DICONSTANTFORCE constant;
		constant.lMagnitude = magnitude;

		DIENVELOPE envelope;
		envelope.dwSize = sizeof(DIENVELOPE);
		envelope.dwAttackLevel = attackLevel;
		envelope.dwAttackTime = attackTime;
		envelope.dwFadeLevel = fadeLevel;
		envelope.dwFadeTime = fadeTime;

		DIEFFECT parameters;
		ZeroMemory(&parameters, sizeof(DIEFFECT));
		parameters.dwSize = sizeof(DIEFFECT);
		parameters.dwFlags = flags;
		parameters.dwDuration = duration;
		parameters.dwSamplePeriod = samplePeriod;
		parameters.dwGain = gain;
		parameters.dwTriggerButton = triggerButton;
		parameters.dwTriggerRepeatInterval = triggerRepeat;
		parameters.cAxes = axisCount;
		parameters.rgdwAxes = axes;
		parameters.rglDirection = directions;
		parameters.lpEnvelope = &envelope;
		parameters.cbTypeSpecificParams = sizeof(DICONSTANTFORCE);
		parameters.lpvTypeSpecificParams = &constant;
		parameters.dwStartDelay = startDelay;

		result = Effects[channel][effect]->SetParameters(&parameters, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to update constant force on channel %d\n", channel);
			return result;
		}
	}

	return result;
}

// 0x00602F70
ioConditionForce::ioConditionForce()
{
}

// 0x00602F80
HRESULT ioConditionForce::Create(int channel, int effect, IDirectInputDevice8A **device, DWORD flags, DWORD duration, DWORD samplePeriod, DWORD gain,
	DWORD triggerButton, DWORD triggerRepeat, DWORD axisCount, DWORD axis0, DWORD axis1, LONG direction0, LONG direction1,
	LONG offset, LONG positiveCoefficient, LONG negativeCoefficient, DWORD positiveSaturation, DWORD negativeSaturation, LONG deadBand,
	DWORD startDelay, const GUID &type)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect])
		Unload(channel, effect, device);

	if (*device) {
		DWORD axes[2] = { axis0, axis1 };
		LONG directions[2] = { direction0, direction1 };

		DICONDITION conditions[2];
		conditions[0].lOffset = offset;
		conditions[0].lPositiveCoefficient = positiveCoefficient;
		conditions[0].lNegativeCoefficient = negativeCoefficient;
		conditions[0].dwPositiveSaturation = positiveSaturation;
		conditions[0].dwNegativeSaturation = negativeSaturation;
		conditions[0].lDeadBand = deadBand;
		conditions[1].lOffset = 0;
		conditions[1].lPositiveCoefficient = 8000;
		conditions[1].lNegativeCoefficient = 8000;
		conditions[1].dwPositiveSaturation = 8000;
		conditions[1].dwNegativeSaturation = 8000;
		conditions[1].lDeadBand = 500;

		DIEFFECT parameters;
		ZeroMemory(&parameters, sizeof(DIEFFECT));
		parameters.dwSize = sizeof(DIEFFECT);
		parameters.dwFlags = flags;
		parameters.dwDuration = duration;
		parameters.dwSamplePeriod = samplePeriod;
		parameters.dwGain = gain;
		parameters.dwTriggerButton = triggerButton;
		parameters.dwTriggerRepeatInterval = triggerRepeat;
		parameters.cAxes = axisCount;
		parameters.rgdwAxes = axes;
		parameters.rglDirection = directions;
		parameters.lpEnvelope = NULL;
		parameters.cbTypeSpecificParams = axisCount * sizeof(DICONDITION);
		parameters.lpvTypeSpecificParams = conditions;
		parameters.dwStartDelay = startDelay;

		result = (*device)->CreateEffect(type, &parameters, &Effects[channel][effect], NULL);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to create condition effect on channel %d\n", channel);
			return result;
		}
	}

	if (!Effects[channel][effect])
		return E_FAIL;

	return result;
}

// 0x00603140
HRESULT ioConditionForce::Update(int channel, int effect, DWORD flags, DWORD duration, DWORD samplePeriod, DWORD gain,
	DWORD triggerButton, DWORD triggerRepeat, DWORD axisCount, DWORD axis0, DWORD axis1, LONG direction0, LONG direction1,
	LONG offset, LONG positiveCoefficient, LONG negativeCoefficient, DWORD positiveSaturation, DWORD negativeSaturation, LONG deadBand,
	DWORD startDelay)
{
	HRESULT result = S_OK;

	if (Effects[channel][effect]) {
		DWORD axes[2] = { axis0, axis1 };
		LONG directions[2] = { direction0, direction1 };

		DICONDITION conditions[2];
		conditions[0].lOffset = offset;
		conditions[0].lPositiveCoefficient = positiveCoefficient;
		conditions[0].lNegativeCoefficient = negativeCoefficient;
		conditions[0].dwPositiveSaturation = positiveSaturation;
		conditions[0].dwNegativeSaturation = negativeSaturation;
		conditions[0].lDeadBand = deadBand;
		conditions[1].lOffset = 0;
		conditions[1].lPositiveCoefficient = 8000;
		conditions[1].lNegativeCoefficient = 8000;
		conditions[1].dwPositiveSaturation = 8000;
		conditions[1].dwNegativeSaturation = 8000;
		conditions[1].lDeadBand = 500;

		DIEFFECT parameters;
		ZeroMemory(&parameters, sizeof(DIEFFECT));
		parameters.dwSize = sizeof(DIEFFECT);
		parameters.dwFlags = flags;
		parameters.dwDuration = duration;
		parameters.dwSamplePeriod = samplePeriod;
		parameters.dwGain = gain;
		parameters.dwTriggerButton = triggerButton;
		parameters.dwTriggerRepeatInterval = triggerRepeat;
		parameters.cAxes = axisCount;
		parameters.rgdwAxes = axes;
		parameters.rglDirection = directions;
		parameters.lpEnvelope = NULL;
		parameters.cbTypeSpecificParams = axisCount * sizeof(DICONDITION);
		parameters.lpvTypeSpecificParams = conditions;
		parameters.dwStartDelay = startDelay;

		result = Effects[channel][effect]->SetParameters(&parameters, DIEP_DIRECTION | DIEP_TYPESPECIFICPARAMS);
		if (FAILED(result)) {
			DebugPrint("ERROR: Failed to update condition force on channel %d\n", channel);
			return result;
		}
	}

	return result;
}

// 0x006032C0
void DebugPrint(const char *format, ...)
{
	char buffer[256];
	va_list args;

	va_start(args, format);
	wvsprintf(buffer, format, args);
	va_end(args);

	OutputDebugString(buffer);
	OutputDebugString("\r\n");
}
