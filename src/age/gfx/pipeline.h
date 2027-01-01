// Names: gfxPipeline in the Midtown Madness 2 linker map, except the ones marked as ours.
#ifndef GFX_PIPELINE_H
#define GFX_PIPELINE_H

class gfxBitmap;
class gfxImage;
class gfxTexture;
class gfxViewport;
class Vector4;

class gfxPipeline {
public:
	enum { CLEAR_COLOR = 1, CLEAR_Z = 2, CLEAR_ALL = 3 };		// our names
	enum { FLAG_QUIT = 1, FLAG_INACTIVE = 2, FLAG_UNKNOWN8 = 8, FLAG_KEEP_RUNNING = 0x10 };	// our names

	static void SetRes(int width, int height, int depth, int zDepth, bool unknown);
	static bool BeginGfx();
	static void EndGfx();
	static bool Begin();					// our name, from the message of End
	static void End();
	static void SetTitle(const char *title);
	static void SafeBeginGfx();
	static void BeginFrame();
	static void EndFrame();
	static void Clear(unsigned int flags, unsigned int color, float z, unsigned int stencil);
	static void Manage();
	static void ClearRect(int x, int y, int width, int height, unsigned int color, float z);
	static void CopyBitmap(int x, int y, gfxBitmap *bitmap);
	// Rectangles of the texture, each with the place of its left top corner on the screen (x, y) and what it shows (x, y, width, height
	// in pixels). BlitText takes places in 1/16 pixel, with the width and height; smooth: leaves out the edge.
	static void Blit2D(const Vector4 &position, const unsigned short *places, const unsigned char *texels, int count, unsigned int color);
	static void BlitText(const Vector4 &position, const short *places, const unsigned char *texels, int count, unsigned int color, bool smooth);
	// 0 for the screen. The last parameter is not used.
	static bool SetRenderTarget(const gfxTexture *target, const gfxTexture *depth, int);
	static const gfxTexture *GetRenderTarget() { return m_RenderTarget; }	// our name
	static const gfxTexture *GetDepthTarget() { return m_DepthTarget; }		// our name
	static gfxViewport *CreateViewport();
	static void SetViewport(gfxViewport *viewport);

	// The brightness of the screen goes from one value to the other, 1 for the full one, in the given time.
	static void StartFade(float from, float to, float seconds);
	static void UpdateFade();				// our name

	// A picture of the screen, height 0 for all of it. Readback fills it; x and y are not used, and 0 for the size is the whole screen.
	static gfxImage *CreateReadbackImage(int height);
	static void Readback(gfxImage *image, int x, int y, int width, int height);

	static int GetFrameInterval() { return FrameInterval; }	// our name
	static void SetFrameInterval(int interval)		// our name
	{
		if (FrameInterval != interval)
			FrameInterval = interval;
	}

	static int m_iWidth;
	static int m_iHeight;
	static int m_iScreenWidth;                           // our name, without a render target
	static int m_iScreenHeight;                          // our name
	static int m_ColorDepth;                             // bits
	static int m_ZDepth;                                 // bits
	static int RefreshRate;                              // our name
	static int FrameInterval;                            // our name, screen refreshes per frame
	static unsigned int Flags;                           // our name
	static unsigned int ClearColor;                      // our name
	static gfxViewport *VP;
	static gfxViewport *OrthoVP;
	static gfxViewport *m_Viewport;
	static bool Unknown0085AE84;
	static float FadeLevel;                              // our name, 0x0085ADFC

private:
	static void gfxWindowCreate(const char *title);
	static void ForceSetViewport(gfxViewport *viewport);

	static int m_X;                                      // where the window is, -1 for the middle
	static int m_Y;
	static float m_fWidth;
	static float m_fHeight;
	static const gfxTexture *m_RenderTarget;
	static const gfxTexture *m_DepthTarget;              // our name
	static float FadeSpeed;
	static float EndFadeLevel;                           // our name, EndFadeColor in Midtown Madness 2
	static float StartFadeLevel;                         // our name, the same
	static float FadeValue;                              // 0 to 1
};

// True if there is no hardware for transform and lighting. Name from fireboyd78.
extern bool useSoftware;

// True if the game is not full screen. Name from fireboyd78.
extern bool inWindow;

// The number of the icon of the window. Name from fireboyd78.
extern int iconId;

// How wide a pixel is, compared with its height. 0x0067502C, our name.
extern float gfxPixelAspect;

// EndFrame calls gfxFrameCallbacks. Our name.
extern bool gfxCallFrameCallbacks;

// The modes of a graphics card for the full screen. Our names.
int gfxGetModeCount(int adapter);                       // 0x005F02E0
int gfxGetMode();                                       // 0x005F0300, the one that is used
void gfxGetModeSize(int adapter, int mode, int &width, int &height, int &depth);	// 0x005F0310
bool gfxSetMode(int mode);                              // 0x005F12A0, false if it does not work. The last one is used again then

void RequestScreenShot(const char *name);               // 0x005F2390, writes the next frame to a file
void gfxUpdateScreenShot();                             // 0x005F2400, our name. Does it

// Begins and ends the frame blending: frames are drawn to a texture, which can be mixed with the one of the frame before.
void gfxBeginFrameBlending();
void gfxEndFrameBlending();

extern int gfxFrameCount;                                // 0x0085A1CC, of dx9pipe.c, our name

#endif
