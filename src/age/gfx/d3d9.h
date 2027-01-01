// The part of Direct3D 9 that the graphics library uses, with the names of Microsoft's d3d9.h, d3d9types.h and d3d9caps.h.
// Those are in the DirectX 9 SDK, not in the Platform SDK of Visual C++ 7.0.
#ifndef GFX_D3D9_H
#define GFX_D3D9_H

#include <windows.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow

#define D3D_OK S_OK
#define D3DERR_DEVICELOST ((HRESULT)0x88760868)
#define D3DERR_DEVICENOTRESET ((HRESULT)0x88760869)
#define D3D_SDK_VERSION 31
#define D3DVS_VERSION(major, minor) (0xFFFE0000 | ((major) << 8) | (minor))
#define D3DPS_VERSION(major, minor) (0xFFFF0000 | ((major) << 8) | (minor))

typedef DWORD D3DCOLOR;
#define D3DCOLOR_ARGB(a, r, g, b) ((D3DCOLOR)((((a) & 0xff) << 24) | (((r) & 0xff) << 16) | (((g) & 0xff) << 8) | ((b) & 0xff)))
#define D3DTSS_TCI_CAMERASPACENORMAL 0x00010000
#define D3DTSS_TCI_CAMERASPACEPOSITION 0x00020000
#define D3DTSS_TCI_CAMERASPACEREFLECTIONVECTOR 0x00030000

#define D3DADAPTER_DEFAULT 0
#define D3DCLEAR_TARGET 0x00000001
#define D3DCLEAR_ZBUFFER 0x00000002
#define D3DCLEAR_STENCIL 0x00000004
#define D3DPRESENT_INTERVAL_ONE 0x00000001
#define D3DPRESENT_INTERVAL_IMMEDIATE 0x80000000

#define D3DCREATE_PUREDEVICE 0x00000010
#define D3DCREATE_SOFTWARE_VERTEXPROCESSING 0x00000020
#define D3DCREATE_HARDWARE_VERTEXPROCESSING 0x00000040
#define D3DCREATE_MIXED_VERTEXPROCESSING 0x00000080
#define D3DDEVCAPS_PUREDEVICE 0x00100000
#define D3DSGR_CALIBRATE 0x00000001

#define D3DUSAGE_DEPTHSTENCIL 0x00000002
#define D3DUSAGE_RENDERTARGET 0x00000001
#define D3DUSAGE_WRITEONLY 0x00000008
#define D3DUSAGE_SOFTWAREPROCESSING 0x00000010
#define D3DUSAGE_DYNAMIC 0x00000200

#define D3DLOCK_READONLY 0x00000010
#define D3DLOCK_DISCARD 0x00002000
#define D3DLOCK_NOOVERWRITE 0x00001000
#define D3DLOCK_NOSYSLOCK 0x00000800

#ifndef MAKEFOURCC	// also in mmsystem.h
#define MAKEFOURCC(a, b, c, d) ((DWORD)(BYTE)(a) | ((DWORD)(BYTE)(b) << 8) | ((DWORD)(BYTE)(c) << 16) | ((DWORD)(BYTE)(d) << 24))
#endif

enum D3DFORMAT {
	D3DFMT_UNKNOWN = 0,
	D3DFMT_R8G8B8 = 20,
	D3DFMT_A8R8G8B8 = 21,
	D3DFMT_X8R8G8B8 = 22,
	D3DFMT_R5G6B5 = 23,
	D3DFMT_X1R5G5B5 = 24,
	D3DFMT_A1R5G5B5 = 25,
	D3DFMT_A4R4G4B4 = 26,
	D3DFMT_A8 = 28,
	D3DFMT_A2R10G10B10 = 35,
	D3DFMT_P8 = 41,
	D3DFMT_L8 = 50,
	D3DFMT_A8L8 = 51,
	D3DFMT_A4L4 = 52,
	D3DFMT_DXT1 = MAKEFOURCC('D', 'X', 'T', '1'),
	D3DFMT_DXT3 = MAKEFOURCC('D', 'X', 'T', '3'),
	D3DFMT_DXT5 = MAKEFOURCC('D', 'X', 'T', '5'),
	D3DFMT_D16_LOCKABLE = 70,
	D3DFMT_D32 = 71,
	D3DFMT_D15S1 = 73,
	D3DFMT_D24S8 = 75,
	D3DFMT_D24X8 = 77,
	D3DFMT_D24X4S4 = 79,
	D3DFMT_D16 = 80,
	D3DFMT_INDEX16 = 101,
	D3DFMT_INDEX32 = 102,
	D3DFMT_FORCE_DWORD = 0x7fffffff
};

enum D3DPOOL { D3DPOOL_DEFAULT = 0, D3DPOOL_MANAGED = 1, D3DPOOL_SYSTEMMEM = 2, D3DPOOL_SCRATCH = 3, D3DPOOL_FORCE_DWORD = 0x7fffffff };
enum D3DDEVTYPE { D3DDEVTYPE_HAL = 1, D3DDEVTYPE_REF = 2, D3DDEVTYPE_SW = 3, D3DDEVTYPE_FORCE_DWORD = 0x7fffffff };
enum D3DBACKBUFFER_TYPE { D3DBACKBUFFER_TYPE_MONO = 0, D3DBACKBUFFER_TYPE_FORCE_DWORD = 0x7fffffff };
enum D3DSWAPEFFECT { D3DSWAPEFFECT_DISCARD = 1, D3DSWAPEFFECT_FLIP = 2, D3DSWAPEFFECT_COPY = 3, D3DSWAPEFFECT_FORCE_DWORD = 0x7fffffff };
enum D3DMULTISAMPLE_TYPE { D3DMULTISAMPLE_NONE = 0, D3DMULTISAMPLE_FORCE_DWORD = 0x7fffffff };
enum D3DTEXTUREFILTERTYPE { D3DTEXF_NONE = 0, D3DTEXF_POINT = 1, D3DTEXF_LINEAR = 2, D3DTEXF_ANISOTROPIC = 3, D3DTEXF_FORCE_DWORD = 0x7fffffff };
enum D3DRESOURCETYPE { D3DRTYPE_SURFACE = 1, D3DRTYPE_TEXTURE = 3, D3DRTYPE_FORCE_DWORD = 0x7fffffff };

enum D3DPRIMITIVETYPE {
	D3DPT_POINTLIST = 1,
	D3DPT_LINELIST = 2,
	D3DPT_LINESTRIP = 3,
	D3DPT_TRIANGLELIST = 4,
	D3DPT_TRIANGLESTRIP = 5,
	D3DPT_TRIANGLEFAN = 6,
	D3DPT_FORCE_DWORD = 0x7fffffff
};

enum D3DTRANSFORMSTATETYPE {
	D3DTS_VIEW = 2,
	D3DTS_PROJECTION = 3,
	D3DTS_TEXTURE0 = 16,
	D3DTS_TEXTURE1 = 17,
	D3DTS_FORCE_DWORD = 0x7fffffff
};
#define D3DTS_WORLDMATRIX(index) (D3DTRANSFORMSTATETYPE)(index + 256)
#define D3DTS_WORLD D3DTS_WORLDMATRIX(0)

enum D3DRENDERSTATETYPE {
	D3DRS_ZENABLE = 7,
	D3DRS_FILLMODE = 8,
	D3DRS_SHADEMODE = 9,
	D3DRS_ZWRITEENABLE = 14,
	D3DRS_ALPHATESTENABLE = 15,
	D3DRS_LASTPIXEL = 16,
	D3DRS_SRCBLEND = 19,
	D3DRS_DESTBLEND = 20,
	D3DRS_CULLMODE = 22,
	D3DRS_ZFUNC = 23,
	D3DRS_ALPHAREF = 24,
	D3DRS_ALPHAFUNC = 25,
	D3DRS_DITHERENABLE = 26,
	D3DRS_ALPHABLENDENABLE = 27,
	D3DRS_FOGENABLE = 28,
	D3DRS_SPECULARENABLE = 29,
	D3DRS_FOGCOLOR = 34,
	D3DRS_FOGTABLEMODE = 35,
	D3DRS_FOGSTART = 36,
	D3DRS_FOGEND = 37,
	D3DRS_FOGDENSITY = 38,
	D3DRS_RANGEFOGENABLE = 48,
	D3DRS_STENCILENABLE = 52,
	D3DRS_STENCILFAIL = 53,
	D3DRS_STENCILZFAIL = 54,
	D3DRS_STENCILPASS = 55,
	D3DRS_STENCILFUNC = 56,
	D3DRS_STENCILREF = 57,
	D3DRS_STENCILMASK = 58,
	D3DRS_STENCILWRITEMASK = 59,
	D3DRS_TEXTUREFACTOR = 60,
	D3DRS_CLIPPING = 136,
	D3DRS_LIGHTING = 137,
	D3DRS_AMBIENT = 139,
	D3DRS_FOGVERTEXMODE = 140,
	D3DRS_COLORVERTEX = 141,
	D3DRS_LOCALVIEWER = 142,
	D3DRS_NORMALIZENORMALS = 143,
	D3DRS_DIFFUSEMATERIALSOURCE = 145,
	D3DRS_SPECULARMATERIALSOURCE = 146,
	D3DRS_AMBIENTMATERIALSOURCE = 147,
	D3DRS_EMISSIVEMATERIALSOURCE = 148,
	D3DRS_VERTEXBLEND = 151,
	D3DRS_POINTSIZE = 154,
	D3DRS_POINTSPRITEENABLE = 156,
	D3DRS_POINTSCALEENABLE = 157,
	D3DRS_POINTSCALE_A = 158,
	D3DRS_POINTSCALE_B = 159,
	D3DRS_POINTSCALE_C = 160,
	D3DRS_INDEXEDVERTEXBLENDENABLE = 167,
	D3DRS_COLORWRITEENABLE = 168,
	D3DRS_BLENDOP = 171,
	D3DRS_FORCE_DWORD = 0x7fffffff
};

enum D3DTEXTURESTAGESTATETYPE {
	D3DTSS_COLOROP = 1,
	D3DTSS_COLORARG1 = 2,
	D3DTSS_COLORARG2 = 3,
	D3DTSS_ALPHAOP = 4,
	D3DTSS_ALPHAARG1 = 5,
	D3DTSS_ALPHAARG2 = 6,
	D3DTSS_BUMPENVMAT00 = 7,
	D3DTSS_BUMPENVMAT01 = 8,
	D3DTSS_BUMPENVMAT10 = 9,
	D3DTSS_BUMPENVMAT11 = 10,
	D3DTSS_TEXCOORDINDEX = 11,
	D3DTSS_BUMPENVLSCALE = 22,
	D3DTSS_BUMPENVLOFFSET = 23,
	D3DTSS_TEXTURETRANSFORMFLAGS = 24,
	D3DTSS_COLORARG0 = 26,
	D3DTSS_ALPHAARG0 = 27,
	D3DTSS_RESULTARG = 28,
	D3DTSS_CONSTANT = 32,
	D3DTSS_FORCE_DWORD = 0x7fffffff
};

enum D3DSAMPLERSTATETYPE {
	D3DSAMP_ADDRESSU = 1,
	D3DSAMP_ADDRESSV = 2,
	D3DSAMP_ADDRESSW = 3,
	D3DSAMP_BORDERCOLOR = 4,
	D3DSAMP_MAGFILTER = 5,
	D3DSAMP_MINFILTER = 6,
	D3DSAMP_MIPFILTER = 7,
	D3DSAMP_MIPMAPLODBIAS = 8,
	D3DSAMP_MAXMIPLEVEL = 9,
	D3DSAMP_MAXANISOTROPY = 10,
	D3DSAMP_SRGBTEXTURE = 11,
	D3DSAMP_ELEMENTINDEX = 12,
	D3DSAMP_DMAPOFFSET = 13,
	D3DSAMP_FORCE_DWORD = 0x7fffffff
};

enum D3DTEXTUREOP {
	D3DTOP_DISABLE = 1,
	D3DTOP_SELECTARG1 = 2,
	D3DTOP_SELECTARG2 = 3,
	D3DTOP_MODULATE = 4,
	D3DTOP_MODULATE2X = 5,
	D3DTOP_ADDSMOOTH = 11,
	D3DTOP_BLENDFACTORALPHA = 14,
	D3DTOP_BLENDCURRENTALPHA = 16,
	D3DTOP_FORCE_DWORD = 0x7fffffff
};

enum D3DSTENCILOP { D3DSTENCILOP_KEEP = 1, D3DSTENCILOP_ZERO = 2, D3DSTENCILOP_INCR = 7, D3DSTENCILOP_DECR = 8, D3DSTENCILOP_FORCE_DWORD = 0x7fffffff };
enum D3DTEXTUREADDRESS { D3DTADDRESS_WRAP = 1, D3DTADDRESS_MIRROR = 2, D3DTADDRESS_CLAMP = 3, D3DTADDRESS_FORCE_DWORD = 0x7fffffff };
enum D3DTEXTURETRANSFORMFLAGS { D3DTTFF_DISABLE = 0, D3DTTFF_COUNT2 = 2, D3DTTFF_COUNT3 = 3, D3DTTFF_PROJECTED = 256, D3DTTFF_FORCE_DWORD = 0x7fffffff };
enum D3DSHADEMODE { D3DSHADE_FLAT = 1, D3DSHADE_GOURAUD = 2, D3DSHADE_FORCE_DWORD = 0x7fffffff };

#define D3DTA_DIFFUSE 0
#define D3DTA_CURRENT 1
#define D3DTA_TEXTURE 2
#define D3DTA_TFACTOR 3

#define D3DCOLORWRITEENABLE_RED 1
#define D3DCOLORWRITEENABLE_GREEN 2
#define D3DCOLORWRITEENABLE_BLUE 4
#define D3DCOLORWRITEENABLE_ALPHA 8

struct D3DVECTOR { float x, y, z; };
struct D3DCOLORVALUE { float r, g, b, a; };
struct D3DMATRIX { float m[4][4]; };
struct D3DRECT { LONG x1, y1, x2, y2; };
struct D3DLOCKED_RECT { INT Pitch; void *pBits; };
struct D3DVIEWPORT9 { DWORD X, Y, Width, Height; float MinZ, MaxZ; };
struct D3DDISPLAYMODE { UINT Width, Height, RefreshRate; D3DFORMAT Format; };
struct D3DGAMMARAMP { WORD red[256], green[256], blue[256]; };
struct D3DRASTER_STATUS { BOOL InVBlank; UINT ScanLine; };
struct D3DMATERIAL9 { D3DCOLORVALUE Diffuse, Ambient, Specular, Emissive; float Power; };

enum D3DLIGHTTYPE { D3DLIGHT_POINT = 1, D3DLIGHT_SPOT = 2, D3DLIGHT_DIRECTIONAL = 3, D3DLIGHT_FORCE_DWORD = 0x7fffffff };

struct D3DLIGHT9 {
	D3DLIGHTTYPE Type;
	D3DCOLORVALUE Diffuse, Specular, Ambient;
	D3DVECTOR Position, Direction;
	float Range, Falloff, Attenuation0, Attenuation1, Attenuation2, Theta, Phi;
};

struct D3DSURFACE_DESC {
	D3DFORMAT Format;
	D3DRESOURCETYPE Type;
	DWORD Usage;
	D3DPOOL Pool;
	D3DMULTISAMPLE_TYPE MultiSampleType;
	DWORD MultiSampleQuality;
	UINT Width;
	UINT Height;
};

struct D3DPRESENT_PARAMETERS {
	UINT BackBufferWidth;
	UINT BackBufferHeight;
	D3DFORMAT BackBufferFormat;
	UINT BackBufferCount;
	D3DMULTISAMPLE_TYPE MultiSampleType;
	DWORD MultiSampleQuality;
	D3DSWAPEFFECT SwapEffect;
	HWND hDeviceWindow;
	BOOL Windowed;
	BOOL EnableAutoDepthStencil;
	D3DFORMAT AutoDepthStencilFormat;
	DWORD Flags;
	UINT FullScreen_RefreshRateInHz;
	UINT PresentationInterval;
};

#pragma pack(push, 4)
struct D3DADAPTER_IDENTIFIER9 {
	char Driver[512];
	char Description[512];
	char DeviceName[32];
	LARGE_INTEGER DriverVersion;
	DWORD VendorId;
	DWORD DeviceId;
	DWORD SubSysId;
	DWORD Revision;
	GUID DeviceIdentifier;
	DWORD WHQLLevel;
};
#pragma pack(pop)

struct D3DVSHADERCAPS2_0 { DWORD Caps; INT DynamicFlowControlDepth, NumTemps, StaticFlowControlDepth; };
struct D3DPSHADERCAPS2_0 { DWORD Caps; INT DynamicFlowControlDepth, NumTemps, StaticFlowControlDepth, NumInstructionSlots; };

struct D3DCAPS9 {
	D3DDEVTYPE DeviceType;
	UINT AdapterOrdinal;
	DWORD Caps, Caps2, Caps3;
	DWORD PresentationIntervals;
	DWORD CursorCaps;
	DWORD DevCaps;
	DWORD PrimitiveMiscCaps, RasterCaps, ZCmpCaps, SrcBlendCaps, DestBlendCaps, AlphaCmpCaps, ShadeCaps, TextureCaps;
	DWORD TextureFilterCaps, CubeTextureFilterCaps, VolumeTextureFilterCaps;
	DWORD TextureAddressCaps, VolumeTextureAddressCaps;
	DWORD LineCaps;
	DWORD MaxTextureWidth, MaxTextureHeight, MaxVolumeExtent;
	DWORD MaxTextureRepeat, MaxTextureAspectRatio, MaxAnisotropy;
	float MaxVertexW;
	float GuardBandLeft, GuardBandTop, GuardBandRight, GuardBandBottom;
	float ExtentsAdjust;
	DWORD StencilCaps;
	DWORD FVFCaps;
	DWORD TextureOpCaps;
	DWORD MaxTextureBlendStages, MaxSimultaneousTextures;
	DWORD VertexProcessingCaps;
	DWORD MaxActiveLights, MaxUserClipPlanes, MaxVertexBlendMatrices, MaxVertexBlendMatrixIndex;
	float MaxPointSize;
	DWORD MaxPrimitiveCount, MaxVertexIndex;
	DWORD MaxStreams, MaxStreamStride;
	DWORD VertexShaderVersion, MaxVertexShaderConst;
	DWORD PixelShaderVersion;
	float PixelShader1xMaxValue;
	DWORD DevCaps2;
	float MaxNpatchTessellationLevel;
	DWORD Reserved5;
	UINT MasterAdapterOrdinal, AdapterOrdinalInGroup, NumberOfAdaptersInGroup;
	DWORD DeclTypes;
	DWORD NumSimultaneousRTs;
	DWORD StretchRectFilterCaps;
	D3DVSHADERCAPS2_0 VS20Caps;
	D3DPSHADERCAPS2_0 PS20Caps;
	DWORD VertexTextureFilterCaps;
	DWORD MaxVShaderInstructionsExecuted, MaxPShaderInstructionsExecuted;
	DWORD MaxVertexShader30InstructionSlots, MaxPixelShader30InstructionSlots;
};

struct D3DVERTEXELEMENT9 {
	WORD Stream;
	WORD Offset;
	BYTE Type;
	BYTE Method;
	BYTE Usage;
	BYTE UsageIndex;
};

struct IDirect3DDevice9;
struct IDirect3DSwapChain9;
struct IDirect3DSurface9;
struct IDirect3DVolumeTexture9;
struct IDirect3DCubeTexture9;
struct IDirect3DStateBlock9;
struct IDirect3DVertexDeclaration9;
struct IDirect3DVertexShader9;
struct IDirect3DPixelShader9;
struct IDirect3DVertexBuffer9;
struct IDirect3DIndexBuffer9;
struct IDirect3DTexture9;
struct IDirect3DBaseTexture9;
struct D3DDEVICE_CREATION_PARAMETERS;
struct D3DCLIPSTATUS9;
struct D3DVERTEXBUFFER_DESC;
struct D3DINDEXBUFFER_DESC;

DECLARE_INTERFACE_(IDirect3D9, IUnknown)
{
	STDMETHOD(QueryInterface)(REFIID riid, void **ppvObj) PURE;
	STDMETHOD_(ULONG, AddRef)() PURE;
	STDMETHOD_(ULONG, Release)() PURE;
	STDMETHOD(RegisterSoftwareDevice)(void *pInitializeFunction) PURE;
	STDMETHOD_(UINT, GetAdapterCount)() PURE;
	STDMETHOD(GetAdapterIdentifier)(UINT Adapter, DWORD Flags, D3DADAPTER_IDENTIFIER9 *pIdentifier) PURE;
	STDMETHOD_(UINT, GetAdapterModeCount)(UINT Adapter, D3DFORMAT Format) PURE;
	STDMETHOD(EnumAdapterModes)(UINT Adapter, D3DFORMAT Format, UINT Mode, D3DDISPLAYMODE *pMode) PURE;
	STDMETHOD(GetAdapterDisplayMode)(UINT Adapter, D3DDISPLAYMODE *pMode) PURE;
	STDMETHOD(CheckDeviceType)(UINT Adapter, D3DDEVTYPE DevType, D3DFORMAT AdapterFormat, D3DFORMAT BackBufferFormat, BOOL bWindowed) PURE;
	STDMETHOD(CheckDeviceFormat)(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, DWORD Usage, D3DRESOURCETYPE RType,
		D3DFORMAT CheckFormat) PURE;
	STDMETHOD(CheckDeviceMultiSampleType)(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT SurfaceFormat, BOOL Windowed,
		D3DMULTISAMPLE_TYPE MultiSampleType, DWORD *pQualityLevels) PURE;
	STDMETHOD(CheckDepthStencilMatch)(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT AdapterFormat, D3DFORMAT RenderTargetFormat,
		D3DFORMAT DepthStencilFormat) PURE;
	STDMETHOD(CheckDeviceFormatConversion)(UINT Adapter, D3DDEVTYPE DeviceType, D3DFORMAT SourceFormat, D3DFORMAT TargetFormat) PURE;
	STDMETHOD(GetDeviceCaps)(UINT Adapter, D3DDEVTYPE DeviceType, D3DCAPS9 *pCaps) PURE;
	STDMETHOD_(HMONITOR, GetAdapterMonitor)(UINT Adapter) PURE;
	STDMETHOD(CreateDevice)(UINT Adapter, D3DDEVTYPE DeviceType, HWND hFocusWindow, DWORD BehaviorFlags,
		D3DPRESENT_PARAMETERS *pPresentationParameters, IDirect3DDevice9 **ppReturnedDeviceInterface) PURE;
};

DECLARE_INTERFACE_(IDirect3DDevice9, IUnknown)
{
	STDMETHOD(QueryInterface)(REFIID riid, void **ppvObj) PURE;
	STDMETHOD_(ULONG, AddRef)() PURE;
	STDMETHOD_(ULONG, Release)() PURE;
	STDMETHOD(TestCooperativeLevel)() PURE;
	STDMETHOD_(UINT, GetAvailableTextureMem)() PURE;
	STDMETHOD(EvictManagedResources)() PURE;
	STDMETHOD(GetDirect3D)(IDirect3D9 **ppD3D9) PURE;
	STDMETHOD(GetDeviceCaps)(D3DCAPS9 *pCaps) PURE;
	STDMETHOD(GetDisplayMode)(UINT iSwapChain, D3DDISPLAYMODE *pMode) PURE;
	STDMETHOD(GetCreationParameters)(D3DDEVICE_CREATION_PARAMETERS *pParameters) PURE;
	STDMETHOD(SetCursorProperties)(UINT XHotSpot, UINT YHotSpot, IDirect3DSurface9 *pCursorBitmap) PURE;
	STDMETHOD_(void, SetCursorPosition)(int X, int Y, DWORD Flags) PURE;
	STDMETHOD_(BOOL, ShowCursor)(BOOL bShow) PURE;
	STDMETHOD(CreateAdditionalSwapChain)(D3DPRESENT_PARAMETERS *pPresentationParameters, IDirect3DSwapChain9 **pSwapChain) PURE;
	STDMETHOD(GetSwapChain)(UINT iSwapChain, IDirect3DSwapChain9 **pSwapChain) PURE;
	STDMETHOD_(UINT, GetNumberOfSwapChains)() PURE;
	STDMETHOD(Reset)(D3DPRESENT_PARAMETERS *pPresentationParameters) PURE;
	STDMETHOD(Present)(const RECT *pSourceRect, const RECT *pDestRect, HWND hDestWindowOverride, const RGNDATA *pDirtyRegion) PURE;
	STDMETHOD(GetBackBuffer)(UINT iSwapChain, UINT iBackBuffer, D3DBACKBUFFER_TYPE Type, IDirect3DSurface9 **ppBackBuffer) PURE;
	STDMETHOD(GetRasterStatus)(UINT iSwapChain, D3DRASTER_STATUS *pRasterStatus) PURE;
	STDMETHOD(SetDialogBoxMode)(BOOL bEnableDialogs) PURE;
	STDMETHOD_(void, SetGammaRamp)(UINT iSwapChain, DWORD Flags, const D3DGAMMARAMP *pRamp) PURE;
	STDMETHOD_(void, GetGammaRamp)(UINT iSwapChain, D3DGAMMARAMP *pRamp) PURE;
	STDMETHOD(CreateTexture)(UINT Width, UINT Height, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DTexture9 **ppTexture,
		HANDLE *pSharedHandle) PURE;
	STDMETHOD(CreateVolumeTexture)(UINT Width, UINT Height, UINT Depth, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool,
		IDirect3DVolumeTexture9 **ppVolumeTexture, HANDLE *pSharedHandle) PURE;
	STDMETHOD(CreateCubeTexture)(UINT EdgeLength, UINT Levels, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DCubeTexture9 **ppCubeTexture,
		HANDLE *pSharedHandle) PURE;
	STDMETHOD(CreateVertexBuffer)(UINT Length, DWORD Usage, DWORD FVF, D3DPOOL Pool, IDirect3DVertexBuffer9 **ppVertexBuffer,
		HANDLE *pSharedHandle) PURE;
	STDMETHOD(CreateIndexBuffer)(UINT Length, DWORD Usage, D3DFORMAT Format, D3DPOOL Pool, IDirect3DIndexBuffer9 **ppIndexBuffer,
		HANDLE *pSharedHandle) PURE;
	STDMETHOD(CreateRenderTarget)(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
		BOOL Lockable, IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle) PURE;
	STDMETHOD(CreateDepthStencilSurface)(UINT Width, UINT Height, D3DFORMAT Format, D3DMULTISAMPLE_TYPE MultiSample, DWORD MultisampleQuality,
		BOOL Discard, IDirect3DSurface9 **ppSurface, HANDLE *pSharedHandle) PURE;
	STDMETHOD(UpdateSurface)(IDirect3DSurface9 *pSourceSurface, const RECT *pSourceRect, IDirect3DSurface9 *pDestinationSurface,
		const POINT *pDestPoint) PURE;
	STDMETHOD(UpdateTexture)(IDirect3DBaseTexture9 *pSourceTexture, IDirect3DBaseTexture9 *pDestinationTexture) PURE;
	STDMETHOD(GetRenderTargetData)(IDirect3DSurface9 *pRenderTarget, IDirect3DSurface9 *pDestSurface) PURE;
	STDMETHOD(GetFrontBufferData)(UINT iSwapChain, IDirect3DSurface9 *pDestSurface) PURE;
	STDMETHOD(StretchRect)(IDirect3DSurface9 *pSourceSurface, const RECT *pSourceRect, IDirect3DSurface9 *pDestSurface, const RECT *pDestRect,
		D3DTEXTUREFILTERTYPE Filter) PURE;
	STDMETHOD(ColorFill)(IDirect3DSurface9 *pSurface, const RECT *pRect, D3DCOLOR color) PURE;
	STDMETHOD(CreateOffscreenPlainSurface)(UINT Width, UINT Height, D3DFORMAT Format, D3DPOOL Pool, IDirect3DSurface9 **ppSurface,
		HANDLE *pSharedHandle) PURE;
	STDMETHOD(SetRenderTarget)(DWORD RenderTargetIndex, IDirect3DSurface9 *pRenderTarget) PURE;
	STDMETHOD(GetRenderTarget)(DWORD RenderTargetIndex, IDirect3DSurface9 **ppRenderTarget) PURE;
	STDMETHOD(SetDepthStencilSurface)(IDirect3DSurface9 *pNewZStencil) PURE;
	STDMETHOD(GetDepthStencilSurface)(IDirect3DSurface9 **ppZStencilSurface) PURE;
	STDMETHOD(BeginScene)() PURE;
	STDMETHOD(EndScene)() PURE;
	STDMETHOD(Clear)(DWORD Count, const D3DRECT *pRects, DWORD Flags, D3DCOLOR Color, float Z, DWORD Stencil) PURE;
	STDMETHOD(SetTransform)(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) PURE;
	STDMETHOD(GetTransform)(D3DTRANSFORMSTATETYPE State, D3DMATRIX *pMatrix) PURE;
	STDMETHOD(MultiplyTransform)(D3DTRANSFORMSTATETYPE State, const D3DMATRIX *pMatrix) PURE;
	STDMETHOD(SetViewport)(const D3DVIEWPORT9 *pViewport) PURE;
	STDMETHOD(GetViewport)(D3DVIEWPORT9 *pViewport) PURE;
	STDMETHOD(SetMaterial)(const D3DMATERIAL9 *pMaterial) PURE;
	STDMETHOD(GetMaterial)(D3DMATERIAL9 *pMaterial) PURE;
	STDMETHOD(SetLight)(DWORD Index, const D3DLIGHT9 *pLight) PURE;
	STDMETHOD(GetLight)(DWORD Index, D3DLIGHT9 *pLight) PURE;
	STDMETHOD(LightEnable)(DWORD Index, BOOL Enable) PURE;
	STDMETHOD(GetLightEnable)(DWORD Index, BOOL *pEnable) PURE;
	STDMETHOD(SetClipPlane)(DWORD Index, const float *pPlane) PURE;
	STDMETHOD(GetClipPlane)(DWORD Index, float *pPlane) PURE;
	STDMETHOD(SetRenderState)(D3DRENDERSTATETYPE State, DWORD Value) PURE;
	STDMETHOD(GetRenderState)(D3DRENDERSTATETYPE State, DWORD *pValue) PURE;
	STDMETHOD(CreateStateBlock)(DWORD Type, IDirect3DStateBlock9 **ppSB) PURE;
	STDMETHOD(BeginStateBlock)() PURE;
	STDMETHOD(EndStateBlock)(IDirect3DStateBlock9 **ppSB) PURE;
	STDMETHOD(SetClipStatus)(const D3DCLIPSTATUS9 *pClipStatus) PURE;
	STDMETHOD(GetClipStatus)(D3DCLIPSTATUS9 *pClipStatus) PURE;
	STDMETHOD(GetTexture)(DWORD Stage, IDirect3DBaseTexture9 **ppTexture) PURE;
	STDMETHOD(SetTexture)(DWORD Stage, IDirect3DBaseTexture9 *pTexture) PURE;
	STDMETHOD(GetTextureStageState)(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD *pValue) PURE;
	STDMETHOD(SetTextureStageState)(DWORD Stage, D3DTEXTURESTAGESTATETYPE Type, DWORD Value) PURE;
	STDMETHOD(GetSamplerState)(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD *pValue) PURE;
	STDMETHOD(SetSamplerState)(DWORD Sampler, D3DSAMPLERSTATETYPE Type, DWORD Value) PURE;
	STDMETHOD(ValidateDevice)(DWORD *pNumPasses) PURE;
	STDMETHOD(SetPaletteEntries)(UINT PaletteNumber, const PALETTEENTRY *pEntries) PURE;
	STDMETHOD(GetPaletteEntries)(UINT PaletteNumber, PALETTEENTRY *pEntries) PURE;
	STDMETHOD(SetCurrentTexturePalette)(UINT PaletteNumber) PURE;
	STDMETHOD(GetCurrentTexturePalette)(UINT *PaletteNumber) PURE;
	STDMETHOD(SetScissorRect)(const RECT *pRect) PURE;
	STDMETHOD(GetScissorRect)(RECT *pRect) PURE;
	STDMETHOD(SetSoftwareVertexProcessing)(BOOL bSoftware) PURE;
	STDMETHOD_(BOOL, GetSoftwareVertexProcessing)() PURE;
	STDMETHOD(SetNPatchMode)(float nSegments) PURE;
	STDMETHOD_(float, GetNPatchMode)() PURE;
	STDMETHOD(DrawPrimitive)(D3DPRIMITIVETYPE PrimitiveType, UINT StartVertex, UINT PrimitiveCount) PURE;
	STDMETHOD(DrawIndexedPrimitive)(D3DPRIMITIVETYPE PrimitiveType, INT BaseVertexIndex, UINT MinVertexIndex, UINT NumVertices, UINT startIndex,
		UINT primCount) PURE;
	STDMETHOD(DrawPrimitiveUP)(D3DPRIMITIVETYPE PrimitiveType, UINT PrimitiveCount, const void *pVertexStreamZeroData,
		UINT VertexStreamZeroStride) PURE;
	STDMETHOD(DrawIndexedPrimitiveUP)(D3DPRIMITIVETYPE PrimitiveType, UINT MinVertexIndex, UINT NumVertices, UINT PrimitiveCount,
		const void *pIndexData, D3DFORMAT IndexDataFormat, const void *pVertexStreamZeroData, UINT VertexStreamZeroStride) PURE;
	STDMETHOD(ProcessVertices)(UINT SrcStartIndex, UINT DestIndex, UINT VertexCount, IDirect3DVertexBuffer9 *pDestBuffer,
		IDirect3DVertexDeclaration9 *pVertexDecl, DWORD Flags) PURE;
	STDMETHOD(CreateVertexDeclaration)(const D3DVERTEXELEMENT9 *pVertexElements, IDirect3DVertexDeclaration9 **ppDecl) PURE;
	STDMETHOD(SetVertexDeclaration)(IDirect3DVertexDeclaration9 *pDecl) PURE;
	STDMETHOD(GetVertexDeclaration)(IDirect3DVertexDeclaration9 **ppDecl) PURE;
	STDMETHOD(SetFVF)(DWORD FVF) PURE;
	STDMETHOD(GetFVF)(DWORD *pFVF) PURE;
	STDMETHOD(CreateVertexShader)(const DWORD *pFunction, IDirect3DVertexShader9 **ppShader) PURE;
	STDMETHOD(SetVertexShader)(IDirect3DVertexShader9 *pShader) PURE;
	STDMETHOD(GetVertexShader)(IDirect3DVertexShader9 **ppShader) PURE;
	STDMETHOD(SetVertexShaderConstantF)(UINT StartRegister, const float *pConstantData, UINT Vector4fCount) PURE;
	STDMETHOD(GetVertexShaderConstantF)(UINT StartRegister, float *pConstantData, UINT Vector4fCount) PURE;
	STDMETHOD(SetVertexShaderConstantI)(UINT StartRegister, const int *pConstantData, UINT Vector4iCount) PURE;
	STDMETHOD(GetVertexShaderConstantI)(UINT StartRegister, int *pConstantData, UINT Vector4iCount) PURE;
	STDMETHOD(SetVertexShaderConstantB)(UINT StartRegister, const BOOL *pConstantData, UINT BoolCount) PURE;
	STDMETHOD(GetVertexShaderConstantB)(UINT StartRegister, BOOL *pConstantData, UINT BoolCount) PURE;
	STDMETHOD(SetStreamSource)(UINT StreamNumber, IDirect3DVertexBuffer9 *pStreamData, UINT OffsetInBytes, UINT Stride) PURE;
	STDMETHOD(GetStreamSource)(UINT StreamNumber, IDirect3DVertexBuffer9 **ppStreamData, UINT *OffsetInBytes, UINT *pStride) PURE;
	STDMETHOD(SetStreamSourceFreq)(UINT StreamNumber, UINT Divider) PURE;
	STDMETHOD(GetStreamSourceFreq)(UINT StreamNumber, UINT *Divider) PURE;
	STDMETHOD(SetIndices)(IDirect3DIndexBuffer9 *pIndexData) PURE;
	STDMETHOD(GetIndices)(IDirect3DIndexBuffer9 **ppIndexData) PURE;
	STDMETHOD(CreatePixelShader)(const DWORD *pFunction, IDirect3DPixelShader9 **ppShader) PURE;
	STDMETHOD(SetPixelShader)(IDirect3DPixelShader9 *pShader) PURE;
};

DECLARE_INTERFACE_(IDirect3DVertexDeclaration9, IUnknown)
{
};

DECLARE_INTERFACE_(IDirect3DVertexShader9, IUnknown)
{
};

DECLARE_INTERFACE_(IDirect3DPixelShader9, IUnknown)
{
};

DECLARE_INTERFACE_(IDirect3DResource9, IUnknown)
{
	STDMETHOD(QueryInterface)(REFIID riid, void **ppvObj) PURE;
	STDMETHOD_(ULONG, AddRef)() PURE;
	STDMETHOD_(ULONG, Release)() PURE;
	STDMETHOD(GetDevice)(IDirect3DDevice9 **ppDevice) PURE;
	STDMETHOD(SetPrivateData)(REFGUID refguid, const void *pData, DWORD SizeOfData, DWORD Flags) PURE;
	STDMETHOD(GetPrivateData)(REFGUID refguid, void *pData, DWORD *pSizeOfData) PURE;
	STDMETHOD(FreePrivateData)(REFGUID refguid) PURE;
	STDMETHOD_(DWORD, SetPriority)(DWORD PriorityNew) PURE;
	STDMETHOD_(DWORD, GetPriority)() PURE;
	STDMETHOD_(void, PreLoad)() PURE;
	STDMETHOD_(D3DRESOURCETYPE, GetType)() PURE;
};

DECLARE_INTERFACE_(IDirect3DSurface9, IDirect3DResource9)
{
	STDMETHOD(GetContainer)(REFIID riid, void **ppContainer) PURE;
	STDMETHOD(GetDesc)(D3DSURFACE_DESC *pDesc) PURE;
	STDMETHOD(LockRect)(D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) PURE;
	STDMETHOD(UnlockRect)() PURE;
	STDMETHOD(GetDC)(HDC *phdc) PURE;
	STDMETHOD(ReleaseDC)(HDC hdc) PURE;
};

DECLARE_INTERFACE_(IDirect3DBaseTexture9, IDirect3DResource9)
{
	STDMETHOD_(DWORD, SetLOD)(DWORD LODNew) PURE;
	STDMETHOD_(DWORD, GetLOD)() PURE;
	STDMETHOD_(DWORD, GetLevelCount)() PURE;
	STDMETHOD(SetAutoGenFilterType)(D3DTEXTUREFILTERTYPE FilterType) PURE;
	STDMETHOD_(D3DTEXTUREFILTERTYPE, GetAutoGenFilterType)() PURE;
	STDMETHOD_(void, GenerateMipSubLevels)() PURE;
};

DECLARE_INTERFACE_(IDirect3DTexture9, IDirect3DBaseTexture9)
{
	STDMETHOD(GetLevelDesc)(UINT Level, D3DSURFACE_DESC *pDesc) PURE;
	STDMETHOD(GetSurfaceLevel)(UINT Level, IDirect3DSurface9 **ppSurfaceLevel) PURE;
	STDMETHOD(LockRect)(UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) PURE;
	STDMETHOD(UnlockRect)(UINT Level) PURE;
	STDMETHOD(AddDirtyRect)(const RECT *pDirtyRect) PURE;
};

enum D3DCUBEMAP_FACES {
	D3DCUBEMAP_FACE_POSITIVE_X = 0,
	D3DCUBEMAP_FACE_NEGATIVE_X = 1,
	D3DCUBEMAP_FACE_POSITIVE_Y = 2,
	D3DCUBEMAP_FACE_NEGATIVE_Y = 3,
	D3DCUBEMAP_FACE_POSITIVE_Z = 4,
	D3DCUBEMAP_FACE_NEGATIVE_Z = 5,
	D3DCUBEMAP_FACE_FORCE_DWORD = 0x7fffffff
};

DECLARE_INTERFACE_(IDirect3DCubeTexture9, IDirect3DBaseTexture9)
{
	STDMETHOD(GetLevelDesc)(UINT Level, D3DSURFACE_DESC *pDesc) PURE;
	STDMETHOD(GetCubeMapSurface)(D3DCUBEMAP_FACES FaceType, UINT Level, IDirect3DSurface9 **ppCubeMapSurface) PURE;
	STDMETHOD(LockRect)(D3DCUBEMAP_FACES FaceType, UINT Level, D3DLOCKED_RECT *pLockedRect, const RECT *pRect, DWORD Flags) PURE;
	STDMETHOD(UnlockRect)(D3DCUBEMAP_FACES FaceType, UINT Level) PURE;
	STDMETHOD(AddDirtyRect)(D3DCUBEMAP_FACES FaceType, const RECT *pDirtyRect) PURE;
};

DECLARE_INTERFACE_(IDirect3DVertexBuffer9, IDirect3DResource9)
{
	STDMETHOD(Lock)(UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags) PURE;
	STDMETHOD(Unlock)() PURE;
	STDMETHOD(GetDesc)(D3DVERTEXBUFFER_DESC *pDesc) PURE;
};

DECLARE_INTERFACE_(IDirect3DIndexBuffer9, IDirect3DResource9)
{
	STDMETHOD(Lock)(UINT OffsetToLock, UINT SizeToLock, void **ppbData, DWORD Flags) PURE;
	STDMETHOD(Unlock)() PURE;
	STDMETHOD(GetDesc)(D3DINDEXBUFFER_DESC *pDesc) PURE;
};

extern "C" IDirect3D9 * WINAPI Direct3DCreate9(UINT SDKVersion);

enum {
	D3DFVF_XYZ = 2,
	D3DFVF_XYZRHW = 4,
	D3DFVF_XYZB1 = 6,
	D3DFVF_XYZB2 = 8,
	D3DFVF_XYZB3 = 10,
	D3DFVF_POSITION_MASK = 0xe,
	D3DFVF_NORMAL = 0x10,
	D3DFVF_PSIZE = 0x20,
	D3DFVF_DIFFUSE = 0x40,
	D3DFVF_SPECULAR = 0x80,
	D3DFVF_TEXCOUNT_SHIFT = 8,
	D3DFVF_TEX1 = 0x100,
	D3DFVF_TEX2 = 0x200,
	D3DFVF_TEX3 = 0x300,
	D3DFVF_LASTBETA_UBYTE4 = 0x1000
};

#endif
