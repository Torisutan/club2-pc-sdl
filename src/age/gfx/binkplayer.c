// The file name is ours (0x005ECC40 to 0x005ECFFF). For the names see binkplayer.h.
#include "gfx/binkplayer.h"
#include "gfx/draw.h"
#include "gfx/glpipe.h"
#include "gfx/mipchain.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "agesnd/system_sdl.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include <SDL3/SDL.h>
#include <string.h>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/imgutils.h>
}


// Play has already shown the first frame.
static bool SkipFrame;                                   // 0x0085832C

static double GetTime()
{
	return SDL_GetTicksNS() * 1e-9;
}

// 0x005ECC40
binkPlayer::binkPlayer()
{
	File = 0;
	VideoDecoder = 0;
	SoundDecoder = 0;
	Sound = 0;
	Packet = 0;
	Frame = 0;
	Texture = 0;
	Planes = 0;
	Pixels = 0;
	Volume = 1.0f;
}

// The decoder of the first stream of this type.
AVCodecContext *binkPlayer::OpenDecoder(int type, int *stream)
{
	const AVCodec *codec;
	*stream = av_find_best_stream(File, (AVMediaType)type, -1, -1, &codec, 0);
	if (*stream < 0)
		return 0;
	AVCodecContext *decoder = avcodec_alloc_context3(codec);
	if (!decoder)
		return 0;
	if (avcodec_parameters_to_context(decoder, File->streams[*stream]->codecpar) < 0 || avcodec_open2(decoder, codec, 0) < 0)
		avcodec_free_context(&decoder);
	return decoder;
}

bool binkPlayer::OpenFile(const char *path)
{
	av_log_set_level(AV_LOG_QUIET);
	if (avformat_open_input(&File, path, 0, 0) < 0)
		return false;
	VideoDecoder = OpenDecoder(AVMEDIA_TYPE_VIDEO, &VideoStream);
	Packet = av_packet_alloc();
	Frame = av_frame_alloc();
	if (!VideoDecoder || !Packet || !Frame || VideoDecoder->width > TextureWidth || VideoDecoder->height > TextureHeight ||
		VideoDecoder->pix_fmt != AV_PIX_FMT_YUV420P || File->streams[VideoStream]->avg_frame_rate.num <= 0)
		return false;

	if (sdlSystem::Started) {
		SoundDecoder = OpenDecoder(AVMEDIA_TYPE_AUDIO, &SoundStream);
		if (SoundDecoder) {
			SDL_AudioSpec format = { SDL_AUDIO_F32, SoundDecoder->ch_layout.nb_channels, SoundDecoder->sample_rate };
			Sound = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, 0, 0);
			if (Sound)
				SDL_SetAudioStreamGain(Sound, Volume);
			else
				Errorf("binkPlayer::Play - no sound: %s", SDL_GetError());
		}
	}
	return true;
}

// Reads up to the next frame, and gives the sound on the way there to the device.
bool binkPlayer::DecodeFrame()
{
	while (av_read_frame(File, Packet) >= 0) {
		bool decoded = false;
		if (Packet->stream_index == VideoStream) {
			decoded = avcodec_send_packet(VideoDecoder, Packet) >= 0 && avcodec_receive_frame(VideoDecoder, Frame) >= 0;
			if (!decoded) {
				av_packet_unref(Packet);
				return false;
			}
		} else if (Sound && Packet->stream_index == SoundStream && avcodec_send_packet(SoundDecoder, Packet) >= 0) {
			while (avcodec_receive_frame(SoundDecoder, Frame) >= 0) {
				SDL_PutAudioStreamPlanarData(Sound, (const void *const *)Frame->extended_data, Frame->ch_layout.nb_channels, Frame->nb_samples);
				SoundTime += (double)Frame->nb_samples / SoundDecoder->sample_rate;
			}
		}
		av_packet_unref(Packet);
		if (decoded)
			return true;
	}
	return false;
}

void binkPlayer::ShowFrame()
{
	int width = VideoDecoder->width;
	int height = VideoDecoder->height;
	if (Frame->width != width || Frame->height != height || av_image_copy_to_buffer((uint8_t *)Planes, TextureWidth * TextureHeight * 2,
		Frame->data, Frame->linesize, (AVPixelFormat)Frame->format, width, height, 1) < 0)
		return;
	SDL_ConvertPixelsAndColorspace(width, height, SDL_PIXELFORMAT_IYUV, SDL_COLORSPACE_BT601_LIMITED, 0, Planes, width,
		SDL_PIXELFORMAT_XRGB8888, SDL_COLORSPACE_SRGB, 0, Pixels, TextureWidth * 4);
	gfxBindTexture(0, GL_TEXTURE_2D, Texture->MipChain->Texture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, TextureWidth, TextureHeight, GL_BGRA, GL_UNSIGNED_BYTE, Pixels);
}

// When the game comes too late it goes on without waiting. If it was so late that the sound ran out, the time goes on from where the
// sound stopped, so that both stay together.
void binkPlayer::WaitForNextFrame()
{
	double due = FrameNumber / av_q2d(File->streams[VideoStream]->avg_frame_rate);
	double time = GetTime() - StartTime;
	if (Sound && due < SoundTime && time > SoundTime && SDL_GetAudioStreamQueued(Sound) == 0) {
		StartTime += time - SoundTime;
		time = SoundTime;
	}
	if (time < due)
		SDL_DelayPrecise((Uint64)((due - time) * 1e9));
}

// 0x005ECC60
int binkPlayer::NextFrame()
{
	if (!File || !Texture)
		return STOPPED;
	if (SkipFrame) {
		SkipFrame = false;
		return PLAYING;
	}
	bool decoded = DecodeFrame();
	if (decoded) {
		ShowFrame();
		if (FrameNumber == 0) {
			StartTime = GetTime();
			if (Sound)
				SDL_ResumeAudioStreamDevice(Sound);
		}
		FrameNumber++;
		WaitForNextFrame();
	}
	if (decoded && FrameNumber < File->streams[VideoStream]->duration)
		return PLAYING;
	if (!Loop || av_seek_frame(File, VideoStream, 0, AVSEEK_FLAG_BACKWARD) < 0)
		return FINISHED;
	FrameNumber = 0;
	SoundTime = 0.0;
	return LOOPED;
}

// 0x005ECD30
void binkPlayer::Draw(int x, int y)
{
	if (Texture) {
		int width = GetWidth();
		int height = GetHeight();
		gfxRenderState::SetTexture(Texture);
		gfxDrawRect(x, y, x + width, y + height, 0, 0, width, height, 0xFFFFFFFF, 0, 0, 0);
	}
}

// 0x005ECD80
int binkPlayer::GetWidth() const
{
	return VideoDecoder ? VideoDecoder->width : 0;
}

// 0x005ECD90
int binkPlayer::GetHeight() const
{
	return VideoDecoder ? VideoDecoder->height : 0;
}

// 0x005ECDA0
bool binkPlayer::Play(const char *name, bool loop)
{
	char path[256];
	ASSETP->FullPath(path, sizeof(path), name, "");
	char *extension = strstr(path, ".pss");
	if (extension)
		strcpy(extension, ".bik");

	if (!OpenFile(path)) {
		Errorf("Couldn't load '%s'", path);
		Stop();
		return false;
	}
	Planes = NEW char[TextureWidth * TextureHeight * 2];
	Pixels = NEW char[TextureWidth * TextureHeight * 4];
	memset(Pixels, 0, TextureWidth * TextureHeight * 4);
	gfxMipChain *mipChain = gfxMipChain::Create(GetWidth(), GetHeight(), gfxImage::RGB888, 0);
	gfxBindTexture(0, GL_TEXTURE_2D, mipChain->Texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, TextureWidth, TextureHeight, 0, GL_BGRA, GL_UNSIGNED_BYTE, 0);
	Texture = gfxTexture::CreateFromMipChain(mipChain);
	mipChain->Release();
	Texture->SetTexEnv(Texture->TexEnv | 0x10001);
	FrameNumber = 0;
	SoundTime = 0.0;
	SkipFrame = false;
	Loop = false;
	NextFrame();
	Loop = loop;
	SkipFrame = true;
	return true;
}

// 0x005ECFB0
void binkPlayer::Stop()
{
	SDL_DestroyAudioStream(Sound);	// closes the device
	Sound = 0;
	avcodec_free_context(&VideoDecoder);
	avcodec_free_context(&SoundDecoder);
	avformat_close_input(&File);
	av_packet_free(&Packet);
	av_frame_free(&Frame);
	if (Texture) {
		Texture->Release();
		Texture = 0;
	}
	delete[] Planes;
	Planes = 0;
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
