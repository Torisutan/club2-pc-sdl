// The file name is in the exe. Names: the Midtown Madness 2 linker map (vgl.obj), except the ones marked as ours.
#include "gfx/vgl.h"
#include "gfx/glpipe.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "core/output.h"


enum { MaxVertices = 1024 };

float vglCurrentS;
float vglCurrentT;
unsigned int vglCurrentColor;
vglBufferVertex *vglCurrentVertex;
int vglCount;
static vglBufferVertex Vertices[MaxVertices];
static gfxDrawMode vglMode;                              // our name
static gfxViewport *vglSavedViewport;                    // our name

static const gfxVertexLayout Layout = { false, false, sizeof(vglBufferVertex), { 0, 12, 16, -1, -1, -1 } };

// Inline in vgl.h; its address is taken here.
// 0x0045CAA0
void vgl_VERTEX_VCT1(float x, float y, float z);

// 0x005FB0A0
void vglBegin(gfxDrawMode mode, int count)
{
	if (count > MaxVertices)
		Quitf("vglBegin: %d vertices are too many", count);
	vglMode = mode;
	vglCount = count;
	vglCurrentVertex = Vertices;
}

// 0x005FB180
void vglEnd()
{
	if (vglCount) {
		gfxRenderState::SetVertexProgram(gfxVertexModel);
		gfxDrawVertices(vglMode, Vertices, vglCount, Layout);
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
	vglCount = count;
	vglEnd();
}
