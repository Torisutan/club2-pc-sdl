// The file name is ours. The code is between smoke.c and windowedrendering.c in the exe.
#include "mcui/background.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"


static const char *ColorNames[mcUiBackground::NumColors] = {
	"background", "window_border", "title_upper_left", "title_upper_right", "title_lower_left", "title_lower_right"
};

// 0x0045F960
void mcUiBackground::CreateWidgets()
{
	TitleBar = gfxGetTexture("ui_pc_titlebar", false, false);
	TitleBarOutline = gfxGetTexture("ui_pc_titlebaroutline", false, false);
	TitleBarLogo = gfxGetTexture("ui_pc_titlebar_logo", false, false);
	Picture = gfxGetTexture("ui_pc_bkgimage", false, false);
}

// 0x0045F9C0
void mcUiBackground::DeleteWidgets()
{
	if (TitleBar) {
		gfxReleaseTexture(TitleBar);
		TitleBar = 0;
	}
	if (TitleBarOutline) {
		gfxReleaseTexture(TitleBarOutline);
		TitleBarOutline = 0;
	}
	if (TitleBarLogo) {
		gfxReleaseTexture(TitleBarLogo);
		TitleBarLogo = 0;
	}
	if (Picture) {
		gfxReleaseTexture(Picture);
		Picture = 0;
	}
}

// 0x0045FA30
void mcUiBackground::SetWindow(int x, int y, int width, int height)
{
	X = x;
	Y = y;
	Width = width;
	Height = height;
}

// 0x0045FA50
void mcUiBackground::DrawBox(int x, int y, int width, int height, gfxTexture *texture, const Vector4 &upperLeft, const Vector4 &upperRight,
	const Vector4 &lowerLeft, const Vector4 &lowerRight)
{
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(gfxPipeline::VP);
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetTexture(texture);
	if (texture) {
		gfxRenderState::SetCull(gfxCullNone);
		vglBegin(gfxTriangleStrip, 4);
		vglTexCoord2f(0.0f, 1.0f);
		vglColor(upperLeft);
		vglVertex2i(x, y);
		vglTexCoord2f(1.0f, 1.0f);
		vglColor(upperRight);
		vglVertex2i(x + width - 1, y);
		vglTexCoord2f(0.0f, 0.0f);
		vglColor(lowerLeft);
		vglVertex2i(x, y + height - 1);
		vglTexCoord2f(1.0f, 0.0f);
		vglColor(lowerRight);
		vglVertex2i(x + width - 1, y + height - 1);
		vglEnd();
	} else {
		vglBegin(gfxLineStrip, 5);
		vglColor(upperLeft);
		vglVertex2i(x, y);
		vglColor(upperRight);
		vglVertex2i(x + width - 1, y);
		vglColor(lowerRight);
		vglVertex2i(x + width - 1, y + height - 1);
		vglColor(lowerLeft);
		vglVertex2i(x, y + height - 1);
		vglColor(upperLeft);
		vglVertex2i(x, y);
		vglEnd();
	}
	gfxPipeline::SetViewport(lastViewport);
}

// 0x0045FDF0
void mcUiBackground::SetColor(int color, const Vector4 &value)
{
	Colors[color] = value;
}

// 0x0045FE20
void mcUiBackground::FileIO(datParser &parser)
{
	uiGroup::FileIO(parser);
	if (ColorsTuned) {
		for (int i = 0; i < NumColors; i++) {
			char name[100];
			formatf(name, sizeof(name), "Color.%s", ColorNames[i]);
			parser.AddValue(name, &Colors[i]);
		}
	}
}

// 0x0045FE90
mcUiBackground::mcUiBackground(const char *name, int priority, const uiRef<uiMaster> &master) : uiGroup(name, priority, master)
{
	X = 0;
	Y = 100;
	Width = 512;
	Height = 512;
	ColorsTuned = true;
	TitleBar = 0;
	TitleBarOutline = 0;
	TitleBarLogo = 0;
	Picture = 0;
	for (int i = 0; i < NumColors; i++)
		Colors[i].Set(1.0f);
}

// 0x0045FF70
mcUiBackground::~mcUiBackground()
{
	DeleteWidgets();
}

// 0x0045FF90
void mcUiBackground::DrawBox(int x, int y, int width, int height, Vector4 color, gfxTexture *texture)
{
	DrawBox(x, y, width, height, texture, color, color, color, color);
}

// 0x0045FFD0
void mcUiBackground::Draw()
{
	uiGroup::Draw();
	if (!IsActive())
		return;

	// The picture covers the whole screen and keeps its shape.
	int screenWidth = gfxPipeline::m_iWidth;
	int screenHeight = gfxPipeline::m_iHeight;
	int width, height;
	if (screenWidth * 3 < screenHeight * 4) {
		height = screenHeight;
		width = screenHeight * 4 / 3;
	} else {
		width = screenWidth;
		height = screenWidth * 3 / 4;
	}
	if (Picture)
		DrawBox(0, 0, width, height, Colors[ColorBackground], Picture);

	if (TitleBar && screenHeight >= 600) {
		int titleWidth = Width;
		int titleHeight = (int)((float)titleWidth / TitleBar->Width * TitleBar->Height);
		int x = X;
		int y = Y - titleHeight - 5;
		if (TitleBarOutline)
			DrawBox(x - 1, y - 1, titleWidth + 2, titleHeight + 2, Colors[ColorWindowBorder], TitleBarOutline);
		DrawBox(x, y, titleWidth, titleHeight, TitleBar, Colors[ColorTitleUpperLeft], Colors[ColorTitleUpperRight],
			Colors[ColorTitleLowerLeft], Colors[ColorTitleLowerRight]);
		if (TitleBarLogo)
			DrawBox(x, y, titleWidth, titleHeight, Vector4(1.0f, 1.0f, 1.0f, 1.0f), TitleBarLogo);
	}
	DrawBox(X - 1, Y - 1, Width + 2, Height + 2, Colors[ColorWindowBorder], 0);
}
