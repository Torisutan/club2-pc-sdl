// The file name is carmodel.c. The names are ours, except those with m_ and the limits of the suspension.
#ifndef MCGAME_CARMODEL_H
#define MCGAME_CARMODEL_H

#include <wchar.h>
#include "mceffects/mcrain.h"
#include "mceffects/swptx.h"
#include "mcgame/carmodeltype.h"
#include "mcgame/opponenticon.h"
#include "mclevel/cullable.h"
#include "vector/matrix34.h"
#include "vehicle/model.h"

class datCallback;
class gfxTexture;
class mcCarShadow;
class mcExhaust;
class mcSpotlightBeam;
class snd3DControl;
class txtFontTex;
class vehCarSim;
class vehDriver;

class mcCarModel : public vehModel, public mcCullable {
public:
	enum { MaxHeadlights = 2 };

	mcCarModel();                                        // 0x004CE490
	virtual ~mcCarModel();                               // 0x004C9600

	virtual void FileIO(datParser &parser);              // 0x004C4470
	virtual void Reset();                                // 0x004C4540
	virtual void Update();                               // 0x004CA500
	virtual void Draw(int pass);                         // 0x004CAC30
	virtual const Vector3 &GetPosition() { return Matrix->d; }	// 0x004C4BA0
	virtual const Vector3 &GetCenter() { return Matrix->d; }
	virtual float GetRadius() { return 4.0f; }           // 0x004C4BB0
	virtual void UpdateLod();                            // 0x004C4C30

	void Init(const char *name, const Matrix34 &matrix, vehCarSim *carSim, bool damage, bool highLods, bool bike);	// 0x004CDCB0
	void ResetDamage();                                  // 0x004C4B90
	void SetHeadlights(bool on);                         // 0x004C4BF0
	void FUN_004c5030(int color, int, const wchar_t *name, bool, bool, bool always);	// draws the name of the driver above the car

	void FireMissile(bool back);                         // 0x004C4A30
	void FireGuns(bool back);                            // 0x004C9A30

	void SetUnknownA090(const Vector4 &value) { UnknownA090 = value; }	// not inlined at 0x004C4120, the light on the car
	void SetLights(int lights, bool on);                 // 0x004C4BC0, a bit for each
	bool IsLightOn(int light) const { return LightFlags >> light & 1; }
	mcSpotlightBeam *GetHeadlight(int index) const { return Headlights[index]; }
	mcCarModelType *GetType() const { return (mcCarModelType *)Type; }

private:
	void UpdateMissile();                                // 0x004C4600
	void DrawIconText(int color, const Vector3 &position, const wchar_t *text);	// 0x004C4CF0
	void UpdateWaterTrails();                            // 0x004C5E50
	void UpdateShallowWater();                           // 0x004C6170
	void UpdateRain();                                   // 0x004C68E0
	void UpdateEngineFire();                             // 0x004C77F0
	void UpdateExplosion();                              // 0x004C73C0
	void ComputeRainRadius();                            // 0x004C59D0
	void BeginReflection(bool envMap);                   // 0x004C9010, for the body and the panels
	void EndReflection();                                // 0x004C92F0
	void DrawPanels(const Matrix34 *matrices, int lod);  // 0x004C93A0
	void UpdatePanels();                                 // 0x004C9400
	float UpdateTrunk();                                 // 0x004C9430, returns TrunkAngle
	void DrawWaterReflection();                          // 0x004CAA70

public:
	bool Unknown20;                                      // +0x20
	const Matrix34 *Matrix;                              // +0x24, that of the car
	Matrix34 LastMatrix;                                 // +0x28
	Vector3 Unknown58;
	int Paint;                                           // +0x64
	bool MissileHit;                                     // +0x68
	vehDriver *Driver;                                   // +0x6C
	mcExhaust *Exhaust;                                  // +0x70
	vehCarSim *CarSim;                                   // +0x74
	mcWaterSpray WaterSprays[8];                         // +0x78
	mcSpotlightBeam *Headlights[MaxHeadlights];          // +0x95D8
	mcCarShadow *Shadow;                                 // +0x95E0
	int Unknown95E4;
	unsigned short LightFlags;                           // +0x95E8, a bit for each light that is on
	float BrakeGlow;                                     // +0x95EC, 0 to 1, how hot the brake discs are
	Matrix34 GroundMatrix;                               // +0x95F0, the ground below the car, b is its normal
	float GroundFraction;                                // +0x9620, where the ground is on the line down, 1 without ground
	Vector4 m_lightningStartColor;                       // +0x9624
	Vector4 m_lightningEndColor;                         // +0x9634
	int m_lightningDetailLevel;                          // +0x9644
	int m_lightningNumberOfForks;                        // +0x9648
	bool m_lightningForkShape;                           // +0x964C
	mcOpponentIcon Icon;                                 // +0x9650
	bool Unknown965C;                                    // +0x965C, the maps show the car only if it is set
	float DrawnTrunkAngle;                               // +0x9660
	float CopLightTime;                                  // +0x9664
	bool MissileActive;                                  // +0x9668
	float MissileTime;                                   // +0x966C, until it explodes
	Matrix34 MissileMatrix;                              // +0x9670
	Vector3 MissileVelocity;                             // +0x96A0
	float MissilePitch;                                  // +0x96AC
	float RainStretch;                                   // +0x96B0, how the rain grows: the factor of its height
	float RainStartTangent;                              // +0x96B4
	float RainEndTangent;                                // +0x96B8
	float RainStartWidth;                                // +0x96BC
	float RainEndWidth;                                  // +0x96C0
	float Unknown96C4;
	float Unknown96C8;
	Vector4 Unknown96CC;
	bool HasWeapons;                                     // +0x96DC
	datCallback *RainCallback;                           // +0x96E0
	Vector4 Unknown96E4;
	Vector4 Unknown96F4;
	mcRipples Ripples;                                   // +0x9704
	mcWaterTrail WaterTrails[2];                         // +0x9CC4
	swPtxSystem *ShallowWater;                           // +0xA05C
	swPtxSystem *DeepWater;                              // +0xA060
	swPtxSystem *Mist;                                   // +0xA064
	swPtxSystem *Rain;                                   // +0xA068
	swPtxSystem *EngineFire;                             // +0xA06C
	swPtxSystem *EngineSmoke;                            // +0xA070
	swPtxSystem *ExplosionFire;                          // +0xA074
	swPtxSystem *ExplosionSmoke;                         // +0xA078
	swPtxSystem *MissileFire;                            // +0xA07C, this one and the next three only with weapons
	swPtxSystem *MissileSmoke;                           // +0xA080
	swPtxSystem *BulletSmoke;                            // +0xA084
	swPtxSystem *BulletFlash;                            // +0xA088
	swPtxSystem *EngineSparks;                           // +0xA08C
	Vector4 UnknownA090;
	Matrix34 CopLights[4];                               // +0xA0A0
	bool UnknownA160;                                    // +0xA160, the side of the last blow that did damage
	bool UnknownA161;                                    // +0xA161, the car does not touch the others, a guess
	bool UnknownA162;
	bool UnknownA163;
	bool UnknownA164;                                    // +0xA164, the lights of a cop's icon can be on
	float TrunkAngle;                                    // +0xA168, in degrees, a loose trunk lid jumps on bumps
	int UnknownA16C;
	float TrunkSpeed;                                    // +0xA170
	short CarLod;                                        // +0xA174
	short UnknownA176;
	short VisibleInOwnView;                              // +0xA178, from a message of the exe: "IsVisibileInOwnView"
	txtFontTex *Font;                                    // +0xA17C
	float UnknownA180;
	float SuspensionLimitFront;                          // +0xA184
	float SuspensionLimitRear;                           // +0xA188
	snd3DControl *MissileSound;                          // +0xA18C
	snd3DControl *TrunkSound;                            // +0xA190
	bool UnknownA194;
};

void LoadCarModelIcons();
void FreeCarModelIcons();

#endif
