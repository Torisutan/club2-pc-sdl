// The exe has the name dx9pipe.c (0x005F1170). It has the place of d3dpipe.obj in the Midtown Madness 2 linker map, where BeginFrame,
// Clear, ClearRect, Blit2D, BlitText, CopyBitmap, SetRenderTarget and the members m_ and OrthoVP come from. The others are our names.
#include "gfx/dx9pipe.h"
#include "gfx/bitmap.h"
#include "gfx/draw.h"
#include "gfx/image.h"
#include "gfx/loadimg.h"
#include "gfx/mipchain.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/update.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "gfx/vshaders.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/callback.h"
#include "data/regress.h"
#include "input/input.h"
#include "input/winpriv.h"
#include "vector/vector4.h"


D3DPRESENT_PARAMETERS presentationParameters;			// name from fireboyd78
int gfxPipeline::m_iScreenWidth;
int gfxCurrentMode;
IDirect3DSurface9 *gfxBackBuffer;
IDirect3DPixelShader9 *gfxPixelShader;
IDirect3DSurface9 *gfxDepthBuffer;
gfxCachedState gfxRenderStates[210];
int gfxPipeline::m_iScreenHeight;
DWORD gfxSamplerStates[8][14];
IDirect3DVertexShader9 *gfxVertexShader;
gfxAdapter *gfxAdapters;
DWORD gfxTextureStageStates[8][33];

// With frame blending each frame is drawn to a texture. These two change places at the end of each frame.
IDirect3DTexture9 *gfxFrameTexture;						// 0x0085ADC8
IDirect3DTexture9 *gfxLastFrameTexture;					// 0x0085ADCC

// Something in D3DPOOL_DEFAULT. It has to be released before IDirect3DDevice9::Reset and created again after it.
struct Resource {
	enum { DepthStencil = 1, Texture = 3, CubeTexture = 5, VertexBuffer, IndexBuffer };

	IUnknown **Object;                                   // +0x00, where the pointer to it is. 0 if this is free
	int Type;                                            // +0x04
	UINT Width, Height;                                  // +0x08
	UINT Levels;                                         // +0x10
	DWORD Usage;                                         // +0x14
	D3DFORMAT Format;                                    // +0x18
	D3DMULTISAMPLE_TYPE MultiSample;                     // +0x1C
	UINT Size;                                           // +0x20
	DWORD Fvf;                                           // +0x24
};

enum { MaxResources = 128 };
static Resource Resources[MaxResources];
static int AdapterCount;
static int GammaLevel;									// the brightness that the ramp of the screen was made for, 256 for all
const gfxTexture *gfxPipeline::m_RenderTarget;			// 0x00859B30
const gfxTexture *gfxPipeline::m_DepthTarget;			// 0x0085ADD0
float gfxPixelAspect = 1.0f;							// 0x0067502C
int gfxPipeline::FrameInterval = 1;						// 0x00675030
bool gfxHardwareOnly;									// 0x00858710
int gfxHasPixelShaders;									// 0x0085A9A0
int gfxFrameCount;										// 0x0085A1CC, our name
static int CurrentAdapter;
static D3DGAMMARAMP GammaRamp;							// for the full brightness
static bool HasHardwareVertices;						// the graphics card does at least a part of the work with vertices
static int ReadbackScale = 1;
unsigned int gfxMaxTextures;

extern IDirect3D9 *lpD3D9;								// 0x00858368, name from fireboyd78
extern datCallbackArray ResetCallbacks;

void gfxSetPresentationParameters();

// Name from the samples of the DirectX SDK.
#define SAFE_RELEASE(object) { if (object) { (object)->Release(); (object) = 0; } }

static inline DWORD FloatBits(float value) { return *(DWORD *)&value; }


// 0x005EF1F0
void gfxSetPresentationParameters()
{
	gfxPipeline::m_iScreenWidth = presentationParameters.BackBufferWidth = gfxPipeline::m_iWidth = gfxAdapters->Modes[gfxCurrentMode].Width;
	gfxPipeline::m_iScreenHeight = presentationParameters.BackBufferHeight = gfxPipeline::m_iHeight = gfxAdapters->Modes[gfxCurrentMode].Height;
	presentationParameters.BackBufferFormat = gfxAdapters->Modes[gfxCurrentMode].Depth == 16 ? D3DFMT_R5G6B5 : D3DFMT_A8R8G8B8;
	presentationParameters.BackBufferCount = 1;
	presentationParameters.MultiSampleType = D3DMULTISAMPLE_NONE;
	presentationParameters.MultiSampleQuality = 0;
	presentationParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
	presentationParameters.hDeviceWindow = 0;
	presentationParameters.Windowed = inWindow != 0;
	presentationParameters.EnableAutoDepthStencil = TRUE;
	presentationParameters.AutoDepthStencilFormat = gfxPipeline::m_ZDepth == 16 ? D3DFMT_D16 : D3DFMT_D24S8;
	presentationParameters.Flags = 0;
	presentationParameters.FullScreen_RefreshRateInHz = 0;
	if (inWindow)
		presentationParameters.PresentationInterval = gfxPipeline::FrameInterval ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
	else {
		presentationParameters.PresentationInterval = gfxPipeline::FrameInterval;
		if (!gfxPipeline::FrameInterval)
			presentationParameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
	}
}

// 0x005EF300
bool gfxPipeline::Begin()
{
	gfxRenderState::Default();
	VP = CreateViewport();
	VP->SetScreenOrtho();
	OrthoVP = CreateViewport();
	vglSetFormat(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1, 2, 1024);
	return true;
}

// 0x005EF340
HRESULT gfxCreateVertexDeclaration(const D3DVERTEXELEMENT9 *elements, IDirect3DVertexDeclaration9 **result)
{
	return lpD3DDevice->CreateVertexDeclaration(elements, result);
}

// 0x005EF360
HRESULT gfxCreateVertexShader(const DWORD *function, IDirect3DVertexShader9 **result)
{
	return lpD3DDevice->CreateVertexShader(function, result);
}

// 0x005EF380
int gfxReleaseShader(IUnknown *shader)
{
	return shader ? shader->Release() : 0;
}

// 0x005EF3A0
void gfxSetVertexShader(IDirect3DVertexShader9 *shader)
{
	if (shader != gfxVertexShader) {
		lpD3DDevice->SetVertexShader(shader);
		gfxVertexShader = shader;
	}
}

// 0x005EF3D0
HRESULT gfxCreatePixelShader(const DWORD *function, IDirect3DPixelShader9 **result)
{
	return lpD3DDevice->CreatePixelShader(function, result);
}

// 0x005EF3F0
HRESULT gfxSetPixelShader(IDirect3DPixelShader9 *shader)
{
	if (shader != gfxPixelShader) {
		gfxPixelShader = shader;
		return lpD3DDevice->SetPixelShader(shader);
	}
	return D3D_OK;
}

// 0x005EF420
void gfxPipeline::BeginFrame()
{
	lpD3DDevice->BeginScene();
	if (!m_RenderTarget) {
		ForceSetViewport(OrthoVP);
		gfxRenderState::Default();
	}
}

// 0x005EF450
void gfxPipeline::Clear(unsigned int flags, unsigned int color, float z, unsigned int stencil)
{
	if (flags) {
		if (m_ZDepth == 32)
			flags |= D3DCLEAR_STENCIL;
		lpD3DDevice->Clear(0, 0, flags, color, z, stencil);
	}
}

// 0x005EF490
void gfxPipeline::ClearRect(int x, int y, int width, int height, unsigned int color, float z)
{
	D3DRECT rect;
	rect.x1 = x;
	rect.x2 = x + width;
	rect.y1 = y;
	rect.y2 = y + height;
	lpD3DDevice->Clear(1, &rect, D3DCLEAR_TARGET, color, z, 0);
}

// 0x005EF4E0
void gfxPipeline::Blit2D(const Vector4 &position, const unsigned short *places, const unsigned char *texels, int count, unsigned int color)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float left = position.x - 0.5f;
	float top = position.y - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = position.z * 0.99999f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	while (count--) {
		vertices[0].X = left + places[0];
		vertices[0].Y = top + places[1];
		vertices[0].U = texels[0] * texelWidth;
		vertices[0].V = texels[1] * texelHeight;
		vertices[1].X = vertices[0].X;
		vertices[1].Y = vertices[0].Y + texels[3];
		vertices[1].U = vertices[0].U;
		vertices[1].V = (texels[1] + texels[3]) * texelHeight;
		vertices[2].X = vertices[0].X + texels[2];
		vertices[2].Y = vertices[0].Y;
		vertices[2].U = (texels[0] + texels[2]) * texelWidth;
		vertices[2].V = vertices[0].V;
		vertices[3].X = vertices[2].X;
		vertices[3].Y = vertices[1].Y;
		vertices[3].U = vertices[2].U;
		vertices[3].V = vertices[1].V;
		lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
		places += 2;
		texels += 4;
	}
	gfxRenderState::SetClipping(true);
}

// 0x005EF720
void gfxDrawRect(int left, int top, int right, int bottom, int textureLeft, int textureTop, int textureRight, int textureBottom,
	unsigned int color, int, int, float z)
{
	float texelWidth, texelHeight;
	float x = left - 0.5f;
	float y = top - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	else {
		texelWidth = gfxFrameTexelWidth;
		texelHeight = gfxFrameTexelHeight;
	}
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = z;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	vertices[0].X = x;
	vertices[0].Y = y;
	vertices[0].U = textureLeft * texelWidth;
	vertices[0].V = textureTop * texelHeight;
	vertices[1].X = vertices[0].X;
	vertices[1].Y = bottom - 0.5f;
	vertices[1].U = vertices[0].U;
	vertices[1].V = textureBottom * texelHeight;
	vertices[2].X = right - 0.5f;
	vertices[2].Y = vertices[0].Y;
	vertices[2].U = textureRight * texelWidth;
	vertices[2].V = vertices[0].V;
	vertices[3].X = vertices[2].X;
	vertices[3].Y = vertices[1].Y;
	vertices[3].U = vertices[2].U;
	vertices[3].V = vertices[1].V;
	lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
	gfxRenderState::SetClipping(true);
}

// 0x005EF900
void gfxPipeline::BlitText(const Vector4 &position, const short *places, const unsigned char *texels, int count, unsigned int color, bool smooth)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float left = position.x - 0.5f;
	float top = position.y - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	float insetLeft = 0.0f;
	float insetRight = 0.0f;
	if (smooth) {
		insetLeft = 0.5f;
		insetRight = 0.33f;
	}
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = position.z * 0.99999f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	while (count--) {
		float width = places[2] * (1.0f / 16.0f);
		float height = places[3] * (1.0f / 16.0f);
		vertices[0].X = places[0] * (1.0f / 16.0f) + left;
		vertices[0].Y = places[1] * (1.0f / 16.0f) + top;
		vertices[0].U = (texels[0] + insetLeft) * texelWidth;
		vertices[0].V = (texels[1] + insetLeft) * texelHeight;
		vertices[1].X = vertices[0].X;
		vertices[1].Y = vertices[0].Y + height;
		vertices[1].U = vertices[0].U;
		vertices[1].V = (texels[1] + texels[3] - insetRight) * texelHeight;
		vertices[2].X = vertices[0].X + width;
		vertices[2].Y = vertices[0].Y;
		vertices[2].U = (texels[0] + texels[2] - insetRight) * texelWidth;
		vertices[2].V = vertices[0].V;
		vertices[3].X = vertices[2].X;
		vertices[3].Y = vertices[1].Y;
		vertices[3].U = vertices[2].U;
		vertices[3].V = vertices[1].V;
		lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
		places += 4;
		texels += 4;
	}
	gfxRenderState::SetClipping(true);
}

// 0x005EFBA0
void gfxPipeline::CopyBitmap(int x, int y, gfxBitmap *bitmap)
{
	RECT source = { 0, 0, bitmap->Width, bitmap->Height };
	POINT dest = { x, y };
	if (gfxFrameTexture) {
		IDirect3DSurface9 *surface;
		gfxFrameTexture->GetSurfaceLevel(0, &surface);
		lpD3DDevice->UpdateSurface(bitmap->Surface, &source, surface, &dest);
		surface->Release();
	}
	else
		lpD3DDevice->UpdateSurface(bitmap->Surface, &source, gfxBackBuffer, &dest);
}

// 0x005EFC40
bool gfxPipeline::SetRenderTarget(const gfxTexture *target, const gfxTexture *depth, int)
{
	if (target) {
		IDirect3DTexture9 *texture = target->MipChain->Texture;
		IDirect3DSurface9 *surface = 0;
		texture->GetSurfaceLevel(0, &surface);
		IDirect3DSurface9 *depthSurface = gfxDepthBuffer;
		if (depth)
			depthSurface = (IDirect3DSurface9 *)depth->MipChain->Texture;
		lpD3DDevice->SetRenderTarget(0, surface);
		lpD3DDevice->SetDepthStencilSurface(depthSurface);
		surface->Release();
		m_iWidth = target->Width;
		m_fWidth = m_iWidth;
		m_iHeight = target->Height;
		m_fHeight = m_iHeight;
	}
	else {
		if (gfxFrameTexture) {
			IDirect3DSurface9 *surface;
			gfxFrameTexture->GetSurfaceLevel(0, &surface);
			lpD3DDevice->SetRenderTarget(0, surface);
			surface->Release();
		}
		else
			lpD3DDevice->SetRenderTarget(0, gfxBackBuffer);
		lpD3DDevice->SetDepthStencilSurface(gfxDepthBuffer);
		m_iWidth = m_iScreenWidth;
		m_fWidth = m_iScreenWidth;
		m_iHeight = m_iScreenHeight;
		m_fHeight = m_iScreenHeight;
	}
	m_RenderTarget = target;
	m_DepthTarget = depth;
	m_Viewport->ResetWindow();
	return true;
}

// 0x005EFD90
void gfxCopyFrameToScreen()
{
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	lpD3DDevice->SetTexture(0, gfxFrameTexture);
	gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
	gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
	gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
	lpD3DDevice->SetRenderTarget(0, gfxBackBuffer);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);

	float width = gfxPipeline::m_iWidth;
	float height = gfxPipeline::m_iHeight;
	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(gfxScreenVertex::Format);

	gfxScreenVertex vertices[4];
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = 0xFFFFFFFF;
	vertices[0].Specular = vertices[1].Specular = vertices[2].Specular = vertices[3].Specular = 0xFFFFFFFF;
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = 0.0f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].X = -0.5f;
	vertices[0].Y = -0.5f;
	vertices[0].U = 0.0f;
	vertices[0].V = 0.0f;
	vertices[1].X = -0.5f;
	vertices[1].Y = height - 0.5f;
	vertices[1].U = 0.0f;
	vertices[1].V = 1.0f;
	vertices[2].X = width - 0.5f;
	vertices[2].Y = -0.5f;
	vertices[2].U = 1.0f;
	vertices[2].V = 0.0f;
	vertices[3].X = width - 0.5f;
	vertices[3].Y = height - 0.5f;
	vertices[3].U = 1.0f;
	vertices[3].V = 1.0f;
	lpD3DDevice->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, vertices, sizeof(gfxScreenVertex));
	gfxRenderState::SetClipping(true);
	gfxPipeline::SetRenderTarget(0, 0, 0);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
}

// 0x005F0090
IDirect3DTexture9 *gfxGetFrameTexture()
{
	return gfxFrameTexture;
}

// 0x005F00A0
IDirect3DTexture9 *gfxGetLastFrameTexture()
{
	return gfxLastFrameTexture;
}

// 0x005F00B0
void gfxListModes(gfxAdapter *adapter)
{
	static const D3DFORMAT Formats[] = { D3DFMT_R5G6B5, D3DFMT_X8R8G8B8 };

	unsigned int count = 0;
	unsigned int i;
	for (i = 0; i < sizeof(Formats) / sizeof(Formats[0]); i++)
		count += lpD3D9->GetAdapterModeCount(adapter->Caps.AdapterOrdinal, Formats[i]);
#line 1216
	adapter->Modes = NEW gfxDisplayMode[count];
	adapter->ModeCount = 0;
	for (i = 0; i < sizeof(Formats) / sizeof(Formats[0]); i++) {
		count = lpD3D9->GetAdapterModeCount(adapter->Caps.AdapterOrdinal, Formats[i]);
		for (unsigned int j = 0; j < count; j++) {
			D3DDISPLAYMODE mode;
			lpD3D9->EnumAdapterModes(adapter->Caps.AdapterOrdinal, Formats[i], j, &mode);
			if (mode.Width < 640 || mode.Height < 480)
				continue;
			bool found = false;
			for (unsigned int k = 0; k < adapter->ModeCount; k++) {
				if (adapter->Modes[k].Width == mode.Width && adapter->Modes[k].Height == mode.Height && adapter->Modes[k].Format == mode.Format)
					found = true;
			}
			if (found)
				continue;
			adapter->Modes[adapter->ModeCount].Width = mode.Width;
			adapter->Modes[adapter->ModeCount].Height = mode.Height;
			switch (mode.Format) {
			case D3DFMT_R5G6B5:
			case D3DFMT_X1R5G5B5:
			case D3DFMT_A1R5G5B5:
				adapter->Modes[adapter->ModeCount].Depth = 16;
				break;
			case D3DFMT_A8R8G8B8:
			case D3DFMT_X8R8G8B8:
				adapter->Modes[adapter->ModeCount].Depth = 32;
				break;
			case D3DFMT_A2R10G10B10:
				adapter->Modes[adapter->ModeCount].Depth = 32;
				break;
			default:
				adapter->Modes[adapter->ModeCount].Depth = 0;
				break;
			}
			adapter->Modes[adapter->ModeCount].Format = mode.Format;
			adapter->ModeCount++;
		}
	}
}

// 0x005F02E0
int gfxGetModeCount(int adapter)
{
	return gfxAdapters[adapter].ModeCount;
}

// 0x005F0300
int gfxGetMode()
{
	return gfxCurrentMode;
}

// 0x005F0310
void gfxGetModeSize(int adapter, int mode, int &width, int &height, int &depth)
{
	gfxDisplayMode *&modes = gfxAdapters[adapter].Modes;
	width = modes[mode].Width;
	height = modes[mode].Height;
	depth = modes[mode].Depth;
}

// 0x005F0360
static void InitGammaRamp()
{
	for (int i = 0; i < 256; i++)
		GammaRamp.red[i] = GammaRamp.green[i] = GammaRamp.blue[i] = i * 257;
	gfxPipeline::StartFade(1.0f, 1.0f, 0.0f);
	GammaLevel = -1;
}

// 0x005F04B0
static void UpdateGammaRamp()
{
	gfxPipeline::UpdateFade();
	int level = gfxPipeline::FadeLevel * 256.0f;
	if (level != GammaLevel) {
		GammaLevel = level;
		D3DGAMMARAMP ramp;
		for (int i = 0; i < 256; i++) {
			ramp.red[i] = GammaRamp.red[i] * level >> 8;
			ramp.green[i] = GammaRamp.green[i] * level >> 8;
			ramp.blue[i] = GammaRamp.blue[i] * level >> 8;
		}
		if (!inWindow)
			lpD3DDevice->SetGammaRamp(0, D3DSGR_CALIBRATE, &ramp);
	}
}

// 0x005F0550
static void RestoreGammaRamp()
{
	lpD3DDevice->SetGammaRamp(0, D3DSGR_CALIBRATE, &GammaRamp);
}

// 0x005F0570
static void ResetStates()
{
	int i, j;
	for (i = 0; i < 210; i++) {
		gfxRenderStates[i].Valid = false;
		gfxRenderStates[i].Value = 0;
	}

	for (i = 0; i < 8; i++) {
		gfxTextureStageStates[i][D3DTSS_COLOROP] = i ? D3DTOP_DISABLE : D3DTOP_MODULATE;
		gfxTextureStageStates[i][D3DTSS_COLORARG1] = D3DTA_TEXTURE;
		gfxTextureStageStates[i][D3DTSS_COLORARG2] = D3DTA_CURRENT;
		gfxTextureStageStates[i][D3DTSS_ALPHAOP] = i == 0 ? D3DTOP_SELECTARG1 : D3DTOP_DISABLE;
		gfxTextureStageStates[i][D3DTSS_ALPHAARG1] = D3DTA_TEXTURE;
		gfxTextureStageStates[i][D3DTSS_ALPHAARG2] = D3DTA_CURRENT;
		gfxTextureStageStates[i][D3DTSS_BUMPENVMAT00] = FloatBits(0.0f);
		gfxTextureStageStates[i][D3DTSS_BUMPENVMAT01] = FloatBits(0.0f);
		gfxTextureStageStates[i][D3DTSS_BUMPENVMAT10] = FloatBits(0.0f);
		gfxTextureStageStates[i][D3DTSS_BUMPENVMAT11] = FloatBits(0.0f);
		gfxTextureStageStates[i][D3DTSS_TEXCOORDINDEX] = i;
		gfxTextureStageStates[i][D3DTSS_BUMPENVLSCALE] = FloatBits(0.0f);
		gfxTextureStageStates[i][D3DTSS_BUMPENVLOFFSET] = FloatBits(0.0f);
		gfxTextureStageStates[i][D3DTSS_TEXTURETRANSFORMFLAGS] = D3DTTFF_DISABLE;
		gfxTextureStageStates[i][D3DTSS_COLORARG0] = D3DTA_CURRENT;
		gfxTextureStageStates[i][D3DTSS_ALPHAARG0] = D3DTA_CURRENT;
		gfxTextureStageStates[i][D3DTSS_RESULTARG] = D3DTA_CURRENT;
		gfxTextureStageStates[i][D3DTSS_CONSTANT] = 0;
		// The condition is never true, so the device keeps its own values.
		for (j = 1; j <= 32; j++) {
			if (j <= 11 && j >= 22 && j != 24 && j != 25 && j <= 28 && j >= 32)
				lpD3DDevice->SetTextureStageState(i, (D3DTEXTURESTAGESTATETYPE)j, gfxTextureStageStates[i][j]);
		}
	}

	for (i = 0; i < 8; i++) {
		gfxSamplerStates[i][D3DSAMP_ADDRESSU] = D3DTADDRESS_WRAP;
		gfxSamplerStates[i][D3DSAMP_ADDRESSV] = D3DTADDRESS_WRAP;
		gfxSamplerStates[i][D3DSAMP_ADDRESSW] = D3DTADDRESS_WRAP;
		gfxSamplerStates[i][D3DSAMP_BORDERCOLOR] = 0;
		gfxSamplerStates[i][D3DSAMP_MAGFILTER] = D3DTEXF_POINT;
		gfxSamplerStates[i][D3DSAMP_MINFILTER] = D3DTEXF_POINT;
		gfxSamplerStates[i][D3DSAMP_MIPFILTER] = D3DTEXF_NONE;
		gfxSamplerStates[i][D3DSAMP_MIPMAPLODBIAS] = 0;
		gfxSamplerStates[i][D3DSAMP_MAXMIPLEVEL] = 0;
		gfxSamplerStates[i][D3DSAMP_MAXANISOTROPY] = 1;
		gfxSamplerStates[i][D3DSAMP_SRGBTEXTURE] = 0;
		gfxSamplerStates[i][D3DSAMP_ELEMENTINDEX] = 0;
		gfxSamplerStates[i][D3DSAMP_DMAPOFFSET] = 256;
		for (j = 1; j <= 13; j++)
			lpD3DDevice->SetSamplerState(i, (D3DSAMPLERSTATETYPE)j, gfxSamplerStates[i][j]);
	}

	gfxVertexShader = (IDirect3DVertexShader9 *)-1;		// so that the next one is always set
	gfxPixelShader = 0;
}

// 0x005F0730
gfxImage *gfxPipeline::CreateReadbackImage(int height)
{
	return gfxImage::Create(m_iWidth * ReadbackScale, (height ? height : m_iHeight) * ReadbackScale, gfxImage::RGBA8888, 0);
}

// 0x005F0760
void gfxPipeline::Readback(gfxImage *image, int, int, int width, int height)
{
	IDirect3DSurface9 *surface = 0;
	if (!width)
		width = m_iWidth;
	if (!height)
		height = m_iHeight;

	RECT screen;
	GetWindowRect(GetDesktopWindow(), &screen);
	RECT window;
	GetClientRect(hwndMain, &window);
	POINT origin = { 0, 0 };
	MapWindowPoints(hwndMain, 0, &origin, 1);
	window.left += origin.x;
	window.top += origin.y;
	window.right += origin.x;
	window.bottom += origin.y;

	if (FAILED(lpD3DDevice->CreateOffscreenPlainSurface(screen.right, screen.bottom, D3DFMT_A8R8G8B8, D3DPOOL_SCRATCH, &surface, 0)))
		return;
	if (SUCCEEDED(lpD3DDevice->GetFrontBufferData(0, surface))) {
		D3DLOCKED_RECT locked;
		if (SUCCEEDED(surface->LockRect(&locked, &window, D3DLOCK_READONLY))) {
			unsigned int *dest = (unsigned int *)image->ImageData;
			const unsigned char *source = (const unsigned char *)locked.pBits;
			for (int y = 0; y < height; y++) {
				for (int x = 0; x < width; x++) {
					unsigned int color = ((const unsigned int *)source)[x];
					dest[x] = (color >> 16 & 0xFF) | (color & 0xFF) << 16 | (color & 0xFF00FF00);
				}
				source += locked.Pitch;
				dest += width;
			}
			image->SetOrder(gfxImage::TopDown, true);
			surface->UnlockRect();
		}
	}
	else
		Errorf("Only 32 bit per pixel (A8R8G8B8) video format supported.");
	surface->Release();
}

// 0x005F0930
static Resource *FindFreeResource()
{
	for (int i = 0; i < MaxResources; i++) {
		if (!Resources[i].Object)
			return &Resources[i];
	}
	return 0;
}

// 0x005F0960
static void RemoveResource(IUnknown *object)
{
	for (int i = 0; i < MaxResources; i++) {
		if (Resources[i].Object && *Resources[i].Object == object)
			Resources[i].Object = 0;
	}
}

// 0x005F0980
static void LoseResources()
{
	for (int i = 0; i < MaxResources; i++) {
		if (Resources[i].Object) {
			switch (Resources[i].Type) {
			case Resource::DepthStencil:
				SAFE_RELEASE(*Resources[i].Object);
				break;
			case Resource::Texture:
				SAFE_RELEASE(*Resources[i].Object);
				break;
			case Resource::CubeTexture:
				SAFE_RELEASE(*Resources[i].Object);
				break;
			case Resource::VertexBuffer:
				SAFE_RELEASE(*Resources[i].Object);
				break;
			case Resource::IndexBuffer:
				SAFE_RELEASE(*Resources[i].Object);
				break;
			}
		}
	}
	SAFE_RELEASE(gfxBackBuffer);
	SAFE_RELEASE(gfxDepthBuffer);
	lpD3DDevice->EvictManagedResources();
}

// 0x005F0A20
static bool RestoreResources()
{
	HRESULT result = D3D_OK;
	for (int i = 0; i < MaxResources; i++) {
		if (Resources[i].Object) {
			switch (Resources[i].Type) {
			case Resource::DepthStencil:
				result = lpD3DDevice->CreateDepthStencilSurface(Resources[i].Width, Resources[i].Height, Resources[i].Format,
					Resources[i].MultiSample, 0, FALSE, (IDirect3DSurface9 **)Resources[i].Object, 0);
				break;
			case Resource::Texture:
				result = lpD3DDevice->CreateTexture(Resources[i].Width, Resources[i].Height, Resources[i].Levels, Resources[i].Usage,
					Resources[i].Format, D3DPOOL_DEFAULT, (IDirect3DTexture9 **)Resources[i].Object, 0);
				break;
			case Resource::CubeTexture:
				result = lpD3DDevice->CreateCubeTexture(Resources[i].Width, Resources[i].Levels, Resources[i].Usage, Resources[i].Format,
					D3DPOOL_DEFAULT, (IDirect3DCubeTexture9 **)Resources[i].Object, 0);
				break;
			case Resource::VertexBuffer:
				result = lpD3DDevice->CreateVertexBuffer(Resources[i].Size, Resources[i].Usage, Resources[i].Fvf, D3DPOOL_DEFAULT,
					(IDirect3DVertexBuffer9 **)Resources[i].Object, 0);
				break;
			case Resource::IndexBuffer:
				result = lpD3DDevice->CreateIndexBuffer(Resources[i].Size, Resources[i].Usage, Resources[i].Format, D3DPOOL_DEFAULT,
					(IDirect3DIndexBuffer9 **)Resources[i].Object, 0);
				break;
			}
		}
		if (FAILED(result))
			return false;
	}
	if (FAILED(lpD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &gfxBackBuffer)))
		return false;
	if (FAILED(lpD3DDevice->GetDepthStencilSurface(&gfxDepthBuffer)))
		return false;
	return true;
}

// 0x005F0B60
void gfxPipeline::EndGfx()
{
	ioInput::End();
	gfxReleaseShaders();
	RestoreGammaRamp();
	SAFE_RELEASE(gfxDepthBuffer);
	SAFE_RELEASE(gfxBackBuffer);
	SAFE_RELEASE(lpD3DDevice);
	SAFE_RELEASE(lpD3D9);
	if (hwndMain) {
		DestroyWindow(hwndMain);
		if (!inWindow)
			ShowCursor(TRUE);
		hwndMain = 0;
	}
}

// 0x005F0BF0
void gfxPipeline::End()
{
	vglKill();
	if (!OrthoVP)
		Errorf("PIPE.End called without PIPE.Begin!");
	if (OrthoVP) {
		OrthoVP->Release();
		OrthoVP = 0;
	}
	if (VP) {
		VP->Release();
		VP = 0;
	}
	ResetCallbacks.Call(true, 0);
	gfxTexture::KillAll();

	int leaks = 0;
	for (int i = 0; i < MaxResources; i++) {
		if (Resources[i].Object) {
			(*Resources[i].Object)->Release();
			Resources[i].Object = 0;
			leaks++;
		}
	}
	if (leaks)
		Errorf("Cleaned up %d D3D resource leaks for you!", leaks);
	m_Viewport = 0;
}

// 0x005F0CC0
HRESULT gfxCreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture9 **result)
{
	if (pool == D3DPOOL_DEFAULT)
		lpD3DDevice->EvictManagedResources();
	HRESULT error = lpD3DDevice->CreateTexture(width, height, levels, usage, format, pool, result, 0);
	if (SUCCEEDED(error) && pool == D3DPOOL_DEFAULT) {
		Resource *resource = FindFreeResource();
		resource->Object = (IUnknown **)result;
		resource->Type = Resource::Texture;
		resource->Width = width;
		resource->Height = height;
		resource->Levels = levels;
		resource->Usage = usage;
		resource->Format = format;
	}
	return error;
}

// 0x005F0D40
void gfxReleaseResource(IUnknown *resource)
{
	if (resource) {
		RemoveResource(resource);
		resource->Release();
	}
}

// 0x005F0D60
HRESULT gfxCreateCubeTexture(UINT size, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DCubeTexture9 **result)
{
	if (pool == D3DPOOL_DEFAULT)
		lpD3DDevice->EvictManagedResources();
	HRESULT error = lpD3DDevice->CreateCubeTexture(size, levels, usage, format, pool, result, 0);
	if (SUCCEEDED(error) && pool == D3DPOOL_DEFAULT) {
		Resource *resource = FindFreeResource();
		resource->Object = (IUnknown **)result;
		resource->Type = Resource::CubeTexture;
		resource->Width = size;
		resource->Levels = levels;
		resource->Usage = usage;
		resource->Format = format;
	}
	return error;
}

// 0x005F0DE0
HRESULT gfxCreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE multiSample, IDirect3DSurface9 **result)
{
	lpD3DDevice->EvictManagedResources();
	HRESULT error = lpD3DDevice->CreateDepthStencilSurface(width, height, format, multiSample, 0, FALSE, result, 0);
	if (SUCCEEDED(error)) {
		Resource *resource = FindFreeResource();
		resource->Object = (IUnknown **)result;
		resource->Type = Resource::DepthStencil;
		resource->Width = width;
		resource->Height = height;
		resource->Format = format;
		resource->MultiSample = multiSample;
	}
	return error;
}

// 0x005F0E50
HRESULT gfxCreateVertexBuffer(UINT size, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer9 **result)
{
	if (pool == D3DPOOL_DEFAULT)
		lpD3DDevice->EvictManagedResources();
	HRESULT error = lpD3DDevice->CreateVertexBuffer(size, usage, fvf, pool, result, 0);
	if (SUCCEEDED(error) && pool == D3DPOOL_DEFAULT) {
		Resource *resource = FindFreeResource();
		resource->Object = (IUnknown **)result;
		resource->Type = Resource::VertexBuffer;
		resource->Size = size;
		resource->Usage = usage;
		resource->Fvf = fvf;
	}
	return error;
}

// 0x005F0EC0
HRESULT gfxCreateIndexBuffer(UINT size, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer9 **result)
{
	if (pool == D3DPOOL_DEFAULT)
		lpD3DDevice->EvictManagedResources();
	HRESULT error = lpD3DDevice->CreateIndexBuffer(size, usage, format, pool, result, 0);
	if (SUCCEEDED(error) && pool == D3DPOOL_DEFAULT) {
		Resource *resource = FindFreeResource();
		resource->Object = (IUnknown **)result;
		resource->Type = Resource::IndexBuffer;
		resource->Size = size;
		resource->Usage = usage;
		resource->Format = format;
	}
	return error;
}

// The picture of a test run, from the back buffer: the window is behind others.
static void SaveFrame()
{
	IDirect3DSurface9 *back, *copy;
	D3DSURFACE_DESC desc;
	D3DLOCKED_RECT locked;
	if (FAILED(lpD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)))
		return;
	back->GetDesc(&desc);
	if (SUCCEEDED(lpD3DDevice->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &copy, 0))) {
		if (SUCCEEDED(lpD3DDevice->GetRenderTargetData(back, copy)) && SUCCEEDED(copy->LockRect(&locked, 0, D3DLOCK_READONLY))) {
			datRegress::SaveShot(desc.Width, desc.Height, locked.pBits, locked.Pitch);
			copy->UnlockRect();
		}
		copy->Release();
	}
	back->Release();
}

// 0x005F0F30
void gfxPipeline::EndFrame()
{
	vglRestartBuffers();
	if (gfxFrameTexture) {
		gfxCopyFrameToScreen();
		IDirect3DTexture9 *texture = gfxFrameTexture;
		gfxFrameTexture = gfxLastFrameTexture;
		gfxLastFrameTexture = texture;
		IDirect3DSurface9 *surface;
		gfxFrameTexture->GetSurfaceLevel(0, &surface);
		lpD3DDevice->SetRenderTarget(0, surface);
		surface->Release();
	}
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetTexture(1, 0);
	lpD3DDevice->SetIndices(0);
	lpD3DDevice->SetStreamSource(0, 0, 0, 0);
	lpD3DDevice->EndScene();
	if (!m_RenderTarget) {
		if (datRegress::IsActive() && datRegress::IsShotFrame())
			SaveFrame();
		HRESULT result = lpD3DDevice->Present(0, 0, 0, 0);
		if (result == D3DERR_DEVICELOST) {
			LoseResources();
			do {
				if (result != D3DERR_DEVICENOTRESET) {
					do {
						Sleep(1000);
					} while (lpD3DDevice->TestCooperativeLevel() != D3DERR_DEVICENOTRESET);
				}
				result = lpD3DDevice->Reset(&presentationParameters);
				if (FAILED(result))
					result = D3DERR_DEVICELOST;
			} while (result == D3DERR_DEVICELOST);
			ResetStates();
			RestoreResources();
			gfxSetShaderConstants();
		}
		UpdateGammaRamp();
		if (gfxCallFrameCallbacks)
			gfxFrameCallbacks.Call(false, 0);
		gfxUpdateScreenShot();
		gfxFrameCount++;
		m_Viewport = 0;
	}
}

// 0x005F10A0
void gfxBeginFrameBlending()
{
	gfxCreateTexture(gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 1, D3DUSAGE_RENDERTARGET, presentationParameters.BackBufferFormat,
		D3DPOOL_DEFAULT, &gfxFrameTexture);
	gfxCreateTexture(gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 1, D3DUSAGE_RENDERTARGET, presentationParameters.BackBufferFormat,
		D3DPOOL_DEFAULT, &gfxLastFrameTexture);
	IDirect3DSurface9 *surface;
	gfxFrameTexture->GetSurfaceLevel(0, &surface);
	lpD3DDevice->SetRenderTarget(0, surface);
	surface->Release();
}

// 0x005F1120
void gfxEndFrameBlending()
{
	lpD3DDevice->SetRenderTarget(0, gfxBackBuffer);
	gfxReleaseResource(gfxFrameTexture);
	gfxReleaseResource(gfxLastFrameTexture);
	gfxFrameTexture = 0;
	gfxLastFrameTexture = 0;
}

// 0x005F1170
static void ListAdapters()
{
	unsigned int i;
	AdapterCount = 0;
	for (i = 0; i < lpD3D9->GetAdapterCount(); i++) {
		D3DCAPS9 caps;
		if (SUCCEEDED(lpD3D9->GetDeviceCaps(i, D3DDEVTYPE_HAL, &caps)))
			AdapterCount++;
	}
#line 1168
	gfxAdapters = NEW gfxAdapter[AdapterCount];
	int count = 0;
	for (i = 0; i < lpD3D9->GetAdapterCount(); i++) {
		if (SUCCEEDED(lpD3D9->GetDeviceCaps(i, D3DDEVTYPE_HAL, &gfxAdapters[count].Caps))) {
			lpD3D9->GetAdapterIdentifier(count, 0, &gfxAdapters[count].Identifier);
			gfxListModes(&gfxAdapters[count]);
			// The GeForce4 MX does vertex shaders only in software.
			if (gfxAdapters[count].Identifier.DeviceId >= 0x170 && gfxAdapters[count].Identifier.DeviceId <= 0x179)
				gfxAdapters[count].Caps.VertexShaderVersion = 0;
			count++;
		}
	}
}

// 0x005F12A0
bool gfxSetMode(int mode)
{
	int previous = gfxCurrentMode;
	if (mode != previous) {
		gfxCurrentMode = mode;
		gfxSetPresentationParameters();
		LoseResources();
		if (FAILED(lpD3DDevice->Reset(&presentationParameters)) || !RestoreResources()) {
			gfxCurrentMode = previous;
			gfxSetPresentationParameters();
			LoseResources();
			lpD3DDevice->Reset(&presentationParameters);
			RestoreResources();
			ResetStates();
			gfxSetShaderConstants();
			return false;
		}
		ResetStates();
		gfxSetShaderConstants();
	}
	return true;
}

static inline bool CreateDeviceFails(DWORD behavior)
{
	return FAILED(lpD3D9->CreateDevice(gfxAdapters[CurrentAdapter].Caps.AdapterOrdinal, D3DDEVTYPE_HAL, hwndMain, behavior,
		&presentationParameters, &lpD3DDevice));
}

// 0x005F1320
bool gfxPipeline::BeginGfx()
{
	lpD3D9 = Direct3DCreate9(D3D_SDK_VERSION);
	if (!lpD3D9)
		return false;
	ListAdapters();
	for (int i = 0; i < MaxResources; i++)
		Resources[i].Object = 0;
	CurrentAdapter = 0;
	gfxWindowCreate("D3D9 Pipeline");
	if (!inWindow)
		ShowCursor(FALSE);
	if (inWindow) {
		D3DDISPLAYMODE mode;
		if (SUCCEEDED(lpD3D9->GetAdapterDisplayMode(0, &mode)))
			m_ColorDepth = mode.Format == D3DFMT_X8R8G8B8 || mode.Format == D3DFMT_A8R8G8B8 ? 32 : 16;
	}

	unsigned int count = gfxGetModeCount(0);
	for (unsigned int j = 0; j < count; j++) {
		int width, height, depth;
		gfxGetModeSize(0, j, width, height, depth);
		if (width == m_iWidth && height == m_iHeight && depth == m_ColorDepth)
			gfxCurrentMode = j;
	}
	memset(&presentationParameters, 0, sizeof(presentationParameters));
	gfxSetPresentationParameters();

	bool failed = true;
	if (gfxAdapters[CurrentAdapter].Caps.VertexShaderVersion >= D3DVS_VERSION(1, 1) && !datArgParser::Get("mixedmode") &&
		!datArgParser::Get("nohwtnl")) {
		if (gfxAdapters[CurrentAdapter].Caps.DevCaps & D3DDEVCAPS_PUREDEVICE)
			failed = CreateDeviceFails(D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_PUREDEVICE);
		else
			failed = CreateDeviceFails(D3DCREATE_HARDWARE_VERTEXPROCESSING);
	}
	gfxHardwareOnly = !failed;
	if (failed && !datArgParser::Get("nohwtnl"))
		failed = CreateDeviceFails(D3DCREATE_MIXED_VERTEXPROCESSING);
	HasHardwareVertices = !failed;
	if (failed)
		failed = CreateDeviceFails(D3DCREATE_SOFTWARE_VERTEXPROCESSING);
	if (failed) {
		SAFE_RELEASE(lpD3D9);
		DestroyWindow(hwndMain);
		hwndMain = 0;
		return false;
	}
	lpD3DDevice->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &gfxBackBuffer);
	lpD3DDevice->GetDepthStencilSurface(&gfxDepthBuffer);
	InitGammaRamp();
	ResetStates();
	bool hasPixelShaders = gfxAdapters[CurrentAdapter].Caps.PixelShaderVersion >= D3DPS_VERSION(1, 1);
	gfxHasPixelShaders = hasPixelShaders;
	gfxMaxTextures = gfxAdapters[CurrentAdapter].Caps.MaxSimultaneousTextures;
	gfxCreateShaders();
	g_Allow8BitImages = SUCCEEDED(lpD3D9->CheckDeviceFormat(gfxAdapters[CurrentAdapter].Caps.AdapterOrdinal, D3DDEVTYPE_HAL,
		D3DFMT_X8R8G8B8, 0, D3DRTYPE_TEXTURE, D3DFMT_P8));
	ioInput::Begin(true);
	return true;
}
