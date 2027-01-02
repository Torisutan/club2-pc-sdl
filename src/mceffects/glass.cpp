// Panes of glass that break into pieces. The file name is in the exe; the names are ours.
#include "mceffects/glass.h"

#include "core/new.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "mcbanger/banger.h"
#include "mclevel/level.h"
#include "vector/vector4.h"
#include "gfx/pipeline.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcbanger/bangertype.h"
#include "vector/sumorder.h"


mcGlassMgr *GLASSMGR;                                    // 0x006B1528
datRandom GlassRandom;                                   // 0x00662E34, so that the pieces of a pane always fly the same way

// 0x0050F4F0
mcGlass *mcGlassMgr::Find(const mcBanger *banger)
{
	for (mcGlass *glass = First; glass; glass = glass->Next) {
		if (glass->Banger == banger)
			return glass;
	}
	return 0;
}

// 0x0050F520
mcGlass::mcGlass(const mcBanger *banger)
{
	Banger = banger;
	Matrix.Set(banger->Matrix);
	Slot = 0;
	Matrix.d.y += 1.5f;
}


enum {
	MAX_SHATTERED = 4,                                   // panes with pieces at a time
	EDGE_PARTS = 6,
	NUM_RINGS = 6,
	MAX_PIECES = 4 * EDGE_PARTS * (NUM_RINGS - 1),
	MAX_BATCH = 170                                      // pieces for one vglBegin
};

int NumPieces[MAX_SHATTERED];                            // 0x006B1518

int NextSlot;                                            // 0x006B152C

mcGlassPiece Pieces[MAX_SHATTERED][MAX_PIECES];          // 0x006B1530

// 0x0050F590
void mcGlass::Shatter()
{
	float width = fabsf(Banger->Model.GetType()->Glass->Width) * 0.5f;
	float height = fabsf(Banger->Model.GetType()->Glass->Height) * 0.5f;
	float texWidth = Banger->Model.GetType()->Glass->Unknown44;
	float texHeight = Banger->Model.GetType()->Glass->Unknown48;
	Slot = NextSlot++;
	if (NextSlot > MAX_SHATTERED - 1)
		NextSlot = 0;
	int count = 0;
	int i, j;
	Vector3 start1(-width, height, 0.0f);
	Vector3 end1(width, height, 0.0f);
	for (i = 0; i < EDGE_PARTS; i++) {
		Vector3 points[NUM_RINGS * 2];
		points[0].Lerp(i / (float)EDGE_PARTS, start1, end1);
		points[1].Lerp((i + 1) / (float)EDGE_PARTS, start1, end1);
		for (j = 2; j < NUM_RINGS * 2; j += 2) {
			if (j == NUM_RINGS) {
				points[j] = Impact;
				points[j + 1] = Impact;
			} else {
				float part = j * (1.0f / (NUM_RINGS * 2.0f));
				float t0 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				float t1 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				points[j].Lerp(t0, points[j - 2], Impact);
				points[j + 1].Lerp(t1, points[j - 1], Impact);
			}
			Vector3 middle;
			middle = points[j - 2] + points[j - 1] + points[j] + points[j + 1];
			middle.Scale(0.25f);
			Pieces[Slot][count].Corners[0] = points[j - 2] - middle;
			Pieces[Slot][count].Corners[1] = points[j - 1] - middle;
			Pieces[Slot][count].Corners[2] = points[j] - middle;
			Pieces[Slot][count].Corners[3] = points[j + 1] - middle;
			Pieces[Slot][count].TexCoords[0].x = (points[j - 2].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[0].y = (points[j - 2].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[1].x = (points[j - 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[1].y = (points[j - 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[2].x = (points[j].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[2].y = (points[j].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[3].x = (points[j + 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[3].y = (points[j + 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].Matrix.Identity();
			Pieces[Slot][count].Matrix.d = middle;
			count++;
		}
	}
	Vector3 start2(-width, -height, 0.0f);
	Vector3 end2(width, -height, 0.0f);
	for (i = 0; i < EDGE_PARTS; i++) {
		Vector3 points[NUM_RINGS * 2];
		points[0].Lerp(i / (float)EDGE_PARTS, start2, end2);
		points[1].Lerp((i + 1) / (float)EDGE_PARTS, start2, end2);
		for (j = 2; j < NUM_RINGS * 2; j += 2) {
			if (j == NUM_RINGS) {
				points[j] = Impact;
				points[j + 1] = Impact;
			} else {
				float part = j * (1.0f / (NUM_RINGS * 2.0f));
				float t0 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				float t1 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				points[j].Lerp(t0, points[j - 2], Impact);
				points[j + 1].Lerp(t1, points[j - 1], Impact);
			}
			Vector3 middle;
			middle = points[j - 2] + points[j - 1] + points[j] + points[j + 1];
			middle.Scale(0.25f);
			Pieces[Slot][count].Corners[0] = points[j - 2] - middle;
			Pieces[Slot][count].Corners[1] = points[j - 1] - middle;
			Pieces[Slot][count].Corners[2] = points[j] - middle;
			Pieces[Slot][count].Corners[3] = points[j + 1] - middle;
			Pieces[Slot][count].TexCoords[0].x = (points[j - 2].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[0].y = (points[j - 2].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[1].x = (points[j - 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[1].y = (points[j - 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[2].x = (points[j].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[2].y = (points[j].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[3].x = (points[j + 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[3].y = (points[j + 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].Matrix.Identity();
			Pieces[Slot][count].Matrix.d = middle;
			count++;
		}
	}
	Vector3 start3(-width, -height, 0.0f);
	Vector3 end3(-width, height, 0.0f);
	for (i = 0; i < EDGE_PARTS; i++) {
		Vector3 points[NUM_RINGS * 2];
		points[0].Lerp(i / (float)EDGE_PARTS, start3, end3);
		points[1].Lerp((i + 1) / (float)EDGE_PARTS, start3, end3);
		for (j = 2; j < NUM_RINGS * 2; j += 2) {
			if (j == NUM_RINGS) {
				points[j] = Impact;
				points[j + 1] = Impact;
			} else {
				float part = j * (1.0f / (NUM_RINGS * 2.0f));
				float t0 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				float t1 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				points[j].Lerp(t0, points[j - 2], Impact);
				points[j + 1].Lerp(t1, points[j - 1], Impact);
			}
			Vector3 middle;
			middle = points[j - 2] + points[j - 1] + points[j] + points[j + 1];
			middle.Scale(0.25f);
			Pieces[Slot][count].Corners[0] = points[j - 2] - middle;
			Pieces[Slot][count].Corners[1] = points[j - 1] - middle;
			Pieces[Slot][count].Corners[2] = points[j] - middle;
			Pieces[Slot][count].Corners[3] = points[j + 1] - middle;
			Pieces[Slot][count].TexCoords[0].x = (points[j - 2].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[0].y = (points[j - 2].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[1].x = (points[j - 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[1].y = (points[j - 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[2].x = (points[j].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[2].y = (points[j].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[3].x = (points[j + 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[3].y = (points[j + 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].Matrix.Identity();
			Pieces[Slot][count].Matrix.d = middle;
			count++;
		}
	}
	Vector3 start4(width, -height, 0.0f);
	Vector3 end4(width, height, 0.0f);
	for (i = 0; i < EDGE_PARTS; i++) {
		Vector3 points[NUM_RINGS * 2];
		points[0].Lerp(i / (float)EDGE_PARTS, start4, end4);
		points[1].Lerp((i + 1) / (float)EDGE_PARTS, start4, end4);
		for (j = 2; j < NUM_RINGS * 2; j += 2) {
			if (j == NUM_RINGS) {
				points[j] = Impact;
				points[j + 1] = Impact;
			} else {
				float part = j * (1.0f / (NUM_RINGS * 2.0f));
				float t0 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				float t1 = (1.0f + (GlassRandom.frand() * 2.0f - 1.0f)) * part;
				points[j].Lerp(t0, points[j - 2], Impact);
				points[j + 1].Lerp(t1, points[j - 1], Impact);
			}
			Vector3 middle;
			middle = points[j - 2] + points[j - 1] + points[j] + points[j + 1];
			middle.Scale(0.25f);
			Pieces[Slot][count].Corners[0] = points[j - 2] - middle;
			Pieces[Slot][count].Corners[1] = points[j - 1] - middle;
			Pieces[Slot][count].Corners[2] = points[j] - middle;
			Pieces[Slot][count].Corners[3] = points[j + 1] - middle;
			Pieces[Slot][count].TexCoords[0].x = (points[j - 2].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[0].y = (points[j - 2].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[1].x = (points[j - 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[1].y = (points[j - 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[2].x = (points[j].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[2].y = (points[j].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].TexCoords[3].x = (points[j + 1].x + width) / (width * 2.0f) * texWidth;
			Pieces[Slot][count].TexCoords[3].y = (points[j + 1].y + height) / (height * 2.0f) * texHeight;
			Pieces[Slot][count].Matrix.Identity();
			Pieces[Slot][count].Matrix.d = middle;
			count++;
		}
	}
	NumPieces[Slot] = count;
}


// 0x00510BF0
void mcGlass::Draw()
{
	if (!Banger->BreakFlags) {
		float width = Banger->Model.GetType()->Glass->Width * 0.5f;
		float height = Banger->Model.GetType()->Glass->Height * 0.5f;
		Vector4 sphere(Matrix.d.x, Matrix.d.y, Matrix.d.z, width + height);
		if (!gfxPipeline::m_Viewport->IsSphereVisible(sphere))
			return;
		float texWidth = Banger->Model.GetType()->Glass->Unknown44;
		float texHeight = Banger->Model.GetType()->Glass->Unknown48;
		gfxRenderState::SetTexture(Banger->Model.GetType()->Glass->Texture);
		Vector3 corners[4];
		corners[0].Set(-width, -height, 0.0f);
		corners[1].Set(-width, height, 0.0f);
		corners[2].Set(width, -height, 0.0f);
		corners[3].Set(width, height, 0.0f);
		TransformInOrder<231, 123, 123>(corners[0], corners[0], Matrix);
		TransformInOrder<231, 123, 123>(corners[1], corners[1], Matrix);
		TransformInOrder<231, 123, 123>(corners[2], corners[2], Matrix);
		TransformInOrder<231, 123, 123>(corners[3], corners[3], Matrix);
		vglBegin(gfxTriangleStrip, 4);
		vglColor(Color);
		vglTexCoord2f(0.0f, 0.0f);
		vgl_VERTEX_VCT1(corners[0]);
		vglTexCoord2f(0.0f, texHeight);
		vgl_VERTEX_VCT1(corners[1]);
		vglTexCoord2f(texWidth, 0.0f);
		vgl_VERTEX_VCT1(corners[2]);
		vglTexCoord2f(texWidth, texHeight);
		vgl_VERTEX_VCT1(corners[3]);
		vglEnd();
	} else {
		float time = Banger->GetTimeSinceBreak();
		if (time > 3.0f)
			return;
		unsigned int color;
		{
			Vector4 light = LEVEL->FUN_00519330(5, Banger->Matrix.d);
			color = PackColor(light.x, light.y, light.z, 1.0f);
		}
		gfxRenderState::SetTexture(Banger->Model.GetType()->Glass->Texture);
		Matrix34 matrix;
		matrix = Banger->Model.GetType()->Glass->Matrix;
		float radius2 = ImpactRadius * ImpactRadius;
		Vector3 impactVelocity = ImpactVelocity;
		Vector3 impact = Impact;
		float invWidth2 = 1.0f / (Banger->Model.GetType()->Glass->Width * Banger->Model.GetType()->Glass->Width);
		int drawn = 0;
		int batch = NumPieces[Slot];
		if (batch >= MAX_BATCH)
			batch = MAX_BATCH;
		vglBegin(gfxTriangles, batch * 6);
		for (int i = 0; i < NumPieces[Slot]; i++) {
			if (drawn >= batch) {
				batch = NumPieces[Slot] - i;
				if (batch > MAX_BATCH)
					batch = MAX_BATCH;
				vglEnd();
				vglBegin(gfxTriangles, batch * 6);
				drawn = 0;
			}
			GlassRandom.SetSeed((int)(i * Matrix.d.x * Matrix.d.z * Matrix.d.y));
			Vector3 middle;
			middle = Pieces[Slot][i].Matrix.d;
			Vector3 axis;
			axis.x = GlassRandom.frand(2.0f);
			axis.y = GlassRandom.frand(2.0f);
			axis.z = GlassRandom.frand(2.0f);
			axis.Normalize();
			float spin = GlassRandom.frand() * 30.0f;
			Vector3 delta;
			delta.Subtract(middle, impact);
			float distance2 = Mag2(delta.x, delta.y, delta.z);
			Vector3 velocity;
			Vector3 offset;
			float angle;
			if (distance2 < radius2) {
				float x = GlassRandom.frand(2.0f);
				velocity.x = x * 5.0f + impactVelocity.x;
				float y = GlassRandom.frand(4.0f);
				velocity.y = y * 5.0f + impactVelocity.y;
				float z = GlassRandom.frand(2.0f);
				velocity.z = z * 5.0f + impactVelocity.z;
				offset.x = velocity.x * time;
				offset.y = time * time * -9.8f;
				offset.y += velocity.y * time;
				offset.z = velocity.z * time;
				angle = spin * time;
			} else {
				float delay = (distance2 - radius2) * invWidth2;
				if (time > delay) {
					float fallTime = time - delay;
					velocity.x = GlassRandom.frand(1.0f);
					velocity.y = GlassRandom.frand(1.0f);
					velocity.z = GlassRandom.frand(1.0f);
					offset.x = velocity.x * fallTime;
					offset.y = fallTime * fallTime * -9.8f;
					offset.y += velocity.y * fallTime;
					offset.z = velocity.z * fallTime;
				} else {
					offset.Zero();
				}
				angle = 0.0f;
			}
			Matrix34 pieceMatrix;
			pieceMatrix.Identity();
			pieceMatrix.Rotate(axis, angle);
			pieceMatrix.d = offset + Pieces[Slot][i].Matrix.d;
			matrix.Dot(pieceMatrix, Matrix);
			Vector3 corners[4];
			matrix.Transform(Pieces[Slot][i].Corners[0], corners[0]);
			TransformInOrder<231, 123, 123>(corners[1], Pieces[Slot][i].Corners[1], matrix);
			TransformInOrder<123, 231, 231>(corners[2], Pieces[Slot][i].Corners[2], matrix);
			TransformInOrder<231, 123, 123>(corners[3], Pieces[Slot][i].Corners[3], matrix);
			vglColor(color);
			vglTexCoord2f(Pieces[Slot][i].TexCoords[0]);
			vgl_VERTEX_VCT1(corners[0]);
			vglTexCoord2f(Pieces[Slot][i].TexCoords[1]);
			vgl_VERTEX_VCT1(corners[1]);
			vglTexCoord2f(Pieces[Slot][i].TexCoords[2]);
			vgl_VERTEX_VCT1(corners[2]);
			vglTexCoord2f(Pieces[Slot][i].TexCoords[1]);
			vgl_VERTEX_VCT1(corners[1]);
			vglTexCoord2f(Pieces[Slot][i].TexCoords[3]);
			vgl_VERTEX_VCT1(corners[3]);
			vglTexCoord2f(Pieces[Slot][i].TexCoords[2]);
			vgl_VERTEX_VCT1(corners[2]);
			drawn++;
		}
		vglEnd();
	}
}

// 0x00511990
void mcGlass::InitLight()
{
	Vector4 light = LEVEL->FUN_00519330(5, Banger->Matrix.d);
	Color = PackColor((const Vector3 &)light);
}

// 0x00511A00
void mcGlassMgr::Add(const mcBanger *banger)
{
	mcGlass *glass = NEW mcGlass(banger);
	glass->Next = First;
	First = glass;
}

// 0x00511A40
void mcGlassMgr::InitLights()
{
	for (mcGlass *glass = First; glass; glass = glass->Next)
		glass->InitLight();
}

// 0x00511A60
void mcGlassMgr::Draw()
{
	bool zWrite = gfxRenderState::GetZWriteEnable();
	bool zCompare = gfxRenderState::GetZCompare() != gfxCompareAlways;
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();
	gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(true);
	gfxRenderState::SetAlphaRef(100);
	gfxRenderState::SetAlphaCompare(gfxCompareGreaterEqual);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull((gfxCullMode)1);
	int seed = GlassRandom.irand();
	for (mcGlass *glass = First; glass; glass = glass->Next)
		glass->Draw();
	GlassRandom.SetSeed(seed);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::SetZCompare(zCompare ? gfxCompareLessEqual : gfxCompareAlways);
	gfxRenderState::SetAlphaRef(alphaRef);
	gfxRenderState::SetAlphaCompare(alphaCompare);
}

// 0x00511B80
void mcGlassMgr::Destroy()
{
	mcGlass *glass = First;
	while (glass) {
		mcGlass *old = glass;
		glass = glass->Next;
		delete old;
	}
	delete GLASSMGR;
	GLASSMGR = 0;
}
