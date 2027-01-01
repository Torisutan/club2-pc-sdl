#include "text/drawbuffer.h"
#include "core/new.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "vector/vector4.h"
#include <string.h>



// #line gives an allocation its original line number, which the exe holds.

// The linker merged it with an equal function.
// 0x004F5800
txtDrawBuffer::txtDrawBuffer()
{
	First = 0;
	HalfPixel = false;
}

// 0x005E24F0
void txtDrawBuffer::Add(gfxTexture *texture, const txtGlyphRect *rects, const txtGlyphTexels *texels, int count)
{
	txtDrawBatch **link = &First;
	while (*link)
		link = &(*link)->Next;

#line 55
	*link = NEW txtDrawBatch;
	(*link)->Texture = texture;
#line 57
	(*link)->Rects = NEW txtGlyphRect[count];
	memcpy((*link)->Rects, rects, count * sizeof(txtGlyphRect));
	(*link)->Texels = NEW txtGlyphTexels[count];
	memcpy((*link)->Texels, texels, count * sizeof(txtGlyphTexels));
	(*link)->Count = count;
	(*link)->Next = 0;
}

// 0x005E25C0
void txtDrawBuffer::Draw(float x, float y, unsigned int color)
{
	Vector4 position;
	position.x = x - (HalfPixel ? 0.5f : 0.0f);
	position.y = y - (HalfPixel ? 0.5f : 0.0f);
	position.z = 0.0f;
	position.w = 1.0f;
	for (txtDrawBatch *batch = First; batch; batch = batch->Next) {
		gfxRenderState::SetTexture(batch->Texture);
		gfxPipeline::BlitText(position, &batch->Rects->X, &batch->Texels->X, batch->Count, color, HalfPixel);
	}
}

// 0x005E2660
txtDrawBuffer::~txtDrawBuffer()
{
	while (First) {
		txtDrawBatch *next = First->Next;
		delete First;
		First = next;
	}
}
