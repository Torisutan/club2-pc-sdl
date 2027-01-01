// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/controllerconfig.h"
#include "mcfe/heading.h"
#include "mcfe/hub.h"
#include "mcfe/listmenu.h"
#include "mcfe/mainmenu.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "gfx/texture.h"
#include "input/joystick.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "mcgame/control.h"
#include "mcui/perimeter.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"

#include <math.h>
#include <stdlib.h>


// #line gives an allocation its original line number, which the exe holds.

// In control.c, but not in its header.
enum { BINDINGS_KEYBOARD, BINDINGS_JOYSTICK, NumBindingSets };

struct mcActionName {
	int Action;
	const char *Name;
};

extern mcBinding Bindings[NumBindingSets][NUM_ACTIONS];
extern bool DevicesFound;
extern const mcActionName ActionNames[];
extern const int NumActionNames;

class mcFeControllerConfigWidgets : public datRefCount {
public:
	uiRef<mcFeHeading> Heading;                          // +0x08
	uiRef<mcFeHeadedListMenu> List;                      // +0x0C
	uiRef<mcFeMsgBox> MsgBox;                            // +0x10
};

enum { ColumnImage, ColumnAction, ColumnKeyboard, ColumnJoystick, ColumnCount };
enum { AnswerOk = 1, AnswerCancel = 2 };

// 0x0042F000
void mcFeControllerConfig::SaveAxes()
{
	if (SelectedStick != -1) {
		int stick = SelectedStick;
		for (int i = 0; i < AxisCount; i++)
			Axes[i] = ioJoystick::GetStick(stick).GetAxis(i);
	}
}

// The parameter of ioMapper::JOYSTICK_POV for the way the hat is pushed, or -1.
// 0x0042F110
static int GetPovParameter(int stick, int pov)
{
	int angle = ioJoystick::GetStick(stick).GetPov(pov);
	int direction;
	if (angle == 0)
		direction = 0;
	else if (angle == 9000)
		direction = 1;
	else if (angle == 18000)
		direction = 2;
	else if (angle == 27000)
		direction = 3;
	else
		return -1;
	return pov * 4 + direction;
}

// 0x0042F160
static bool IsPair(int a, int b, int action1, int action2)
{
	return (a == action1 && b == action2) || (a == action2 && b == action1);
}

// Must this action have a key?
// 0x0042F180
static bool IsNeeded(int action)
{
	if (IsAxisAction(action) || IsPedalAction(action) || IsPopupAxisAction(action) || action == ACTION_PAUSE
		|| (action > ACTION_UNKNOWN26 && action <= ACTION_MUSIC_DOWN))
		return false;
	return true;
}

// Can these two not have the same key?
// 0x0042F1C0
static bool IsConflict(int a, int b)
{
	if (IsPair(a, b, ACTION_ANALOG_GAS, ACTION_ANALOG_BRAKE))
		return false;
	if (IsPopupAction(a) && IsPopupAction(b) && IsPopupAxisAction(a) == IsPopupAxisAction(b))
		return true;
	if (!IsPopupAction(a) && !IsPopupAction(b))
		return true;
	return false;
}

// The same code as in other screens.
// 0x0042F230
void mcFeControllerConfig::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
}

// 0x0042F240
mcFeControllerConfig::mcFeControllerConfig(const char *name, int priority) : mcUiGroup(name, priority, 0), DelayEnd(0.0f), Delay(0.7f)
{
}

// 0x0042F300
void mcFeControllerConfig::Hide()
{
	if (HasUnmapped)
		Errorf("[there is an important control not mapped]");
	Items->Heading->Hide(false);
	Items->List->Hide();
}

// 0x0042F340
bool mcFeControllerConfig::IsMoving()
{
	return Items->Heading->IsMoving() || Items->List->IsMoving();
}

// 0x0042F370
bool mcFeControllerConfig::AcceptsInput()
{
	return Items->List->IsIdle() && !IsMoving();
}

// 0x0042F3A0
void mcFeControllerConfig::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFeControllerConfigWidgets *items = Items;
	mcFEHub *hub = HUB;
	if (AcceptsInput()) {
		switch (State) {
		case StateConfirmUnmapped:
			if (event == mcFeMsgBoxClosed) {
				switch (static_cast<uiItemEventData *>((uiEventData *)data)->Value) {
				case AnswerOk:
					SaveBindings();
					hub->Back();
					break;
				case AnswerCancel:
					State = StateList;
					break;
				}
				Input->SetActive(true);
				Input->Reset();
			}
			break;

		case StateConfirmReset:
			if (event == mcFeMsgBoxClosed) {
				switch (static_cast<uiItemEventData *>((uiEventData *)data)->Value) {
				case AnswerOk:
					State = StateFill;
					switch (SelectedDevice) {
					case mcInputDevice::MOUSE:
						SetMouseBindings();
						break;
					case mcInputDevice::JOYSTICK:
						SetJoystickBindings();
						break;
					default:
						ClearBindings(BINDINGS_JOYSTICK);
						break;
					}
					SetKeyboardBindings();
					break;
				case AnswerCancel:
					State = StateList;
					break;
				}
				Input->SetActive(true);
				Input->Reset();
			}
			break;

		case StateList:
			if (event == uiInputUp) {
				if (items->List->GetCursorRow() != 0)
					items->List->SetCursorRow(items->List->GetCursorRow() - 1, -1);
			} else if (event == uiInputDown) {
				mcFeHeadedListMenu *list = items->List;
				if (!list->IsAtLastRow())
					list->SetCursorRow(list->GetCursorRow() + 1, -1);
			} else if (event == uiInputCancel) {
				if (HasUnmapped) {
					Items->MsgBox->SetText("MB_ConfirmUnmappedControls", "IO_OK", AnswerOk, "IO_Cancel", AnswerCancel, 0, 0, 0, 0);
					Items->MsgBox->Select(AnswerCancel);
					Items->MsgBox->Show();
					Input->SetActive(false);
					State = StateConfirmUnmapped;
				} else {
					SaveBindings();
					hub->Back();
				}
			} else if (event == uiInputAccept) {
				State = StateStartWaiting;
				SaveAxes();
				Input->SetActive(false);
				char keys[10];
				ioKeyboard::GetBufferedInput(keys, sizeof(keys));
				items->List->SetHasCursorColor(true);
			} else if (event == uiInputExtra1) {
				Items->MsgBox->SetText("MB_ConfirmResetMapping", "IO_OK", AnswerOk, "IO_Cancel", AnswerCancel, 0, 0, 0, 0);
				Items->MsgBox->Select(AnswerCancel);
				Items->MsgBox->Show();
				Input->SetActive(false);
				State = StateConfirmReset;
			} else if (event == uiInputExtra2) {
				State = StateFill;
				int action = Items->List->GetCursorKey();
				Bindings[BINDINGS_JOYSTICK][action].Source = 0;
				Bindings[BINDINGS_JOYSTICK][action].Parameter = 0;
			}
			break;
		}
	}
}

// The key, button or axis that the player uses now.
// 0x0042F680
bool mcFeControllerConfig::FindInput(int *source, int *parameter)
{
	int action = Items->List->GetCursorKey();
	bool axis = false;
	if (IsAxisAction(action) || IsPopupAxisAction(action) || IsPedalAction(action))
		axis = true;

	char keys[4];
	if (ioKeyboard::GetBufferedInput(keys, 1)) {
		*source = ioMapper::KEY;
		*parameter = (unsigned char)keys[0];
		return true;
	}

	if (SelectedDevice == mcInputDevice::JOYSTICK) {
		int stick = SelectedStick;
		if (axis) {
			for (int i = 0; i < AxisCount; i++) {
				if (fabsf(ioJoystick::GetStick(stick).GetAxis(i) - Axes[i]) > 0.3f) {
					*source = ioMapper::JOYSTICK_AXIS;
					*parameter = i;
					return true;
				}
			}
		} else {
			for (int i = 0; i < ioJoystick::MaxButtons; i++) {
				if (ioJoystick::GetStick(stick).IsButtonPressed(i)) {
					*source = ioMapper::JOYSTICK_BUTTON;
					*parameter = i;
					return true;
				}
			}
			for (int j = 0; j < ioJoystick::GetStick(stick).GetPovCount(); j++) {
				if (ioJoystick::GetStick(stick).GetPov(j) != -1) {
					int pov = GetPovParameter(stick, j);
					if (pov != -1) {
						*source = ioMapper::JOYSTICK_POV;
						*parameter = pov;
						return true;
					}
				}
			}
		}
	} else if (SelectedDevice == mcInputDevice::MOUSE) {
		if (axis) {
			if (abs(ioMouse::GetDeltaX()) > 5) {
				*source = ioMapper::MOUSE_POSITION;
				*parameter = 0;
				return true;
			}
			if (abs(ioMouse::GetDeltaY()) > 5) {
				*source = ioMapper::MOUSE_POSITION;
				*parameter = 1;
				return true;
			}
		} else {
			if (ioMouse::GetPressedButtons() && ioMouse::GetChangedButtons()) {
				*source = ioMapper::MOUSE_ALL_BUTTONS;
				*parameter = ioMouse::GetPressedButtons();
				return true;
			}
			if (ioMouse::HasWheel()) {
				if (ioMouse::GetWheel() > 0) {
					*source = ioMapper::MOUSE_WHEEL;
					*parameter = 0;
					return true;
				}
				if (ioMouse::GetWheel() < 0) {
					*source = ioMapper::MOUSE_WHEEL;
					*parameter = 1;
					return true;
				}
			}
		}
	}
	return false;
}

// 0x0042F910
void mcFeControllerConfig::FillList()
{
	mcFeControllerConfigWidgets *items = Items;
	items->List->Clear(true);

	bool wheel = false;
	if (SelectedStick >= 0)
		wheel = ioJoystick::GetStick(SelectedStick).IsWheel();
	HasUnmapped = false;

	for (int i = 0; i < NumActionNames; i++) {
		int action = ActionNames[i].Action;
		// a wheel has two pedals, a joystick has one axis for both
		if (wheel) {
			if (action == ACTION_ANALOG_GAS_BRAKE)
				continue;
		} else {
			if (action == ACTION_ANALOG_GAS || action == ACTION_ANALOG_BRAKE)
				continue;
		}

		mcUiListMenu::Item *item = items->List->AddItem(action, 0);
		bool mapped = false;
		items->List->SetText(item, ColumnAction, STRINGTABLE.Get(ActionNames[i].Name)->GetText());

		if (!IsAxisAction(action) && !IsPopupAxisAction(action)) {
			wchar_t text[256];
			if (GetActionInputText(BINDINGS_KEYBOARD, ActionNames[i].Action, text, 256) && text[0]) {
				items->List->SetText(item, ColumnKeyboard, text);
				mapped = true;
			}
		} else {
			items->List->SetText(item, ColumnKeyboard, STRINGTABLE.Get("NA")->GetText());
		}

		if (SelectedDevice != mcInputDevice::KEYBOARD) {
			wchar_t text[256];
			if (GetActionInputText(BINDINGS_JOYSTICK, ActionNames[i].Action, text, 256) && text[0]) {
				items->List->SetText(item, ColumnJoystick, text);
				mapped = true;
			}
		}

		if (!mapped && IsNeeded(action)) {
			HasUnmapped = true;
			items->List->SetTexture(item, ColumnImage, UnmappedTexture);
		}
	}
}

// 0x0042FAE0
void mcFeControllerConfig::Map(int source, int parameter)
{
	int action = Items->List->GetCursorKey();
	Items->List->SetHasCursorColor(false);
	int set = source != ioMapper::KEY ? BINDINGS_JOYSTICK : BINDINGS_KEYBOARD;
	State = StateFill;

	if ((IsAxisAction(action) || IsPopupAxisAction(action) || parameter == KEY_ESCAPE) && source == ioMapper::KEY)
		return;

	// both keys of a pair do the same
	if (source == ioMapper::KEY) {
		if (parameter == KEY_RCONTROL)
			parameter = KEY_LCONTROL;
		else if (parameter == KEY_RSHIFT)
			parameter = KEY_LSHIFT;
		else if (parameter == KEY_RALT)
			parameter = KEY_LALT;
	}

	if (!HasInputName(source, parameter)) {
		Errorf("Unknown device mapping: [%d,%d] -- this would not function in a release build", source, parameter);
		return;
	}

	for (int i = 0; i < NUM_ACTIONS; i++) {
		if (action != i) {
			if (source == Bindings[set][i].Source && parameter == Bindings[set][i].Parameter && IsConflict(i, action)) {
				Bindings[set][i].Source = 0;
				Bindings[set][i].Parameter = 0;
			}
		}
	}
	Bindings[set][action].Source = source;
	Bindings[set][action].Parameter = parameter;
}

// 0x0042FC20
void mcFeControllerConfig::UpdatePerimeter()
{
	if (AcceptsInput() && State != StateConfirmReset && State != StateConfirmUnmapped) {
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "BT_save_and_back";
		const char *extra2 = "";
		const char *extra1 = "";
		if (State == StateList) {
			accept = "BT_map_control";
			extra1 = "BT_reset_to_defaults";
			if (SelectedDevice != mcInputDevice::KEYBOARD)
				extra2 = "BT_reset_current_alt_mapping";
		}
		if (State == StateWaitForInput) {
			accept = "BT_press_any_key_or_button";
			cancel = "BT_cancel_mapping";
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, extra2, true, this, uiInputExtra2, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button3, extra1, true, this, uiInputExtra1, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button7, "", true, this, uiInputUp, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button8, "", true, this, uiInputDown, &uiWidget::ReceiveEvent);
	}
}

// 0x0042FDC0
mcFeControllerConfig::~mcFeControllerConfig()
{
	if (LeftTexture)
		gfxReleaseTexture(LeftTexture);
	if (RightTexture)
		gfxReleaseTexture(RightTexture);
	if (UnmappedTexture)
		gfxReleaseTexture(UnmappedTexture);
	DeleteWidgets();
}

// 0x004235F0, the same code as in other screens
void mcFeControllerConfig::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x0042FE20
void mcFeControllerConfig::Update()
{
	if (IsActive()) {
		if (State == StateFill) {
			State = StateList;
			Input->Reset();
			DelayEnd = datTimeManager::GetElapsedTime() + Delay;
			FillList();
		}
		if (State == StateList && DelayEnd <= datTimeManager::GetElapsedTime())
			Input->SetActive(true);
		if (State == StateWaitForInput) {
			int source, parameter;
			if (FindInput(&source, &parameter))
				Map(source, parameter);
		}
		if (State == StateStartWaiting)
			State = StateWaitForInput;
		UpdatePerimeter();
	}
	mcUiGroup::Update();
}

// 0x0042FEF0
void mcFeControllerConfig::CreateWidgets()
{
#line 79
	mcFeControllerConfigWidgets *items = Items = NEW mcFeControllerConfigWidgets;
	mcUiGroup::CreateWidgets();

#line 83
	items->Heading = NEW mcFeHeading("ControllerConfig_Heading", "ControllerCon_Heading", 10);

	items->List = NEW mcFeHeadedListMenu("ControllerConfigList", ColumnCount, 40, 0, true, "navigator_largest", false);
	items->List->SetInput(Input);
	items->List->SetImageColumn(ColumnImage, "");
	items->List->SetTextColumn(ColumnAction, 64, "cc_col_button");
	items->List->SetTextColumn(ColumnKeyboard, 32, "cc_col_keyboard");
	items->List->SetTextColumn(ColumnJoystick, 32, "cc_col_alt");
	items->List->SetCursorColor(1.0f, 1.0f, 0.0f, 1.0f);

	Unknown64 = 0;
	UnmappedTexture = gfxGetTexture("ui_ping_unknown", true, false);
	LeftTexture = gfxGetTexture("ui_arrowleft", true, false);
	RightTexture = gfxGetTexture("ui_arrowright", true, false);

	Input->AddReceiver(this, uiInputExtra1, &uiWidget::ReceiveEvent);
	Input->AddReceiver(this, uiInputExtra2, &uiWidget::ReceiveEvent);
	Input->SetButton(uiInput::Extra1, 0x20);
	Input->SetScanCode(uiInput::Extra1, KEY_R);
	Input->SetScanCode(uiInput::Extra2, KEY_C);

#line 104
	items->MsgBox = NEW mcFeMsgBox("Reset_Confirmation", -100);
	items->MsgBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);

	if (!DevicesFound) {
		DevicesFound = true;
		LoadBindings();
	}
}

// 0x004301B0
void mcFeControllerConfig::Show()
{
	Items->List->Show();
	State = StateFill;
	SaveAxes();
	HasUnmapped = false;
	int device = HUB->GetMainMenu()->GetInputDevice();
	Items->Heading->SetText(InputDevices[device].Name);
	Items->Heading->Show(false);
	if (SelectedDevice == mcInputDevice::KEYBOARD)
		Items->List->SetHeading(ColumnJoystick, "");
	else
		Items->List->SetHeading(ColumnJoystick, "cc_col_alt");
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcFeControllerConfig::SelectFromVariables()
{
}
