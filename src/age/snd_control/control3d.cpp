#include "snd_control/control3d.h"
#include "snd_control/Soundvoice.h"
#include "snd_control/manager.h"
#include "agesnd/system.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"


bool snd3DControl::HardwarePositional;
int snd3DControl::ListenerCount;
bool snd3DControl::HardwareDoppler;
sndListener snd3DControl::Listeners[MaxListeners];

float snd3DControl::DefaultOuterRadius = 100.0f;
float snd3DControl::DefaultInnerRadius = 10.0f;
float snd3DControl::DopplerFactor = 1.0f;

// 0x005D5CF0
snd3DControl::~snd3DControl()
{
}


static const float SpeedOfSound = 330.0f;

// 0x005D5D00
void snd3DControl::ComputeSound(const sndListener &listener, const Vector3 &position, float *volume, float *pan)
{
	float distance = sqrtf(listener.Position.Dist2(position));
	float clamped = Min(Max(distance, InnerRadius), OuterRadius);
	*volume = 1.0f / ((clamped - InnerRadius) / InnerRadius + 1.0f);
	float ratio = InnerRadius / clamped;
	*volume = ratio * ratio;

	int mode = Flags & PanMode;
	if (mode == PanCenter) {
		*pan = 0.0f;
	} else if (mode == PanRandom) {
		*pan = LocalRandom.irand() * (1.0f / 32768.0f);
	} else {
		Vector3 direction;
		direction.Subtract(position, listener.Matrix.d);
		float scale = 1.0f / distance;
		direction.Scale(scale);
		float side = (direction.y * listener.Matrix.a.y + direction.z * listener.Matrix.a.z) + direction.x * listener.Matrix.a.x;
		*pan = side;
		if (mode == PanHalf) {
			*pan = side * 0.5f;
		} else {
			if (direction.z * listener.Matrix.a.x - direction.x * listener.Matrix.a.z > 0.0f)
				*pan = 2.0f - side;
		}
	}

	if ((Flags & Doppler) && !listener.Moved) {
		float lastDistance = sqrtf(listener.LastPosition.Dist2(LastPosition));
		float scale;
		if (Flags & DopplerDistance) {
			if (distance < lastDistance)
				scale = distance / OuterRadius + 1.0f;
			else
				scale = 1.0f - distance / OuterRadius * 0.5f;
		} else {
			float factor = datTimeManager::GetInvSeconds() * DopplerFactor;
			if (Flags & DopplerWeak)
				factor *= 0.5f;
			else if (Flags & DopplerStrong)
				factor += factor;
			scale = SpeedOfSound / ((distance - lastDistance) * factor + SpeedOfSound);
		}
		scale = Clamp(scale, 0.125f, 4.0f);

		if (fabs(DopplerScale - scale) > 0.001f) {
			DopplerScale = scale;
			Changes |= FrequencyChanged;
		}
	}
}

// 0x005D5F80
void snd3DControl::Update(unsigned short changes)
{
	sndControl::Update(changes);
	if (HardwarePositional) {
		if ((changes & PositionChanged) && Voice) {
			if (ListenerCount == 0) {
				Voice->SetRelativePosition(Position.x, Position.y, Position.z);
			} else if (ListenerCount <= sndSystem::Caps.ListenerCount) {
				Voice->SetPosition(Position.x, Position.y, Position.z);
			} else {
				Vector3 position;
				const sndListener &listener = Listener < ListenerCount ? Listeners[Listener] : Listeners[0];
				listener.Matrix.UnTransform(Position, position);
				Voice->SetRelativePosition(position.x, position.y, position.z);
			}
		}
		if ((changes & RadiusChanged) && Voice)
			Voice->SetRadius(InnerRadius, OuterRadius);
	}
}

// 0x005D6040
void snd3DControl::Stop()
{
	sndControl::Stop();
	Idle = true;
}

// 0x005D6050
float snd3DControl::GetVolume()
{
	float volume = Volume;
	return volume * DistanceVolume;
}

// 0x005D6060
void snd3DControl::ComputeSquaredRadius()
{
	OuterRadius2 = OuterRadius * OuterRadius;
	Changes |= RadiusChanged;
}

// 0x005D6080
void snd3DControl::SetListener(const Matrix34 &matrix, const Vector3 *position, bool moved)
{
	if (sndManager::Instance->IsEnabled()) {
		if (ListenerCount >= MaxListeners)
			ListenerCount = 0;
		if (HardwarePositional)
			sndSystem::SetListener(ListenerCount, matrix);
		Listeners[ListenerCount].Matrix = matrix;
		if (position)
			Listeners[ListenerCount].Position = *position;
		else
			Listeners[ListenerCount].Position = matrix.d;
		Listeners[ListenerCount].Moved = moved;
		ListenerCount++;
	}
}

// 0x005D61A0
void sndListener::Update()
{
	LastPosition = Position;
	LastMatrix = Matrix;
	Moved = false;
}

// 0x005D6210
void sndListener::Reset()
{
	Position.Zero();
	LastPosition.Zero();
	Matrix.Identity();
	LastMatrix.Identity();
	Moved = false;
}


// 0x005D6280
void snd3DControl::UpdateSound()
{
	if (ListenerCount == 0)
		Listeners[0].Reset();

	sndListener *listener = &Listeners[0];
	float distance = Position.Dist2(listener->Position);
	Listener = 0;
	for (int i = 1; i < ListenerCount; i++) {
		float d = Position.Dist2(Listeners[i].Position);
		if (d < distance) {
			distance = d;
			listener = &Listeners[i];
			Listener = (signed char)i;
		}
	}

	float volume = 0.0f;
	float pan = 0.0f;
	if (distance > OuterRadius2) {
		volume = 0.0f;
		pan = 0.0f;
	} else {
		ComputeSound(*listener, Position, &volume, &pan);
	}

	if (volume != DistanceVolume) {
		DistanceVolume = volume;
		Changes |= VolumeChanged;
	}
	if (!HardwarePositional) {
		if (pan < -1.0f)
			pan = -1.0f;
		else if (pan > 3.0f)
			pan = 3.0f;
		if (pan < Pan - 0.02f || pan > Pan + 0.02f)
			SetPan(pan);
	}
}

// 0x005D6410
void snd3DControl::Update()
{
	if (Idle) {
		LastPosition = Position;
		return;
	}

	UpdateSound();
	LastPosition = Position;
	if (Changes && State == Stopped) {
		if (IsLooped()) {
			if (DistanceVolume != 0.0f)
				sndControl::Play();
		} else {
			Idle = true;
		}
	} else {
		sndControl::Update();
	}
}

// 0x005D6490
void snd3DControl::SetRadius(float inner, float outer)
{
	if (outer < inner) {
		OuterRadius = inner * 8.0f;
	} else {
		if (inner < 0.25f)
			InnerRadius = 0.25f;
		else
			InnerRadius = inner;
		OuterRadius = outer;
	}
	ComputeSquaredRadius();
}

// 0x005D64F0
void snd3DControl::UpdateListeners()
{
	for (int i = 0; i < ListenerCount; i++)
		Listeners[i].Update();
	ListenerCount = 0;
}

// 0x005D6520
sndListener::sndListener()
{
	Reset();
}

// 0x005D6530
snd3DControl::snd3DControl(const char *name) : sndControl(name)
{
	SetRadius(DefaultInnerRadius, DefaultOuterRadius);
	DopplerScale = 1.0f;
	DistanceVolume = 0.0f;
	Flags = 0;
	Position.Set(ORIGIN);
	LastPosition.Set(ORIGIN);
	Idle = true;
	Listener = 0;
	Positional = true;
}

// 0x005D65B0
snd3DControl::snd3DControl()
{
	SetRadius(DefaultInnerRadius, DefaultOuterRadius);
	DopplerScale = 1.0f;
	DistanceVolume = 0.0f;
	Flags = 0;
	Position.Set(ORIGIN);
	LastPosition.Set(ORIGIN);
	Idle = true;
	Listener = 0;
	Positional = true;
}

// 0x005D6630
void snd3DControl::Play()
{
	if (Flags & PanMode)
		Positional = false;
	else
		Positional = true;
	if (Changes & (PositionChanged | RadiusChanged))
		UpdateSound();
	if (DistanceVolume != 0.0f) {
		Idle = false;
		sndControl::Play();
	} else {
		Idle = !IsLooped();
	}
}
