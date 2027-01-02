#include "mcgame/pausemenu.h"

#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/callback.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"
#include "data/unicode.h"
#include "input/forcefeedback.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcmusic.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/car.h"
#include "mcgame/const.h"
#include "mcgame/control.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mcgame/replay.h"
#include "mcgame/replaymgr.h"
#include "mchud/hud.h"
#include "mchud/popup.h"
#include "mchud/popupmgr.h"
#include "mcraceed/raceeditor.h"
#include "snd_control/control.h"


// Methods of the menu as callbacks: without arguments, with one and with two. Our names.
#define MENU_CALLBACK(method) datCallback((void (datBase::*)())&mcPauseMenu::method, this)
#define MENU_CALLBACK1(method, parameter) datCallback((void (datBase::*)(void *))&mcPauseMenu::method, this, (void *)(parameter), false)
#define MENU_CALLBACK2(method, parameter) datCallback((void (datBase::*)(void *, void *))&mcPauseMenu::method, this, (void *)(parameter))

mcPauseMenu *PAUSEMENU;

// Whether each player wants to see the hud. Our name.
static bool HudVisible[mcRaceConfig::MaxPlayers] = { true, true, true, true, true, true, true, true };

// What "Play Movie" shows, one after the other. Our names.
enum { NumTestMovies = 3 };
static const char *TestMovies[NumTestMovies] = { "angel.imf", "rslogo.imf", "ez.m2v" };
static unsigned int TestMovie;

// Where the menus are while nothing moves them. Our name.
static inline void ResetMenuPlace()
{
	mcPopup::MenuHeight = 50;
	mcPopup::XOffset = 0.35f;
	mcPopup::YOffset = 0.075f;
}

// The sliders of the options go from 0 to 1. Our name.
static inline int ToMenuVolume(float volume)
{
	return (int)(volume * mcPauseMenu::MaxVolume + 0.3f);
}

// 0x0047C980
mcPauseMenu::~mcPauseMenu()
{
	delete Counter;
	if (Popup) {
		POPUPMGR->Free(Popup, 0);
		Popup = 0;
	}
	if (OptionsPopup) {
		POPUPMGR->Free(OptionsPopup, 0);
		OptionsPopup = 0;
	}
	if (CarPopup) {
		POPUPMGR->Free(CarPopup, 0);
		CarPopup = 0;
	}
	if (ConfirmPopup) {
		POPUPMGR->Free(ConfirmPopup, 0);
		ConfirmPopup = 0;
	}
	UnlockedCar = 0;
}

// 0x0047CA10
void mcPauseMenu::Destroy()
{
	delete PAUSEMENU;
	PAUSEMENU = 0;
}

// 0x0047CA30
bool mcPauseMenu::IsOpen()
{
	return Popup->Active || CarPopup->Active || OptionsPopup->Active || ConfirmPopup->Active;
}

// The race after this one that is open, of this hookman or of the next ones. Our name.
// 0x0047CA70
int GetNextHookmanRace(int hookman, int race)
{
	int city = CurrentRace.City;
	mcCityData *data = &CityData[city];
	mcRaceList list = data->HookmanRaces[hookman];
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	int index = 0;
	for (int i = 0; i < list.NumRaces; i++) {
		if (race == list.Races[i]) {
			index = i;
			break;
		}
	}
	int next;
	bool allowed;
	int tries = 1000;
	do {
		index++;
		if (index == list.NumRaces) {
			hookman++;
			index = 0;
			if (hookman == data->NumHookmen)
				hookman = 0;
			list = data->HookmanRaces[hookman];
		}
		next = list.Races[index];
		if (race == next)
			return race;
		if (--tries == 0)
			return race;
		if (CurrentRace.Unknown159) {
			if (data->RaceInfo[next].Type == mcRaceConfig::TYPE_DESTROY || data->RaceInfo[next].Type == mcRaceConfig::TYPE_LOSE_COPS)
				allowed = false;
			else
				allowed = true;
		} else if (CurrentRace.NumViews > 1) {
			if (data->RaceInfo[next].Type == mcRaceConfig::TYPE_DESTROY || data->RaceInfo[next].Type == mcRaceConfig::TYPE_LOSE_COPS)
				allowed = false;
			else
				allowed = true;
		} else
			allowed = true;
	} while (!progress->IsRaceOpen(city, next) || !allowed);
	return next;
}

// Whether there is no other car to change to. Our name.
// 0x0047CBB0
bool HasOnlyOneCar()
{
	int count = 0;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	for (int i = 0; i < mcPauseMenu::NumCars; i++)
		if (progress->IsCarUnlocked(i))
			count++;
	return count <= 1;
}

// Whether the next race would be this one again. Our name.
// 0x0047CBE0
bool IsOnlyRace()
{
	if (CurrentRace.Unknown039) {
		unsigned char race = EditorRaceIndex;
		unsigned char next = race;
		int end = (EditorCity + 1) * mcEditorRaces::RacesPerCity;
		do {
			next++;
			if (next == end)
				next -= mcEditorRaces::RacesPerCity;
			SelectEditorRace(next);
		} while (race != next && !IsEditorRaceValid());
		SelectEditorRace(race);
		return next == race;
	}

	int city = CurrentRace.City;
	int race;
	mcConfig::LookupRace(city, CurrentRace.RaceName, race);
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	int index;
	int hookman;
	int next;
	if (mcConfig::FindArcadeRace(city, race, index)) {
		mcCityData *data = &CityData[city];
		bool allowed;
		do {
			index++;
			if (index >= data->Arcade.NumRaces)
				index = 0;
			next = data->Arcade.Races[index];
			if (CurrentRace.Unknown159 &&
				(data->RaceInfo[next].Type == mcRaceConfig::TYPE_DESTROY || data->RaceInfo[next].Type == mcRaceConfig::TYPE_LOSE_COPS))
				allowed = false;
			else
				allowed = true;
		} while (!progress->IsRaceOpen(city, next) || !allowed);
	} else if (mcConfig::FindOtherRace(city, race, index))
		return false;
	else {
		mcConfig::FindHookman(city, race, hookman);
		next = GetNextHookmanRace(hookman, race);
	}
	return race == next;
}

// 0x0047CD60
void mcPauseMenu::Close()
{
	AUDIOMGR->Resume();
	if (Popup)
		POPUPMGR->Close(Popup);
	if (Popup->Flags & mcPopup::FLAG_DISABLED_COLOR_SAME)
		Popup->Flags ^= mcPopup::FLAG_DISABLED_COLOR_SAME;
	Popup->Clear();
}

// 0x0047CDA0
void mcPauseMenu::CloseCarPopup()
{
	AUDIOMGR->Resume();
	if (CarPopup)
		POPUPMGR->Close(CarPopup);
}

// 0x0047CDD0
void mcPauseMenu::CloseOptionsPopup()
{
	AUDIOMGR->Resume();
	if (OptionsPopup)
		POPUPMGR->Close(OptionsPopup);
}

// 0x0047CE00
void mcPauseMenu::ClosePopup(mcPopup *popup)
{
	AUDIOMGR->Resume();
	if (popup)
		POPUPMGR->Close(popup);
}

// 0x0047CE30
void mcPauseMenu::ChangePlaylist(int delta)
{
	CloseOptionsPopup();
	mcMusic *music = AUDIOMGR->Music;
	if (music && delta) {
		Playlist += delta;
		if (Playlist >= music->GetNumPlaylists())
			Playlist = -music->GetNumUserPlaylists();
		else if (Playlist < -music->GetNumUserPlaylists())
			Playlist = music->GetNumPlaylists() - 1;
		AUDIOMGR->Music->SelectPlaylist(Playlist, true);
	}
	OpenAudioOptions(0);
}

// 0x0047CEB0
void mcPauseMenu::ChangeSong(int delta)
{
	CloseOptionsPopup();
	mcMusic *music = AUDIOMGR->Music;
	if (music) {
		if (delta > 0)
			music->NextSong(true);
		else if (delta < 0)
			music->PreviousSong(true);
	}
	OpenAudioOptions(1);
}

// 0x0047CF00
void mcPauseMenu::ChangeEffectsVolume(int delta)
{
	CloseOptionsPopup();
	if (EffectsVolume > MaxVolume)
		EffectsVolume = MaxVolume;
	EffectsVolume += delta;
	if (EffectsVolume > MaxVolume)
		EffectsVolume = 0;
	else if (EffectsVolume < 0)
		EffectsVolume = MaxVolume;
	float volume = EffectsVolume * 0.1f;
	Options.SetVolume(mcVolumeGroup::Effects, volume);
	mcVolumeGroup::UpdateOptions();
	if (Counter) {
		Counter->SetVolume(volume);
		Counter->Play();
	}
	OpenAudioOptions(2);
}

// 0x0047CF80
void mcPauseMenu::RestoreHuds()
{
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		if (i < CurrentRace.NumPlayers && PLAYERMGR->IsValid(i)) {
			hudHud *hud = PLAYERMGR->GetPlayer(i)->GetHud();
			if (hud)
				hud->SetElementsVisible(HudVisible[i]);
		}
	}
}

// 0x0047CFD0
void mcPauseMenu::ChangeMusicVolume(int delta)
{
	CloseOptionsPopup();
	if (MusicVolume > MaxVolume)
		MusicVolume = MaxVolume;
	MusicVolume += delta;
	if (MusicVolume > MaxVolume)
		MusicVolume = 0;
	else if (MusicVolume < 0)
		MusicVolume = MaxVolume;
	float volume = MusicVolume * 0.1f;
	Options.SetVolume(mcVolumeGroup::Music, volume);
	mcVolumeGroup::UpdateOptions();
	if (Counter) {
		Counter->SetVolume(volume);
		Counter->Play();
	}
	OpenAudioOptions(3);
}

// 0x0047D050
void mcPauseMenu::ChangeSpeechVolume(int delta)
{
	CloseOptionsPopup();
	if (SpeechVolume > MaxVolume)
		SpeechVolume = MaxVolume;
	SpeechVolume += delta;
	if (SpeechVolume > MaxVolume)
		SpeechVolume = 0;
	else if (SpeechVolume < 0)
		SpeechVolume = MaxVolume;
	float volume = SpeechVolume * 0.1f;
	Options.SetVolume(mcVolumeGroup::Speech, volume);
	mcVolumeGroup::UpdateOptions();
	if (Counter) {
		Counter->SetVolume(volume);
		Counter->Play();
	}
	OpenAudioOptions(4);
}

// 0x0047D0D0
void mcPauseMenu::ChangeEngineVolume(int delta)
{
	CloseOptionsPopup();
	if (EngineVolume > MaxVolume)
		EngineVolume = MaxVolume;
	EngineVolume += delta;
	if (EngineVolume > MaxVolume)
		EngineVolume = 0;
	else if (EngineVolume < 0)
		EngineVolume = MaxVolume;
	float volume = EngineVolume * 0.1f;
	Options.SetVolume(mcVolumeGroup::Engine, volume);
	mcVolumeGroup::UpdateOptions();
	if (Counter) {
		Counter->SetVolume(volume);
		Counter->Play();
	}
	OpenAudioOptions(5);
}

// 0x0047D150
void mcPauseMenu::ApplyDevice()
{
	int type = InputDevices[Device].Type;
	int stick = InputDevices[Device].Index;
	PCOptions.SetInputDevice(type, stick);
	PCOptions.SaveChanges();
	SelectDevice(type, stick);
	mcInput *input = PLAYERMGR->GetPlayer(CurrentRace.GetPlayer())->GetCar()->GetInput();
	input->GetControl()->ApplyBindings();
	input->GetControl()->SetStick(SelectedStick);
	input->GetControl()->Update();
}

// i % count for a negative i too. The same as in input.c.
template <class T>
inline T Wrap(const T &i, const T &count)
{
	return i % count + (i < 0 ? count : 0);
}

// 0x0047D1E0
void mcPauseMenu::ChangeDevice(int delta)
{
	int item = OptionsPopup->Selected;
	CloseOptionsPopup();
	int device = Device;
	do
		device = Wrap<int>(device + delta, MaxInputDevices);
	while (device != Device && !InputDevices[device].Valid);
	Device = device;
	OpenOptions(item);
}

// 0x0047D250
void mcPauseMenu::ToggleHud(int)
{
	int player = OptionsPopup->Player;
	int item = OptionsPopup->Selected;
	CloseOptionsPopup();
	HudVisible[player] = !HudVisible[player];
	PLAYERMGR->GetPlayer(player)->GetHud()->SetElementsVisible(HudVisible[player]);
	OpenOptions(item);
}

// 0x0047D2B0
void mcPauseMenu::ToggleCinematicCamera(int)
{
	int item = OptionsPopup->Selected;
	int player = OptionsPopup->Player;
	CloseOptionsPopup();
	CloseOptionsPopup();                                 // the exe does it twice
	int profile = CurrentRace.Players[player].Unknown20;
	if (!Options.CinematicCamera[profile])
		Options.SetCinematicCamera(profile, 1);
	else
		Options.SetCinematicCamera(profile, 0);
	OpenOptions(item);
}

// 0x0047D320
void mcPauseMenu::CloseOptions()
{
	CloseOptionsPopup();
	BackToPauseMenu();
}

// 0x0047D330
void mcPauseMenu::AcceptOptions()
{
	if (Device != GetSelectedDevice())
		ApplyDevice();
	CloseOptions();
}

// 0x0047D350
void mcPauseMenu::RestartWithNewCar()
{
	AUDIOMGR->StopAll();
	AUDIOMGR->Resume();
	CloseCarPopup();
	ResetMenuPlace();
	RaceWon = false;
	NextRace.Players[CarPopup->Player].SetCar(CarNames[Car[0]]);
	NextRace.Players[CarPopup->Player].Paint = (unsigned char)Paint[0];
	if (CurrentRace.NumViews == 2) {
		NextRace.Players[CarPopup->Player == 0].SetCar(CarNames[Car[1]]);
		NextRace.Players[CarPopup->Player == 0].Paint = (unsigned char)Paint[1];
	}
	if (GameMode == MODE_CAREER) {
		RACEMGR->Race->ReportResult(1);
		PROGRESSMGR->PostRequest();
	} else
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
}

// 0x0047D460
void mcPauseMenu::ChangeCar(int delta)
{
	CloseCarPopup();
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	do {
		Car[0] += delta;
		if (GameMode == MODE_CAREER && !IsCareerCar(Car[0]))
			Car[0] = 0;
		else if (GameMode == MODE_CAREER && Car[0] < 0) {
			Car[0] = NumCars - 1;
			while (!IsCareerCar(Car[0]))
				Car[0]--;
		} else if (Car[0] >= NumCars)
			Car[0] = 0;
		else if (Car[0] < 0)
			Car[0] = NumCars - 1;
	} while (!progress->IsCarUnlocked(Car[0]));
	OpenCarMenu(1);
}

// 0x0047D530
void mcPauseMenu::ChangePaint(int delta, void *)
{
	CloseCarPopup();
	int count = CarColors[Car[0]][0] ? ColorsPerCar : 0;
	Paint[0] += delta;
	if (Paint[0] < 0)
		Paint[0] = count - 1;
	else if (Paint[0] >= count)
		Paint[0] = 0;
	OpenCarMenu(2);
}

// 0x0047D580
void mcPauseMenu::ChangeSecondPaint(int delta, void *)
{
	CloseCarPopup();
	int count = CarColors[Car[1]][0] ? ColorsPerCar : 0;
	Paint[1] += delta;
	if (Paint[1] < 0)
		Paint[1] = count - 1;
	else if (Paint[1] >= count)
		Paint[1] = 0;
	OpenCarMenu(5);
}

// 0x0047D5D0
void mcPauseMenu::StartCruise()
{
	AUDIOMGR->StopAll();
	Close();
	mcRaceBase *race = RACEMGR->Race;
	race->ResultReported = false;
	race->ReportResult(2);
	PROGRESSMGR->PostRequest();
}

// 0x0047D610
void mcPauseMenu::RestartWithNewConfig()
{
	AUDIOMGR->StopAll();
	ResetMenuPlace();
	RaceWon = false;
	int profile = CurrentRace.Players[CarPopup->Player].Unknown20;
	if (profile != -1) {
		Options.SetControllerConfig(profile, ControllerConfig);
		::GetPlayer(CarPopup->Player)->GetCar()->GetInput()->Virtual2C(CarPopup->Player);
	}
	FUN_00539f20();
	if (NETMGR->IsActive()) {
		Close();
		NETMGR->SendRaceConfig(mcNetManager::CONFIG_START, -2);
		NETMGR->StartPhase(mcNetManager::PHASE_LOADING_GAME, 5000, 5000);
		NETMGR->LoadingScreenAnimates = false;
	} else {
		if (CarPopup->Flags & mcPopup::FLAG_RESTART)
			CloseCarPopup();
		else
			Close();
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
	}
}

// 0x0047D720
void mcPauseMenu::DoResetRace()
{
	mcReplay::SingleStep = 0;
	AUDIOMGR->StopAll();
	ResetMenuPlace();
	RaceWon = false;
	Disconnected = false;
	FUN_00539f20();
	if (NETMGR->IsActive()) {
		Close();
		NETMGR->SendRaceConfig(mcNetManager::CONFIG_START, -2);
		if (NETMGR->GetStartingPhase() == mcNetManager::PHASE_LOADING_GAME) {
			Warningf("mcPauseMenu::DoResetRace - already starting PHASE_LOADING_GAME");
			return;
		}
		NETMGR->StartPhase(mcNetManager::PHASE_LOADING_GAME, 5000, 5000);
	} else {
		if (CarPopup->Flags & mcPopup::FLAG_RESTART)
			CloseCarPopup();
		else
			Close();
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
	}
}

// 0x0047D7F0
void mcPauseMenu::StartNextRace()
{
	mcReplay::SingleStep = 0;
	AUDIOMGR->StopAll();
	Close();
	ResetMenuPlace();
	bool beaten = true;
	unsigned char editorRace = 0;
	NextRace.SetLoadingScreen("");
	NextRace.SetRaceName("");
	if (CurrentRace.Unknown039) {
		editorRace = EditorRaceIndex;
		int end = (EditorCity + 1) * mcEditorRaces::RacesPerCity;
		do {
			editorRace++;
			if (editorRace == end)
				editorRace -= mcEditorRaces::RacesPerCity;
			SelectEditorRace(editorRace);
		} while (!IsEditorRaceValid());
		NextRace.RaceType = EditorRace.RaceType;
		NextRace.Unknown038 = editorRace;
		NextRace.Unknown039 = editorRace != 255;
		NextRace.TimeOfDay = EditorRace.TimeOfDay;
		NextRace.Weather = EditorRace.Weather;
		NextRace.AmbientDensity = EditorRace.AmbientDensity;
		NextRace.PedestrianDensity = EditorRace.PedestrianDensity;
	} else {
		int city = CurrentRace.City;
		int race;
		mcConfig::LookupRace(city, CurrentRace.RaceName, race);
		mcCityData *data = &CityData[city];
		int index;
		int next;
		if (mcConfig::FindArcadeRace(city, race, index)) {
			index++;
			if (index >= data->Arcade.NumRaces)
				index = 1;
			next = data->Arcade.Races[index];
			if (!PROGRESSMGR->IsRaceBeaten(city, next))
				beaten = false;
		} else if (mcConfig::FindOtherRace(city, race, index)) {
			do {
				index++;
				if (index >= data->OtherRaces.NumRaces)
					index = 0;
				next = data->OtherRaces.Races[index];
			} while (data->RaceInfo[next].Type != CurrentRace.RaceType);
		} else {
			int hookman;
			mcConfig::FindHookman(city, race, hookman);
			next = GetNextHookmanRace(hookman, race);
		}
		PROGRESSMGR->SetRace(city, next);
		NextRace.SetRace(city, next);
	}

	if (NETMGR->IsActive()) {
		FUN_00539ed0();
		if (KeepConditions) {
			NextRace.TimeOfDay = CurrentRace.TimeOfDay;
			NextRace.Weather = CurrentRace.Weather;
		}
		NETMGR->LoadingScreenAnimates = true;
	} else if (!beaten)
		FUN_00539f90();
	else if (KeepConditions)
		FUN_00539f20();

	if (NETMGR->IsActive()) {
		if (CurrentRace.Unknown039)
			NETMGR->SendEditorRace(&EditorRaces.Races[editorRace]);
		NETMGR->SendRaceConfig(mcNetManager::CONFIG_START, -2);
		NETMGR->StartPhase(mcNetManager::PHASE_LOADING_GAME, 5000, 5000);
	} else
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
}

// 0x0047DAD0
void mcPauseMenu::KillRace()
{
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_RELOAD_RACE);
}

// 0x0047DB00
void mcPauseMenu::KillConditions()
{
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_CHANGE_CONDITIONS);
}

// 0x0047DB30
void mcPauseMenu::KillAmbients()
{
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_CHANGE_AMBIENTS);
}

// 0x0047DB60
void mcPauseMenu::KillCity()
{
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_CHANGE_CITY);
}

// 0x0047DB90
void mcPauseMenu::InstantReplay()
{
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_REPLAY);
}

// 0x0047DBC0
void mcPauseMenu::PlayMovie()
{
	AUDIOMGR->StopAll();
	Close();
	NextRace.SetMovieName(TestMovies[TestMovie]);
	GAMESTATE->Post(mcGameStateBase::REQUEST_MOVIE);
	TestMovie = (TestMovie + 1) % NumTestMovies;
}

// Our name.
// 0x0047DC20
void StopForceFeedback()
{
	ioForceFeedback *feedback = &FORCEFEEDBACK;
	if (feedback->IsConnected(SelectedStick)) {
		feedback->StopSurface(SelectedStick);
		feedback->StopConstant(SelectedStick);
		feedback->StopDamper(SelectedStick);
		feedback->StopSpring(SelectedStick);
		feedback->StopAirborne(SelectedStick);
	}
}

// 0x0047DC80
void mcPauseMenu::ExitToRaceEditor()
{
	AUDIOMGR->StopAll();
	StopForceFeedback();
	Close();
	if (NETMGR->IsActive()) {
		NETMGR->Quit(1);
		GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
	} else
		GAMESTATE->Post(mcGameStateBase::REQUEST_RACE_EDITOR);
	NextRace.Unknown158 = false;
	NextRace.SetLoadingScreen("");
}

// 0x0047DCF0
void mcPauseMenu::ExitToFrontEnd()
{
	AUDIOMGR->StopAll();
	StopForceFeedback();
	Close();
	if (NETMGR->IsActive()) {
		RACESTATE->SetState(mcRaceState::STATE_SAVE_TO_MEM_CARD);
		((mcRaceStateDerived *)RACESTATE)->ExitAfterSave = true;
	} else {
		RACEMGR->Race->ReportResult(3);
		GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
	}
	NextRace.Unknown158 = false;
	NextRace.SetLoadingScreen("");
}

// 0x0047DD70
void mcPauseMenu::Quit()
{
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_QUIT);
}

// 0x0047DDA0
void mcPauseMenu::ContinueReplay()
{
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	PLAYERMGR->EnableInput(true, true);
}

// 0x0047DDD0
void mcPauseMenu::RestartReplay()
{
	mcReplay::SingleStep = 0;
	AUDIOMGR->StopAll();
	Close();
	GAMESTATE->Post(mcGameStateBase::REQUEST_REPLAY);
}

// 0x0047DE00
int mcPauseMenu::GetPlayer()
{
	if (Popup)
		return Popup->Player;
	else if (OptionsPopup)
		return OptionsPopup->Player;
	else if (CarPopup)
		return CarPopup->Player;
	else
		return -1;
}

// 0x0047DE30
void mcPauseMenu::ContinueCareerNewCar()
{
	AUDIOMGR->StopAll();
	Close();
	if (UnlockedCar)
		NextRace.Players[0].SetCar(CarNames[UnlockedCar]);
	else
		NextRace.Players[0].SetCar(CarNames[CurrentRace.Players[0].Car]);
	NextRace.Players[0].Paint = 0;
	PROGRESSMGR->PostRequest();
}

// 0x0047DE90
void mcPauseMenu::ContinueCareer()
{
	AUDIOMGR->StopAll();
	Close();
	PROGRESSMGR->PostRequest();
}

// 0x0047DEC0
void mcPauseMenu::CloseAllBut(mcPopup *popup)
{
	ControllerLost = Disconnected = false;
	if (popup != Popup)
		Close();
	if (popup != CarPopup)
		CloseCarPopup();
	if (popup != OptionsPopup)
		CloseOptionsPopup();
}

// 0x0047DF00
void mcPauseMenu::CloseConfirm()
{
	if (HasAction())
		ClosePopup(ConfirmPopup);
}

// 0x0047DF30
void mcPauseMenu::AcceptConfirm()
{
	ClosePopup(ConfirmPopup);
	switch (Action) {
	case ACTION_NEXT_RACE:
		StartNextRace();
		break;
	case ACTION_RESTART:
		DoResetRace();
		break;
	case ACTION_QUIT:
		Quit();
		break;
	case ACTION_FRONT_END:
		ExitToFrontEnd();
		break;
	case ACTION_RACE_EDITOR:
		ExitToRaceEditor();
		break;
	}
	CloseConfirm();
	Action = ACTION_NONE;
}

// 0x0047DFE0
mcPauseMenu::mcPauseMenu()
{
	Action = ACTION_NONE;
	Popup = POPUPMGR->Allocate(0);
	OptionsPopup = POPUPMGR->Allocate(0);
	CarPopup = POPUPMGR->Allocate(0);
	ConfirmPopup = POPUPMGR->Allocate(0);
	Counter = NEW sndControl("HUD:counter");
	Counter->SetGroup(AUDIOMGR->PauseGroup);
	Playlist = 0;

	char dir[80];
	formatf(dir, sizeof(dir), "tune/vehicle");
	Stream *stream = ASSETP->Open(dir, "index", "carpal", false, true);
	if (stream) {
		datTokenizer tokenizer("index", stream);
		for (int i = 0; i < NumCars; i++) {
			char line[80];
			while (!tokenizer.CheckToken("color:"))
				tokenizer.GetLine(line, sizeof(line));
			for (int j = 0; j < ColorsPerCar; j++)
				CarColors[i][j] = (unsigned char)tokenizer.GetInt();
		}
		Disconnected = false;
		RaceWon = false;
		UnlockedCar = 0;
		stream->Close();
	}
}

// 0x0047E180
mcPauseMenu *mcPauseMenu::Create()
{
	PAUSEMENU = NEW mcPauseMenu;
	return PAUSEMENU;
}

// 0x0047E1B0
void mcPauseMenu::Reset()
{
	Disconnected = false;
	ControllerLost = false;
	Unknown62 = false;
	CanResume = true;
	if (Popup)
		Popup->Clear();
	if (OptionsPopup)
		OptionsPopup->Clear();
	if (CarPopup)
		CarPopup->Clear();
	CloseCarPopup();
	Close();
}

// 0x0047E200
void mcPauseMenu::OpenOptions(int item)
{
	USES_UNICODE;
	if (item < 0)
		item = 0;
	if (CurrentRace.Unknown159)
		OptionsPopup->Player = (signed char)CurrentRace.Unknown15C;
	else if (Popup->Flags & mcPopup::FLAG_PAUSE)
		OptionsPopup->Player = (signed char)GetPlayer();
	else
		OptionsPopup->Player = 0;
	Close();
	AUDIOMGR->Pause();
	OptionsPopup->Clear();
	OptionsPopup->Kind = mcPopup::KIND_OPTIONS;
	OptionsPopup->Flags = mcPopup::FLAG_LEFT_RIGHT | mcPopup::FLAG_ITEM_TYPES;
	char heading[20];
	formatf(heading, sizeof(heading), "CM_Options");
	OptionsPopup->SetHeading(heading);

	wchar_t text[300];
	WStringFormat(text, UNICODE_COPY("Device: %s"), InputDevices[Device].Name);
	OptionsPopup->SetItem(text, 0, 0, MENU_CALLBACK1(ChangeDevice, 0), NullCallback, true, mcPopup::ITEM_VALUE);

	char name[128];
	int player = OptionsPopup->Player;
	if (HudVisible[player])
		formatf(name, sizeof(name), "CM_Hud_On");
	else
		formatf(name, sizeof(name), "CM_Hud_Off");
	OptionsPopup->SetItem(name, 1, 0, MENU_CALLBACK1(ToggleHud, 3), mcPopup::ITEM_VALUE, NullCallback);
	if (!Options.CinematicCamera[CurrentRace.Players[player].Unknown20])
		formatf(name, sizeof(name), "CM_CinematicCam_Off");
	else
		formatf(name, sizeof(name), "CM_CinematicCam_On");
	OptionsPopup->SetItem(name, 2, 0, MENU_CALLBACK1(ToggleCinematicCamera, 4), mcPopup::ITEM_VALUE, NullCallback);
	OptionsPopup->SetItem("BackToPauseMenu", 3, 0, MENU_CALLBACK(AcceptOptions), mcPopup::ITEM_BUTTON, NullCallback);
	OptionsPopup->SetBackCallback(MENU_CALLBACK(AcceptOptions));
	POPUPMGR->Open(OptionsPopup, true);
	PLAYERMGR->EnableInput(false, false);
	CanResume = false;
	OptionsPopup->Unknown488 = false;
	OptionsPopup->Select((char)item);
}

// 0x0047E580
void mcPauseMenu::OpenAudioOptions(int selected)
{
	int item = 0;
	if (selected < 0)
		selected = 0;
	if (CurrentRace.Unknown159)
		OptionsPopup->Player = (signed char)CurrentRace.Unknown15C;
	else if (Popup->Flags & mcPopup::FLAG_PAUSE)
		OptionsPopup->Player = (signed char)GetPlayer();
	else
		OptionsPopup->Player = 0;
	Close();
	mcVolumeGroup::ResumeAllButSpeech();
	OptionsPopup->Clear();
	OptionsPopup->Kind = mcPopup::KIND_AUDIO_OPTIONS;
	OptionsPopup->Flags = mcPopup::FLAG_LEFT_RIGHT | mcPopup::FLAG_SELECT_EACH_FRAME | mcPopup::FLAG_ITEM_TYPES;
	char heading[20];
	formatf(heading, sizeof(heading), "CM_AudioOptions");
	OptionsPopup->SetHeading(heading);

	char name[128];
	mcMusic *music = AUDIOMGR->Music;
	if (music) {
		Playlist = music->GetPlaylistNumber();
		if (Playlist < 0) {
			OptionsPopup->SetItem(music->GetUserPlaylistName(), 0, 0, MENU_CALLBACK1(ChangePlaylist, 0), NullCallback, false, mcPopup::ITEM_VALUE);
			wchar_t title[128];
			if (music->GetWideSongName(title, 128))
				OptionsPopup->SetItem(title, 1, 0, MENU_CALLBACK1(ChangeSong, 1), NullCallback, true, mcPopup::ITEM_VALUE);
			else
				OptionsPopup->SetItem("music_Off", 1, 0, MENU_CALLBACK1(ChangeSong, 1), mcPopup::ITEM_VALUE, NullCallback);
		} else {
			formatf(name, sizeof(name), "CM_Playlist_%d", Playlist);
			OptionsPopup->SetItem(name, 0, 0, MENU_CALLBACK1(ChangePlaylist, 0), mcPopup::ITEM_VALUE, NullCallback);
			if (!music->GetSongName(name, sizeof(name)))
				strcpy(name, "music_Off");
			// "folder/song/..." becomes "folder_song"
			char *slash = strchr(name, '\\');
			if (!slash)
				slash = strchr(name, '/');
			if (slash)
				*slash = '_';
			slash = strchr(name, '\\');
			if (!slash)
				slash = strchr(name, '/');
			if (slash)
				*slash = 0;
			OptionsPopup->SetItem(name, 1, 0, MENU_CALLBACK1(ChangeSong, 1), mcPopup::ITEM_VALUE, NullCallback);
		}
		item = 2;
	}

	formatf(name, sizeof(name), "CM_SFX_Volume_%d", EffectsVolume);
	OptionsPopup->SetItem(name, item++, 0, MENU_CALLBACK1(ChangeEffectsVolume, 2), mcPopup::ITEM_VALUE, NullCallback);
	formatf(name, sizeof(name), "CM_Music_Volume_%d", MusicVolume);
	OptionsPopup->SetItem(name, item++, 0, MENU_CALLBACK1(ChangeMusicVolume, 3), mcPopup::ITEM_VALUE, NullCallback);
	formatf(name, sizeof(name), "CM_Voice_Volume_%d", SpeechVolume);
	OptionsPopup->SetItem(name, item++, 0, MENU_CALLBACK1(ChangeSpeechVolume, 4), mcPopup::ITEM_VALUE, NullCallback);
	formatf(name, sizeof(name), "CM_Player_Vehicle_Volume_%d", EngineVolume);
	OptionsPopup->SetItem(name, item++, 0, MENU_CALLBACK1(ChangeEngineVolume, 5), mcPopup::ITEM_VALUE, NullCallback);
	OptionsPopup->SetItem("BackToPauseMenu", item++, 0, MENU_CALLBACK(CloseOptions), mcPopup::ITEM_BUTTON, NullCallback);
	OptionsPopup->SetBackCallback(MENU_CALLBACK(CloseOptions));
	POPUPMGR->Open(OptionsPopup, true);
	PLAYERMGR->EnableInput(false, false);
	CanResume = false;
	OptionsPopup->Unknown488 = false;
	OptionsPopup->Select((char)selected);
}

// 0x0047EC10
void mcPauseMenu::Open(const char *title)
{
	int item = 0;
	CloseAllBut(0);
	mcPopup::UseModelTexture = true;
	int player = 0;
	if (CurrentRace.Unknown159) {
		player = CurrentRace.Unknown15C;
		hudHud *hud = PLAYERMGR->GetPlayer(player)->GetHud();
		if (hud && hud->IsChatActive())
			return;
	}

	mcRaceConfig config = CurrentRace;
	Popup->Clear();
	Popup->SetHeading(title);
	Paint[0] = OldPaint[0] = config.Players[0].Paint;
	Car[0] = OldCar[0] = config.Players[0].Car;
	if (config.NumViews == 2) {
		Paint[1] = OldPaint[1] = config.Players[1].Paint;
		Car[1] = OldCar[1] = config.Players[1].Car;
	}
	MusicVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Music]);
	SpeechVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Speech]);
	EngineVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Engine]);
	EffectsVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Effects]);
	Speakers = Options.Speakers;
	ControllerConfig = CurrentRace.Players[player].GetControllerConfig();

	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY) {
		AUDIOMGR->Pause();
		if (REPLAYMGR->Ended) {
			Popup->SetHeading("EndReplay");
			CanResume = false;
		} else {
			Popup->SetItem("ContinueReplay", item++, 0, MENU_CALLBACK(ContinueReplay), mcPopup::ITEM_BUTTON, NullCallback);
			CanResume = true;
		}
		Popup->SetItem("RestartReplay", item++, 0, MENU_CALLBACK(RestartReplay), mcPopup::ITEM_BUTTON, NullCallback);
	} else
		AUDIOMGR->StartReplay();

	if (GameMode == MODE_CAREER) {
		Displayf("adventure");
		if (RaceWon) {
			const char *car = RACEMGR->Race->FUN_004857f0(0);
			if (car && !stricmp("mauro", car))
				Popup->SetItem("ContinueCareerNewCar", item++, 0, MENU_CALLBACK(ContinueCareerNewCar), mcPopup::ITEM_BUTTON, NullCallback);
			else {
				if (car && UnlockedCar && stricmp("savo", car))
					Popup->SetItem("ContinueCareerNewCar", item++, 0, MENU_CALLBACK(ContinueCareerNewCar), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("ContinueCareer", item++, 0, MENU_CALLBACK(ContinueCareer), mcPopup::ITEM_BUTTON, NullCallback);
			}
		} else
			Popup->SetItem("RestartRace", item++, 0, MENU_CALLBACK(DoResetRace), mcPopup::ITEM_BUTTON, NullCallback);
	} else if (GameMode == MODE_1) {
		Displayf("aRCADE");
		if (NETMGR->IsActive()) {
			if (NETMGR->GetMyIndex() == 0) {
				Popup->SetItem(CurrentRace.RaceType == 0 ? "RestartCruise" : "RestartRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("NextRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_NEXT_RACE), mcPopup::ITEM_BUTTON, NullCallback);
				if (IsOnlyRace())
					Popup->Disable(item - 1);
			}
		} else if (CurrentRace.Unknown159) {
			if (!config.Unknown039)
				Popup->SetItem(CurrentRace.RaceType == 0 ? "RestartCruise" : "RestartRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
		} else {
			Popup->SetItem(CurrentRace.RaceType == 0 ? "RestartCruise" : "RestartRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("NextRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_NEXT_RACE), mcPopup::ITEM_BUTTON, NullCallback);
			if (IsOnlyRace())
				Popup->Disable(item - 1);
		}
	} else {
		Displayf("This is for cruises");
		if (!NETMGR->IsActive() || NETMGR->GetMyIndex() == 0)
			Popup->SetItem(CurrentRace.RaceType == 0 ? "RestartCruise" : "RestartRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
	}

	if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY && !CurrentRace.Unknown159)
		Popup->SetItem("InstantReplay", item++, 0, MENU_CALLBACK(InstantReplay), mcPopup::ITEM_BUTTON, NullCallback);
	if (GameMode != MODE_CAREER && GAMESTATE->State != mcGameStateBase::STATE_REPLAY) {
		Device = GetSelectedDevice();
		Popup->SetItem("CM_Options", item++, 0, MENU_CALLBACK1(OpenOptions, 0), mcPopup::ITEM_BUTTON, NullCallback);
		Popup->SetItem("CM_AudioOptions", item++, 0, MENU_CALLBACK1(OpenAudioOptions, 0), mcPopup::ITEM_BUTTON, NullCallback);
		if (!CurrentRace.Unknown159 && GAMESTATE->State != mcGameStateBase::STATE_REPLAY)
			Popup->SetItem("CM_ChangeVehicle", item++, 0, MENU_CALLBACK1(OpenCarMenu, 0), mcPopup::ITEM_BUTTON, NullCallback);
	}

	bool canChangeCar = true;
	int race;
	if (GameMode == MODE_CAREER && mcConfig::LookupRace(CurrentRace.City, CurrentRace.RaceName, race) &&
		CityData[CurrentRace.City].RaceInfo[race].Car != mcRaceInfo::ANY_CAR)
		canChangeCar = false;
	if (HasOnlyOneCar())
		canChangeCar = false;
	if (GameMode == MODE_CAREER && !RaceWon) {
		if (canChangeCar && GAMESTATE->State != mcGameStateBase::STATE_REPLAY)
			Popup->SetItem("CM_ChangeVehicle", item++, 0, MENU_CALLBACK1(OpenCarMenu, 0), mcPopup::ITEM_BUTTON, NullCallback);
		unsigned char hookman;
		if (PROGRESSMGR->GetHookman(hookman) && CityData[config.City].HookmanRaces[hookman].CruiseRace >= 0 &&
			GAMESTATE->State != mcGameStateBase::STATE_REPLAY)
			Popup->SetItem("StartCruise", item++, 0, MENU_CALLBACK(StartCruise), mcPopup::ITEM_BUTTON, NullCallback);
	}
	if (CurrentRace.Unknown039 && !CurrentRace.Unknown159)
		Popup->SetItem("GE_EXIT_TO_RE", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RACE_EDITOR), mcPopup::ITEM_BUTTON, NullCallback);
	if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY || GameMode != MODE_CAREER) {
		Popup->SetItem("GE_EXIT_TO_FE", item++, 0, MENU_CALLBACK1(Confirm, ACTION_FRONT_END), mcPopup::ITEM_BUTTON, NullCallback);
		Popup->SetItem("PM_Quit", item++, 0, MENU_CALLBACK1(Confirm, ACTION_QUIT), mcPopup::ITEM_BUTTON, NullCallback);
	}
	POPUPMGR->Open(Popup, true);
	PLAYERMGR->EnableInput(false, false);
	Popup->Unknown488 = false;
}

// 0x0047F820
void mcPauseMenu::Continue()
{
	ResetMenuPlace();
	if (NETMGR->IsActive()) {
		if (GAMESTATE->SimulationPaused) {
			NETMGR->SendResume();
			CloseAllBut(0);
		}
	} else if (GAMESTATE->SimulationPaused) {
		CloseAllBut(0);
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
		PLAYERMGR->EnableInput(true, true);
		if (RACESTATE->State == mcRaceState::STATE_RACING)
			PLAYERMGR->SetMode(0);
	}
	if (GAMESTATE->PausedLocally) {
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
		CloseAllBut(0);
		PLAYERMGR->EnableInput(true, true);
		if (RACESTATE->State == mcRaceState::STATE_RACING)
			PLAYERMGR->SetMode(0);
	}
	if (RACESTATE->State == mcRaceState::STATE_RACE_OVER)
		Open("Race Over");
}

// 0x0047F910
void mcPauseMenu::Reopen()
{
	mcRaceBase *race = RACEMGR->Race;
	switch (RACESTATE->State) {
	case mcRaceState::STATE_RACING:
		if (CurrentRace.Unknown159)
			OpenPause(CurrentRace.Unknown15C);
		else
			OpenPause(OptionsPopup->Player);
		break;
	case mcRaceState::STATE_FIRST_FINISHED:
		if (CurrentRace.Unknown159) {
			int player = CurrentRace.Unknown15C;
			if (race->Players[player].Finished) {
				race->Unknown98(true);
				GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
				PLAYERMGR->EnableInput(false, false);
			} else if (ControllerLost)
				OpenPause(player);
			else
				Continue();
		} else
			OpenPause(OptionsPopup->Player);
		break;
	case mcRaceState::STATE_ALL_FINISHED:
	case mcRaceState::STATE_RESULTS:
		if (CurrentRace.Unknown159)
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
		else
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
		PLAYERMGR->EnableInput(true, true);
		race->Unknown98(true);
		break;
	case mcRaceState::STATE_RACE_OVER:
		Open("Race Over");
		break;
	}
}

// 0x0047FA30
void mcPauseMenu::OpenControllerLost(int player)
{
	if (OptionsPopup->Kind == mcPopup::KIND_6)
		return;
	CloseAllBut(0);
	AUDIOMGR->Pause();
	OptionsPopup->Player = (signed char)player;
	OptionsPopup->Clear();
	OptionsPopup->Kind = mcPopup::KIND_CONTROLLER_LOST;
	OptionsPopup->SetHeading("PauseMenu");
	OptionsPopup->SetItem("CM_Controller_1_Disconnect", 0, 0, MENU_CALLBACK(Reopen), mcPopup::ITEM_BUTTON, NullCallback);
	OptionsPopup->Disable(0);
	POPUPMGR->Open(OptionsPopup, true);
	PLAYERMGR->EnableInput(false, false);
	OptionsPopup->Unknown488 = false;
	OptionsPopup->SelectFirst();
	ControllerLost = true;
}

// 0x0047FB40
void mcPauseMenu::AskRestart(int change)
{
	CarPopup->Clear();
	CarPopup->Flags = mcPopup::FLAG_RESTART;
	AUDIOMGR->Pause();
	char heading[20];
	if (change == CHANGED_CONTROLLER) {
		formatf(heading, sizeof(heading), "CM_ControlChange");
		CarPopup->SetItem("CM_RestartNewConfig", 0, 0, MENU_CALLBACK(RestartWithNewConfig), mcPopup::ITEM_BUTTON, NullCallback);
		CarPopup->SetItem("CM_ContinueSameConfig", 1, 0, MENU_CALLBACK(Continue), mcPopup::ITEM_BUTTON, NullCallback);
	} else if (change == CHANGED_CAR) {
		formatf(heading, sizeof(heading), "CM_CarChange");
		CarPopup->SetItem("CM_RestartNewCar", 0, 0, MENU_CALLBACK(RestartWithNewCar), mcPopup::ITEM_BUTTON, NullCallback);
		CarPopup->SetItem("CM_ContinueSameCar", 1, 0, MENU_CALLBACK(Continue), mcPopup::ITEM_BUTTON, NullCallback);
	} else {
		formatf(heading, sizeof(heading), "CM_ColorChange");
		CarPopup->SetItem("CM_RestartNewCar", 0, 0, MENU_CALLBACK(RestartWithNewCar), mcPopup::ITEM_BUTTON, NullCallback);
		CarPopup->SetItem("CM_ContinueSameCar", 1, 0, MENU_CALLBACK(Continue), mcPopup::ITEM_BUTTON, NullCallback);
	}
	if (Popup->Flags & mcPopup::FLAG_PAUSE)
		CarPopup->Player = (signed char)GetPlayer();
	else
		CarPopup->Player = 0;
	CarPopup->SetHeading(heading);
	POPUPMGR->Open(CarPopup, true);
	PLAYERMGR->EnableInput(false, false);
	CanResume = false;
	CarPopup->Unknown488 = false;
	CarPopup->SelectFirst();
}

// 0x0047FDA0
void mcPauseMenu::BackToPauseMenu()
{
	Options.SetVolume(mcVolumeGroup::Music, MusicVolume * 0.1f);
	Options.SetVolume(mcVolumeGroup::Effects, EffectsVolume * 0.1f);
	Options.SetVolume(mcVolumeGroup::Engine, EngineVolume * 0.1f);
	Options.SetVolume(mcVolumeGroup::Speech, SpeechVolume * 0.1f);
	if (ControllerConfig != CurrentRace.Players[GetPlayer()].GetControllerConfig())
		AskRestart(CHANGED_CONTROLLER);
	else if (Popup->Flags & mcPopup::FLAG_PAUSE)
		OpenPause(GetPlayer());
	else
		Open("Race Over");
}

// 0x0047FE60
void mcPauseMenu::CloseCarMenu()
{
	CloseCarPopup();
	BackToPauseMenu();
}

// 0x0047FE70
void mcPauseMenu::OpenCarMenu(int selected)
{
	if (selected < 0)
		selected = 0;
	mcRaceConfig config = CurrentRace;
	if (CurrentRace.Unknown159)
		CarPopup->Player = (signed char)CurrentRace.Unknown15C;
	else if (Popup->Flags & mcPopup::FLAG_PAUSE)
		CarPopup->Player = (signed char)GetPlayer();
	else
		CarPopup->Player = 0;
	Close();
	AUDIOMGR->Pause();
	CarPopup->Clear();
	CarPopup->Kind = mcPopup::KIND_2;
	CarPopup->Flags = mcPopup::FLAG_LEFT_RIGHT;
	CarPopup->SetHeading("CM_ChangeVehicle");
	if (NETMGR->IsActive()) {
		// OpenPause has a parameter, which it does not get here. The item cannot be used.
		CarPopup->SetItem("CM_InvalidNetworkOption", 0, 0, MENU_CALLBACK(OpenPause), mcPopup::ITEM_BUTTON, NullCallback);
		CarPopup->InputDisabled = true;
	} else {
		char name[80];
		char car[80];
		formatf(name, sizeof(name), "CM_Player_%d", CarPopup->Player + 1);
		CarPopup->SetItem(name, 0, 0, NullCallback, mcPopup::ITEM_BUTTON, NullCallback);
		CarPopup->Disable(0);
		formatf(car, sizeof(car), "CM_%s", CarNames[Car[0]]);
		CarPopup->SetItem(car, 1, 0, MENU_CALLBACK1(ChangeCar, 1), mcPopup::ITEM_VALUE, NullCallback);
		formatf(name, sizeof(name), "RO_CarColor_%d", CarColors[Car[0]][Paint[0]]);
		CarPopup->SetItem(name, 2, 0, MENU_CALLBACK2(ChangePaint, 1), mcPopup::ITEM_VALUE, NullCallback);
		int item = 3;
		if (!CarColors[Car[0]][Paint[0]])
			CarPopup->Disable(2);
		if (config.NumViews == 2) {
			formatf(name, sizeof(name), "CM_Player_%d", (CarPopup->Player == 0) + 1);
			CarPopup->SetItem(name, 3, 0, NullCallback, mcPopup::ITEM_BUTTON, NullCallback);
			CarPopup->Disable(3);
			formatf(car, sizeof(car), "CM_%s", CarNames[Car[1]]);	// nothing shows it
			formatf(name, sizeof(name), "RO_CarColor_%d", CarColors[Car[1]][Paint[1]]);
			CarPopup->SetItem(name, 4, 0, MENU_CALLBACK2(ChangeSecondPaint, 1), mcPopup::ITEM_BUTTON, NullCallback);
			item = 5;
			if (!CarColors[Car[1]][Paint[1]])
				CarPopup->Disable(4);
		}
		if (Car[0] != OldCar[0] || Paint[0] != OldPaint[0])
			CarPopup->SetItem("CM_RestartNewCar", item++, 0, MENU_CALLBACK(RestartWithNewCar), mcPopup::ITEM_BUTTON, NullCallback);
		else if (config.NumViews == 2 && (Car[1] != OldCar[1] || Paint[1] != OldPaint[1]))
			CarPopup->SetItem("CM_RestartNewCar", item++, 0, MENU_CALLBACK(RestartWithNewCar), mcPopup::ITEM_BUTTON, NullCallback);
		else {
			CarPopup->SetItem("CM_RestartNewCar", item++, 0, MENU_CALLBACK(RestartWithNewCar), mcPopup::ITEM_BUTTON, NullCallback);
			CarPopup->Disable(item - 1);
		}
		CarPopup->SetItem("BackToPauseMenu", item++, 0, MENU_CALLBACK(CloseCarMenu), mcPopup::ITEM_BUTTON, NullCallback);
	}
	CarPopup->SetBackCallback(MENU_CALLBACK(CloseCarMenu));
	POPUPMGR->Open(CarPopup, true);
	PLAYERMGR->EnableInput(false, false);
	CanResume = false;
	CarPopup->Unknown488 = false;
	CarPopup->Select((char)selected);
}

// 0x00480490
void mcPauseMenu::OpenPause(int player)
{
	if (NETMGR->IsActive() &&
		(NETMGR->GetStartingPhase() == mcNetManager::PHASE_LOADING_GAME || NETMGR->GetPhase() == mcNetManager::PHASE_LOADING_GAME))
		return;
	CloseAllBut(Popup);
	int item = 0;
	if (OptionsPopup->Kind == mcPopup::KIND_CONTROLLER_LOST) {
		if (ControllerLost) {
			OpenControllerLost(player);
			return;
		}
		OptionsPopup->Clear();
		Reopen();
		return;
	}

	Popup->Player = (signed char)player;
	Popup->Clear();
	Popup->Flags = mcPopup::FLAG_PAUSE;
	mcRaceConfig config = CurrentRace;
	mcPopup::UseModelTexture = false;
	Paint[0] = OldPaint[0] = config.Players[player].Paint;
	Car[0] = OldCar[0] = config.Players[player].Car;
	if (config.NumViews == 2) {
		Paint[1] = OldPaint[1] = config.Players[player == 0].Paint;
		Car[1] = OldCar[1] = config.Players[player == 0].Car;
	}
	MusicVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Music]);
	SpeechVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Speech]);
	EngineVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Engine]);
	EffectsVolume = ToMenuVolume(Options.VolumeSettings[mcVolumeGroup::Effects]);
	Speakers = Options.Speakers;
	Device = GetSelectedDevice();
	if (CurrentRace.Players[GetPlayer()].Unknown20 == -1)
		ControllerConfig = Options.ControllerConfig[0];
	else
		ControllerConfig = CurrentRace.Players[GetPlayer()].GetControllerConfig();

	char title[20];
	switch (GAMESTATE->State) {
	case mcGameStateBase::STATE_REPLAY:
		// The same text for both: the exe has the two calls as well.
		if (CurrentRace.NumPlayers > 1)
			formatf(title, sizeof(title), "Replay");
		else
			formatf(title, sizeof(title), "Replay");
		AUDIOMGR->Pause();
		Open(title);
		break;
	case mcGameStateBase::STATE_GAME:
		if (Unknown62)
			formatf(title, sizeof(title), "Race Over");
		else if (CurrentRace.NumPlayers > 1)
			formatf(title, sizeof(title), "Player%dPause", player + 1);
		else
			formatf(title, sizeof(title), "PauseMenu");
		if (!Unknown62)
			AUDIOMGR->Pause();
		else
			AUDIOMGR->StartReplay();
		Popup->SetHeading(title);
		if (NETMGR->IsActive()) {
			if (!Unknown62)
				Popup->SetItem("ContinueRace", item++, 0, MENU_CALLBACK(Continue), mcPopup::ITEM_BUTTON, NullCallback);
			if (NETMGR->GetMyIndex() == 0)
				Popup->SetItem("RestartRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
			if (NETMGR->GetMyIndex() == 0 && GameMode == MODE_1) {
				Popup->SetItem("NextRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_NEXT_RACE), mcPopup::ITEM_BUTTON, NullCallback);
				if (IsOnlyRace())
					Popup->Disable(item - 1);
			}
			Popup->SetItem("CM_Options", item++, 0, MENU_CALLBACK1(OpenOptions, 0), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("CM_AudioOptions", item++, 0, MENU_CALLBACK1(OpenAudioOptions, 0), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("GE_EXIT_TO_FE", item++, 0, MENU_CALLBACK1(Confirm, ACTION_FRONT_END), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("PM_Quit", item++, 0, MENU_CALLBACK1(Confirm, ACTION_QUIT), mcPopup::ITEM_BUTTON, NullCallback);
		} else {
			if (!Unknown62) {
				if (config.RaceType == 0)
					Popup->SetItem("ContinueCruise", item++, 0, MENU_CALLBACK(Continue), mcPopup::ITEM_BUTTON, NullCallback);
				else
					Popup->SetItem("ContinueRace", item++, 0, MENU_CALLBACK(Continue), mcPopup::ITEM_BUTTON, NullCallback);
			}
			bool cruise = config.RaceType == 0;
			if (!CurrentRace.Unknown159 || !config.Unknown039)
				Popup->SetItem(cruise ? "RestartCruise" : "RestartRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
			if (GameMode == MODE_1 && !CurrentRace.Unknown159) {
				Popup->SetItem("NextRace", item++, 0, MENU_CALLBACK1(Confirm, ACTION_NEXT_RACE), mcPopup::ITEM_BUTTON, NullCallback);
				if (IsOnlyRace())
					Popup->Disable(item - 1);
			}
			if (GAMESTATE->State != mcGameStateBase::STATE_REPLAY && !CurrentRace.Unknown159)
				Popup->SetItem("InstantReplay", item++, 0, MENU_CALLBACK(InstantReplay), mcPopup::ITEM_BUTTON, NullCallback);
			if (config.Unknown167) {
				if (!CurrentRace.Unknown159)
					Popup->SetItem("InstantReplay", item++, 0, MENU_CALLBACK(InstantReplay), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("Kill Race", item++, 0, MENU_CALLBACK(KillRace), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("Kill Conditions", item++, 0, MENU_CALLBACK(KillConditions), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("Kill Ambients", item++, 0, MENU_CALLBACK(KillAmbients), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("Kill City", item++, 0, MENU_CALLBACK(KillCity), mcPopup::ITEM_BUTTON, NullCallback);
				Popup->SetItem("Play Movie", item++, 0, MENU_CALLBACK(PlayMovie), mcPopup::ITEM_BUTTON, NullCallback);
			}
			Popup->SetItem("CM_Options", item++, 0, MENU_CALLBACK1(OpenOptions, 0), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("CM_AudioOptions", item++, 0, MENU_CALLBACK1(OpenAudioOptions, 0), mcPopup::ITEM_BUTTON, NullCallback);

			bool canChangeCar = true;
			int race;
			if (mcConfig::LookupRace(config.City, config.RaceName, race) && GameMode == MODE_CAREER &&
				CityData[config.City].RaceInfo[race].Car != mcRaceInfo::ANY_CAR)
				canChangeCar = false;
			if (HasOnlyOneCar())
				canChangeCar = false;
			if (!CurrentRace.Unknown159 && canChangeCar)
				Popup->SetItem("CM_ChangeVehicle", item++, 0, MENU_CALLBACK1(OpenCarMenu, 0), mcPopup::ITEM_BUTTON, NullCallback);
			if (GameMode == MODE_CAREER && config.RaceType != mcRaceConfig::TYPE_HOOKMEN && config.RaceType != mcRaceConfig::TYPE_FOLLOW) {
				unsigned char hookman;
				if (PROGRESSMGR->GetHookman(hookman) && CityData[config.City].HookmanRaces[hookman].CruiseRace >= 0)
					Popup->SetItem("StartCruise", item++, 0, MENU_CALLBACK(StartCruise), mcPopup::ITEM_BUTTON, NullCallback);
			}
			if (config.Unknown039 && !CurrentRace.Unknown159)
				Popup->SetItem("GE_EXIT_TO_RE", item++, 0, MENU_CALLBACK1(Confirm, ACTION_RACE_EDITOR), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("GE_EXIT_TO_FE", item++, 0, MENU_CALLBACK1(Confirm, ACTION_FRONT_END), mcPopup::ITEM_BUTTON, NullCallback);
			Popup->SetItem("PM_Quit", item++, 0, MENU_CALLBACK1(Confirm, ACTION_QUIT), mcPopup::ITEM_BUTTON, NullCallback);
			RACEMGR->Race->Unknown8C(Popup);
		}
		POPUPMGR->Open(Popup, true);
		PLAYERMGR->EnableInput(false, false);
		CanResume = !Unknown62;
		Popup->Unknown488 = false;
		Popup->SelectFirst();
		break;
	}
}

// 0x004813D0
void mcPauseMenu::CancelConfirm()
{
	ClosePopup(ConfirmPopup);
	if (HasAction() && RACESTATE->State == mcRaceState::STATE_RACE_OVER)
		Open("Race Over");
	else if (HasAction()) {
		if (CurrentRace.Unknown159)
			OpenPause(CurrentRace.Unknown15C);
		else
			OpenPause(GetPlayer());
	}
	Action = ACTION_NONE;
}

// 0x00481470
void mcPauseMenu::Confirm(int action)
{
	if (CurrentRace.Unknown159)
		ConfirmPopup->Player = (signed char)CurrentRace.Unknown15C;
	else
		ConfirmPopup->Player = (signed char)GetPlayer();
	Action = action;
	CanResume = false;
	ConfirmPopup->Clear();
	ConfirmPopup->SetHeading("PM_AreYouSure");
	ConfirmPopup->SetItem("Yes", 0, 0, MENU_CALLBACK(AcceptConfirm), mcPopup::ITEM_BUTTON, NullCallback);
	ConfirmPopup->SetItem("No", 1, 0, MENU_CALLBACK(CancelConfirm), mcPopup::ITEM_BUTTON, NullCallback);
	switch (action) {
	case ACTION_RESTART:
		if (!CurrentRace.Unknown159) {
			if (Popup)
				POPUPMGR->Close(Popup);
			DoResetRace();
			return;
		}
		[[fallthrough]];
	case ACTION_NEXT_RACE:
	case ACTION_FRONT_END:
	case ACTION_RACE_EDITOR:
	case ACTION_QUIT:
		if (Popup)
			POPUPMGR->Close(Popup);
		break;
	}
	ConfirmPopup->SetBackCallback(MENU_CALLBACK(CancelConfirm));
	POPUPMGR->Open(ConfirmPopup, true);
	ConfirmPopup->Select(1);
}

// 0x00481640
void mcPauseMenu::ContinueDisconnected()
{
	Disconnected = false;
	mcRaceBase *race = RACEMGR->Race;
	switch (RACESTATE->State) {
	case mcRaceState::STATE_RACING:
		Continue();
		break;
	case mcRaceState::STATE_FIRST_FINISHED: {
		int player = CurrentRace.Unknown15C;
		if (race->Players[player].Finished) {
			race->Unknown98(true);
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			PLAYERMGR->EnableInput(false, false);
		} else if (ControllerLost)
			OpenPause(player);
		else
			Continue();
		break;
	}
	case mcRaceState::STATE_ALL_FINISHED:
	case mcRaceState::STATE_RESULTS:
		GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
		PLAYERMGR->EnableInput(true, true);
		race->Unknown98(true);
		break;
	case mcRaceState::STATE_RACE_OVER:
		Open("Race Over");
		break;
	}
}

// 0x00481720
void mcPauseMenu::OpenDisconnected(int reason)
{
	AUDIOMGR->Pause();
	CloseAllBut(0);
	if (OptionsPopup->Kind == mcPopup::KIND_CONTROLLER_LOST) {
		if (ControllerLost) {
			OpenControllerLost(CurrentRace.Unknown15C);
			return;
		}
		OptionsPopup->Clear();
	}
	Popup->Player = (signed char)CurrentRace.Unknown15C;
	ControllerConfig = CurrentRace.Players[CurrentRace.Unknown15C].GetControllerConfig();
	Popup->Clear();
	Popup->Flags = mcPopup::FLAG_PAUSE;
	mcPopup::UseModelTexture = false;
	switch (reason) {
	case 1:
		Popup->SetHeading("PM_Host_Quit");
		break;
	case 10:
		Popup->SetHeading("PM_Ejected");
		break;
	case 11:
		Popup->SetHeading("PM_Connection_Lost");
		break;
	default:
		Popup->SetHeading("PM_Disconnected");
		break;
	}
	Popup->SetItem("ContinueRace", 0, 0, MENU_CALLBACK(ContinueDisconnected), mcPopup::ITEM_BUTTON, NullCallback);
	Popup->SetItem("RestartRace", 1, 0, MENU_CALLBACK1(Confirm, ACTION_RESTART), mcPopup::ITEM_BUTTON, NullCallback);
	Popup->SetItem("GE_EXIT_TO_FE", 2, 0, MENU_CALLBACK1(Confirm, ACTION_FRONT_END), mcPopup::ITEM_BUTTON, NullCallback);
	Popup->SetItem("PM_Quit", 3, 0, MENU_CALLBACK1(Confirm, ACTION_QUIT), mcPopup::ITEM_BUTTON, NullCallback);
	POPUPMGR->Open(Popup, true);
	PLAYERMGR->EnableInput(false, false);
	CanResume = false;
	Disconnected = true;
	Popup->Unknown488 = false;
	Popup->SelectFirst();
}
