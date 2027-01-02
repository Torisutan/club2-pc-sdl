// The file name follows viewport.obj in the Midtown Madness 2 linker map. For the names see viewport.h.
#include "gfx/viewport.h"
#include "gfx/d3d9.h"
#include "gfx/dx9pipe.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "core/new.h"
#include "data/callback.h"
#include "vector/vector3.h"
#include <math.h>


extern datCallbackArray ResetCallbacks;                  // our name

gfxViewport *gfxViewport::First;
Matrix44 gfxViewport::CullNear;                         // 0x0085B220
Matrix44 gfxViewport::CullFar;                          // 0x0085B260

// 0x005FA3C0
gfxViewport::~gfxViewport()
{
	gfxViewport **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
}


// 0x005FA3F0
void gfxViewport::Ortho(float left, float right, float bottom, float top, float nearClip, float farClip)
{
	float width = 1.0f / (right - left);
	float height = 1.0f / (top - bottom);
	float depth = 1.0f / (farClip - nearClip);
	m_Projection.a.Set(2.0f * width, 0.0f, 0.0f, 0.0f);
	m_Projection.b.Set(0.0f, 2.0f * height, 0.0f, 0.0f);
	m_Projection.c.Set(0.0f, 0.0f, -2.0f * depth, 0.0f);
	float z = -(nearClip + farClip) * depth;
	m_Projection.d.Set(-(left + right) * width, -(bottom + top) * height, z, 1.0f);
	Flags |= FlagProjection;
	Kind |= FlagOrtho;
}

// 0x005FA4B0
void gfxViewport::DoFlush()
{
	if (Flags & FlagWindow)
		lpD3DDevice->SetViewport((D3DVIEWPORT9 *)&CurrentWindow);
	if (Flags & FlagProjection)
		lpD3DDevice->SetTransform(D3DTS_PROJECTION, (D3DMATRIX *)&m_Projection);
	Flags = 0;
}

// 0x005FA500
void gfxViewport::Project(Vector4 &out, const Vector4 &in)
{
	gfxRenderState::Update();
	out.Dot(in, gfxRenderState::GetFullComposite());
	out.w = 1.0f / out.w;
	out.x *= out.w;
	out.y *= out.w;
	out.z *= out.w;
}

// 0x005FA550
gfxCullStatus gfxViewport::IsSphereVisible(float x, float y, float z, float radius, float *distance)
{
	Vector4 center(x, y, z, 1.0f);
	Vector4 position;
	position.Dot(center, gfxRenderState::GetView());
	position.z = -position.z;
	if (distance)
		*distance = position.z;
	if (position.z + radius < NearClip || position.z - radius > FarClip)
		return gfxCulled;
	float left = position.x * Left.x + position.z * Left.y;
	if (left > radius)
		return gfxCulled;
	float right = position.x * Right.x + position.z * Right.y;
	if (right > radius)
		return gfxCulled;
	float top = position.y * Top.x + position.z * Top.y;
	if (top > radius)
		return gfxCulled;
	float bottom = position.y * Bottom.x + position.z * Bottom.y;
	if (bottom > radius)
		return gfxCulled;
	if (fabsf(position.z - NearClip) < radius)
		return gfxClippedNear;
	if (fabsf(FarClip - position.z) < radius)
		return gfxClippedFar;
	if (fabsf(left) < radius || fabsf(right) < radius || fabsf(top) < radius || fabsf(bottom) < radius)
		return gfxClipped;
	return gfxInside;
}


// 0x005FA730
void gfxViewport::ComputeCullPlanes(const Matrix44 *view)
{
	if (!view)
		view = &gfxRenderState::GetView();
	Matrix44 planes;
	float leftZ = -Left.y;
	float rightZ = -Right.y;
	planes.a.Set(Left.x, Right.x, 0.0f, 0.0f);
	planes.b.Set(0.0f, 0.0f, 0.0f, 0.0f);
	planes.c.Set(leftZ, rightZ, 1.0f, -1.0f);
	planes.d.Set(0.0f, 0.0f, NearClip, 0.0f);
	CullNear.Dot(planes, *view);
	float topZ = -Top.y;
	float bottomZ = -Bottom.y;
	planes.a.Set(0.0f, 0.0f, 0.0f, 0.0f);
	planes.b.Set(Top.x, Bottom.x, 0.0f, 0.0f);
	planes.c.Set(topZ, bottomZ, -1.0f, 0.0f);
	planes.d.Set(0.0f, 0.0f, -FarClip, 0.0f);
	CullFar.Dot(planes, *view);
}

// 0x005FA890
gfxCullStatus gfxViewport::IsSphereVisible(const Vector4 &sphere, float &distance)
{
	return TestSphere(sphere, distance);
}

// 0x005FA8A0
gfxCullStatus gfxViewport::IsSphereVisible(const Vector4 &sphere)
{
	return TestSphere(sphere);
}


// 0x005FA8B0
void gfxViewport::Perspective(float fov, float aspect, float nearClip, float farClip)
{
	Fov = fov;
	Aspect = aspect;
	if (aspect == 0.0f)
		aspect = DefaultAspect;
	float half = fov * (PI / 360.0f);
	float tangent = (float)tan(half);
	TanY = tangent;
	TanX = tangent * aspect;
	float cosine = (float)cos(half);
	float sine = (float)sin(half);
	float fovX = 2.0f * (float)atan(TanX);
	float halfX = fovX * 0.5f;
	float cosineX = (float)cos(halfX);
	Unrounded sineExact = sin(halfX);
	float sineX = (float)sineExact;
	float scaleX = 1.0f / sqrtf(Mul(sineExact, sineX) + cosineX * cosineX);
	Left.Set(-(scaleX * cosineX), -(scaleX * sineX));
	Right.Set(scaleX * cosineX, -(scaleX * sineX));
	float scaleY = 1.0f / sqrtf(sine * sine + cosine * cosine);
	Top.Set(-(scaleY * cosine), -(scaleY * sine));
	Bottom.Set(scaleY * cosine, -(scaleY * sine));

	NearClip = nearClip;
	FarClip = farClip;
	float cotangent = 1.0f / tangent;
	m_Projection.Zero();
	m_Projection.a.x = cotangent / aspect;
	m_Projection.b.y = cotangent;
	float depth = farClip / (farClip - nearClip);
	m_Projection.c.z = -1.0f * depth;
	m_Projection.c.w = -1.0f;
	m_Projection.d.z = -(depth * nearClip);
	Flags |= FlagProjection;
	Kind &= ~FlagOrtho;
	if (gfxPipeline::m_Viewport == this)
		DoFlush();
}

// 0x005FAA70
void gfxViewport::KillAll()
{
	while (First)
		First->Release();
}

// 0x005FAAB0
void gfxViewport::SetWindow(int x, int y, int width, int height, float nearDepth, float farDepth)
{
	if (x < 0) {
		width += x;
		x = 0;
	}
	if (x + width > gfxPipeline::m_iWidth)
		width = gfxPipeline::m_iWidth - x;
	if (y < 0) {
		height += y;
		y = 0;
	}
	if (y + height > gfxPipeline::m_iHeight)
		height = gfxPipeline::m_iHeight - y;
	CurrentWindow.X = x;
	CurrentWindow.Y = y;
	CurrentWindow.Width = width;
	CurrentWindow.Height = height;
	DefaultAspect = (float)width / height * gfxPixelAspect;
	nearDepth *= 0.999999f;
	farDepth *= 0.999999f;
	CurrentWindow.Near = nearDepth;
	CurrentWindow.Far = farDepth;
	gfxRenderState::SetScissorRect(x, y, width, height);
	Screen.a.Set((float)(width >> 1), 0.0f, 0.0f, 0.0f);
	Screen.b.Set(0.0f, (float)(-height >> 1), 0.0f, 0.0f);
	Screen.c.Set(0.0f, 0.0f, farDepth - nearDepth, 0.0f);
	Screen.d.Set((float)(x + (width >> 1)), (float)(y + (height >> 1)), nearDepth, 1.0f);
	Flags |= FlagWindow;
	if (!(Kind & FlagOrtho))
		Perspective(Fov, Aspect, NearClip, FarClip);
	else if (gfxPipeline::m_Viewport == this)
		DoFlush();
}

// 0x005FAC40
void gfxViewport::ResetWindow()
{
	SetWindow(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0.0f, 1.0f);
}

// 0x005FAC60
gfxViewport::gfxViewport()
{
	RefCount = 1;
	Next = First;
	Camera.a.Set(1.0f, 0.0f, 0.0f, 0.0f);
	Camera.b.Set(0.0f, 1.0f, 0.0f, 0.0f);
	Camera.c.Set(0.0f, 0.0f, 1.0f, 0.0f);
	Camera.d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	World.a.Set(1.0f, 0.0f, 0.0f, 0.0f);
	World.b.Set(0.0f, 1.0f, 0.0f, 0.0f);
	World.c.Set(0.0f, 0.0f, 1.0f, 0.0f);
	World.d.Set(0.0f, 0.0f, 0.0f, 1.0f);
	Kind = 2;
	if (!First)
		ResetCallbacks.Add(datCallback(KillAll));
	First = this;
	Fov = 60.0f;
	Aspect = 0.0f;
	NearClip = 1.0f;
	FarClip = 1000.0f;
	ResetWindow();
}
