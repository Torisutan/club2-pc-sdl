// mcTrainController and UpdateMotion are in a message of the exe. The other names are ours, and so is the name of the file.
#include "mcai/traincontroller.h"

#include "core/output.h"
#include "data/timemgr.h"
#include "mcai/railnetwork.h"
#include "mcai/train.h"


extern float TrainSegmentGap;                            // 0x00662D68

float TrainVelocityScale = 1.2f;                         // 0x00662D78
float TrainStopDistance = 1.5f;                          // 0x00662D7C

// 0x004F9040
void mcTrainController::UpdateSpeed(float seconds)
{
	Speed += seconds * Acceleration;
	if (Speed > MaxSpeed)
		Speed = MaxSpeed;
	else if (Speed < 0.0f)
		Speed = 0.0f;
}

// 0x004F9080
mcTrackPiece *mcTrainController::FindPiece(const Vector3 &position)
{
	int index = Track->FindNearest(position);
	mcTrackPiece *piece = 0;
	if (index != -1)
		piece = Track->GetPiece(index);
	return piece;
}

// 0x004F90B0
bool mcTrainController::IsWaitOver()
{
	return datTimeManager::GetElapsedTime() > WaitEnd;
}

// 0x004F90D0
void mcTrainController::StartWait()
{
	WaitEnd = datTimeManager::GetElapsedTime() + WaitTime;
}

// 0x004F90E0
void mcTrainController::PlaceSegments()
{
	for (int i = 0; i < Train->Segments.GetCount(); i++) {
		mcTrainInst *inst = Train->GetSegment(i)->Inst;
		inst->LastMatrix.d.Set(inst->Matrix.d);
		Positions[i].GetPosition(inst->Matrix.d);
	}
}

// 0x004F9130
void mcTrainController::TurnSegments()
{
	mcTrainSegment *segment = Train->GetSegment(0);
	for (int i = 0; i < Train->Segments.GetCount() - 1; i++) {
		mcTrainSegment *next = Train->GetSegment(i + 1);
		segment->Inst->LastMatrix.Set3x3(segment->Inst->Matrix);
		segment->Inst->Matrix.LookAt(segment->Inst->Matrix.d, next->Inst->Matrix.d);
		segment = next;
	}
	Vector3 back;
	Back.GetPosition(back);
	segment->Inst->LastMatrix.Set3x3(segment->Inst->Matrix);
	segment->Inst->Matrix.LookAt(segment->Inst->Matrix.d, back);
}

// 0x004F9220
void mcTrainController::UpdateSounds()
{
	for (int i = 0; i < Train->Segments.GetCount(); i++) {
		mcTrainSegment *segment = Train->GetSegment(i);
		segment->SetSoundSpeed(Speed);
	}
}

// 0x004F9250
void mcTrainController::UpdateVelocities()
{
	for (int i = 0; i < Train->Segments.GetCount(); i++) {
		mcTrainSegment *segment = Train->GetSegment(i);
		Vector3 velocity = -segment->Inst->Matrix.c;
		velocity.Scale(TrainVelocityScale * Speed);
		if (!Forward)
			velocity.Negate();
		segment->SetVelocity(velocity);
	}
}

// 0x004F92F0
void mcTrainController::SetState(int state)
{
	if (State == state)
		return;
	State = state;
	switch (state) {
	case STATE_WAITING:
		Acceleration = 0.0f;
		Speed = 0.0f;
		StartWait();
		break;
	case STATE_DRIVING:
		Acceleration = NormalAcceleration;
		Speed = 0.0f;
		break;
	}
}

// 0x004F9320
void mcTrainController::StopAt(const Vector3 &position)
{
	StopPosition = position;
	SetState(STATE_STOPPING);
}

// 0x004F93F0
bool mcTrainController::Move(float seconds)
{
	float distance = seconds * Speed;
	if (!Forward)
		distance = -distance;
	bool moved = true;
	for (int i = 0; i < Positions.GetCount(); i++) {
		mcTrackPosition &position = Positions[i];
		int result = position.Move(distance);
		if (result == mcTrackPosition::MOVE_END) {
			moved = false;
		} else if (State != STATE_STOPPING) {
			bool last;
			if (Forward)
				last = position.Piece->Next == 0;
			else
				last = position.Piece->Previous == 0;
			if (last || result == mcTrackPosition::MOVE_LAST) {
				Vector3 stop = Forward ? position.Piece->GetEnd() : position.Piece->GetStart();
				StopAt(stop);
			}
		}
	}
	Back.Move(distance);
	if (!moved)
		Speed = 0.0f;
	return moved;
}

// 0x004F94F0
void mcTrainController::Init(mcTrain *train, mcTrainTrack *track)
{
	Train = train;
	NormalAcceleration = 3.0f;
	Acceleration = 3.0f;
	MaxSpeed = 20.0f;
	Speed = 0.0f;
	Forward = true;
	Track = track;
	BrakeDistance = 100.0f;
	WaitEnd = 0.0f;
	WaitTime = 4.0f;
	Positions.SetCount(train->Segments.GetCount());
	SetState(STATE_DRIVING);
}

// 0x004F9560
void mcTrainController::UpdateMotion(float seconds)
{
	UpdateSounds();
	if (Move(seconds)) {
		PlaceSegments();
		TurnSegments();
		UpdateVelocities();
	} else {
		SetState(STATE_WAITING);
		Warningf("mcTrainController::UpdateMotion() --- Reached End of Track, No Code support ");
	}
}

// 0x004F95B0
void mcTrainController::SetPosition(const Vector3 &position)
{
	Acceleration = NormalAcceleration;
	Speed = 0.0f;
	Forward = true;
	WaitEnd = 0.0f;
	SetState(STATE_DRIVING);
	mcTrackPiece *piece = FindPiece(position);
	float part = 0.0f;
	float space = 0.0f;
	for (int i = 0; i < Train->Segments.GetCount(); i++) {
		mcTrackPosition &place = Positions[i];
		place.Set(piece, part);
		place.Move(space);
		space = Train->GetSegment(i)->GetSpace();
		piece = place.Piece;
		part = place.Part;
	}
	Back.Set(piece, part);
	Back.Move(space - TrainSegmentGap);
	UpdateMotion(0.0f);
}

// 0x004F9670
void mcTrainController::Drive()
{
	float seconds = datTimeManager::GetSeconds();
	UpdateSpeed(seconds);
	if (Speed < 0.05f)
		return;
	UpdateMotion(seconds);
}

// 0x004F96A0
void mcTrainController::Update()
{
	if (State == STATE_STOPPING) {
		mcTrainSegment *segment = Train->GetSegment(Forward ? Train->Segments.GetCount() - 1 : 0);
		float distance = segment->Inst->Matrix.d.Dist(StopPosition);
		if (distance < BrakeDistance)
			Acceleration = -(Speed * Speed / ((distance - TrainStopDistance) * 2.0f));
		if (distance < TrainStopDistance * 2.0f)
			SetState(STATE_WAITING);
	}
	if (State == STATE_WAITING) {
		if (IsWaitOver()) {
			mcTrackPiece *piece = Positions[Forward ? Train->Segments.GetCount() - 1 : 0].Piece;
			if ((Forward && !piece->Next) || (!Forward && !piece->Previous))
				Forward = !Forward;
			SetState(STATE_DRIVING);
		}
	} else {
		Drive();
	}
}
