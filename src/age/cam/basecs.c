#include "cam/basecs.h"
#include "cam/transitioncs.h"
#include "cam/viewcs.h"
#include "data/parser.h"
#include "gfx/viewport.h"


// 0x0057C4E0
camBaseCS::camBaseCS()
{
	Camera.Identity();
	Goal.Identity();
	Target = 0;
	View = 0;
	BlendTime = 1.2f;
	BlendGoal = 1.0f;
	CameraFOV = 65.0f;
	CameraNear = 0.5f;
	CameraFar = 600.0f;
}

// 0x0057C570
camBaseCS::~camBaseCS()
{
}

// 0x0057C580
const char *camBaseCS::GetDirName()
{
	return "tune/camera";
}

// 0x0057C590
int camBaseCS::IsViewCSInTransition() const
{
	if (View)
		return View->Transition == View->Current;
	return 0;
}

// 0x0057C5B0
void camBaseCS::UpdateView()
{
	if (View && View->Viewport)
		View->Viewport->Perspective(GetFOV(), 0.0f, GetNear(), GetFar());
}

// 0x0057C5F0
void camBaseCS::ForceMatrixDelta(const Vector3 &delta)
{
	Camera.d.Add(delta);
	Goal.d.Add(delta);
}

// 0x0057C630
void camBaseCS::FileIO(datParser &parser)
{
	parser.AddValue("BlendTime", &BlendTime);
	parser.AddValue("BlendGoal", &BlendGoal);
	parser.AddValue("CameraFOV", &CameraFOV);
	parser.AddValue("CameraNear", &CameraNear);
	parser.AddValue("CameraFar", &CameraFar);
}

// 0x0057C6C0
void camBaseCS::AfterLoad()
{
	UpdateView();
}
