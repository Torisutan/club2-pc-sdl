// The file name is in the exe. Names: the Midtown Madness 2 linker map (vgl.obj), except the ones marked as ours.
#include "gfx/vgl.h"
#include "gfx/d3d9.h"
#include "gfx/dx9pipe.h"
#include "gfx/fvf.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "core/new.h"
#include "core/output.h"


// #line gives an allocation its original line number, which the exe holds.

// The vertex buffers for one format. Our names.
struct vglFormat {
	unsigned short BufferCount;                          // +0x00
	unsigned short VertexCount;                          // +0x02, in each buffer
	IDirect3DVertexBuffer9 **Buffers;                    // +0x04
	void *Data;                                          // +0x08, where vglBegin locked the buffer
	unsigned short Used;                                 // +0x0C, vertices in the current buffer
	unsigned short Current;                              // +0x0E
	unsigned int DrawFVF;                                // +0x10, 0: the same as FVF
	void (*Vertex)(float x, float y, float z);           // +0x14
	int VertexSize;                                      // +0x18
	unsigned int FVF;                                    // +0x1C
};

void (*vglVertex)(float x, float y, float z);
float vglCurrentS;
vglNormalVertex *vglCurrentNormalVertex;                 // our name
vglBufferVertex *vglCurrentVertex;
float vglCurrentT;
float vglCurrentNX;
gfxDrawMode vglMode;                                     // our name
vglBufferVertex *vglLastVertex;                          // our name
unsigned int vglCurrentColor;
float vglCurrentNY;
float vglCurrentNZ;
static vglFormat *vglFormats[10];                               // our name
int vglCount;
vglColorNormalVertex *vglCurrentColorNormalVertex;       // our name
static bool vglDrawing;                                         // our name
int vglFormatCount;                                      // our name
static vglFormat *vglCurrentFormat;                             // our name
static gfxViewport *vglSavedViewport;                           // our name

// 0x005FADA0
void vgl_VERTEX_VNT1(float x, float y, float z)
{
	vglNormalVertex *vertex = vglCurrentNormalVertex;
	vertex->x = x;
	vertex->y = y;
	vertex->z = z;
	vertex->nx = vglCurrentNX;
	vertex->ny = vglCurrentNY;
	vertex->nz = vglCurrentNZ;
	vertex->s = vglCurrentS;
	vertex->t = vglCurrentT;
	vglCurrentNormalVertex++;
}

// The name follows the others.
// 0x005FADF0
void vgl_VERTEX_VNCT1(float x, float y, float z)
{
	vglColorNormalVertex *vertex = vglCurrentColorNormalVertex;
	vertex->x = x;
	vertex->y = y;
	vertex->z = z;
	vertex->nx = vglCurrentNX;
	vertex->ny = vglCurrentNY;
	vertex->nz = vglCurrentNZ;
	vertex->Color = vglCurrentColor;
	vertex->s = vglCurrentS;
	vertex->t = vglCurrentT;
	vglCurrentColorNormalVertex++;
}

// Inline in vgl.h; its address is taken here.
// 0x0045CAA0
void vgl_VERTEX_VCT1(float x, float y, float z);

// 0x005FAE50
void vglKill()
{
	for (int i = 0; i < vglFormatCount; i++) {
		vglCurrentFormat = vglFormats[i];
		while (vglCurrentFormat->BufferCount) {
			vglCurrentFormat->BufferCount--;
			gfxReleaseResource(vglCurrentFormat->Buffers[vglCurrentFormat->BufferCount]);
		}
		vglCurrentFormat->VertexSize = 0;
		vglCurrentFormat->Used = 0;
		vglCurrentFormat->Current = 0;
		delete[] vglCurrentFormat->Buffers;
		delete vglFormats[i];
	}
	vglCurrentFormat = 0;
	vglFormatCount = 0;
	vglDrawing = false;
}

// Our name.
// 0x005FAEE0
vglFormat *vglCreateFormat(unsigned int fvf, int bufferCount, int vertexCount)
{
#line 198
	vglFormat *format = NEW vglFormat;
	format->VertexCount = vertexCount;
	format->Data = 0;
	format->Used = 0;
	format->DrawFVF = 0;
	format->VertexSize = 0;
	format->Vertex = 0;
	format->FVF = 0;
	format->Buffers = 0;
	format->BufferCount = bufferCount;

	switch (fvf) {
	case D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1:
		format->Vertex = vgl_VERTEX_VNT1;
		break;
	case D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1:
		format->Vertex = vgl_VERTEX_VCT1;
		break;
	case D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1:
		format->Vertex = vgl_VERTEX_VNCT1;
		break;
	}
	vglVertex = format->Vertex;
	format->FVF = fvf;
	format->VertexSize = gfxGetVertexSize(fvf);

	if (fvf) {
#line 221
		format->Buffers = NEW IDirect3DVertexBuffer9 *[format->BufferCount];
		for (int i = 0; i < format->BufferCount; i++)
			if (FAILED(gfxCreateVertexBuffer(format->VertexCount * format->VertexSize, D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, fvf,
				D3DPOOL_DEFAULT, &format->Buffers[i])))
				Quitf("vgl Vertex buffer allocation failed -- check pool sizes");
	}
	format->Used = 0;
	format->Current = 0;
	vglFormats[vglFormatCount++] = format;
	return format;
}

// Our name.
// 0x005FAFF0
void vglSelectFormat(vglFormat *format)
{
	vglCurrentFormat = format;
	vglVertex = format->Vertex;
}

// 0x005FB010
void vglSetFormat(unsigned int fvf, int bufferCount, int vertexCount)
{
	if (fvf) {
		int i;
		for (i = 0; i < vglFormatCount; i++)
			if (vglFormats[i]->BufferCount == bufferCount && vglFormats[i]->VertexCount == vertexCount && vglFormats[i]->FVF == fvf) {
				vglSelectFormat(vglFormats[i]);
				break;
			}
		if (i == vglFormatCount)
			vglSelectFormat(vglCreateFormat(fvf, bufferCount, vertexCount));
	}
}

// 0x005FB080
void vglRestartBuffers()
{
	if (vglCurrentFormat) {
		vglCurrentFormat->Used = vglCurrentFormat->VertexCount;
		vglCurrentFormat->Current = vglCurrentFormat->BufferCount - 1;
	}
}

// 0x005FB0A0
void vglBegin(gfxDrawMode mode, int count)
{
	vglMode = mode;
	vglCount = count;
	vglDrawing = true;

	if (vglCurrentFormat->Used + count <= vglCurrentFormat->VertexCount) {
		vglCurrentFormat->Buffers[vglCurrentFormat->Current]->Lock(vglCurrentFormat->Used * vglCurrentFormat->VertexSize,
			count * vglCurrentFormat->VertexSize, &vglCurrentFormat->Data, D3DLOCK_NOOVERWRITE);
	} else {
		if (++vglCurrentFormat->Current == vglCurrentFormat->BufferCount)
			vglCurrentFormat->Current = 0;
		vglCurrentFormat->Used = 0;
		vglCurrentFormat->Buffers[vglCurrentFormat->Current]->Lock(0, count * vglCurrentFormat->VertexSize, &vglCurrentFormat->Data,
			D3DLOCK_DISCARD);
	}

	vglLastVertex = 0;
	if (vglCurrentFormat->FVF & D3DFVF_NORMAL) {
		if (vglCurrentFormat->FVF & D3DFVF_DIFFUSE)
			vglCurrentColorNormalVertex = (vglColorNormalVertex *)vglCurrentFormat->Data;
		else
			vglCurrentNormalVertex = (vglNormalVertex *)vglCurrentFormat->Data;
	} else {
		vglCurrentVertex = (vglBufferVertex *)vglCurrentFormat->Data;
		vglLastVertex = vglCurrentVertex + count;
	}
}

// 0x005FB180
void vglEnd()
{
	vglDrawing = false;
	if (vglCount) {
		gfxSetVertexShader(0);
		lpD3DDevice->SetFVF(vglCurrentFormat->DrawFVF ? vglCurrentFormat->DrawFVF : vglCurrentFormat->FVF);

		int primitives = 0;
		switch (vglMode) {
		case gfxPoints:
			primitives = vglCount;
			break;
		case gfxLines:
			primitives = vglCount >> 1;
			break;
		case gfxLineStrip:
			primitives = vglCount - 1;
			break;
		case gfxTriangles:
			primitives = vglCount * 0x5556 >> 16;        // a third
			break;
		case gfxTriangleStrip:
		case gfxTriangleFan:
			primitives = vglCount - 2;
			break;
		}

		vglCurrentFormat->Buffers[vglCurrentFormat->Current]->Unlock();
		lpD3DDevice->SetStreamSource(0, vglCurrentFormat->Buffers[vglCurrentFormat->Current], 0, vglCurrentFormat->VertexSize);
		lpD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)vglMode, vglCurrentFormat->Used, primitives);
		vglCurrentFormat->Used += vglCount;
	}
}

// 0x005FB290
void vglBindTexture(gfxTexture *texture)
{
	gfxRenderState::SetTexture(texture);
}

// 0x005FB2A0
void vglSetScreenMode(bool enable)
{
	if (enable) {
		vglSavedViewport = gfxPipeline::m_Viewport;
		gfxPipeline::SetViewport(gfxPipeline::VP);
	} else {
		gfxPipeline::SetViewport(vglSavedViewport);
		vglSavedViewport = 0;
	}
}

// 0x005FB2E0
void rglWorldIdentity()
{
	gfxRenderState::SetWorld(gfxIdentity);
}

// 0x005FB2F0
void vglEnd(int count)
{
	vglLastVertex = 0;
	vglCount = count;
	vglEnd();
}
