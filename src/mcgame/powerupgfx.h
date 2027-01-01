// The file name is in the exe. The names are ours, but those of the members.
#ifndef MCGAME_POWERUPGFX_H
#define MCGAME_POWERUPGFX_H

#include "data/fileio.h"
#include "vector/matrix34.h"
#include "vector/vector4.h"

// How a power-up looks: its picture and a model of the same shape for the edge, in a bubble with a glow around it.
class mcPowerUpGfx : public parFileIO {
public:
	mcPowerUpGfx();                                      // 0x005288E0
	virtual ~mcPowerUpGfx();                             // 0x00528990

	virtual void FileIO(datParser &parser);              // 0x005289A0

	float m_sphereScale;                                 // +0x0C
	float m_glowScale;                                   // +0x10
	float m_iconScale;                                   // +0x14
	float m_powerupScale;                                // +0x18
	float m_groundGlowScale;                             // +0x1C
	float m_powerupWidth;                                // +0x20, the distance from the picture to the model
	float m_rotRate;                                     // +0x24
	float m_sphereHeight;                                // +0x28
	float m_glowHeight;                                  // +0x2C
	float m_iconHeight;                                  // +0x30
	float m_powerupHeight;                               // +0x34
	Vector4 m_glowColor;                                 // +0x38
	Vector4 m_sphereColor;                               // +0x48
	Vector4 m_iconColor;                                 // +0x58
	Vector4 m_powerupColor;                              // +0x68
	Vector4 m_groundGlowColor1;                          // +0x78, in the middle
	Vector4 m_groundGlowColor2;                          // +0x88, at the edge
};

extern mcPowerUpGfx *PowerUpGfx[];                        // 0x006C29C8, one for each power-up

// The offset is added to the height of the matrix.
void DrawPowerUpIcon(Matrix34 matrix, int powerup, float offset, float scale);	// 0x00528CF0
void DrawPowerUpSphere(Matrix34 matrix, int powerup, float offset, float scale);	// 0x00529230
void DrawPowerUpGlow(Matrix34 matrix, int powerup, float offset, float scale);	// 0x005294F0
void DrawPowerUpGroundGlow(Matrix34 matrix, int powerup, float offset, float scale);	// 0x005297B0
// All of them, the last one only with groundGlow.
void DrawPowerUp(Matrix34 matrix, int powerup, float offset, float scale, bool groundGlow);	// 0x00529B90

// Draws the picture of a power-up on the screen, size pixels wide and high.
void FUN_00529ae0(int x, int y, int size, int powerup, const Vector4 &color);

#endif
