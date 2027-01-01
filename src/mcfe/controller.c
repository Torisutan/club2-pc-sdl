// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/controller.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "mcfe/hub.h"
#include "ui/text.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeControllerWidgets : public datRefCount {
public:
	uiRef<uiTranslatedText> Texts[mcFeController::ButtonCount];	// +0x08
};

// 0x00662718
static const char *ButtonNames[mcFeController::ButtonCount] = {
	"R1", "R2", "R3", "L1", "L2", "L3", "Up", "Down", "Left", "Right", "LeftStick", "RightStick", "X", "Triangle", "Square", "Circle",
	"Select", "Start"
};

// 0x0044A700
void mcFeController::InitActionNames()
{
	ActionNames[0][BUTTON_R1] = "CNTRL_Handbrake";
	ActionNames[0][BUTTON_R2] = "CNTRL_Nitro";
	ActionNames[0][BUTTON_R3] = "CNTRL_Horn_R3";
	ActionNames[0][BUTTON_L1] = "CNTRL_WeightTransfer";
	ActionNames[0][BUTTON_L2] = "CNTRL_LookBack";
	ActionNames[0][BUTTON_L3] = "CNTRL_Headlights_L3";
	ActionNames[0][BUTTON_UP] = "CNTRL_Map";
	ActionNames[0][BUTTON_DOWN] = "CNTRL_MinimapZoom";
	ActionNames[0][BUTTON_LEFT] = "CNTRL_MusicPrevious";
	ActionNames[0][BUTTON_RIGHT] = "CNTRL_MusicNext";
	ActionNames[0][BUTTON_LEFT_STICK] = "CNTRL_Steering";
	ActionNames[0][BUTTON_RIGHT_STICK] = "CNTRL_GasBrake";
	ActionNames[0][BUTTON_CROSS] = "CNTRL_Gas";
	ActionNames[0][BUTTON_TRIANGLE] = "CNTRL_Camera";
	ActionNames[0][BUTTON_SQUARE] = "CNTRL_Brake";
	ActionNames[0][BUTTON_CIRCLE] = "CNTRL_Handbrake";
	ActionNames[0][BUTTON_SELECT] = "CNTRL_Keyboard";
	ActionNames[0][BUTTON_START] = "CNTRL_Pause";

	ActionNames[1][BUTTON_R1] = "CNTRL_Handbrake";
	ActionNames[1][BUTTON_R2] = "CNTRL_Nitro";
	ActionNames[1][BUTTON_R3] = "CNTRL_Horn_R3";
	ActionNames[1][BUTTON_L1] = "CNTRL_WeightTransfer";
	ActionNames[1][BUTTON_L2] = "CNTRL_LookBack";
	ActionNames[1][BUTTON_L3] = "CNTRL_Headlights_L3";
	ActionNames[1][BUTTON_UP] = "CNTRL_Map";
	ActionNames[1][BUTTON_DOWN] = "CNTRL_MinimapZoom";
	ActionNames[1][BUTTON_LEFT] = "CNTRL_MusicPrevious";
	ActionNames[1][BUTTON_RIGHT] = "CNTRL_MusicNext";
	ActionNames[1][BUTTON_LEFT_STICK] = "CNTRL_Steering";
	ActionNames[1][BUTTON_RIGHT_STICK] = "CNTRL_GasBrake";
	ActionNames[1][BUTTON_CROSS] = "CNTRL_Gas";
	ActionNames[1][BUTTON_TRIANGLE] = "CNTRL_Camera";
	ActionNames[1][BUTTON_SQUARE] = "CNTRL_Brake";
	ActionNames[1][BUTTON_CIRCLE] = "CNTRL_WeightTransfer";
	ActionNames[1][BUTTON_SELECT] = "CNTRL_Keyboard";
	ActionNames[1][BUTTON_START] = "CNTRL_Pause";

	ActionNames[2][BUTTON_R1] = "CNTRL_Handbrake";
	ActionNames[2][BUTTON_R2] = "CNTRL_Gas";
	ActionNames[2][BUTTON_R3] = "CNTRL_Horn_R3";
	ActionNames[2][BUTTON_L1] = "CNTRL_Nitro";
	ActionNames[2][BUTTON_L2] = "CNTRL_Brake";
	ActionNames[2][BUTTON_L3] = "CNTRL_Headlights_L3";
	ActionNames[2][BUTTON_UP] = "CNTRL_Map";
	ActionNames[2][BUTTON_DOWN] = "CNTRL_MinimapZoom";
	ActionNames[2][BUTTON_LEFT] = "CNTRL_MusicPrevious";
	ActionNames[2][BUTTON_RIGHT] = "CNTRL_MusicNext";
	ActionNames[2][BUTTON_LEFT_STICK] = "CNTRL_Steering";
	ActionNames[2][BUTTON_RIGHT_STICK] = "CNTRL_GasBrake";
	ActionNames[2][BUTTON_CROSS] = "CNTRL_LookBack";
	ActionNames[2][BUTTON_TRIANGLE] = "CNTRL_Camera";
	ActionNames[2][BUTTON_SQUARE] = "CNTRL_Handbrake";
	ActionNames[2][BUTTON_CIRCLE] = "CNTRL_WeightTransfer";
	ActionNames[2][BUTTON_SELECT] = "CNTRL_Keyboard";
	ActionNames[2][BUTTON_START] = "CNTRL_Pause";

	ActionNames[3][BUTTON_R1] = "CNTRL_Handbrake";
	ActionNames[3][BUTTON_R2] = "CNTRL_Upshift";
	ActionNames[3][BUTTON_R3] = "CNTRL_Nitro_R3";
	ActionNames[3][BUTTON_L1] = "CNTRL_WeightTransfer";
	ActionNames[3][BUTTON_L2] = "CNTRL_Downshift";
	ActionNames[3][BUTTON_L3] = "CNTRL_LookBack_L3";
	ActionNames[3][BUTTON_UP] = "CNTRL_Map";
	ActionNames[3][BUTTON_DOWN] = "CNTRL_MinimapZoom";
	ActionNames[3][BUTTON_LEFT] = "CNTRL_Headlights";
	ActionNames[3][BUTTON_RIGHT] = "CNTRL_Horn";
	ActionNames[3][BUTTON_LEFT_STICK] = "CNTRL_Steering";
	ActionNames[3][BUTTON_RIGHT_STICK] = "CNTRL_GasBrake";
	ActionNames[3][BUTTON_CROSS] = "CNTRL_Gas";
	ActionNames[3][BUTTON_TRIANGLE] = "CNTRL_Camera";
	ActionNames[3][BUTTON_SQUARE] = "CNTRL_Brake";
	ActionNames[3][BUTTON_CIRCLE] = "CNTRL_Handbrake";
	ActionNames[3][BUTTON_SELECT] = "CNTRL_Keyboard";
	ActionNames[3][BUTTON_START] = "CNTRL_Pause";

	ActionNames[4][BUTTON_R1] = "CNTRL_Handbrake";
	ActionNames[4][BUTTON_R2] = "CNTRL_Upshift";
	ActionNames[4][BUTTON_R3] = "CNTRL_Nitro_R3";
	ActionNames[4][BUTTON_L1] = "CNTRL_WeightTransfer";
	ActionNames[4][BUTTON_L2] = "CNTRL_Downshift";
	ActionNames[4][BUTTON_L3] = "CNTRL_LookBack_L3";
	ActionNames[4][BUTTON_UP] = "CNTRL_Map";
	ActionNames[4][BUTTON_DOWN] = "CNTRL_MinimapZoom";
	ActionNames[4][BUTTON_LEFT] = "CNTRL_Headlights";
	ActionNames[4][BUTTON_RIGHT] = "CNTRL_Horn";
	ActionNames[4][BUTTON_LEFT_STICK] = "CNTRL_Steering";
	ActionNames[4][BUTTON_RIGHT_STICK] = "CNTRL_GasBrake";
	ActionNames[4][BUTTON_CROSS] = "CNTRL_Gas";
	ActionNames[4][BUTTON_TRIANGLE] = "CNTRL_Camera";
	ActionNames[4][BUTTON_SQUARE] = "CNTRL_Brake";
	ActionNames[4][BUTTON_CIRCLE] = "CNTRL_WeightTransfer";
	ActionNames[4][BUTTON_SELECT] = "CNTRL_Keyboard";
	ActionNames[4][BUTTON_START] = "CNTRL_Pause";

	ActionNames[5][BUTTON_R1] = "CNTRL_Handbrake";
	ActionNames[5][BUTTON_R2] = "CNTRL_Gas";
	ActionNames[5][BUTTON_R3] = "CNTRL_Horn";
	ActionNames[5][BUTTON_L1] = "CNTRL_Nitro";
	ActionNames[5][BUTTON_L2] = "CNTRL_Brake";
	ActionNames[5][BUTTON_L3] = "CNTRL_Headlights";
	ActionNames[5][BUTTON_UP] = "CNTRL_Map";
	ActionNames[5][BUTTON_DOWN] = "CNTRL_MinimapZoom";
	ActionNames[5][BUTTON_LEFT] = "CNTRL_Camera";
	ActionNames[5][BUTTON_RIGHT] = "CNTRL_MusicNext";
	ActionNames[5][BUTTON_LEFT_STICK] = "CNTRL_Steering";
	ActionNames[5][BUTTON_RIGHT_STICK] = "CNTRL_GasBrake";
	ActionNames[5][BUTTON_CROSS] = "CNTRL_LookBack";
	ActionNames[5][BUTTON_TRIANGLE] = "CNTRL_Upshift";
	ActionNames[5][BUTTON_SQUARE] = "CNTRL_WeightTransfer";
	ActionNames[5][BUTTON_CIRCLE] = "CNTRL_Downshift";
	ActionNames[5][BUTTON_SELECT] = "CNTRL_Keyboard";
	ActionNames[5][BUTTON_START] = "CNTRL_Pause";
}

// 0x0044AAA0
void mcFeController::Show()
{
	for (int i = 0; i < ButtonCount; i++)
		Fades[i].Show();
}

// 0x0044AAC0
void mcFeController::Hide()
{
	for (int i = 0; i < ButtonCount; i++)
		Fades[i].Hide(false);
}

// 0x0044AAF0
bool mcFeController::IsMoving()
{
	for (int i = 0; i < ButtonCount; i++) {
		if (Fades[i].IsMoving())
			return true;
	}
	return false;
}

// 0x0044AB20
void mcFeController::FileIO(datParser &parser)
{
	uiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "TextColor");
	parser.AddValue(name, &TextColor);
	formatf(name, sizeof(name), "ShadowColor");
	parser.AddValue(name, &ShadowColor);
	formatf(name, sizeof(name), "mTextScale");
	parser.AddValue(name, &TextScale);
	formatf(name, sizeof(name), "ShadowOffsetX");
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "ShadowOffsetY");
	parser.AddValue(name, &ShadowOffsetY);
	ButtonAnim.FileIO(parser, "ButtonAnim");
}

// 0x0044AC30
void mcFeController::SetConfig(int config, bool atOnce)
{
	LastConfig = Config;
	Config = config;
	if (atOnce) {
		mcFeControllerWidgets *items = Items;
		for (int i = 0; i < ButtonCount; i++)
			items->Texts[i]->SetText(ActionNames[Config][i]);
	} else {
		for (int i = 0; i < ButtonCount; i++) {
			if (strcmp(ActionNames[LastConfig][i], ActionNames[Config][i]))
				Fades[i].Switch();
		}
	}
}

// 0x0044AD10
mcFeController::mcFeController(const char *name, int priority) : uiGroup(name, priority, 0)
{
	TextColor.Set(1.0f, 1.0f, 1.0f, 1.0f);
	ShadowColor.Set(0.0f, 0.0f, 0.0f, 0.3f);
	TextScale = 1.0f;
	ShadowOffsetX = 3;
	ShadowOffsetY = 3;
	InitActionNames();
}

// 0x0044AE10
mcFeController::~mcFeController()
{
	Items = 0;
}

// 0x0044AE40
void mcFeController::Update()
{
	if (IsActive()) {
		mcFeControllerWidgets *items = Items;
		uiRef<mcFeColors> colors = HUB->GetColors();
		Vector4 multiplier = colors->GetColor(mcFeColors::GenericMessageModeMultiplier, false);
		Vector4 color;
		for (int i = 0; i < ButtonCount; i++) {
			Fades[i].Update();
			if (Fades[i].IsSwitchReady())
				items->Texts[i]->SetText(ActionNames[Config][i]);
			color = TextColor;
			color.Scale(Fades[i].Value);
			color.Multiply(multiplier);
			items->Texts[i]->SetBlendColor(color, 0);
			color = ShadowColor;
			color.Scale(Fades[i].Value);
			color.Multiply(multiplier);
			items->Texts[i]->SetShadow(true);
			items->Texts[i]->SetShadowColor(color, 0);
			items->Texts[i]->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
			items->Texts[i]->SetScale(TextScale, TextScale);
			items->Texts[i]->SetVisible(Fades[i].Value != 0.0f);
		}
	}
	uiGroup::Update();
}

// 0x0044B0C0
void mcFeController::CreateWidgets()
{
#line 337
	Items = NEW mcFeControllerWidgets;
	mcFeControllerWidgets *items = Items;
	for (int i = 0; i < ButtonCount; i++) {
		char name[100];
		formatf(name, sizeof(name), "button_%s", ButtonNames[i]);
#line 343
		items->Texts[i] = NEW uiTranslatedText(name, 0, 0, 0, 0, 0);
		Fades[i].SetTiming(&ButtonAnim);
	}
}

// One with others at 0x0045BAC0.
void mcFeController::DeleteWidgets()
{
	Items = 0;
}
