// The file name Train.cpp is in the exe. The names in it are ours.
#include "mcai/train.h"

#include "core/new.h"
#include "mcai/traincontroller.h"


// 0x004F5A70, merged with aiAmbientTable::GetEntry
mcTrainSegment *mcTrain::GetSegment(int index)
{
	return &Segments[index];
}

// 0x004F77C0
void mcTrain::SetPosition(const Vector3 &position)
{
	Position = position;
	Controller->SetPosition(position);
}

// 0x004F77F0
void mcTrain::SetSpeed(float speed)
{
	Speed = speed;
	Controller->SetMaxSpeed(speed);
}

// 0x004F7810
void mcTrain::Set(const Vector3 &position, float speed)
{
	SetSpeed(speed);
	SetPosition(position);
}

// 0x004F7830
void mcTrain::Show()
{
	for (int i = 0; i < Segments.GetCount(); i++)
		GetSegment(i)->SetVisible(true);
}

// 0x004F7860
void mcTrain::DrawDebug()
{
	for (int i = 0; i < Segments.GetCount(); i++)
		GetSegment(i)->DrawDebug();
	Vector3 back;
	Controller->Back.GetPosition(back);
}

// 0x004F78A0
void mcTrain::UpdateSegments()
{
	for (int i = 0; i < Segments.GetCount(); i++)
		GetSegment(i)->Update();
}

// 0x004F78D0
mcTrain::mcTrain()
{
	Controller = 0;
	Position.Set(0.0f, 0.0f, 0.0f);
	Speed = 0.0f;
}

// 0x004F7900
void mcTrain::Reset()
{
	Set(Position, Speed);
	for (int i = 0; i < Segments.GetCount(); i++)
		GetSegment(i)->Reset();
}

// 0x004F7940
void mcTrain::Update()
{
	Controller->Update();
	UpdateSegments();
}

// 0x004F7A20
void mcTrain::Shutdown()
{
	Segments.Clear();
	delete Controller;
	Controller = 0;
}

// 0x004F7A80
mcTrain::~mcTrain()
{
	Shutdown();
}

// 0x004F7AB0
void mcTrain::Init(int numSegments, mcTrainTrack *track)
{
	Shutdown();
	Segments.SetCount(numSegments);
#line 36 "Train.cpp"
	Controller = NEW mcTrainController;
	Controller->Init(this, track);
}
