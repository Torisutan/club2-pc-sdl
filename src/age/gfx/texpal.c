// The file name is in the exe. The names are ours.
#include "gfx/texpal.h"
#include "gfx/d3d9.h"
#include "gfx/dx9pipe.h"
#include "core/new.h"
#include "data/resource.h"
#include <new.h>


// #line gives an allocation its original line number, which the exe holds.

static void PlacePalette(datResource &resource);

static datResourceType PaletteType(MAKE_MAGIC('P', 'A', 'L', '0'), PlacePalette);

enum { SlotCount = 2048 };

// A bit for each slot that is in use. Slot 0 always is.
static unsigned int UsedSlots[SlotCount / 32] = { 1 };

// Sets the first bit that is 0 and returns its number, -1 if there is none.
// 0x005FC310
static int AllocateBit(unsigned int *bits, int count)
{
	int bit = 0;
	while (count--) {
		if (*bits != 0xFFFFFFFF) {
			for (unsigned int mask = *bits; mask & 1; mask >>= 1)
				bit++;
			*bits |= 1 << (bit & 31);
			return bit;
		}
		bits++;
		bit += 32;
	}
	return -1;
}

// 0x005FC360
static void FreeBit(unsigned int *bits, int count, int bit)
{
	bits[bit >> 5] &= ~(1 << (bit & 31));
}

// 0x005FC380
gfxTexturePalette::~gfxTexturePalette()
{
	FreeBit(UsedSlots, SlotCount, Slot);
}

// LINK merged the copy that is not inlined with others.
// 0x004016E0
inline gfxTexturePalette::gfxTexturePalette()
{
}

// 0x005FC3A0
gfxTexturePalette *gfxTexturePalette::Create(int bitsPerPixel, int colors)
{
#line 70
	gfxTexturePalette *palette = NEW gfxTexturePalette;
	palette->RefCount = 1;
	palette->Colors = colors;
	palette->Slot = AllocateBit(UsedSlots, SlotCount);
	return palette;
}

// 0x005FC3E0
gfxTexturePalette::gfxTexturePalette(datResource &)
{
	RefCount = 30000;                                    // never freed
}

// 0x005FC3F0
void gfxTexturePalette::SetColor(int index, gfxPaletteColor color)
{
	Entries[index].peRed = color.Red;
	Entries[index].peGreen = color.Green;
	Entries[index].peBlue = color.Blue;
	Entries[index].peFlags = color.Alpha;
}

// 0x005FC410
void gfxTexturePalette::Update()
{
	lpD3DDevice->SetPaletteEntries(Slot, Entries);
}

// 0x005FC430
static void PlacePalette(datResource &resource)
{
	new (resource.Data) gfxTexturePalette(resource);
}

// 0x005FC450
void gfxTexturePalette::SetColors(const gfxPaletteColor *colors)
{
	for (int i = 0; i < Colors; i++)
		SetColor(i, colors[i]);
	Update();
}
