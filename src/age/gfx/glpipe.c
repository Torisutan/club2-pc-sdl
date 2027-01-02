// The place of d3dpipe.obj in the Midtown Madness 2 linker map, which was dx9pipe.c in the exe (0x005F1170). BeginFrame, Clear, ClearRect,
// Blit2D, BlitText, CopyBitmap, SetRenderTarget and the members m_ and OrthoVP come from there. The others are our names.
//
// Every frame is drawn into a texture, with its first line on top, and copied to the window at the end.
#include "gfx/glpipe.h"
#include "gfx/bitmap.h"
#include "gfx/draw.h"
#include "gfx/fvf.h"
#include "gfx/image.h"
#include "gfx/mipchain.h"
#include "gfx/pipeline.h"
#include "gfx/programs.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/update.h"
#include "gfx/viewport.h"
#include "core/new.h"
#include "core/output.h"
#include "data/callback.h"
#include "data/regress.h"
#include "input/input.h"
#include "vector/vector4.h"
#include <SDL3/SDL.h>
#include <float.h>


// A corner of a rectangle on the screen.
struct ScreenVertex {
	float X, Y, Z;
	float InvW;
	unsigned int Color;
	float U, V;
};

// A mode of the screen.
struct DisplayMode {
	int Width;
	int Height;
};

int gfxPipeline::m_iScreenWidth;
int gfxPipeline::m_iScreenHeight;
static int CurrentMode;
static DisplayMode *Modes;
static int ModeCount;

static SDL_GLContext Context;
static GLuint Framebuffer;

// With frame blending these two change places at the end of each frame.
static gfxTexture *FrameTexture;						// 0x0085ADC8
static gfxTexture *LastFrameTexture;					// 0x0085ADCC
static gfxTexture *FrameDepth;

const gfxTexture *gfxPipeline::m_RenderTarget;			// 0x00859B30
const gfxTexture *gfxPipeline::m_DepthTarget;			// 0x0085ADD0
float gfxPixelAspect = 1.0f;							// 0x0067502C
int gfxPipeline::FrameInterval = 1;						// 0x00675030
int gfxFrameCount;										// 0x0085A1CC, our name

extern SDL_Window *gfxWindow;
extern datCallbackArray ResetCallbacks;

static const gfxVertexLayout ScreenLayout = { true, false, sizeof(ScreenVertex), { 0, 16, 20, -1, -1, -1 } };

gfxVertexArray gfxCurrentVertices;
static GLuint ColorBuffer;                               // for vertices with OwnColors
static int ColorOffset;

// The vertices that are drawn once, and an array for each of their layouts.
struct StreamArray {
	const gfxVertexLayout *Layout;
	gfxVertexArray Vertices;
};
enum { MaxStreamArrays = 8 };
static StreamArray StreamArrays[MaxStreamArrays];
static gfxStreamBuffer StreamBuffer;

struct Binding {
	GLenum Target;
	GLuint Texture;
};
static Binding Bindings[gfxStageCount];
static int ActiveStage;

gfxVertexLayout gfxMakeLayout(unsigned int fvf)
{
	gfxVertexLayout layout;
	layout.OnScreen = false;
	layout.OwnColors = false;
	layout.Stride = (unsigned char)gfxGetVertexSize(fvf);
	layout.Offsets[gfxPartPosition] = 0;
	layout.Offsets[gfxPartColor] = (signed char)(fvf & gfxFvfColor ? gfxGetVertexOffset(fvf, gfxFvfColor) : -1);
	int textures = fvf >> gfxFvfTexCountShift & 7;
	layout.Offsets[gfxPartTexCoord0] = (signed char)(textures > 0 ? gfxGetVertexOffset(fvf, gfxFvfTex1) : -1);
	layout.Offsets[gfxPartTexCoord1] = (signed char)(textures > 1 ? gfxGetVertexOffset(fvf, gfxFvfTex2) : -1);
	layout.Offsets[gfxPartNormal] = (signed char)(fvf & gfxFvfNormal ? gfxGetVertexOffset(fvf, gfxFvfNormal) : -1);
	layout.Offsets[gfxPartWeights] = -1;
	return layout;
}

static void SetPart(int part, int size, int stride, int offset)
{
	if (part == gfxPartColor)
		glVertexAttribPointer(part, GL_BGRA, GL_UNSIGNED_BYTE, GL_TRUE, stride, (const void *)offset);
	else
		glVertexAttribPointer(part, size, GL_FLOAT, GL_FALSE, stride, (const void *)offset);
	glEnableVertexAttribArray(part);
}

void gfxCreateVertexArray(gfxVertexArray &array, GLuint vertices, GLuint indices, const gfxVertexLayout &layout)
{
	static const int Sizes[gfxPartCount] = { 3, 4, 2, 2, 3, 2 };
	glGenVertexArrays(1, &array.Array);
	glBindVertexArray(array.Array);
	glBindBuffer(GL_ARRAY_BUFFER, vertices);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
	for (int i = 0; i < gfxPartCount; i++)
		if (layout.Offsets[i] >= 0)
			SetPart(i, i == gfxPartPosition && layout.OnScreen ? 4 : Sizes[i], layout.Stride, layout.Offsets[i]);
	array.OnScreen = layout.OnScreen;
	array.OwnColors = layout.OwnColors;
	array.HasColors = layout.OwnColors || layout.Offsets[gfxPartColor] >= 0;
	gfxCurrentVertices = array;
}

void gfxDeleteVertexArray(gfxVertexArray &array)
{
	if (gfxCurrentVertices.Array == array.Array)
		gfxCurrentVertices.Array = 0;
	glDeleteVertexArrays(1, &array.Array);
	array.Array = 0;
}

void gfxSetColors(GLuint buffer, int offset)
{
	ColorBuffer = buffer;
	ColorOffset = offset;
}

void gfxSetVertexArray(const gfxVertexArray &array)
{
	if (gfxCurrentVertices.Array != array.Array) {
		glBindVertexArray(array.Array);
		gfxCurrentVertices = array;
	}
	if (array.OwnColors && ColorBuffer) {
		glBindBuffer(GL_ARRAY_BUFFER, ColorBuffer);
		SetPart(gfxPartColor, 4, sizeof(unsigned int), ColorOffset);
	}
}

static const GLenum DrawModes[] = { 0, GL_POINTS, GL_LINES, GL_LINE_STRIP, GL_TRIANGLES, GL_TRIANGLE_STRIP, GL_TRIANGLE_FAN };

void gfxDrawIndexed(gfxDrawMode mode, int firstIndex, int indexCount)
{
	gfxRenderState::Flush();
	glDrawElements(DrawModes[mode], indexCount, GL_UNSIGNED_SHORT, (const void *)(firstIndex * sizeof(unsigned short)));
}

void gfxDrawVertices(gfxDrawMode mode, const void *vertices, int count, const gfxVertexLayout &layout)
{
	int first = StreamBuffer.Write(vertices, count * layout.Stride, layout.Stride) / layout.Stride;
	int i = 0;
	while (StreamArrays[i].Layout != &layout) {
		if (!StreamArrays[i].Layout) {
			StreamArrays[i].Layout = &layout;
			gfxCreateVertexArray(StreamArrays[i].Vertices, StreamBuffer.Buffer, 0, layout);
			break;
		}
		i++;
	}
	gfxSetVertexArray(StreamArrays[i].Vertices);
	gfxRenderState::Flush();
	glDrawArrays(DrawModes[mode], first, count);
}

GLuint gfxCreateBuffer(int size, const void *data)
{
	GLuint buffer;
	glGenBuffers(1, &buffer);
	glBindBuffer(GL_ARRAY_BUFFER, buffer);
	glBufferData(GL_ARRAY_BUFFER, size, data, GL_STATIC_DRAW);
	return buffer;
}

void gfxDeleteBuffer(GLuint buffer)
{
	if (!buffer)
		return;
	if (ColorBuffer == buffer)
		ColorBuffer = 0;
	glDeleteBuffers(1, &buffer);
}

void gfxBindTexture(int stage, GLenum target, GLuint texture)
{
	Binding &current = Bindings[stage];
	if (current.Target == target && current.Texture == texture)
		return;
	if (ActiveStage != stage) {
		ActiveStage = stage;
		glActiveTexture(GL_TEXTURE0 + stage);
	}
	glBindTexture(target, texture);
	current.Target = target;
	current.Texture = texture;
}

void gfxDeleteTexture(GLuint texture)
{
	for (int i = 0; i < gfxStageCount; i++)
		if (Bindings[i].Texture == texture)
			Bindings[i].Texture = 0;
	glDeleteTextures(1, &texture);
}

void gfxSetTarget(GLenum target, GLuint color, GLuint depth)
{
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, target, color, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
}

void gfxRestoreTarget()
{
	const gfxTexture *target = gfxPipeline::GetRenderTarget();
	const gfxTexture *depth = gfxPipeline::GetDepthTarget();
	gfxSetTarget(GL_TEXTURE_2D, (target ? target : FrameTexture)->MipChain->Texture, (target && depth ? depth : FrameDepth)->MipChain->Texture);
}

// 0x005EF300
bool gfxPipeline::Begin()
{
	gfxRenderState::Default();
	VP = CreateViewport();
	VP->SetScreenOrtho();
	OrthoVP = CreateViewport();
	return true;
}

// 0x005EF420
void gfxPipeline::BeginFrame()
{
	if (!m_RenderTarget) {
		ForceSetViewport(OrthoVP);
		gfxRenderState::Default();
	}
}

static void ClearPart(int x, int y, int width, int height, GLbitfield buffers, unsigned int color, float z, unsigned int stencil)
{
	glEnable(GL_SCISSOR_TEST);
	glScissor(x, y, width, height);
	glColorMask(true, true, true, true);
	glDepthMask(true);
	glClearColor((color >> 16 & 255) / 255.0f, (color >> 8 & 255) / 255.0f, (color & 255) / 255.0f, (color >> 24) / 255.0f);
	glClearDepth(z);
	glClearStencil(stencil);
	glClear(buffers);
	glDisable(GL_SCISSOR_TEST);
	gfxRenderState::RestoreWriteMasks();
}

// 0x005EF450
void gfxPipeline::Clear(unsigned int flags, unsigned int color, float z, unsigned int stencil)
{
	if (flags) {
		if (m_ZDepth == 32)
			flags |= CLEAR_STENCIL;
		const gfxViewport::Window &window = m_Viewport->CurrentWindow;
		ClearPart(window.X, window.Y, window.Width, window.Height, (flags & CLEAR_COLOR ? GL_COLOR_BUFFER_BIT : 0) |
			(flags & CLEAR_Z ? GL_DEPTH_BUFFER_BIT : 0) | (flags & CLEAR_STENCIL ? GL_STENCIL_BUFFER_BIT : 0), color, z, stencil);
	}
}

// 0x005EF490
void gfxPipeline::ClearRect(int x, int y, int width, int height, unsigned int color)
{
	ClearPart(x, y, width, height, GL_COLOR_BUFFER_BIT, color, 0.0f, 0);
}

// 0x005EF4E0
void gfxPipeline::Blit2D(const Vector4 &position, const unsigned short *places, const unsigned char *texels, int count, unsigned int color)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float left = position.x - 0.5f;
	float top = position.y - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	gfxRenderState::SetVertexProgram(gfxVertexModel);

	ScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = position.z * 0.99999f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	while (count--) {
		vertices[0].X = left + places[0];
		vertices[0].Y = top + places[1];
		vertices[0].U = texels[0] * texelWidth;
		vertices[0].V = texels[1] * texelHeight;
		vertices[1].X = vertices[0].X;
		vertices[1].Y = vertices[0].Y + texels[3];
		vertices[1].U = vertices[0].U;
		vertices[1].V = (texels[1] + texels[3]) * texelHeight;
		vertices[2].X = vertices[0].X + texels[2];
		vertices[2].Y = vertices[0].Y;
		vertices[2].U = (texels[0] + texels[2]) * texelWidth;
		vertices[2].V = vertices[0].V;
		vertices[3].X = vertices[2].X;
		vertices[3].Y = vertices[1].Y;
		vertices[3].U = vertices[2].U;
		vertices[3].V = vertices[1].V;
		gfxDrawVertices(gfxTriangleStrip, vertices, 4, ScreenLayout);
		places += 2;
		texels += 4;
	}
}

// 0x005EF720
void gfxDrawRect(int left, int top, int right, int bottom, int textureLeft, int textureTop, int textureRight, int textureBottom,
	unsigned int color, int, int, float z)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float x = left - 0.5f;
	float y = top - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	gfxRenderState::SetVertexProgram(gfxVertexModel);

	ScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = z;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	vertices[0].X = x;
	vertices[0].Y = y;
	vertices[0].U = textureLeft * texelWidth;
	vertices[0].V = textureTop * texelHeight;
	vertices[1].X = vertices[0].X;
	vertices[1].Y = bottom - 0.5f;
	vertices[1].U = vertices[0].U;
	vertices[1].V = textureBottom * texelHeight;
	vertices[2].X = right - 0.5f;
	vertices[2].Y = vertices[0].Y;
	vertices[2].U = textureRight * texelWidth;
	vertices[2].V = vertices[0].V;
	vertices[3].X = vertices[2].X;
	vertices[3].Y = vertices[1].Y;
	vertices[3].U = vertices[2].U;
	vertices[3].V = vertices[1].V;
	gfxDrawVertices(gfxTriangleStrip, vertices, 4, ScreenLayout);
}

// 0x005EF900
void gfxPipeline::BlitText(const Vector4 &position, const short *places, const unsigned char *texels, int count, unsigned int color, bool smooth)
{
	float texelWidth = 0.0f;
	float texelHeight = 0.0f;
	float left = position.x - 0.5f;
	float top = position.y - 0.5f;
	if (gfxRenderState::GetTexture()) {
		texelWidth = 1.0f / gfxRenderState::GetTexture()->Width;
		texelHeight = 1.0f / gfxRenderState::GetTexture()->Height;
	}
	float insetLeft = 0.0f;
	float insetRight = 0.0f;
	if (smooth) {
		insetLeft = 0.5f;
		insetRight = 0.33f;
	}
	gfxRenderState::SetVertexProgram(gfxVertexModel);

	ScreenVertex vertices[4];
	vertices[0].Z = vertices[1].Z = vertices[2].Z = vertices[3].Z = position.z * 0.99999f;
	vertices[0].InvW = vertices[1].InvW = vertices[2].InvW = vertices[3].InvW = 1.0f;
	vertices[0].Color = vertices[1].Color = vertices[2].Color = vertices[3].Color = color;
	while (count--) {
		float width = places[2] * (1.0f / 16.0f);
		float height = places[3] * (1.0f / 16.0f);
		vertices[0].X = places[0] * (1.0f / 16.0f) + left;
		vertices[0].Y = places[1] * (1.0f / 16.0f) + top;
		vertices[0].U = (texels[0] + insetLeft) * texelWidth;
		vertices[0].V = (texels[1] + insetLeft) * texelHeight;
		vertices[1].X = vertices[0].X;
		vertices[1].Y = vertices[0].Y + height;
		vertices[1].U = vertices[0].U;
		vertices[1].V = (texels[1] + texels[3] - insetRight) * texelHeight;
		vertices[2].X = vertices[0].X + width;
		vertices[2].Y = vertices[0].Y;
		vertices[2].U = (texels[0] + texels[2] - insetRight) * texelWidth;
		vertices[2].V = vertices[0].V;
		vertices[3].X = vertices[2].X;
		vertices[3].Y = vertices[1].Y;
		vertices[3].U = vertices[2].U;
		vertices[3].V = vertices[1].V;
		gfxDrawVertices(gfxTriangleStrip, vertices, 4, ScreenLayout);
		places += 4;
		texels += 4;
	}
}

// 0x005EFBA0
void gfxPipeline::CopyBitmap(int x, int y, gfxBitmap *bitmap)
{
	gfxBindTexture(0, GL_TEXTURE_2D, FrameTexture->MipChain->Texture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, bitmap->Width, bitmap->Height, GL_RGBA, GL_UNSIGNED_BYTE, bitmap->Pixels);
}

// 0x005EFC40
bool gfxPipeline::SetRenderTarget(const gfxTexture *target, const gfxTexture *depth, int)
{
	m_iWidth = target ? target->Width : m_iScreenWidth;
	m_iHeight = target ? target->Height : m_iScreenHeight;
	m_fWidth = m_iWidth;
	m_fHeight = m_iHeight;
	m_RenderTarget = target;
	m_DepthTarget = depth;
	gfxRestoreTarget();
	m_Viewport->ResetWindow();
	return true;
}

// 0x005F0090
gfxTexture *gfxGetFrameTexture()
{
	return FrameTexture;
}

// 0x005F00A0
gfxTexture *gfxGetLastFrameTexture()
{
	return LastFrameTexture;
}

// 0x005F00B0
static void ListModes()
{
	int count;
	SDL_DisplayMode **modes = SDL_GetFullscreenDisplayModes(SDL_GetPrimaryDisplay(), &count);
	if (!modes)
		count = 0;
	delete[] Modes;
	Modes = NEW DisplayMode[count + 1];
	ModeCount = 0;
	CurrentMode = -1;
	while (count--) {                                    // the largest is the first
		const SDL_DisplayMode &mode = *modes[count];
		if (mode.w < 640 || mode.h < 480 || (ModeCount && Modes[ModeCount - 1].Width == mode.w && Modes[ModeCount - 1].Height == mode.h))
			continue;
		if (mode.w == gfxPipeline::m_iWidth && mode.h == gfxPipeline::m_iHeight)
			CurrentMode = ModeCount;
		Modes[ModeCount].Width = mode.w;
		Modes[ModeCount].Height = mode.h;
		ModeCount++;
	}
	SDL_free(modes);
	if (CurrentMode < 0 && ModeCount && !inWindow)
		CurrentMode = 0;
	else if (CurrentMode < 0) {                          // a window can have any size
		CurrentMode = ModeCount++;
		Modes[CurrentMode].Width = gfxPipeline::m_iWidth;
		Modes[CurrentMode].Height = gfxPipeline::m_iHeight;
	}
}

// 0x005F02E0
int gfxGetModeCount()
{
	return ModeCount;
}

// 0x005F0300
int gfxGetMode()
{
	return CurrentMode;
}

// 0x005F0310
void gfxGetModeSize(int mode, int &width, int &height)
{
	width = Modes[mode].Width;
	height = Modes[mode].Height;
}

// 0x005F0730
gfxImage *gfxPipeline::CreateReadbackImage()
{
	return gfxImage::Create(m_iWidth, m_iHeight, gfxImage::RGBA8888, 0);
}

// 0x005F0760
void gfxPipeline::Readback(gfxImage *image)
{
	const gfxTexture *shown = LastFrameTexture ? LastFrameTexture : FrameTexture;
	gfxBindTexture(0, GL_TEXTURE_2D, shown->MipChain->Texture);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, image->ImageData);
	image->SetOrder(gfxImage::TopDown, true);
}

// 0x005F0B60
void gfxPipeline::EndGfx()
{
	ioInput::End();
	gfxReleasePrograms();
	SDL_GL_DestroyContext(Context);
	Context = 0;
	gfxWindowDestroy();
}

static void ReleaseFrame()
{
	gfxEndFrameBlending();
	FrameTexture->Release();
	FrameTexture = 0;
	FrameDepth->Release();
	FrameDepth = 0;
}

// 0x005F0BF0
void gfxPipeline::End()
{
	if (!OrthoVP)
		Errorf("PIPE.End called without PIPE.Begin!");
	if (OrthoVP) {
		OrthoVP->Release();
		OrthoVP = 0;
	}
	if (VP) {
		VP->Release();
		VP = 0;
	}
	ResetCallbacks.Call(true, 0);
	ReleaseFrame();
	gfxTexture::KillAll();
	m_Viewport = 0;
}

// The picture of a test run.
static void SaveFrame()
{
	char *pixels = new char[gfxPipeline::m_iWidth * gfxPipeline::m_iHeight * 4];
	gfxBindTexture(0, GL_TEXTURE_2D, FrameTexture->MipChain->Texture);
	glGetTexImage(GL_TEXTURE_2D, 0, GL_BGRA, GL_UNSIGNED_BYTE, pixels);
	datRegress::SaveShot(gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, pixels, gfxPipeline::m_iWidth * 4);
	delete[] pixels;
}

// 0x005EFD90
static void CopyFrameToScreen()
{
	int width, height;
	SDL_GetWindowSizeInPixels(gfxWindow, &width, &height);
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
	glColorMask(true, true, true, true);
	glBlitFramebuffer(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0, height, width, 0, GL_COLOR_BUFFER_BIT,
		width == gfxPipeline::m_iWidth && height == gfxPipeline::m_iHeight ? GL_NEAREST : GL_LINEAR);
	if (!datRegress::IsActive() || datRegress::HasShots())
		SDL_GL_SwapWindow(gfxWindow);
	else
		glFlush();
	glBindFramebuffer(GL_DRAW_FRAMEBUFFER, Framebuffer);
	gfxRenderState::RestoreWriteMasks();
}

// 0x005F0F30
void gfxPipeline::EndFrame()
{
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetTexture(1, 0);
	if (!m_RenderTarget) {
		if (datRegress::IsActive() && datRegress::IsShotFrame())
			SaveFrame();
		CopyFrameToScreen();
		if (LastFrameTexture) {
			gfxTexture *texture = FrameTexture;
			FrameTexture = LastFrameTexture;
			LastFrameTexture = texture;
			SetRenderTarget(0, 0, 0);                    // gives the viewport the whole window too: with two players the first has all of it
		}
		if (gfxCallFrameCallbacks)
			gfxFrameCallbacks.Call(false, 0);
		gfxUpdateScreenShot();
		gfxFrameCount++;
		m_Viewport = 0;
	}
}

// 0x005F10A0
void gfxBeginFrameBlending()
{
	LastFrameTexture = gfxCreateRenderTarget(gfxPipeline::m_iScreenWidth, gfxPipeline::m_iScreenHeight, gfxTarget32, 0);
}

// 0x005F1120
void gfxEndFrameBlending()
{
	if (LastFrameTexture)
		LastFrameTexture->Release();
	LastFrameTexture = 0;
}

// The textures for a frame of the current mode, and the window.
static bool BeginMode()
{
	const DisplayMode &mode = Modes[CurrentMode];
	if (inWindow)
		SDL_SetWindowSize(gfxWindow, mode.Width, mode.Height);
	else {
		SDL_DisplayMode closest;
		if (!SDL_GetClosestFullscreenDisplayMode(SDL_GetDisplayForWindow(gfxWindow), mode.Width, mode.Height, 0.0f, false, &closest) ||
			!SDL_SetWindowFullscreenMode(gfxWindow, &closest) || !SDL_SetWindowFullscreen(gfxWindow, true))
			return false;
		SDL_SyncWindow(gfxWindow);
	}
	gfxPipeline::m_iScreenWidth = gfxPipeline::m_iWidth = mode.Width;
	gfxPipeline::m_iScreenHeight = gfxPipeline::m_iHeight = mode.Height;
	FrameTexture = gfxCreateRenderTarget(mode.Width, mode.Height, gfxTarget32, 0);
	FrameDepth = gfxCreateRenderTarget(mode.Width, mode.Height, gfxTargetDepth | gfxTarget32, 0);
	gfxRestoreTarget();
	return true;
}

// 0x005F12A0
bool gfxSetMode(int mode)
{
	int previous = CurrentMode;
	if (mode == previous)
		return true;
	bool blending = LastFrameTexture != 0;
	ReleaseFrame();
	CurrentMode = mode;
	bool works = BeginMode();
	if (!works) {
		CurrentMode = previous;
		BeginMode();
	}
	if (blending)
		gfxBeginFrameBlending();
	return works;
}

// 0x005F1320
bool gfxPipeline::BeginGfx()
{
	gfxWindowCreate("Midnight Club 2");
#ifdef _WIN32
	_controlfp(_PC_24, _MCW_PC);                         // as Direct3D left it: the game computes in single precision from here on
#endif
	Context = SDL_GL_CreateContext(gfxWindow);
	const char *missing = Context ? gfxLoadGl() : 0;
	if (!Context || missing) {
		Errorf("No OpenGL 3.3: %s", missing ? missing : SDL_GetError());
		gfxWindowDestroy();
		return false;
	}
	Displayf("OpenGL %s on %s", (const char *)glGetString(GL_VERSION), (const char *)glGetString(GL_RENDERER));
	SDL_GL_SetSwapInterval(datRegress::IsActive() ? 0 : FrameInterval);
	if (datRegress::IsActive() && !datRegress::HasShots())
		glEnable(GL_RASTERIZER_DISCARD);                  // the lines need no pictures, and the card is what limits the speed
	ListModes();

	// What the programs get for the parts that vertices do not have.
	for (int i = 0; i < gfxPartCount; i++) {
		float value = i == gfxPartColor ? 1.0f : 0.0f;
		glVertexAttrib4f(i, value, value, value, 1.0f);
	}
	StreamBuffer.Create(GL_ARRAY_BUFFER);
	glGenFramebuffers(1, &Framebuffer);
	glBindFramebuffer(GL_FRAMEBUFFER, Framebuffer);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glPixelStorei(GL_PACK_ALIGNMENT, 1);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_BLEND);
	gfxRenderState::CreateSamplers();
	if (!gfxCreatePrograms() || !BeginMode()) {
		gfxWindowDestroy();
		return false;
	}
	ioInput::Begin();
	return true;
}
