// A trigger that is a line across the road. The names are ours, and so is the file name.
#include "mcgame/trigger.h"

#include "data/tokenizer.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "mcgame/car.h"
#include "mcgame/racer.h"
#include "ph/collider.h"
#include "vector/geometry.h"


// 0x00516960
mcTriggerLine::mcTriggerLine()
{
	From.Zero();
	To.Zero();
}

// 0x00516990
mcTriggerLine::~mcTriggerLine()
{
}

// 0x005169A0
bool mcTriggerLine::LoadPlace(datBaseTokenizer &tokenizer)
{
	tokenizer.GetVector(From);
	tokenizer.GetVector(To);
	OneWay = tokenizer.GetInt() != 0;
	return true;
}

// 0x005169E0
bool mcTriggerLine::Test(mcRacer *racer)
{
	mcCar *car = racer->GetCar();
	const Vector3 &last = car->GetSim()->Collider->LastMatrix.d;
	float s = 0.0f;
	float t = 0.0f;
	bool crossed = SegmentToSegment2D(last.x, last.z, car->Matrix.d.x, car->Matrix.d.z, &s, From.x, From.z, To.x, To.z, &t, OneWay);
	if (crossed)
		Start(1);
	return crossed;
}

// 0x00516A60
void mcTriggerLine::Draw()
{
	gfxRenderState::SetWorld(gfxIdentity);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(0xb2ff0000);
	vgl_VERTEX_VCT1(From);
	vgl_VERTEX_VCT1(From.x, From.y + 5.0f, From.z);
	vgl_VERTEX_VCT1(To);
	vgl_VERTEX_VCT1(To.x, To.y + 5.0f, To.z);
	vglEnd();
	if (OneWay) {
		// An arrow to the side that counts.
		vglColor(0xb2ffff00);
		Vector3 middle;
		middle.Add(To, From);
		middle.Scale(0.5f);
		Vector3 dir;
		dir.Subtract(To, From);
		Vector3 tip(dir.z * -0.1f, 0.0f, dir.x * 0.1f);
		tip.Add(middle);
		vglBegin(gfxTriangleStrip, 3);
		vgl_VERTEX_VCT1(middle.x, middle.y + 5.0f, middle.z);
		vgl_VERTEX_VCT1(tip.x, tip.y + 2.5f, tip.z);
		vgl_VERTEX_VCT1(middle);
		vglEnd();
	}
}
