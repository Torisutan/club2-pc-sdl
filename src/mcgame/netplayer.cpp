// What the net manager knows about each player, and how the cars of the others are smoothed. The file name is ours.
#include "mcgame/netmgr.h"


// 0x00539B50
void mcNetPlayer::Reset()
{
	Index = 0;
	Unknown04 = 0;
	StartClock = 0;
	Ping = 0;
	HeartbeatSent = 0;
	HeartbeatReceived = 0;
	Unknown18 = 0;
	for (int i = 0; i < TrafficRates; i++)
		Pings[i] = 0.0f;
	Complaints = 0;
}

// 0x00539B80
void mcNetPlayer::UpdatePing(float seconds, const float *weights)
{
	for (int i = 0; i < TrafficRates; i++)
		Pings[i] = (1.0f - weights[i]) * Ping + Pings[i] * weights[i];
}

// 0x00539C20
int mcNetPlayer::GetNumComplaints()
{
	int count = 0;
	for (int i = 0; i < 8; i++) {
		if (Complaints & (1 << i))
			count++;
	}
	return count;
}

// 0x00539C60
mcNetPlayer::mcNetPlayer()
{
	Reset();
}

// 0x00539C80
mcNetSettings::~mcNetSettings()
{
}

// 0x00539C90
mcNetSmoothing::mcNetSmoothing()
{
	Settings = 0;
}

// 0x00539CA0
mcNetSmoothing::~mcNetSmoothing()
{
}

// 0x00539CB0
mcNetSettings::mcNetSettings()
{
	Unknown04 = 5.0f;
	Unknown08 = 10.0f;

	Position.Smooth = true;
	Position.Snap = true;
	Position.SnapLimit = 20.0f;
	Position.SmoothLimit = 0.0f;
	Position.Constant = 0.0f;
	Position.Linear = 0.02f;
	Position.Quadratic = 0.0f;

	Velocity.Smooth = true;
	Velocity.Snap = true;
	Velocity.SnapLimit = 20.0f;
	Velocity.SmoothLimit = 0.0f;
	Velocity.Constant = 0.0f;
	Velocity.Linear = 0.02f;
	Velocity.Quadratic = 0.0f;

	SmoothRotation = true;
	SnapRotation = true;
	RotationSmoothLimit = 0.0f;
	RotationSnapLimit = 1.0f;
	RotationConstant = 0.0f;
	RotationLinear = 0.5f;
	RotationQuadratic = 0.0f;
}
