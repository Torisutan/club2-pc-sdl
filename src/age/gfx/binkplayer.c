// The file name is ours (0x005ECC40 to 0x005ECFFF). For the names see binkplayer.h.
#include "gfx/binkplayer.h"
#include "gfx/bink.h"
#include "gfx/draw.h"
#include "gfx/glpipe.h"
#include "gfx/mipchain.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "agesnd/system_sdl.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include <string.h>


// Play has already shown the first frame.
static bool SkipFrame;                                   // 0x0085832C

// 0x005ECC40
binkPlayer::binkPlayer()
{
	Bink = 0;
	Texture = 0;
	Pixels = 0;
	Volume = 1.0f;
}

// 0x005ECC60
int binkPlayer::NextFrame()
{
	if (!Bink || !Texture)
		return STOPPED;
	if (SkipFrame) {
		SkipFrame = false;
		return PLAYING;
	}
	BinkDoFrame(Bink);
	BinkCopyToBuffer(Bink, Pixels, TextureWidth * 4, Bink->Height, 0, 0, BINKSURFACE32);
	gfxBindTexture(0, GL_TEXTURE_2D, Texture->MipChain->Texture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TextureWidth, TextureHeight, GL_BGRA, GL_UNSIGNED_BYTE, Pixels);
	BinkNextFrame(Bink);
	while (BinkWait(Bink))
		;
	if (Bink->FrameNum == 1)
		return Loop ? LOOPED : FINISHED;
	return PLAYING;
}

// 0x005ECD30
void binkPlayer::Draw(int x, int y)
{
	if (Texture) {
		gfxRenderState::SetTexture(Texture);
		gfxDrawRect(x, y, x + Bink->Width, y + Bink->Height, 0, 0, Bink->Width, Bink->Height, 0xFFFFFFFF, 0, 0, 0);
	}
}

// 0x005ECD80
int binkPlayer::GetWidth() const
{
	return Bink ? Bink->Width : 0;
}

// 0x005ECD90
int binkPlayer::GetHeight() const
{
	return Bink ? Bink->Height : 0;
}

// 0x005ECDA0
bool binkPlayer::Play(const char *name, bool loop)
{
	char path[256];
	ASSETP->FullPath(path, sizeof(path), name, "");
	char *extension = strstr(path, ".pss");
	if (extension)
		strcpy(extension, ".bik");
	for (char *p = path; *p; p++) {
		if (*p == '/')
			*p = '\\';
	}

	if (sdlSystem::Started)
		BinkSetSoundSystem(BinkOpenDirectSound, 0);	// with a device of its own
	HBINK bink = BinkOpen(path, 0);
	if (!bink) {
		Errorf("Couldn't load '%s'", path);
		return false;
	}
	Displayf("binkPlayer::Play - %d audio tracks in file", bink->NumTracks);
	for (int i = 0; i < bink->NumTracks; i++)
		BinkSetVolume(bink, i, (int)(Volume * 32768.0f));

	Pixels = NEW char[TextureWidth * TextureHeight * 4];
	memset(Pixels, 0, TextureWidth * TextureHeight * 4);
	gfxMipChain *mipChain = gfxMipChain::Create(bink->Width, bink->Height, gfxImage::RGB888, 0);
	gfxBindTexture(0, GL_TEXTURE_2D, mipChain->Texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, TextureWidth, TextureHeight, 0, GL_BGRA, GL_UNSIGNED_BYTE, 0);
	Texture = gfxTexture::CreateFromMipChain(mipChain);
	mipChain->Release();
	Texture->SetTexEnv(Texture->TexEnv | 0x10001);
	Bink = bink;
	SkipFrame = false;
	NextFrame();
	Loop = loop;
	SkipFrame = true;
	return true;
}

// 0x005ECFB0
void binkPlayer::Stop()
{
	if (Bink) {
		BinkClose(Bink);
		Bink = 0;
	}
	if (Texture) {
		Texture->Release();
		Texture = 0;
	}
	delete[] Pixels;
	Pixels = 0;
}

// 0x005ECFF0
binkPlayer::~binkPlayer()
{
	Stop();
}

// LINK merged what follows with functions of other files.
// 0x005ECFF0
void binkPlayer::Close()
{
	Stop();
}

// 0x005C3560
void binkPlayer::EndFrame()
{
}

// 0x005D6A80
void binkPlayer::SetBuffers(int, int, int, int, int)
{
}

// 0x005D3E30
gfxTexture *binkPlayer::GetTexture()
{
	return Texture;
}

// 0x004069C0
void binkPlayer::SetTexture(gfxTexture *)
{
}
