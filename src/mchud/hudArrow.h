// The class name is in the exe; the other names are ours, after the texts of the tuning file.
#ifndef MCHUD_HUDARROW_H
#define MCHUD_HUDARROW_H

#include "data/fileio.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class gfxModel;
class gfxTexture;
class gfxViewport;

// The arrow that points at the next checkpoint. It is not a hudElement.
class hudArrow : public parFileIO {
public:
	hudArrow();
	~hudArrow();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName();
	virtual const char *GetDirName();

	void Init(int player);
	void Draw();
	void SetVisible(bool visible) { Visible = visible; }

private:
	bool Visible;                                        // +0x0C
	int Player;                                          // +0x10
	gfxModel *Model;                                     // +0x14
	float OffsetScalingX;                                // +0x18
	float OffsetScalingY;                                // +0x1C
	float Scale;                                         // +0x20
	gfxViewport *Viewport;                               // +0x24
	gfxTexture *Glow;                                    // +0x28
	Vector3 AmbientLight;                                // +0x2C
	Vector4 Light1Diffuse;                               // +0x38
	Vector3 Light1Dir;                                   // +0x48
	float GlowZoom;                                      // +0x54
	Vector4 GlowColor;                                   // +0x58
	Vector2 GlowPos;                                     // +0x68
};

#endif
