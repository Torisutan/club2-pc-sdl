#include "cam/transitioncs.h"
#include "cam/viewcs.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "gfx/viewport.h"
#include "vector/mathutil.h"
#include "vector/vector4.h"


// 0x0057C6D0
camTransitionCS::camTransitionCS()
{
	Camera.Identity();
	View = 0;
	From = 0;
	To = 0;
	Next = 0;
	Amount = 0.0f;
	Goal = 0.0f;
	Time = 0.0f;
}

// 0x0057C740
camTransitionCS::~camTransitionCS()
{
}

// 0x0057C750
void camTransitionCS::Reset()
{
	Camera.Identity();
	From = 0;
	To = 0;
	Next = 0;
	Amount = 0.0f;
	Goal = 0.0f;
	Time = 0.0f;
}

// 0x0057C7A0
void camTransitionCS::ForceMatrixDelta(const Vector3 &delta)
{
	From->ForceMatrixDelta(delta);
	To->ForceMatrixDelta(delta);
	camBaseCS::ForceMatrixDelta(delta);
}

// 0x0057C7D0
void camTransitionCS::StartTransition()
{
	if (!To) {
		View->SetCam(From);
		return;
	}
	if (View->Type == camViewCS::TransitionCut || View->Time == 0.0f) {
		View->SetCam(To);
		return;
	}
	Amount = 0.0f;
	Goal = From->GetBlendGoal();
	Time = View->Time;
	To->Reset();
	To->Update();
	Camera.Set(From->Camera);
}

// 0x0057C860
void camTransitionCS::StartNextTransition()
{
	if (To == Next) {
		View->SetCam(To);
		return;
	}
	From = To;
	To = Next;
	Next = 0;
	StartTransition();
}

// 0x0057C8A0
void camTransitionCS::ReverseTransition()
{
	camBaseCS *from = From;
	Goal = from->GetBlendGoal();
	Time = View->Time * Amount;
	From = To;
	To = from;
	Amount = 1.0f - Amount;
}

// 0x0057C910
void camTransitionCS::Update()
{
	if (!From) {
		if (To) {
			Warningf("DAC - TRANSITION FROM NULL CAMCS!!!");
			View->SetCam(To);
		} else
			Errorf("DAC - TRANSITION FROM/TO NULL CAMCS's!!!");
		return;
	}
	if (!To) {
		Errorf("DAC - TRANSITION TO NULL CAMCS!!!");
		View->SetCam(From);
		return;
	}

	From->Update();
	To->Update();
	Time -= datTimeManager::GetSeconds();
	if (Time <= 0.0f && Goal == 1.0f) {
		if (!Next) {
			View->SetCam(To);
			View->Callback.Call(0);
		} else {
			View->Type = camViewCS::TransitionEaseOut;
			StartNextTransition();
			View->Callback.Call(0);
		}
		return;
	}

	if (Amount < Goal) {
		Amount = 1.0f - Ramp(Time, 0.0f, View->Time) * Goal;
		switch (View->Type) {
		case camViewCS::TransitionEaseIn:
			Amount = EaseIn(Amount);
			break;
		case camViewCS::TransitionEaseOut:
			Amount = (float)EaseOut(Amount);
			break;
		case camViewCS::TransitionEaseBoth:
			Amount = EaseInOut(Amount);
			break;
		}
		CameraFOV = Lerp(Amount, From->GetFOV(), To->GetFOV());
		CameraNear = Lerp(Amount, From->GetNear(), To->GetNear());
		CameraFar = Lerp(Amount, From->GetFar(), To->GetFar());
		if (!View->Unknown44 && !View->Unknown0C) {
			if (View->UseGlobalClip)
				View->Viewport->Perspective(CameraFOV, 0.0f, View->GetClipNear(), View->GetClipFar());
			else
				View->Viewport->Perspective(CameraFOV, 0.0f, CameraNear, CameraFar);
		}
	}

	Matrix34 from;
	from = From->Camera;
	Matrix34 to;
	to = To->Camera;
	Vector3 target;
	if (From->Target && To->Target)
		target.Lerp(Amount, From->Target->d, To->Target->d);
	else if (From->Target)
		target = From->Target->d;
	else if (To->Target)
		target = To->Target->d;
	else
		target.Zero();

	// The cameras as a point they look at and a polar view of it.
	float fromDistance = from.d.Dist(target);
	Vector3 fromPoint = from.d - from.c * fromDistance;
	float toDistance = to.d.Dist(target);
	Vector3 toPoint = to.d - to.c * toDistance;
	from.d.Zero();
	to.d.Zero();
	Vector3 fromEulers, toEulers;
	fromEulers = from.GetEulers("zxy");
	toEulers = to.GetEulers("zxy");
	if (fromEulers.x - toEulers.x > PI)
		toEulers.x += 2.0f * PI;
	else if (fromEulers.x - toEulers.x < -PI)
		toEulers.x -= 2.0f * PI;
	if (fromEulers.y - toEulers.y > PI)
		toEulers.y += 2.0f * PI;
	else if (fromEulers.y - toEulers.y < -PI)
		toEulers.y -= 2.0f * PI;
	if (fromEulers.z - toEulers.z > PI)
		toEulers.z += 2.0f * PI;
	else if (fromEulers.z - toEulers.z < -PI)
		toEulers.z -= 2.0f * PI;

	Vector4 fromPolar(fromDistance, fromEulers.y, -fromEulers.x, fromEulers.z);
	Vector4 toPolar(toDistance, toEulers.y, -toEulers.x, toEulers.z);
	Vector4 polar;
	polar.Lerp(Amount, fromPolar, toPolar);
	Vector3 point;
	point.Lerp(Amount, fromPoint, toPoint);
	Camera.Identity();
	Camera.PolarView(polar.x, polar.y, polar.z, polar.w);
	Camera.d.Add(point);
}

// 0x0057CF90
void camTransitionCS::NewTransition(camBaseCS *from, camBaseCS *to)
{
	if (from == to)
		return;
	From = from;
	Next = 0;
	from->View = View;
	To = to;
	to->View = View;
	View->SetCam(this);
	StartTransition();
}

// 0x0057CFE0
void camTransitionCS::NextTransition(camBaseCS *next)
{
	if (Next == To)
		return;
	if (Next == From) {
		ReverseTransition();
		Next = 0;
		return;
	}
	Next = next;
}
