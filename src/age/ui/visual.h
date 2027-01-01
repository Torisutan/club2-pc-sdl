// The file name, uiVisual and uiVisualWithBlendColor are in the exe. Every other name here is ours.
#ifndef UI_VISUAL_H
#define UI_VISUAL_H

#include "core/new.h"
#include "ui/widget.h"
#include "vector/vector4.h"

enum {
	uiVisualSetPosition = uiCommand | 1000,
	uiVisualShow = uiCommand | 1020,
	uiVisualHide = uiCommand | 1021,
	uiVisualSetBlendColor = uiCommand | 1500,
	uiVisualPositionSet = uiNotice | 1000,
	uiVisualShown = uiNotice | 1020,
	uiVisualHidden = uiNotice | 1021,
	uiVisualBlendColorSet = uiNotice | 1500
};

class uiPositionEventData : public uiEventData {
public:
	uiPositionEventData() { X = 0; Y = 0; }

#line 55 "..\\ui/visual.h"
	virtual datRef<uiEventData> New() { return NEW uiPositionEventData; }

	int X;                               // +0x08
	int Y;                               // +0x0C
};

class uiBlendColorEventData : public uiEventData {
public:
	uiBlendColorEventData() : Color(1.0f, 1.0f, 1.0f, 1.0f) {}

#line 123 "..\\ui/visual.h"
	virtual datRef<uiEventData> New() { return NEW uiBlendColorEventData; }

	Vector4 Color;                       // +0x08
};

// A widget that can be seen.
class uiVisual : public uiWidget {
public:
	uiVisual(const char *name, int x, int y, const uiRef<uiMaster> &master);
	~uiVisual();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiVisual"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiVisual", name)) return true; return uiWidget::IsClass(name); }

	virtual void SetPosition(int x, int y);
	virtual void SetPosition(const datRef<uiEventData> &data);
	virtual void SetVisible(bool visible);
	virtual bool IsVisible();

	int GetX() const { return X; }
	int GetY() const { return Y; }

protected:
	void CreateData();

	bool Visible;                        // +0x48
	int X;                               // +0x4C
	int Y;                               // +0x50
	datRef<uiPositionEventData> PositionData;              // +0x54, sent with the events
};

// A visual with a color that the color of the picture or the text is multiplied by. The second parameter of the methods has no
// use here. uiText hands it on.
class uiVisualWithBlendColor : public uiVisual {
public:
	uiVisualWithBlendColor(const char *name, int x, int y, const uiRef<uiMaster> &master);
	~uiVisualWithBlendColor();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiVisualWithBlendColor"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiVisualWithBlendColor", name)) return true; return uiVisual::IsClass(name); }

	virtual void SetBlendColor(unsigned int argb, int item);
	virtual void SetBlendColor(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha, int item);
	virtual void SetBlendColor(const Vector4 &color, int item);
	virtual void SetBlendColor(const datRef<uiEventData> &data, int item);

protected:
	Vector4 BlendColor;                  // +0x58
	datRef<uiBlendColorEventData> BlendColorData;          // +0x68
};

#endif
