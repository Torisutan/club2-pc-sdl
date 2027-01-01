// The file name and gfxLoadImageAndBink are in the exe or from fireboyd78. The other names are ours.
#include "gfx/image.h"
#include "gfx/bink.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include <string.h>


extern const char *TextureFolder;                        // 0x006754AC, in loadimg.c

// The loader of pictures. The name is in the Midtown Madness 2 linker map.
extern gfxImage *(*gfxLoadImage)(const char *name, bool mipmaps, bool quiet);	// 0x006754C4

static gfxImage *(*PreviousLoadImage)(const char *name, bool mipmaps, bool quiet);	// 0x00858328

// The first frame of a movie.
// 0x005ECAE0
gfxImage *gfxLoadBinkImage(const char *name, bool)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "bik", true, true);
	if (!stream)
		return 0;
	int size = stream->Size();
#line 63
	char *data = NEW char[size];
	stream->Read(data, size);
	stream->Close();

	HBINK bink = BinkOpen(data, BINKFROMMEMORY);
	gfxImage *image = 0;
	if (!bink) {
		Errorf("%s - Not really a .bik file?", name);
	} else {
		image = gfxImage::Create(bink->Width, bink->Height, gfxImage::RGB888, 0);
		BinkDoFrame(bink);
		BinkCopyToBuffer(bink, image->ImageData, -image->BytesPerRow, image->Height, 0, 0, BINKSURFACE24);
		BinkClose(bink);
	}
	delete[] data;
	return image;
}

// 0x005ECBC0
gfxImage *gfxLoadImageAndBink(const char *name, bool mipmaps, bool quiet)
{
	const char *extension = strrchr(name, '.');
	if (!extension || !stricmp(extension, ".bik")) {
		gfxImage *image = gfxLoadBinkImage(name, mipmaps);
		if (image)
			return image;
	}
	return PreviousLoadImage(name, mipmaps, quiet);
}

// 0x005ECC10
void gfxInstallBinkLoader()
{
	if (gfxLoadImage != gfxLoadImageAndBink) {
		Displayf("Installed bink gfxLoadImage support.");
		PreviousLoadImage = gfxLoadImage;
		gfxLoadImage = gfxLoadImageAndBink;
	}
}
