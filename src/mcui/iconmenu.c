// The file name is in the exe, next to the allocations. For the other names see the header. Blend for one icon (0x00463670)
// and Draw (0x004656C0) are in docs/wip/mcui_iconmenu.c.
#include "mcui/iconmenu.h"
#include "mcui/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "input/mouse.h"
#include "snd_control/control.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <algorithm>
#include <math.h>


// #line gives an allocation its original line number, which the exe holds.

// 0x004634C0
void mcUiIconMenu::Update()
{
	uiVisual::Update();
	Colors[COLOR_CURSOR_TRANSPARENT] = CursorTransparentColor;
	Colors[COLOR_REGULAR_HIDDEN] = Colors[COLOR_REGULAR];
	Colors[COLOR_REGULAR_HIDDEN].w = 0.0f;
	Colors[COLOR_CURSOR_HIDDEN] = Colors[COLOR_CURSOR];
	Colors[COLOR_CURSOR_HIDDEN].w = 0.0f;
}

// 0x00463540
void mcUiIconMenu::AfterLoad()
{
	UpdateLayout();
}

// 0x00463550
void mcUiIconMenu::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	uiVisual::HandleEvent(sender, event, data);
}

// 0x00463560
bool mcUiIconMenu::IsSliding()
{
	return Anim == ANIM_ENTER || Anim == ANIM_EXIT;
}

// 0x00463580
bool mcUiIconMenu::IsIdle()
{
	float length = 0.0f;
	switch (Anim) {
	case ANIM_CHANGE:
		length = ChangeLength;
		break;
	case ANIM_NEW_GROUP:
		length = UpDownAnimLength;
		break;
	case ANIM_ENTER:
		length = SlideInAnimLength;
		break;
	case ANIM_EXIT:
		length = SlideOutAnimLength;
		break;
	}
	if (Anim != ANIM_NONE && length + AnimStart <= datTimeManager::GetElapsedTime()) {
		LastAnim = Anim;
		Anim = ANIM_NONE;
		AnimOvertime = datTimeManager::GetElapsedTime() - (length + AnimStart);
	}
	if (Anim == ANIM_NONE)
		return true;
	return false;
}

// 0x00463620
void mcUiIconMenu::SetRegularColor(const Vector4 &color)
{
	Colors[COLOR_REGULAR] = color;
}

// 0x00463640
void mcUiIconMenu::SetCursorColor(const Vector4 &color)
{
	Colors[COLOR_CURSOR] = color;
}

// Our name: the exe has no copy that is not inlined.
inline int Lerp(float t, int a, int b)
{
	return (int)(a + (b - a) * t);
}

// 0x00463670
void mcUiIconMenu::Blend(const Icon *from, const Icon *to, Icon *result, float t)
{
	result->Index = to->Index;
	result->Texture = to->Texture;
	result->Rgba.Lerp(t, Colors[from->Color], Colors[to->Color]);
	result->Color = to->Color;
	result->Depth = Lerp(t, from->Depth, to->Depth);
	result->PosX = Lerp(t, from->PosX, to->PosX);
	result->PosY = Lerp(t, from->PosY, to->PosY);
	float scaleX = Lerp(t, from->ScaleX, to->ScaleX);
	result->ScaleX = scaleX;
	float scaleY = Lerp(t, from->ScaleY, to->ScaleY);
	result->ScaleY = scaleY;
	result->Extra = to->Extra;
}

// 0x00463790
void mcUiIconMenu::UpdateColors(Layout *layout)
{
	for (int i = 0; i < layout->Count; i++)
		layout->Icons[i].Rgba = Colors[layout->Icons[i].Color];
}

// 0x004637F0
void mcUiIconMenu::DrawIcon(gfxTexture *texture, int x, int y, const Vector4 &color, float scaleX, float scaleY)
{
	if (texture) {
		int halfWidth = (int)(texture->Width * IconScale * scaleX * 0.5f);
		int halfHeight = (int)(texture->Height * IconScale * scaleY * 0.5f);
		gfxRenderState::SetTexture(texture);
		gfxDrawRect(x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight, 0, texture->Height, texture->Width, 0, PackColor(color),
			1, 0, 0.0f);
	}
}

// 0x00463890
int mcUiIconMenu::GetInput()
{
	if (IsIdle()) {
		mcUiMouse *mouse = mcUiMouse::Instance;
		int pointed = -1;
		Layout *layout = Current;
		int x = mouse->GetX();
		int y = mouse->GetY();
		for (int i = 0; i < layout->Count; i++) {
			layout->Icons[i].Highlighted = false;
			if (layout->Icons[i].Index >= 0) {
				if (layout->Icons[i].Texture) {
					int halfWidth = (int)(layout->Icons[i].Texture->Width * layout->Icons[i].ScaleX * 0.5f);
					int halfHeight = (int)(layout->Icons[i].Texture->Height * layout->Icons[i].ScaleY * 0.5f);
					int iconX = layout->Icons[i].PosX + X;
					int iconY = layout->Icons[i].PosY + Y;
					if (iconX - halfWidth < x && iconX + halfWidth > x && iconY - halfHeight < y && iconY + halfHeight > y) {
						layout->Icons[i].Highlighted = true;
						if (ioMouse::GetPressedButtons() & 1)
							pointed = i;
					}
				}
			}
		}
		if (pointed >= 0)
			return pointed - layout->Current;
	}
	return 0;
}

// 0x004639E0
bool mcUiIconMenu::IsBehind(const Icon *a, const Icon *b)
{
	return a->Depth < b->Depth;
}

// 0x00463A00
void mcUiIconMenu::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[160];
	formatf(name, sizeof(name), "%sMaxNumberOfItemsShown", prefix);
	parser.AddValue(name, &MaxNumberOfItemsShown);
	formatf(name, sizeof(name), "%sIconScale", prefix);
	parser.AddValue(name, &IconScale);
	formatf(name, sizeof(name), "%sCenterItemHSpacing", prefix);
	parser.AddValue(name, &CenterItemHSpacing);
	formatf(name, sizeof(name), "%sRegularHSpacing", prefix);
	parser.AddValue(name, &RegularHSpacing);
	formatf(name, sizeof(name), "%sCursorTransparentColor", prefix);
	parser.AddValue(name, &CursorTransparentColor);
	formatf(name, sizeof(name), "%sLeftRightAnimLength", prefix);
	parser.AddValue(name, &LeftRightAnimLength);
	formatf(name, sizeof(name), "%sLeftRightMinimalAnimLength", prefix);
	parser.AddValue(name, &LeftRightMinimalAnimLength);
	formatf(name, sizeof(name), "%sLeftRightNumLockedIconsForMaxSpeed", prefix);
	parser.AddValue(name, &LeftRightNumLockedIconsForMaxSpeed);
	formatf(name, sizeof(name), "%sUpDownAnimLength", prefix);
	parser.AddValue(name, &UpDownAnimLength);
	formatf(name, sizeof(name), "%sSlideInAnimLength", prefix);
	parser.AddValue(name, &SlideInAnimLength);
	formatf(name, sizeof(name), "%sSlideInInitialPauseLength", prefix);
	parser.AddValue(name, &SlideInInitialPauseLength);
	formatf(name, sizeof(name), "%sSlideInSlidePartLength", prefix);
	parser.AddValue(name, &SlideInSlidePartLength);
	formatf(name, sizeof(name), "%sSlideInOffScreenPos", prefix);
	parser.AddValue(name, &SlideInOffScreenPos);
	formatf(name, sizeof(name), "%sSlideOutAnimLength", prefix);
	parser.AddValue(name, &SlideOutAnimLength);
	formatf(name, sizeof(name), "%sSlideOutShrinkPartLength", prefix);
	parser.AddValue(name, &SlideOutShrinkPartLength);
	formatf(name, sizeof(name), "%sSlideOutToSecondCornerPartLength", prefix);
	parser.AddValue(name, &SlideOutToSecondCornerPartLength);
	formatf(name, sizeof(name), "%sSlideOutCorner1PosX", prefix);
	parser.AddValue(name, &SlideOutCorner1PosX);
	formatf(name, sizeof(name), "%sSlideOutCorner2PosX", prefix);
	parser.AddValue(name, &SlideOutCorner2PosX);
	formatf(name, sizeof(name), "%sSlideOutCorner2PosYOffset", prefix);
	parser.AddValue(name, &SlideOutCorner2PosYOffset);
	formatf(name, sizeof(name), "%sSlideOutEndPosX", prefix);
	parser.AddValue(name, &SlideOutEndPosX);
}

// 0x00463E70
mcUiIconMenu::Icon::Icon()
{
	Texture = 0;
	PosX = 0;
	PosY = 0;
	ScaleX = 1.0f;
	ScaleY = 1.0f;
	Extra = false;
	Highlighted = false;
}

// 0x00463F90
mcUiIconMenu::~mcUiIconMenu()
{
	delete Current;
	delete From;
	delete Blended;
	delete To;
	delete Corner;
	if (StrokeTexture)
		gfxReleaseTexture(StrokeTexture);
	if (CoverTexture)
		gfxReleaseTexture(CoverTexture);
	if (LockedTexture)
		gfxReleaseTexture(LockedTexture);
	delete LockedSound;
	delete FlyInSound;
	delete OffScreenSound;
}

// 0x00464060
void mcUiIconMenu::Blend(const Layout *from, const Layout *to, Layout *result, float t)
{
	int count = 0;
	for (int i = 0; i < from->Count; i++) {
		for (int j = 0; j < to->Count; j++) {
			if (from->Icons[i].Index == to->Icons[j].Index && from->Icons[i].Extra == to->Icons[j].Extra) {
				Blend(&from->Icons[i], &to->Icons[j], &result->Icons[i], t);
				count++;
			}
		}
	}
	result->Count = count;
}

// 0x00464130
float mcUiIconMenu::GetChangeLength(const mcUiFlowControl::Path *path)
{
	datRef<mcUiFlowControl::SelectionGroup> group = path->Groups[path->Depth];
	if (!group->GetItem(path->Selected[path->Depth]).Option->Disabled)
		return LeftRightAnimLength;
	int next = -1;
	int index = path->Selected[path->Depth];
	do {
		next++;
		index++;
		if (index == group->GetCount())
			index = 0;
	} while (group->GetItem(index).Option->Disabled == true);
	int previous = -1;
	index = path->Selected[path->Depth];
	do {
		previous++;
		index--;
		if (index < 0)
			index = group->GetCount() - 1;
	} while (group->GetItem(index).Option->Disabled == true);
	float t = (float)Min(next, previous) / LeftRightNumLockedIconsForMaxSpeed;
	t = EaseOut(Min(t, 1.0f));
	return Lerp(t, LeftRightAnimLength, LeftRightMinimalAnimLength);
}

// 0x00464290
mcUiIconMenu::Layout::Layout()
{
	Count = 0;
	Current = 0;
	OptionCount = 0;
}

// 0x00464330
mcUiIconMenu::mcUiIconMenu(const char *name, int priority) : uiVisual(name, 0, 0, 0), Current(0), From(0), Blended(0), To(0), Corner(0),
	MaxNumberOfItemsShown(6), IconScale(1.0f), CenterItemHSpacing(60), RegularHSpacing(40), CursorTransparentColor(0.5f, 0.5f, 0.5f, 0.0f),
	AnimStart(0.0f), Anim(ANIM_NONE), AnimOvertime(0.0f), LastAnim(ANIM_NONE), LeftRightAnimLength(0.2f), LeftRightMinimalAnimLength(0.1f),
	LeftRightNumLockedIconsForMaxSpeed(3), ChangeLength(0.2f), UpDownAnimLength(0.2f), SlideInAnimLength(1.4f), SlideInInitialPauseLength(0.6f),
	SlideInSlidePartLength(0.6f), SlideInOffScreenPos(700), SlideOutAnimLength(0.65f), SlideOutShrinkPartLength(0.3f),
	SlideOutToSecondCornerPartLength(0.15f), SlideOutCorner1PosX(93), SlideOutCorner2PosX(65), SlideOutCorner2PosYOffset(-33), SlideOutEndPosX(-35),
	StrokeTexture(0), CoverTexture(0), LockedTexture(0), LockedSound(0), FlyInSound(0), OffScreenSound(0), FlyInSoundPlayed(false),
	OffScreenSoundPlayed(false)
{
	AddToMaster(priority);
	SetTuned(true);
#line 35
	Current = NEW Layout;
	From = NEW Layout;
	Blended = NEW Layout;
	To = NEW Layout;
	Corner = NEW Layout;
	StrokeTexture = gfxGetTexture("ui_icon_activation_stroke", false, false);
	CoverTexture = gfxGetTexture("ui_icon_black", false, false);
	LockedTexture = gfxGetTexture("ui_icon_locked", false, false);
	Colors[COLOR_REGULAR].Set(0.2f, 0.0f, 0.5f, 1.0f);
	Colors[COLOR_CURSOR].Set(0.4f, 0.1f, 0.8f, 1.0f);
	Colors[COLOR_CURSOR_TRANSPARENT].Set(0.5f, 0.5f, 0.5f, 0.0f);
}

// 0x00464620
void mcUiIconMenu::SetFlowControl(const datRef<mcUiFlowControl> &flowControl)
{
	FlowControl = flowControl;
}

// 0x00464660
void mcUiIconMenu::SetLayout(Layout *layout, const mcUiFlowControl::Path *path, bool hideCursor)
{
	datRef<mcUiFlowControl::SelectionOption> option;
	datRef<mcUiFlowControl::SelectionGroup> group = path->Groups[path->Depth];
	bool selected = false;
	int count = group->GetCount();
	int shown = Min(MaxNumberOfItemsShown, count);
	int before = (shown - 1) / 2;
	int first = path->Selected[path->Depth] - before;
	if (first < 0)
		first += count;
	layout->Current = before;
	int i, index;
	for (i = 0, index = first; i < shown; i++, index++) {
		if (index >= count)
			index = 0;
		option = group->GetItem(index).Option;
		if (option->Disabled == true)
			layout->Icons[i].Texture = LockedTexture;
		else
			layout->Icons[i].Texture = option->Icon;
		layout->Icons[i].Index = index;
		if (index == path->Selected[path->Depth] && !option->Disabled) {
			layout->Icons[i].Color = COLOR_CURSOR;
			layout->Icons[i].ScaleX = 1.0f;
			layout->Icons[i].ScaleY = 1.0f;
			selected = true;
		} else {
			layout->Icons[i].Color = COLOR_REGULAR;
			layout->Icons[i].ScaleX = 0.5f;
			layout->Icons[i].ScaleY = 0.5f;
		}
		int distance = i - layout->Current;
		if (distance < 0)
			distance = -distance;
		layout->Icons[i].PosX = (RegularHSpacing * Max(distance - 1, 0) + CenterItemHSpacing * Min(distance, 1)) * (i >= layout->Current ? 1 : -1);
		layout->Icons[i].PosY = 0;
		layout->Icons[i].Depth = MaxIcons - distance;
		layout->Icons[i].Extra = false;
	}
	layout->Count = shown;
	layout->OptionCount = shown;
	layout->Icons[shown].Texture = StrokeTexture;
	layout->Icons[shown].Index = INDEX_CURSOR;
	if (!hideCursor && selected)
		layout->Icons[shown].Color = COLOR_CURSOR;
	else
		layout->Icons[shown].Color = COLOR_CURSOR_TRANSPARENT;
	layout->Icons[shown].ScaleX = 1.0f;
	layout->Icons[shown].ScaleY = 1.0f;
	layout->Icons[shown].PosX = 0;
	layout->Icons[shown].PosY = 0;
	layout->Icons[shown].Depth = -1;
	layout->Icons[shown].Extra = false;
	layout->Count++;
}

// 0x00464890
void mcUiIconMenu::ChangeSelection(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to)
{
	datRef<mcUiFlowControl::SelectionGroup> group = to->Groups[to->Depth];
	SetLayout(From, from, false);
	SetLayout(To, to, false);
	SetLayout(Current, to, false);

	// The first icon of the layout that is further to the left goes to the other end of the row in the other one, and so does the last.
	Layout *left, *right;
	if (direction == mcUiFlowControl::Previous) {
		right = From;
		left = To;
	} else {
		right = To;
		left = From;
	}
	int minX = left->Icons[0].PosX;
	int maxX = right->Icons[0].PosX;
	int first = 0;
	int last = 0;
	int i;
	for (i = 0; i < left->Count; i++) {
		if (left->Icons[i].PosX < minX && left->Icons[i].Index != INDEX_CURSOR) {
			minX = left->Icons[i].PosX;
			first = i;
		}
		if (right->Icons[i].PosX > maxX && right->Icons[i].Index != INDEX_CURSOR) {
			maxX = right->Icons[i].PosX;
			last = i;
		}
	}
	left->Icons[first].Extra = true;
	left->Icons[first].Depth = 0;
	right->Icons[right->Count] = left->Icons[first];
	right->Icons[right->Count].Color = COLOR_REGULAR_HIDDEN;
	right->Count++;
	if (right->Current == 0) {
		right->Icons[right->Count - 1].PosX = -CenterItemHSpacing;
		right->Icons[right->Count - 1].ScaleX = 0.5f;
		right->Icons[right->Count - 1].ScaleY = 0.5f;
	}
	right->Icons[last].Depth = 0;
	left->Icons[left->Count] = right->Icons[last];
	left->Icons[left->Count].Color = COLOR_REGULAR_HIDDEN;
	left->Count++;

	// The cursor stays, and another one appears where the new option is.
	for (i = 0; i < right->Count; i++) {
		if (right->Icons[i].Index == INDEX_CURSOR)
			right->Icons[i].Extra = true;
	}
	left->Icons[left->Count] = left->Icons[left->Current + 1];
	left->Icons[left->Count].Index = INDEX_CURSOR;
	left->Icons[left->Count].Texture = StrokeTexture;
	left->Icons[left->Count].Depth = -1;
	left->Icons[left->Count].Color = COLOR_CURSOR_TRANSPARENT;
	left->Icons[left->Count].Extra = true;
	left->Count++;
	if (right->Current > 0) {
		right->Icons[right->Count] = right->Icons[right->Current - 1];
	} else {
		right->Icons[right->Count] = right->Icons[right->Current];
		right->Icons[right->Count].ScaleX = 0.5f;
		right->Icons[right->Count].ScaleY = 0.5f;
		right->Icons[right->Count].PosX = -CenterItemHSpacing;
	}
	right->Icons[right->Count].Index = INDEX_CURSOR;
	right->Icons[right->Count].Texture = StrokeTexture;
	right->Icons[right->Count].Depth = -1;
	right->Icons[right->Count].Color = COLOR_CURSOR_TRANSPARENT;
	right->Count++;

	AnimStart = datTimeManager::GetElapsedTime();
	if (LastAnim == ANIM_CHANGE)
		AnimStart -= AnimOvertime;
	if (group->GetItem(to->Selected[to->Depth]).Option->Disabled == true) {
		LockedSound->Stop();
		LockedSound->Play();
	}
	Anim = ANIM_CHANGE;
	ChangeLength = GetChangeLength(to);
}

// 0x00464C10
void mcUiIconMenu::ChangeGroup(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to)
{
	SetLayout(From, from, false);
	SetLayout(To, from, false);
	SetLayout(Corner, to, false);
	SetLayout(Current, to, false);

	// All icons go to the middle, behind a black one, and the new ones come out from there.
	int cover = Current->Count;
	Current->Icons[cover].Index = INDEX_COVER;
	Current->Icons[cover].Texture = CoverTexture;
	Current->Icons[cover].Color = COLOR_CURSOR;
	Current->Icons[cover].Depth = 1000;
	Current->Icons[cover].PosX = 0;
	Current->Icons[cover].PosY = 0;
	Current->Icons[cover].ScaleX = 1.0f;
	Current->Icons[cover].ScaleY = 1.0f;
	Current->Icons[cover].Extra = false;
	To->Icons[To->Count] = Current->Icons[cover];
	Corner->Icons[Corner->Count] = Current->Icons[cover];
	From->Icons[From->Count] = Current->Icons[cover];
	Current->Count++;
	To->Count++;
	Corner->Count++;
	From->Count++;
	Current->Icons[Current->Count - 1].Color = COLOR_CURSOR_HIDDEN;
	From->Icons[From->Count - 1].Color = COLOR_CURSOR_HIDDEN;
	int i;
	for (i = 0; i < To->Count; i++) {
		To->Icons[i].PosX = 0;
		To->Icons[i].PosY = 0;
	}
	for (i = 0; i < Corner->Count; i++) {
		Corner->Icons[i].PosX = 0;
		Corner->Icons[i].PosY = 0;
	}
	AnimStart = datTimeManager::GetElapsedTime();
	Anim = ANIM_NEW_GROUP;
}

// 0x00464DD0
void mcUiIconMenu::Enter(const mcUiFlowControl::Path *path)
{
	SetLayout(From, path, true);
	SetLayout(To, path, true);
	SetLayout(Current, path, false);

	// The icons come from the side as one, a copy of the selected one, and spread out.
	int cover = Current->Count;
	Current->Icons[cover].Index = INDEX_COVER;
	Current->Icons[cover].Texture = Current->Icons[Current->Current].Texture;
	Current->Icons[cover].Color = COLOR_CURSOR;
	Current->Icons[cover].Depth = 1000;
	Current->Icons[cover].PosX = 0;
	Current->Icons[cover].PosY = 0;
	Current->Icons[cover].ScaleX = 1.0f;
	Current->Icons[cover].ScaleY = 1.0f;
	Current->Icons[cover].Extra = false;
	To->Icons[To->Count] = Current->Icons[cover];
	From->Icons[From->Count] = Current->Icons[cover];
	Current->Count++;
	To->Count++;
	From->Count++;
	Current->Icons[Current->Count - 1].Color = COLOR_CURSOR_HIDDEN;
	int i;
	for (i = 0; i < To->Count; i++) {
		To->Icons[i].PosX = 0;
		To->Icons[i].PosY = 0;
	}
	for (i = 0; i < From->Count; i++) {
		From->Icons[i].PosX = SlideInOffScreenPos - X;
		From->Icons[i].PosY = 0;
	}
	FlyInSoundPlayed = false;
	AnimStart = datTimeManager::GetElapsedTime();
	Anim = ANIM_ENTER;
}

// 0x00464F60
void mcUiIconMenu::Exit(const mcUiFlowControl::Path *path)
{
	SetLayout(From, path, true);
	SetLayout(To, path, true);
	SetLayout(Corner, path, true);
	SetLayout(Current, path, false);
	int cover = Current->Count;
	Current->Icons[cover].Index = INDEX_COVER;
	Current->Icons[cover].Texture = Current->Icons[Current->Current].Texture;
	Current->Icons[cover].Color = COLOR_CURSOR;
	Current->Icons[cover].Depth = 1000;
	Current->Icons[cover].PosX = 0;
	Current->Icons[cover].PosY = 0;
	Current->Icons[cover].ScaleX = 1.0f;
	Current->Icons[cover].ScaleY = 1.0f;
	Current->Icons[cover].Extra = false;
	To->Icons[To->Count] = Current->Icons[cover];
	Corner->Icons[To->Count] = Current->Icons[cover];
	From->Icons[From->Count] = Current->Icons[cover];
	Current->Count++;
	To->Count++;
	Corner->Count++;
	From->Count++;
	From->Icons[Current->Count - 1].Color = COLOR_CURSOR_HIDDEN;
	int i;
	for (i = 0; i < To->Count; i++) {
		To->Icons[i].PosX = SlideOutCorner1PosX - X;
		To->Icons[i].PosY = 0;
	}
	for (i = 0; i < Corner->Count; i++) {
		Corner->Icons[i].PosX = SlideOutCorner2PosX - X;
		Corner->Icons[i].PosY = SlideOutCorner2PosYOffset;
		Corner->Icons[i].ScaleX = 0.5f;
		Corner->Icons[i].ScaleY = 0.5f;
	}
	for (i = 0; i < Current->Count; i++) {
		Current->Icons[i].PosX = SlideOutEndPosX - X;
		Current->Icons[i].PosY = SlideOutCorner2PosYOffset;
		Current->Icons[i].ScaleX = 0.5f;
		Current->Icons[i].ScaleY = 0.5f;
	}
	OffScreenSoundPlayed = false;
	AnimStart = datTimeManager::GetElapsedTime();
	Anim = ANIM_EXIT;
}

// 0x004651A0
void mcUiIconMenu::UpdateLayout()
{
	if (Anim == ANIM_NONE)
		SetLayout(Current, FlowControl->CurrentPath, false);
}

// 0x004651C0
void mcUiIconMenu::Init()
{
#line 82
	LockedSound = NEW sndControl("ui:locked");
	FlyInSound = NEW sndControl("ui:flyin");
	OffScreenSound = NEW sndControl("ui:off_screen");
	LockedSound->SetGroup(AUDIOMGR->PauseGroup);
	FlyInSound->SetGroup(AUDIOMGR->PauseGroup);
	OffScreenSound->SetGroup(AUDIOMGR->PauseGroup);
	SetLayout(Current, FlowControl->CurrentPath, false);
}

// 0x004652A0
void mcUiIconMenu::Show()
{
	if (Anim == ANIM_NONE)
		Enter(FlowControl->CurrentPath);
}

// 0x004652C0
void mcUiIconMenu::Hide()
{
	if (Anim == ANIM_NONE)
		Exit(FlowControl->CurrentPath);
}

// 0x004652E0
void mcUiIconMenu::Move(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to)
{
	switch (direction) {
	case mcUiFlowControl::Previous:
	case mcUiFlowControl::Next:
		ChangeSelection(direction, from, to);
		break;
	case mcUiFlowControl::Back:
	case mcUiFlowControl::Forward:
		ChangeGroup(direction, from, to);
		break;
	}
}

// 0x00465510
void mcUiIconMenu::DrawLayout(const Layout *layout, float alpha, bool drawCursor)
{
	const Icon *icons[MaxIcons];
	int i;
	for (i = 0; i < layout->Count; i++)
		icons[i] = &layout->Icons[i];
	std::sort(icons, icons + layout->Count, IsBehind);
	for (i = 0; i < layout->Count; i++) {
		if (drawCursor == true || icons[i]->Index != INDEX_CURSOR) {
			Vector4 color;
			color = icons[i]->Rgba;
			if (icons[i]->Highlighted) {
				color.x = Clamp(color.x * 2.0f, 0.0f, 1.0f);
				color.y = Clamp(color.y * 2.0f, 0.0f, 1.0f);
				color.z = Clamp(color.z * 2.0f, 0.0f, 1.0f);
			}
			color.w *= alpha;
			DrawIcon(icons[i]->Texture, icons[i]->PosX + X, icons[i]->PosY + Y, color, icons[i]->ScaleX, icons[i]->ScaleY);
		}
	}
}

// 0x004656C0
void mcUiIconMenu::Draw()
{
	if (IsActive()) {
		float time = datTimeManager::GetElapsedTime();
		switch (Anim) {
		case ANIM_CHANGE:
			if (AnimStart + ChangeLength > time) {
				float t = (time - AnimStart) / ChangeLength;
				Blend(From, To, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else {
				LastAnim = ANIM_CHANGE;
				Anim = ANIM_NONE;
			}
			break;
		case ANIM_NEW_GROUP: {
			float half = UpDownAnimLength * 0.5f;
			if (half + AnimStart > time) {
				float t = EaseInOut((time - AnimStart) / half);
				Blend(From, To, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else if (AnimStart + UpDownAnimLength > time) {
				float t = EaseInOut(Max(0.0f, (time - AnimStart - half) / half));
				Blend(Corner, Current, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else {
				LastAnim = ANIM_NEW_GROUP;
				Anim = ANIM_NONE;
			}
			break;
		}
		case ANIM_ENTER:
			if (!(AnimStart + SlideInInitialPauseLength > time)) {
				float slideLength = SlideInSlidePartLength + SlideInInitialPauseLength;
				float slideEnd = slideLength + AnimStart;
				if (slideEnd > time) {
					if (!FlyInSoundPlayed) {
						FlyInSound->Stop();
						FlyInSound->Play();
						FlyInSoundPlayed = true;
					}
					float t = EaseOut((time - (AnimStart + SlideInInitialPauseLength)) / SlideInSlidePartLength);
					Blend(From, To, Blended, t);
					DrawLayout(Blended, 1.0f, true);
				} else if (SlideInAnimLength + AnimStart > time) {
					Blend(To, Current, Blended, (time - slideEnd) / (SlideInAnimLength - slideLength));
					DrawLayout(Blended, 1.0f, true);
				} else {
					LastAnim = ANIM_ENTER;
					Anim = ANIM_NONE;
				}
			}
			break;
		case ANIM_EXIT: {
			float shrinkEnd = SlideOutShrinkPartLength + AnimStart;
			if (shrinkEnd > time) {
				if (!OffScreenSoundPlayed) {
					OffScreenSound->Stop();
					OffScreenSound->Play();
					OffScreenSoundPlayed = true;
				}
				float t = EaseIn((time - AnimStart) / SlideOutShrinkPartLength);
				Blend(From, To, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else {
				float cornerLength = SlideOutToSecondCornerPartLength + SlideOutShrinkPartLength;
				float cornerEnd = cornerLength + AnimStart;
				if (cornerEnd > time) {
					Blend(To, Corner, Blended, (time - shrinkEnd) / SlideOutToSecondCornerPartLength);
					DrawLayout(Blended, 1.0f, true);
				} else if (SlideOutAnimLength + AnimStart > time) {
					Blend(Corner, Current, Blended, (time - cornerEnd) / (SlideOutAnimLength - cornerLength));
					DrawLayout(Blended, 1.0f, true);
				} else {
					LastAnim = ANIM_EXIT;
					Anim = ANIM_NONE;
				}
			}
			break;
		}
		case ANIM_NONE:
			LastAnim = ANIM_NONE;
			break;
		}
		if (Anim == ANIM_NONE) {
			UpdateColors(Current);
			DrawLayout(Current, 1.0f, true);
		}
		AnimOvertime = 0.0f;
	}
}

