#include "mchud/popup.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "input/keyboard.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/control.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"

#include <math.h>


int mcPopup::MenuHeight;
bool mcPopup::UseModelTexture;
float mcPopup::XOffset;
float mcPopup::YOffset;

inline void mcPopup::PlayVisorSound()
{
	if (!VisorSound->IsPlaying())
		VisorSound->Play();
}

// 0x0049A0B0
void mcPopup::SetFixedWidth(bool fixedWidth)
{
	FixedWidth = fixedWidth;
}

// 0x0049A0C0
void mcPopup::SetNumColumns(int count)
{
	NumColumns = count;
}

// 0x0049A0D0
void mcPopup::Clear()
{
	int i, j;
	Heading = 0;
	HeadingSpacing = 10;
	for (i = 0; i < MaxItems; i++)
		ItemTeams[i] = 0;
	for (i = 0; i < MaxItems; i++) {
		for (j = 0; j < MaxColumns; j++) {
			if (TextOwned[i][j]) {
				delete[] (wchar_t *)Texts[i][j];
				TextOwned[i][j] = false;
			}
		}
	}
	Selected = 0;
	memset(Textures, 0, sizeof(Textures));
	memset(Texts, 0, sizeof(Texts));
	memset(TextOwned, 0, sizeof(TextOwned));
	memset(Unknown450, 0xff, sizeof(Unknown450));
	Kind = KIND_NONE;
	for (i = 0; i < (int)sizeof(Enabled); i++)
		Enabled[i] = 0xff;
	for (i = 0; i < MaxItems; i++) {
		for (j = 0; j < MaxColumns; j++) {
			Aligns[i][j] = ALIGN_CENTER;
			ColumnSpans[i][j] = 1;
		}
	}
	for (i = 0; i < MaxColumns; i++) {
		ColumnWidths[i] = -1;
		ColumnWidthFixed[i] = 0;
	}
}

// 0x0049A1D0
void mcPopup::SetItem(const wchar_t *text, int item, int column, datCallback accept, datCallback select, bool copy, char type)
{
	if (copy) {
		TextOwned[item][column] = true;
		Texts[item][column] = WStringDuplicate(text);
	} else
		Texts[item][column] = text;
	if (select.IsSet())
		SelectCallbacks[item] = select;
	if (accept.IsSet())
		AcceptCallbacks[item] = accept;
	ItemTypes[item] = type;
}

// 0x0049A2A0
void mcPopup::SetAlign(int item, int column, char align)
{
	Aligns[item][column] = align;
}

// 0x0049A2C0
void mcPopup::SetColumnSpan(int item, int column, char span)
{
	ColumnSpans[item][column] = span;
}

// 0x0049A2E0
void mcPopup::SetHeading(const char *identifier)
{
	txtStringData *data = STRINGTABLE.Get(identifier);
	if (data)
		Heading = data->Text;
}

// 0x0049A310
bool mcPopup::IsSelectable(int item)
{
	if (Enabled[item >> 3] & (1 << (item & 7))) {
		for (int i = 0; i < NumColumns; i++)
			if (Texts[item][i])
				return true;
	}
	return false;
}

// 0x0049A370
datCallback *mcPopup::GetAcceptCallback(int item)
{
	return &AcceptCallbacks[item];
}

// 0x0049A390
bool mcPopup::UpdateLeftRight()
{
	int direction = 0;
	bool accept = false;
	mcPlayer *player = PLAYERMGR->GetPlayer(Player);
	mcControl *control = player->Car->GetInput()->Control;
	if (control->IsPressed(ACTION_POPUP_SELECT) || ioKeyboard::KeyPressed(KEY_RETURN))
		accept = true;
	if (control->IsPressed(ACTION_POPUP_LEFT) || ioKeyboard::KeyPressed(KEY_LEFT))
		direction = -1;
	else if (control->IsPressed(ACTION_POPUP_RIGHT) || ioKeyboard::KeyPressed(KEY_RIGHT))
		direction = 1;
	else {
		if (RepeatTime > 0.25f && control->GetValue(ACTION_POPUP_ANALOG_LEFT_RIGHT) < -0.5f)
			direction = -1;
		if (RepeatTime > 0.25f && control->GetValue(ACTION_POPUP_ANALOG_LEFT_RIGHT) > 0.5f)
			direction = 1;
	}

	bool changes = true;
	if (Kind == KIND_2) {
		if (Selected == 0)
			changes = false;
		if (CurrentRace.NumViews == 2) {
			if (Selected == 3 || Selected == 6 || Selected == 7)
				return false;
		} else if (Selected == 3 || Selected == 4)
			return false;
		if (NETMGR->IsActive())
			return false;
	} else if (Flags & FLAG_ITEM_TYPES) {
		if (accept) {
			if (ItemTypes[Selected] == ITEM_VALUE)
				return true;
			if (ItemTypes[Selected] == ITEM_BUTTON)
				return false;
		}
		if (direction && ItemTypes[Selected] == ITEM_BUTTON)
			return true;
	}
	if (Flags & FLAG_SELECT_EACH_FRAME && !direction)
		SelectCallbacks[Selected].Call((void *)direction);
	if (changes && direction) {
		AcceptCallbacks[Selected].SetParameter((void *)direction);
		AcceptCallbacks[Selected].Call(0);
		ItemSound->SetSound("HUD:locked");
	}
	return true;
}

// 0x0049A5B0
void mcPopup::Update()
{
	if (Used && !InputDisabled) {
		if (RepeatTime > 0.25f)
			RepeatTime = 0.0f;
		RepeatTime += datTimeManager::GetSeconds();

		bool accept = false;
		mcPlayer *player = PLAYERMGR->GetPlayer(Player);
		mcControl *control = player->Car->GetInput()->Control;
		control->Update();
		bool back = ioKeyboard::KeyPressed(KEY_ESCAPE) || control->IsPressed(ACTION_POPUP_BACK);
		if (back) {
			BackCallback.Call((void *)(int)Player);
			return;
		}
		if (control->IsPressed(ACTION_POPUP_SELECT) || ioKeyboard::KeyPressed(KEY_RETURN))
			accept = true;
		ItemSound->SetSound("HUD:accept");
		if (Flags & FLAG_LEFT_RIGHT)
			accept = UpdateLeftRight() ? false : accept;
		if (accept) {
			AcceptCallbacks[Selected].Call(0);
			ItemSound->Play();
		} else {
			int item = Selected;
			int direction = 0;
			if (control->IsPressed(ACTION_POPUP_DOWN) || ioKeyboard::KeyPressed(KEY_DOWN) ||
				(RepeatTime > 0.25f && control->GetValue(ACTION_POPUP_ANALOG_UP_DOWN) > 0.5f))
				direction = 1;
			if (control->IsPressed(ACTION_POPUP_UP) || ioKeyboard::KeyPressed(KEY_UP) ||
				(RepeatTime > 0.25f && control->GetValue(ACTION_POPUP_ANALOG_UP_DOWN) < -0.5f))
				direction = -1;
			if (direction) {
				int count = 0;
				do {
					int next = item + direction;
					int offset;
					if (next >= 0)
						offset = 0;
					else
						offset = MaxItems;
					item = next % MaxItems + offset;
					if (++count == MaxItems) {
						Warningf("no selectable items");
						item = Selected;
						break;
					}
				} while (!IsSelectable(item));
				if (item != Selected) {
					Selected = (signed char)item;
					SelectCallbacks[Selected].Call(0);
					ItemSound->SetSound("HUD:locked");
					ItemSound->Play();
				}
			}
		}
		UpdateCallback.Call(0);
	}
}

// 0x0049A840
void mcPopup::UpdateModelTexture()
{
	if (UseModelTexture) {
		if (ModelTexture && ModelShader)
			ModelShader->Texture0 = ModelTexture;
	} else {
		if (BorderTexture && ModelShader)
			ModelShader->Texture0 = BorderTexture;
	}
}

// 0x0049A870
void mcPopup::DrawText()
{
	txtFormat format;
	format.SetAlign(txtFormat::CENTER);
	format.Flags |= txtFormat::WORD_WRAP;
	format.SetPosition(0, 185);
	format.SetBox(100, 1000, 100, gfxPipeline::m_iWidth - 100);
	int width, height;
	Font->Measure(width, height, Texts[0][0], 1.0f, 1.0f, &format);
	UseModelTexture = false;
	UpdateModelTexture();
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);

	format.Color = PackColor((int)(HeadingColor.x * 255.0f), (int)(HeadingColor.y * 255.0f), (int)(HeadingColor.z * 255.0f), 255);
	Font->Draw(0, 0, Heading, Scale.x, Scale.y, &format, false, 0);
	format.Color = PackColor(RegularTextColor.x, RegularTextColor.y, RegularTextColor.z, 1.0f);
	Font->Draw(0, HeadingSpacing, Texts[0][0], Scale.x, Scale.y, &format, false, 0);

	if (Model) {
		gfxViewport *viewport = gfxPipeline::m_Viewport;
		float speed = gfxPipeline::FrameInterval * 0.01f;
		int step = gfxPipeline::FrameInterval * 3;
		if (MenuHeight < 150 && MenuHeight < 140) {
			PlayVisorSound();
			MenuHeight += step;
			if (MenuHeight > 150)
				MenuHeight = 150;
			YOffset = MenuHeight * 0.001f;
			if (YOffset > 0.158f)
				YOffset = 0.158f;
		} else if (XOffset > 0.275f) {
			PlayVisorSound();
			XOffset -= speed;
		}
		if (MenuHeight > 150) {
			PlayVisorSound();
			MenuHeight -= step;
			if (MenuHeight < 150)
				MenuHeight = 150;
			YOffset = MenuHeight * 0.001f;
			if (YOffset > 0.158f)
				YOffset = 0.158f;
		}
		// The model once at the top and once upside down at the bottom of the screen.
		TopViewport->Ortho(XOffset, XOffset + 0.65f, 0.0f, YOffset, -1.0f, 1.0f);
		TopViewport->SetWindow(0, 0, gfxPipeline::m_iWidth, MenuHeight, 0.0f, 1.0f);
		gfxPipeline::SetViewport(TopViewport);
		Model->Draw(Model->Shaders, 0);
		BottomViewport->Ortho(XOffset + 0.65f, XOffset, YOffset, 0.0f, -1.0f, 1.0f);
		BottomViewport->SetWindow(0, gfxPipeline::m_iHeight - MenuHeight, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0.0f, 1.0f);
		gfxPipeline::SetViewport(BottomViewport);
		Model->Draw(Model->Shaders, 0);
		gfxPipeline::SetViewport(viewport);
	}
}

// 0x0049AC90
void mcPopup::DrawMemoryCard(bool)
{
	USES_UNICODE;
	txtFormat format;
	format.SetAlign(txtFormat::CENTER);
	format.Flags |= txtFormat::WORD_WRAP;
	format.SetPosition(0, 150);
	format.SetBox(100, 1000, 100, gfxPipeline::m_iWidth - 100);
	int width, height;
	txtStringData *warning = STRINGTABLE.Get("HUD_IO_MemcardWriteWarning");
	Font->Measure(width, height, warning->Text, 1.0f, 1.0f, &format);
	int letterWidth, letterHeight;
	Font->Measure(letterWidth, letterHeight, UNICODE_COPY("W"), 1.0f, 1.0f, &format);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);

	if (Heading) {
		format.Color = 0xff00b266;
		Font->Draw(0, 0, Heading, Scale.x, Scale.y, &format, false, 0);
	}
	BlinkTime += datTimeManager::GetSeconds();
	for (int i = 0; i < 2; i++) {
		Vector4 color;
		if (Selected == i)
			color.Lerp((float)(sin(BlinkTime * 8.1f) + 1.0f) * 0.5f, SelectedTextColor, SelectedTextFadedOutColor);
		else
			color = RegularTextColor;
		for (int j = 0; j < NumColumns; j++) {
			if (Texts[i][j]) {
				format.Color = PackColor(color);
				Font->Draw(0, 0, Texts[i][j], Scale.x, Scale.y, &format, false, 0);
			}
		}
	}
}

// 0x0049AF70
void mcPopup::SetFormat(txtFormat &format, const Vector4 &color, int width, int align)
{
	format.SetBox(0, 1000, 0, width - 1);
	format.SetPosition(0, 0);
	format.Color = PackColor(color);
	switch (align) {
	case ALIGN_CENTER:
		format.SetAlign(txtFormat::CENTER);
		break;
	case ALIGN_LEFT:
		format.SetAlign(txtFormat::LEFT);
		break;
	case ALIGN_RIGHT:
		format.SetAlign(txtFormat::RIGHT);
		break;
	}
}

// 0x0049AFE0
void mcPopup::SetPosition(float x, float y, bool unknown)
{
	X = x < 0.0f ? gfxPipeline::m_iWidth * 0.5f : x;
	Y = y < 0.0f ? gfxPipeline::m_iHeight * 0.5f : y;
	Unknown489 = unknown;
}

// 0x0049B050
void mcPopup::SetScale(const Vector2 &scale)
{
	Scale = scale;
}

// 0x0049B070
void mcPopup::FileIO(datParser &parser)
{
	parser.AddValue("MenuHeight", &MenuHeight);
	parser.AddValue("XOffset", &XOffset);
	parser.AddValue("YOffset", &YOffset);
}

// 0x0049B0C0
mcPopup::~mcPopup()
{
	if (Font)
		txtFreeFontTex(Font);
	if (Background)
		gfxReleaseTexture(Background);
	for (int i = 0; i < MaxItems; i++) {
		for (int j = 0; j < MaxColumns; j++) {
			if (TextOwned[i][j]) {
				TextOwned[i][j] = false;
				delete[] (wchar_t *)Texts[i][j];
			}
		}
	}
	delete ItemSound;
	delete VisorSound;
	if (ModelTexture && ModelShader)
		ModelShader->Texture0 = ModelTexture;
	if (Model)
		gfxReleaseModel(Model);
	if (BorderTexture)
		gfxReleaseTexture(BorderTexture);
	if (TopViewport)
		TopViewport->Release();
	if (BottomViewport)
		BottomViewport->Release();
}

// 0x0049B1D0
void mcPopup::SetFont(const char *name, bool fixedWidth)
{
	Font = txtGetFontTex(name, false);
	SetFixedWidth(fixedWidth);
}

// 0x0049B200
void mcPopup::Select(char item)
{
	Selected = item;
	int count = 0;
	while (!IsSelectable(Selected)) {
		Selected++;
		if (++count == MaxItems) {
			Warningf("no selectable items");
			Selected = -1;
			break;
		}
	}
}

// 0x0049B270
void mcPopup::SelectFirst()
{
	Select(0);
}

// 0x0049B280
void mcPopup::Reset()
{
	ResetCallback.Call(0);
	Unknown488 = true;
	InputDisabled = false;
	Unknown48B = false;
	Unknown48A = false;
	FixedWidth = false;
	Unknown48E = false;
	Heading = 0;
	Active = false;
	BlinkTime = 0.0f;
	if (Font) {
		txtFreeFontTex(Font);
		Font = 0;
	}
	ResetCallback = NullCallback;
	SetPosition(-1.0f, -1.0f, true);
	RegularTextColor.Set(0.3f, 0.3f, 0.3f, 1.0f);
	Clear();
}

// 0x0049B350
void mcPopup::SetItem(const char *identifier, int item, int column, datCallback accept, char type, datCallback select)
{
	txtStringData *data = STRINGTABLE.Get(identifier);
	if (data)
		SetItem(data->Text, item, column, accept, select, false, type);
}

static inline int CountLines(const wchar_t *text)
{
	int count = 1;
	const wchar_t *newLine = WStringFind(text, L'\n');
	while (newLine) {
		count++;
		newLine = WStringFind(newLine + 1, L'\n');
	}
	return count;
}

// 0x0049B3D0
void mcPopup::Draw(bool)
{
	USES_UNICODE;
	int i, j;
	if (!Used)
		return;
	if (Kind == KIND_OPTIONS)
		Unknown04 = false;
	else if (Kind == KIND_CONTROLLER_LOST) {
		DrawText();
		return;
	} else if (Kind == KIND_MEMORY_CARD) {
		Unknown04 = true;
		DrawMemoryCard(false);
		return;
	} else
		Unknown04 = false;
	Unknown04 = false;                                   // the exe does it twice
	UpdateModelTexture();

	txtFormat format;
	bool found = false;
	format.SetFixedWidth(FixedWidth);
	int letterWidth, lineHeight;
	Font->Measure(letterWidth, lineHeight, UNICODE_COPY("A"), 1.0f, 1.0f, &format);

	for (i = MaxItems - 1; i >= 0 && !found; i--) {
		for (j = 0; j < NumColumns && !found; j++)
			if (Texts[i][j])
				found = true;
	}
	int count = i + 2;
	int height = count * lineHeight;
	if (Heading)
		height += HeadingSpacing + lineHeight;

	int width = 0;
	int widths[MaxColumns];
	for (j = 0; j < NumColumns; j++) {
		if (!ColumnWidthFixed[j]) {
			widths[j] = MinColumnWidths[j];
			for (i = 0; i < count; i++) {
				if (ColumnSpans[i][j] == 1) {
					int itemWidth, itemHeight;
					if (Texts[i][j]) {
						Font->Measure(itemWidth, itemHeight, Texts[i][j], 1.0f, 1.0f, &format);
						if (itemWidth <= 0)
							widths[j] = gfxPipeline::m_iWidth - 200;
						else if (itemWidth > widths[j])
							widths[j] = itemWidth;
					}
					if (Textures[i][j]) {
						itemWidth = Textures[i][j]->Width + TextureOffsets[j] * 2;
						if (itemWidth > widths[j])
							widths[j] = itemWidth;
					}
				}
			}
			widths[j] += ColumnWidths[j] == -1 ? ColumnSpacing : ColumnWidths[j];
		} else if (ColumnWidths[j] == -1)
			widths[j] = j == 0 ? gfxPipeline::m_iWidth - width : 0;
		else
			widths[j] = ColumnWidths[j];
		width += widths[j];
	}

	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	float x = X - width * Scale.x * 0.5f;
	float y = Y - height * Scale.y * 0.5f;
	if (Background) {
		int backgroundWidth = BackgroundWidth == -1 ? Background->Width : BackgroundWidth;
		int backgroundHeight = BackgroundHeight == -1 ? Background->Height : BackgroundHeight;
		gfxRenderState::SetTexture(Background);
		gfxDrawRect(BackgroundX, BackgroundY, BackgroundX + backgroundWidth, BackgroundY + backgroundHeight, 0, Background->Height,
			Background->Width, 0, 0xffffffff, 0, 0, 0.0f);
	}

	float itemY = y;
	int top = (int)y;
	format.Flags &= ~txtFormat::WORD_WRAP;
	if (Heading) {
		if (Unknown04)
			SetFormat(format, SelectedTextFadedOutColor, (int)(width * Scale.x), ALIGN_CENTER);
		else
			SetFormat(format, HeadingColor, (int)(width * Scale.x), ALIGN_CENTER);
		Font->Draw(x, y, Heading, Scale.x, Scale.y, &format, false, 0);
		itemY = y + (HeadingSpacing + lineHeight) * Scale.y;
	}
	BlinkTime += datTimeManager::GetSeconds();
	format.Flags |= txtFormat::WORD_WRAP;
	for (i = 0; i < count; i++) {
		Vector4 color;
		if (Selected == i)
			color.Lerp((float)(sin(BlinkTime * 8.1f) + 1.0f) * 0.5f, SelectedTextColor, SelectedTextFadedOutColor);
		else
			color = RegularTextColor;
		int team = ItemTeams[i];
		short indent = 0;
		if (team && !IsSelectable(i)) {
			if (team == 2) {
				Vector4 teamColor;
				teamColor.Set(*TeamColors[1]);
				teamColor.Scale(0.8f);
				color.Set(teamColor);
				indent = 15;
			} else if (team == 1) {
				Vector4 teamColor;
				teamColor.Set(*TeamColors[0]);
				teamColor.Scale(0.8f);
				color.Set(teamColor);
				indent = 15;
			}
		}

		float itemX = x;
		float textureHeight = 0.0f;
		int lines = 1;
		for (j = 0; j < NumColumns; j++) {
			if (j == 0)
				itemX -= indent;
			if (Texts[i][j]) {
				int itemWidth = 0;
				for (int k = 0; k < ColumnSpans[i][j]; k++)
					itemWidth += widths[j + k];
				if (Unknown04 && i != Selected) {
					SetFormat(format, SelectedTextFadedOutColor, (int)(itemWidth * Scale.x), Aligns[i][j]);
					Font->Draw(itemX, itemY + TextOffsetY, Texts[i][j], Scale.x, Scale.y, &format, false, 0);
				} else if (!IsSelectable(i) && !(Flags & FLAG_DISABLED_COLOR_SAME)) {
					SetFormat(format, SelectedTextFadedOutColor, (int)(itemWidth * Scale.x), Aligns[i][j]);
					Font->Draw(itemX, itemY, Texts[i][j], Scale.x, Scale.y, &format, false, 0);
				} else {
					SetFormat(format, color, (int)(itemWidth * Scale.x), Aligns[i][j]);
					if (ItemTeams[i] && ItemTeams[i] != 1 && ItemTeams[i] != 2)
						format.Color = ItemTeams[i];
					Font->Draw(itemX, itemY + TextOffsetY, Texts[i][j], Scale.x, Scale.y, &format, false, 0);
					if (i == Selected && (ItemTypes[Selected] == ITEM_VALUE || ItemTypes[Selected] == ITEM_VALUE_BUTTON)) {
						wchar_t arrow[2];
						arrow[0] = L'<';
						arrow[1] = 0;
						SetFormat(format, color, (int)(itemWidth * Scale.x), Aligns[i][j]);
						format.SetAlign(txtFormat::LEFT);
						Font->Draw(itemX - 15.0f, itemY + TextOffsetY, arrow, Scale.x, Scale.y, &format, false, 0);
						arrow[0] = L'>';
						SetFormat(format, color, (int)(itemWidth * Scale.x), Aligns[i][j]);
						format.SetAlign(txtFormat::RIGHT);
						Font->Draw(itemX + 15.0f, itemY + TextOffsetY, arrow, Scale.x, Scale.y, &format, false, 0);
					}
				}
				int itemLines = CountLines(Texts[i][j]);
				if (itemLines > lines)
					lines = itemLines;
			}
			gfxTexture *texture = Textures[i][j];
			if (texture) {
				int textureLeft = (int)itemX;
				int textureRight = textureLeft + texture->Width;
				int textureTop = (int)itemY;
				int textureBottom = textureTop + texture->Height;
				gfxRenderState::SetTexture(texture);
				// The width and the height of the texture are the wrong way round. It does not matter for a square one.
				gfxDrawRect(textureLeft + TextureOffsets[j], textureTop, textureRight, textureBottom, 0, texture->Width, texture->Height, 0,
					PackColor(1.0f, 1.0f, 1.0f, 1.0f), 0, 0, 0.0f);
				if (texture->Height > textureHeight)
					textureHeight = texture->Height;
			}
			if (j == 0)
				itemX += indent;
			itemX += widths[j] * Scale.x;
		}
		itemY += Max(textureHeight, (float)lines * lineHeight * Scale.y);
	}

	if (Model) {
		float speed = gfxPipeline::FrameInterval * 0.01f;
		int step = gfxPipeline::FrameInterval * 3;
		gfxViewport *viewport = gfxPipeline::m_Viewport;
		if (Unknown04) {
			if (MenuHeight > 0) {
				PlayVisorSound();
				MenuHeight -= step;
				YOffset = MenuHeight * 0.001f;
			} else if (XOffset < 0.33f) {
				PlayVisorSound();
				XOffset += speed;
			}
		} else {
			if (MenuHeight < top && MenuHeight < 140) {
				PlayVisorSound();
				MenuHeight += step;
				if (MenuHeight > top)
					MenuHeight = top;
				YOffset = MenuHeight * 0.001f;
				if (YOffset > 0.158f)
					YOffset = 0.158f;
			} else if (XOffset > 0.275f) {
				PlayVisorSound();
				XOffset -= 0.02f;
			}
			if (MenuHeight > top) {
				PlayVisorSound();
				MenuHeight -= step;
				if (MenuHeight < top)
					MenuHeight = top;
				YOffset = MenuHeight * 0.001f;
				if (YOffset > 0.158f)
					YOffset = 0.158f;
			}
		}
		// The model once at the top and once upside down at the bottom of the screen.
		TopViewport->Ortho(XOffset, XOffset + 0.65f, 0.0f, YOffset, -1.0f, 1.0f);
		TopViewport->SetWindow(0, 0, gfxPipeline::m_iWidth, MenuHeight, 0.0f, 1.0f);
		gfxPipeline::SetViewport(TopViewport);
		Model->Draw(Model->Shaders, 0);
		BottomViewport->Ortho(XOffset + 0.65f, XOffset, YOffset, 0.0f, -1.0f, 1.0f);
		BottomViewport->SetWindow(0, gfxPipeline::m_iHeight - MenuHeight, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0.0f, 1.0f);
		gfxPipeline::SetViewport(BottomViewport);
		Model->Draw(Model->Shaders, 0);
		gfxPipeline::SetViewport(viewport);
	}
}

// 0x0049C0C0
mcPopup::mcPopup()
	: Heading(0), RegularTextColor(0.5f, 0.5f, 0.5f, 1.0f), SelectedTextColor(0.0f, 1.0f, 0.0f, 1.0f),
	  SelectedTextFadedOutColor(0.0f, 0.0f, 0.0f, 1.0f), HeadingColor(1.0f, 1.0f, 1.0f, 1.0f), Scale(1.0f, 1.0f), HeadingSpacing(10),
	  NumColumns(1), ColumnSpacing(10), Used(false), Unknown488(true), FixedWidth(false), Previous(0), Next(0), Font(0), BlinkTime(0.0f),
	  TextOffsetY(0), Background(0), BackgroundX(0), BackgroundY(0), BackgroundWidth(-1), BackgroundHeight(-1)
{
	int i;
	memset(TextOwned, 0, sizeof(TextOwned));
	Reset();
	ItemSound = NEW sndControl("HUD:locked");
	ItemSound->SetGroup(AUDIOMGR->PauseGroup);
	VisorSound = NEW sndControl("HUD:visor");
	VisorSound->SetGroup(AUDIOMGR->PauseGroup);
	TopViewport = gfxPipeline::CreateViewport();
	BottomViewport = gfxPipeline::CreateViewport();
	RepeatTime = 0.0f;
	MenuHeight = 40;
	XOffset = 0.35f;
	YOffset = 0.075f;
	UseModelTexture = false;
	ModelShader = 0;
	Model = gfxGetModel("model", "pausemenu", 0, 0x112);
	for (i = 0; i < Model->ShaderCount; i++) {
		gfxShader **shaders = Model->Shaders;
		if (shaders[i]->Texture0) {
			ModelTexture = shaders[i]->Texture0;
			ModelShader = shaders[i];
		}
	}
	BorderTexture = gfxGetTexture("pausebordertrans", true, false);
	for (i = 0; i < MaxItems; i++) {
		ItemTeams[i] = 0;
		ItemTypes[i] = ITEM_BUTTON;
	}
	for (i = 0; i < MaxColumns; i++) {
		TextureOffsets[i] = 0;
		MinColumnWidths[i] = 0;
	}
	Flags = 0;
	Unknown04 = false;
	Kind = KIND_NONE;
}
