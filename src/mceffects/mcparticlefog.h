// The file name is mcparticlefog.cpp. The names are ours.
#ifndef MCEFFECTS_MCPARTICLEFOG_H
#define MCEFFECTS_MCPARTICLEFOG_H

#include "gfx/sprites.h"
#include "mclevel/cullable.h"

class gfxTexture;

// Fog over a part of the city, an ellipse. There is a list of all of them.
class mcParticleFog : public mcCullable {
public:
	enum { MaxFogs = 32, MaxSprites = 300 };

	struct Particle {
		Particle() { Velocity.Zero(); }
		void Init(const Vector3 &position)
		{
			Position = position;
			StartPosition = position;
			Unknown00 = false;
			Unknown34 = 0.0f;
		}

		bool Unknown00;
		Vector3 Position;                                // +0x04
		Vector3 StartPosition;                           // +0x10, not used
		Vector3 Color;                                   // +0x1C
		Vector3 Velocity;                                // +0x28, a guess, not used
		float Unknown34;
	};

	mcParticleFog();                                     // 0x0050A270
	virtual ~mcParticleFog();                            // 0x00509FC0
	virtual void Draw(int pass);                         // 0x0050A030
	virtual const Vector3 &GetPosition();
	virtual const Vector3 &GetCenter();                  // 0x0050A020
	virtual float GetRadius();                           // 0x005099D0

	// Angle: around the y axis.
	void Init(int, const Vector3 &center, const Vector3 &size, float angle);	// 0x00509A00
	void Place();                                        // 0x0050A040, spreads the particles
	void Update();                                       // 0x00509B00
	void Draw();                                         // 0x00509DA0
	bool IsInside(const Vector3 &position);              // 0x00509E60

	static void DestroyAll();                            // 0x00509F10
	static bool IsInsideAny(const Vector3 &position);    // 0x00509F50
	static void UpdateAll();                             // 0x00509F90

	gfxSprite Sprites[MaxSprites];                       // +0x0014
	gfxSpriteFrame Frames[MaxSprites];                   // +0x1784
	float Unknown19DC[MaxSprites];
	Vector3 Center;                                      // +0x1E8C
	float Angle;                                         // +0x1E98
	int Unknown1E9C;
	Particle *Particles;                                 // +0x1EA0
	gfxTexture *Texture;                                 // +0x1EA4
	Vector3 Size;                                        // +0x1EA8
	int Count;                                           // +0x1EB4
};

class mcParticleFogManager : public mcCullableManagerOf<mcParticleFogManager> {
public:
	mcParticleFogManager() : mcCullableManagerOf<mcParticleFogManager>(128, 7, 100.0f) {}
	virtual mcCullableType *Get(const char *, const char *, const char *) { return 0; }
	virtual void Begin(int) {}
	virtual void End(int) {}
};

#endif
