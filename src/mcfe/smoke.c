// The file name is ours.
#include "mcfe/smoke.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "gfx/pipeline.h"
#include "ui/base.h"


// 0x00445DE0
mcFeSmoke::mcFeSmoke(const char *name, int priority) : mcUiSmoke(name, priority)
{
}

// 0x00445ED0
mcFeSmoke::~mcFeSmoke()
{
}

// 0x00445F00
void mcFeSmoke::Update()
{
	if (!(gfxPipeline::Flags & gfxPipeline::FLAG_INACTIVE)) {
		if (IsActive()) {
			uiRef<uiWidget> colors;
			if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
				SetBlendColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::Smoke, false));
				Vector4 color;
				color = static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::SmokeBackground, false);
				Vector3 background(color.x, color.y, color.z);
				SetBackgroundBlendColor(background);
			}
		}
		mcUiSmoke::Update();
	}
}
