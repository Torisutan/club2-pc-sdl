// The file name is ours. DrawIcons (0x0045A420) is in docs/wip/mcui_iconbase.c.
#include "mcui/iconbase.h"
#include "core/output.h"
#include "data/parser.h"
#include "ui/master.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"


// 0x0045A3E0
void mcUiIconBase::Show()
{
	Current = Last = -1;
	FadesIn = false;
	State = STATE_ENTER;
}

// 0x0045A400
void mcUiIconBase::Hide()
{
	State = STATE_EXIT;
}

// 0x0045A410
void mcUiIconBase::Update()
{
	uiWidget::Update();
}


// 0x0045A420
void mcUiIconBase::DrawIcons(DisplayType *lastType, DisplayType *type)
{
	float time = datTimeManager::GetElapsedTime();
	bool lastIsOut, isDone;
	switch (State) {
	case STATE_IDLE:
		if (Current >= 0)
			RenderIcon(Current, Alpha, true);
		break;
	case STATE_ENTER:
		lastIsOut = true;
		isDone = false;
		if (Last >= 0) {
			if (lastType->FadeOutDuration > 0.0f)
				LastAlpha = 1.0f - Min(1.0f, Max(time - LastFadeStart, 0.0f) / lastType->FadeOutDuration);
			else
				LastAlpha = 0.0f;
			if (LastAlpha != 0.0f) {
				RenderIcon(Last, LastAlpha, false);
				lastIsOut = false;
			}
		} else {
			LastAlpha = 0.0f;
		}
		Alpha = 0.0f;
		if (Current >= 0) {
			if (SelectTime + type->LoadDelay < time) {
				if (!FadesIn && IsLoaded(Current, true) && SelectTime + type->FadeInDelay < time) {
					FadeInStart = time;
					FadesIn = true;
					PlayIconSound();
				}
				if (FadesIn) {
					if (type->FadeInDuration > 0.0f)
						Alpha = Min(1.0f, Max(time - FadeInStart, 0.0f) / type->FadeInDuration);
					else
						Alpha = 1.0f;
					RenderIcon(Current, Alpha, true);
					isDone = Alpha == 1.0f;
				}
			}
		} else {
			isDone = true;
		}
		if (lastIsOut && isDone)
			State = STATE_IDLE;
		break;
	case STATE_EXIT:
		lastIsOut = true;
		isDone = true;
		if (Last >= 0) {
			if (lastType->ExitFadeOutDuration > 0.0f)
				LastAlpha = 1.0f - Min(1.0f, Max(time - LastFadeStart, 0.0f) / lastType->ExitFadeOutDuration);
			else
				LastAlpha = 0.0f;
			if (LastAlpha != 0.0f) {
				RenderIcon(Last, LastAlpha, false);
				lastIsOut = false;
			}
		} else {
			LastAlpha = 0.0f;
		}
		if (Current >= 0 && type->ExitFadeOutDuration > 0.0f) {
			float alpha = 1.0f - Min(1.0f, Max(time - ExitFadeStart, 0.0f) / type->ExitFadeOutDuration);
			if (alpha != 0.0f) {
				RenderIcon(Current, alpha, true);
				isDone = false;
			}
		}
		if (lastIsOut && isDone)
			State = STATE_IDLE;
		break;
	}
}

// 0x0045A710
mcUiIconBase::DisplayType::DisplayType() : PosX(0), PosY(0), BlendColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	LoadDelay = 0.0f;
	FadeOutDuration = 0.2f;
	FadeInDuration = 0.2f;
	FadeInDelay = 0.3f;
	StartFadeInDelay = 3.0f;
	ExitFadeOutDuration = 1.0f;
}

// 0x0045A760
void mcUiIconBase::DisplayType::FileIO(datParser &parser, const char *prefix, const char *name, bool colors)
{
	char key[160];
	formatf(key, sizeof(key), "%sdt.%s.PosX", prefix, name);
	parser.AddValue(key, &PosX);
	formatf(key, sizeof(key), "%sdt.%s.PosY", prefix, name);
	parser.AddValue(key, &PosY);
	if (colors) {
		formatf(key, sizeof(key), "%sdt.%s.BlendColor", prefix, name);
		parser.AddValue(key, &BlendColor);
	}
	formatf(key, sizeof(key), "%sdt.%s.LoadDelay", prefix, name);
	parser.AddValue(key, &LoadDelay);
	formatf(key, sizeof(key), "%sdt.%s.FadeOutDuration", prefix, name);
	parser.AddValue(key, &FadeOutDuration);
	formatf(key, sizeof(key), "%sdt.%s.FadeInDuration", prefix, name);
	parser.AddValue(key, &FadeInDuration);
	formatf(key, sizeof(key), "%sdt.%s.FadeInDelay", prefix, name);
	parser.AddValue(key, &FadeInDelay);
	formatf(key, sizeof(key), "%sdt.%s.StartFadeInDelay", prefix, name);
	parser.AddValue(key, &StartFadeInDelay);
	formatf(key, sizeof(key), "%sdt.%s.ExitFadeOutDuration", prefix, name);
	parser.AddValue(key, &ExitFadeOutDuration);
}

// 0x0045A940
mcUiIconBase::IconId::IconId()
{
	Pictures = -1;
	Picture = -1;
}

// 0x0045A960
mcUiIconBase::~mcUiIconBase()
{
}

// 0x0045AA10
void mcUiIconBase::Move(int direction, mcUiFlowControl::Path *lastPath, mcUiFlowControl::Path *path)
{
	datRef<mcUiFlowControl::SelectionGroup> group = path->Groups[path->Depth];
	datRef<mcUiFlowControl::SelectionOption> option = group->GetItem(path->Selected[path->Depth]).Option;
	int current = Current;
	Select(group, option, false);
	if (current != Current) {
		FadesIn = false;
		State = STATE_ENTER;
	}
}

// 0x0045AAB0
mcUiIconBase::mcUiIconBase(const char *name, int priority) : uiWidget(name, 0, true, true), Unknown48(true)
{
	Current = -1;
	Last = -1;
	State = STATE_IDLE;
	LastFadeStart = 0.0f;
	ExitFadeStart = 0.0f;
	SelectTime = 0.0f;
	FadesIn = false;
	Alpha = 0.0f;
	Unknown78 = false;
	AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
}

// 0x0045AB50
void mcUiIconBase::SetFlowControl(const datRef<mcUiFlowControl> &flowControl)
{
	FlowControl = flowControl;
}

// LINK merged what follows with functions of other files.
// 0x0055E970
int mcUiIconBase::GetCurrent()
{
	return Current;
}
