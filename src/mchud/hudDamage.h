// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDDAMAGE_H
#define MCHUD_HUDDAMAGE_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "vector/vector4.h"

class gfxTexture;
class gfxViewport;
class Matrix34;

class hudDamageShared : public hudShared {
public:
	enum { NumPieces = 11 };

	// The parts of the texture.
	struct TexData {
		TexData();

		void FileIO(datParser &parser, const char *name);

		int Width;                       // +0x00
		int Height;                      // +0x04
		int X;                           // +0x08
		int Y;                           // +0x0C
		int CenterX;                     // +0x10
		int CenterY;                     // +0x14
	};

	hudDamageShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDamageShared"; }

	float BlinkThreshold;                // +0x10
	float FirstPieceStartAngle;          // +0x14, in degrees
	float PieceAngle;                    // +0x18
	float NoDamageAlpha;                 // +0x1C
	float DamageAlpha;                   // +0x20
	Vector4 Colors[NumPieces];           // +0x24
	TexData SinglePlayer;                // +0xD4
};

// Read again for each number of players on the screen.
class hudDamageSharedNumViewports : public hudShared {
public:
	hudDamageSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDamageSharedNumViewports"; }

	float Scaling;                       // +0x10
};

// The damage of the car: a ring of colored pieces, like those of a pie.
class hudDamage : public hudElement {
public:
	hudDamage();
	~hudDamage();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudDamage"; }
	virtual void Draw();

	void Init(int player, hudHud *hud, int anchor);

private:
	// center: moves the middle of the ring to the origin. position: from there to the screen.
	void DrawPiece(float angle, Vector4 color, bool damaged, const Matrix34 &center, const Matrix34 &position);

	DataSingleton<hudDamageShared> Shared;                 // +0x30
	DataSingleton<hudDamageSharedNumViewports> SharedNumViewports;                 // +0x31
	gfxViewport *Viewport;               // +0x34
	gfxTexture *Texture;                 // +0x38
};

#endif
