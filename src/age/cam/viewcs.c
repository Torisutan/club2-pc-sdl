#include "cam/viewcs.h"
#include "cam/transitioncs.h"
#include "data/parser.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"


// 0x0057C220
camViewCS::camViewCS()
{
	Viewport = 0;
	Current = 0;
	Next = 0;
	Transition = 0;
	Unknown0C = 0;
	Time = 0.0f;
	Type = TransitionNone;
	UseGlobalClip = false;
	Unknown44 = false;
	ClipFar = 460.0f;
	ClipNear = 0.5f;
}

// 0x0057C270
const char *camViewCS::GetClassName()
{
	return "camViewCS";
}

// 0x0057C280
camViewCS::~camViewCS()
{
}

// 0x0057C290
void camViewCS::SetViewport(gfxViewport *viewport)
{
	Viewport = viewport;
}

// 0x0057C2A0
void camViewCS::SetTransition(camTransitionCS *transition)
{
	Transition = transition;
	transition->View = this;
}

// 0x0057C2B0
void camViewCS::SetCam(camBaseCS *camera)
{
	if (camera != Transition && Current != Transition)
		Type = TransitionCut;
	Current = camera;
	camera->View = this;
	Next = 0;
}

// 0x0057C2E0
int camViewCS::NewCam(camBaseCS *camera, int type, float time, datCallback callback)
{
	Type = (short)type;
	Time = time;
	Callback = callback;
	if (camera == Current || type == TransitionCut || !Transition) {
		SetCam(camera);
		return 0;
	}
	if (Current == Transition) {
		Transition->NextTransition(camera);
		Next = camera;
		return 1;
	}
	Transition->NewTransition(Current, camera);
	Next = camera;
	Current = Transition;
	return 1;
}

// 0x0057C370
void camViewCS::Update()
{
	Current->Update();
	if (Current != Transition)
		Type = TransitionNone;
}

// 0x0057C390
void camViewCS::SetView()
{
	gfxRenderState::SetCamera(Current->Camera);
	if (UseGlobalClip)
		Viewport->Perspective(Current->GetFOV(), 0.0f, GetClipNear(), GetClipFar());
	else
		Viewport->Perspective(Current->GetFOV(), 0.0f, Current->GetNear(), Current->GetFar());
}

// 0x0057C400
void camViewCS::Reset()
{
	if (Transition)
		Transition->Reset();
	Current->Reset();
	Next = 0;
	Type = TransitionNone;
	Time = 0.0f;
}

// 0x0057C430
int camViewCS::IsActive(const camBaseCS *camera) const
{
	if (Current == camera)
		return 1;
	if (Current == Transition && (Transition->From == camera || Transition->To == camera))
		return -1;
	return 0;
}

// 0x0057C470
void camViewCS::FileIO(datParser &parser)
{
	parser.AddValue("UseGlobalClip", &UseGlobalClip);
	parser.AddValue("Clip Near", &ClipNear);
	parser.AddValue("Clip Far", &ClipFar);
}
