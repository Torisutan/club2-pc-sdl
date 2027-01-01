// The class names, DrawFlags and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDMAP_H
#define MCHUD_HUDMAP_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class gfxTexture;
class gfxViewport;
class mcRacer;
class txtFontTex;
class vehCarSim;
class Matrix34;
class Matrix44;
class Vector2;
struct txtFormat;

class hudMapSharedAllTypes : public hudShared {
public:
	// The place of an icon in the texture "hud_map_damage", in pixels.
	struct TexDef {
		TexDef() { Left = 0; Bottom = 0; Width = 32; Height = 32; }

		void FileIO(datParser &parser, const char *name);

		unsigned char Left;                              // +0x00
		unsigned char Bottom;                            // +0x01
		unsigned char Width;                             // +0x02
		unsigned char Height;                            // +0x03
	};

	hudMapSharedAllTypes();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudMapSharedAllTypes"; }

	float CheckpointIconBkgZoomMultiplier;               // +0x10
	float ActiveCheckpointBlinkSpeedModifier;            // +0x14
	float FlagBlinkSpeedModifier;                        // +0x18
	float RacerIconBkgZoomMultiplier;                    // +0x1C
	Vector4 PlayerColor;                                 // +0x20
	Vector4 OtherHumansColor;                            // +0x30
	Vector4 HookmanColor;                                // +0x40
	Vector4 OpponentColor;                               // +0x50
	Vector4 CopColor1;                                   // +0x60
	Vector4 CopColor2;                                   // +0x70
	Vector4 TeamRedIconColor;                            // +0x80
	Vector4 TeamBlueIconColor;                           // +0x90
	Vector4 RacerOutlineColor;                           // +0xA0
	Vector4 FlagColor;                                   // +0xB0
	Vector4 UnknownC0;                                   // +0xC0, not in the file
	Vector4 UnknownD0;                                   // +0xD0, not in the file
	Vector4 ActiveCheckointColor;                        // +0xE0
	Vector4 InactiveCheckointColor;                      // +0xF0
	Vector4 LastCheckpointColor;                         // +0x100
	Vector4 SecondNextCheckointColor;                    // +0x110
	Vector4 RegularHeightBkgColor;                       // +0x120
	Vector4 DifferentHeightBkgColor;                     // +0x130
	TexDef BombTexDef;                                   // +0x140
	TexDef FlagTexDef;                                   // +0x144
	TexDef CheckpointTexDef;                             // +0x148
	TexDef RacerTexDef;                                  // +0x14C
};

// A map of the city with the racers, the checkpoints and the flags.
class hudMap : public hudElement {
public:
	hudMap();
	~hudMap();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudMap"; }
	virtual void Draw();
	virtual void PositionChanged();
	virtual void Init(int player, hudHud *hud, int anchor);

	// The size of the icons.
	virtual float GetTriangleZoom() = 0;
	virtual float GetPlayerTriangleZoom() = 0;
	virtual float GetCircleZoom() = 0;
	virtual float GetFlagZoom() = 0;

	// The parameters of DrawRacer, with the name in the fifth place.
	virtual void DrawName(mcRacer *racer, const Vector4 &color, const Vector2 &direction, const Matrix34 &player, const char *name, bool, bool) {}
	// Where to draw something that is at position, on a map around center.
	virtual void ClampPosition(const Vector3 &position, const Vector3 &center, Vector3 &out) { out = position; }
	virtual void UpdateViewport() {}

protected:
	void DrawCity(const Matrix44 &view, float opacity);
	void DrawIcon(const Vector4 &color, const Matrix34 &matrix, float zoom, int left, int bottom, int width, int height);
	void DrawTriangle(const Vector4 &color, const Matrix34 &matrix, float zoom);
	void DrawCheckpoint(const Vector4 &color, const Matrix34 &matrix, const Matrix34 &player, const Vector4 &background);
	void DrawRacer(mcRacer *racer, const Vector4 &color, const Vector2 &direction, const Matrix34 &player, bool isPlayer, bool clamp, bool always);
	void DrawCheckpoints(const Matrix44 &view, const Matrix34 &player, bool all);
	void DrawFlags(const Matrix44 &view, const Vector2 &direction, const Matrix34 &player);
	void DrawOtherPlayers(const Matrix44 &view, const Vector2 &direction);
	void DrawPlayer(const Matrix44 &view, const Vector2 &direction);
	void DrawOpponents(const Matrix44 &view, const Vector2 &direction);
	bool IsChasedByCops();

	DataSingleton<hudMapSharedAllTypes> SharedAllTypes;  // +0x30
	gfxTexture *CityTexture;                             // +0x34
	gfxTexture *IconTexture;                             // +0x38
	gfxViewport *Viewport;                               // +0x3C
	int MapScreenSize;                                   // +0x40
	float Zoom;                                          // +0x44
	// The sides of the texture in the city. x and z go down from left to right and from bottom to top, so the sizes are negative.
	float Left;                                          // +0x48
	float Right;                                         // +0x4C
	float Width;                                         // +0x50
	float Bottom;                                        // +0x54
	float Top;                                           // +0x58
	float Height;                                        // +0x5C
};

class hudMapLocalShared : public hudShared {
public:
	// The parts of the texture.
	struct TexData {
		TexData();

		void FileIO(datParser &parser, const char *name);

		int Width;                                       // +0x00
		int Height;                                      // +0x04
		int BorderX;                                     // +0x08
		int BorderY;                                     // +0x0C
		int MaskX;                                       // +0x10
		int MaskY;                                       // +0x14
	};

	hudMapLocalShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudMapLocalShared"; }

	float MapZoomClose;                                  // +0x10
	float MapMedium;                                     // +0x14
	float MapZoomFar;                                    // +0x18
	float MapZoomAutoClose;                              // +0x1C
	float MapZoomAutoFar;                                // +0x20
	float TriangleZoom;                                  // +0x24
	float PlayerTriangleZoom;                            // +0x28
	float CircleZoom;                                    // +0x2C
	float FlagZoom;                                      // +0x30
	float BorderRadius;                                  // +0x34
	float BorderScale;                                   // +0x38
	float LowerZoomThreshold;                            // +0x3C, miles per hour
	float UpperZoomThreshold;                            // +0x40
	float AutoZoomSmoothing;                             // +0x44
	Vector3 BackgoundColor;                              // +0x48
	Vector4 RegularBorderColor;                          // +0x54
	Vector4 CopWarningBorderColor1;                      // +0x64
	Vector4 CopWarningBorderColor2;                      // +0x74
	float CopWarningBlinkSpeedModifier;                  // +0x84
	Vector4 TeamRedBorderColor;                          // +0x88
	Vector4 TeamBlueBorderColor;                         // +0x98
	TexData Tex;                                         // +0xA8
};

// The part of the city around the player.
class hudMapLocal : public hudMap {
public:
	hudMapLocal();
	~hudMapLocal();

	virtual const char *GetClassName() { return "hudMapLocal"; }
	virtual void Draw();
	virtual void Reset();
	virtual void Init(int player, hudHud *hud, int anchor);
	virtual float GetTriangleZoom() { return Shared->TriangleZoom; }
	virtual float GetPlayerTriangleZoom() { return Shared->PlayerTriangleZoom; }
	virtual float GetCircleZoom() { return Shared->CircleZoom; }
	virtual float GetFlagZoom() { return Shared->FlagZoom; }
	virtual void ClampPosition(const Vector3 &position, const Vector3 &center, Vector3 &out);
	virtual void UpdateViewport();

private:
	enum { ZOOM_CLOSE, ZOOM_MEDIUM, ZOOM_FAR, ZOOM_AUTO };

	void DrawBorder(const Vector2 &direction);

	DataSingleton<hudMapLocalShared> Shared;             // +0x60
	gfxTexture *MaskTexture;                             // +0x64
	gfxTexture *BorderTexture;                           // +0x68
	vehCarSim *Sim;                                      // +0x6C
};

class hudMapGlobalShared : public hudShared {
public:
	hudMapGlobalShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudMapGlobalShared"; }

	float StandardOpacity;                               // +0x10
	float TriangleZoom;                                  // +0x14
	float PlayerTriangleZoom;                            // +0x18
	float CircleZoom;                                    // +0x1C
	float FlagZoom;                                      // +0x20
	Vector4 BackgoundColor;                              // +0x24
};

// The map of the city that covers the view.
class hudMapGlobal : public hudMap {
public:
	hudMapGlobal();
	~hudMapGlobal();

	virtual const char *GetClassName() { return "hudMapGlobal"; }
	virtual void Draw();
	virtual void Reset();
	virtual float GetTriangleZoom() { return Shared->TriangleZoom; }
	virtual float GetPlayerTriangleZoom() { return Shared->PlayerTriangleZoom; }
	virtual float GetCircleZoom() { return Shared->CircleZoom; }
	virtual float GetFlagZoom() { return Shared->FlagZoom; }
	virtual void DrawName(mcRacer *racer, const Vector4 &color, const Vector2 &direction, const Matrix34 &player, const char *name, bool, bool);
	virtual void UpdateViewport();

private:
	DataSingleton<hudMapGlobalShared> Shared;            // +0x60
	txtFontTex *Font;                                    // +0x64
	txtFormat *Format;                                   // +0x68
};

#endif
