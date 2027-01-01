// The file name is in the exe, next to the allocations. Update (0x0045BAE0) is in docs/wip/mcui_perimeter.c. Nearly all names of functions here are ours.
#include "mcui/perimeter.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/pipeline.h"
#include "input/mouse.h"
#include "mcui/mouse.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "vector/mathutil.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x00662790
const char *mcUiPerimeter::ButtonNames[ButtonCount] = {
	"ok_button", "back_button", "car_color", "help_button", "savegame", "chat_keybrd", "team_select", "cheat_1", "cheat_2"
};

// 0x0045AB80
void mcUiPerimeter::SetColor(const Vector4 &color)
{
	Color.Set(color);
}

// 0x0045ABA0
void mcUiPerimeter::SetBarColor(const Vector4 &color)
{
	BarColor.Set(color);
}

// 0x0045ABD0
void mcUiPerimeter::SetGlowColor(const Vector4 &color)
{
	GlowColor.Set(color);
}

// 0x0045AC00
void mcUiPerimeter::SetButtonColor(const Vector4 &color)
{
	ButtonTexts.Color = color;
}

// 0x0045AC30
void mcUiPerimeter::SetTopBarOpacity(float opacity)
{
	TopBarOpacity = opacity;
}

// 0x0045AC40
void mcUiPerimeter::SetBottomBarOpacity(float opacity)
{
	BottomBarOpacity = opacity;
}

// 0x0045AC50
void mcUiPerimeter::SetTopPosition(float x, float y)
{
	TopPosX = x;
	TopPosY = y;
}

// 0x0045AC70
void mcUiPerimeter::SetBottomPosition(float x, float y)
{
	BottomPosX = x;
	BottomPosY = y;
}

// 0x0045AC90
mcUiPerimeter::ButtonLook::ButtonLook() : ShowOrHideAnimLength(1.0f), Scale(1.0f), Color(1.0f, 1.0f, 1.0f, 1.0f)
{
}

// 0x0045ACB0
void mcUiPerimeter::ButtonLook::FileIO(datParser &parser, const char *prefix)
{
	char key[100];
	formatf(key, sizeof(key), "%s.ShowOrHideAnimLength", prefix);
	parser.AddValue(key, &ShowOrHideAnimLength);
	formatf(key, sizeof(key), "%s.Scale", prefix);
	parser.AddValue(key, &Scale);
	formatf(key, sizeof(key), "%s.Color", prefix);
	parser.AddValue(key, &Color);
}

// 0x0045AD50
mcUiPerimeter::ButtonPosition::ButtonPosition()
{
	XPos = 15.0f;
	YPos = 391.0f;
	RightAligned = false;
}

// 0x0045AD70
mcUiPerimeter::ButtonPosition &mcUiPerimeter::ButtonPosition::operator=(const ButtonPosition &position)
{
	XPos = position.XPos;
	YPos = position.YPos;
	RightAligned = position.RightAligned;
	return *this;
}

// 0x0045AD90
void mcUiPerimeter::ButtonPosition::FileIO(datParser &parser, const char *prefix)
{
	char key[100];
	formatf(key, sizeof(key), "%s.XPos", prefix);
	parser.AddValue(key, &XPos);
	formatf(key, sizeof(key), "%s.YPos", prefix);
	parser.AddValue(key, &YPos);
	formatf(key, sizeof(key), "%s.RightAligned", prefix);
	parser.AddValue(key, &RightAligned);
}

// 0x0045AE30
bool mcUiPerimeter::Button::IsShowingOrHiding()
{
	return State == Showing || State == Hiding;
}

// 0x0045AE50
void mcUiPerimeter::Button::Show(bool atOnce)
{
	float time = datTimeManager::GetElapsedTime();
	State = Showing;
	AnimLength = Look->ShowOrHideAnimLength;
	Hidden = false;
	FadeOutLater = false;
	if (atOnce)
		AnimStart = time - AnimLength;
	else
		AnimStart = time - Visibility * AnimLength;
}

// 0x0045AEB0
void mcUiPerimeter::Button::Hide(bool atOnce)
{
	float time = datTimeManager::GetElapsedTime();
	State = Hiding;
	AnimLength = Look->ShowOrHideAnimLength;
	FadeOutLater = false;
	if (atOnce)
		AnimStart = time - AnimLength;
	else
		AnimStart = time - (1.0f - Visibility) * AnimLength;
}

// 0x0045AF10
void mcUiPerimeter::Button::FadeIn()
{
	if (!IsShowingOrHiding() && !Hidden) {
		float time = datTimeManager::GetElapsedTime();
		State = FadingIn;
		AnimLength = Look->ShowOrHideAnimLength * 0.5f;
		AnimStart = time - Visibility * AnimLength;
	}
}

// 0x0045AF60
void mcUiPerimeter::Button::FadeOut()
{
	if (!IsShowingOrHiding() && !Hidden) {
		float time = datTimeManager::GetElapsedTime();
		State = FadingOut;
		AnimLength = Look->ShowOrHideAnimLength * 0.5f;
		AnimStart = time - (1.0f - Visibility) * AnimLength;
		FadeOutLater = false;
	} else
		FadeOutLater = true;
}

// 0x0045AFC0
void mcUiPerimeter::SetButtonPosition(int button, float x, float y, bool rightAligned)
{
	if (rightAligned)
		x -= 640.0f;
	Buttons[button]->Widget->SetPosition((int)x, (int)y);
	Buttons[button]->Widget->SetAlignment(rightAligned ? uiText::AlignRight : uiText::AlignLeft);
}

// 0x0045B030
void mcUiPerimeter::ShowButtons()
{
	for (int i = 0; i < ButtonCount; i++)
		Buttons[i]->Show(false);
}

// 0x0045B060
void mcUiPerimeter::HideButtons()
{
	for (int i = 0; i < ButtonCount; i++)
		Buttons[i]->Hide(false);
}

// 0x0045B090
void mcUiPerimeter::FileIO(datParser &parser)
{
	uiGroup::FileIO(parser);
	char key[160];
	formatf(key, sizeof(key), "%s.RenderWidth", Name->Get());
	parser.AddValue(key, &RenderWidth);
	if (FileHasPositions) {
		formatf(key, sizeof(key), "%s.TopPosX", Name->Get());
		parser.AddValue(key, &TopPosX);
		formatf(key, sizeof(key), "%s.TopPosY", Name->Get());
		parser.AddValue(key, &TopPosY);
		formatf(key, sizeof(key), "%s.BottomPosX", Name->Get());
		parser.AddValue(key, &BottomPosX);
		formatf(key, sizeof(key), "%s.BottomPosY", Name->Get());
		parser.AddValue(key, &BottomPosY);
	}
	formatf(key, sizeof(key), "%s.TopBarOffsetY", Name->Get());
	parser.AddValue(key, &TopBarOffsetY);
	formatf(key, sizeof(key), "%s.BottomBarOffsetY", Name->Get());
	parser.AddValue(key, &BottomBarOffsetY);
	formatf(key, sizeof(key), "%s.TopGlowOffsetY", Name->Get());
	parser.AddValue(key, &TopGlowOffsetY);
	formatf(key, sizeof(key), "%s.BottomGlowOffsetY", Name->Get());
	parser.AddValue(key, &BottomGlowOffsetY);
	if (FileHasColors) {
		formatf(key, sizeof(key), "%s.Color", Name->Get());
		parser.AddValue(key, &Color);
		formatf(key, sizeof(key), "%s.BarColor", Name->Get());
		parser.AddValue(key, &BarColor);
		formatf(key, sizeof(key), "%s.GlowColor", Name->Get());
		parser.AddValue(key, &GlowColor);
		formatf(key, sizeof(key), "%s.BottomBarOpacity", Name->Get());
		parser.AddValue(key, &BottomBarOpacity);
	}
	ButtonTexts.FileIO(parser, "ButtonTexts");
}

// 0x0045B3A0
void mcUiPerimeter::Button::SetText(const wchar_t *text, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	if (wcscmp(text, NewText)) {
		wcscpy(NewText, text);
		if (fade)
			FadeOut();
	}
	if (receiver)
		ReceiverId = receiver->GetId();
	else
		ReceiverId = 0;
	Event = event;
	Method = method;
}

// 0x0045B420
void mcUiPerimeter::Button::SetText(const char *text, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	USES_UNICODE;
	SetText(UNICODE_COPY(text), fade, receiver, event, method);
}

// 0x0045B4A0
void mcUiPerimeter::Button::SetTranslatedText(const char *identifier, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	if (*identifier)
		SetText(STRINGTABLE.Get(identifier)->GetText(), fade, receiver, event, method);
	else
		SetText("", fade, receiver, event, method);
}

// 0x0045B530
void mcUiPerimeter::Button::UseNewText()
{
	wcscpy(Text, NewText);
	if (!NewText[0]) {
		Widget->SetVisible(false);
	} else {
		Widget->SetText(Text);
		Widget->SetVisible(true);
	}
}

// 0x0045B580
void mcUiPerimeter::Button::Update()
{
	float time = datTimeManager::GetElapsedTime();
	Vector4 color = Look->Color;
	if (FadeOutLater && State == Still) {
		if (wcscmp(Text, NewText))
			FadeOut();
		else
			FadeOutLater = false;
	}
	if (State == Showing || State == Hiding) {
		float progress = Max(0.0f, Min(1.0f, (time - AnimStart) / AnimLength));
		Visibility = progress;
		if (State == Hiding)
			Visibility = 1.0f - progress;
		if (time >= AnimStart + AnimLength) {
			if (State == Hiding)
				Hidden = true;
			State = Still;
		}
	}
	if (State == FadingOut) {
		float progress = Max(0.0f, Min(1.0f, (time - AnimStart) / AnimLength));
		Visibility = 1.0f - progress;
		if (time >= AnimStart + AnimLength) {
			UseNewText();
			FadeIn();
		}
	}
	if (State == FadingIn) {
		float progress = Max(0.0f, Min(1.0f, (time - AnimStart) / AnimLength));
		Visibility = progress;
		if (time >= AnimStart + AnimLength)
			State = Still;
	}
	color.w *= Visibility;
	if (Highlighted) {
		color.x = Clamp(color.x * 2.0f, 0.0f, 1.0f);
		color.y = Clamp(color.y * 2.0f, 0.0f, 1.0f);
		color.z = Clamp(color.z * 2.0f, 0.0f, 1.0f);
	}
	Widget->SetBlendColor(color, 1);
	Widget->SetScale(Look->Scale, Look->Scale);
}

// 0x0045B890
bool mcUiPerimeter::Button::IsAt(int x, int y)
{
	int left = Widget->GetX();
	int top = Widget->GetY();
	int width, height;
	Widget->GetTextSize(width, height);
	if (Widget->GetAlignment() == uiText::AlignLeft) {
		return left < x && left + width > x && top < y && top + height > y;
	} else {
		left += 640;
		return left > x && left - width < x && top < y && top + height > y;
	}
}

// 0x0045B920
mcUiPerimeter::mcUiPerimeter(const char *name, int priority) : uiGroup(name, priority, 0), TopPosX(-256.0f), TopPosY(-40.0f), BottomPosX(0),
	BottomPosY(207.0f), Color(1.0f, 1.0f, 1.0f, 1.0f), BarColor(1.0f, 1.0f, 1.0f, 1.0f), GlowColor(1.0f, 1.0f, 1.0f, 1.0f), TopBarOpacity(1.0f),
	BottomBarOpacity(1.0f), TopBarOffsetY(-30), BottomBarOffsetY(30), TopGlowOffsetY(0), BottomGlowOffsetY(0), RenderScale(1.0f),
	PicturesVisible(true), RenderWidth(gfxPipeline::m_iWidth)
{
	FileHasPositions = true;
	FileHasColors = true;
}

// 0x0045BA60
mcUiPerimeter::~mcUiPerimeter()
{
	Pictures.Release();
}

// 0x0045BAC0
void mcUiPerimeter::DeleteWidgets()
{
	Pictures.Release();
}


// 0x0045BAE0
void mcUiPerimeter::Update()
{
	Images *pictures = Pictures;
	int width = RenderWidth;
	if (IsActive()) {
		mcUiMouse *mouse = mcUiMouse::Instance;
		int mouseX = mouse->GetX();
		int mouseY = mouse->GetY();
		pictures->Items[ImageTopLeftExt]->SetPosition((int)TopPosX, (int)TopPosY);
		pictures->Items[ImageTopLeft]->SetPosition((int)TopPosX + width / 2, (int)TopPosY);
		pictures->Items[ImageTopRight]->SetPosition((int)TopPosX + width, (int)TopPosY);
		pictures->Items[ImageBottomLeft]->SetPosition((int)BottomPosX, (int)BottomPosY);
		pictures->Items[ImageBottomRight]->SetPosition((int)BottomPosX + width / 2, (int)BottomPosY);
		pictures->Items[ImageBarTopLeft]->SetPosition(0, (int)TopPosY + TopBarOffsetY);
		pictures->Items[ImageBarTopRight]->SetPosition(width / 2, (int)TopPosY + TopBarOffsetY);
		pictures->Items[ImageBarBottomLeft]->SetPosition(0, (int)BottomPosY + BottomBarOffsetY);
		pictures->Items[ImageBarBottomRight]->SetPosition(width / 2, (int)BottomPosY + BottomBarOffsetY);
		pictures->Items[ImageGlowTop]->SetPosition((int)TopPosX, (int)TopPosY + TopGlowOffsetY);
		pictures->Items[ImageGlowBottom]->SetPosition((int)BottomPosX, (int)BottomPosY + BottomGlowOffsetY);
		int i;
		for (i = 0; i < ImageCount; i++) {
			const Vector4 *color = i < ImageBarTopLeft ? &Color : i < ImageGlowTop ? &BarColor : &GlowColor;
			Vector4 topBarColor, bottomBarColor;
			if (i == ImageBarBottomLeft || i == ImageBarBottomRight) {
				bottomBarColor.Set(*color);
				bottomBarColor.w *= BottomBarOpacity;
				color = &bottomBarColor;
			} else if (i == ImageBarTopLeft || i == ImageBarTopRight) {
				topBarColor.Set(*color);
				topBarColor.w *= TopBarOpacity;
				color = &topBarColor;
			}
			pictures->Items[i]->SetBlendColor(*color, 0);
			pictures->Items[i]->SetVisible(PicturesVisible);
		}
		for (i = 0; i < ButtonCount; i++) {
			Buttons[i]->Update();
			Buttons[i]->Highlighted = false;
			if (Buttons[i]->IsAt(mouseX, mouseY)) {
				Button *button = Buttons[i];
				if (button->ReceiverId) {
					button->Highlighted = true;
					if (ioMouse::GetPressedButtons() & 1) {
						uiRef<uiWidget> receiver = uiBase::Get()->Find(button->ReceiverId, 0);
						if (receiver)
							Call(receiver, button->Method, this, button->Event, 0);
					}
				}
			}
		}
	}
	uiGroup::Update();
}

// 0x0045BE80
void mcUiPerimeter::SetButton(int button, const char *text, bool translated, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	if (translated)
		Buttons[button]->SetTranslatedText(text, true, receiver, event, method);
	else
		Buttons[button]->SetText(text, true, receiver, event, method);
}

// 0x0045BF00
void mcUiPerimeter::SetButton(int button, const wchar_t *text, bool translated, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	Buttons[button]->SetText(text, true, receiver, event, method);
}

// 0x0045BF50
void mcUiPerimeter::ClearButtons()
{
	for (int i = 0; i < ButtonCount; i++)
		Buttons[i]->SetText("", false, 0, 0, &uiWidget::ReceiveEvent);
}

// 0x0045BFB0
mcUiPerimeter::Button::Button(const char *font, ButtonLook *look) : Look(look), Visibility(1.0f), AnimStart(0), AnimLength(1.0f), State(Still),
	Hidden(false), Highlighted(false), FadeOutLater(false)
{
#line 632
	Widget = NEW uiDynamicText(0, 0, 0, "", TextLength, 0);
	Widget->SetFont(font);
	Widget->SetFileFromMaster(false);
	Widget->SetBox(640, gfxPipeline::m_iHeight);
	Text[0] = 0;
	NewText[0] = 0;
}

// 0x0045C0F0
void mcUiPerimeter::SetImageSize(uiRef<uiImage> image, int width, float heightScale)
{
	if (image->HasData()) {
		int dataWidth, dataHeight;
		image->GetDataSize(dataWidth, dataHeight);
		image->SetDisplaySize(width, (int)((float)width / dataWidth * dataHeight * heightScale));
	}
	image->SetFileFromMaster(false);
}

// 0x0045C190
void mcUiPerimeter::SetImageSizes()
{
	int renderWidth = RenderWidth;
	for (int i = 0; i < ImageCount; i++) {
		int width;
		float heightScale;
		if (i < ImageGlowTop) {
			width = renderWidth / 2;
			heightScale = 1.0f;
		} else if (i == ImageGlowTop) {
			width = (int)(renderWidth * 1.5f);
			heightScale = 1.0f / 3.0f;
		} else {
			width = renderWidth;
			heightScale = 0.5f;
		}
		SetImageSize(Pictures->Items[i], width, heightScale);
	}
}

// 0x0045C210
void mcUiPerimeter::UpdateRenderWidth()
{
	RenderScale = RenderWidth / 512.0f;
	SetImageSizes();
}

// 0x0045C230
void mcUiPerimeter::AfterLoad()
{
	uiGroup::AfterLoad();
	UpdateRenderWidth();
}

// 0x0045C240
void mcUiPerimeter::CreateWidgets()
{
#line 63
	Pictures = NEW Images;
	Images *pictures = Pictures;
	int width = RenderWidth;
	char name[80];
	formatf(name, sizeof(name), "%s-top_left", Name->Get());
#line 71
	pictures->Items[ImageTopLeft] = NEW uiImage(name, "ui_pc_bkg_toplft", 0, 0, 10, 0, 0);
	formatf(name, sizeof(name), "%s-top_right", Name->Get());
	pictures->Items[ImageTopRight] =
		NEW uiImage(name, "ui_pc_bkg_topright", width / 2, 0, 10, 0, 0);
	formatf(name, sizeof(name), "%s-top_left_ext", Name->Get());
	pictures->Items[ImageTopLeftExt] =
		NEW uiImage(name, "ui_pc_bkg_toplft_ext", -(width / 2), 0, 10, 0, 0);
	formatf(name, sizeof(name), "%s-bottom_left", Name->Get());
	pictures->Items[ImageBottomLeft] =
		NEW uiImage(name, "ui_pc_bkg_bottomlft", 0, 192, 10, 0, 0);
	formatf(name, sizeof(name), "%s-bottom_right", Name->Get());
	pictures->Items[ImageBottomRight] =
		NEW uiImage(name, "ui_pc_bkg_bottomright", width / 2, 192, 10, 0, 0);
	formatf(name, sizeof(name), "%s-bar_top_left", Name->Get());
#line 105
	pictures->Items[ImageBarTopLeft] = NEW uiImage(name, "ui_pc_topbarleft", 0, 0, 5, 0, 0);
	formatf(name, sizeof(name), "%s-bar_top_right", Name->Get());
	pictures->Items[ImageBarTopRight] =
		NEW uiImage(name, "ui_pc_topbarright", width / 2, 0, 5, 0, 0);
	formatf(name, sizeof(name), "%s-bar_bottom_left", Name->Get());
	pictures->Items[ImageBarBottomLeft] =
		NEW uiImage(name, "ui_pc_lowerbar_left", 0, 192, 5, 0, 0);
	formatf(name, sizeof(name), "%s-bar_bottom_right", Name->Get());
	pictures->Items[ImageBarBottomRight] =
		NEW uiImage(name, "ui_pc_lowerbar_right", width / 2, 192, 5, 0, 0);
	formatf(name, sizeof(name), "%s-glow_top", Name->Get());
#line 131
	pictures->Items[ImageGlowTop] = NEW uiImage(name, "ui_bkg_neonglow_top", 0, 0, 20, 0, 0);
	formatf(name, sizeof(name), "%s-glow_bottom", Name->Get());
	pictures->Items[ImageGlowBottom] =
		NEW uiImage(name, "ui_bkg_neonglow_bottom", width / 2, 0, 20, 0, 0);
	UpdateRenderWidth();
	for (int i = 0; i < ButtonCount; i++)
#line 154
		Buttons[i] = NEW Button("navigator_largest", &ButtonTexts);
}
