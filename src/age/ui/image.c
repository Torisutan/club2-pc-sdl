// The file name is in the exe, next to the allocations. The names of the methods are ours, except LoadData.
#include "ui/image.h"
#include "ui/base.h"
#include "ui/string.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "text/language.h"
#include "vector/mathutil.h"
#include <float.h>


// #line gives an allocation its original line number, which the exe holds.

uiString *uiImage::Folder;

// 0x00565010
uiImageBase::uiImageBase(const char *name, int x, int y, int priority, int unused, const uiRef<uiMaster> &master)
	: uiVisualWithBlendColor(name, x, y, master), Translated(false)
{
	AddToMaster(priority);
}

// 0x00565050
bool uiImageBase::GetDataSize(int &width, int &height)
{
	return GetDisplaySize(width, height);
}

// 0x005650A0
void uiImageBase::Set(const char *name)
{
	if (name)
		LoadData(name);
}

// 0x005650C0
void uiImage::InitClass()
{
#line 198
	Folder = NEW uiString(0);
}

// 0x00565100
void uiImage::KillClass()
{
	delete Folder;
	Folder = 0;
}

// 0x00565120
void uiImage::Play(int what)
{
	if (what == PlayForwards)
		State = StartForwards;
	else if (what == PlayBackwards)
		State = StartBackwards;
}

// 0x00565150
void uiImage::SetDisplaySize(int width, int height)
{
	DisplayWidth = width;
	DisplayHeight = height;
}

// 0x00565170
void uiImage::FileIO(datParser &parser)
{
	uiVisualWithBlendColor::FileIO(parser);
	char name[160];
	formatf(name, sizeof(name), "%s.DisplayWidth", Name->Get());
	parser.AddValue(name, &DisplayWidth);
	formatf(name, sizeof(name), "%s.DisplayHeight", Name->Get());
	parser.AddValue(name, &DisplayHeight);
}

// 0x00565200
bool uiImage::HasData()
{
	return Frames.size() != 0;
}

// 0x00565230
void uiImage::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		switch (event) {
		case uiImagePlay:
			Play(PlayForwards);
			break;
		default:
			uiVisualWithBlendColor::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiVisualWithBlendColor::HandleEvent(sender, event, data);
}

// 0x00565260
void uiImage::Update()
{
	uiWidget::Update();
	if (!IsActive())
		return;

	int frame;
	float time;
	int count = Frames.size();
	switch (State) {
	case StartForwards:
		StartTime = uiBase::GetTime();
		State = Playing;
		time = 0.0f;
		frame = 0;
		SendEvent(uiImageStarted, 0);
		break;
	case StartBackwards:
		StartTime = uiBase::GetTime() - (count / Max(FramesPerSecond, 0.00001f) - FLT_MIN);
		State = Playing;
		time = 0.0f;
		frame = count - 1;
		SendEvent(uiImageStarted, 0);
		break;
	case Playing:
		time = uiBase::GetTime() - StartTime;
		switch (Mode) {
		case Repeat:
		case RepeatToo:
			if (count > 0) {
				if (time >= 0.0f)
					frame = (int)(time * FramesPerSecond) % count;
				else
					frame = count - (int)(-1.0f * (time * FramesPerSecond)) % count - 1;
				if ((int)(time * FramesPerSecond / count) != (int)(Time * FramesPerSecond / count))
					SendEvent(uiImageRepeated, 0);
			} else
				frame = 0;
			break;
		case Once:
		case OnceToo: {
			frame = (int)(Max(FramesPerSecond, 0.00001f) * time);
			int before = frame;
			frame = Clamp(frame, 0, count - 1);
			if (before != frame) {
				State = Ended;
				SendEvent(uiImageEnded, 0);
			}
			break;
		}
		default:
			frame = 0;
			break;
		}
		break;
	default:
		time = Time;
		frame = Frame;
		break;
	}
	Frame = frame;
	Time = time;
}

// 0x00565580
void uiImageBase::MakePath(char *path, int size, const char *folder, const char *name)
{
	const char *language;
	const char *separator;
	if (Translated) {
		int code, flagsMask;
		uiBase::Get()->GetLanguage(code, flagsMask);
		language = txtLanguage::GetCode(code);
		separator = "/";
	} else {
		language = "";
		separator = "";
	}
	formatf(path, size, "%s%s%s%s", folder, language, separator, name);
}

// 0x00565600
void uiImage::Draw()
{
	if (IsActive() && Visible && Frames.size() != 0) {
		gfxTexture *texture = Frames[Frame];
		if (texture) {
			int width = DisplayWidth == -1 ? texture->Width : DisplayWidth;
			int height = DisplayHeight == -1 ? texture->Height : DisplayHeight;
			gfxRenderState::SetTexture(texture);
			gfxDrawRect(X, Y, X + width, Y + height, 0, texture->Height, texture->Width, 0, PackColor(BlendColor), 1, 0, 0);
		}
	}
}

// 0x005656D0
bool uiImage::GetDisplaySize(int &width, int &height)
{
	if (Frames.size() != 0) {
		gfxTexture *texture = Frames[Frame];
		if (texture) {
			width = DisplayWidth == -1 ? texture->Width : DisplayWidth;
			height = DisplayHeight == -1 ? texture->Height : DisplayHeight;
			return true;
		}
	}
	width = DisplayWidth;
	height = DisplayHeight;
	if (DisplayWidth == -1 || DisplayHeight == -1)
		return false;
	return true;
}

// 0x00565750
bool uiImage::GetDataSize(int &width, int &height)
{
	if (Frames.size() != 0) {
		gfxTexture *texture = Frames[Frame];
		if (texture) {
			width = texture->Width;
			height = texture->Height;
			return true;
		}
	}
	return false;
}

// 0x00565860
void uiImage::FreeData()
{
	while (Frames.begin() != Frames.end()) {
		gfxReleaseTexture(Frames.back());
		Frames.pop_back();
	}
}

// 0x005658B0
uiImage::~uiImage()
{
	FreeData();
}

// 0x00565C10
uiImage::uiImage(const char *name, const char *file, int x, int y, int priority, int unused, const uiRef<uiMaster> &master)
	: uiImageBase(name, x, y, priority, unused, master), FramesPerSecond(30.0f), StartTime(0.0f), State(StartForwards), Mode(0), Frame(0),
	  Time(0.0f), DisplayWidth(-1), DisplayHeight(-1)
{
	Set(file);
}

// 0x00565D10
bool uiImage::LoadData(const char *name)
{
	FreeData();
	char path[256];
	MakePath(path, sizeof(path), Folder->Get(), name);
	gfxTexture *texture = gfxGetTexture(path, false, true);
	if (texture) {
		Frames.push_back(texture);
		return true;
	}

	char frame[256];
	int number = 1;
	formatf(frame, sizeof(frame), "%s-%04d", path, 0);
	texture = gfxGetTexture(frame, false, true);
	if (texture)
		Frames.push_back(texture);
	formatf(frame, sizeof(frame), "%s-%04d", path, 1);
	while ((texture = gfxGetTexture(frame, false, true)) != 0) {
		Frames.push_back(texture);
		number++;
		formatf(frame, sizeof(frame), "%s-%04d", path, number);
	}
	if (Frames.begin() == Frames.end()) {
		Warningf("uiImage::LoadData: no texture or movie found: >%s<", path);
		return false;
	}
	return true;
}
