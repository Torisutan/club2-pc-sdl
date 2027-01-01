// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/visual.h"
#include "ui/string.h"
#include "core/output.h"
#include "data/parser.h"
#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow


// #line gives an allocation its original line number, which the exe holds.

// 0x005628D0
bool uiVisual::IsVisible()
{
	return Visible;
}

// 0x005628E0
void uiVisual::FileIO(datParser &parser)
{
	char name[160];
	formatf(name, sizeof(name), "%s.PosX", Name->Get());
	parser.AddValue(name, &X);
	formatf(name, sizeof(name), "%s.PosY", Name->Get());
	parser.AddValue(name, &Y);
}


// 0x00562970
void uiVisualWithBlendColor::SetBlendColor(unsigned int argb, int item)
{
	Vector4 color;
	color.x = LOBYTE(HIWORD(argb)) / 255.0f;
	color.y = HIBYTE(LOWORD(argb)) / 255.0f;
	color.z = LOBYTE(LOWORD(argb)) / 255.0f;
	color.w = HIBYTE(HIWORD(argb)) / 255.0f;
	SetBlendColor(color, item);
}

// 0x005629F0
void uiVisualWithBlendColor::SetBlendColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, int item)
{
	Vector4 color;
	color.x = red / 255.0f;
	color.y = green / 255.0f;
	color.z = blue / 255.0f;
	color.w = alpha / 255.0f;
	SetBlendColor(color, item);
}

// 0x00562A70
void uiVisualWithBlendColor::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	char name[160];
	formatf(name, sizeof(name), "%s.BlendColor", Name->Get());
	parser.AddValue(name, &BlendColor);
}

// 0x00562B80
uiVisual::~uiVisual()
{
}


template <class T> inline void CheckReferences(datRef<T> data) {}

inline void SetXY(uiPositionEventData *data, int x, int y) { data->X = x; data->Y = y; }

// 0x00562C30
void uiVisual::SetPosition(int x, int y)
{
	SetXY(&*PositionData, x, y);
	CheckReferences(PositionData);
	SetPosition(datRef<uiEventData>(PositionData));
	CheckReferences(PositionData);
}

// 0x00562CA0
void uiVisual::SetPosition(const datRef<uiEventData> &data)
{
	if (X != static_cast<uiPositionEventData &>(*data).X || Y != static_cast<uiPositionEventData &>(*data).Y) {
		X = static_cast<uiPositionEventData &>(*data).X;
		Y = static_cast<uiPositionEventData &>(*data).Y;
		SendEvent(uiVisualPositionSet, data);
	}
}

// 0x00562CE0
void uiVisual::SetVisible(bool visible)
{
	if (visible != Visible) {
		Visible = visible;
		if (visible)
			SendEvent(uiVisualShown, 0);
		else
			SendEvent(uiVisualHidden, 0);
	}
}

// 0x00562D40
uiVisualWithBlendColor::~uiVisualWithBlendColor()
{
}


// 0x00562DA0
void uiVisualWithBlendColor::SetBlendColor(const Vector4 &color, int item)
{
	CheckReferences(BlendColorData);
	BlendColorData->Color = color;
	SetBlendColor(datRef<uiEventData>(BlendColorData), item);
	CheckReferences(BlendColorData);
}

// 0x00562E30
void uiVisualWithBlendColor::SetBlendColor(const datRef<uiEventData> &data, int item)
{
	if (!BlendColor.IsEqual(static_cast<uiBlendColorEventData &>(*data).Color)) {
		BlendColor = static_cast<uiBlendColorEventData &>(*data).Color;
		SendEvent(uiVisualBlendColorSet, data);
	}
}

// 0x00562EC0
void uiVisual::CreateData()
{
#line 36
	PositionData = NEW uiPositionEventData;
	SetFileFromMaster(true);
}

// 0x00562F30
void uiVisual::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiVisualSetPosition:
			if (object)
				SetPosition(object);
			break;
		case uiVisualShow:
			SetVisible(true);
			break;
		case uiVisualHide:
			SetVisible(false);
			break;
		default:
			uiWidget::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiWidget::HandleEvent(sender, event, data);
}

// 0x00562FF0
void uiVisualWithBlendColor::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiVisualSetBlendColor:
			if (object)
				SetBlendColor(object, 0);
			break;
		default:
			uiVisual::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiVisual::HandleEvent(sender, event, data);
}

// 0x00563070
uiVisual::uiVisual(const char *name, int x, int y, const uiRef<uiMaster> &master)
	: uiWidget(name, master, true, true), Visible(true), X(x), Y(y)
{
	CreateData();
}

// 0x005630C0
uiVisualWithBlendColor::uiVisualWithBlendColor(const char *name, int x, int y, const uiRef<uiMaster> &master)
	: uiVisual(name, x, y, master), BlendColor(1.0f, 1.0f, 1.0f, 1.0f)
{
#line 277
	BlendColorData = NEW uiBlendColorEventData;
}
