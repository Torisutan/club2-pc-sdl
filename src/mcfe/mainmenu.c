// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/mainmenu.h"
#include "mcfe/carstats.h"
#include "mcfe/cheatcodes.h"
#include "mcfe/controller.h"
#include "mcfe/heading.h"
#include "mcfe/helppopup.h"
#include "mcfe/internet.h"
#include "mcfe/keyboard.h"
#include "mcfe/memcard.h"
#include "mcfe/menus.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "mcfe/raceoptions.h"
#include "mcfe/vehicle3d.h"
#include "mcui/navigator.h"
#include "core/output.h"
#include "data/args.h"
#include "data/unicode.h"
#include "gfx/pipeline.h"
#include "input/joystick.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcaudio/sirensound.h"
#include "mcfe/hostselectscreen.h"
#include "mcgame/const.h"
#include "mcgame/control.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "mcgame/progressmanager.h"
#include "mcraceed/raceeditor.h"
#include "net/netio.h"
#include "snd_control/control.h"
#include "snd_control/control3d.h"
#include "text/stringtable.h"
#include "ui/base.h"

#include <malloc.h>
#include <stdio.h>
#include <wchar.h>


// #line gives an allocation its original line number, which the exe holds.

// The values of the first list that mcFEHub has no name for. The names are ours.
enum { SELECTION_OPTIONS = mcFEHub::SELECTION_RACE_EDITOR + 1, SELECTION_QUIT };

// The options, by their pictures. The names are ours.
enum { OPTIONS_CONTROLS, OPTIONS_GAME, OPTIONS_AUDIO, OPTIONS_VIDEO, OPTIONS_CREDITS, OPTIONS_CHEATS, OPTIONS_LANGUAGE };

// What the player can do in a local network. The names are ours.
enum { LAN_HOST, LAN_JOIN };

// The sets of pictures, by the numbers of the big icons. The names are ours.
enum {
	PicturesMainSelection = 0,
	PicturesCar = 2,
	PicturesCity = 3,
	PicturesPlayers = 4,
	PicturesBattleMode = 6,
	PicturesHookmen = 7,
	PicturesRace = 8,
	PicturesEditorRace = 9,
	PicturesBattleMap = 10,
	PicturesRaceOptions = 11,
	PicturesNetworkType = 12,
	PicturesLANRole = 13,
	PicturesInternetRole = 14,
	PicturesSearchFilter = 22,
	PicturesInputDevice = 26,
	PicturesOptions = 45,
	PicturesResolution = 46,
	PicturesEnvironmentMapping = 47,
	PicturesReflections = 48,
	PicturesShadows = 49,
	PicturesFullScreenEffects = 50,
	PicturesSubtitles = 51,
	PicturesMusicVolume = 52,
	PicturesSfxVolume = 53,
	PicturesPlayerVehicleVolume = 54,
	PicturesVoiceVolume = 55,
	PicturesAudioDriver = 56,
	PicturesVibration = 57,
	PicturesCinematicCamera = 59,
	PicturesMirror = 60,
	PicturesMapRotation = 61,
	PicturesCamera = 62,
	PicturesIconTransparency = 63,
	PicturesSpeedometer = 64
};

enum { NumLogos = 16 };

// What the menu is waiting for. The names are ours.
enum {
	StateNormal,
	StateHostName,                       // the player types the name of a network game
	StateSaveAndBack,                    // these wait until the options are saved
	StateSaveAndCredits,
	StateSaveAndLanguage,
	StateSaveAndControllerConfig,
	StateSaveAndCheats,
	StateMissingDevice,
	StateControllerConfig                // the picture of the controller is on the screen
};

// The picture of the part of the city where a battle takes place. Our names.
struct mcFeBattleMap {
	const char *Race;
	const char *Picture;
};

// 0x00662510
static mcFeBattleMap BattleMaps[] = {
	{ "lamarc_Battle_modes_la_bt_full", "ui_img_bm_la_fullmap" },
	{ "lamarc_Battle_modes_la_ctf_full", "ui_img_bm_la_fullmap" },
	{ "lamarc_Battle_modes_la_bt_ghetto", "ui_img_bm_la_ghetto" },
	{ "lamarc_Battle_modes_la_ctf_ghetto", "ui_img_bm_la_ghetto" },
	{ "lamarc_Battle_modes_la_bt_hollywood", "ui_img_bm_la_hollywood" },
	{ "lamarc_Battle_modes_la_ctf_hollywood", "ui_img_bm_la_hollywood" },
	{ "lamarc_Battle_modes_la_bt_industrial", "ui_img_bm_la_industrial" },
	{ "lamarc_Battle_modes_la_ctf_industrial", "ui_img_bm_la_industrial" },
	{ "pariswingbeta_Battle_modes_BT_Paris", "ui_img_bm_paris_fullmap" },
	{ "pariswingbeta_Battle_modes_CTF_Paris", "ui_img_bm_paris_fullmap" },
	{ "pariswingbeta_Battle_modes_BT_LeftBank", "ui_img_bm_paris_lftbank" },
	{ "pariswingbeta_Battle_modes_CTF_LeftBank", "ui_img_bm_paris_lftbank" },
	{ "pariswingbeta_Battle_modes_BT_Montmarte", "ui_img_bm_paris_montmarte" },
	{ "pariswingbeta_Battle_modes_CTF_Montmarte", "ui_img_bm_paris_montmarte" },
	{ "pariswingbeta_Battle_modes_BT_Rightbank", "ui_img_bm_paris_rtbank" },
	{ "pariswingbeta_Battle_modes_CTF_Rightbank", "ui_img_bm_paris_rtbank" },
	{ "tokyowing_Battle_modes_bt_full", "ui_img_bm_tokyo_full" },
	{ "tokyowing_Battle_modes_ctf_full", "ui_img_bm_tokyo_full" },
	{ "tokyowing_Battle_modes_bt_imperialpalace", "ui_img_bm_tokyo_Imperial" },
	{ "tokyowing_Battle_modes_ctf_imperialpalace", "ui_img_bm_tokyo_Imperial" },
	{ "tokyowing_Battle_modes_bt_shibuya", "ui_img_bm_tokyo_Shibuya" },
	{ "tokyowing_Battle_modes_ctf_shibuya", "ui_img_bm_tokyo_Shibuya" },
	{ "tokyowing_Battle_modes_bt_wharf", "ui_img_bm_tokyo_warf" },
	{ "tokyowing_Battle_modes_ctf_wharf", "ui_img_bm_tokyo_warf" }
};
enum { NumBattleMaps = sizeof(BattleMaps) / sizeof(BattleMaps[0]) };

// 0x00426FB0
bool mcFeMainMenu::Unknown44()
{
	return AcceptsInput() && State != StateHostName;
}

// 0x00426FE0
static void SetResolution(int mode)
{
	int width, height, depth;
	Displayf("Mark: switch my resolution to mode %d", mode);
	gfxSetMode(mode);
	gfxGetModeSize(0, mode, width, height, depth);
	PCOptions.SetScreenDepth(depth);
	PCOptions.SetScreenWidth(width);
	PCOptions.SetScreenHeight(height);
	HUB->UpdateWindow();
}

// 0x00427050
void mcFeMainMenu::ClearPaints()
{
	for (int i = 0; i < MaxCars; i++) {
		Paints[i] = 0;
		Player2Paints[i] = 0;
	}
}

// 0x00427070
int mcFeMainMenu::FindBattleMap(const char *race)
{
	for (int i = 0; i < NumBattleMaps; i++)
		if (!strcmp(BattleMaps[i].Race, race))
			return i;
	return -1;
}

// 0x00427140
void mcFeMainMenu::Draw()
{
	if (!IsActive()) {
		mcUiGroup::Draw();
		return;
	}
	mcFeMainMenuWidgets *items = Items;
	if (items->Vehicles && items->Vehicles->IsCurrentLoaded()) {
		datRef<Group> group = items->FlowControl->CurrentGroup;
		int car = group->GetSelectedItem().Option->Picture;
		if (group == items->Cars || group == items->Player1Cars || group == items->CareerCars)
			Paints[car] = items->Vehicles->SetColor(Paints[car]);
		else if (group == items->Player2Cars)
			Player2Paints[car] = items->Vehicles->SetColor(Player2Paints[car]);
	}
	mcUiGroup::Draw();
	mcFeInternet::Draw();
}

// 0x004271F0
void mcFeMainMenu::Hide()
{
	Items->Menu->Hide();
	Items->IconMenu->Hide();
	Items->BigIcons->Hide();
	Items->CarStats->Hide();
	if (Items->Vehicles)
		Items->Vehicles->Hide();
	Items->ControllerConfig->Hide();
	Visible = false;
}

// 0x00427250
bool mcFeMainMenu::IsMoving()
{
	return Items->Menu->IsSliding() || Items->IconMenu->IsSliding() || Items->BigIcons->Unknown36() || Items->ControllerConfig->IsMoving();
}

// The same code as in other screens.

// 0x004272A0
bool mcFeMainMenu::AcceptsInput()
{
	return Items->Navigator->IsIdle(false);
}

// 0x004272C0
bool mcFeMainMenu::IsSelectionEnabled()
{
	mcUiFlowControl::Path *path = Items->FlowControl->CurrentPath;
	if (path->Groups[path->Depth]->GetItem(path->Selected[path->Depth]).Option->Disabled)
		return false;
	return true;
}

// 0x004272F0
void mcFeMainMenu::TransmissionSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	SelectedTransmissionMode = Items->Transmission->GetItem(selected).Option->Picture;
}

// 0x00427320
void mcFeMainMenu::DeviceSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	Items->InputDevice->GetItem(lastSelected);
	int device = Items->InputDevice->GetItem(selected).Option->Picture;
	int type = InputDevices[device].Type;
	int index = InputDevices[device].Index;
	PCOptions.SetInputDevice(type, index);
	SelectDevice(type, index);
}

// 0x00427380
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::GetCarGroup(const datRef<Group> &group, int selected)
{
	uiRef<uiVariable> selection = FindVariable(mcFeNames::MainSelectionVar);
	if (selection->GetInteger() == mcFEHub::SELECTION_NETWORK)
		return Items->Cars;
	uiRef<uiVariable> players = FindVariable(mcFeNames::NumberOfPlayersVar);
	if (players->GetInteger() == 1)
		return Items->Cars;
	return Items->Player1Cars;
}

// 0x00427460
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::GetGroupAfterRace(const datRef<Group> &group, int selected)
{
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	int city = Items->City->Variable->GetInteger();
	uiRef<uiVariable> variable = FindVariable(mcFeNames::ArcadeRaceTypeVar);
	int type = variable->GetInteger();
	if (type != mcFEHub::ARCADE_ROAM && type != mcFEHub::ARCADE_EDITOR_RACE) {
		int race = FindVariable(mcFeNames::RaceVar)->GetInteger();
		bool disabled = !progress->IsRaceCustomizable(city, race);
		Items->RaceOptions->FindOption(1)->Disabled = disabled;
	} else
		Items->RaceOptions->FindOption(1)->Disabled = false;
	return Items->RaceOptions;
}

// 0x00427560
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::GetGroupAfterProfile(const datRef<Group> &group, int selected)
{
	mcFeMainMenuWidgets *items = Items;
	int option = items->Options->GetSelectedItem().Option->Picture;
	int profile = items->Profile->Selected;
	if (option == OPTIONS_CONTROLS)
		return 0;
	return items->Mirror[profile];
}

// 0x004275B0
void mcFeMainMenu::MainSelectionSelecting(const datRef<Group> &group, int selected, int lastSelected)
{
	mcFeMainMenuWidgets *items = Items;
	items->CareerCars->SetSelectedItemAccordingToVariable();
	items->Cars->SetSelectedItemAccordingToVariable();
	items->Player1Cars->SetSelectedItemAccordingToVariable();
}

// 0x004275D0
void mcFeMainMenu::CitySelecting(const datRef<Group> &group, int selected, int lastSelected)
{
	mcFeMainMenuWidgets *items = Items;
	for (int city = 0; city < mcFeMainMenuWidgets::NumEditorCities; city++) {
		items->RaceTypes[city]->SetSelectedItemAccordingToVariable();
		items->BattleModes[city]->SetSelectedItemAccordingToVariable();
	}
}

// 0x00427600
void mcFeMainMenu::GraphicsOptionSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	mcFeMainMenuWidgets *items = Items;
	if (group == items->EnvironmentMapping)
		PCOptions.SetEnvironmentMapping(selected);
	else if (group == items->Reflections)
		PCOptions.SetReflections(selected);
	else if (group == items->Shadows)
		PCOptions.SetShadows(selected);
	else if (group == items->FullScreenEffects)
		PCOptions.SetFullScreenEffects(selected);
}

// 0x00427680
void mcFeMainMenu::GameplayOptionSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	mcFeMainMenuWidgets *items = Items;
	Options.SetSubtitles(items->Subtitles->GetSelectedItem().Option->Value == 1);
	Options.SetVibration(0, items->Vibration[0]->GetSelectedItem().Option->Value);
	Options.SetCinematicCamera(0, items->CinematicCamera[0]->GetSelectedItem().Option->Value);
	Options.SetMirror(0, items->Mirror[0]->GetSelectedItem().Option->Value);
	Options.SetCamera(0, items->Camera[0]->GetSelectedItem().Option->Value);
	Options.SetMapRotation(0, items->MapRotation[0]->GetSelectedItem().Option->Value);
	Options.SetIconTransparency(0, items->IconTransparency[0]->GetSelectedItem().Option->Value);
	Options.SetSpeedometer(0, items->Speedometer[0]->GetSelectedItem().Option->Value);
}

// 0x00427780
void mcFeMainMenu::AudioDriverSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	int driver = group->GetSelectedItem().Option->Value;
	PCOptions.SetAudioDriver(AUDIOMGR->GetDeviceName(0, driver));
	StartsSiren = true;
	SirenTime = 0.0f;
}

// 0x004277C0
void mcFeMainMenu::VoiceVolumeSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	Options.SetVolume(mcVolumeGroup::Speech, (float)group->GetSelectedItem().Option->Value / mcFeNames::VolumeSteps);
	AUDIOMGR->Update();
	VoiceSound->Stop();
	VoiceSound->Play();
}

// 0x00427810
void mcFeMainMenu::SfxVolumeSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	Options.SetVolume(mcVolumeGroup::Effects, (float)group->GetSelectedItem().Option->Value / mcFeNames::VolumeSteps);
	AUDIOMGR->Update();
	SfxSound->Stop();
	SfxSound->Play();
}

// 0x00427860
void mcFeMainMenu::PlayerVehicleVolumeSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	Options.SetVolume(mcVolumeGroup::Engine, (float)group->GetSelectedItem().Option->Value / mcFeNames::VolumeSteps);
	AUDIOMGR->Update();
	PlayerVehicleSound->Stop();
	PlayerVehicleSound->Play();
}

// 0x004278B0
void mcFeMainMenu::MusicVolumeSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	Options.SetVolume(mcVolumeGroup::Music, (float)group->GetSelectedItem().Option->Value / mcFeNames::VolumeSteps);
}

// 0x004278E0
void mcFeMainMenu::ResolutionEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other)
{
	if (!entered)
		SetResolution(Items->Resolution->GetSelectedValue());
}

// 0x00427910
void mcFeMainMenu::VolumeEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other)
{
	if (entered)
		Items->Menu->SetPlaysChangeSounds(false);
	else
		Items->Menu->SetPlaysChangeSounds(true);
}

// 0x00427970
mcFeMainMenu::mcFeMainMenu(const char *name, int priority) : mcUiGroup(name, 0, 0)
{
	RefCount++;
	PlayerVehicleSound = 0;
	SfxSound = 0;
	VoiceSound = 0;
	ColorSound = 0;
	Siren = 0;
	StartsSiren = false;
	State = StateNormal;
	Visible = false;
	for (int i = 0; i < mcFeMainMenuWidgets::NumCities; i++)
		RoamRaces[i] = -1;
	ClearPaints();
	static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Paint, "uiVariable"))->AddReceiver(this, uiVariableIntegerSet,
		&uiWidget::ReceiveEvent);
	static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::VehicleColorPlayer2Var, "uiVariable"))->AddReceiver(this,
		uiVariableIntegerSet, &uiWidget::ReceiveEvent);
	AddToMaster(priority);
	RefCount--;
}

// 0x00427B10
void mcFeMainMenu::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
	delete PlayerVehicleSound;
	PlayerVehicleSound = 0;
	delete SfxSound;
	SfxSound = 0;
	delete VoiceSound;
	VoiceSound = 0;
	delete Siren;
	Siren = 0;
	delete ColorSound;
	ColorSound = 0;
}

// 0x00427B80
void mcFeMainMenu::UpdateColors(bool atOnce)
{
	int selection = FindVariable(mcFeNames::MainSelectionVar)->GetInteger();
	int set = mcFeColors::Career;
	switch (selection) {
	case mcFEHub::SELECTION_CAREER:
		set = PROGRESSMGR->GetTimesFinished() ? mcFeColors::CareerHard : mcFeColors::Career;
		break;
	case mcFEHub::SELECTION_ARCADE:
		set = mcFeColors::Arcade;
		break;
	case mcFEHub::SELECTION_NETWORK:
		set = mcFeColors::Network;
		break;
	case mcFEHub::SELECTION_RACE_EDITOR:
		set = mcFeColors::RaceEditor;
		break;
	case SELECTION_OPTIONS:
	case SELECTION_QUIT:
		set = mcFeColors::Options;
		break;
	default:
		Errorf("mcFeMainMenu::Update: Unsupported main menu selection: %d, using bogus color transition data", selection);
		break;
	}
	HUB->GetColors()->SetColors(set, atOnce);
}

// 0x00427C50
void mcFeMainMenu::UpdateDescriptionTexts()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenMainMenu && !HUB->IsChanging()) {
		mcFeMainMenuWidgets *items = Items;
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *accept = "";
		const char *cancel = "BT_back_to_previous_screen";
		const char *help = "";
		const char *cheat1 = "";
		const char *cheat2 = "";
		const char *color = "";
		if (State == StateNormal || State == StateControllerConfig) {
			bool disabled = items->FlowControl->CurrentGroup->GetSelectedItem().Option->Disabled;
			if (disabled == true)
				return;
			switch (LastSelection) {
			case mcFEHub::SELECTION_CAREER:
				accept = "BT_ok_to_start_the_game";
				if (PROGRESSMGR->GetTimesFinished() >= 1) {
					cheat1 = "BT_Career_Cheat_1";
					cheat2 = "BT_Career_Cheat_2";
				}
				break;
			case mcFEHub::SELECTION_ARCADE:
				if (items->RaceOptions->Variable->GetInteger() == 1)
					accept = "BT_ok_for_race_options";
				else
					accept = "BT_ok_to_start_the_game";
				break;
			case mcFEHub::SELECTION_NETWORK:
				switch (items->NetworkType->Variable->GetInteger()) {
				case mcFEHub::NETWORK_LAN:
					if (NETMGR->GetNetworkAvailable()) {
						switch (items->LANRole->Variable->GetInteger()) {
						case LAN_HOST:
							if (items->RaceOptions->Variable->GetInteger() == 1)
								accept = "BT_ok_for_race_options";
							else
								accept = "BT_ok_to_host_game";
							break;
						case LAN_JOIN:
							accept = "BT_ok_to_join_game";
							break;
						default:
							Errorf("bad eNetworkTypeLAN state");
							break;
						}
					}
					break;
				case mcFEHub::NETWORK_INTERNET:
					if (NETMGR->GetNetworkAvailable()) {
						switch (items->InternetRole->Variable->GetInteger()) {
						case INTERNET_LOGIN:
							accept = "BT_ok_to_login";
							break;
						case INTERNET_LOGOUT:
							accept = "BT_ok_to_logout";
							break;
						case INTERNET_HOST:
							if (items->RaceOptions->Variable->GetInteger() == 1)
								accept = "BT_ok_for_race_options";
							else
								accept = "BT_ok_to_host_game";
							break;
						case INTERNET_JOIN:
							if (items->SearchFilter->Variable->GetInteger() == 1)
								accept = "BT_ok_for_filter_setup";
							else
								accept = "BT_ok_for_host_select_screen";
							break;
						case INTERNET_QUICK_MATCH:
							accept = "BT_ok_for_quick_match_screen";
							break;
						case INTERNET_JOIN_BY_NAME:
							accept = "BT_ok_for_game_name_input";
							break;
						default:
							Errorf("bad eNetworkTypeInternet state");
							break;
						}
					}
					break;
				}
				break;
			case mcFEHub::SELECTION_RACE_EDITOR:
				accept = "BT_ok_for_race_editor";
				break;
			case SELECTION_OPTIONS:
				switch (items->Options->GetSelectedItem().Option->Picture) {
				case OPTIONS_GAME:
				case OPTIONS_VIDEO: {
					int mode = gfxGetMode();
					if (items->Resolution->GetSelectedValue() != mode)
						accept = "BT_ok_for_resolution_change";
					else
						accept = "";
					break;
				}
				case OPTIONS_AUDIO:
					accept = "";
					break;
				case OPTIONS_CONTROLS:
					accept = "BT_ok_for_controller_config";
					break;
				case OPTIONS_CREDITS:
					accept = "BT_ok_for_credits";
					break;
				case OPTIONS_CHEATS:
					accept = "BT_ok_for_cheat_input";
					break;
				case OPTIONS_LANGUAGE:
					accept = "BT_ok_for_language_select";
					break;
				}
				break;
			case SELECTION_QUIT:
				accept = "";
				break;
			default:
				Errorf("mcFeMainMenu::UpdateDescriptionTexts: Unsupported main menu selection: %d", LastSelection);
				break;
			}
			if (items->Vehicles && items->Vehicles->Unknown43() && items->Vehicles->IsCurrentLoaded() && items->Vehicles->GetColorCount() > 1)
				color = "BT_change_color_button_explanation";
			else
				color = "";
			if (items->FlowControl->CurrentGroup->GetHelpText())
				help = "BT_help_button_for_help";
		} else if (State == StateHostName) {
			accept = "BT_ok_to_press_key";
			cancel = "BT_back_cancel_keyboard_input";
		}
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, accept, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button2, color, true, this, uiInputExtra1, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button3, help, true, this, uiInputExtra2, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button7, cheat1, true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::Button8, cheat2, true, 0, 0, &uiWidget::ReceiveEvent);
	}
}

// 0x004280D0
void mcFeMainMenu::UpdateRaceLocks()
{
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	mcFeMainMenuWidgets *items = Items;
	bool network = items->MainSelection->GetSelectedItem().Option->Picture == mcFEHub::SELECTION_NETWORK;
	int players;
	if (network)
		players = FindVariable(mcFeNames::NetworkNumberOfPlayersVar)->GetInteger();
	else
		players = FindVariable(mcFeNames::NumberOfPlayersVar)->GetInteger();
	for (int city = 0; city < mcFeMainMenuWidgets::NumCities; city++) {
		mcCityData &data = CityData[city];
		bool noRaces = true;
		for (int hookman = 0; hookman < data.NumHookmen; hookman++) {
			bool disabled = true;
			datRef<Group> races;
			races = items->HookmanRaces[city][hookman];
			int count = races->GetCount();
			for (int i = 0; i < count; i++) {
				datRef<mcUiFlowControl::SelectionOption> option = races->GetItem(i).Option;
				int race = option->Value;
				if (progress->IsRaceOpen(city, race) &&
					!((network || players > 1) && data.RaceInfo[race].Type == mcRaceConfig::TYPE_DESTROY) &&
					!((network || players > 1) && data.RaceInfo[race].Type == mcRaceConfig::TYPE_LOSE_COPS)) {
					disabled = false;
					noRaces = false;
					option->Disabled = false;
				} else
					option->Disabled = true;
			}
			items->Hookmen[city]->GetItem(hookman).Option->Disabled = disabled;
		}
		for (int i = 0; i < items->RaceTypes[city]->GetCount(); i++) {
			if (items->RaceTypes[city]->GetItem(i).Option->Picture == 2) {
				items->RaceTypes[city]->GetItem(i).Option->Disabled = noRaces;
				break;
			}
		}
	}
}

// 0x00428320
void mcFeMainMenu::UpdateNetworkOptions()
{
	mcFeMainMenuWidgets *items = Items;
	bool open = netIO::State == netIO::STATE_OPEN;
	std::list< datRef<mcUiFlowControl::SelectionOption> >::iterator i;
	for (i = items->OnlineOptions.begin(); i != items->OnlineOptions.end(); ++i)
		(*i)->Disabled = !open;
	for (i = items->OfflineOptions.begin(); i != items->OfflineOptions.end(); ++i)
		(*i)->Disabled = open;
	items->FlowControl->Reset();
}

// 0x00428390
void mcFeMainMenu::SelectAfterLogin()
{
	mcFeMainMenuWidgets *items = Items;
	items->InternetRole->SelectValue(INTERNET_JOIN);
	UpdateNetworkOptions();
	items->InternetRole->SkipDisabled();
}

// 0x004283C0
void mcFeMainMenu::SelectAfterLogout()
{
	mcFeMainMenuWidgets *items = Items;
	items->LoginRole->SelectValue(INTERNET_LOGIN);
	UpdateNetworkOptions();
	items->LoginRole->SkipDisabled();
}

// 0x004283F0
void mcFeMainMenu::CreateHookmanGroups(int level, int raceLevel)
{
	USES_UNICODE;
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> raceOption;
	datRef<mcUiFlowControl::SelectionOption> option;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	for (int city = 0; city < mcFeMainMenuWidgets::NumCities; city++) {
		mcCityData &data = CityData[city];
		if (data.NumHookmen) {
#line 3335
			items->Hookmen[city] = NEW Group(level, PicturesHookmen);
			items->Hookmen[city]->SetVariable(mcFeNames::RaceHookmenVar, false);
			for (int hookman = 0; hookman < data.NumHookmen; hookman++) {
				char text[80], help[100], icon[80];
				datRef<Group> races;
				bool disabled = true;
				mcRaceList &list = data.HookmanRaces[hookman];
#line 3344
				races = NEW Group(raceLevel, PicturesRace);
				races->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetGroupAfterRace, this);
				races->SetVariable(mcFeNames::RaceVar, false);
				items->BigIcons->AddPicture(PicturesRace, "ui_img_race", 0, -1);
#line 3350
				option = NEW mcUiFlowControl::SelectionOption(0);
				formatf(text, sizeof(text), "HM_%s", data.HookmanNames[hookman]);
				option->SetTextFromStringtable(text);
				formatf(help, sizeof(help), "%s_Help", text);
				if (STRINGTABLE.Exists(help))
					option->SetHelpTextFromStringtable(help);
				formatf(icon, sizeof(icon), "ui_icon_ch_%s", data.HookmanNames[hookman]);
				option->SetIcon(icon);
				option->SetPicture((city << 16) + hookman);
				option->SetValue(hookman);
				items->Hookmen[city]->AddOption(option, races);
				formatf(icon, sizeof(icon), "ui_img_ch_%s", data.HookmanNames[hookman]);
				items->BigIcons->AddPicture(PicturesHookmen, icon, 0, (city << 16) + hookman);
				if (list.NumRaces > 0) {
					for (int i = 0; i < list.NumRaces; i++) {
						int race = list.Races[i];
						formatf(text, sizeof(text), "CM_%s", data.RaceNames[race]);
						formatf(icon, sizeof(icon), "ui_icon_race%d", i + 1);
						formatf(help, sizeof(help), "%s_Help", text);
#line 3378
						raceOption = NEW mcUiFlowControl::SelectionOption(0);
						raceOption->SetValue(race);
						raceOption->SetTextFromStringtable(text);
						raceOption->SetIcon(icon);
						if (STRINGTABLE.Exists(help))
							raceOption->SetHelpTextFromStringtable(help);
						if (progress->IsRaceOpen(city, race)) {
							raceOption->Disabled = false;
							disabled = false;
						} else
							raceOption->Disabled = true;
						races->AddOption(raceOption, 0);
					}
				} else {
#line 3398
					raceOption = NEW mcUiFlowControl::SelectionOption(0);
					raceOption->SetText(UNICODE_COPY("No races defined for this hookman"), true);
					raceOption->SetIcon("ui_icon_network");
					races->AddOption(raceOption, 0);
				}
				option->Disabled = disabled;
				items->HookmanRaces[city][hookman] = races;
			}
		}
	}
}

// 0x00428960
void mcFeMainMenu::CreateRaceGroups(int level)
{
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	for (int city = 0; city < mcFeMainMenuWidgets::NumCities; city++) {
		mcCityData &data = CityData[city];
		int number = 0;
		for (int i = 0; i < data.Arcade.NumRaces; i++) {
			int race = data.Arcade.Races[i];
			int type = data.RaceInfo[race].Type;
			if (type == mcRaceConfig::TYPE_HOOKMEN || type == mcRaceConfig::TYPE_CRUISE)
				continue;
			if (type == mcRaceConfig::TYPE_ROAM) {
#line 3448
				items->CruiseOptions[city] = NEW mcUiFlowControl::SelectionOption(0);
				items->CruiseOptions[city]->SetValue(mcFEHub::ARCADE_ROAM);
				items->CruiseOptions[city]->SetTextFromStringtable("CM_Arcade_Cruise_Race");
				items->CruiseOptions[city]->SetIcon("ui_icon_cruise");
				items->CruiseOptions[city]->SetPicture(0);
				items->CruiseOptions[city]->SetHelpTextFromStringtable("CM_Arcade_Cruise_Race_Help");
				RoamRaces[city] = race;
			} else {
				char text[80], help[100], icon[80];
				if (!items->Races[city]) {
#line 3461
					items->Races[city] = NEW Group(level, PicturesRace);
					items->Races[city]->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetGroupAfterRace, this);
					items->Races[city]->SetVariable(mcFeNames::RaceVar, false);
					items->Races[city]->Pictures = PicturesRace;
				}
				formatf(text, sizeof(text), "CM_%s", data.RaceNames[race]);
				formatf(icon, sizeof(icon), "ui_icon_race%d", number + 1);
				formatf(help, sizeof(help), "%s_Help", text);
#line 3472
				option = NEW mcUiFlowControl::SelectionOption(0);
				option->SetValue(race);
				option->SetTextFromStringtable(text);
				option->SetIcon(icon);
				if (STRINGTABLE.Exists(help))
					option->SetHelpTextFromStringtable(help);
				items->Races[city]->AddOption(option, 0);
				number++;
			}
		}
	}
}

// 0x00428C40
void mcFeMainMenu::CreateBattleModeGroups(int level, int raceLevel)
{
	mcFeMainMenuWidgets *items = Items;
	for (int city = 0; city < mcFeMainMenuWidgets::NumCities; city++) {
		mcCityData &data = CityData[city];
		int flagRaces = 0;
		int detonateRaces = 0;
		for (int i = 0; i < data.OtherRaces.NumRaces; i++) {
			char text[80], help[100], icon[80];
			datRef<Group> group;
			datRef<mcUiFlowControl::SelectionOption> option;
			int number;
			int race = data.OtherRaces.Races[i];
			switch (data.RaceInfo[race].Type) {
			case mcRaceConfig::TYPE_CTF:
				if (!items->FlagRaces[city]) {
#line 3528
					items->FlagRaces[city] = NEW Group(raceLevel, PicturesBattleMap);
					items->FlagRaces[city]->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetGroupAfterRace, this);
					items->FlagRaces[city]->SetVariable(mcFeNames::RaceVar, false);
				}
				group = items->FlagRaces[city];
				number = flagRaces++;
				break;
			case mcRaceConfig::TYPE_DETONATE:
				if (!items->DetonateRaces[city]) {
#line 3543
					items->DetonateRaces[city] = NEW Group(raceLevel, PicturesBattleMap);
					items->DetonateRaces[city]->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetGroupAfterRace, this);
					items->DetonateRaces[city]->SetVariable(mcFeNames::RaceVar, false);
				}
				group = items->DetonateRaces[city];
				number = detonateRaces++;
				break;
			default:
				Quitf("mcFeMainMenu::CreateBattleModeGroups(): unhandled race type: %d", data.RaceInfo[race].Type);
				number = -1;
				break;
			}
			formatf(text, sizeof(text), "CM_%s", data.RaceNames[race]);
			formatf(icon, sizeof(icon), "ui_icon_race%d", number + 1);
			formatf(help, sizeof(help), "%s_Help", text);
#line 3564
			option = NEW mcUiFlowControl::SelectionOption(0);
			option->SetTextFromStringtable(text);
			option->SetIcon(icon);
			option->SetValue(race);
			option->SetPicture((city << 16) + race);
			if (STRINGTABLE.Exists(help))
				option->SetHelpTextFromStringtable(help);
			int map = FindBattleMap(data.RaceNames[race]);
			if (map >= 0)
				items->BigIcons->AddPicture(PicturesBattleMap, BattleMaps[map].Picture, 0, (city << 16) + race);
			group->AddOption(option, 0);
		}
		if (items->FlagRaces[city] || items->DetonateRaces[city]) {
#line 3589
			items->BattleModes[city] = NEW Group(level, PicturesBattleMode);
			items->BattleModes[city]->SetVariable(mcFeNames::BattleModeVar, false);
			if (items->FlagRaces[city])
				items->BattleModes[city]->AddOption("CM_Battle_Mode_Capture_The_Flag", "ui_icon_captheflag", mcRaceConfig::TYPE_CTF, items->FlagRaces[city], 5, true);
			if (items->DetonateRaces[city])
				items->BattleModes[city]->AddOption("CM_Battle_Mode_Detonation", "ui_icon_detonate", mcRaceConfig::TYPE_DETONATE, items->DetonateRaces[city], 6, true);
		}
	}
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_capturetheflag", 0, 5);
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_detonate", 0, 6);
}

// 0x00429070
void mcFeMainMenu::UpdateEditorRaces()
{
	USES_UNICODE;
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	for (int city = 0; city < mcEditorRaces::NumCities; city++) {
		for (int i = 0; i < mcEditorRaces::RacesPerCity; i++) {
			wchar_t text[80];
			option = items->EditorRaces[city]->GetItem(i).Option;
			const wchar_t *name = UNICODE_COPY(EditorRaces.Races[city * mcEditorRaces::RacesPerCity + i].Name);
			txtStringData *prefix = STRINGTABLE.Get("CM_Race_Prefix");
			swprintf(text, L"%s%s", prefix->Text, name);
			option->SetText(text, true);
		}
	}
}

// 0x004291A0
void mcFeMainMenu::AddVehicle(int car, const char *name, const char *icon, bool disabled)
{
	USES_UNICODE;
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	const char *helpText = 0;
	char help[100];
	wchar_t text[80];
	formatf(help, sizeof(help), "%s_Help", name);
	if (STRINGTABLE.Exists(help))
		helpText = help;
	const wchar_t *vehicle = STRINGTABLE.Get(name)->GetText();
	const wchar_t *prefix = STRINGTABLE.Get("CM_VehiclePrefix")->GetText();
	swprintf(text, L"%s%s", prefix, vehicle);
	option = items->Cars->AddOption(text, icon, -1, 0, -1, 0).Option;
	option->SetValue(car);
	option->Disabled = disabled;
	option->SetPicture(car);
	option->SetHelpTextFromStringtable(helpText);
	if (IsCareerCar(car)) {
		option = items->CareerCars->AddOption(text, icon, -1, 0, -1, 0).Option;
		option->SetValue(car);
		option->Disabled = disabled;
		option->SetPicture(car);
		option->SetHelpTextFromStringtable(helpText);
	}
	{
		const wchar_t *format = UNICODE_COPY("%s%s");
		const wchar_t *vehicle = STRINGTABLE.Get(name)->GetText();
		const wchar_t *prefix = STRINGTABLE.Get("CM_VehiclePrefix_player_1")->GetText();
		swprintf(text, format, prefix, vehicle);
#line 3869
		option = NEW mcUiFlowControl::SelectionOption(0);
		option->SetValue(car);
		option->SetText(text, true);
		option->SetIcon(icon);
		option->Disabled = disabled;
		option->SetPicture(car);
		option->SetHelpTextFromStringtable(helpText);
		items->Player1Cars->AddOption(option, 0);
	}
	{
		const wchar_t *format = UNICODE_COPY("%s%s");
		const wchar_t *vehicle = STRINGTABLE.Get(name)->GetText();
		const wchar_t *prefix = STRINGTABLE.Get("CM_VehiclePrefix_player_2")->GetText();
		swprintf(text, format, prefix, vehicle);
#line 3882
		option = NEW mcUiFlowControl::SelectionOption(0);
		option->SetValue(car);
		option->SetText(text, true);
		option->SetIcon(icon);
		option->Disabled = disabled;
		option->SetPicture(car);
		option->SetHelpTextFromStringtable(helpText);
		items->Player2Cars->AddOption(option, 0);
	}
}

// 0x004294D0
void mcFeMainMenu::StorePaint(int player)
{
	uiRef<uiVariable> paint;
	switch (player) {
	case 0: {
		paint = FindVariable(mcFeNames::Player1Paint);
		int color = paint->GetInteger();
		int car = FindVariable(mcFeNames::Player1Car)->GetInteger();
		Paints[car] = color;
		break;
	}
	case 1: {
		paint = FindVariable(mcFeNames::VehicleColorPlayer2Var);
		int color = paint->GetInteger();
		int car = FindVariable(mcFeNames::VehiclePlayer2Var)->GetInteger();
		Player2Paints[car] = color;
		break;
	}
	}
}

// 0x004295D0
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::GetRaceTypeGroup(const datRef<Group> &group, int selected)
{
	uiRef<uiWidget> city;
	uiBase::Get()->Find(mcFeNames::CityVar, city, "uiVariable");
	return Items->RaceTypes[static_cast<uiVariable *>((uiWidget *)city)->GetInteger()];
}

// 0x00429650
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::CitySelectSuccessorCallback(const datRef<Group> &group, int selected)
{
	uiRef<uiVariable> variable = FindVariable(mcFeNames::MainSelectionVar);
	int selection = variable->GetInteger();
	switch (selection) {
	case mcFEHub::SELECTION_RACE_EDITOR: {
		uiRef<uiVariable> city = FindVariable(mcFeNames::CityVar);
		if (city->GetInteger() < mcFeMainMenuWidgets::NumEditorCities)
			return Items->EditorRaces[city->GetInteger()];
		return 0;
	}
	case mcFEHub::SELECTION_NETWORK:
		return Items->NetworkNumberOfPlayers;
	case mcFEHub::SELECTION_ARCADE:
		return GetRaceTypeGroup(group, selected);
	default:
		Quitf("mcFeMainMenu::CitySelectSuccessorCallback: Unhandled main selection: %d", selection);
		return 0;
	}
}

// 0x00429770
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::RaceEditorRacesSuccessorCallback(const datRef<Group> &group, int selected)
{
	uiRef<uiVariable> variable = FindVariable(mcFeNames::MainSelectionVar);
	int selection = variable->GetInteger();
	switch (selection) {
	case mcFEHub::SELECTION_ARCADE:
	case mcFEHub::SELECTION_NETWORK:
		return GetGroupAfterRace(group, selected);
	case mcFEHub::SELECTION_RACE_EDITOR:
		return 0;
	default:
		Quitf("mcFeMainMenu::RaceEditorRacesSuccessorCallback: Unhandled main selection: %d", selection);
		return 0;
	}
}

// 0x00429820
datRef<mcUiFlowControl::SelectionGroup> mcFeMainMenu::GetGroupAfterNetworkType(const datRef<Group> &group, int selected)
{
	uiRef<uiWidget> type;
	uiBase::Get()->Find(mcFeNames::NetworkTypeVar, type, "uiVariable");
	if (netIO::State == netIO::STATE_OPEN) {
		switch (static_cast<uiVariable *>((uiWidget *)type)->GetInteger()) {
		case mcFEHub::NETWORK_LAN:
			return Items->LANRole;
		case mcFEHub::NETWORK_INTERNET:
			if (mcFeInternet::Initialized)
				return Items->InternetRole;
			else
				return Items->LoginRole;
		default:
			return 0;
		}
	} else {
		switch (static_cast<uiVariable *>((uiWidget *)type)->GetInteger()) {
		case mcFEHub::NETWORK_LAN:
			return 0;
		case mcFEHub::NETWORK_INTERNET:
			return 0;
		default:
			return 0;
		}
	}
}

// 0x00429920
void mcFeMainMenu::NumberOfPlayersSelecting(const datRef<Group> &group, int selected, int lastSelected)
{
	mcFeMainMenuWidgets *items = Items;
	items->Cars->SetSelectedItemAccordingToVariable();
	items->Player1Cars->SetSelectedItemAccordingToVariable();
	UpdateRaceLocks();
	items->FlowControl->SkipDisabledAfter(group);
}

// 0x00429A70
mcFeMainMenu::~mcFeMainMenu()
{
	DeleteWidgets();
}

// 0x00429AA0
void mcFeMainMenu::UpdateLocks()
{
	int i;
	mcFeMainMenuWidgets *items = Items;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	int count = items->City->GetCount();
	for (i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = items->City->GetItem(i).Option;
		int city = option->Value;
		option->Disabled = !progress->IsCityOpen(city, false);
	}
	count = items->Cars->GetCount();
	for (i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = items->Cars->GetItem(i).Option;
		datRef<mcUiFlowControl::SelectionOption> option1 = items->Player1Cars->GetItem(i).Option;
		datRef<mcUiFlowControl::SelectionOption> option2 = items->Player2Cars->GetItem(i).Option;
		int car = option->Value;
		option->Disabled = !progress->IsCarUnlocked(car);
		int car1 = option1->Value;
		option1->Disabled = !progress->IsCarUnlocked(car1);
		int car2 = option2->Value;
		option2->Disabled = !progress->IsCarUnlocked(car2);
	}
	count = items->CareerCars->GetCount();
	for (i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = items->CareerCars->GetItem(i).Option;
		int car = option->Value;
		option->Disabled = !progress->IsCarUnlocked(car);
	}
	UpdateRaceLocks();
	items->FlowControl->Reset();
}

// 0x00429C70
void mcFeMainMenu::SelectFromVariables()
{
	mcFeMainMenuWidgets *items = Items;
	items->MainSelection->SetSelectedItemAccordingToVariable();
	items->City->SetSelectedItemAccordingToVariable();
	items->NumberOfPlayers->SetSelectedItemAccordingToVariable();
	items->CareerCars->SetSelectedItemAccordingToVariable();
	items->Cars->SetSelectedItemAccordingToVariable();
	items->Player1Cars->SetSelectedItemAccordingToVariable();
	items->Player2Cars->SetSelectedItemAccordingToVariable();
	items->Resolution->SelectValue(gfxGetMode());
	items->EnvironmentMapping->Select(PCOptions.GetEnvironmentMapping());
	items->Reflections->Select(PCOptions.GetReflections());
	items->Shadows->Select(PCOptions.GetShadows());
	items->FullScreenEffects->Select(PCOptions.GetFullScreenEffects());
	items->Options->Select(0);
	items->Profile->SelectValue(0);

	int device = PCOptions.GetInputDevice();
	int stick = PCOptions.GetInputDevice2();
	if (stick != -1 && !ioJoystick::GetStick(stick).HasDevice()) {
		device = mcInputDevice::KEYBOARD;
		stick = -1;
		PCOptions.SetInputDevice(device, stick);
	}
	if (SelectedDevice != device || SelectedStick != stick)
		SelectDevice(device, stick);
	items->InputDevice->Select(GetSelectedDevice());
	items->Transmission->Select(SelectedTransmissionMode);
	items->Subtitles->SelectValue(Options.Subtitles ? 1 : 0);
	items->Vibration[0]->SelectValue(Options.Vibration[0]);
	items->CinematicCamera[0]->SelectValue(Options.CinematicCamera[0]);
	items->Mirror[0]->SelectValue(Options.Mirror[0]);
	items->Camera[0]->SelectValue(Options.Camera[0]);
	items->MapRotation[0]->SelectValue(Options.MapRotation[0]);
	items->IconTransparency[0]->SelectValue(Options.IconTransparency[0]);
	items->Speedometer[0]->SelectValue(Options.Speedometer[0]);
	items->MusicVolume->SetSelectedItemAccordingToVariable();
	items->SfxVolume->SetSelectedItemAccordingToVariable();
	items->PlayerVehicleVolume->SetSelectedItemAccordingToVariable();
	items->VoiceVolume->SetSelectedItemAccordingToVariable();
	if (items->AudioDriver)
		items->AudioDriver->SetSelectedItemAccordingToVariable();
	items->NetworkType->SetSelectedItemAccordingToVariable();
	items->LANRole->SetSelectedItemAccordingToVariable();
	items->InternetRole->SetSelectedItemAccordingToVariable();
	items->NetworkNumberOfPlayers->SetSelectedItemAccordingToVariable();
	items->RaceOptions->SetSelectedItemAccordingToVariable();
	UpdateEditorRaces();

	uiBase *base = uiBase::Get();
	uiRef<uiWidget> cityVariable, raceVariable, raceTypeVariable, battleModeVariable;
	base->Find(mcFeNames::CityVar, cityVariable, "uiVariable");
	base->Find(mcFeNames::RaceVar, raceVariable, "uiVariable");
	base->Find(mcFeNames::ArcadeRaceTypeVar, raceTypeVariable, "uiVariable");
	base->Find(mcFeNames::BattleModeVar, battleModeVariable, "uiVariable");
	int hookman;
	int city = static_cast<uiVariable *>((uiWidget *)cityVariable)->GetInteger();
	if (mcConfig::FindHookman(city, static_cast<uiVariable *>((uiWidget *)raceVariable)->GetInteger(), hookman)) {
		items->Hookmen[city]->Select(hookman);
		items->HookmanRaces[city][hookman]->SetSelectedItemAccordingToVariable();
	} else
		items->Races[city]->SetSelectedItemAccordingToVariable();
	items->RaceTypes[city]->SetSelectedItemAccordingToVariable();
	if (static_cast<uiVariable *>((uiWidget *)raceTypeVariable)->GetInteger() == mcFEHub::ARCADE_BATTLE) {
		items->BattleModes[city]->SetSelectedItemAccordingToVariable();
		switch (static_cast<uiVariable *>((uiWidget *)battleModeVariable)->GetInteger()) {
		case mcRaceConfig::TYPE_CTF:
			items->FlagRaces[city]->SetSelectedItemAccordingToVariable();
			break;
		case mcRaceConfig::TYPE_DETONATE:
			items->DetonateRaces[city]->SetSelectedItemAccordingToVariable();
			break;
		}
	}
	for (int i = 0; i < mcFeMainMenuWidgets::NumEditorCities; i++)
		items->EditorRaces[i]->SetSelectedItemAccordingToVariable();
	items->FlowControl->Reset();
}

// 0x0042A060
mcUiFlowControl::SelectionGroup *mcFeMainMenu::CreateCityGroup(int level, int pictures)
{
	datRef<mcUiFlowControl::SelectionOption> option;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
#line 3061
	Group *group = NEW Group(level, pictures);
	group->SetVariable(mcFeNames::CityVar, false);
	group->SetSelectingMethod((Group::SelectMethod)&mcFeMainMenu::CitySelecting, this);
	group->SetNextMethod((Group::NextMethod)&mcFeMainMenu::CitySelectSuccessorCallback, this);
	for (int i = 0; i < mcFeMainMenuWidgets::NumEditorCities; i++) {
		char text[80], help[100], icon[80];
		formatf(text, sizeof(text), "CM_%s", CityNames[i]);
		formatf(icon, sizeof(icon), "ui_icon_%s", CityNames[i]);
		formatf(help, sizeof(help), "%s_Help", text);
#line 3073
		option = NEW mcUiFlowControl::SelectionOption(0);
		option->SetValue(i);
		option->SetTextFromStringtable(text);
		option->SetIcon(icon);
		option->SetPicture(i);
		if (STRINGTABLE.Exists(help))
			option->SetHelpTextFromStringtable(help);
		if (!option->Icon)
			option->SetIcon("ui_icon_network");
		group->AddOption(option, 0);
		option->Disabled = !progress->IsCityOpen(i, false);
		formatf(icon, sizeof(icon), "ui_img_%s", CityNames[i]);
		Items->BigIcons->AddPicture(pictures, icon, 0, i);
	}
	return group;
}

// 0x0042A260
void mcFeMainMenu::CreateRaceEditorGroups(int level)
{
	USES_UNICODE;
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	for (int city = 0; city < mcEditorRaces::NumCities; city++) {
#line 3725
		items->EditorRaces[city] = NEW Group(level, -1);
		items->EditorRaces[city]->SetNextMethod((Group::NextMethod)&mcFeMainMenu::RaceEditorRacesSuccessorCallback, this);
		items->EditorRaces[city]->SetVariable(mcFeNames::RaceEditorRaceVar, false);
		items->EditorRaces[city]->Pictures = PicturesEditorRace;
		items->EditorRaces[city]->SetHelpText("CM_RaceEditorSlotSelection_Grp_Help");
		for (int i = 0; i < mcEditorRaces::RacesPerCity; i++) {
			char icon[80];
			wchar_t text[80];
			formatf(icon, sizeof(icon), "ui_icon_race%d", i + 1);
			const wchar_t *name = UNICODE_COPY(EditorRaces.Races[city * mcEditorRaces::RacesPerCity + i].Name);
			const wchar_t *prefix = STRINGTABLE.Get("CM_Race_Prefix")->Text;
			swprintf(text, L"%s%s", prefix, name);
#line 3737
			option = NEW mcUiFlowControl::SelectionOption(0);
			option->SetIcon(icon);
			option->SetValue(i);
			option->SetText(text, true);
			items->EditorRaces[city]->AddOption(option, 0);
		}
	}
	items->BigIcons->AddPicture(PicturesEditorRace, "ui_img_slotraceeditor", 0, -1);
}

// 0x0042A4A0
void mcFeMainMenu::CreateVehicleGroups(int level)
{
	int i;
	mcFeMainMenuWidgets *items = Items;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
#line 3794
	items->CareerCars = NEW Group(level, PicturesCar, "CM_vehicles_single_player_Help");
	items->Cars = NEW Group(level, PicturesCar, "CM_vehicles_single_player_Help");
	items->Player2Cars = NEW Group(level, PicturesCar, "CM_vehicles_multiplayer_player_2_Help");
	items->Player1Cars = NEW Group(level, PicturesCar, "CM_vehicles_multiplayer_player_1_Help");
	items->Player1Cars->SetNext(items->Player2Cars);
	items->CareerCars->SetVariable(mcFeNames::Player1Car, false);
	items->Cars->SetVariable(mcFeNames::Player1Car, false);
	items->Player1Cars->SetVariable(mcFeNames::Player1Car, false);
	items->Player2Cars->SetVariable(mcFeNames::VehiclePlayer2Var, false);
	for (i = 0; i < MaxCars; i++) {
		char text[80], icon[80];
		const char *name = CarNames[i];
		formatf(text, sizeof(text), "CM_%s", name);
		formatf(icon, sizeof(icon), "ui_icon_%s", name);
		AddVehicle(i, text, icon, !progress->IsCarUnlocked(i));
		items->Vehicles->AddVehicle(PicturesCar, name, 0, i);
		items->CarStats->AddVehicle(name, i);
	}
	for (i = 0; i < NumLogos; i++)
		items->CarStats->AddLogo(LogoNames[i]);
}

// 0x0042A710
void mcFeMainMenu::CreateRaceTypeGroups(int level, int hookmanLevel, int raceLevel)
{
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	CreateHookmanGroups(hookmanLevel, raceLevel);
	CreateRaceGroups(raceLevel);
	CreateBattleModeGroups(hookmanLevel, raceLevel);
	CreateRaceEditorGroups(raceLevel);
	for (int city = 0; city < mcFeMainMenuWidgets::NumCities; city++) {
#line 3649
		items->RaceTypes[city] = NEW Group(level, PicturesBattleMode);
		items->RaceTypes[city]->SetVariable(mcFeNames::ArcadeRaceTypeVar, false);
		items->RaceTypes[city]->FastArrows = true;
		if (items->CruiseOptions[city])
			items->RaceTypes[city]->AddOption(items->CruiseOptions[city], (Group::NextMethod)&mcFeMainMenu::GetGroupAfterRace, this);
		items->RaceTypes[city]->AddOption("CM_Arcade_Original_Races", "ui_icon_arcaderace", mcFEHub::ARCADE_CIRCUIT, items->Races[city], 1, true);
		if (items->BattleModes[city])
			items->RaceTypes[city]->AddOption("CM_Arcade_Battle_Modes", "ui_icon_battle", mcFEHub::ARCADE_BATTLE, items->BattleModes[city], 4, true);
		if (city < mcFeMainMenuWidgets::NumEditorCities)
			option = items->RaceTypes[city]->AddOption("CM_Arcade_Race_Editor_Races", "ui_icon_editorfiles", mcFEHub::ARCADE_EDITOR_RACE, items->EditorRaces[city], 3, true).Option;
		if (items->Hookmen[city]) {
			option = items->RaceTypes[city]->AddOption("CM_Arcade_Career_Races", "ui_icon_careerrace", mcFEHub::ARCADE_HOOKMEN, items->Hookmen[city], 2, true).Option;
			bool disabled = true;
			for (int i = 0; i < items->Hookmen[city]->GetCount(); i++)
				if (!items->Hookmen[city]->GetItem(i).Option->Disabled)
					disabled = false;
			option->Disabled = disabled;
		}
	}
	items->BigIcons->AddPicture(PicturesRace, "ui_img_race", 0, -1);
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_cruise", 0, 0);
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_arcaderaces", 0, 1);
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_teambattles", 0, 4);
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_playerraces", 0, 3);
	items->BigIcons->AddPicture(PicturesBattleMode, "ui_img_careerraces", 0, 2);
}

// 0x0042AA30
void mcFeMainMenu::Update()
{
	if (IsActive()) {
		int selection = FindVariable(mcFeNames::MainSelectionVar)->GetInteger();
		if (selection != LastSelection)
			UpdateColors(true);
		if (State == StateSaveAndBack) {
			if (!HUB->GetMemCard()->IsBusy()) {
				HUB->Back();
				State = StateNormal;
			}
		} else if (State == StateSaveAndCredits || State == StateSaveAndLanguage || State == StateSaveAndControllerConfig || State == StateSaveAndCheats) {
			if (!HUB->GetMemCard()->IsBusy()) {
				int screen = mcFEHub::ScreenNone;
				switch (State) {
				case StateSaveAndCredits:
					screen = mcFEHub::ScreenGameCredits;
					break;
				case StateSaveAndLanguage:
					screen = mcFEHub::ScreenLanguageSelect;
					break;
				case StateSaveAndControllerConfig:
					screen = mcFEHub::ScreenControllerConfig;
					break;
				case StateSaveAndCheats:
					screen = mcFEHub::ScreenCheatCodes;
					break;
				default:
					Quitf("Unsupported state");
					break;
				}
				HUB->Open(screen);
				State = StateNormal;
			}
		}
		LastSelection = selection;
		if (Visible)
			UpdateDescriptionTexts();
		snd3DControl::UpdateListeners();
		if (Siren && (StartsSiren || Siren->IsOn())) {
			SirenTime += datTimeManager::GetSeconds() * PI;
			if (StartsSiren) {
				StartsSiren = false;
				Siren->SetOn(true);
			}
			Vector3 position(0.0f, 0.0f, -5.0f - SirenTime * 10.0f);
			position.RotateY(SirenTime);
			Siren->SetPosition(position);
			if (SirenTime > 30.0f)
				Siren->SetOn(false);
			Siren->Update();
		}
	}
	mcUiGroup::Update();
}

// 0x0042AC50
void mcFeMainMenu::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFeMainMenuWidgets *items = Items;
	mcFEHub *hub = HUB;

	if (State == StateMissingDevice) {
		if (event == mcFeMsgBoxClosed) {
			Input->SetActive(true);
			Input->Reset();
			State = StateNormal;
		}
		return;
	}

	if (!(sender == Input || sender == HUB->GetPerimeter())) {
		if (sender == items->Keyboard) {
			if (event == mcUiKeyboardAccepted) {
				if (items->Keyboard->GetText()[0]) {
					uiRef<uiVariable> hostName = FindVariable(mcFeNames::FilterHostNameVar);
					hostName->SetString(items->Keyboard->GetText());
					items->KeyboardInput->SetActive(false);
					items->Keyboard->Hide(false);
					items->KeyboardHeading->Hide(false);
					Input->Reset();
					Input->SetActive(true);
					State = StateNormal;
					hub->GetColors()->SetMessageMode(false, true);
					hub->GetHostSelect()->SearchByName = true;
					hub->Open(mcFEHub::ScreenHostSelect);
				}
			} else if (event == mcUiKeyboardCancelled) {
				items->KeyboardInput->SetActive(false);
				items->Keyboard->Hide(false);
				items->KeyboardHeading->Hide(false);
				Input->Reset();
				Input->SetActive(true);
				hub->GetColors()->SetMessageMode(false, true);
				State = StateNormal;
			}
		} else if (event == uiVariableIntegerSet) {
			if (sender == uiBase::Get()->Find(mcFeNames::Player1Paint, "uiVariable"))
				StorePaint(0);
			else if (sender == uiBase::Get()->Find(mcFeNames::VehicleColorPlayer2Var, "uiVariable"))
				StorePaint(1);
		} else {
			Call(items->Navigator, &uiWidget::HandleEvent, sender, event, data);
		}
	} else if (event == uiInputAccept) {
		if (AcceptsInput()) {
			if (State == StateHostName && sender == HUB->GetPerimeter()) {
				HandleEvent(items->Keyboard, mcUiKeyboardAccepted, 0);
			} else if (IsSelectionEnabled()) {
				uiRef<uiVariable> city = FindVariable(mcFeNames::CityVar);
				int selection = FindVariable(mcFeNames::MainSelectionVar)->GetInteger();
				if (selection == mcFEHub::SELECTION_CAREER || selection == mcFEHub::SELECTION_ARCADE || selection == mcFEHub::SELECTION_NETWORK ||
					selection == mcFEHub::SELECTION_RACE_EDITOR) {
					int numPlayers = selection == mcFEHub::SELECTION_ARCADE ? FindVariable(mcFeNames::NumberOfPlayersVar)->GetInteger() : 1;
					int pad = hub->FindFreePad(numPlayers);
					if (pad >= 0) {
						char text[100];
						formatf(text, sizeof(text), "MM_ControllerMissing_%d", pad + 1);
						items->MissingDeviceMsgBox->SetText(text, "IO_OK", 1, 0, 0, 0, 0, 0, 0);
						items->MissingDeviceMsgBox->Select(1);
						items->MissingDeviceMsgBox->Show();
						Input->SetActive(false);
						State = StateMissingDevice;
						return;
					}
				}
				if (selection == mcFEHub::SELECTION_CAREER) {
					hub->Open(mcFEHub::ScreenGame);
				} else if (selection == mcFEHub::SELECTION_ARCADE) {
					bool customized = FindVariable(mcFeNames::IsRaceCustomizedVar)->GetInteger() == 1;
					if (customized) {
						hub->GetRaceOptions()->ResetSettings();
						hub->Open(mcFEHub::ScreenRaceOptions);
					} else {
						hub->Open(mcFEHub::ScreenGame);
					}
				} else if (selection == mcFEHub::SELECTION_RACE_EDITOR) {
					if (city->GetInteger() < mcFeMainMenuWidgets::NumEditorCities)
						hub->Open(mcFEHub::ScreenGame);
				} else if (selection == SELECTION_OPTIONS) {
					if (State == StateNormal) {
						int option = items->Options->GetSelectedItem().Option->Picture;
						if (MEMCARD->HasName() && MEMCARD->NeedsSave()) {
							switch (option) {
							case OPTIONS_CREDITS:
								State = StateSaveAndCredits;
								break;
							case OPTIONS_LANGUAGE:
								State = StateSaveAndLanguage;
								break;
							case OPTIONS_CHEATS:
								State = StateSaveAndCheats;
								break;
							case OPTIONS_CONTROLS:
								State = StateSaveAndControllerConfig;
								break;
							case OPTIONS_VIDEO:
								SetResolution(items->Resolution->GetSelectedValue());
								break;
							}
							if (State != StateNormal)
								HUB->GetMemCard()->Save(true);
						} else {
							int screen = mcFEHub::ScreenNone;
							switch (option) {
							case OPTIONS_CREDITS:
								screen = mcFEHub::ScreenGameCredits;
								break;
							case OPTIONS_LANGUAGE:
								screen = mcFEHub::ScreenLanguageSelect;
								break;
							case OPTIONS_CHEATS:
								screen = mcFEHub::ScreenCheatCodes;
								break;
							case OPTIONS_CONTROLS:
								screen = mcFEHub::ScreenControllerConfig;
								break;
							case OPTIONS_VIDEO:
								SetResolution(items->Resolution->GetSelectedValue());
								break;
							}
							if (screen != mcFEHub::ScreenNone) {
								PCOptions.SaveChanges();
								HUB->Open(screen);
							}
						}
					}
				} else if (selection == mcFEHub::SELECTION_NETWORK) {
					uiRef<uiVariable> type = FindVariable(mcFeNames::NetworkTypeVar);
					uiRef<uiVariable> lanRole = FindVariable(mcFeNames::LANRoleVar);
					uiRef<uiVariable> internetRole = FindVariable(mcFeNames::InternetRoleVar);
					bool customized = FindVariable(mcFeNames::IsRaceCustomizedVar)->GetInteger() == 1;
					switch (type->GetInteger()) {
					case mcFEHub::NETWORK_INTERNET:
						switch (internetRole->GetInteger()) {
						case INTERNET_LOGIN:
							hub->Open(mcFEHub::ScreenUserNames);
							break;
						case INTERNET_LOGOUT:
							hub->Open(mcFEHub::ScreenNetworkLogin);
							break;
						case INTERNET_HOST:
							if (type->GetInteger() == mcFEHub::NETWORK_INTERNET) {
								if (mcFeInternet::Initialized) {
									if (customized) {
										hub->GetRaceOptions()->ResetSettings();
										hub->Open(mcFEHub::ScreenRaceOptions);
									} else {
										hub->Open(mcFEHub::ScreenWaitForPlayers);
									}
								} else {
									Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
								}
							}
							break;
						case INTERNET_JOIN:
							if (mcFeInternet::Initialized) {
								uiRef<uiVariable> hostName = FindVariable(mcFeNames::FilterHostNameVar);
								hostName->SetString("");
								hub->GetHostSelect()->SearchByName = false;
								if (items->SearchFilter->GetSelectedItem().Option->Picture == 0)
									hub->Open(mcFEHub::ScreenHostSelect);
								else
									hub->Open(mcFEHub::ScreenNetCustomSettings);
							} else {
								Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
							}
							break;
						case INTERNET_JOIN_BY_NAME:
							if (mcFeInternet::Initialized) {
								State = StateHostName;
								items->KeyboardInput->SetActive(true);
								items->Keyboard->Show(false);
								items->Keyboard->SetText("");
								items->Keyboard->ResetCursor();
								items->KeyboardInput->Reset();
								Input->SetActive(false);
								hub->GetColors()->SetMessageMode(true, true);
								items->KeyboardHeading->Show(false);
							} else {
								Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
							}
							break;
						case INTERNET_QUICK_MATCH:
							if (mcFeInternet::Initialized) {
								if (items->SearchFilter->GetSelectedItem().Option->Picture == 0)
									hub->Open(mcFEHub::ScreenQuickMatch);
								else
									hub->Open(mcFEHub::ScreenNetCustomSettings);
							} else {
								Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
							}
							break;
						default:
							Errorf("bad state - eNetworkTypeInternet");
							break;
						}
						break;
					case mcFEHub::NETWORK_LAN:
						switch (lanRole->GetInteger()) {
						case LAN_HOST:
							if (customized) {
								hub->GetRaceOptions()->ResetSettings();
								hub->Open(mcFEHub::ScreenRaceOptions);
							} else {
								hub->Open(mcFEHub::ScreenWaitForPlayers);
							}
							break;
						case LAN_JOIN:
							hub->Open(mcFEHub::ScreenWaitForPlayers);
							break;
						default:
							Errorf("bad state - eNetworkTypeLAN");
							break;
						}
						break;
					}
				}
			}
		}
	} else if (event == uiInputCancel) {
		if (AcceptsInput()) {
			if (State == StateHostName && sender == HUB->GetPerimeter()) {
				HandleEvent(items->Keyboard, mcUiKeyboardCancelled, 0);
			} else if (State == StateNormal || State == StateControllerConfig) {
				mcMemCard *memCard = MEMCARD;
				PCOptions.SaveChanges();
				if (memCard->HasName() && memCard->NeedsSave()) {
					HUB->GetMemCard()->Save(true);
					State = StateSaveAndBack;
				} else {
					hub->Back();
				}
			}
		}
	} else if (event == uiInputExtra1) {
		if (AcceptsInput() && items->Vehicles && items->Vehicles->IsCurrentLoaded() && items->Vehicles->GetColorCount() > 1) {
			datRef<Group> group = items->FlowControl->CurrentGroup;
			int car = group->GetSelectedItem().Option->Picture;
			if (group == items->Cars || group == items->Player1Cars || group == items->CareerCars) {
				Paints[car] = items->Vehicles->SetColor(Paints[car] + 1);
				FindVariable(mcFeNames::Player1Paint)->SetInteger(Paints[car]);
			} else if (group == items->Player2Cars) {
				Player2Paints[car] = items->Vehicles->SetColor(Player2Paints[car] + 1);
				FindVariable(mcFeNames::VehicleColorPlayer2Var)->SetInteger(Player2Paints[car]);
			}
			ColorSound->Stop();
			ColorSound->Play();
		}
	} else if (event == uiInputExtra2) {
		if (AcceptsInput() && items->FlowControl->CurrentGroup->GetHelpText())
			HUB->GetHelpPopup()->Open(items->FlowControl->CurrentGroup->GetHelpText());
	}
}

// 0x0042B8C0
void mcFeMainMenu::ShowControllerConfig()
{
	mcFeMainMenuWidgets *items = Items;
	uiRef<mcFePerimeter> perimeter = HUB->GetPerimeter();
	perimeter->SetLayout(mcFePerimeter::LayoutControllerConfig, mcFePerimeter::ToControllerConfig, true);
	items->ControllerConfig->SetConfig(0, true);
	items->ControllerConfig->Show();
	State = StateControllerConfig;
}

// 0x0042B920
void mcFeMainMenu::HideControllerConfig()
{
	uiRef<mcFePerimeter> perimeter = HUB->GetPerimeter();
	perimeter->SetLayout(mcFePerimeter::LayoutMainMenu, mcFePerimeter::FromControllerConfig, true);
	Items->ControllerConfig->Hide();
	State = StateNormal;
}

// 0x0042B970
void mcFeMainMenu::OptionEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other)
{
	mcFeMainMenuWidgets *items = Items;
	if (entered == true) {
		if (other == items->MainSelection)
			ShowControllerConfig();
	} else if (entered == false) {
		if (other == items->MainSelection)
			HideControllerConfig();
	}
}

// 0x0042B9B0
void mcFeMainMenu::MainSelectionEntered(const datRef<Group> &group, bool entered, const datRef<Group> &other)
{
	if (entered == true && group->GetSelectedItem().Option->Picture == SELECTION_OPTIONS) {
		if (MEMCARD->HasName() && MEMCARD->NeedsSave())
			HUB->GetMemCard()->Save(true);
		PCOptions.SaveChanges();
	}
}

// 0x0042BA20
void mcFeMainMenu::DisableRaceCheats()
{
	uiRef<mcFeCheatCodes> cheatCodes = HUB->GetCheatCodes();
	if (Cheats & CHEAT_ALL_IN_RACE)
		cheatCodes->SetCheat(CHEAT_ALL_IN_RACE, false);
	else {
		if (Cheats & CHEAT_INFINITE_NITRO)
			cheatCodes->SetCheat(CHEAT_INFINITE_NITRO, false);
		if (Cheats & CHEAT_WEAPONS)
			cheatCodes->SetCheat(CHEAT_WEAPONS, false);
		if (Cheats & CHEAT_NO_DAMAGE)
			cheatCodes->SetCheat(CHEAT_NO_DAMAGE, false);
	}
	if (Cheats & CHEAT_8)
		cheatCodes->SetCheat(CHEAT_8, false);
}

// 0x0042BAB0
bool mcFeMainMenu::EnableCheats()
{
	uiRef<mcFeCheatCodes> cheatCodes = HUB->GetCheatCodes();
	if (Cheats & CHEAT_ALL_IN_RACE)
		cheatCodes->SetCheat(CHEAT_ALL_IN_RACE, true);
	else {
		if (Cheats & CHEAT_INFINITE_NITRO)
			cheatCodes->SetCheat(CHEAT_INFINITE_NITRO, true);
		if (Cheats & CHEAT_WEAPONS)
			cheatCodes->SetCheat(CHEAT_WEAPONS, true);
		if (Cheats & CHEAT_NO_DAMAGE)
			cheatCodes->SetCheat(CHEAT_NO_DAMAGE, true);
	}
	bool changed = false;
	if (Cheats & CHEAT_ALL_OPEN) {
		cheatCodes->SetCheat(CHEAT_ALL_OPEN, true);
		changed = true;
	} else {
		if (Cheats & CHEAT_RACES_OPEN) {
			cheatCodes->SetCheat(CHEAT_RACES_OPEN, true);
			changed = true;
		}
		if (Cheats & CHEAT_CITIES_OPEN) {
			cheatCodes->SetCheat(CHEAT_CITIES_OPEN, true);
			changed = true;
		}
		if (Cheats & CHEAT_VEHICLES_OPEN) {
			cheatCodes->SetCheat(CHEAT_VEHICLES_OPEN, true);
			changed = true;
		}
		if (Cheats & CHEAT_CUSTOMIZATION_OPEN) {
			cheatCodes->SetCheat(CHEAT_CUSTOMIZATION_OPEN, true);
			changed = true;
		}
		if (Cheats & CHEAT_ABILITIES_OPEN) {
			cheatCodes->SetCheat(CHEAT_ABILITIES_OPEN, true);
			changed = true;
		}
	}
	if (Cheats & CHEAT_8)
		cheatCodes->SetCheat(CHEAT_8, true);
	return changed;
}

// 0x0042BC20
bool mcFeMainMenu::DisableCheats()
{
	DisableRaceCheats();
	bool changed = false;
	uiRef<mcFeCheatCodes> cheatCodes = HUB->GetCheatCodes();
	if (Cheats & CHEAT_ALL_OPEN) {
		cheatCodes->SetCheat(CHEAT_ALL_OPEN, false);
		changed = true;
	} else {
		if (Cheats & CHEAT_RACES_OPEN) {
			cheatCodes->SetCheat(CHEAT_RACES_OPEN, false);
			changed = true;
		}
		if (Cheats & CHEAT_CITIES_OPEN) {
			cheatCodes->SetCheat(CHEAT_CITIES_OPEN, false);
			changed = true;
		}
		if (Cheats & CHEAT_VEHICLES_OPEN) {
			cheatCodes->SetCheat(CHEAT_VEHICLES_OPEN, false);
			changed = true;
		}
		if (Cheats & CHEAT_CUSTOMIZATION_OPEN) {
			cheatCodes->SetCheat(CHEAT_CUSTOMIZATION_OPEN, false);
			changed = true;
		}
		if (Cheats & CHEAT_ABILITIES_OPEN) {
			cheatCodes->SetCheat(CHEAT_ABILITIES_OPEN, false);
			changed = true;
		}
	}
	return changed;
}

// 0x0042BCE0
void mcFeMainMenu::MainSelectionChanged(int selection)
{
	uiRef<uiWidget> type;
	uiBase::Get()->Find(mcFeNames::NetworkTypeVar, type, "uiVariable");
	if (selection == mcFEHub::SELECTION_CAREER)
		DisableCheats();
	else if (selection == mcFEHub::SELECTION_NETWORK &&
		(!datArgParser::Get("networkcheats") || static_cast<uiVariable *>((uiWidget *)type)->GetInteger() != mcFEHub::NETWORK_LAN))
		DisableRaceCheats();
	else
		EnableCheats();
	UpdateLocks();
}

// 0x0042BF60
void mcFeMainMenu::Show()
{
	int selection = FindVariable(mcFeNames::MainSelectionVar)->GetInteger();
	MainSelectionChanged(selection);
	Items->Menu->Show();
	Items->Menu->SetPlaysChangeSounds(true);
	Items->IconMenu->Show();
	Items->BigIcons->Show();
	Items->CarStats->Show();
	if (Items->Vehicles)
		Items->Vehicles->Show();
	Items->KeyboardHeading->Hide(true);
	Visible = true;
	State = StateNormal;
	UpdateColors(true);
}

// 0x0042C010
void mcFeMainMenu::MainSelectionSelected(const datRef<Group> &group, int selected, int lastSelected)
{
	if (!group->GetItem(selected).Option->Disabled)
		MainSelectionChanged(group->GetItem(selected).Option->Picture);
}

// 0x0042C560
void mcFeMainMenu::CreateGroups(const datRef<mcUiFlowControl> &flowControl)
{
	USES_UNICODE;
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	char driverIcon[32];
	wchar_t resolution[64];
	char volumeText[100], volumeIcon[100];
	char profileText[20], profileIcon[20];

	CreateVehicleGroups(2500);
#line 1595
	items->NumberOfPlayers = NEW Group(300, PicturesPlayers);
	items->NumberOfPlayers->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetRaceTypeGroup, this);
	items->NumberOfPlayers->SetVariable(mcFeNames::NumberOfPlayersVar, false);
	items->NumberOfPlayers->SetSelectingMethod((Group::SelectMethod)&mcFeMainMenu::NumberOfPlayersSelecting, this);
	items->NumberOfPlayers->AddOption("CM_1_Players", "ui_icon_1player", 1, 0, -1, true);

#line 1613
	items->RaceOptions = NEW Group(2000, PicturesRaceOptions);
	items->RaceOptions->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetCarGroup, this);
	items->RaceOptions->SetVariable(mcFeNames::IsRaceCustomizedVar, false);
	items->RaceOptions->AddOption("CM_Race_Settings_Default", "ui_icon_generalsettings", 0, 0, 0, true);
	option = items->RaceOptions->AddOption("CM_Race_Settings_Custom", "ui_icon_customsettings", 1, 0, 1, true).Option;
	items->BigIcons->AddPicture(PicturesRaceOptions, "ui_img_defaultsettings", 0, 0);
	items->BigIcons->AddPicture(PicturesRaceOptions, "ui_img_customraceoptions", 0, 1);

	items->City = CreateCityGroup(200, PicturesCity);
	CreateRaceTypeGroups(400, 500, 1000);

#line 1627
	items->NetworkNumberOfPlayers = NEW Group(300, PicturesPlayers);
	items->NetworkNumberOfPlayers->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetRaceTypeGroup, this);
	items->NetworkNumberOfPlayers->SetVariable(mcFeNames::NetworkNumberOfPlayersVar, false);
	items->NetworkNumberOfPlayers->AddOption("CM_2_Players", "ui_icon_2players", 2, 0, -1, true);
	items->NetworkNumberOfPlayers->AddOption("CM_3_Players", "ui_icon_3players", 3, 0, -1, true);
	items->NetworkNumberOfPlayers->AddOption("CM_4_Players", "ui_icon_4players", 4, 0, -1, true);
	items->NetworkNumberOfPlayers->AddOption("CM_5_Players", "ui_icon_5players", 5, 0, -1, true);
	items->NetworkNumberOfPlayers->AddOption("CM_6_Players", "ui_icon_6players", 6, 0, -1, true);
	items->NetworkNumberOfPlayers->AddOption("CM_7_Players", "ui_icon_7players", 7, 0, -1, true);
	items->NetworkNumberOfPlayers->AddOption("CM_8_Players", "ui_icon_8players", 8, 0, -1, true);
	items->BigIcons->AddPicture(PicturesPlayers, "ui_img_players", 0, -1);

#line 1640
	items->LANRole = NEW Group(150, PicturesLANRole);
	items->LANRole->SetVariable(mcFeNames::LANRoleVar, false);
	items->LANRole->AddOption("CM_LAN_Host_Game", "ui_icon_host", LAN_HOST, items->City, LAN_HOST, true);
	items->LANRole->AddOption("CM_LAN_Join_Game", "ui_icon_join", LAN_JOIN, items->Cars, LAN_JOIN, true);
	items->LANRole->FastArrows = true;
	items->BigIcons->AddPicture(PicturesLANRole, "ui_img_host", 0, LAN_HOST);
	items->BigIcons->AddPicture(PicturesLANRole, "ui_img_join", 0, LAN_JOIN);

#line 1652
	items->SearchFilter = NEW Group(2200, PicturesSearchFilter);
	items->SearchFilter->SetVariable(mcFeNames::IsRaceCustomizedVar, false);
	items->SearchFilter->SetNext(items->Cars);
	items->SearchFilter->AddOption("CM_Race_Filter_Default", "ui_icon_filters_off", 0, 0, 0, true);
	items->SearchFilter->AddOption("CM_Race_Filter_Custom", "ui_icon_filters", 1, 0, 1, true);
	items->BigIcons->AddPicture(PicturesSearchFilter, "ui_img_filters", 0, 1);
	items->BigIcons->AddPicture(PicturesSearchFilter, "ui_img_filters_off", 0, 0);

#line 1678
	items->LoginRole = NEW Group(150, PicturesInternetRole);
	items->LoginRole->SetVariable(mcFeNames::InternetRoleVar, false);
	items->LoginRole->AddOption("CM_Internet_Login", "ui_icon_network_start", INTERNET_LOGIN, 0, INTERNET_LOGIN, true);
	items->BigIcons->AddPicture(PicturesInternetRole, "ui_img_network_internet", 0, INTERNET_LOGIN);

#line 1712
	items->InternetRole = NEW Group(150, PicturesInternetRole);
	items->InternetRole->SetVariable(mcFeNames::InternetRoleVar, false);
	items->InternetRole->AddOption("CM_Internet_Logout", "ui_icon_network_logout", INTERNET_LOGOUT, 0, INTERNET_LOGOUT, true);
	items->InternetRole->AddOption("CM_Internet_Join_Specific_Game", "ui_icon_joinspecific", INTERNET_JOIN_BY_NAME, items->Cars, INTERNET_JOIN_BY_NAME, true);
	items->InternetRole->AddOption("CM_Internet_Join_Game", "ui_icon_join", INTERNET_JOIN, items->SearchFilter, INTERNET_JOIN, true);
	items->InternetRole->AddOption("CM_Internet_Host_Game", "ui_icon_host", INTERNET_HOST, items->City, INTERNET_HOST, true);
	items->InternetRole->FastArrows = true;
	items->BigIcons->AddPicture(PicturesInternetRole, "ui_img_network_logout", 0, INTERNET_LOGOUT);
	items->BigIcons->AddPicture(PicturesInternetRole, "ui_img_host", 0, INTERNET_HOST);
	items->BigIcons->AddPicture(PicturesInternetRole, "ui_img_join", 0, INTERNET_JOIN);
	items->BigIcons->AddPicture(PicturesInternetRole, "ui_img_network_specific", 0, INTERNET_JOIN_BY_NAME);

#line 1761
	items->NetworkType = NEW Group(120, PicturesNetworkType);
	items->NetworkType->SetVariable(mcFeNames::NetworkTypeVar, false);
	items->NetworkType->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetGroupAfterNetworkType, this);
	items->OnlineOptions.push_back(items->NetworkType->AddOption("CM_Network_LAN", "ui_icon_network_lan", mcFEHub::NETWORK_LAN, 0, mcFEHub::NETWORK_LAN, true).Option);
	items->OnlineOptions.push_back(items->NetworkType->AddOption("CM_Network_Internet", "ui_icon_network_internet", mcFEHub::NETWORK_INTERNET, 0, mcFEHub::NETWORK_INTERNET, true).Option);
	items->NetworkType->FastArrows = true;
	items->BigIcons->AddPicture(PicturesNetworkType, "ui_img_network_lan", 0, mcFEHub::NETWORK_LAN);
	items->BigIcons->AddPicture(PicturesNetworkType, "ui_img_network_internet", 0, mcFEHub::NETWORK_INTERNET);
	if (netIO::State == netIO::STATE_OPEN)
		items->NetworkType->SelectValue(mcFEHub::NETWORK_INTERNET);
	else
		Errorf("netIO::IsAvailable() failed!");

	items->AudioDriver.Release();
	int driver = 0;
	const char *driverName = AUDIOMGR->GetDeviceName(0, driver);
	while (driverName) {
		if (driver == 0) {
#line 1851
			items->AudioDriver = NEW Group(300, PicturesAudioDriver);
			items->AudioDriver->SetVariable(mcFeNames::StereoMonoVar, false);
			items->AudioDriver->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::AudioDriverSelected, this);
			items->AudioDriver->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::VolumeEntered, this);
			items->BigIcons->AddPicture(PicturesAudioDriver, "ui_img_audio", 0, -1);
		}
		if (!stricmp(driverName, PCOptions.GetAudioDriver()))
			items->AudioDriver->SelectValue(driver);
		driver++;
		formatf(driverIcon, sizeof(driverIcon), "ui_icon_race%d", driver);
		items->AudioDriver->AddOption(UNICODE_COPY(driverName), driverIcon, driver - 1, 0, -1, 0);
		items->AudioDriver->SetHelpText("MM_miles_options");
		driverName = AUDIOMGR->GetDeviceName(0, driver);
	}

#line 1866
	items->VoiceVolume = NEW Group(300, PicturesVoiceVolume);
	items->VoiceVolume->SetVariable(mcFeNames::VoiceVolumeVar, false);
	if (items->AudioDriver)
		items->VoiceVolume->SetNext(items->AudioDriver);
	items->VoiceVolume->SetHelpText("CM_Voice_Volume_Grp_Help");
	items->VoiceVolume->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::VoiceVolumeSelected, this);
	items->VoiceVolume->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::VolumeEntered, this);
	items->BigIcons->AddPicture(PicturesVoiceVolume, "ui_img_audio", 0, -1);

#line 1875
	items->PlayerVehicleVolume = NEW Group(300, PicturesPlayerVehicleVolume);
	items->PlayerVehicleVolume->SetVariable(mcFeNames::PlayerVehicleVolumeVar, false);
	items->PlayerVehicleVolume->SetNext(items->VoiceVolume);
	items->PlayerVehicleVolume->SetHelpText("CM_Player_Vehicle_Volume_Grp_Help");
	items->PlayerVehicleVolume->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::PlayerVehicleVolumeSelected, this);
	items->PlayerVehicleVolume->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::VolumeEntered, this);
	items->BigIcons->AddPicture(PicturesPlayerVehicleVolume, "ui_img_audio", 0, -1);

#line 1883
	items->SfxVolume = NEW Group(300, PicturesSfxVolume);
	items->SfxVolume->SetVariable(mcFeNames::SfxVolumeVar, false);
	items->SfxVolume->SetNext(items->PlayerVehicleVolume);
	items->SfxVolume->SetHelpText("CM_SFX_Volume_Grp_Help");
	items->SfxVolume->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::SfxVolumeSelected, this);
	items->SfxVolume->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::VolumeEntered, this);
	items->BigIcons->AddPicture(PicturesSfxVolume, "ui_img_audio", 0, -1);

#line 1893
	items->EnvironmentMapping = NEW Group(300, PicturesEnvironmentMapping);
	items->EnvironmentMapping->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GraphicsOptionSelected, this);
	items->EnvironmentMapping->AddOption("CM_fx_envmapping_off", "ui_icon_off", 0, 0, -1, true);
	items->EnvironmentMapping->AddOption("CM_fx_envmapping_on", "ui_icon_on", 1, 0, -1, true);

#line 1898
	items->Reflections = NEW Group(300, PicturesReflections);
	items->Reflections->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GraphicsOptionSelected, this);
	items->Reflections->SetNext(items->EnvironmentMapping);
	items->Reflections->AddOption("CM_fx_reflections_off", "ui_icon_off", 0, 0, -1, true);
	items->Reflections->AddOption("CM_fx_reflections_on", "ui_icon_on", 1, 0, -1, true);

#line 1904
	items->Shadows = NEW Group(300, PicturesShadows);
	items->Shadows->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GraphicsOptionSelected, this);
	items->Shadows->SetNext(items->Reflections);
	items->Shadows->AddOption("CM_fx_shadows_off", "ui_icon_off", 0, 0, -1, true);
	items->Shadows->AddOption("CM_fx_shadows_on", "ui_icon_on", 1, 0, -1, true);

#line 1910
	items->FullScreenEffects = NEW Group(300, PicturesFullScreenEffects);
	items->FullScreenEffects->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GraphicsOptionSelected, this);
	items->FullScreenEffects->SetNext(items->Shadows);
	items->FullScreenEffects->AddOption("CM_fx_fullscreen_off", "ui_icon_off", 0, 0, -1, true);
	items->FullScreenEffects->AddOption("CM_fx_fullscreen_on", "ui_icon_on", 1, 0, -1, true);

#line 1916
	items->Resolution = NEW Group(300, PicturesResolution);
	items->Resolution->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GraphicsOptionSelected, this);
	items->Resolution->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::ResolutionEntered, this);
	items->Resolution->SetNext(items->FullScreenEffects);
	items->Resolution->SetHelpText("CM_Resolution_Grp_Help");
	for (unsigned int mode = 0; mode < gfxGetModeCount(0); mode++) {
		int width, height, depth;
		gfxGetModeSize(0, mode, width, height, depth);
		if (depth != 16) {
			const wchar_t *format = STRINGTABLE.Get("CM_ResolutionSelection")->Text;
			swprintf(resolution, format, width, height, depth);
			items->Resolution->AddOption(resolution, "ui_pc_icon_resolution", mode, 0, -1, 0);
		}
	}
	items->BigIcons->AddPicture(PicturesResolution, "ui_pc_img_resolution", 0, -1);
	items->BigIcons->AddPicture(PicturesFullScreenEffects, "ui_pc_img_fullscreenfx", 0, -1);
	items->BigIcons->AddPicture(PicturesReflections, "ui_pc_img_reflections", 0, -1);
	items->BigIcons->AddPicture(PicturesShadows, "ui_pc_img_noshadows", 0, -1);
	items->BigIcons->AddPicture(PicturesEnvironmentMapping, "ui_pc_img_environmentmaping", 0, -1);

#line 1944
	items->MusicVolume = NEW Group(300, PicturesMusicVolume);
	items->MusicVolume->SetVariable(mcFeNames::MusicVolumeVar, false);
	items->MusicVolume->SetNext(items->SfxVolume);
	items->MusicVolume->SetHelpText("CM_Music_Volume_Grp_Help");
	items->MusicVolume->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::MusicVolumeSelected, this);
	items->MusicVolume->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::VolumeEntered, this);
	items->BigIcons->AddPicture(PicturesMusicVolume, "ui_img_audio", 0, -1);
	for (int volume = 0; volume <= mcFeNames::VolumeSteps; volume++) {
		formatf(volumeText, sizeof(volumeText), "CM_Voice_Volume_%d", volume);
		formatf(volumeIcon, sizeof(volumeIcon), "ui_icon_race%d", volume);
		items->VoiceVolume->AddOption(volumeText, volumeIcon, volume, 0, -1, true);
		formatf(volumeText, sizeof(volumeText), "CM_SFX_Volume_%d", volume);
		items->SfxVolume->AddOption(volumeText, volumeIcon, volume, 0, -1, true);
		formatf(volumeText, sizeof(volumeText), "CM_Player_Vehicle_Volume_%d", volume);
		items->PlayerVehicleVolume->AddOption(volumeText, volumeIcon, volume, 0, -1, true);
		formatf(volumeText, sizeof(volumeText), "CM_Music_Volume_%d", volume);
		items->MusicVolume->AddOption(volumeText, volumeIcon, volume, 0, -1, true);
	}

#line 1968
	items->Profile = NEW Group(300, PicturesPlayers);
	items->Profile->SetNextMethod((Group::NextMethod)&mcFeMainMenu::GetGroupAfterProfile, this);
	for (int profile = 0; profile < mcFeMainMenuWidgets::MaxProfiles; profile++) {
#line 1981
		items->Speedometer[profile] = NEW Group(300, PicturesSpeedometer);
		items->Speedometer[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->Speedometer[profile]->AddOption("CM_Speedometer_mph", "ui_icon_speedometer_m", 0, 0, -1, true);
		items->Speedometer[profile]->AddOption("CM_Speedometer_kph", "ui_icon_speedometer_k", 1, 0, -1, true);

#line 1986
		items->IconTransparency[profile] = NEW Group(300, PicturesIconTransparency);
		items->IconTransparency[profile]->SetNext(items->Speedometer[profile]);
		items->IconTransparency[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->IconTransparency[profile]->AddOption("CM_Icon_Mode_Transparency_On", "ui_icon_on", 0, 0, -1, true);
		items->IconTransparency[profile]->AddOption("CM_Icon_Mode_Transparency_Off", "ui_icon_off", 1, 0, -1, true);

#line 1992
		items->CinematicCamera[profile] = NEW Group(300, PicturesCinematicCamera);
		items->CinematicCamera[profile]->SetNext(items->IconTransparency[profile]);
		items->CinematicCamera[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->CinematicCamera[profile]->AddOption("CM_Cinematic_Camera_On", "ui_icon_on", 1, 0, -1, true);
		items->CinematicCamera[profile]->AddOption("CM_Cinematic_Camera_Off", "ui_icon_off", 0, 0, -1, true);

#line 1998
		items->Camera[profile] = NEW Group(300, PicturesCamera);
		items->Camera[profile]->SetNext(items->CinematicCamera[profile]);
		items->Camera[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->Camera[profile]->AddOption("CM_Default_Camera_POV", "ui_icon_camera_pov", 0, 0, 0, true);
		items->Camera[profile]->AddOption("CM_Default_Camera_1", "ui_icon_camera_1", 1, 0, 1, true);
		items->Camera[profile]->AddOption("CM_Default_Camera_2", "ui_icon_camera_2", 2, 0, 2, true);
		items->Camera[profile]->AddOption("CM_Default_Camera_3", "ui_icon_camera_3", 3, 0, 3, true);
		items->Camera[profile]->AddOption("CM_Default_Camera_4", "ui_icon_camera_4", 4, 0, 4, true);

#line 2007
		items->MapRotation[profile] = NEW Group(300, PicturesMapRotation);
		items->MapRotation[profile]->SetNext(items->Camera[profile]);
		items->MapRotation[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->MapRotation[profile]->AddOption("CM_Mini_Map_Rotation_On", "ui_icon_on", 0, 0, -1, true);
		items->MapRotation[profile]->AddOption("CM_Mini_Map_Rotation_Off", "ui_icon_off", 1, 0, -1, true);

#line 2013
		items->Mirror[profile] = NEW Group(300, PicturesMirror);
		items->Mirror[profile]->SetNext(items->MapRotation[profile]);
		items->Mirror[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->Mirror[profile]->AddOption("CM_Mirror_On", "ui_icon_on", 0, 0, -1, true);
		items->Mirror[profile]->AddOption("CM_Mirror_Off", "ui_icon_off", 1, 0, -1, true);
		items->Mirror[profile]->AddOption("CM_Mirror_Auto", "ui_icon_auto", 2, 0, -1, true);

#line 2020
		items->Vibration[profile] = NEW Group(300, PicturesVibration);
		items->Vibration[profile]->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
		items->Vibration[profile]->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::OptionEntered, this);
		items->Vibration[profile]->AddOption("CM_Controller_Vibration_On", "ui_icon_on", 1, 0, -1, true);
		items->Vibration[profile]->AddOption("CM_Controller_Vibration_Off", "ui_icon_off", 0, 0, -1, true);

		formatf(profileText, sizeof(profileText), "CM_Player_%d", profile + 1);
		formatf(profileIcon, sizeof(profileIcon), "ui_icon_%dplayer%s", profile + 1, profile == 0 ? "" : "s");
		items->Profile->AddOption(profileText, profileIcon, profile, 0, -1, true);
		items->Profile->FastArrows = true;
	}

#line 2054
	items->Transmission = NEW Group(300, PicturesPlayers);
	items->Transmission->AddOption("CM_Transmission_manual", "ui_pc_icon_transmission_manual", 0, 0, 0, true);
	items->Transmission->AddOption("CM_Transmission_auto", "ui_pc_icon_transmission_automatic", 1, 0, 1, true);
	items->Transmission->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::TransmissionSelected, this);
	items->Transmission->SetNext(items->Mirror[0]);
	items->BigIcons->AddPicture(PicturesPlayers, "ui_pc_img_transmission", 0, -1);
	items->BigIcons->AddPicture(PicturesCamera, "ui_img_camera_pov", 0, 0);
	items->BigIcons->AddPicture(PicturesCamera, "ui_img_camera_1", 0, 1);
	items->BigIcons->AddPicture(PicturesCamera, "ui_img_camera_2", 0, 2);
	items->BigIcons->AddPicture(PicturesCamera, "ui_img_camera_3", 0, 3);
	items->BigIcons->AddPicture(PicturesCamera, "ui_img_camera_4", 0, 4);
	items->BigIcons->AddPicture(PicturesMirror, "ui_img_rearview", 0, -1);
	items->BigIcons->AddPicture(PicturesMapRotation, "ui_img_rotate_map", 0, -1);
	items->BigIcons->AddPicture(PicturesIconTransparency, "ui_img_icons_xray", 0, -1);
	items->BigIcons->AddPicture(PicturesCinematicCamera, "ui_img_camera_cinematic", 0, -1);
	items->BigIcons->AddPicture(PicturesSpeedometer, "ui_img_speedometer", 0, -1);
	items->BigIcons->AddPicture(PicturesVibration, "ui_controller_x", 1, -1);

#line 2082
	items->Subtitles = NEW Group(300, PicturesSubtitles);
	items->Subtitles->SetNext(items->Transmission);
	items->Subtitles->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::GameplayOptionSelected, this);
	items->Subtitles->AddOption("CM_Movie_Subtitles_On", "ui_icon_on", 1, 0, -1, true);
	items->Subtitles->AddOption("CM_Movie_Subtitles_Off", "ui_icon_off", 0, 0, -1, true);
	items->BigIcons->AddPicture(PicturesSubtitles, "ui_img_subtitles", 0, -1);

#line 2099
	items->InputDevice = NEW Group(200, PicturesInputDevice);
	FindInputDevices();
	for (int device = 0; device < MaxInputDevices; device++) {
		if (InputDevices[device].Valid) {
			items->InputDevice->AddOption(InputDevices[device].Name, InputDevices[device].Icon, device, 0, device, 0);
			items->BigIcons->AddPicture(PicturesInputDevice, InputDevices[device].Image, 0, device);
		}
	}
	items->InputDevice->SetHelpText("CM_InputDevice_Help");
	items->InputDevice->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::DeviceSelected, this);

#line 2117
	items->Options = NEW Group(200, PicturesOptions);
	items->Options->AddOption("CM_Controller_Setup", "ui_icon_peripherals", -1, items->InputDevice, OPTIONS_CONTROLS, true);
	items->Options->AddOption("CM_Game", "ui_icon_option_game", -1, items->Subtitles, OPTIONS_GAME, true);
	items->Options->AddOption("CM_Audio", "ui_icon_opt_audio", -1, items->MusicVolume, OPTIONS_AUDIO, true);
	items->Options->AddOption("CM_Video", "ui_icon_opt_video", -1, items->Resolution, OPTIONS_VIDEO, true);
	items->Options->AddOption("CM_Credits", "ui_icon_option_credits", -1, 0, OPTIONS_CREDITS, true);
	datArgParser::Get("languageselect");             // the result is not used
	items->Options->AddOption("CM_Language_Select", "ui_icon_language_select", -1, 0, OPTIONS_LANGUAGE, true);
	items->Options->AddOption("CM_Cheat_Codes", "ui_icon_option_cheat", -1, 0, OPTIONS_CHEATS, true);
	items->Options->FastArrows = true;
	items->BigIcons->AddPicture(PicturesOptions, "ui_pc_img_peripherals", 0, OPTIONS_CONTROLS);
	items->BigIcons->AddPicture(PicturesOptions, "ui_img_option_game", 0, OPTIONS_GAME);
	items->BigIcons->AddPicture(PicturesOptions, "ui_pc_img_opt_video", 0, OPTIONS_VIDEO);
	items->BigIcons->AddPicture(PicturesOptions, "ui_img_audio", 0, OPTIONS_AUDIO);
	items->BigIcons->AddPicture(PicturesOptions, "ui_img_option_credits", 0, OPTIONS_CREDITS);
	items->BigIcons->AddPicture(PicturesOptions, "ui_img_language_select", 0, OPTIONS_LANGUAGE);
	items->BigIcons->AddPicture(PicturesOptions, "ui_img_option_cheat", 0, OPTIONS_CHEATS);

#line 2204
	items->MainSelection = NEW Group(100, PicturesMainSelection);
	items->MainSelection->SetVariable(mcFeNames::MainSelectionVar, false);
	items->MainSelection->SetEnterMethod((Group::EnterMethod)&mcFeMainMenu::MainSelectionEntered, this);
	items->MainSelection->SetSelectedMethod((Group::SelectMethod)&mcFeMainMenu::MainSelectionSelected, this);
	items->MainSelection->SetSelectingMethod((Group::SelectMethod)&mcFeMainMenu::MainSelectionSelecting, this);
	option = items->MainSelection->AddOption("CM_Career", "ui_icon_career", mcFEHub::SELECTION_CAREER, items->CareerCars, mcFEHub::SELECTION_CAREER, true).Option;
	items->MainSelection->AddOption("CM_Arcade", "ui_icon_arcade", mcFEHub::SELECTION_ARCADE, items->City, mcFEHub::SELECTION_ARCADE, true);
	if (!datArgParser::Get("nonet"))
		option = items->MainSelection->AddOption("CM_Networking", "ui_icon_network", mcFEHub::SELECTION_NETWORK, items->NetworkType, mcFEHub::SELECTION_NETWORK, true).Option;
	option = items->MainSelection->AddOption("CM_Race_Editor", "ui_icon_raceditor", mcFEHub::SELECTION_RACE_EDITOR, items->City, mcFEHub::SELECTION_RACE_EDITOR, true).Option;
	option = items->MainSelection->AddOption("CM_Options", "ui_icon_options", SELECTION_OPTIONS, items->Options, SELECTION_OPTIONS, true).Option;
	items->MainSelection->FastArrows = true;
	items->BigIcons->AddPicture(PicturesMainSelection, "ui_img_career", 0, mcFEHub::SELECTION_CAREER);
	items->BigIcons->AddPicture(PicturesMainSelection, "ui_img_arcade", 0, mcFEHub::SELECTION_ARCADE);
	items->BigIcons->AddPicture(PicturesMainSelection, "ui_img_networking", 0, mcFEHub::SELECTION_NETWORK);
	items->BigIcons->AddPicture(PicturesMainSelection, "ui_img_raceeditor", 0, mcFEHub::SELECTION_RACE_EDITOR);
	items->BigIcons->AddPicture(PicturesMainSelection, "ui_img_options", 0, SELECTION_OPTIONS);
	items->BigIcons->AddPicture(PicturesMainSelection, "ui_img_options", 0, SELECTION_QUIT);

	flowControl->SetFirstGroup(items->MainSelection);
	items->BigIcons->PrepareForUsage();
	if (items->Vehicles)
		items->Vehicles->PrepareForUsage();
}

// 0x0042E810
void mcFeMainMenu::CreateWidgets()
{
#line 180
	mcFeMainMenuWidgets *items = Items = NEW mcFeMainMenuWidgets;
	mcUiGroup::CreateWidgets();
	Input->AddReceiver(this, uiInputExtra1, &uiWidget::ReceiveEvent);
	Input->AddReceiver(this, uiInputExtra2, &uiWidget::ReceiveEvent);
#line 187
	items->FlowControl = NEW mcUiFlowControl;
#line 189
	items->Menu = NEW mcFeCentralMenu(mcFeNames::CentralMenu, 10);
	items->Menu->SetFlowControl(items->FlowControl);
#line 192
	items->Keyboard = NEW mcFeKeyboard("mmKeyboard", 0);
	items->Keyboard->Hide(false);
	items->Keyboard->Create(7, 10, 16, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS);
#line 197
	items->KeyboardInput = NEW uiInput("mmKeyboardInput", 0);
	items->KeyboardInput->SetActive(false);
	items->KeyboardInput->AddReceiver(items->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->Keyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
#line 210
	items->IconMenu = NEW mcFeIconMenu(mcFeNames::CentralIconMenu, 0);
	items->IconMenu->SetFlowControl(items->FlowControl);
	items->IconMenu->SetPerimeter(HUB->GetPerimeter());
#line 214
	items->BigIcons = NEW mcFeBigIcons(mcFeNames::CentralBigIcons, 30);
	items->BigIcons->SetFlowControl(items->FlowControl);
#line 217
	items->Vehicles = NEW mcFeVehicle3d(mcFeNames::CentralVehicles, 20);
	items->Vehicles->SetFlowControl(items->FlowControl);
	items->Vehicles->SmokeName = mcFeNames::Smoke;
#line 221
	items->CarStats = NEW mcFeCarStats(mcFeNames::CentralCarStats, 15);
	items->CarStats->SetFlowControl(items->FlowControl);
	items->CarStats->SetVehicles((const uiRef<mcUiVehicle3d> &)items->Vehicles);
#line 225
	items->Navigator = NEW mcUiNavigator(mcFeNames::CentralNavigator, items->FlowControl, (const uiRef<mcUiCentralMenu> &)items->Menu,
		(const uiRef<mcUiIconMenu> &)items->IconMenu, (const uiRef<mcUiIconBase> &)items->BigIcons);
	items->Navigator->SetInput(Input);
	items->Navigator->SetVehicles((const uiRef<mcUiIconBase> &)items->Vehicles);
#line 229
	items->KeyboardHeading = NEW mcFeHeading("HostNameInputHeading", "CM_EnterHostName", 0);
	items->KeyboardHeading->SetIgnoresMessageMode(true);
#line 232
	items->MissingDeviceMsgBox = NEW mcFeMsgBox("MM_MissingInputDeviceMsgBox", -100);
	items->MissingDeviceMsgBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
#line 240
	items->ControllerConfig = NEW mcFeController("ControllerConfig", 0);

#line 251
	PlayerVehicleSound = NEW sndControl("ui:locked");
	PlayerVehicleSound->SetGroup(AUDIOMGR->PlayerCarGroup);
#line 254
	SfxSound = NEW sndControl("ui:locked");
	SfxSound->SetGroup(AUDIOMGR->HudGroup);
#line 257
	VoiceSound = NEW sndControl("ui:locked");
	VoiceSound->SetGroup(AUDIOMGR->SpeechGroup);
	StartsSiren = false;
#line 262
	Siren = NEW mcSirenSound(1);
	Siren->Init(AUDIOMGR->PauseGroup);
	Siren->SetDoppler(true);
#line 269
	ColorSound = NEW sndControl("ui:save_game_select");
	ColorSound->SetGroup(AUDIOMGR->PauseGroup);

	CreateGroups(items->FlowControl);
	SelectFromVariables();
	ClearPaints();
	UpdateNetworkOptions();
	UpdateColors(false);
	LastSelection = FindVariable(mcFeNames::MainSelectionVar)->GetInteger();
	StorePaint(0);
	StorePaint(1);
	items->FlowControl->Reset();
}
