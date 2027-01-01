// The file name and all names are ours: nothing in the exe names these functions.
#include "gfx/sprites.h"
#include "gfx/dx9pipe.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "vector/vector2.h"
#include "vector/vector4.h"


enum { AngleCount = 128 };								// for half a turn
enum { BatchSize = 64 };

// What a picture shows of its texture.
struct SpriteTexels {
	float Left, Top, Right, Bottom;
};

struct SpriteVertex {
	enum { Format = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1 };

	float X, Y, Z, Rhw;
	unsigned int Color;
	float U, V;
};

static bool SavedLighting;
static int CurrentCorners;
// The scale of the projection that Corners is for.
static Vector2 CornerScales[2];
// Where two corners of a sprite are, for each angle in half a turn. The other two are opposite.
static Vector4 Corners[2][AngleCount];
static gfxCullMode SavedCull;
static SpriteTexels Texels1[1 * 1];
static SpriteTexels Texels2[2 * 2];
static SpriteTexels Texels4[4 * 4];
static SpriteTexels Texels8[8 * 8];
static SpriteTexels *TexelTables[9] = { 0, Texels1, Texels2, 0, Texels4, 0, 0, 0, Texels8 };

// Two triangles for each sprite.
#define QUAD(i) (i) * 4, (i) * 4 + 1, (i) * 4 + 2, (i) * 4 + 2, (i) * 4 + 1, (i) * 4 + 3
#define QUADS4(i) QUAD(i), QUAD((i) + 1), QUAD((i) + 2), QUAD((i) + 3)
#define QUADS16(i) QUADS4(i), QUADS4((i) + 4), QUADS4((i) + 8), QUADS4((i) + 12)
static unsigned short Indices[BatchSize * 6] = { QUADS16(0), QUADS16(16), QUADS16(32), QUADS16(48) };

static int NextCorners = 1;
static bool FirstTime = true;

// 0x005FB580
static void MakeTexels(float *texels, int size)
{
	float scale = 1.0f / size;
	float inset = scale * 0.05f;
	for (int i = 0; i < size; i++) {
		float top = i * scale;
		for (int j = 0; j < size; j++) {
			float left = j * scale;
			*texels++ = left + inset;
			*texels++ = top + inset;
			*texels++ = left + scale - inset;
			*texels++ = top + scale - inset;
		}
	}
}

// 0x005FB620
void MakeCorners(Vector4 *corners, float scaleX, float scaleY)
{
	for (int i = 0; i < AngleCount; i++) {
		float angle = i * 2 * (PI / 256.0f);
		float cosine = (float)cos(angle);
		float sine = (float)sin(angle);
		Vector2 corner(-1.0f, -1.0f);
		float x = corner.x * cosine - corner.y * sine;
		float y = corner.x * sine + corner.y * cosine;
		corners[i].Set(x * scaleX, y * scaleY, -(y * scaleX), x * scaleY);
	}
}

// 0x005FB6A0
void gfxBeginSprites()
{
	if (FirstTime) {
		FirstTime = false;
		MakeTexels(&Texels1[0].Left, 1);
		MakeTexels(&Texels2[0].Left, 2);
		MakeTexels(&Texels4[0].Left, 4);
		MakeTexels(&Texels8[0].Left, 8);
		CornerScales[0].Zero();
		CornerScales[1].Zero();
	}

	const Matrix44 &projection = gfxPipeline::m_Viewport->m_Projection;
	if (projection.a.x == CornerScales[0].x && projection.b.y == CornerScales[0].y) {
		CurrentCorners = 0;
		NextCorners = 1;
	} else if (projection.a.x == CornerScales[1].x && projection.b.y == CornerScales[1].y) {
		CurrentCorners = 1;
		NextCorners = 0;
	} else {
		CurrentCorners = NextCorners;
		NextCorners = 1 - NextCorners;
		CornerScales[CurrentCorners].x = projection.a.x;
		CornerScales[CurrentCorners].y = projection.b.y;
		MakeCorners(Corners[CurrentCorners], projection.a.x, projection.b.y);
	}

	if (!gfxHardwareOnly)
		lpD3DDevice->SetSoftwareVertexProcessing(TRUE);
	SavedLighting = gfxRenderState::GetLighting();
	SavedCull = gfxRenderState::GetCull();
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetCull(gfxCullNone);
}

// 0x005FB810
void gfxDrawSprites(int gridSize, const gfxSprite *sprites, const gfxSpriteFrame *frames, int count)
{
	if (!frames) {
		float size = 0.45f;
		gfxSetRenderState(D3DRS_POINTSPRITEENABLE, TRUE);
		gfxSetRenderState(D3DRS_POINTSCALEENABLE, TRUE);
		gfxSetRenderState(D3DRS_POINTSCALE_A, 0);
		gfxSetRenderState(D3DRS_POINTSCALE_B, 0);
		gfxSetRenderState(D3DRS_POINTSCALE_C, *(DWORD *)&size);
		gfxSetVertexShader(0);
		lpD3DDevice->SetFVF(gfxSprite::Format);
		lpD3DDevice->DrawPrimitiveUP(D3DPT_POINTLIST, count, sprites, sizeof(gfxSprite));
		gfxSetRenderState(D3DRS_POINTSPRITEENABLE, FALSE);
		gfxSetRenderState(D3DRS_POINTSCALEENABLE, FALSE);
		return;
	}

	gfxRenderState::SetClipping(false);
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(SpriteVertex::Format);
	const Matrix44 &composite = gfxRenderState::GetComposite();
	const SpriteTexels *texels = TexelTables[gridSize];
	const Matrix44 &screen = gfxPipeline::m_Viewport->Screen;
	for (int start = 0; start < count; start += BatchSize) {
		SpriteVertex vertices[BatchSize * 4];
		int batch = count - start;
		if (batch > BatchSize)
			batch = BatchSize;
		int vertexCount = 0;
		for (int i = 0; i < batch; i++) {
			const gfxSprite &sprite = sprites[i];
			float z = composite.a.z * sprite.Position.x + composite.b.z * sprite.Position.y + composite.c.z * sprite.Position.z + composite.d.z;
			float w = composite.a.w * sprite.Position.x + composite.b.w * sprite.Position.y + composite.c.w * sprite.Position.z + composite.d.w;
			if (-w > z || z > w)
				continue;
			int angle = frames[i].Angle;
			float x = composite.a.x * sprite.Position.x + composite.b.x * sprite.Position.y + composite.c.x * sprite.Position.z + composite.d.x;
			float y = composite.a.y * sprite.Position.x + composite.b.y * sprite.Position.y + composite.c.y * sprite.Position.z + composite.d.y;
			float rhw = 1.0f / w;
			float scaleX = screen.a.x;
			float scaleY = screen.b.y;
			float offsetX = screen.d.x;
			float offsetY = screen.d.y;
			float size = sprite.Size;
			unsigned int color = sprite.Color;
			for (int j = 0; j < 4; j++) {
				vertices[vertexCount + j].Z = z * rhw;
				vertices[vertexCount + j].Rhw = rhw;
				vertices[vertexCount + j].Color = color;
			}
			if (angle >= AngleCount) {
				angle -= AngleCount;
				size = -size;
			}
			float x0 = Corners[CurrentCorners][angle].x * size;
			vertices[vertexCount + 0].X = scaleX * ((x + x0) * rhw) + offsetX;
			float y0 = Corners[CurrentCorners][angle].y * size;
			vertices[vertexCount + 0].Y = scaleY * ((y + y0) * rhw) + offsetY;
			float x1 = Corners[CurrentCorners][angle].z * size;
			vertices[vertexCount + 1].X = scaleX * ((x + x1) * rhw) + offsetX;
			float y1 = Corners[CurrentCorners][angle].w * size;
			vertices[vertexCount + 1].Y = scaleY * ((y + y1) * rhw) + offsetY;
			vertices[vertexCount + 2].X = scaleX * ((x - x1) * rhw) + offsetX;
			vertices[vertexCount + 2].Y = scaleY * ((y - y1) * rhw) + offsetY;
			vertices[vertexCount + 3].X = scaleX * ((x - x0) * rhw) + offsetX;
			vertices[vertexCount + 3].Y = scaleY * ((y - y0) * rhw) + offsetY;
			int frame = frames[i].Frame;
			vertices[vertexCount + 0].U = vertices[vertexCount + 2].U = texels[frame].Left;
			vertices[vertexCount + 0].V = vertices[vertexCount + 1].V = texels[frame].Top;
			vertices[vertexCount + 1].U = vertices[vertexCount + 3].U = texels[frame].Right;
			vertices[vertexCount + 2].V = vertices[vertexCount + 3].V = texels[frame].Bottom;
			vertexCount += 4;
		}
		sprites += batch;
		frames += batch;
		if (vertexCount > 0)
			lpD3DDevice->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, vertexCount, vertexCount >> 1, Indices, D3DFMT_INDEX16, vertices,
				sizeof(SpriteVertex));
	}
	gfxRenderState::SetClipping(true);
}

// 0x005FBD50
void gfxEndSprites()
{
	gfxRenderState::SetLighting(SavedLighting);
	gfxRenderState::SetCull(SavedCull);
	if (!gfxHardwareOnly)
		lpD3DDevice->SetSoftwareVertexProcessing(FALSE);
}
