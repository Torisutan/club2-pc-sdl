// Names: gfxViewport and its functions in the Midtown Madness 2 linker map, except the ones marked as ours. The members up to Aspect:
// OpenMM2, code/midtown2/gfx/gfxviewport.h (GPL-3.0), with our names from Next to Kind.
#ifndef GFX_VIEWPORT_H
#define GFX_VIEWPORT_H

#include "vector/matrix44.h"
#include "vector/vector2.h"

// Our names for the values.
enum gfxCullStatus { gfxCulled = 0, gfxInside, gfxClipped, gfxClippedNear, gfxClippedFar };

class gfxViewport {
public:
	// The same layout as D3DVIEWPORT9. Our names.
	struct Window {
		unsigned int X, Y, Width, Height;
		float Near, Far;                                 // the range in the depth buffer
	};

	gfxViewport();
	~gfxViewport();

	int Release()                                        // our name
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	void Ortho(float left, float right, float bottom, float top, float nearClip, float farClip);

	// An orthographic view whose units are the pixels of the window. Our name. The exe has a copy that is not inlined at 0x00419DE0.
	void SetScreenOrtho()
	{
		float right = CurrentWindow.X + CurrentWindow.Width;
		float bottom = CurrentWindow.Y + CurrentWindow.Height;
		Ortho(CurrentWindow.X, right, bottom, CurrentWindow.Y, -1.0f, 1.0f);
	}

	// fov is in degrees. aspect 0 is that of the window.
	void Perspective(float fov, float aspect, float nearClip, float farClip);

	// The same view with another distance. Our names. The exe has a copy of SetFarClip that is not inlined at 0x0046C910.
	void SetNearClip(float nearClip) { if (!(Kind & FlagOrtho)) Perspective(Fov, Aspect, nearClip, FarClip); }
	void SetFarClip(float farClip) { if (!(Kind & FlagOrtho)) Perspective(Fov, Aspect, NearClip, farClip); }

	float GetNearClip() const { return NearClip; }
	float GetFarClip() const { return FarClip; }

	// From the world to the screen. w becomes the reciprocal of the distance.
	void Project(Vector4 &out, const Vector4 &in);

	// distance is optional.
	gfxCullStatus IsSphereVisible(float x, float y, float z, float radius, float *distance);

	// Prepares the two functions below. view: 0 for the current one. Our name.
	void ComputeCullPlanes(const Matrix44 *view);
	// The radius is in w. The exe has copies that are not inlined at 0x004EB340 and 0x00471140. Our names.
	gfxCullStatus TestSphere(const Vector4 &sphere, float &distance)
	{
		Vector4 center(sphere.x, sphere.y, sphere.z, 1.0f);
		float radius = sphere.w;
		Vector4 nearSides, farSides;
		nearSides.Dot(center, CullNear);
		distance = nearSides.w;
		if (nearSides.x > radius)
			return gfxCulled;
		if (nearSides.y > radius)
			return gfxCulled;
		if (nearSides.z > radius)
			return gfxCulled;
		farSides.Dot(center, CullFar);
		if (farSides.x > radius)
			return gfxCulled;
		if (farSides.y > radius)
			return gfxCulled;
		if (farSides.z > radius)
			return gfxCulled;
		radius = -radius;
		if (nearSides.z > radius)
			return gfxClippedNear;
		if (nearSides.x > radius)
			return gfxClipped;
		if (nearSides.y > radius)
			return gfxClipped;
		if (farSides.x > radius)
			return gfxClipped;
		if (farSides.y > radius)
			return gfxClipped;
		if (farSides.z > radius)
			return gfxClipped;
		return gfxInside;
	}
	gfxCullStatus TestSphere(const Vector4 &sphere)
	{
		Vector4 center(sphere.x, sphere.y, sphere.z, 1.0f);
		float radius = sphere.w;
		Vector4 nearSides, farSides;
		nearSides.Dot(center, CullNear);
		if (nearSides.x > radius)
			return gfxCulled;
		if (nearSides.y > radius)
			return gfxCulled;
		if (nearSides.z > radius)
			return gfxCulled;
		farSides.Dot(center, CullFar);
		if (farSides.x > radius)
			return gfxCulled;
		if (farSides.y > radius)
			return gfxCulled;
		if (farSides.z > radius)
			return gfxCulled;
		radius = -radius;
		if (nearSides.z > radius)
			return gfxClippedNear;
		if (nearSides.x > radius)
			return gfxClipped;
		if (nearSides.y > radius)
			return gfxClipped;
		if (farSides.x > radius)
			return gfxClipped;
		if (farSides.y > radius)
			return gfxClipped;
		if (farSides.z > radius)
			return gfxClipped;
		return gfxInside;
	}
	// True if both spheres are outside of the same side, and so everything between them. Our name, not inlined at 0x00491EB0.
	bool IsCapsuleCulled(const Vector4 &start, const Vector4 &end)
	{
		float startRadius = start.w;
		float endRadius = end.w;
		Vector4 startCenter(start.x, start.y, start.z, 1.0f);
		Vector4 endCenter(end.x, end.y, end.z, 1.0f);
		Vector4 startNear, endNear;
		startNear.Dot(startCenter, CullNear);
		endNear.Dot(endCenter, CullNear);
		if (startNear.x > startRadius && endNear.x > endRadius)
			return true;
		if (startNear.y > startRadius && endNear.y > endRadius)
			return true;
		if (startNear.z > startRadius && endNear.z > endRadius)
			return true;
		Vector4 startFar, endFar;
		startFar.Dot(startCenter, CullFar);
		endFar.Dot(endCenter, CullFar);
		if (startFar.x > startRadius && endFar.x > endRadius)
			return true;
		if (startFar.y > startRadius && endFar.y > endRadius)
			return true;
		if (startFar.z > startRadius && endFar.z > endRadius)
			return true;
		return false;
	}
	// Only the near side and those on the left and on the right. The exe has a copy that is not inlined at 0x00521020. Our name.
	bool IsSphereOutside(const Vector4 &sphere)
	{
		Vector4 center(sphere.x, sphere.y, sphere.z, 1.0f);
		float radius = sphere.w;
		Vector4 nearSides;
		nearSides.Dot(center, CullNear);
		if (nearSides.x > radius)
			return true;
		if (nearSides.y > radius)
			return true;
		if (nearSides.z > radius)
			return true;
		return false;
	}
	// The same, not inlined.
	gfxCullStatus IsSphereVisible(const Vector4 &sphere, float &distance);
	gfxCullStatus IsSphereVisible(const Vector4 &sphere);

	void SetWindow(int x, int y, int width, int height, float nearDepth, float farDepth);
	void ResetWindow();
	void DoFlush();

	static void KillAll();                               // our name

	int RefCount;                                        // +0x000
	gfxViewport *Next;                                   // +0x004
	Matrix44 m_Projection;                               // +0x008
	Matrix44 Screen;                                     // +0x048, from the clip space to pixels
	Matrix44 Camera;                                     // +0x088
	Matrix44 World;                                      // +0x0C8
	char Unknown108[0x20];
	unsigned int Flags;                                  // +0x128, what DoFlush has to do
	float DefaultAspect;                                 // +0x12C
	int Kind;                                            // +0x130, 1: Ortho was called last
	float NearClip, FarClip;                             // +0x134
	float TanX, TanY;                                    // +0x13C, tangents of half the angles
	Vector2 Left, Right, Top, Bottom;                    // +0x144, normals of the sides in the planes x, z and y, z
	Window CurrentWindow;                                // +0x164, our name
	float Fov;                                           // +0x17C
	float Aspect;                                        // +0x180

private:
	enum { FlagWindow = 1, FlagProjection = 2, FlagOrtho = 1 };	// our names

	static gfxViewport *First;                           // 0x0085B218, our name
	static Matrix44 CullNear;                            // 0x0085B220: left, right, near side, distance
	static Matrix44 CullFar;                             // 0x0085B260: top, bottom, far side
};

#endif
