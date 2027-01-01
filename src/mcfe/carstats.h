// The file name (carstats.cpp) and the class name are in the exe, and so are the names of the tuning file. The other names are ours.
#ifndef MCFE_CARSTATS_H
#define MCFE_CARSTATS_H

#include "mcfe/colors.h"
#include "mcui/flowcontrol.h"
#include "mcui/vehicle3d.h"
#include "ui/variable.h"
#include "ui/visual.h"

#include <wchar.h>

class gfxTexture;
class mcFePerimeter;
class txtFontTex;

// The bars for the speed, the handling and the acceleration of the car that is chosen, the number of its nitros, and the logo of
// its maker.
class mcFeCarStats : public uiVisual {
public:
	mcFeCarStats(const char *name, int priority);
	~mcFeCarStats();

	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeCarStats"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeCarStats", name)) return true; return uiVisual::IsClass(name); }

	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);
	void SetVehicles(const uiRef<mcUiVehicle3d> &vehicles);
	void AddVehicle(const char *name, int vehicle);
	void AddLogo(const char *name);                      // of a maker of cars or parts
	void Show();
	void Hide();
	float GetOpacity();
	gfxTexture *GetLogo();                               // of the maker of the car, or 0

private:
	enum { MaxVehicles = 32, MaxLogos = 17 };
	enum { JUSTIFY_LEFT, JUSTIFY_CENTER, JUSTIFY_RIGHT, JustificationCount };

	enum {
		STATE_WAITING,                                   // for FadeDelay
		STATE_FADING_IN,
		STATE_FADING_OUT,
		STATE_FADING_IN_AGAIN,                           // the same as FADING_IN and FADING_OUT but half as fast
		STATE_FADING_OUT_AGAIN,
		STATE_HIDDEN,
		STATE_SHOWN
	};
	enum { LOGO_FADING_IN, LOGO_FADING_OUT, LOGO_HIDDEN, LOGO_SHOWN };

	struct Vehicle {
		Vehicle();
		void FileIO(datParser &parser, const char *prefix);

		const char *Name;                                // +0x00
		int Id;                                          // +0x04, of mcUiVehicle3d
		float Speed;                                     // +0x08, this and the next two are from 0 to 1
		float Handling;                                  // +0x0C
		float Acceleration;                              // +0x10
		int Nitros;                                      // +0x14
		int EquipmentIndex;                              // +0x18, of the logo
	};

	struct Logo {
		Logo();

		char *TextureName;                               // +0x00
		const char *Name;                                // +0x04
		const wchar_t *Text;                             // +0x08
		gfxTexture *Texture;                             // +0x0C
	};

	int State;                                           // +0x058
	int LogoState;                                       // +0x05C, of the text of the logo
	bool Hidden;                                         // +0x060
	int Current;                                         // +0x064, the vehicle, or -1
	int LogoVehicle;                                     // +0x068, the vehicle with the logo whose text is shown
	float LogoOpacity;                                   // +0x06C
	float LogoStart;                                     // +0x070, of the fade
	gfxTexture *Bar;                                     // +0x074
	txtFontTex *Font;                                    // +0x078
	const wchar_t *SpeedText;                            // +0x07C
	const wchar_t *HandlingText;                         // +0x080
	const wchar_t *AccelerationText;                     // +0x084
	const wchar_t *NitrosText;                           // +0x088

	// Most of these are in the tuning file.
	int LineJustification;                               // +0x08C
	bool TextShadow;                                     // +0x090
	bool BarShadow;                                      // +0x091
	int TextColor;                                       // +0x094, this and the next two are colors of mcFeColors
	int ShadowColor;                                     // +0x098
	int BarColor;                                        // +0x09C
	const char *JustificationNames[JustificationCount];  // +0x0A0
	int LineSpacing;                                     // +0x0AC
	int ColumnSpacing;                                   // +0x0B0
	int EquipOffsetX;                                    // +0x0B4, of the text of the logo
	int EquipOffsetY;                                    // +0x0B8
	int BarOffset;                                       // +0x0BC
	int MaxBarWidth;                                     // +0x0C0
	int MaxBarHeight;                                    // +0x0C4
	float TextScaleX;                                    // +0x0C8
	float TextScaleY;                                    // +0x0CC
	int ShadowOffsetX;                                   // +0x0D0
	int ShadowOffsetY;                                   // +0x0D4
	float TextOpacity;                                   // +0x0D8
	float BarOpacity;                                    // +0x0DC
	float FadeLength;                                    // +0x0E0, all times are in seconds
	float FadeDelay;                                     // +0x0E4
	float BarGrowTime;                                   // +0x0E8
	float EquipBlurbFade;                                // +0x0EC

	float FadeStart;                                     // +0x0F0
	float Opacity;                                       // +0x0F4
	float GrowStart;                                     // +0x0F8
	float LastSpeed;                                     // +0x0FC, where the bars grow from
	float LastHandling;                                  // +0x100
	float LastAcceleration;                              // +0x104
	float Speed;                                         // +0x108, what the bars show now
	float Handling;                                      // +0x10C
	float Acceleration;                                  // +0x110
	int Nitros;                                          // +0x114
	int LastNitros;                                      // +0x118
	int ShownNitros;                                     // +0x11C
	float NitrosOpacity;                                 // +0x120

	Vehicle Vehicles[MaxVehicles];                       // +0x124
	int NumVehicles;                                     // +0x4A4
	Logo Logos[MaxLogos];                                // +0x4A8
	const char *LogoNames[MaxLogos];                     // +0x5B8
	int NumLogos;                                        // +0x5FC
	uiRef<mcFeColors> Colors;                            // +0x600
	uiRef<mcFePerimeter> Perimeter;                      // +0x604
	uiRef<mcUiVehicle3d> VehiclePictures;                // +0x608
	datRef<mcUiFlowControl> FlowControl;                 // +0x60C
	uiRef<uiVariable> MainSelection;                     // +0x610
	uiRef<uiVariable> PlayerCar;                         // +0x614
};

#endif
