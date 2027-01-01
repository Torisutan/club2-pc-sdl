// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/cheatcodes.h"
#include "mcfe/heading.h"
#include "mcfe/keyboard.h"
#include "mcfe/mainmenu.h"
#include "mcfe/names.h"
#include "mceffects/turboblurx.h"
#include "mcgame/carsim.h"
#include "mcgame/gamestate.h"
#include "mcgame/mcdata.h"
#include "core/output.h"
#include "snd_control/control.h"
#include "ui/base.h"
#include "ui/input.h"


// #line gives an allocation its original line number, which the exe holds.

int Cheats;                                              // 0x006957C0

class mcFeCheatCodesWidgets : public datRefCount {
public:
	uiRef<mcFeHeading> Heading;          // +0x08
	uiRef<uiInput> KeyboardInput;        // +0x0C
	uiRef<mcFeKeyboard> Keyboard;        // +0x10
};

// The codes in this file are written like this, so that nobody finds them in the exe. Our name.
// 0x00441EE0
void EncodeCheat(char *dest, const char *text)
{
	int key = 0x45;
	while (*text)
		*dest++ = *text++ + key++;
	*dest = 0;
}

// 0x00441F10
void mcFeCheatCodes::SetCheat(int cheat, bool on)
{
	switch (cheat) {
		case CHEAT_ALL_IN_RACE:
			InfiniteNitro = on;
			CarWeapons = on;
			NoDamage = on;
			break;
		case CHEAT_ALL_OPEN:
			mcConfig::OpenAll(on);
			break;
		case CHEAT_8:
			Unknown006C38D4 = on;
			break;
		case CHEAT_WEAPONS:
			CarWeapons = on;
			break;
		case CHEAT_RACES_OPEN:
			AllRacesOpen = true;
			break;
		case CHEAT_NO_DAMAGE:
			NoDamage = on;
			break;
		case CHEAT_CITIES_OPEN:
			AllCitiesOpen = true;
			break;
		case CHEAT_CUSTOMIZATION_OPEN:
			AllCustomizationOpen = true;
			break;
		case CHEAT_VEHICLES_OPEN:
			AllVehiclesOpen = true;
			break;
		case CHEAT_ABILITIES_OPEN:
			AllAbilitiesOpen = true;
			break;
		case CHEAT_TURBO_BLUR:
			AlwaysTurboBlur = true;
			break;
		case CHEAT_INFINITE_NITRO:
			InfiniteNitro = on;
			break;
	}
}

// 0x00442030
mcFeCheatCodes::mcFeCheatCodes(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
#line 44
	Sound = NEW sndControl("ui:cheat_code_entered");
}

// 0x00442110
void mcFeCheatCodes::Show()
{
	Shown = true;
	Items->Heading->Show(false);
	Items->Keyboard->ResetCursor();
	Items->Keyboard->SetText("");
	Items->Keyboard->Show(false);
	Input->SetActive(false);
	Unknown6C = 1;
	Opening = true;
	Items->KeyboardInput->SetActive(false);
}

// 0x00442170
void mcFeCheatCodes::Hide()
{
	Items->Heading->Hide(false);
	Items->Keyboard->Hide(false);
	Shown = false;
}

// 0x004421A0
bool mcFeCheatCodes::IsMoving()
{
	return Items->Heading->IsMoving() || Items->Keyboard->IsFading();
}

// 0x004421D0
mcFeCheatCodes::~mcFeCheatCodes()
{
	Items.Release();
	delete Sound;
}

// 0x00442210
void mcFeCheatCodes::UpdatePerimeter()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenCheatCodes && !HUB->IsChanging()) {
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "";
		const char *hotkeys = "";
		const char *shift = "";
		if (AcceptsInput()) {
			cancel = "BT_back_to_previous_screen";
			accept = "BT_ok_to_press_key";
			hotkeys = "BT_for_hot_keys";
			shift = Items->Keyboard->IsInSavedTexts() ? "BT_to_toggle_hotkey_pages" : "BT_to_shift";
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, hotkeys, true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button5, shift, true, 0, 0, &uiWidget::ReceiveEvent);
	}
}

// 0x004423D0
void mcFeCheatCodes::Update()
{
	if (IsActive()) {
		if (Opening && !IsMoving()) {
			Items->KeyboardInput->SetActive(true);
			Items->Keyboard->ResetCursor();
			Items->Keyboard->SetText("");
			Items->Keyboard->Show(false);
			Items->KeyboardInput->Reset();
			Opening = false;
		}
		UpdatePerimeter();
		mcUiGroup::Update();
	}
}

// 0x00442450
void mcFeCheatCodes::CreateWidgets()
{
#line 60
	mcFeCheatCodesWidgets *items = Items = NEW mcFeCheatCodesWidgets;
	mcUiGroup::CreateWidgets();
#line 64
	items->Heading = NEW mcFeHeading("Cheat_Codes_Heading", "CheatCodes_Heading", 10);
#line 66
	items->Keyboard = NEW mcFeKeyboard("CheatCodeKeyboard", 0);
	items->Keyboard->Hide(false);
	items->Keyboard->Create(7, 10, 16, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS | mcUiKeyboard::KEYS_SAVED_TEXTS);
	items->Keyboard->SetIgnoresMessageMode(false);
#line 71
	items->KeyboardInput = NEW uiInput("CheatCodeKeyboardInput", 0);
	items->KeyboardInput->SetActive(false);
	items->KeyboardInput->AddReceiver(items->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
}

// 0x004235F0, the same code as in other screens
void mcFeCheatCodes::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x00442670
bool mcFeCheatCodes::EnterCode(const char *text)
{
	char code[128];
	EncodeCheat(code, text);
	Displayf("CHEAT: %s", code);
	uiRef<mcFeMainMenu> menu = HUB->GetMainMenu();       // not used
	if (!strncmp(code, "\xB9\xBB\xB4\xAA\xB5\xAF\xBD", 7)) {	// tumbler
		Cheats ^= CHEAT_GYRO;
		return true;
	}
	if (!strncmp(code, "\xA6\xB7\xBC\xA9\xBC\xBA\xAC\xBE\xB8", 9)) {	// aquaspark
		Unknown0069939C = true;
		Cheats ^= CHEAT_2000;
		return true;
	}
	if (!strncmp(code, "\xB8\xBA\xA8\xBA\xB5\xB3\xBF\xB1", 8)) {	// starlite
		AlwaysTurboBlur = true;
		Cheats ^= CHEAT_TURBO_BLUR;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x83", 15)) {	// howhardcanitbe0
		Displayf("Difficulty 0.1");
		AIDifficulty = 0.1f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x84", 15)) {	// howhardcanitbe1
		Displayf("Difficulty 0.2");
		AIDifficulty = 0.2f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x85", 15)) {	// howhardcanitbe2
		Displayf("Difficulty 0.3");
		AIDifficulty = 0.3f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x86", 15)) {	// howhardcanitbe3
		Displayf("Difficulty 0.4");
		AIDifficulty = 0.4f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x87", 15)) {	// howhardcanitbe4
		Displayf("Difficulty 0.5");
		AIDifficulty = 0.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x88", 15)) {	// howhardcanitbe5
		Displayf("Difficulty 0.6");
		AIDifficulty = 0.6f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x89", 15)) {	// howhardcanitbe6
		Displayf("Difficulty 0.7");
		AIDifficulty = 0.7f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x8A", 15)) {	// howhardcanitbe7
		Displayf("Difficulty 0.8");
		AIDifficulty = 0.8f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x8B", 15)) {	// howhardcanitbe8
		Displayf("Difficulty 0.9");
		AIDifficulty = 0.9f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xB0\xAA\xBC\xAF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x8C", 15)) {	// howhardcanitbe9
		Displayf("Difficulty 1");
		AIDifficulty = 1.0f;
		return true;
	}
	if (!strncmp(code, "\xB8\xBA\xA8\xBA\xB9\xB9\xC2\xB1\xBF", 9)) {	// starpower
		NoDamage = !NoDamage;
		Cheats ^= CHEAT_NO_DAMAGE;
		return true;
	}
	if (!strncmp(code, "\xAD\xA7\xB7\xB8\xC2\xB2\xBA\xC1\xBF", 9)) {	// happyhour
		Unknown006C38D4 = !Unknown006C38D4;
		Cheats ^= CHEAT_8;
		return true;
	}
	if (!strncmp(code, "\xB1\xAB\xA8\xBC\xB1\xAF\xBD\xAD\xBB\xB2\xBB\xB1\xB4\xB7", 14)) {	// leatherandlace
		Cheats ^= CHEAT_ALL_IN_RACE;
		InfiniteNitro = !InfiniteNitro;
		CarWeapons = !CarWeapons;
		NoDamage = !NoDamage;
		return true;
	}
	if (!strncmp(code, "\xB4\xB6\xAC\xBA\xAA\xBE\xB4\xBB\xBB\xB2\xBE\xBF\xBE", 13)) {	// operationdoom
		CarWeapons = !CarWeapons;
		Cheats ^= CHEAT_WEAPONS;
		return true;
	}
	if (!strncmp(code, "\xBA\xB6\xBC\xB8\xAD\xB9\xC2\xBA\xB1\xBD\xC6\xBE", 13)) {	// upupdowndown
		mcConfig::OpenAll(!mcConfig::IsAllOpen());
		Cheats ^= CHEAT_ALL_OPEN;
		return true;
	}
	if (!strncmp(code, "\xB9\xAE\xAC\xB8\xAA\xBC\xBD\xBB\xC1", 9)) {	// theparrot
		AllRacesOpen = true;
		Cheats ^= CHEAT_RACES_OPEN;
		return true;
	}
	if (!strncmp(code, "\xAC\xB8\xB0\xBB\xC0\xB9\xB7\xB0", 8)) {	// griswold
		AllCitiesOpen = true;
		Cheats ^= CHEAT_CITIES_OPEN;
		return true;
	}
	if (!strncmp(code, "\xB6\xBB\xB0\xAB\xB4\x90\xB4\xC4", 8)) {	// quickFix
		AllCustomizationOpen = true;
		Cheats ^= CHEAT_CUSTOMIZATION_OPEN;
		return true;
	}
	if (!strncmp(code, "\xB4\xA9\xBB\xA9\xB7\xAF", 6)) {	// octane
		AllAbilitiesOpen = true;
		Cheats ^= CHEAT_ABILITIES_OPEN;
		return true;
	}
	if (!strncmp(code, "\xBE\xAB\xB9\xAA\xAA\xB7\xAC\xC0\xB2", 9)) {	// yerbamate
		InfiniteNitro = !InfiniteNitro;
		Cheats ^= CHEAT_INFINITE_NITRO;
		return true;
	}
	if (!strncmp(code, "\xB7\xAF\xB4\xAA\xBE\xB5", 6)) {	// rimbuk
		Cheats ^= CHEAT_ALL_IN_RACE | CHEAT_ALL_OPEN;
		mcConfig::OpenAll(!mcConfig::IsAllOpen());
		InfiniteNitro = !InfiniteNitro;
		CarWeapons = !CarWeapons;
		NoDamage = !NoDamage;
		return true;
	}
	// Up to 3.5 times as fast. 0 is the normal speed. The bit is turned over each time, whatever the speed was before.
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x83", 15)) {	// howfastcanitbe0
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.1f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x84", 15)) {	// howfastcanitbe1
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.2f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x85", 15)) {	// howfastcanitbe2
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.3f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x86", 15)) {	// howfastcanitbe3
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.4f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x87", 15)) {	// howfastcanitbe4
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.5f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x88", 15)) {	// howfastcanitbe5
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.0f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x89", 15)) {	// howfastcanitbe6
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.6f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x8A", 15)) {	// howfastcanitbe7
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.7f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x8B", 15)) {	// howfastcanitbe8
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 0.8f * 3.5f;
		return true;
	}
	if (!strncmp(code, "\xAD\xB5\xBE\xAE\xAA\xBD\xBF\xAF\xAE\xBC\xB8\xC4\xB3\xB7\x8C", 15)) {	// howfastcanitbe9
		Cheats ^= CHEAT_GAME_SPEED;
		GameSpeed = 1.0f * 3.5f;
		return true;
	}
	return false;
}

// 0x00442D60
void mcFeCheatCodes::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	if (event == uiInputAccept)
		event = mcUiKeyboardAccepted;
	if (event == mcUiKeyboardAccepted) {
		if (EnterCode(Items->Keyboard->GetText())) {
			HUB->UpdateLocks();
			Items->Keyboard->SetText("");
			Sound->SetSound("ui:cheat_code_entered");
			Sound->Play();
		} else {
			Sound->SetSound("ui:cheat_code_wrong");
			Sound->Play();
		}
	} else if (event == uiInputCancel) {
		if (AcceptsInput())
			HUB->Back();
	}
}
