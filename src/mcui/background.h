// The class name is in the exe, and the names of the colors as keys of the tuning file. The file name and the other names are ours.
#ifndef MCUI_BACKGROUND_H
#define MCUI_BACKGROUND_H

#include "ui/group.h"
#include "vector/vector4.h"

class gfxTexture;

// The picture behind the menus.
class mcUiBackground : public uiGroup {
public:
	enum { ColorBackground, ColorWindowBorder, ColorTitleUpperLeft, ColorTitleUpperRight, ColorTitleLowerLeft, ColorTitleLowerRight, NumColors };

	mcUiBackground(const char *name, int priority, const uiRef<uiMaster> &master = 0);	// 0x0045FE90
	~mcUiBackground();

	virtual void Draw();
	virtual void FileIO(datParser &parser);

	virtual const char *GetClassName() { return "mcUiBackground"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiBackground", name)) return true; return uiGroup::IsClass(name); }

	void SetWindow(int x, int y, int width, int height); // 0x0045FA30

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

public:
	virtual void SetColor(int color, const Vector4 &value);

private:
	// A rectangle of one color, or with one at each corner. Without a texture only its border is drawn.
	void DrawBox(int x, int y, int width, int height, Vector4 color, gfxTexture *texture);
	void DrawBox(int x, int y, int width, int height, gfxTexture *texture, const Vector4 &upperLeft, const Vector4 &upperRight,
		const Vector4 &lowerLeft, const Vector4 &lowerRight);

	int X;                                               // +0x50
	int Y;                                               // +0x54
	int Width;                                           // +0x58
	int Height;                                          // +0x5C
	Vector4 Colors[NumColors];                           // +0x60

protected:
	bool ColorsTuned;                                    // +0xC0, the colors are in the tuning file

private:
	gfxTexture *TitleBar;                                // +0xC4
	gfxTexture *TitleBarOutline;                         // +0xC8
	gfxTexture *TitleBarLogo;                            // +0xCC
	gfxTexture *Picture;                                 // +0xD0
};

#endif
