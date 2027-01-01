// The Direct3D side of gfxPipeline, for the files of this library. The file is dx9pipe.c; lpD3DDevice is a name from fireboyd78 and
// the others are ours.
#ifndef GFX_DX9PIPE_H
#define GFX_DX9PIPE_H

#include "gfx/d3d9.h"

extern IDirect3DDevice9 *lpD3DDevice;
extern bool gfxHardwareOnly;							// 0x00858710, the graphics card does all the work with vertices
extern int gfxHasPixelShaders;							// 0x0085A9A0, version 1.1 or higher
extern unsigned int gfxMaxTextures;						// 0x00858708, that can be used at the same time

// These work like the methods of the device. What is in D3DPOOL_DEFAULT is made again after the device was lost, so *result must stay
// where it is until gfxReleaseResource.
HRESULT gfxCreateTexture(UINT width, UINT height, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DTexture9 **result);
HRESULT gfxCreateCubeTexture(UINT size, UINT levels, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DCubeTexture9 **result);
HRESULT gfxCreateDepthStencilSurface(UINT width, UINT height, D3DFORMAT format, D3DMULTISAMPLE_TYPE multiSample, IDirect3DSurface9 **result);
HRESULT gfxCreateVertexBuffer(UINT size, DWORD usage, DWORD fvf, D3DPOOL pool, IDirect3DVertexBuffer9 **result);
HRESULT gfxCreateIndexBuffer(UINT size, DWORD usage, D3DFORMAT format, D3DPOOL pool, IDirect3DIndexBuffer9 **result);
void gfxReleaseResource(IUnknown *resource);

// What the device was told last, so that it is told only changes. The names are ours.
struct gfxCachedState {
	bool Valid;
	DWORD Value;
};
extern gfxCachedState gfxRenderStates[210];				// 0x00859B38
extern DWORD gfxSamplerStates[8][14];					// 0x0085A7D8
extern DWORD gfxTextureStageStates[8][33];				// 0x0085A9A8

// The exe has a copy that is not inlined at 0x004C41D0.
inline HRESULT gfxSetRenderState(D3DRENDERSTATETYPE state, DWORD value)
{
	if (gfxRenderStates[state].Value != value || !gfxRenderStates[state].Valid) {
		gfxRenderStates[state].Value = value;
		gfxRenderStates[state].Valid = true;
		return lpD3DDevice->SetRenderState(state, value);
	}
	return D3D_OK;
}

// The exe has a copy that is not inlined at 0x004C4220.
inline HRESULT gfxSetSamplerState(DWORD sampler, D3DSAMPLERSTATETYPE state, DWORD value)
{
	if (gfxSamplerStates[sampler][state] != value) {
		gfxSamplerStates[sampler][state] = value;
		return lpD3DDevice->SetSamplerState(sampler, state, value);
	}
	return D3D_OK;
}

inline HRESULT gfxSetTextureStageState(DWORD stage, D3DTEXTURESTAGESTATETYPE state, DWORD value)
{
	if (gfxTextureStageStates[stage][state] != value) {
		gfxTextureStageStates[stage][state] = value;
		return lpD3DDevice->SetTextureStageState(stage, state, value);
	}
	return D3D_OK;
}

HRESULT gfxCreateVertexDeclaration(const D3DVERTEXELEMENT9 *elements, IDirect3DVertexDeclaration9 **result);
HRESULT gfxCreateVertexShader(const DWORD *function, IDirect3DVertexShader9 **result);
int gfxReleaseShader(IUnknown *shader);
void gfxSetVertexShader(IDirect3DVertexShader9 *shader);	// does nothing if it is the current one
HRESULT gfxCreatePixelShader(const DWORD *function, IDirect3DPixelShader9 **result);
HRESULT gfxSetPixelShader(IDirect3DPixelShader9 *shader);	// does nothing if it is the current one
IDirect3DTexture9 *gfxGetLastFrameTexture();			// 0x005F00A0
IDirect3DTexture9 *gfxGetFrameTexture();				// 0x005F0090

// How large a pixel of the frame texture is.
extern float gfxFrameTexelWidth;						// 0x0085AE4C
extern float gfxFrameTexelHeight;						// 0x0085AE50

// A corner of a rectangle on the screen.
struct gfxScreenVertex {
	enum { Format = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_SPECULAR | D3DFVF_TEX1 };

	float X, Y, Z;
	float InvW;
	unsigned int Color;
	unsigned int Specular;
	float U, V;
};

// A mode of the screen.
struct gfxDisplayMode {
	int Width;
	int Height;
	int Depth;                                           // bits
	int Format;                                          // D3DFORMAT
};

// A graphics card.
struct gfxAdapter {
	D3DADAPTER_IDENTIFIER9 Identifier;                   // +0x000
	D3DCAPS9 Caps;                                       // +0x44C
	int ModeCount;                                       // +0x57C
	gfxDisplayMode *Modes;                               // +0x580
};
extern gfxAdapter *gfxAdapters;							// 0x0085A99C

#endif
