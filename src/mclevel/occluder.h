// mcOccluderSystem, LoadDataset, LoadHeader and LoadPolys are in messages of the exe, the other names are ours.
#ifndef MCLEVEL_OCCLUDER_H
#define MCLEVEL_OCCLUDER_H

#include "vector/matrix34.h"
#include "vector/vector4.h"

class datBaseTokenizer;

// A flat side of something big, that hides what is behind it.
class mcOccluderPolygon {
public:
	mcOccluderPolygon();                                 // 0x0051F9D0
	~mcOccluderPolygon();                                // 0x0051FA00

	void SetVert(int index, const Vector3 &vert);        // 0x0051FA20
	const Vector3 &GetVert(int index) const;             // 0x0051FA50
	void ComputePlane();                                 // 0x0051FA60
	bool IsTouched(const Vector3 &center, float radius) const;	// 0x0051F8B0

	Vector4 Plane;                                       // +0x00
	int NumVerts;                                        // +0x10
	Vector3 *Verts;                                      // +0x14
	float ActivateDistance;                              // +0x18, how near the camera must be
};

// From where one of the views looks.
struct mcOccluderView {
	mcOccluderView();                                    // 0x0051FBF0

	void Set(const Vector3 &position, const Vector3 &direction);	// 0x0051F860

	Matrix34 Camera;                                     // +0x00
	bool Unknown30;
	Vector3 Position;                                    // +0x34
	Vector3 Direction;                                   // +0x40
};

// What a polygon hides in a view: all that is behind it and between the planes through the camera and its edges.
struct mcOccluderVolume {
	const mcOccluderPolygon *Polygon;                    // +0x00
	int NumPlanes;                                       // +0x04
	Vector4 Planes[4];                                   // +0x08
};

// The big things in a city that hide what is behind them.
class mcOccluderSystem {
public:
	enum { MAX_VIEWS = 8, MAX_VOLUMES = 8, VERSION = 2 };

	mcOccluderSystem();                                  // 0x0051FC40

	void Destroy();                                      // 0x00520040, deletes this
	bool IsHidden(const Vector3 &center, float radius) const;	// 0x0051F900
	void SetView(int view);                              // 0x005D8860, merged by LINK with sndSfx::SetVoice
	void Update(const Vector3 &position, const Vector3 &direction, int view, const Matrix34 &camera);	// 0x0051FCC0
	bool LoadDataset(const char *city, const char *path);	// 0x00520090

	int Unknown0000;
	int View;                                            // +0x0004
	bool Unknown0008;
	bool Loaded;                                         // +0x0009
	bool Unknown000A;
	mcOccluderView Views[MAX_VIEWS];                     // +0x000C
	int NumVolumes[MAX_VIEWS];                           // +0x026C
	mcOccluderVolume Volumes[MAX_VIEWS][MAX_VOLUMES];    // +0x028C
	int Version;                                         // +0x148C
	int NumPolys;                                        // +0x1490
	mcOccluderPolygon *Polys;                            // +0x1494
	char Error[0x80];                                    // +0x1498

	static bool Enabled;                                 // 0x00662E75
	static bool Unknown6C2938;
	static bool Unknown6C2939;
	static bool Frozen;                                  // 0x006C293A, the views stay as they are
	static bool Unknown6C293B;

private:
	void ResetViews();                                   // 0x0051F890
	void AddPlane(int index, mcOccluderVolume *volume, const Vector3 &camera, const Vector3 &b, const Vector3 &a);	// 0x0051F8D0
	bool AllocatePolys(int count);                       // 0x0051FA80
	void FreePolys();                                    // 0x0051FF70
	bool LoadPolys(datBaseTokenizer &tokenizer);         // 0x0051FB00
	bool LoadHeader(datBaseTokenizer &tokenizer);        // 0x0051FFC0
	bool Load(datBaseTokenizer &tokenizer);              // 0x00520060
};

extern mcOccluderSystem *OCCLUDERS;                      // 0x006C2708

#endif
