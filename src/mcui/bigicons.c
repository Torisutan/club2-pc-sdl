// The file name is in the exe, next to an allocation. For the other names see the header.
#include "mcui/bigicons.h"
#include "mcui/asyncio.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "snd_control/control.h"
#include "ui/master.h"
#include "ui/string.h"

#include <algorithm>


// #line gives an allocation its original line number, which the exe holds.

// 0x00465AF0
mcUiBigIcons::~mcUiBigIcons()
{
	delete DissolveSound;
}

// 0x00465B50
void mcUiBigIcons::Init()
{
#line 33
	DissolveSound = NEW sndControl("ui:screen_dissolve");
	DissolveSound->SetGroup(AUDIOMGR->PauseGroup);
}

// 0x00465BA0
void mcUiBigIcons::Hide()
{
	mcUiIconBase::Hide();
	float time = datTimeManager::GetElapsedTime();
	if (Last >= 0)
		LastFadeStart = time - (1.0f - LastAlpha) * DisplayTypes[Icons[Last].DisplayTypeIdx].ExitFadeOutDuration;
	if (Current >= 0)
		ExitFadeStart = time - (1.0f - Alpha) * DisplayTypes[Icons[Current].DisplayTypeIdx].ExitFadeOutDuration;
	Alpha = 0.0f;
}

// 0x00465C10
void mcUiBigIcons::SetColor(const Vector4 &color, int displayType)
{
	DisplayTypes[displayType].BlendColor = color;
}

// 0x00465C40
void mcUiBigIcons::Draw()
{
	if (IsActive() && Unknown48) {
		mcUiIconBase::Draw();
		DrawIcons(&DisplayTypes[Icons[Last].DisplayTypeIdx], &DisplayTypes[Icons[Current].DisplayTypeIdx]);
	}
}

// 0x00465C90
bool mcUiBigIcons::IsLoaded(int icon, bool current)
{
	return mcUiAsyncIo::Instance->GetTexture(Icons[icon].Name) != 0;
}

// 0x00465CC0
void mcUiBigIcons::RenderIcon(int icon, float alpha, bool current)
{
	gfxTexture *texture = mcUiAsyncIo::Instance->GetTexture(Icons[icon].Name);
	if (texture) {
		DisplayType &type = DisplayTypes[Icons[icon].DisplayTypeIdx];
		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		Vector4 color(type.BlendColor);
		int width = (int)(texture->Width * type.Scale);
		int height = (int)(texture->Height * type.Scale);
		color.Scale(alpha);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetColorWrite(true, false);
		gfxRenderState::SetTexture(texture);
		switch (type.RenderType) {
		case RENDER_BLENDED:
			gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
			break;
		case RENDER_ADDED:
			gfxRenderState::SetBlendSet((gfxBlendSet)7, 0x80);
			break;
		default:
			Quitf("mcUiBigIcons::RenderIcon: undefined render type: %d", type.RenderType);
			break;
		}
		gfxDrawRect(type.PosX, type.PosY, type.PosX + (int)(width / gfxPixelAspect), type.PosY + height, 0, texture->Height, texture->Width, 0,
			PackColor(color), 1, 0, 0.0f);
		gfxRenderState::SetBlendSet(blendSet, 0x80);
	}
}

// 0x00465E50
void mcUiBigIcons::PlayIconSound()
{
	DissolveSound->Stop();
	DissolveSound->Play();
}

// 0x00465E70
int mcUiBigIcons::AddDisplayType(const char *name, int renderType)
{
	formatf(DisplayTypes[DisplayTypeCount].Name, sizeof(DisplayTypes[DisplayTypeCount].Name), "%s", name);
	DisplayTypes[DisplayTypeCount].RenderType = renderType;
	DisplayTypeCount++;
	return DisplayTypeCount - 1;
}

// 0x00465ED0
void mcUiBigIcons::AddPicture(int pictures, const char *name, int displayType, int picture)
{
	mcUiAsyncIo::Instance->AddTexture(name);
	Icons[IconCount].Pictures = pictures;
	Icons[IconCount].Picture = picture;
	Icons[IconCount].DisplayTypeIdx = displayType;
	formatf(Icons[IconCount].Name, sizeof(Icons[IconCount].Name), "%s", name);
	IconCount++;
}

// Merged by LINK with the one of vehicle3d.c at 0x004577F0.
static bool IsLess(const mcUiBigIcons::BigIconId &a, const mcUiBigIcons::BigIconId &b)
{
	if (a.Pictures != b.Pictures)
		return a.Pictures < b.Pictures;
	return a.Picture < b.Picture;
}

// 0x00465F60
static bool IsLessPictures(const mcUiBigIcons::BigIconId &a, const mcUiBigIcons::BigIconId &b)
{
	return a.Pictures < b.Pictures;
}

// 0x00465F80
void mcUiBigIcons::FileIO(datParser &parser)
{
	mcUiIconBase::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	for (int i = 0; i < DisplayTypeCount; i++)
		DisplayTypes[i].FileIO(parser, prefix, DisplayTypes[i].Name, Unknown78);
}

// 0x00466000
mcUiBigIcons::DisplayType::DisplayType()
{
	Scale = 1.0f;
}

// 0x00466040
void mcUiBigIcons::DisplayType::FileIO(datParser &parser, const char *prefix, const char *name, bool colors)
{
	mcUiIconBase::DisplayType::FileIO(parser, prefix, name, colors);
	char key[160];
	formatf(key, sizeof(key), "%sdt.%s.Scale", prefix, name);
	parser.AddValue(key, &Scale);
}

// At 0x004660B0. match.py can not tell it from the copy constructor, so it has no tag. It was compared by hand.
mcUiBigIcons::BigIconId::BigIconId()
{
	Name[0] = 0;
}

// 0x004660F0
mcUiBigIcons::mcUiBigIcons(const char *name, int priority) : mcUiIconBase(name, priority), DisplayTypeCount(0)
{
	IconCount = 0;
	DissolveSound = 0;
}

// 0x004669A0
void mcUiBigIcons::Select(datRef<mcUiFlowControl::SelectionGroup> group, datRef<mcUiFlowControl::SelectionOption> option, bool start)
{
	BigIconId key;
	float time = datTimeManager::GetElapsedTime();
	int last = Current;
	if (!option->Disabled) {
		int picture = option->Picture;
		key.Pictures = group->Pictures;
		key.Picture = picture;
		std::pair<BigIconId *, BigIconId *> range = std::equal_range(Icons, Icons + IconCount, key, IsLessPictures);
		if (range.first == range.second) {
			Current = -1;
		} else {
			BigIconId *found = std::lower_bound(range.first, range.second, key, IsLess);
			if (found == range.second || found->Picture != picture) {
				picture = -1;
				key.Picture = picture;
				found = std::lower_bound(range.first, range.second, key, IsLess);
				if (found == range.second || found->Picture != picture)
					Current = -1;
				else
					Current = found - Icons;
			} else {
				Current = found - Icons;
			}
		}
	} else {
		Current = -1;
	}
	if (last != Current) {
		if (Last < 0 || LastAlpha < Alpha) {
			Last = last;
			if (last >= 0)
				LastFadeStart = time - (1.0f - Alpha) * DisplayTypes[Icons[last].DisplayTypeIdx].FadeOutDuration;
		}
		if (Current >= 0) {
			DisplayType &type = DisplayTypes[Icons[Current].DisplayTypeIdx];
			SelectTime = time;
			if (start)
				SelectTime = time + type.StartFadeInDelay;
		}
	}
}

// 0x00466F10
void mcUiBigIcons::PrepareForUsage()
{
	Displayf("mcUiBigIcons::PrepareForUsage: number of big icons: %d", IconCount);
	std::sort(Icons, Icons + IconCount, IsLess);
}

// LINK merged what follows with functions of other files.
// 0x004575D0
void mcUiBigIcons::Update()
{
	mcUiIconBase::Update();
}

// 0x00457E00
void mcUiBigIcons::Show()
{
	mcUiIconBase::Show();
	Select(FlowControl->CurrentGroup, FlowControl->CurrentGroup->GetSelectedItem().Option, true);
}
