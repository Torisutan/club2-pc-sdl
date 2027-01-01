// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/carstats.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/string.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcfe/names.h"
#include "mcfe/perimeter.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "vector/mathutil.h"

#include <string.h>
#include <wchar.h>
#include "data/timemgr.h"
#include "mcfe/hub.h"
#include "mcgame/progressmanager.h"


// #line gives an allocation its original line number, which the exe holds.

static wchar_t NoText[1];                                // 0x006957DC, empty

// 0x004484F0
void mcFeCarStats::AddVehicle(const char *name, int vehicle)
{
	Vehicles[NumVehicles].Name = name;
	Vehicles[NumVehicles].Id = vehicle;
	NumVehicles++;
}

// 0x00448530
void mcFeCarStats::AddLogo(const char *name)
{
	LogoNames[NumLogos] = name;
	Logos[NumLogos].Name = name;
	if (strcmp(name, "none")) {
		int size = strlen(name) + sizeof("ui_logo_");
#line 101
		char *textureName = NEW char[size];
		formatf(textureName, size, "ui_logo_%s", name);
		Logos[NumLogos].TextureName = textureName;
		Logos[NumLogos].Texture = gfxGetTexture(textureName, true, false);
		char identifier[256];
		formatf(identifier, sizeof(identifier) - 1, "equip_%s_string", name);
		Logos[NumLogos].Text = STRINGTABLE.Get(identifier)->Text;
	} else {
#line 114
		Logos[NumLogos].TextureName = StringDuplicate("", __FILE__, __LINE__);
		Logos[NumLogos].Texture = 0;
		Logos[NumLogos].Text = NoText;
	}
	NumLogos++;
}

// 0x00448680
float mcFeCarStats::GetOpacity()
{
	if (Hidden)
		return 0.0f;
	return Opacity;
}

// 0x004486A0
gfxTexture *mcFeCarStats::GetLogo()
{
	if (!Hidden && Current != -1 && Vehicles[Current].EquipmentIndex)
		return Logos[Vehicles[Current].EquipmentIndex].Texture;
	return 0;
}

// 0x004486D0
void mcFeCarStats::Show()
{
	Hidden = false;
}

// 0x004486E0
void mcFeCarStats::Hide()
{
	Hidden = true;
}

// 0x004486F0
mcFeCarStats::Vehicle::Vehicle()
{
	Name = 0;
	Id = 33;
	Speed = 0.5f;
	Handling = 0.5f;
	Acceleration = 0.5f;
	Nitros = 0;
	EquipmentIndex = 0;
}

// At 0x00577C80, merged by LINK with the same function of ptx.c.
mcFeCarStats::Logo::Logo()
{
	Texture = 0;
}

// 0x00448720
void mcFeCarStats::Vehicle::FileIO(datParser &parser, const char *prefix)
{
	char name[128];
	formatf(name, sizeof(name), "%s.%s.carSpeed", prefix, Name);
	parser.AddValue(name, &Speed);
	formatf(name, sizeof(name), "%s.%s.carHandling", prefix, Name);
	parser.AddValue(name, &Handling);
	formatf(name, sizeof(name), "%s.%s.carAcceleration", prefix, Name);
	parser.AddValue(name, &Acceleration);
	formatf(name, sizeof(name), "%s.%s.carNitros", prefix, Name);
	parser.AddValue(name, &Nitros);
	formatf(name, sizeof(name), "%s.%s.equipmentIndex", prefix, Name);
	parser.AddValue(name, &EquipmentIndex);
}


enum { PicturesCar = 2 };

// 0x00448840
void mcFeCarStats::Update()
{
	uiVisual::Update();
	if (!IsActive() || !IsVisible())
		return;
	float time = datTimeManager::GetElapsedTime();
	int selection = MainSelection->GetInteger();
	int pictures = FlowControl->CurrentGroup->Pictures;
	int vehicle = VehiclePictures->GetCurrent();

	switch (State) {
	case STATE_HIDDEN:
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar) {
			State = STATE_WAITING;
			FadeStart = time;
		}
		break;
	case STATE_SHOWN:
		if (selection != mcFEHub::SELECTION_CAREER || pictures != PicturesCar || Hidden) {
			FadeStart = time;
			GrowStart = time;
			LastSpeed = Speed;
			LastHandling = Handling;
			LastAcceleration = Acceleration;
			State = STATE_FADING_OUT;
			if (LogoState == LOGO_FADING_IN) {
				LogoState = LOGO_FADING_OUT;
				LogoStart = time - (1.0f - (time - LogoStart) / EquipBlurbFade) * EquipBlurbFade;
			}
		}
		break;
	case STATE_FADING_OUT_AGAIN: {
		float t = 1.0f - (time - FadeStart) / FadeLength * 0.5f;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && !Hidden) {
			FadeStart = time - (1.0f - t) * FadeLength;
			State = STATE_FADING_IN_AGAIN;
		} else if (t < 0.0f) {
			State = STATE_FADING_IN_AGAIN;
			Opacity = 0.0f;
			FadeStart = time;
		} else
			Opacity = Min(t, 1.0f);
		break;
	}
	case STATE_FADING_IN_AGAIN: {
		float t = (time - FadeStart) / FadeLength * 0.5f;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && !Hidden) {
			if (t > 1.0f) {
				State = STATE_SHOWN;
				Opacity = 1.0f;
			} else
				Opacity = Max(t, 0.0f);
		} else {
			State = STATE_FADING_OUT;
			FadeStart = time - (1.0f - t) * FadeLength;
		}
		break;
	}
	case STATE_FADING_IN: {
		float t = (time - FadeStart) / FadeLength;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && !Hidden) {
			if (t > 1.0f) {
				State = STATE_SHOWN;
				Opacity = 1.0f;
			} else
				Opacity = Max(t, 0.0f);
		} else {
			State = STATE_FADING_OUT;
			FadeStart = time - (1.0f - t) * FadeLength;
		}
		break;
	}
	case STATE_FADING_OUT: {
		float t = 1.0f - (time - FadeStart) / FadeLength;
		if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && t < 0.0f && !Hidden) {
			State = STATE_FADING_OUT_AGAIN;
			LogoState = LOGO_HIDDEN;
			FadeStart = time - (1.0f - t) * FadeLength * 0.5f;
		} else if (t < 0.0f) {
			State = STATE_HIDDEN;
			LogoState = LOGO_HIDDEN;
			FadeStart = time;
			Opacity = 0.0f;
			Speed = Handling = Acceleration = 0.0f;
			LogoOpacity = 0.0f;
		} else
			Opacity = Min(t, 1.0f);
		break;
	}
	case STATE_WAITING:
		if ((time - FadeStart) / FadeDelay > 1.0f) {
			State = STATE_FADING_IN;
			GrowStart = time;
			Opacity = 0.0f;
			Speed = Handling = Acceleration = 0.0f;
			LastSpeed = LastHandling = LastAcceleration = 0.0f;
			LogoOpacity = 0.0f;
			FadeStart = time;
		}
		break;
	}

	if (Current != vehicle) {
		GrowStart = time;
		LastSpeed = Speed;
		LastHandling = Handling;
		LastAcceleration = Acceleration;
		if (vehicle != -1) {
			LastNitros = Nitros;
			if (PROGRESSMGR->Progress.IsBoostUnlocked())
				Nitros = Vehicles[vehicle].Nitros;
			else
				Nitros = 0;
			if (Current == -1)
				LastNitros = Nitros;
		} else
			LastNitros = Nitros;
	} else {
		float t = Max(0.0f, Min(1.0f, (time - GrowStart) / BarGrowTime));
		float speed = (vehicle == -1 ? 0.0f : Vehicles[vehicle].Speed) - LastSpeed;
		float handling = (vehicle == -1 ? 0.0f : Vehicles[vehicle].Handling) - LastHandling;
		float acceleration = (vehicle == -1 ? 0.0f : Vehicles[vehicle].Acceleration) - LastAcceleration;
		float grown = EaseOut(t);
		Speed = speed * grown + LastSpeed;
		Handling = handling * grown + LastHandling;
		Acceleration = acceleration * grown + LastAcceleration;
		if (LastNitros != Nitros)
			NitrosOpacity = 1.0f - EaseInOutAndBack(t);
		else
			NitrosOpacity = 1.0f;
		ShownNitros = t < 0.5f ? LastNitros : Nitros;
	}

	if (selection == mcFEHub::SELECTION_CAREER && pictures == PicturesCar && State == STATE_SHOWN || LogoState == LOGO_FADING_OUT) {
		if (Current != vehicle) {
			switch (LogoState) {
			case LOGO_SHOWN:
				LogoState = LOGO_FADING_OUT;
				LogoStart = time;
				break;
			case LOGO_HIDDEN:
				if (Current != -1) {
					LogoState = LOGO_FADING_IN;
					LogoVehicle = Current;
					LogoStart = time;
					LogoOpacity = 0.0f;
				}
				break;
			case LOGO_FADING_IN:
				LogoState = LOGO_FADING_OUT;
				LogoStart = time - (1.0f - (time - LogoStart) / EquipBlurbFade) * EquipBlurbFade;
				break;
			}
		} else {
			switch (LogoState) {
			case LOGO_HIDDEN:
				if (Current != -1) {
					LogoState = LOGO_FADING_IN;
					LogoVehicle = Current;
					LogoStart = time;
					LogoOpacity = 0.0f;
				}
				break;
			case LOGO_FADING_OUT: {
				float t = 1.0f - (time - LogoStart) / EquipBlurbFade;
				if (t < 0.0f) {
					LogoOpacity = 0.0f;
					LogoState = LOGO_HIDDEN;
				} else
					LogoOpacity = Min(t, 1.0f);
				break;
			}
			case LOGO_FADING_IN: {
				float t = (time - LogoStart) / EquipBlurbFade;
				if (t > 1.0f) {
					LogoOpacity = 1.0f;
					LogoState = LOGO_SHOWN;
				} else
					LogoOpacity = Max(t, 0.0f);
				break;
			}
			}
		}
	}
	Current = vehicle;
}

// 0x00448FD0
void mcFeCarStats::Draw()
{
	if (!IsVisible() || State == STATE_HIDDEN || State == STATE_WAITING)
		return;

	int speedWidth, speedHeight, handlingWidth, handlingHeight, accelerationWidth, accelerationHeight, nitrosWidth, nitrosHeight;
	int logoWidth, logoHeight;
	int logoX = 0;
	int logoY = 0;
	Font->Measure(speedWidth, speedHeight, SpeedText, TextScaleX, TextScaleY, 0);
	Font->Measure(handlingWidth, handlingHeight, HandlingText, TextScaleX, TextScaleY, 0);
	Font->Measure(accelerationWidth, accelerationHeight, AccelerationText, TextScaleX, TextScaleY, 0);
	Font->Measure(nitrosWidth, nitrosHeight, NitrosText, TextScaleX, TextScaleY, 0);
	VehiclePictures->GetCurrent();                       // the call is there, but not what it would be for
	int logo = LogoVehicle >= 0 ? (Vehicles[LogoVehicle].EquipmentIndex > 0 ? Vehicles[LogoVehicle].EquipmentIndex : -1) : -1;

	// One line for each text: the speed, the acceleration, the handling and the nitros. The bars are in a column beside them. The game
	// takes the height of the wrong line for the last one.
	int width = Max(nitrosWidth, Max(speedWidth, Max(handlingWidth, accelerationWidth)));
	int speedX = (LineJustification == JUSTIFY_CENTER ? (width - speedWidth) / 2 : 0)
		+ (LineJustification == JUSTIFY_RIGHT ? width - speedWidth : 0) + X;
	int speedY = Y;
	int accelerationX = (LineJustification == JUSTIFY_CENTER ? (width - accelerationWidth) / 2 : 0)
		+ (LineJustification == JUSTIFY_RIGHT ? width - accelerationWidth : 0) + X;
	int accelerationY = speedY + LineSpacing + speedHeight;
	int handlingX = (LineJustification == JUSTIFY_CENTER ? (width - handlingWidth) / 2 : 0)
		+ (LineJustification == JUSTIFY_RIGHT ? width - handlingWidth : 0) + X;
	int handlingY = accelerationY + LineSpacing + accelerationHeight;
	int nitrosX = (LineJustification == JUSTIFY_CENTER ? (width - nitrosWidth) / 2 : 0)
		+ (LineJustification == JUSTIFY_RIGHT ? width - nitrosWidth : 0) + X;
	int nitrosY = handlingY + LineSpacing + nitrosHeight;
	wchar_t nitros[4];
	swprintf(nitros, L"%d", ShownNitros);

	int barX = X + ColumnSpacing + width;
	int speedBarY = speedY + BarOffset - (MaxBarHeight - speedHeight) / 2;
	int speedBarRight = barX + (int)(MaxBarWidth * Speed);
	int speedTextureRight = (int)(Bar->Width * Speed);
	int handlingBarY = handlingY + BarOffset - (MaxBarHeight - handlingHeight) / 2;
	int handlingBarRight = barX + (int)(MaxBarWidth * Handling);
	int handlingTextureRight = (int)(Bar->Width * Handling);
	int accelerationBarY = accelerationY + BarOffset - (MaxBarHeight - accelerationHeight) / 2;
	int accelerationBarRight = barX + (int)(MaxBarWidth * Acceleration);
	int accelerationTextureRight = (int)(Bar->Width * Acceleration);

	if (logo > 0) {
		Font->Measure(logoWidth, logoHeight, Logos[logo].Text, TextScaleX, TextScaleY, 0);
		logoX = X + EquipOffsetX;
		logoY = Y + EquipOffsetY;
	}

	Vector4 textColor = Colors->GetColor(TextColor, false);
	Vector4 logoColor = textColor;
	Vector4 shadowColor = Colors->GetColor(ShadowColor, false);
	Vector4 barColor = Colors->GetColor(BarColor, false);
	textColor.w = TextOpacity * Opacity;
	logoColor.w = Min(Opacity, LogoOpacity) * TextOpacity * logoColor.w;
	shadowColor.w = shadowColor.w * Opacity;
	barColor.w = barColor.w * BarOpacity * Opacity;

	txtFormat format;
	if (TextShadow) {
		format.Color = PackColor(shadowColor.x, shadowColor.y, shadowColor.z, shadowColor.w * TextOpacity);
		Font->Draw(speedX + ShadowOffsetX, speedY + ShadowOffsetY, SpeedText, TextScaleX, TextScaleY, &format, false, 0);
		format.X = format.Y = 0;
		Font->Draw(handlingX + ShadowOffsetX, handlingY + ShadowOffsetY, HandlingText, TextScaleX, TextScaleY, &format, false, 0);
		format.X = format.Y = 0;
		Font->Draw(accelerationX + ShadowOffsetX, accelerationY + ShadowOffsetY, AccelerationText, TextScaleX, TextScaleY, &format, false, 0);
		format.X = format.Y = 0;
		Font->Draw(nitrosX + ShadowOffsetX, nitrosY + ShadowOffsetY, NitrosText, TextScaleX, TextScaleY, &format, false, 0);
		format.X = format.Y = 0;
		format.Color = PackColor(shadowColor.x, shadowColor.y, shadowColor.z, Min(Opacity, NitrosOpacity) * TextOpacity * shadowColor.w);
		Font->Draw(barX + ShadowOffsetX, nitrosY + ShadowOffsetY, nitros, TextScaleX, TextScaleY, &format, false, 0);
		if (logo > 0 && LogoState != LOGO_HIDDEN) {
			format.X = format.Y = 0;
			format.Color = PackColor(shadowColor.x, shadowColor.y, shadowColor.z, Min(Opacity, LogoOpacity) * TextOpacity * shadowColor.w);
			Font->Draw(logoX + ShadowOffsetX, logoY + ShadowOffsetY, Logos[logo].Text, TextScaleX, TextScaleY, &format, false, 0);
		}
	}

	format.X = format.Y = 0;
	format.Color = PackColor(textColor.x, textColor.y, textColor.z, textColor.w);
	Font->Draw(speedX, speedY, SpeedText, TextScaleX, TextScaleY, &format, false, 0);
	format.X = format.Y = 0;
	Font->Draw(handlingX, handlingY, HandlingText, TextScaleX, TextScaleY, &format, false, 0);
	format.X = format.Y = 0;
	Font->Draw(accelerationX, accelerationY, AccelerationText, TextScaleX, TextScaleY, &format, false, 0);
	format.X = format.Y = 0;
	Font->Draw(nitrosX, nitrosY, NitrosText, TextScaleX, TextScaleY, &format, false, 0);
	format.X = format.Y = 0;
	format.Color = PackColor(textColor.x, textColor.y, textColor.z, Min(Opacity, NitrosOpacity) * TextOpacity);
	Font->Draw(barX, nitrosY, nitros, TextScaleX, TextScaleY, &format, false, 0);
	if (logo > 0 && LogoState != LOGO_HIDDEN) {
		format.X = format.Y = 0;
		format.Color = PackColor(logoColor.x, logoColor.y, logoColor.z, logoColor.w);
		Font->Draw(logoX, logoY, Logos[logo].Text, TextScaleX, TextScaleY, &format, false, 0);
	}

	gfxRenderState::SetTexture(Bar);
	if (BarShadow) {
		gfxDrawRect(barX + ShadowOffsetX, speedBarY + ShadowOffsetY, speedBarRight + ShadowOffsetX,
			speedBarY + ShadowOffsetY + MaxBarHeight, 0, 0, speedTextureRight, Bar->Height,
			PackColor(shadowColor.x, shadowColor.y, shadowColor.z, shadowColor.w * BarOpacity), 0, 0, 0.0f);
		gfxDrawRect(barX + ShadowOffsetX, handlingBarY + ShadowOffsetY, handlingBarRight + ShadowOffsetX,
			handlingBarY + ShadowOffsetY + MaxBarHeight, 0, 0, handlingTextureRight, Bar->Height,
			PackColor(shadowColor.x, shadowColor.y, shadowColor.z, shadowColor.w * BarOpacity), 0, 0, 0.0f);
		gfxDrawRect(barX + ShadowOffsetX, accelerationBarY + ShadowOffsetY, accelerationBarRight + ShadowOffsetX,
			accelerationBarY + ShadowOffsetY + MaxBarHeight, 0, 0, accelerationTextureRight, Bar->Height,
			PackColor(shadowColor.x, shadowColor.y, shadowColor.z, shadowColor.w * BarOpacity), 0, 0, 0.0f);
	}
	gfxDrawRect(barX, speedBarY, speedBarRight, speedBarY + MaxBarHeight, 0, 0, speedTextureRight, Bar->Height,
		PackColor(barColor.x, barColor.y, barColor.z, barColor.w), 0, 0, 0.0f);
	gfxDrawRect(barX, handlingBarY, handlingBarRight, handlingBarY + MaxBarHeight, 0, 0, handlingTextureRight, Bar->Height,
		PackColor(barColor.x, barColor.y, barColor.z, barColor.w), 0, 0, 0.0f);
	gfxDrawRect(barX, accelerationBarY, accelerationBarRight, accelerationBarY + MaxBarHeight, 0, 0, accelerationTextureRight, Bar->Height,
		PackColor(barColor.x, barColor.y, barColor.z, barColor.w), 0, 0, 0.0f);
}

// 0x00449C10
void mcFeCarStats::FileIO(datParser &parser)
{
	char prefix[64];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	uiVisual::FileIO(parser);
	char name[128];
	formatf(name, sizeof(name), "%s.textOpacity", prefix);
	parser.AddValue(name, &TextOpacity);
	formatf(name, sizeof(name), "%s.barOpacity", prefix);
	parser.AddValue(name, &BarOpacity);
	formatf(name, sizeof(name), "%s.lineJustification", prefix);
	parser.AddValue(name, &LineJustification);
	formatf(name, sizeof(name), "%s.lineSpacing", prefix);
	parser.AddValue(name, &LineSpacing);
	formatf(name, sizeof(name), "%s.columnSpacing", prefix);
	parser.AddValue(name, &ColumnSpacing);
	formatf(name, sizeof(name), "%s.equipOffsetX", prefix);
	parser.AddValue(name, &EquipOffsetX);
	formatf(name, sizeof(name), "%s.equipOffsetY", prefix);
	parser.AddValue(name, &EquipOffsetY);
	formatf(name, sizeof(name), "%s.maxBarWidth", prefix);
	parser.AddValue(name, &MaxBarWidth);
	formatf(name, sizeof(name), "%s.maxBarHeight", prefix);
	parser.AddValue(name, &MaxBarHeight);
	formatf(name, sizeof(name), "%s.textScaleX", prefix);
	parser.AddValue(name, &TextScaleX);
	formatf(name, sizeof(name), "%s.textScaleY", prefix);
	parser.AddValue(name, &TextScaleY);
	formatf(name, sizeof(name), "%s.fadeLength", prefix);
	parser.AddValue(name, &FadeLength);
	formatf(name, sizeof(name), "%s.fadeDelay", prefix);
	parser.AddValue(name, &FadeDelay);
	formatf(name, sizeof(name), "%s.barGrowTime", prefix);
	parser.AddValue(name, &BarGrowTime);
	formatf(name, sizeof(name), "%s.equipBlurbFade", prefix);
	parser.AddValue(name, &EquipBlurbFade);
	formatf(name, sizeof(name), "%s.shadowColor", prefix);
	parser.AddValue(name, &ShadowColor);
	formatf(name, sizeof(name), "%s.textShadow", prefix);
	parser.AddValue(name, &TextShadow);
	formatf(name, sizeof(name), "%s.barShadow", prefix);
	parser.AddValue(name, &BarShadow);
	formatf(name, sizeof(name), "%s.shadowOffsetX", prefix);
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "%s.shadowOffsetY", prefix);
	parser.AddValue(name, &ShadowOffsetY);
	formatf(name, sizeof(name), "%s.barColor", prefix);
	parser.AddValue(name, &BarColor);
	formatf(name, sizeof(name), "%s.barOffset", prefix);
	parser.AddValue(name, &BarOffset);
	for (int i = 0; i < NumVehicles; i++)
		Vehicles[i].FileIO(parser, prefix);
}

// 0x0044A110
void mcFeCarStats::SetFlowControl(const datRef<mcUiFlowControl> &flowControl)
{
	FlowControl = flowControl;
}

// 0x0044A150
void mcFeCarStats::SetVehicles(const uiRef<mcUiVehicle3d> &vehicles)
{
	VehiclePictures = vehicles;
}

// 0x0044A190
mcFeCarStats::mcFeCarStats(const char *name, int priority) :
	uiVisual(name, 0, 0, 0),
	State(STATE_HIDDEN), LogoState(LOGO_HIDDEN), Hidden(true), Current(-1), LogoVehicle(0), SpeedText(0), HandlingText(0),
	LineJustification(JUSTIFY_LEFT), TextShadow(true), BarShadow(true), TextColor(mcFeColors::PerimeterButtonTexts),
	ShadowColor(mcFeColors::CentralMenuShadow), BarColor(mcFeColors::PerimeterBars), LineSpacing(2), ColumnSpacing(15),
	EquipOffsetX(0), EquipOffsetY(0), BarOffset(3), MaxBarWidth(64), MaxBarHeight(10), TextScaleX(1.0f), TextScaleY(1.0f),
	ShadowOffsetX(-5), ShadowOffsetY(-10), TextOpacity(1.0f), BarOpacity(1.0f), FadeLength(0.5f), FadeDelay(0.35f), BarGrowTime(0.5f),
	EquipBlurbFade(0.25f), Opacity(0.0f), Speed(0.0f), Handling(0.0f), Acceleration(0.0f), Nitros(0), LastNitros(0), ShownNitros(0),
	NitrosOpacity(0.0f), NumVehicles(0), NumLogos(0)
{
	AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
	Bar = gfxGetTexture("ui_statsbar", false, false);
	Font = txtGetFontTex("navigator_largest", false);
	Font->SetHalfPixel(true);
	AddLogo("none");
	JustificationNames[JUSTIFY_LEFT] = "left";
	JustificationNames[JUSTIFY_CENTER] = "center";
	JustificationNames[JUSTIFY_RIGHT] = "right";
	SpeedText = STRINGTABLE.Get("ui_speed_text")->Text;
	HandlingText = STRINGTABLE.Get("ui_handling_text")->Text;
	AccelerationText = STRINGTABLE.Get("ui_acceleration_text")->Text;
	NitrosText = STRINGTABLE.Get("ui_nitros_stats_text")->Text;
	MainSelection = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainSelectionVar, "uiVariable"));
	PlayerCar = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"));
	Perimeter = static_cast<mcFePerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcFePerimeter"));
	Colors = static_cast<mcFeColors *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Colors, "mcFeColors"));
}

// 0x0044A610
mcFeCarStats::~mcFeCarStats()
{
	if (Bar)
		gfxReleaseTexture(Bar);
	for (int i = 0; i < NumLogos; i++) {
		if (Logos[i].Texture)
			gfxReleaseTexture(Logos[i].Texture);
		delete[] Logos[i].TextureName;
	}
	txtFreeFontTex(Font);
}

// The copy that is not expanded of the inline function in text/fonttex.h; it is among the functions of another file, tagged here so that it is checked.
// 0x00405210
// txtFontTex::Draw(int x, int y, const wchar_t *text, float scaleX, float scaleY, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
