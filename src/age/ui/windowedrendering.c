// The file name is ours. The code is between that of mcUiBackground and listmenu.c in the exe.
#include "ui/windowedrendering.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcui/mouse.h"


// 0x00460190
uiWindowedRendering::uiWindowedRendering(const char *name, int priority, const uiRef<uiMaster> &master) : uiMaster(name, master, true)
{
	X = 0;
	Y = 0;
	Width = 512;
	Height = 512;
	TextureWidth = -1;
	TextureHeight = -1;
	Texture = 0;
	DepthTexture = 0;
	AddToMaster(priority);
	SetTuned(false);
	SetFileFromMaster(true);
}

// 0x004602A0
uiWindowedRendering::~uiWindowedRendering()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	if (DepthTexture)
		gfxReleaseTexture(DepthTexture);
}

// 0x004602E0
void uiWindowedRendering::SetPosition(int x, int y)
{
	X = x;
	Y = y;
}

// 0x00460300
void uiWindowedRendering::SetSize(int width, int height)
{
	Width = width;
	Height = height;
}

// 0x00460320
void uiWindowedRendering::SetTextureSize(int width, int height)
{
	TextureWidth = width;
	TextureHeight = height;
}

// 0x00460340
void uiWindowedRendering::FileIO(datParser &parser)
{
	uiMaster::FileIO(parser);
}

// Rounds up to a power of two. The same code as that of mcRaceEditor, so LINK kept one of the two.
// 0x0040E720
int uiWindowedRendering::GetTextureSize(int size)
{
	if (size & (size - 1)) {
		int bits = 0;
		while (size > 0) {
			size >>= 1;
			bits++;
		}
		size = 1 << bits;
	}
	return size;
}

// 0x00460370
void uiWindowedRendering::Init()
{
	int width = GetTextureSize(TextureWidth);
	int height = GetTextureSize(TextureHeight);
	Texture = gfxCreateRenderTarget(width, height, 5, 0);
	Texture->SetTexEnv(Texture->TexEnv | 0x40000);
	if (width > gfxPipeline::m_iWidth || height > gfxPipeline::m_iHeight)
		DepthTexture = gfxCreateRenderTarget(width, height, 20, 0);
	uiMaster::Init();
}

// While the widgets are updated and drawn, the mouse has its position in the texture.
// 0x004603F0
void uiWindowedRendering::Update()
{
	datRef<mcUiMouse> mouse = mcUiMouse::Instance;
	int originX, originY;
	float scaleX, scaleY;
	mouse->GetOrigin(originX, originY);
	mouse->GetScale(scaleX, scaleY);
	mouse->SetOrigin(X, Y);
	mouse->SetScale((float)TextureWidth / Width, (float)TextureHeight / Height);
	uiMaster::Update();
	mouse->SetOrigin(originX, originY);
	mouse->SetScale(scaleX, scaleY);
}

// 0x004604A0
void uiWindowedRendering::Draw()
{
	if (IsActive()) {
		gfxBlendSet lastBlendSet = gfxRenderState::GetBlendSet();
		datRef<mcUiMouse> mouse = mcUiMouse::Instance;
		int originX, originY;
		float scaleX, scaleY;
		mouse->GetOrigin(originX, originY);
		mouse->GetScale(scaleX, scaleY);
		mouse->SetOrigin(X, Y);
		mouse->SetScale((float)TextureWidth / Width, (float)TextureHeight / Height);

		gfxPipeline::SetRenderTarget(Texture, DepthTexture, 0);
		gfxPipeline::SetViewport(gfxPipeline::VP);
		gfxPipeline::VP->SetWindow(0, 0, TextureWidth, TextureHeight, 0.0f, 1.0f);
		gfxRenderState::SetZTestEnable(false);
		gfxRenderState::SetZWriteEnable(false);
		gfxPipeline::Clear(gfxPipeline::CLEAR_COLOR, 0xff000000, 1.0f, 0);
		uiMaster::Draw();

		gfxPipeline::SetRenderTarget(0, 0, 0);
		gfxPipeline::VP->SetWindow(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0.0f, 1.0f);
		gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
		gfxRenderState::SetTexture(Texture);
		gfxDrawRect(X, Y, X + Width, Y + Height, 0, 0, TextureWidth, TextureHeight, 0xffffffff, 1, 0, 0.0f);
		gfxRenderState::SetBlendSet(lastBlendSet, 0x80);
		mouse->SetOrigin(originX, originY);
		mouse->SetScale(scaleX, scaleY);
	}
}
