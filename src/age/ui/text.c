// The file name is ours: the exe has only that of the header. The names of the methods are ours.
#include "ui/text.h"
#include "ui/string.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/color.h"


// 0x00563160
uiText::~uiText()
{
}

// 0x005631B0
void uiText::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	uiVisualWithBlendColor::HandleEvent(sender, event, data);
}

// 0x005631C0
void uiText::Update()
{
	uiWidget::Update();
	if (IsActive()) {
		Format.X = 0;
		Format.Y = 0;
		Format.Color = PackColor(BlendColor);
	}
}

// 0x005631F0
void uiText::SetFixedWidth(bool on)
{
	if (on)
		Format.Flags |= txtFormat::FIXED_WIDTH;
	else
		Format.Flags &= ~txtFormat::FIXED_WIDTH;
}

// 0x00563220
void uiText::SetCharacterWidth(int width)
{
	Format.FixedWidth = width;
}

// 0x00563230
void uiText::SetShadow(bool on)
{
	Shadow = on;
}

// 0x00563240
void uiText::SetShadowOffset(int x, int y)
{
	ShadowOffsetX = x;
	ShadowOffsetY = y;
}

// 0x00563260
void uiText::GetTextSize(int &width, int &height)
{
}

// 0x00563270
void uiText::UpdateFormat()
{
	Format.Bottom = Height - 1;
	Format.Right = Width - 1;
	Format.SetScale(ScaleX, ScaleY);
	switch (Alignment) {
	case AlignCenter:
		Format.Flags = (Format.Flags & ~(txtFormat::LEFT | txtFormat::RIGHT)) | txtFormat::CENTER;
		break;
	case AlignLeft:
		Format.Flags = (Format.Flags & ~(txtFormat::CENTER | txtFormat::RIGHT)) | txtFormat::LEFT;
		break;
	case AlignRight:
		Format.Flags = (Format.Flags & ~(txtFormat::CENTER | txtFormat::LEFT)) | txtFormat::RIGHT;
		break;
	}
}

// 0x005632E0
void uiText::FileIO(datParser &parser)
{
	uiVisualWithBlendColor::FileIO(parser);
	char name[160];
	formatf(name, sizeof(name), "%s.BBoxWidth", Name->Get());
	parser.AddValue(name, &Width);
	formatf(name, sizeof(name), "%s.BBoxHeight", Name->Get());
	parser.AddValue(name, &Height);
	formatf(name, sizeof(name), "%s.Alignment", Name->Get());
	parser.AddValue(name, &Alignment);
	formatf(name, sizeof(name), "%s.ScaleX", Name->Get());
	parser.AddValue(name, &ScaleX);
	formatf(name, sizeof(name), "%s.ScaleY", Name->Get());
	parser.AddValue(name, &ScaleY);
	formatf(name, sizeof(name), "%s.EnableShadow", Name->Get());
	parser.AddValue(name, &Shadow);
	formatf(name, sizeof(name), "%s.ShadowOffsetX", Name->Get());
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "%s.ShadowOffsetY", Name->Get());
	parser.AddValue(name, &ShadowOffsetY);
	formatf(name, sizeof(name), "%s.ShadowColor", Name->Get());
	parser.AddValue(name, &ShadowColor);
}

// 0x00563520
void uiText::Start(int priority)
{
	AddToMaster(priority);
	Format.Flags |= txtFormat::WORD_WRAP;
	Format.Top = 0;
	Format.Left = 0;
	UpdateFormat();
}

// 0x00563550
void uiText::AfterLoad()
{
	UpdateFormat();
}

// 0x00563560
void uiText::SetBox(int width, int height)
{
	Width = width;
	Height = height;
	UpdateFormat();
}

// 0x00563580
void uiText::SetBoxCorner(int right, int bottom)
{
	Width = right - X + 1;
	Height = bottom - Y + 1;
	UpdateFormat();
}

// 0x005635B0
void uiText::SetAlignment(int alignment)
{
	Alignment = alignment;
	UpdateFormat();
}

// 0x005635D0
void uiText::SetShadowColor(const datRef<uiEventData> &data, int item)
{
	if (!ShadowColor.IsEqual(static_cast<uiBlendColorEventData &>(*data).Color)) {
		ShadowColor = static_cast<uiBlendColorEventData &>(*data).Color;
		SendEvent(uiTextShadowColorSet, data);
	}
}

// 0x00563660
void uiText::SetScale(float x, float y)
{
	ScaleX = x;
	ScaleY = y;
	UpdateFormat();
}

// 0x00563680
uiText::uiText(const char *name, int x, int y, int priority, const uiRef<uiMaster> &master)
	: uiVisualWithBlendColor(name, x, y, master)
{
	Width = 2001;
	Height = 2001;
	Shadow = false;
	Alignment = AlignLeft;
	ShadowColor.Set(0.0f, 0.0f, 0.0f, 0.5f);
	ShadowOffsetX = 3;
	ShadowOffsetY = 3;
	ScaleX = 1.0f;
	ScaleY = 1.0f;
	Start(priority);
}
