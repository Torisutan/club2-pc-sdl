// The file name (smoke.c), the class name and the names of the values in the tuning file are in the exe. The others are ours.
#ifndef MCUI_SMOKE_H
#define MCUI_SMOKE_H

#include "ui/visual.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class gfxTexture;
class gfxViewport;

// The smoke behind the menus. A small simulation of a fluid moves the last picture of the smoke a little further in every frame.
class mcUiSmoke : public uiVisual {
public:
	// A rectangle that sets the values of the smoke in it. The whole picture is 1 wide and 1 high.
	struct Source {
		Source();

		float PosX;                          // +0x00
		float PosY;                          // +0x04
		float Width;                         // +0x08
		float Height;                        // +0x0C
		Vector2 Velocity;                    // +0x10
		float Temperature;                   // +0x18
		Vector3 Color;                       // +0x1C
		bool EnableVelocityX;                // +0x28
		bool EnableVelocityY;                // +0x29
		bool EnableTemperature;              // +0x2A
		bool EnableColor;                    // +0x2B
	};

	// One place of the grid of the simulation. The neighbours of a cell are around it in memory.
	struct Cell {
		Cell();

		void Reset();
		void Move(const mcUiSmoke *smoke, const Cell *old);
		void ComputeDivergence(const mcUiSmoke *smoke);
		void RelaxPressure(const mcUiSmoke *smoke);
		void ApplyPressure(const mcUiSmoke *smoke);

		float Temperature;                   // +0x00
		Vector2 Velocity;                    // +0x04
		float Pressure;                      // +0x0C
		float LastPressure;                  // +0x10
		float Divergence;                    // +0x14
		Vector2 TexCoord;                    // +0x18, where in the last picture the smoke here comes from
	};

	mcUiSmoke(const char *name, int priority);
	~mcUiSmoke();

	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiSmoke"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiSmoke", name)) return true; return uiVisual::IsClass(name); }

	// Makes a picture of the smoke in this color. It is good until the next Update.
	gfxTexture *Render(const Vector4 &color);
	void SetBlendColor(const Vector4 &color);
	void SetBackgroundBlendColor(const Vector3 &color);

private:
	enum { SourceCount = 15 };

	void Reset();
	void ClearTargets();
	void DrawSource(int index);
	void DrawTemperatures();
	void DrawSmoke();
	void DrawBackground();
	void DrawVelocities();
	void MoveSmoke();
	void ApplySource(const Source &source);
	void ApplySources();
	void ApplyMoreSources();
	void Simulate();

	Source Sources[SourceCount];         // +0x58, from the tuning file
	Source MoreSources[SourceCount];     // +0x2EC
	Cell *CellsA;                        // +0x580
	Cell *CellsB;                        // +0x584
	Cell *Cells;                         // +0x588, one of the two
	Cell *LastCells;                     // +0x58C, the other one
	int CellCount;                       // +0x590
	int Columns;                         // +0x594
	int Rows;                            // +0x598
	float CellSize;                      // +0x59C
	float InvCellSize;                   // +0x5A0
	int NumSamples;                      // +0x5A4
	float Relaxation;                    // +0x5A8
	float MaxVelocity;                   // +0x5AC
	int MoreSourceCount;                 // +0x5B0
	float Viscosity;                     // +0x5B4
	float ThermalDiffusion;              // +0x5B8
	float ThermalBuoyancy;               // +0x5BC
	float TemperatureAmbient;            // +0x5C0
	float TemperatureBottom;             // +0x5C4
	float TemperatureTop;                // +0x5C8
	float TemperatureLeft;               // +0x5CC
	float TemperatureRight;              // +0x5D0
	gfxTexture *Picture;                 // +0x5D4, one of the two
	gfxTexture *TargetA;                 // +0x5D8
	gfxTexture *TargetB;                 // +0x5DC
	gfxTexture *FirstPicture;            // +0x5E0
	gfxTexture *Background;              // +0x5E4
	gfxViewport *TargetViewport;         // +0x5E8
	gfxViewport *GridViewport;           // +0x5EC
	gfxViewport *SourceViewport;         // +0x5F0
	bool Unknown5F4;                     // +0x5F4
	int NumberOfSimulationIterationsPerFrame;              // +0x5F8
	bool SourcesHaveColors;              // +0x5FC
	bool StartsWithPicture;              // +0x5FD
	bool ShowTemperatures;               // +0x5FE
	bool ShowVelocities;                 // +0x5FF
	bool ShowBackground;                 // +0x600
	bool EveryOtherFrame;                // +0x601
	bool ClearPending;                   // +0x602
	int DisplayWidth;                    // +0x604
	int DisplayHeight;                   // +0x608
	Vector4 BlendColor;                  // +0x60C
	Vector3 BackgroundBlendColor;        // +0x61C
	bool OddFrame;                       // +0x628
	int SourceZoneX;                     // +0x62C
	int SourceZoneY;                     // +0x630
	float mColorMultiplier;              // +0x634
	bool Unknown638;                     // +0x638
	int SelectedSource;                  // +0x63C
	int PSXColorOffset1;                 // +0x640
	int PSXColorOffset2;                 // +0x644
	float PSXColorOffsetDisableTime;     // +0x648
	float PSXColorOffsetTime;            // +0x64C
	float PSXColorOffsetPauseTime;       // +0x650
	float NonPSXColorOffset1;            // +0x654
	float NonPSXColorOffset2;            // +0x658
	float Time;                          // +0x65C
	bool ShowSources;                    // +0x660
	bool ShowSelectedSource;             // +0x661
};

#endif
