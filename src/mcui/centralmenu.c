// The file name is in the exe, next to the allocations. Slide (0x00451440), Blend for a line (0x00452C70), DrawLayout (0x004540F0) and
// DrawTrail for a layout (0x00454460) are in docs/wip/centralmenu.c.
#include "mcui/centralmenu.h"
#include "mcui/mouse.h"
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
#include "input/mouse.h"
#include "snd_control/control.h"
#include "text/drawbuffer.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <math.h>
#include <algorithm>



// 0x004503F0
void mcUiCentralMenu::AfterLoad()
{
	uiGroup::AfterLoad();
	UpdateLayout();
}

// 0x00450410
void mcUiCentralMenu::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	uiGroup::HandleEvent(sender, event, data);
}

// 0x00450420
void mcUiCentralMenu::SetTextColors(const Vector4 &text, const Vector4 &shadow)
{
	Colors[COLOR_REST_OF_TEXT] = text;
	Colors[COLOR_SHADOW] = shadow;
}

// 0x00450470
void mcUiCentralMenu::SetCursorColors(const Vector4 &cursor, const Vector4 &nextToCursor, const Vector4 &secondNextToCursor)
{
	Colors[COLOR_CURSOR] = cursor;
	Colors[COLOR_NEXT_TO_CURSOR] = nextToCursor;
	Colors[COLOR_SECOND_NEXT_TO_CURSOR] = secondNextToCursor;
}

// 0x004504E0
void mcUiCentralMenu::SetArrowColors(const Vector4 &arrow, const Vector4 &highlighted)
{
	Colors[COLOR_ARROW] = arrow;
	Colors[COLOR_HIGHLIGHTED_ARROW] = highlighted;
}

// 0x00450530
bool mcUiCentralMenu::IsSliding()
{
	return Anim == ANIM_ENTER_FROM_RIGHT || Anim == ANIM_ENTER_FROM_LEFT || Anim == ANIM_EXIT_TO_LEFT || Anim == ANIM_EXIT_TO_RIGHT;
}

// 0x00450560
bool mcUiCentralMenu::IsIdle()
{
	float length = 0.0f;
	switch (Anim) {
	case ANIM_CURSOR:
		if (UsesAnimLengthExt)
			length = CursorUpDownAnimLengthExt;
		else
			length = CursorUpDownAnimLength;
		break;
	case ANIM_CHANGE:
	case ANIM_CHANGE_OUT:
	case ANIM_CHANGE_IN:
		length = CursorLeftRightAnimLength;
		break;
	case ANIM_ENTER_FROM_RIGHT:
		length = InitialLeftSlideAnimLength;
		break;
	case ANIM_ENTER_FROM_LEFT:
		length = InitialRightSlideAnimLength;
		break;
	case ANIM_EXIT_TO_LEFT:
		length = ExitLeftSlideAnimLength;
		break;
	case ANIM_EXIT_TO_RIGHT:
		length = ExitRightSlideAnimLength;
		break;
	}
	if (Anim != ANIM_NONE && length + AnimStart <= datTimeManager::GetElapsedTime()) {
		if (Anim == ANIM_CURSOR) {
			if (Current->Current > Last->Current)
				CursorMovedDown = true;
			else
				CursorMovedUp = true;
		}
		Anim = ANIM_NONE;
	}
	if (Anim == ANIM_NONE)
		return true;
	return false;
}

// 0x00450670
void mcUiCentralMenu::MoveOut(Layout *layout, int side, int first)
{
	float x = side == 0 ? LeftSlideOffScreenPos : RightSlideOffScreenPos;
	if (first == 0)
		layout->Up.Position.X += x - PosX;
	layout->Down.Position.X += x - PosX;
	layout->Left.Position.X += x - PosX;
	layout->Right.Position.X += x - PosX;
	for (int i = first; i < layout->Count; i++) {
		layout->Lines[i].Position.X = x - PosX;
		layout->Lines[i].ShadowX = x - PosX + ShadowXOffset;
	}
}

// 0x00450720
void mcUiCentralMenu::MakeShadow(int count, const BlurFrame *frame, BlurFrame *shadow, const Vector4 &color, float x, float y, int current)
{
	for (int i = 0; i < count; i++) {
		shadow->Lines[i].Position.X = frame->Lines[i].Position.X + x;
		if (i < current)
			shadow->Lines[i].Position.Y = frame->Lines[i].Position.Y + y;
		else
			shadow->Lines[i].Position.Y = frame->Lines[i].Position.Y - y;
		shadow->Lines[i].Rgba = color;
		if (i == current)
			shadow->Lines[i].Rgba.w = 0.0f;
	}
	shadow->Up = frame->Up;
	shadow->Down = frame->Down;
	shadow->Left = frame->Left;
	shadow->Right = frame->Right;
	shadow->Up.Rgba.w = shadow->Right.Rgba.w = shadow->Left.Rgba.w = shadow->Down.Rgba.w = 0.0f;
}

// 0x004507D0
void mcUiCentralMenu::UpdateColors(Arrow *arrow)
{
	Unrounded pulse = sin(datTimeManager::GetElapsedTime() * arrow->PulseSpeed);
	arrow->Rgba = Colors[arrow->Color];
	arrow->Rgba.w *= Mul(fabs(pulse), 1.0f - MinOriginalArrowPulseColor) + MinOriginalArrowPulseColor;
	if (arrow->Highlighted) {
		arrow->Rgba.x = Clamp(arrow->Rgba.x * 2.0f, 0.0f, 1.0f);
		arrow->Rgba.y = Clamp(arrow->Rgba.y * 2.0f, 0.0f, 1.0f);
		arrow->Rgba.z = Clamp(arrow->Rgba.z * 2.0f, 0.0f, 1.0f);
		arrow->Rgba.w = 1.0f;
	}
}

// 0x00450900
void mcUiCentralMenu::UpdateColors(Layout *layout)
{
	UpdateColors(&layout->Up);
	UpdateColors(&layout->Down);
	UpdateColors(&layout->Left);
	UpdateColors(&layout->Right);
	for (int i = 0; i < layout->Count; i++) {
		layout->Lines[i].Rgba = Colors[layout->Lines[i].Color];
		if (layout->Lines[i].Highlighted) {
			layout->Lines[i].Rgba.x = Clamp(layout->Lines[i].Rgba.x * 2.0f, 0.0f, 1.0f);
			layout->Lines[i].Rgba.y = Clamp(layout->Lines[i].Rgba.y * 2.0f, 0.0f, 1.0f);
			layout->Lines[i].Rgba.z = Clamp(layout->Lines[i].Rgba.z * 2.0f, 0.0f, 1.0f);
		}
		layout->Lines[i].ShadowRgba = Colors[layout->Lines[i].ShadowColor];
	}
}

// 0x00450A60
void mcUiCentralMenu::Blend(const Arrow &from, const Arrow &to, Arrow &result, float t)
{
	float time = datTimeManager::GetElapsedTime();
	result.Position.X = Lerp(t, from.Position.X, to.Position.X);
	result.Position.Y = Lerp(t, from.Position.Y, to.Position.Y);
	float fromPulse = Mul(fabs(sin(time * from.PulseSpeed)), 1.0f - MinOriginalArrowPulseColor) + MinOriginalArrowPulseColor;
	float toPulse = Mul(fabs(sin(time * to.PulseSpeed)), 1.0f - MinOriginalArrowPulseColor) + MinOriginalArrowPulseColor;
	result.Rgba.Lerp(t, Colors[from.Color], Colors[to.Color]);
	result.Rgba.w *= Lerp(t, fromPulse, toPulse);
	result.Color = to.Color;
	result.PulseSpeed = to.PulseSpeed;
}

// 0x00450B70
void mcUiCentralMenu::Blend(const Layout *from, const Layout *to, BlurFrame *result, float t, int line, float alpha)
{
	result->Lines[line].Rgba.Lerp(t, Colors[from->Lines[line].Color], Colors[to->Lines[line].Color]);
	result->Lines[line].Position.X = Lerp(t, from->Lines[line].Position.X, to->Lines[line].Position.X);
	result->Lines[line].Position.Y = Lerp(t, from->Lines[line].Position.Y, to->Lines[line].Position.Y);
	result->Lines[line].Rgba.w *= alpha;
}

// 0x00450C30
void mcUiCentralMenu::Blend(const Arrow &from, const Arrow &to, BlurItem &result, float t, float alpha)
{
	float time = datTimeManager::GetElapsedTime();
	result.Position.X = Lerp(t, from.Position.X, to.Position.X);
	result.Position.Y = Lerp(t, from.Position.Y, to.Position.Y);
	float fromPulse = Mul(fabs(sin(time * from.PulseSpeed)), 1.0f - MinOriginalArrowPulseColor) + MinOriginalArrowPulseColor;
	float toPulse = Mul(fabs(sin(time * to.PulseSpeed)), 1.0f - MinOriginalArrowPulseColor) + MinOriginalArrowPulseColor;
	result.Rgba.Lerp(t, Colors[from.Color], Colors[to.Color]);
	result.Rgba.w *= Lerp(t, fromPulse, toPulse) * alpha;
}

// 0x00450D40
void mcUiCentralMenu::DrawArrow(gfxTexture *texture, float x, float y, const Vector4 &color, float scale)
{
	if (texture) {
		gfxRenderState::SetTexture(texture);
		int width = texture->Width;
		int height = texture->Height;
		gfxDrawRect((int)x, (int)y, (int)(x + width * scale), (int)(y + height * scale), 0, height, width, 0, PackColor(color), 1, 0, 0.0f);
	}
}

// 0x00450DD0
void mcUiCentralMenu::DrawText(const wchar_t *text, txtFontTex *font, float x, float y, const Vector4 &color, float scaleX, float scaleY)
{
	txtFormat format;
	format.Color = PackColor(color);
	font->Draw(x, y, text, scaleX, scaleY, &format, false, 0);
}

// 0x00450E20
void mcUiCentralMenu::DrawTrail(int count, const BlurFrame *frames, int line, const wchar_t *text, txtFontTex *font, float scaleX, float scaleY)
{
	txtDrawBuffer buffer;
	font->Draw(0.0f, 0.0f, text, scaleX, scaleY, 0, false, &buffer);
	for (int i = count - 1; i >= 0; i--)
		buffer.Draw(frames[i].Lines[line].Position.X + PosX, frames[i].Lines[line].Position.Y + PosY, PackColor(frames[i].Lines[line].Rgba));
}

// 0x00450F10
int mcUiCentralMenu::GetWheel(int &direction)
{
	int steps = 0;
	if (ioMouse::GetWheel()) {
		steps = 1;
		direction = ioMouse::GetWheel() > 0 ? 0 : 1;
	}
	return steps;
}

// 0x00450F40
bool mcUiCentralMenu::HighlightArrow(const ArrowTexture &texture, Arrow &arrow, int x, int y)
{
	float width = texture.Texture->Width;
	int left = (int)(width * texture.TexSegmentX + PosX + arrow.Position.X);
	float height = texture.Texture->Height;
	int top = (int)(height * texture.TexSegmentY + PosY + arrow.Position.Y);
	bool hit = left < x && left + (int)(width * texture.TexSegmentWidth) > x && top < y && top + (int)(height * texture.TexSegmentHeight) > y;
	arrow.Highlighted = hit;
	return hit;
}

// 0x00450FF0
void mcUiCentralMenu::MeasureText(int &width, int &height, const wchar_t *text, txtFontTex *font, float scaleX, float scaleY)
{
	txtFormat format;
	font->Draw(0.0f, 0.0f, text, scaleX, scaleY, &format, true, 0);
	width = format.Width;
	height = format.Height;
}

// 0x00451080
mcUiCentralMenu::Point::Point()
{
	X = 0.0f;
	Y = 0.0f;
}

// 0x00451040
bool mcUiCentralMenu::IsCloser(const Line *a, const Line *b)
{
	return a->Distance < b->Distance;
}

// 0x00451060
bool mcUiCentralMenu::IsLineCloser(const SortedLine &a, const SortedLine &b)
{
	return a.Item->Distance < b.Item->Distance;
}

// At 0x00451090 in the exe, the same bytes. It has no tag: match.py finds three constructors in the object, the other two are inline.
mcUiCentralMenu::SortedLine::SortedLine(const SortedLine &line)
{
	Index = line.Index;
	Item = line.Item;
}

// 0x004510B0
mcUiCentralMenu::ArrowTexture::ArrowTexture()
{
	Texture = 0;
	XOffset = 0.0f;
	YOffset = 0.0f;
	TexSegmentX = 0.0f;
	TexSegmentY = 0.0f;
	TexSegmentWidth = 1.0f;
	TexSegmentHeight = 1.0f;
}

// 0x004510D0
void mcUiCentralMenu::ArrowTexture::FileIO(datParser &parser, const char *prefix, const char *name)
{
	char valueName[160];
	formatf(valueName, sizeof(valueName), "%s%sXOffset", prefix, name);
	parser.AddValue(valueName, &XOffset);
	formatf(valueName, sizeof(valueName), "%s%sYOffset", prefix, name);
	parser.AddValue(valueName, &YOffset);
	formatf(valueName, sizeof(valueName), "%s%sTexSegmentX", prefix, name);
	parser.AddValue(valueName, &TexSegmentX);
	formatf(valueName, sizeof(valueName), "%s%sTexSegmentY", prefix, name);
	parser.AddValue(valueName, &TexSegmentY);
	formatf(valueName, sizeof(valueName), "%s%sTexSegmentWidth", prefix, name);
	parser.AddValue(valueName, &TexSegmentWidth);
	formatf(valueName, sizeof(valueName), "%s%sTexSegmentHeight", prefix, name);
	parser.AddValue(valueName, &TexSegmentHeight);
}

// 0x00451350
void mcUiCentralMenu::Update()
{
	uiGroup::Update();
	CursorMovedUp = false;
	CursorMovedDown = false;
	if (!IsIdle() && Anim == ANIM_CURSOR && AnimStart != datTimeManager::GetElapsedTime()) {
		int direction;
		bool down = Current->Current > Last->Current;
		if (GetWheel(direction)) {
			if (direction == 1 && down)
				WheelSteps = 1;
			else if (direction == 0 && !down)
				WheelSteps = -1;
		}
	}
}

static const char *StyleNames[] = { "Largest", "Large", "Medium", "Small" };


// 0x00451440
void mcUiCentralMenu::Slide(const Layout *from, const Layout *to, BlurFrame *result, float start, float length, float time, float delay,
	int first, float alpha)
{
	float t = EaseInOut(Min(1.0f, Max(0.0f, (time - start) / length)));
	Blend(from->Up, to->Up, result->Up, t, alpha);
	int i;
	for (i = 0; i < first; i++) {
		Blend(from, to, result, t, i, alpha);
		if (from->Current == i) {
			Blend(from->Left, to->Left, result->Left, t, alpha);
			Blend(from->Right, to->Right, result->Right, t, alpha);
		}
	}
	int j;
	for (j = 0; j < from->Count - first; j++) {
		float lineDelay = j * delay;
		float lineLength = length - lineDelay;
		if (lineLength > 0.0f) {
			t = EaseInOut(Min(Max(0.0f, (time - (lineDelay + start)) / lineLength), 1.0f));
		} else {
			t = 1.0f;
			Warningf("Slide anim: the sum of line delay is larger than the over all duration of the animation.");
		}
		i = j + first;
		Blend(from, to, result, t, i, alpha);
		if (from->Current == i) {
			Blend(from->Left, to->Left, result->Left, t, alpha);
			Blend(from->Right, to->Right, result->Right, t, alpha);
		}
	}
	float lineDelay = j * delay;
	float lineLength = length - lineDelay;
	if (lineLength > 0.0f) {
		t = EaseInOut(Min(1.0f, Max(0.0f, (time - (lineDelay + start)) / lineLength)));
	} else {
		t = 1.0f;
		Warningf("Slide anim: the sum of line delay is larger than the over all duration of the animation.");
	}
	Blend(from->Down, to->Down, result->Down, t, alpha);
}

// 0x004517E0
void mcUiCentralMenu::FileIO(datParser &parser)
{
	uiGroup::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[160];
	formatf(name, sizeof(name), "%sPosX", prefix);
	parser.AddValue(name, &PosX);
	formatf(name, sizeof(name), "%sPosY", prefix);
	parser.AddValue(name, &PosY);
	formatf(name, sizeof(name), "%sIndentation", prefix);
	parser.AddValue(name, &Indentation);
	formatf(name, sizeof(name), "%sCursorUpDownAnimLength", prefix);
	parser.AddValue(name, &CursorUpDownAnimLength);
	formatf(name, sizeof(name), "%sCursorUpDownAnimLengthExt", prefix);
	parser.AddValue(name, &CursorUpDownAnimLengthExt);
	formatf(name, sizeof(name), "%sCursorColor", prefix);
	parser.AddValue(name, &Colors[COLOR_CURSOR]);
	formatf(name, sizeof(name), "%sNextToCursorColor", prefix);
	parser.AddValue(name, &Colors[COLOR_NEXT_TO_CURSOR]);
	formatf(name, sizeof(name), "%sSecondNextToCursorColor", prefix);
	parser.AddValue(name, &Colors[COLOR_SECOND_NEXT_TO_CURSOR]);
	formatf(name, sizeof(name), "%sRestOfTextColor", prefix);
	parser.AddValue(name, &Colors[COLOR_REST_OF_TEXT]);
	formatf(name, sizeof(name), "%sShadowColor", prefix);
	parser.AddValue(name, &Colors[COLOR_SHADOW]);
	formatf(name, sizeof(name), "%sArrowColor", prefix);
	parser.AddValue(name, &Colors[COLOR_ARROW]);
	formatf(name, sizeof(name), "%sHighlightedArrowColor", prefix);
	parser.AddValue(name, &Colors[COLOR_HIGHLIGHTED_ARROW]);
	formatf(name, sizeof(name), "%sCursorLeftRightAnimLength", prefix);
	parser.AddValue(name, &CursorLeftRightAnimLength);
	formatf(name, sizeof(name), "%sLeftSlideOffScreenPos", prefix);
	parser.AddValue(name, &LeftSlideOffScreenPos);
	formatf(name, sizeof(name), "%sRightSlideOffScreenPos", prefix);
	parser.AddValue(name, &RightSlideOffScreenPos);
	formatf(name, sizeof(name), "%sMotionBlurIterations", prefix);
	parser.AddValue(name, &MotionBlurIterations);
	formatf(name, sizeof(name), "%sMotionBlurTimeOffset", prefix);
	parser.AddValue(name, &MotionBlurTimeOffset);
	formatf(name, sizeof(name), "%sMotionBlurFadeOff", prefix);
	parser.AddValue(name, &MotionBlurFadeOff);
	formatf(name, sizeof(name), "%sPerLineDelayForSLideEffect", prefix);
	parser.AddValue(name, &PerLineDelayForSlideEffect);
	formatf(name, sizeof(name), "%sInitialLeftSlideAnimLength", prefix);
	parser.AddValue(name, &InitialLeftSlideAnimLength);
	formatf(name, sizeof(name), "%sInitialRightSlideAnimLength", prefix);
	parser.AddValue(name, &InitialRightSlideAnimLength);
	formatf(name, sizeof(name), "%sInitalSlideMotionBlurIterations", prefix);
	parser.AddValue(name, &InitalSlideMotionBlurIterations);
	formatf(name, sizeof(name), "%sInitalSlideMotionBlurTimeOffset", prefix);
	parser.AddValue(name, &InitalSlideMotionBlurTimeOffset);
	formatf(name, sizeof(name), "%sInitalSlideMotionBlurFadeOff", prefix);
	parser.AddValue(name, &InitalSlideMotionBlurFadeOff);
	formatf(name, sizeof(name), "%sInitalSlidePerLineDelayLeft", prefix);
	parser.AddValue(name, &InitalSlidePerLineDelayLeft);
	formatf(name, sizeof(name), "%sInitalSlidePerLineDelayRight", prefix);
	parser.AddValue(name, &InitalSlidePerLineDelayRight);
	formatf(name, sizeof(name), "%sInitalSlideFromLeft", prefix);
	parser.AddValue(name, &InitalSlideFromLeft);
	formatf(name, sizeof(name), "%sExitLeftSlideAnimLength", prefix);
	parser.AddValue(name, &ExitLeftSlideAnimLength);
	formatf(name, sizeof(name), "%sExitRightSlideAnimLength", prefix);
	parser.AddValue(name, &ExitRightSlideAnimLength);
	formatf(name, sizeof(name), "%sExitSlideMotionBlurIterations", prefix);
	parser.AddValue(name, &ExitSlideMotionBlurIterations);
	formatf(name, sizeof(name), "%sExitSlideMotionBlurTimeOffset", prefix);
	parser.AddValue(name, &ExitSlideMotionBlurTimeOffset);
	formatf(name, sizeof(name), "%sExitSlideMotionBlurFadeOff", prefix);
	parser.AddValue(name, &ExitSlideMotionBlurFadeOff);
	formatf(name, sizeof(name), "%sExitSlidePerLineDelayLeft", prefix);
	parser.AddValue(name, &ExitSlidePerLineDelayLeft);
	formatf(name, sizeof(name), "%sExitSlidePerLineDelayRight", prefix);
	parser.AddValue(name, &ExitSlidePerLineDelayRight);
	formatf(name, sizeof(name), "%sExitSlideToLeft", prefix);
	parser.AddValue(name, &ExitSlideToLeft);
	formatf(name, sizeof(name), "%sHorizontalFontScaling", prefix);
	parser.AddValue(name, &HorizontalFontScaling);
	for (int i = 0; i < StyleCount; i++) {
		formatf(name, sizeof(name), "%sFontScaling.%s", prefix, StyleNames[i]);
		parser.AddValue(name, &FontScaling[i]);
		formatf(name, sizeof(name), "%sVSpacing.%s", prefix, StyleNames[i]);
		parser.AddValue(name, &VSpacing[i]);
		formatf(name, sizeof(name), "%sVTopSpacing.%s", prefix, StyleNames[i]);
		parser.AddValue(name, &VTopSpacing[i]);
	}
	ArrowUp.FileIO(parser, prefix, "ArrowUp");
	ArrowDown.FileIO(parser, prefix, "ArrowDown");
	ArrowLeft.FileIO(parser, prefix, "ArrowLeft");
	ArrowRight.FileIO(parser, prefix, "ArrowRight");
	formatf(name, sizeof(name), "%sRegularArrowPulseSpeed", prefix);
	parser.AddValue(name, &RegularArrowPulseSpeed);
	formatf(name, sizeof(name), "%sFastArrowPulseSpeed", prefix);
	parser.AddValue(name, &FastArrowPulseSpeed);
	formatf(name, sizeof(name), "%sMinOriginalArrowPulseColor", prefix);
	parser.AddValue(name, &MinOriginalArrowPulseColor);
	formatf(name, sizeof(name), "%sShadowXOffset", prefix);
	parser.AddValue(name, &ShadowXOffset);
	formatf(name, sizeof(name), "%sShadowYOffset", prefix);
	parser.AddValue(name, &ShadowYOffset);
}

// 0x004521C0
mcUiCentralMenu::Line::Line() : Color(COLOR_REST_OF_TEXT), ShadowColor(COLOR_SHADOW), Distance(0), Height(0.0f), ShadowX(0.0f),
	ShadowY(0.0f), ScaleX(1.0f), ScaleY(1.0f), Highlighted(false)
{
}

// 0x004523B0
void mcUiCentralMenu::SetFlowControl(const datRef<mcUiFlowControl> &flowControl)
{
	FlowControl = flowControl;
}

// 0x004523F0
void mcUiCentralMenu::SetLayout(Layout *layout, const mcUiFlowControl::Path *path)
{
	datRef<mcUiFlowControl::SelectionGroup> group;		// not used
	int indentation = 0;
	int current = path->Depth;
	group = FlowControl->FirstGroup;
	int i;
	for (i = 0; i < path->Count; i++)
		layout->Lines[i].Group = path->Groups[i];
	layout->Count = path->Count;
	layout->Current = current;

	// Three lines further away than the first one come before it, less the space that they take when they are not near the cursor.
	float y = (VSpacing[3] * 3.0f + VTopSpacing[3]) * -1.0f;
	int distance = current + 3;
	y += GetHeight(distance);
	y += GetHeight(distance - 1);
	y += GetHeight(distance - 2);

	for (i = 0; i < layout->Count; i++) {
		if (i > 0) {
			if (layout->Lines[i].Group->Level > layout->Lines[i - 1].Group->Level) {
				indentation++;
			} else {
				for (int j = i - 1; j >= 0 && layout->Lines[i].Group->Level < layout->Lines[j].Group->Level; j--)
					indentation--;
			}
		}
		int offset = current - i;
		distance = offset < 0 ? -offset : offset;
		int style = GetStyle(distance);
		int color;
		switch (style) {
		case 0:
			color = COLOR_CURSOR;
			break;
		case 1:
			color = COLOR_NEXT_TO_CURSOR;
			break;
		case 2:
			color = COLOR_SECOND_NEXT_TO_CURSOR;
			break;
		default:
			color = COLOR_REST_OF_TEXT;
			break;
		}
		float topSpacing = VTopSpacing[style];
		float spacing = VSpacing[style];
		float height = spacing + topSpacing;
		layout->Lines[i].Selected = path->Selected[i];
		layout->Lines[i].Distance = distance;
		layout->Lines[i].Height = height;
		layout->Lines[i].Position.X = indentation * Indentation;
		layout->Lines[i].Color = color;
		float lineY = y + topSpacing;
		layout->Lines[i].Position.Y = lineY;
		float scale = FontScaling[style];
		layout->Lines[i].ScaleX = scale * HorizontalFontScaling;
		layout->Lines[i].ScaleY = FontScaling[style];
		layout->Lines[i].ShadowX = ShadowXOffset + layout->Lines[i].Position.X;
		if (i < layout->Current)
			lineY += ShadowYOffset;
		else if (i > layout->Current)
			lineY -= ShadowYOffset;
		layout->Lines[i].ShadowY = lineY;
		y += height;
		layout->Lines[i].ShadowColor = distance ? COLOR_SHADOW : COLOR_NONE;
	}

	int width, height;
	MeasureText(width, height, layout->Lines[0].Group->GetItem(path->Selected[0]).Option->GetText(), Font, layout->Lines[0].ScaleX,
		layout->Lines[0].ScaleY);
	layout->Up.Position.X = width * 0.5f + ArrowUp.XOffset + layout->Lines[0].Position.X;
	layout->Up.Position.Y = layout->Lines[0].Position.Y - ArrowUp.YOffset;
	layout->Up.PulseSpeed = RegularArrowPulseSpeed;
	layout->Up.Highlighted = false;
	layout->Up.Color = COLOR_ARROW;

	MeasureText(width, height, layout->Lines[layout->Count - 1].Group->GetItem(path->Selected[layout->Count - 1]).Option->GetText(), Font,
		layout->Lines[layout->Count - 1].ScaleX, layout->Lines[layout->Count - 1].ScaleY);
	layout->Down.Position.X = width * 0.5f + layout->Lines[layout->Count - 1].Position.X + ArrowDown.XOffset;
	layout->Down.Position.Y = layout->Lines[layout->Count - 1].Height + layout->Lines[layout->Count - 1].Position.Y + ArrowDown.YOffset;
	layout->Down.PulseSpeed = RegularArrowPulseSpeed;
	layout->Down.Highlighted = false;
	layout->Down.Color = COLOR_ARROW;

	layout->Left.Position.X = ArrowLeft.XOffset + layout->Lines[current].Position.X;
	layout->Left.Position.Y = ArrowLeft.YOffset + layout->Lines[current].Position.Y;
	layout->Left.PulseSpeed = path->Groups[current]->FastArrows ? FastArrowPulseSpeed : RegularArrowPulseSpeed;
	layout->Left.Color = COLOR_ARROW;
	layout->Left.Highlighted = false;

	MeasureText(width, height, layout->Lines[current].Group->GetItem(path->Selected[current]).Option->GetText(), Font,
		layout->Lines[current].ScaleX, layout->Lines[current].ScaleY);
	layout->Right.Position.X = width + ArrowRight.XOffset + layout->Lines[current].Position.X;
	layout->Right.Position.Y = ArrowRight.YOffset + layout->Lines[current].Position.Y;
	layout->Right.PulseSpeed = path->Groups[current]->FastArrows ? FastArrowPulseSpeed : RegularArrowPulseSpeed;
	layout->Right.Color = COLOR_ARROW;
	layout->Right.Highlighted = false;
}

// 0x004528B0
void mcUiCentralMenu::UpdateLayout()
{
	if (Anim == ANIM_NONE)
		SetLayout(Current, FlowControl->CurrentPath);
}

// 0x004528D0
void mcUiCentralMenu::MoveCursor(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to)
{
	Layout *layout = Last;
	Last = Current;
	Current = layout;
	AnimStart = datTimeManager::GetElapsedTime();
	Anim = ANIM_CURSOR;
	if (direction == 0 && CursorMovedUp == true)
		UsesAnimLengthExt = false;
	else if (direction == 1 && CursorMovedDown == true)
		UsesAnimLengthExt = false;
	else
		UsesAnimLengthExt = true;
	SetLayout(Outside, to);
	SetLayout(Current, to);
	if (from->Depth != to->Depth) {
		if (direction == 0) {
			Outside->Up.Color = COLOR_HIGHLIGHTED_ARROW;
			UpSound->Stop();
			UpSound->Play();
		} else {
			Outside->Down.Color = COLOR_HIGHLIGHTED_ARROW;
			DownSound->Stop();
			DownSound->Play();
		}
	}
}

// 0x004529B0
void mcUiCentralMenu::ChangeSelection(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to)
{
	int depth = to->Depth;
	bool fromDisabled = from->Groups[from->Depth]->GetItem(from->Selected[from->Depth]).Option->Disabled;
	bool toDisabled = to->Groups[to->Depth]->GetItem(to->Selected[to->Depth]).Option->Disabled;
	if (!fromDisabled && !toDisabled)
		Anim = ANIM_CHANGE;
	else if (!fromDisabled && toDisabled)
		Anim = ANIM_CHANGE_OUT;
	else if (fromDisabled && !toDisabled)
		Anim = ANIM_CHANGE_IN;
	else {
		Anim = ANIM_NONE;
		return;
	}
	int side = direction == 0 ? 1 : 0;
	SetLayout(Last, from);
	SetLayout(Outside, from);
	MoveOut(Outside, direction, depth);
	SetLayout(Incoming, to);
	SetLayout(Current, to);
	MoveOut(Incoming, side, depth);
	if (Anim == ANIM_CHANGE_OUT)
		MoveOut(Current, side, depth);
	AnimStart = datTimeManager::GetElapsedTime();
	if (direction == 0) {
		Last->Left.Color = COLOR_HIGHLIGHTED_ARROW;
		Outside->Left.Color = COLOR_HIGHLIGHTED_ARROW;
		if (PlaysChangeSounds) {
			LeftSound->Stop();
			LeftSound->Play();
		}
	} else {
		Last->Right.Color = COLOR_HIGHLIGHTED_ARROW;
		Outside->Right.Color = COLOR_HIGHLIGHTED_ARROW;
		if (PlaysChangeSounds) {
			RightSound->Stop();
			RightSound->Play();
		}
	}
}

// 0x00452B40
void mcUiCentralMenu::Enter(int direction)
{
	datRef<mcUiFlowControl::SelectionGroup> group = FlowControl->CurrentGroup;	// not used
	int side;
	if (direction == 0) {
		side = 1;
		Anim = ANIM_ENTER_FROM_RIGHT;
	} else {
		side = 0;
		Anim = ANIM_ENTER_FROM_LEFT;
	}
	SetLayout(Last, FlowControl->CurrentPath);
	SetLayout(Current, FlowControl->CurrentPath);
	MoveOut(Last, side, 0);
	AnimStart = datTimeManager::GetElapsedTime();
}

// 0x00452BE0
void mcUiCentralMenu::Exit(int direction)
{
	datRef<mcUiFlowControl::SelectionGroup> group = FlowControl->CurrentGroup;	// not used
	Anim = direction == 0 ? ANIM_EXIT_TO_LEFT : ANIM_EXIT_TO_RIGHT;
	SetLayout(Last, FlowControl->CurrentPath);
	SetLayout(Current, FlowControl->CurrentPath);
	MoveOut(Current, direction, 0);
	AnimStart = datTimeManager::GetElapsedTime();
}

// Our name: the exe has no copy that is not inlined.
inline int Lerp(float t, int a, int b)
{
	return (int)(a + (b - a) * t);
}

// 0x00452C70
void mcUiCentralMenu::Blend(const Layout *from, const Layout *to, Layout *result, float t, int line)
{
	result->Lines[line].Rgba.Lerp(t, Colors[from->Lines[line].Color], Colors[to->Lines[line].Color]);
	result->Lines[line].ShadowRgba.Lerp(t, Colors[from->Lines[line].ShadowColor], Colors[to->Lines[line].ShadowColor]);
	result->Lines[line].Position.X = Lerp(t, from->Lines[line].Position.X, to->Lines[line].Position.X);
	result->Lines[line].Position.Y = Lerp(t, from->Lines[line].Position.Y, to->Lines[line].Position.Y);
	result->Lines[line].Height = Lerp(t, from->Lines[line].Height, to->Lines[line].Height);
	float scaleX = Lerp(t, from->Lines[line].ScaleX, to->Lines[line].ScaleX);
	result->Lines[line].ScaleX = scaleX;
	float scaleY = Lerp(t, from->Lines[line].ScaleY, to->Lines[line].ScaleY);
	result->Lines[line].ScaleY = scaleY;
	float shadowX = Lerp(t, from->Lines[line].ShadowX, to->Lines[line].ShadowX);
	result->Lines[line].ShadowX = shadowX;
	float shadowY = Lerp(t, from->Lines[line].ShadowY, to->Lines[line].ShadowY);
	result->Lines[line].ShadowY = shadowY;
	result->Lines[line].Distance = Lerp(t, from->Lines[line].Distance, to->Lines[line].Distance);
	result->Lines[line].Selected = to->Lines[line].Selected;
	result->Lines[line].Group = to->Lines[line].Group;
	result->Lines[line].Color = to->Lines[line].Color;
	result->Lines[line].ShadowColor = to->Lines[line].ShadowColor;
}

// 0x004530A0
mcUiCentralMenu::mcUiCentralMenu(const char *name, int priority) : uiGroup(name, 0, 0), Current(0), Last(0), Blended(0), Unknown5C(0), Outside(0),
	Incoming(0), PosX(0.0f), PosY(0.0f), Indentation(20), ShadowXOffset(-2.0f), ShadowYOffset(-2.0f), HorizontalFontScaling(1.0f), AnimStart(0.0f),
	Anim(ANIM_NONE), CursorLeftRightAnimLength(0.3f), CursorUpDownAnimLength(0.2f), CursorUpDownAnimLengthExt(0.3f), UsesAnimLengthExt(false),
	MotionBlurIterations(3), MotionBlurTimeOffset(0.01f), MotionBlurFadeOff(0.7f), PerLineDelayForSlideEffect(0.02f), LeftSlideOffScreenPos(-640.0f),
	RightSlideOffScreenPos(640.0f), InitialLeftSlideAnimLength(1.0f), InitialRightSlideAnimLength(1.0f), InitalSlideMotionBlurIterations(3),
	InitalSlideMotionBlurTimeOffset(0.1f), InitalSlideMotionBlurFadeOff(0.7f), InitalSlidePerLineDelayLeft(0.02f),
	InitalSlidePerLineDelayRight(0.02f), ExitLeftSlideAnimLength(1.0f), ExitRightSlideAnimLength(1.0f), ExitSlideMotionBlurIterations(3),
	ExitSlideMotionBlurTimeOffset(1.0f), ExitSlideMotionBlurFadeOff(0.7f), ExitSlidePerLineDelayLeft(0.02f), ExitSlidePerLineDelayRight(0.02f),
	Font(0), UpSound(0), DownSound(0), LeftSound(0), RightSound(0), PlaysChangeSounds(true), RegularArrowPulseSpeed(2.0f),
	FastArrowPulseSpeed(6.0f), MinOriginalArrowPulseColor(0.5f), InitalSlideFromLeft(true), ExitSlideToLeft(false), CursorMovedUp(false),
	CursorMovedDown(false), WheelSteps(0)
{
	SetFileFromMaster(true);
	AddToMaster(priority);
	Font = txtGetFontTex("navigator_largest", false);
	Font->SetHalfPixel(true);
	ArrowUp.Texture = gfxGetTexture("ui_arrowup", false, false);
	ArrowDown.Texture = gfxGetTexture("ui_arrowdown", false, false);
	ArrowLeft.Texture = gfxGetTexture("ui_arrowleft", false, false);
	ArrowRight.Texture = gfxGetTexture("ui_arrowright", false, false);
	Current = NEW Layout;
	Last = NEW Layout;
	Blended = NEW Layout;
	Unknown5C = NEW Layout;
	Outside = NEW Layout;
	Incoming = NEW Layout;
	Colors[COLOR_REST_OF_TEXT].Set(0.25f, 0.25f, 0.25f, 1.0f);
	Colors[COLOR_CURSOR].Set(0.8f, 0.8f, 0.8f, 1.0f);
	Colors[COLOR_NEXT_TO_CURSOR].Set(0.5f, 0.5f, 0.5f, 1.0f);
	Colors[COLOR_SECOND_NEXT_TO_CURSOR].Set(0.35f, 0.35f, 0.35f, 1.0f);
	Colors[COLOR_SHADOW].Set(0.0f, 0.0f, 0.0f, 0.5f);
	Colors[COLOR_ARROW].Set(0.35f, 0.35f, 0.35f, 1.0f);
	Colors[COLOR_HIGHLIGHTED_ARROW].Set(0.55f, 0.55f, 0.55f, 1.0f);
	Colors[COLOR_NONE].Zero();
	for (int i = 0; i < StyleCount; i++) {
		FontScaling[i] = 1.0f - i * 0.1f;
		VSpacing[i] = 22 - i * 2;
		VTopSpacing[i] = 0.0f;
	}
}

// 0x004534F0
void mcUiCentralMenu::Init()
{
	uiGroup::Init();
	UpSound = NEW sndControl("ui:up");
	DownSound = NEW sndControl("ui:down");
	LeftSound = NEW sndControl("ui:left");
	RightSound = NEW sndControl("ui:right");
	UpSound->SetGroup(AUDIOMGR->PauseGroup);
	DownSound->SetGroup(AUDIOMGR->PauseGroup);
	LeftSound->SetGroup(AUDIOMGR->PauseGroup);
	RightSound->SetGroup(AUDIOMGR->PauseGroup);
	SetLayout(Current, FlowControl->CurrentPath);
}

// 0x00453620
void mcUiCentralMenu::Show()
{
	if (Anim == ANIM_NONE) {
		if (InitalSlideFromLeft)
			Enter(1);
		else
			Enter(0);
		WheelSteps = 0;
	}
}

// 0x00453660
void mcUiCentralMenu::Hide()
{
	if (Anim == ANIM_NONE) {
		if (ExitSlideToLeft)
			Exit(0);
		else
			Exit(1);
	}
}

// 0x00453690
void mcUiCentralMenu::Move(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to)
{
	switch (direction) {
	case mcUiFlowControl::Previous:
		ChangeSelection(0, from, to);
		break;
	case mcUiFlowControl::Next:
		ChangeSelection(1, from, to);
		break;
	case mcUiFlowControl::Back:
		MoveCursor(0, from, to);
		break;
	case mcUiFlowControl::Forward:
		MoveCursor(1, from, to);
		break;
	}
}

// 0x004536F0
void mcUiCentralMenu::Blend(const Layout *from, const Layout *to, Layout *result, float t)
{
	Blend(from->Up, to->Up, result->Up, t);
	Blend(from->Down, to->Down, result->Down, t);
	Blend(from->Left, to->Left, result->Left, t);
	Blend(from->Right, to->Right, result->Right, t);
	result->Current = to->Current;
	result->Count = from->Count;
	for (int i = 0; i < result->Count; i++)
		Blend(from, to, result, t, i);
}

// 0x00453CA0
mcUiCentralMenu::~mcUiCentralMenu()
{
	txtFreeFontTex(Font);
	if (ArrowUp.Texture)
		gfxReleaseTexture(ArrowUp.Texture);
	if (ArrowDown.Texture)
		gfxReleaseTexture(ArrowDown.Texture);
	if (ArrowLeft.Texture)
		gfxReleaseTexture(ArrowLeft.Texture);
	if (ArrowRight.Texture)
		gfxReleaseTexture(ArrowRight.Texture);
	delete Current;
	delete Last;
	delete Blended;
	delete Unknown5C;
	delete Outside;
	delete Incoming;
	delete UpSound;
	delete DownSound;
	delete LeftSound;
	delete RightSound;
}

// 0x004540F0
void mcUiCentralMenu::DrawLayout(const Layout *layout, int first, int last, float alpha, int parts)
{
	datRef<mcUiFlowControl::SelectionOption> option;
	if (last == -1)
		last = layout->Count - 1;
	const Line *lines[MaxLines];
	Vector4 color;
	int i;
	int j;
	for (i = first, j = 0; i <= last; i++, j++)
		lines[j] = &layout->Lines[i];
	std::sort(lines, lines + (last - first + 1), IsCloser);
	for (i = last - first; i >= 0; i--) {
		option = lines[i]->Group->GetItem(lines[i]->Selected).Option;
		if (parts & DRAW_SHADOWS) {
			color = lines[i]->ShadowRgba;
			color.w *= alpha;
			DrawText(option->GetText(), Font, lines[i]->ShadowX + PosX, lines[i]->ShadowY + PosY, color, lines[i]->ScaleX, lines[i]->ScaleY);
		}
		color = lines[i]->Rgba;
		color.w *= alpha;
		DrawText(option->GetText(), Font, lines[i]->Position.X + PosX, lines[i]->Position.Y + PosY, color, lines[i]->ScaleX, lines[i]->ScaleY);
	}
	if (parts & DRAW_UP) {
		color = layout->Up.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowUp.Texture, layout->Up.Position.X + PosX, layout->Up.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
	if (parts & DRAW_DOWN) {
		color = layout->Down.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowDown.Texture, layout->Down.Position.X + PosX, layout->Down.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
	if (parts & DRAW_LEFT) {
		color = layout->Left.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowLeft.Texture, layout->Left.Position.X + PosX, layout->Left.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
	if (parts & DRAW_RIGHT) {
		color = layout->Right.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowRight.Texture, layout->Right.Position.X + PosX, layout->Right.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
}

// 0x00454460
void mcUiCentralMenu::DrawTrail(const Layout *layout, int first, int last, int parts, int count, const BlurFrame *frames)
{
	datRef<mcUiFlowControl::SelectionOption> option;
	SortedLine lines[MaxLines];
	int i;
	int j;
	for (i = first, j = 0; i <= last; i++, j++)
		lines[j] = SortedLine(i, &layout->Lines[i]);
	std::sort(lines, lines + (last - first + 1), IsLineCloser);
	for (i = last - first; i >= 0; i--) {
		SortedLine &line = lines[i];
		float scaleX = line.Item->ScaleX;
		float scaleY = line.Item->ScaleY;
		option = line.Item->Group->GetItem(line.Item->Selected).Option;
		DrawTrail(count, frames, line.Index, option->GetText(), Font, scaleX, scaleY);
	}
	for (i = count - 1; i >= 0; i--) {
		if (parts & DRAW_UP)
			DrawArrow(ArrowUp.Texture, frames[i].Up.Position.X + PosX, frames[i].Up.Position.Y + PosY, frames[i].Up.Rgba, FontScaling[0] * 0.85f);
		if (parts & DRAW_DOWN)
			DrawArrow(ArrowDown.Texture, frames[i].Down.Position.X + PosX, frames[i].Down.Position.Y + PosY, frames[i].Down.Rgba,
				FontScaling[0] * 0.85f);
		if (parts & DRAW_LEFT)
			DrawArrow(ArrowLeft.Texture, frames[i].Left.Position.X + PosX, frames[i].Left.Position.Y + PosY, frames[i].Left.Rgba,
				FontScaling[0] * 0.85f);
		if (parts & DRAW_RIGHT)
			DrawArrow(ArrowRight.Texture, frames[i].Right.Position.X + PosX, frames[i].Right.Position.Y + PosY, frames[i].Right.Rgba,
				FontScaling[0] * 0.85f);
	}
}

// 0x004546D0
int mcUiCentralMenu::GetInput(int &direction)
{
	int steps = 0;
	if (IsIdle()) {
		mcUiMouse *mouse = mcUiMouse::Instance;
		int x = mouse->GetX();
		int y = mouse->GetY();
		Layout *layout = Current;
		int count = layout->Count;
		datRef<mcUiFlowControl::SelectionOption> option;
		bool found = false;
		int pointed = -1;
		Line *lines[MaxLines];
		int i;
		for (i = 0; i < count; i++) {
			lines[i] = &layout->Lines[i];
			layout->Lines[i].Highlighted = false;
		}
		std::sort(lines, lines + count, IsCloser);
		for (i = 0; i < count && !found; i++) {
			option = lines[i]->Group->GetItem(lines[i]->Selected).Option;
			int left = (int)(lines[i]->Position.X + PosX);
			int top = (int)(lines[i]->Position.Y + PosY);
			int width, height;
			MeasureText(width, height, option->GetText(), Font, lines[i]->ScaleX, lines[i]->ScaleY);
			if (left < x && left + width > x && top < y && top + height > y) {
				for (pointed = 0; pointed < count; pointed++) {
					if (lines[i] == &layout->Lines[pointed]) {
						lines[i]->Highlighted = true;
						found = true;
						break;
					}
				}
			}
		}
		if (ioMouse::GetPressedButtons() & 1) {
			if (pointed >= 0 && pointed != layout->Current) {
				int distance = layout->Current - pointed;
				steps = distance < 0 ? -distance : distance;
				direction = layout->Current > pointed ? 0 : 1;
			} else if (HighlightArrow(ArrowUp, layout->Up, x, y)) {
				steps = 1;
				direction = 0;
			} else if (HighlightArrow(ArrowDown, layout->Down, x, y)) {
				steps = 1;
				direction = 1;
			} else if (HighlightArrow(ArrowLeft, layout->Left, x, y)) {
				steps = 1;
				direction = 2;
			} else if (HighlightArrow(ArrowRight, layout->Right, x, y)) {
				steps = 1;
				direction = 3;
			}
		} else {
			// The original takes the texture of the right arrow for all of them.
			HighlightArrow(ArrowRight, layout->Right, x, y);
			HighlightArrow(ArrowRight, layout->Left, x, y);
			HighlightArrow(ArrowRight, layout->Up, x, y);
			HighlightArrow(ArrowRight, layout->Down, x, y);
			steps = GetWheel(direction);
			if (!steps && WheelSteps) {
				direction = WheelSteps < 0 ? 0 : 1;
				steps = WheelSteps < 0 ? -WheelSteps : WheelSteps;
			}
		}
		WheelSteps = 0;
	}
	return steps;
}

// 0x00454A50
void mcUiCentralMenu::Draw()
{
	uiGroup::Draw();
	if (IsActive()) {
		switch (Anim) {
		case ANIM_CURSOR: {
			float length;
			if (UsesAnimLengthExt)
				length = CursorUpDownAnimLengthExt;
			else
				length = CursorUpDownAnimLength;
			if (length + AnimStart > datTimeManager::GetElapsedTime()) {
				float t = (datTimeManager::GetElapsedTime() - AnimStart) / length;
				Blend(Last, Outside, Blended, t);
				DrawLayout(Blended, 0, -1, 1.0f, DRAW_ALL);
			} else {
				Anim = ANIM_NONE;
				if (Current->Current > Last->Current)
					CursorMovedDown = true;
				else
					CursorMovedUp = true;
			}
			break;
		}
		case ANIM_CHANGE:
		case ANIM_CHANGE_OUT:
		case ANIM_CHANGE_IN: {
			float time = datTimeManager::GetElapsedTime();
			if (CursorLeftRightAnimLength + AnimStart > time) {
				float alpha = 1.0f;
				// The first one is the menu, the second one its shadow and the others the trail.
				BlurFrame outFrames[MaxFrames];
				BlurFrame inFrames[MaxFrames];
				bool out = false;
				bool in = false;
				float inLength = (1.0f - PosX / gfxPipeline::m_iWidth) * CursorLeftRightAnimLength;
				float inStart = CursorLeftRightAnimLength + AnimStart - inLength;
				if (Anim == ANIM_CHANGE || Anim == ANIM_CHANGE_OUT)
					out = true;
				if (time > inStart && (Anim == ANIM_CHANGE || Anim == ANIM_CHANGE_IN))
					in = true;
				for (int i = 0; i < MotionBlurIterations; i++) {
					float blurTime = Max(time - (i + 1) * MotionBlurTimeOffset * 0.001f, AnimStart);
					alpha *= MotionBlurFadeOff;
					if (out)
						Slide(Last, Outside, &outFrames[i + 2], AnimStart, CursorLeftRightAnimLength, blurTime, PerLineDelayForSlideEffect,
							Outside->Current, alpha);
					if (in)
						Slide(Incoming, Current, &inFrames[i + 2], inStart, inLength, blurTime, PerLineDelayForSlideEffect, Current->Current,
							alpha);
				}
				if (out) {
					int parts = (DRAW_ALL & ~DRAW_SHADOWS) & ~(Current->Current > 0 ? DRAW_UP : 0);
					Slide(Last, Outside, &outFrames[0], AnimStart, CursorLeftRightAnimLength, time, PerLineDelayForSlideEffect, Last->Current,
						1.0f);
					Layout *layout = Last;
					MakeShadow(layout->Count, &outFrames[0], &outFrames[1], Colors[COLOR_SHADOW], ShadowXOffset, ShadowYOffset, layout->Current);
					DrawTrail(layout, layout->Current, layout->Count - 1, parts, MotionBlurIterations + 2, outFrames);
				}
				if (in) {
					int parts = (DRAW_ALL & ~DRAW_SHADOWS) & ~(Current->Current > 0 ? DRAW_UP : 0);
					Slide(Incoming, Current, &inFrames[0], inStart, inLength, time, PerLineDelayForSlideEffect, Current->Current, 1.0f);
					Layout *layout = Current;
					MakeShadow(layout->Count, &inFrames[0], &inFrames[1], Colors[COLOR_SHADOW], ShadowXOffset, ShadowYOffset, layout->Current);
					DrawTrail(layout, layout->Current, layout->Count - 1, parts, MotionBlurIterations + 2, inFrames);
				}
				if (Current->Current > 0) {
					UpdateColors(Current);
					DrawLayout(Current, 0, Current->Current - 1, 1.0f, DRAW_SHADOWS | DRAW_UP);
				}
			} else {
				Anim = ANIM_NONE;
			}
			break;
		}
		case ANIM_ENTER_FROM_RIGHT:
		case ANIM_ENTER_FROM_LEFT:
		case ANIM_EXIT_TO_LEFT:
		case ANIM_EXIT_TO_RIGHT: {
			float length = 0.0f;
			float delay = 0.0f;
			float time = datTimeManager::GetElapsedTime();
			int iterations;
			float timeOffset, fadeOff;
			if (Anim == ANIM_ENTER_FROM_RIGHT || Anim == ANIM_ENTER_FROM_LEFT) {
				iterations = InitalSlideMotionBlurIterations;
				timeOffset = InitalSlideMotionBlurTimeOffset;
				fadeOff = InitalSlideMotionBlurFadeOff;
			} else {
				iterations = ExitSlideMotionBlurIterations;
				timeOffset = ExitSlideMotionBlurTimeOffset;
				fadeOff = ExitSlideMotionBlurFadeOff;
			}
			switch (Anim) {
			case ANIM_ENTER_FROM_RIGHT:
				length = InitialLeftSlideAnimLength;
				delay = InitalSlidePerLineDelayLeft;
				break;
			case ANIM_ENTER_FROM_LEFT:
				length = InitialRightSlideAnimLength;
				delay = InitalSlidePerLineDelayRight;
				break;
			case ANIM_EXIT_TO_LEFT:
				length = ExitLeftSlideAnimLength;
				delay = ExitSlidePerLineDelayLeft;
				break;
			case ANIM_EXIT_TO_RIGHT:
				length = ExitRightSlideAnimLength;
				delay = ExitSlidePerLineDelayRight;
				break;
			default:
				Quitf("mcUiCentralMenu::DoRendering(): unhandled anim type: %d", Anim);
				break;
			}
			if (length + AnimStart > time) {
				float alpha = 1.0f;
				BlurFrame frames[MaxFrames];
				for (int i = 0; i < iterations; i++) {
					float blurTime = Max(time - (i + 1) * timeOffset * 0.001f, AnimStart);
					alpha *= fadeOff;
					Slide(Last, Current, &frames[i + 2], AnimStart, length, blurTime, delay, 0, alpha);
				}
				Slide(Last, Current, &frames[0], AnimStart, length, time, delay, 0, 1.0f);
				Layout *layout = Current;
				MakeShadow(layout->Count, &frames[0], &frames[1], Colors[COLOR_SHADOW], ShadowXOffset, ShadowYOffset, layout->Current);
				DrawTrail(layout, 0, layout->Count - 1, DRAW_ALL & ~DRAW_SHADOWS, iterations + 2, frames);
			} else {
				Anim = ANIM_NONE;
			}
			break;
		}
		}
		if (Anim == ANIM_NONE) {
			UpdateColors(Current);
			DrawLayout(Current, 0, -1, 1.0f, DRAW_ALL);
		}
	}
}
