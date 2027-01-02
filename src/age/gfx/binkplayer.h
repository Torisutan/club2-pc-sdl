// Names: binkPlayer::Play and gfxMPEG::NextFrame are in messages of the exe. The class seems to have been called gfxMPEG on another
// console. The file name and the other names are ours.
#ifndef GFX_BINKPLAYER_H
#define GFX_BINKPLAYER_H

class gfxTexture;
struct BINK;

// Plays a Bink movie into a texture.
class binkPlayer {
public:
	enum Status { STOPPED, PLAYING, LOOPED, FINISHED };

	binkPlayer();
	~binkPlayer();

	bool Play(const char *name, bool loop);
	void Stop();
	int NextFrame();
	void Draw(int x, int y);
	int GetWidth() const;
	int GetHeight() const;

	// These come from the console. Here most of them are empty.
	void SetBuffers(int width, int height, int size1, int size2, int size3);	// one of many at 0x005D6A80
	void Close();                                        // calls Stop, one with the destructor at 0x005ECFF0
	void EndFrame();                                     // one of many at 0x005C3560
	gfxTexture *GetTexture();                            // 0x005D3E30
	void SetTexture(gfxTexture *texture);                // one of many at 0x004069C0

private:
	enum { TextureWidth = 1024, TextureHeight = 512 };

	BINK *Bink;                                          // +0x00
	gfxTexture *Texture;                                 // +0x04
	char *Pixels;                                        // where Bink writes each frame, our name
	float Volume;                                        // +0x08
	bool Loop;                                           // +0x0C
};

#endif
