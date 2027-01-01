// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDREARVIEWMIRROR_H
#define MCHUD_HUDREARVIEWMIRROR_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class gfxTexture;
class gfxViewport;
class Matrix34;
class Matrix44;

class hudRearViewMirrorShared : public hudShared {
public:
	// The parts of the texture.
	struct TexData {
		TexData();

		void FileIO(datParser &parser, const char *name);

		int Width;                                       // +0x00
		int Height;                                      // +0x04
		int FrameX;                                      // +0x08
		int FrameY;                                      // +0x0C
		int MaskX;                                       // +0x10
		int MaskY;                                       // +0x14
	};

	hudRearViewMirrorShared();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetClassName() { return "hudRearViewMirrorShared"; }

	void Changed();

	float FieldOfView;                                   // +0x10
	float HeadlightsNearClippingDist;                    // +0x14
	float FarClippingPlane;                              // +0x18
	float HeadlightsScaleFactor;                         // +0x1C
	float YAxisScaleFactor;                              // +0x20
	int Version;                                         // +0x24, how often the file was read
	TexData SinglePlayer;                                // +0x28
	TexData MultiPlayer;                                 // +0x40
	Vector4 RegularHeadlightColor;                       // +0x58
	Vector4 CopColor1;                                   // +0x68
	Vector4 CopColor2;                                   // +0x78
};

// Read again for each number of players on the screen.
class hudRearViewMirrorSharedNumViewports : public hudShared {
public:
	hudRearViewMirrorSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetClassName() { return "hudRearViewMirrorSharedNumViewports"; }

	void Changed();

	float Scaling;                                       // +0x10
	int Version;                                         // +0x14
};

// The mirror. It shows only the lights of the other cars.
class hudRearViewMirror : public hudElement {
public:
	hudRearViewMirror();
	~hudRearViewMirror();

	virtual const char *GetClassName() { return "hudRearViewMirror"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void PositionChanged();
	virtual void Init(int player, hudHud *hud, int anchor);

private:
	enum { LIGHTS_CAR, LIGHTS_COP1, LIGHTS_COP2, LIGHTS_BIKE, LIGHTS_NONE };

	void ResetLights();
	void DrawLights(const Matrix34 &player, const Matrix34 &car, int kind);
	void UpdateViewport();
	void DrawOpponents(const Matrix44 &camera, const Matrix34 &player);
	void DrawPlayers(const Matrix44 &camera, const Matrix34 &player);

	DataSingleton<hudRearViewMirrorShared> Shared;       // +0x30
	DataSingleton<hudRearViewMirrorSharedNumViewports> SharedNumViewports; // +0x31
	gfxViewport *Viewport;                               // +0x34
	gfxTexture *MaskTexture;                             // +0x38
	gfxTexture *FrameTexture;                            // +0x3C
	gfxTexture *CarLights;                               // +0x40
	gfxTexture *BikeLight;                               // +0x44
	hudRearViewMirrorShared::TexData *Tex;               // +0x48
	int Lights;                                          // +0x4C, never read
	bool Culling;                                        // +0x50, the back of the lights is not drawn
	int SharedVersion;                                   // +0x54, what the viewport was made with
	int SharedNumViewportsVersion;                       // +0x58
};

#endif
