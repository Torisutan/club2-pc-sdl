// The code is between mcshadow.cpp and turboblurx.cpp. The names are ours.
#ifndef MCEFFECTS_CARREFLECTION_H
#define MCEFFECTS_CARREFLECTION_H

#include "mcgame/mcdata.h"

class gfxMaterial;
class gfxTexture;
class Matrix44;

// The light of the headlights and the reflections on the cars. Everything that is drawn between Begin and End gets them.
class mcCarReflection {
public:
	enum { MODE_OFF, MODE_WINDOWS, MODE_UNKNOWN2, MODE_CAR, MODE_DETAIL };	// guesses

	static void Begin(int mode);                         // 0x00512BE0
	static void FUN_00511e20();                          // before a view is drawn
	static void End();                                   // 0x00512440

	static gfxTexture *CarTextures[mcRaceConfig::MaxPlayers];	// 0x006C236C

private:
	static void SetDetailMap();                          // 0x005125D0
	static void SetTexture(int stage, gfxTexture *texture);	// 0x00512850
	static void BeginShader(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1);	// 0x00512960

	static int Mode;                                     // 0x006C2368
	static gfxTexture *Textures[4];                      // 0x006C2330, what SetTexture set last
	static unsigned int TexEnvs[4];                      // 0x006C2340
};

#endif
