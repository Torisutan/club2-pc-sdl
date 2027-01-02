// Names: binkPlayer::Play and gfxMPEG::NextFrame are in messages of the exe. The class seems to have been called gfxMPEG on another
// console. The file name and the other names are ours.
#ifndef GFX_BINKPLAYER_H
#define GFX_BINKPLAYER_H

class gfxTexture;
struct AVCodecContext;
struct AVFormatContext;
struct AVFrame;
struct AVPacket;
struct SDL_AudioStream;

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

	bool OpenFile(const char *path);
	AVCodecContext *OpenDecoder(int type, int *stream);
	bool DecodeFrame();
	void ShowFrame();
	void WaitForNextFrame();

	AVFormatContext *File;
	AVCodecContext *VideoDecoder;
	AVCodecContext *SoundDecoder;                        // these two are 0 without sound
	SDL_AudioStream *Sound;                              // to the device of the system
	AVPacket *Packet;
	AVFrame *Frame;
	int VideoStream;
	int SoundStream;
	int FrameNumber;                                     // how many were shown
	double StartTime;                                    // when the first was shown, in seconds
	double SoundTime;                                    // how much sound was given to the device, in seconds

	gfxTexture *Texture;                                 // +0x04
	char *Planes;                                        // a frame as it is decoded
	char *Pixels;                                        // and in the colors of the texture
	float Volume;                                        // +0x08
	bool Loop;                                           // +0x0C
};

#endif
