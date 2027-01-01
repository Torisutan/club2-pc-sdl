// The file name is carmodeltype.c. The names are ours.
#ifndef MCGAME_CARMODELTYPE_H
#define MCGAME_CARMODELTYPE_H

#include "mcgame/carmodelpanel.h"
#include "mclevel/cullable.h"
#include "vector/matrix34.h"
#include "vector/vector4.h"

class gfxModel;
class gfxTexture;
class mcCarModelType;

// Creates the models of the cars and sets the state that they are drawn with.
class mcCarModelManager : public mcCullableManagerOf<mcCarModelManager> {
public:
	mcCarModelManager() : mcCullableManagerOf<mcCarModelManager>(0x171, 6, 100.0f) {}
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension) { return 0; }
	virtual void Begin(int pass);                        // 0x004E2E10
	virtual void End(int pass);                          // 0x004E2F40

	mcCarModelType *Create(const char *folder, const char *name, bool damage, bool highLods, bool bike);	// 0x004E5260
};

// The models of a car.
class mcCarModelType : public mcCullableType {
public:
	enum { MaxPanels = 11, MaxWheels = 4, MaxLods = 4, MaxPaintTextures = 8, MaxPaints = 5 };
	enum { PANEL_WHOLE, PANEL_DAMAGED, PANEL_OFF };
	enum {
		PANEL_BUMPER_FRONT, PANEL_LEFT_FRONT, PANEL_RIGHT_FRONT, PANEL_HOOD, PANEL_LEFT_MIDDLE, PANEL_RIGHT_MIDDLE,
		PANEL_LEFT_BACK, PANEL_RIGHT_BACK, PANEL_BUMPER_BACK, PANEL_TRUNK, PANEL_TOP
	};

	mcCarModelType();                                    // 0x004E3360
	virtual ~mcCarModelType();                           // 0x004E4C70

	void Load(const char *folder, const char *name, bool damage, bool highLods, bool bike);	// 0x004E4F90
	void Reset();                                        // 0x004E2D90
	void BreakAll();                                     // 0x004E16D0, all panels are damaged and some come off
	void UpdatePanel(int panel, const Matrix34 &matrix, const Vector3 &velocity);	// 0x004E1710, lets it fall off or puts it back
	gfxModel *GetPanelModel(int panel, int lod);         // 0x004E1AB0
	void SetPaint(int paint);                            // 0x004E4B30
	void RemovePaint();                                  // 0x004E4BE0, the textures that the models came with are back

	Vector3 Unknown2C;                                   // +0x002C
	Vector3 Unknown38;                                   // +0x0038
	gfxModel *BodyOne;                                   // +0x0044, the body with all panels, if they cannot come off
	gfxModel *Bodies[MaxLods];                           // +0x0048
	gfxModel *Wheels[MaxWheels][MaxLods];                // +0x0058
	gfxModel *Hubs[MaxWheels];                           // +0x0098
	gfxModel *BrakeDiscs[MaxWheels];                     // +0x00A8
	gfxModel *Shocks[MaxWheels];                         // +0x00B8
	gfxModel *Arms[MaxWheels];                           // +0x00C8
	gfxModel *Axles[2];                                  // +0x00D8
	gfxModel *Drivers[2];                                // +0x00E0
	mcCarPanel Panels[MaxPanels];                        // +0x00E8
	gfxModel *Engine;                                    // +0x1D9C
	gfxModel *Flames[2];                                 // +0x1DA0
	gfxModel *Shadow;                                    // +0x1DA8
	gfxModel *Rocket;                                    // +0x1DAC
	gfxModel *HeadlightModels[8];                        // +0x1DB0
	gfxModel *TaillightModels[4];                        // +0x1DD0
	gfxModel *BrakelightModels[4];                       // +0x1DE0
	gfxModel *ReverseLightModels[4];                     // +0x1DF0
	gfxModel *CopLightModels[4];                         // +0x1E00
	gfxModel *CopLightShellModels[2];                    // +0x1E10
	gfxModel *CopLightRearModels[8];                     // +0x1E18
	gfxModel *AirbrakeModels[2][2];                      // +0x1E38, a and b, and of each the outer and the inner one
	gfxModel *FeatherModels[2];                          // +0x1E48
	gfxModel *PistonModels[2];                           // +0x1E50
	Matrix34 Headlights[8];                              // +0x1E58, where the parts are on the car
	Matrix34 Taillights[4];                              // +0x1FD8
	Matrix34 Brakelights[4];                             // +0x2098
	Matrix34 ReverseLights[4];                           // +0x2158
	Matrix34 HeadlightGlows[8];                          // +0x2218
	Vector4 HeadlightGlowColors[8];                      // +0x2398
	Matrix34 CopLights[4];                               // +0x2418
	Matrix34 Unknown24D8[4];
	Vector4 CopLightColors[4];                           // +0x2598
	Matrix34 CopLightShells[2];                          // +0x25D8
	Matrix34 CopLightsRear[8];                           // +0x2638
	Matrix34 CopLightRearGeoms[8];                       // +0x27B8
	Matrix34 FrontLightnings[5];                         // +0x2938
	Matrix34 BackLightnings[5];                          // +0x2A28
	Matrix34 ReverseLightGlows[2];                       // +0x2B18
	Matrix34 TaillightGlows[2];                          // +0x2B78
	Matrix34 Splashes[8];                                // +0x2BD8
	Matrix34 EngineFires[2];                             // +0x2D58
	Matrix34 Feathers[2][2][8];                          // +0x2DB8, a and b, and of each the outer and the inner ones
	Matrix34 Airbrakes[2][2];                            // +0x33B8, the same
	Matrix34 Pistons[2][2][2][2];                        // +0x3478
	gfxTexture *RearLightGlow;                           // +0x3778
	gfxTexture *HeadlightGlow;                           // +0x377C
	gfxTexture *HeadlightStar;                           // +0x3780
	gfxTexture *HeadlightTexture;                        // +0x3784, what the headlights throw on the road
	int HeadlightStates[2];                              // +0x3788, 0 whole, 1, 2. A guess.
	int NumHeadlightGlows;                               // +0x3790
	int NumTaillightGlows;                               // +0x3794
	int NumCopLights;                                    // +0x3798
	int NumCopLightsRear;                                // +0x379C
	int NumCopLightShells;                               // +0x37A0
	int NumSplashes;                                     // +0x37A4
	int NumLightnings;                                   // +0x37A8
	int Unknown37AC[10];
	int NumHeadlights;                                   // +0x37D4
	int NumTaillights;                                   // +0x37D8
	int NumBrakelights;                                  // +0x37DC
	int NumReverseLights;                                // +0x37E0
	bool HasAirbrakes;                                   // +0x37E4
	bool AllBroken;                                      // +0x37E5
	float Unknown37E8[5];
	char Unknown37FC[0x14];
	float PanelDistances[MaxPanels];                     // +0x3810, from the last blow
	gfxTexture *PaintTextures[MaxPaintTextures][MaxPaints];	// +0x383C
	gfxTexture *OwnTextures[MaxPaintTextures];           // +0x38DC, those that the paints replace
	char *PaintNames[MaxPaintTextures];                  // +0x38FC
	gfxTexture *CurrentTextures[MaxPaintTextures];       // +0x391C
	int NumPaints;                                       // +0x393C
	int NumPaintTextures;                                // +0x3940
	int PanelStates[MaxPanels];                          // +0x3944

private:
	void SetPaint(gfxModel *model, int paint);           // 0x004E3030
	void RemovePaint(gfxModel *model);                   // 0x004E3080
	void LoadPaints(gfxModel *model, int panel);         // 0x004E30D0
	void LoadBodies(const char *folder, const char *name, bool highLods, bool);	// 0x004E3610
	void LoadWheels(const char *folder, const char *name, bool highLods, bool);	// 0x004E1B10
	void LoadDrivers(const char *folder, const char *name, bool highLods);	// 0x004E1E40
	void LoadBumpers(const char *folder, const char *name, bool highLods, bool damage);	// 0x004E38E0
	void LoadHoods(const char *folder, const char *name, bool highLods, bool damage);	// 0x004E3C10
	void LoadLeft(const char *folder, const char *name, bool highLods, bool damage);	// 0x004E3F80
	void LoadRight(const char *folder, const char *name, bool highLods, bool damage);	// 0x004E4490
	void LoadTop(const char *folder, const char *name, bool highLods, bool damage);	// 0x004E49A0
	void LoadLights(const char *folder, const char *name);	// 0x004E1EE0, and other parts
};

#endif
