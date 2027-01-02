// The file name, uiImageBase, uiImage and LoadData are in the exe. Every other name here is ours.
#ifndef UI_IMAGE_H
#define UI_IMAGE_H

#include "ui/visual.h"
#include <vector>

class gfxTexture;
class uiString;

enum : unsigned int {
	uiImagePlay = uiCommand | 2000,
	uiImageStarted = uiNotice | 2000,
	uiImageEnded = uiNotice | 2010,
	uiImageRepeated = uiNotice | 2020
};

class uiImageBase : public uiVisualWithBlendColor {
public:
	uiImageBase(const char *name, int x, int y, int priority, int unused, const uiRef<uiMaster> &master);

	virtual const char *GetClassName() { return "uiImageBase"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiImageBase", name)) return true; return uiVisualWithBlendColor::IsClass(name); }

	virtual bool LoadData(const char *name) = 0;
	virtual void FreeData() = 0;
	virtual bool GetDisplaySize(int &width, int &height) = 0;
	virtual bool GetDataSize(int &width, int &height);
	virtual bool HasData() = 0;

	void Set(const char *name);

protected:
	void MakePath(char *path, int size, const char *folder, const char *name);

	bool Translated;                     // +0x6C, the pictures of each language have a folder of their own
};

// A picture, or several that are shown one after the other.
class uiImage : public uiImageBase {
public:
	enum { PlayForwards = -10, PlayBackwards = -9 };

	uiImage(const char *name, const char *file, int x, int y, int priority, int unused, const uiRef<uiMaster> &master);
	~uiImage();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiImage"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiImage", name)) return true; return uiImageBase::IsClass(name); }

	virtual bool LoadData(const char *name);
	virtual void FreeData();
	virtual bool GetDisplaySize(int &width, int &height);
	virtual bool GetDataSize(int &width, int &height);
	virtual bool HasData();

	void Play(int what);
	void SetDisplaySize(int width, int height);

	static void InitClass();
	static void KillClass();

private:
	enum { StartForwards, StartBackwards, Playing, Ended };
	enum { Repeat, RepeatToo, Once, OnceToo };             // the exe treats two pairs alike

	std::vector<gfxTexture *> Frames;    // +0x70
	float FramesPerSecond;               // +0x80
	float StartTime;                     // +0x84
	int State;                           // +0x88
	int Mode;                            // +0x8C
	int Frame;                           // +0x90
	float Time;                          // +0x94, since StartTime
	int DisplayWidth;                    // +0x98, -1 for that of the texture
	int DisplayHeight;                   // +0x9C

	static uiString *Folder;
};

#endif
