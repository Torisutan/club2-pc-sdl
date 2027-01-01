// The class name is in the exe. The file name is ours, and so are the other names except those that FileIO writes.
#ifndef MCLEVEL_STARFIELD_H
#define MCLEVEL_STARFIELD_H

#include "data/fileio.h"
#include "gfx/sprites.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class Matrix34;
class gfxTexture;

class mcStarfield : public parFileIO {
public:
	enum { NUM_STARS = 110 };

	mcStarfield() { Texture = 0; }
	virtual ~mcStarfield();                              // 0x00525230
	virtual void FileIO(datParser &parser);              // 0x00525250
	virtual const char *GetDirName() { return "tune/city"; }
	virtual const char *GetClassName() { return "mcStarfield"; }

	void Init();                                         // 0x00525AE0
	void Draw(const Matrix34 &camera);                   // 0x00525290

	struct Star {
		Vector3 Position;                                // +0x00
		float Size;                                      // +0x0C
		Vector4 Color;                                   // +0x10
	};

	gfxSprite Sprites[NUM_STARS];                           // +0x000C
	gfxSpriteFrame Frames[NUM_STARS];                    // +0x08A4
	unsigned int Colors[NUM_STARS];                      // +0x0980
	Star Stars[NUM_STARS];                               // +0x0B38
	gfxTexture *Texture;                                 // +0x18F8
	float SizeMod;                                       // +0x18FC
	Vector4 ColorMod;                                    // +0x1900
};

#endif
