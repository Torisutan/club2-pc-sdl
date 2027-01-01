// The file name, aiCopHeli and UpdatePosition are in the messages of the exe. The other names are ours; the class kept the name that
// it had here before.
#ifndef MCAI_COPHELI_H
#define MCAI_COPHELI_H

#include "mcai/manager.h"
#include "vector/vector3.h"

class datBaseTokenizer;
class gfxTexture;
class mcControlledAmbient;
class mcSpotlightBeam;
class snd3DControl;
class gfxModel;
class mcControlledPath;
struct aiRail;

// A helicopter of the police: its light looks for someone on the road, and it calls the cops when it finds one.
class aiCopHelicopter {
public:
	enum { STATE_PATH, STATE_RAILS };                    // flies the way of the race file, or follows the roads

	aiCopHelicopter();                                   // 0x004AF010
	~aiCopHelicopter();                                  // 0x004AE950

	void Load(datBaseTokenizer &tokenizer);              // 0x004AE8E0
	void Update();                                       // 0x004AF290
	void Reset();                                        // 0x004AEEF0
	void Draw();                                         // 0x004ADFA0
	void DrawLight();                                    // 0x004AE200
	void Enable();                                       // 0x004AE920

	int State;                                           // +0x00
	bool Enabled;                                        // +0x04
	Vector3 Position;                                    // +0x08
	Vector3 Direction;                                   // +0x14
	float Speed;                                         // +0x20
	int Unknown24;                                       // +0x24, how long it has been near a respawn immune area, a guess
	Vector3 LightPosition;                               // +0x28, on the road, where the light should be
	Vector3 LightEnd;                                    // +0x34, a bit farther than that
	float LightRadius;                                   // +0x40
	Vector3 Target;                                      // +0x44, on the road
	Vector3 TargetVelocity;                              // +0x50
	Vector3 LastTargetVelocity;                          // +0x5C
	aiRail *Rail;                                        // +0x68
	float Fraction;                                      // +0x6C, of the way from Start to the next point
	Vector3 Start;                                       // +0x70
	float InvLength;                                     // +0x7C
	float SwingAngle;                                    // +0x80, of the light around the target
	float SwingRadius;                                   // +0x84
	aiPursuit Pursuit;                                   // +0x88
	bool CalledCops;                                     // +0x90
	mcSpotlightBeam *Beam;                               // +0x94
	gfxTexture *GlowTexture;                             // +0x98
	snd3DControl *Sound;                                 // +0x9C
	gfxModel *Model;                                     // +0xA0
	gfxModel *ConeModel;                                 // +0xA4
	mcControlledAmbient *Ambient;                        // +0xA8, what the race file says about it
	mcControlledPath *Path;                              // +0xAC, of Ambient
	Vector3 HitPosition;                                 // +0xB0, of the light
	float HitFraction;                                   // +0xBC
	Vector3 HitNormal;                                   // +0xC0
	float Height;                                        // +0xCC
	float LastHeight;                                    // +0xD0

private:
	static float FlightHeight;
	static float MaxLightRadius;
	static float MinLightRadius;
	static float FindRadius;
	static float SwingSpeed;
	static float MinDistance;
	static float MaxDistance;
	static float Acceleration;
	static float TargetAcceleration;
	static float MaxHeightDifference;
	static float LoseDistance;
	static float Drag;
	static Vector4 GroundColor;
	static Vector4 BeamColor;

	void SetPosition(const Vector3 &position);
	void FindRail();
	void UpdateLength();
	bool FollowRacer();
	bool UpdateLight();
	void Fly();
	bool NextRail();
	void Search();
	void ReturnToPath();
	bool UpdatePosition();
	void SetState(int state);
	bool UpdatePath();
	void UpdateTarget();
	void Move();
	void LoseRacer()
	{
		bool pursuing = Pursuit.Racer != 0;
		Pursuit.Clear();
		if (pursuing && !Pursuit.Racer)
			ReturnToPath();
	}
};

#endif
