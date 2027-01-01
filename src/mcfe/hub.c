// The file name and mcFeHUB::QuitFeToGame are in the exe. The other names are ours, see the header.
#include "mcfe/hub.h"
#include "mcfe/background.h"
#include "mcfe/cheatcodes.h"
#include "mcfe/controllerconfig.h"
#include "mcfe/credits.h"
#include "mcfe/flare.h"
#include "mcfe/helppopup.h"
#include "mcfe/hostselectscreen.h"
#include "mcfe/internet.h"
#include "mcfe/languageselect.h"
#include "mcfe/logoscroll.h"
#include "mcfe/mainmenu.h"
#include "mcfe/memcard.h"
#include "mcfe/names.h"
#include "mcfe/netcustomsettings.h"
#include "mcfe/neterrormessage.h"
#include "mcfe/networkloginscreen.h"
#include "mcfe/networkwaitforplayersscreen.h"
#include "mcfe/quickmatchscreen.h"
#include "mcfe/raceoptions.h"
#include "mcfe/savegameselect.h"
#include "mcfe/smoke.h"
#include "mcfe/titlescreen.h"
#include "mcfe/usernames.h"
#include "core/output.h"
#include "data/args.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "input/pad.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "mcgame/playercamera.h"
#include "mcgame/progressmanager.h"
#include "mcraceed/raceeditor.h"
#include "mcui/asyncio.h"
#include "mcui/mouse.h"
#include "snd_control/bank.h"
#include "ui/base.h"
#include "ui/variable.h"
#include "ui/windowedrendering.h"

#include <algorithm>
#include "vector/mathutil.h"


int FUN_004af3a0();                                      // always 0; probably the language of a console

int mcFEHub::FilterRaceIndex;
int mcFEHub::FilterTimeOfDay;
int mcFEHub::FilterTeamMode;
int mcFEHub::FilterAllowedCars;
int mcFEHub::LANRole;
char mcFEHub::FilterHostName[16];
bool mcFEHub::HasPassword;
int mcFEHub::FilterRaceHookmen;
int mcFEHub::FilterCity;
int mcFEHub::FilterPowerUpsMode;
int mcFEHub::FilterWeather;
int mcFEHub::FilterRaceType;
int mcFEHub::NetworkType;
int mcFEHub::InternetRole;
mcFEHub *HUB;                                            // 0x006957A8
bool mcFEHub::Unknown6957AC;
bool KeepConditions;
gfxTexture *mcFEHub::MouseTexture;

static bool FirstStart = true;                           // 0x00662343, the front end comes up for the first time
static bool LanguageAsked;                               // 0x006957B4

// 0x00419E70
bool mcFEHub::IsNetworkOpen()
{
	return netIO::State == netIO::STATE_OPEN;
}

// 0x00419E80
void mcFEHub::SetUnknown6957AC(bool value)
{
	Unknown6957AC = value;
}

// 0x00419E90
void mcFEHub::ClearUnknown52()
{
	Unknown52 = false;
}

// 0x00419EA0
void mcFEHub::ResetOptions()
{
	NetworkType = NETWORK_INTERNET;
	InternetRole = mcFeInternet::Initialized ? 3 : 0;
	LANRole = 1;
	HasPassword = false;
	KeepConditions = false;
	FilterCity = -1;
	FilterRaceType = -1;
	FilterRaceHookmen = -1;
	FilterRaceIndex = -1;
	FilterTimeOfDay = -1;
	FilterWeather = -1;
	FilterTeamMode = -1;
	FilterPowerUpsMode = -1;
	FilterAllowedCars = 0;
	FilterHostName[0] = 0;
}

// 0x00419F10
int mcFEHub::FindFreePad(int count)
{
	for (int i = 0; i < count; i++) {
		if (!ioPad::GetPad(i).IsConnected())
			return i;
	}
	return -1;
}

// 0x00419F40
void mcFEHub::SetGameMode()
{
	GameMode = Widgets->ArcadeRaceType->GetInteger() != 4;
}

// 0x00419F60
void mcFEHub::SetOpponents()
{
	mcFEHubWidgets *widgets = Widgets;
	int car1 = widgets->AIVehicle1->GetInteger();
	int car2 = widgets->AIVehicle2->GetInteger();
	int teams = widgets->TeamMode->GetInteger();
	bool network = widgets->MainSelection->GetInteger() == SELECTION_NETWORK;
	int count;
	NextRace.Teams = teams;
	if (!teams)
		count = widgets->NumAIPlayers->GetInteger();
	else
		count = widgets->NumPlayersPerTeam->GetInteger() * 2 - widgets->NumberOfPlayers->GetInteger();
	NextRace.MaxOpponents = count;
	NextRace.NumDrops = widgets->CaptureLimit->GetInteger();
	NextRace.TimeLimit = widgets->TimeLimit->GetInteger();
	NextRace.Unknown02C = widgets->HeavyFlag->GetInteger() != 0;
	if (count <= 1)
		car2 = car1;
	if (!network) {
		int players = NextRace.NumPlayers;
		if (teams == 1) {
			// The cars of the first team, then those of the second.
			for (int i = 0; i < count; i++)
				NextRace.FUN_0053ac90(i, i + players < (players + count) / 2 ? car1 : car2);
		} else if (players % 2 == 0) {
			for (int i = 0; i < count; i++)
				NextRace.FUN_0053ac90(i, i % 2 == 0 ? car1 : car2);
		} else {
			for (int i = 0; i < count; i++)
				NextRace.FUN_0053ac90(i, i % 2 == 0 ? car2 : car1);
		}
	}
}

// 0x0041A110
void mcFEHub::SetDevOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	NextRace.Unknown164 = widgets->DevPeds->GetInteger() != 0;
	NextRace.Unknown161 = widgets->DevProps->GetInteger() != 0;
	NextRace.Unknown162 = widgets->DevTraffic->GetInteger() != 0;
	NextRace.Unknown163 = widgets->DevAI->GetInteger() != 0;
	NextRace.UseCpvs = widgets->DevCPVs->GetInteger() != 0;
	NextRace.UseResources = widgets->DevResources->GetInteger() != 0;
	NextRace.Unknown167 = widgets->DevMenus->GetInteger() != 0;
	DevPeds = widgets->DevPeds->GetInteger() != 0;
	DevProps = widgets->DevProps->GetInteger() != 0;
	DevTraffic = widgets->DevTraffic->GetInteger() != 0;
	DevAI = widgets->DevAI->GetInteger() != 0;
	DevCpvs = widgets->DevCPVs->GetInteger() != 0;
}

// 0x0041A220
void mcFEHub::HostLanGame()
{
	USES_UNICODE;
	const wchar_t *name = Options.UserName;
	if (!wcslen(name)) {
		if (strlen(Options.PlayerName))
			name = UNICODE_COPY(Options.PlayerName);
		else
			name = UNICODE_COPY("LAN Host");
	}
	int maxPlayers = Widgets->NetworkNumberOfPlayers->GetInteger();
	NETMGR->SetPublicIP(0);
	NETMGR->SetRanked(false);
	NETMGR->Host(name, maxPlayers, 0, 0, 0);
	NETMGR->SetPhase(1);
	NETMGR->AnswersQueries = true;
	LanGameHosted();
}

// 0x0041A300
void mcFEHub::ShowOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	widgets->MainMenu->SelectFromVariables();
	widgets->NetCustomSettings->SelectFromVariables();
	widgets->ControllerConfig->SelectFromVariables();
}

// 0x0041A320
void mcFEHub::ReadOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	NetworkType = widgets->NetworkType->GetInteger();
	InternetRole = widgets->InternetRole->GetInteger();
	LANRole = widgets->LANRole->GetInteger();
	HasPassword = widgets->EntryType->GetInteger() == 2;
	KeepConditions = widgets->IsRaceCustomized->GetInteger() != 0;
	FilterCity = widgets->FilterCity->GetInteger();
	FilterRaceType = widgets->FilterRaceType->GetInteger();
	if (FilterRaceType == mcRaceConfig::TYPE_HOOKMEN)
		FilterRaceIndex = widgets->FilterRaceIndex->GetInteger();
	else
		FilterRaceIndex = -1;
	FilterRaceHookmen = widgets->FilterRaceHookmen->GetInteger();
	FilterTimeOfDay = widgets->FilterTimeOfDay->GetInteger();
	FilterWeather = widgets->FilterWeather->GetInteger();
	FilterTeamMode = widgets->FilterTeamMode->GetInteger();
	FilterPowerUpsMode = widgets->FilterPowerUpsMode->GetInteger();
	FilterAllowedCars = widgets->FilterAllowedCars->GetInteger();
	formatf(FilterHostName, sizeof(FilterHostName), "%s", widgets->FilterHostName->GetString());
}

// 0x0041A450
void mcFEHub::WriteOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	widgets->NetworkType->SetInteger(NetworkType);
	widgets->InternetRole->SetInteger(InternetRole);
	widgets->LANRole->SetInteger(LANRole);
	int entryType = 1;
	if (HasPassword)
		entryType = 2;
	widgets->EntryType->SetInteger(entryType);
	widgets->IsRaceCustomized->SetInteger(KeepConditions);
	widgets->FilterCity->SetInteger(FilterCity);
	widgets->FilterRaceType->SetInteger(FilterRaceType);
	widgets->FilterRaceHookmen->SetInteger(FilterRaceHookmen);
	widgets->FilterRaceIndex->SetInteger(FilterRaceIndex);
	widgets->FilterTimeOfDay->SetInteger(FilterTimeOfDay);
	widgets->FilterWeather->SetInteger(FilterWeather);
	widgets->FilterTeamMode->SetInteger(FilterTeamMode);
	widgets->FilterPowerUpsMode->SetInteger(FilterPowerUpsMode);
	widgets->FilterAllowedCars->SetInteger(FilterAllowedCars);
	widgets->FilterHostName->SetString(FilterHostName);
}

// 0x0041A570
void mcFEHub::UpdateLocks()
{
	Widgets->MainMenu->UpdateLocks();
	Widgets->RaceOptions->UpdateLocks();
}

// 0x0041A590
void mcFEHub::SelectHookman(int city, int race)
{
	int hookman;
	if (mcConfig::FindHookman(city, race, hookman))
		Widgets->RaceHookmen->SetInteger((city << 16) + hookman);
}


// 0x0041A5D0
void mcFEHub::CreateMatch()
{
	mcFEHubWidgets *widgets = Widgets;
	int hook = -1;
	int race = -1;
	int team = -1;
	int timeOfDay = 1;
	int weather = 0;
	int powerups = 0;
	int cars = mcFeInternet::CARS_ALL;
	HasPassword = false;
	KeepConditions = widgets->IsRaceCustomized->GetInteger() != 0;
	int type = widgets->ArcadeRaceType->GetInteger();
	if (type == 3) {
		team = 0;
		switch (widgets->BattleMode->GetInteger()) {
			case mcRaceConfig::TYPE_CTF:
				type = 5;
				break;
			case mcRaceConfig::TYPE_DETONATE:
				type = 6;
				break;
		}
		race = widgets->Race->GetInteger();
		powerups = 1;
	}
	if (type == 1) {
		race = widgets->Race->GetInteger();
		hook = widgets->RaceHookmen->GetInteger();
	} else if (type == 0) {
		race = widgets->Race->GetInteger();
	}
	if (KeepConditions) {
		cars = widgets->AllowedCars->GetInteger();
		team = widgets->TeamMode->GetInteger();
		timeOfDay = widgets->TimeOfDay->GetInteger();
		weather = widgets->Weather->GetInteger();
		powerups = widgets->PowerUpsMode->GetInteger();
		HasPassword = widgets->EntryType->GetInteger() == 2;
	}
	NextRace.AllowedCars = cars;
	mcFeInternet::CreateMatch(widgets->City->GetInteger(), type, hook, race, team, timeOfDay, weather, powerups, cars, HasPassword,
		widgets->NetworkNumberOfPlayers->GetInteger());
}

// 0x0041A750
bool mcFEHub::IsHost()
{
	mcFEHubWidgets *widgets = Widgets;
	bool host = false;
	if (widgets->MainSelection->GetInteger() == SELECTION_NETWORK) {
		if (widgets->NetworkType->GetInteger() == NETWORK_LAN && widgets->LANRole->GetInteger() == 0)
			host = true;
		if (widgets->NetworkType->GetInteger() == NETWORK_INTERNET && widgets->InternetRole->GetInteger() == 2)
			host = true;
	}
	return host;
}

// 0x0041A7B0
void mcFEHub::SetWindow(uiRef<uiWindowedRendering> window)
{
	int screenWidth = gfxPipeline::m_iWidth;
	int screenHeight = gfxPipeline::m_iHeight;
	int textureWidth, textureHeight;
	int width, height;
	int offset = 0;
	if (datArgParser::Get("hiresui")) {
		textureWidth = 1024;
		textureHeight = 768;
	} else {
		textureWidth = 640;
		textureHeight = 480;
	}
	// As large as it fits with the shape of a television, but with a border if there is room.
	if (screenWidth * 3 < screenHeight * 4) {
		width = screenWidth;
		height = screenWidth * 3 / 4;
	} else {
		height = screenHeight;
		width = screenHeight * 4 / 3;
	}
	if (screenWidth >= 800 && screenHeight >= 600) {
		width = (int)(width * 0.8f);
		height = (int)(height * 0.8f);
		offset = 32;
	}
	window->SetTextureSize(textureWidth, textureHeight);
	window->SetSize(width, height);
	window->SetPosition((screenWidth - width) / 2, (screenHeight - height) / 2 + offset);
}

// 0x0041A990
void mcFEHub::Draw()
{
	gfxPipeline::SetViewport(gfxPipeline::VP);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxPipeline::Clear(3, 0xff000000, 1.0f, 0);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	Base->DrawIfUpdated();
	if (MouseTexture) {
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetColorWrite(true, false);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetTexture(MouseTexture);
		int x = ioMouse::GetPixelX();
		int y = ioMouse::GetPixelY();
		uiRef<mcFeColors> colors = HUB->GetColors();
		Vector4 color;
		color = colors->GetColor(mcFeColors::CentralMenuNextToCursor, true);
		gfxDrawRect(x, y, x + MouseTexture->Width, y + MouseTexture->Height, 0, MouseTexture->Height, MouseTexture->Width, 0,
			PackColor(color.x, color.y, color.z, 1.0f), 0, 0, 0);
	}
}

// 0x0041AAD0
void mcFEHub::CreateVariables()
{
	mcFEHubWidgets *widgets = Widgets;
#line 1351
	widgets->MainSelection = NEW uiVariable(mcFeNames::MainSelectionVar, 1, 0);
	widgets->NumberOfPlayers = NEW uiVariable(mcFeNames::NumberOfPlayersVar, 1, 0);
	widgets->NetworkNumberOfPlayers = NEW uiVariable(mcFeNames::NetworkNumberOfPlayersVar, 1, 0);
	widgets->VehiclePlayer1 = NEW uiVariable(mcFeNames::Player1Car, 1, 0);
	widgets->VehiclePlayer2 = NEW uiVariable(mcFeNames::VehiclePlayer2Var, 1, 0);
	widgets->VehicleColorPlayer1 = NEW uiVariable(mcFeNames::Player1Paint, 1, 0);
	widgets->VehicleColorPlayer2 = NEW uiVariable(mcFeNames::VehicleColorPlayer2Var, 1, 0);
#line 1364
	widgets->City = NEW uiVariable(mcFeNames::CityVar, 1, 0);
	widgets->Race = NEW uiVariable(mcFeNames::RaceVar, 1, 0);
	widgets->RaceHookmen = NEW uiVariable(mcFeNames::RaceHookmenVar, 1, 0);
	widgets->ArcadeRaceType = NEW uiVariable(mcFeNames::ArcadeRaceTypeVar, 1, 0);
	widgets->RaceEditorRace = NEW uiVariable(mcFeNames::RaceEditorRaceVar, 1, 0);
	widgets->BattleMode = NEW uiVariable(mcFeNames::BattleModeVar, 1, 0);
	widgets->AllowedCars = NEW uiVariable(mcFeNames::AllowedCarsVar, 1, 0);
	widgets->IsRaceCustomized = NEW uiVariable(mcFeNames::IsRaceCustomizedVar, 1, 0);
#line 1378
	widgets->NetworkType = NEW uiVariable(mcFeNames::NetworkTypeVar, 1, 0);
	widgets->LANRole = NEW uiVariable(mcFeNames::LANRoleVar, 1, 0);
	widgets->InternetRole = NEW uiVariable(mcFeNames::InternetRoleVar, 1, 0);
	widgets->NetworkLogin = NEW uiVariable(mcFeNames::NetworkLoginVar, 1, 0);
	widgets->NetworkConfig = NEW uiVariable(mcFeNames::NetworkConfigVar, 1, 0);
#line 1385
	widgets->FilterCity = NEW uiVariable(mcFeNames::FilterCityVar, 1, 0);
	widgets->FilterRaceType = NEW uiVariable(mcFeNames::FilterRaceTypeVar, 1, 0);
	widgets->FilterTimeOfDay = NEW uiVariable(mcFeNames::FilterTimeOfDayVar, 1, 0);
	widgets->FilterWeather = NEW uiVariable(mcFeNames::FilterWeatherVar, 1, 0);
	widgets->FilterTeamMode = NEW uiVariable(mcFeNames::FilterTeamModeVar, 1, 0);
	widgets->FilterPowerUpsMode = NEW uiVariable(mcFeNames::FilterPowerUpsModeVar, 1, 0);
	widgets->FilterAllowedCars = NEW uiVariable(mcFeNames::FilterAllowedCarsVar, 1, 0);
	widgets->FilterRaceHookmen = NEW uiVariable(mcFeNames::FilterRaceHookmenVar, 1, 0);
	widgets->FilterRaceIndex = NEW uiVariable(mcFeNames::FilterRaceIndexVar, 1, 0);
	widgets->FilterHostName = NEW uiVariable(mcFeNames::FilterHostNameVar, sizeof(FilterHostName), 0);
#line 1409
	widgets->VoiceVolume = NEW uiVariable(mcFeNames::VoiceVolumeVar, 1, 0);
	widgets->MusicVolume = NEW uiVariable(mcFeNames::MusicVolumeVar, 1, 0);
	widgets->SfxVolume = NEW uiVariable(mcFeNames::SfxVolumeVar, 1, 0);
	widgets->PlayerVehicleVolume = NEW uiVariable(mcFeNames::PlayerVehicleVolumeVar, 1, 0);
	widgets->StereoMono = NEW uiVariable(mcFeNames::StereoMonoVar, 1, 0);
#line 1415
	widgets->EntryType = NEW uiVariable(mcFeNames::EntryTypeVar, 1, 0);
#line 1419
	widgets->TimeOfDay = NEW uiVariable(mcFeNames::TimeOfDayVar, 1, 0);
	widgets->Weather = NEW uiVariable(mcFeNames::WeatherVar, 1, 0);
	widgets->Traffic = NEW uiVariable(mcFeNames::TrafficVar, 1, 0);
	widgets->Pedestrians = NEW uiVariable(mcFeNames::PedestriansVar, 1, 0);
	widgets->Cops = NEW uiVariable(mcFeNames::CopsVar, 1, 0);
#line 1425
	widgets->PowerUpsMode = NEW uiVariable(mcFeNames::PowerUpsModeVar, 1, 0);
#line 1427
	widgets->AIOpponentsOnOff = NEW uiVariable(mcFeNames::AIOpponentsOnOffVar, 1, 0);
	widgets->AIVehicle1 = NEW uiVariable(mcFeNames::AIVehicle1Var, 1, 0);
	widgets->AIVehicle2 = NEW uiVariable(mcFeNames::AIVehicle2Var, 1, 0);
	widgets->NumPlayersPerTeam = NEW uiVariable(mcFeNames::NumPlayersPerTeamVar, 1, 0);
	widgets->NumAIPlayers = NEW uiVariable(mcFeNames::NumAIPlayersVar, 1, 0);
	widgets->TeamMode = NEW uiVariable(mcFeNames::TeamModeVar, 1, 0);
	widgets->TimeLimit = NEW uiVariable(mcFeNames::TimeLimitVar, 1, 0);
	widgets->CaptureLimit = NEW uiVariable(mcFeNames::CaptureLimitVar, 1, 0);
	widgets->HeavyFlag = NEW uiVariable(mcFeNames::HeavyFlagVar, 1, 0);
#line 1438
	widgets->DevPeds = NEW uiVariable(mcFeNames::DevPedsVar, 1, 0);
	widgets->DevProps = NEW uiVariable(mcFeNames::DevPropsVar, 1, 0);
	widgets->DevTraffic = NEW uiVariable(mcFeNames::DevTrafficVar, 1, 0);
	widgets->DevAI = NEW uiVariable(mcFeNames::DevAIVar, 1, 0);
	widgets->DevCPVs = NEW uiVariable(mcFeNames::DevCPVsVar, 1, 0);
	widgets->DevResources = NEW uiVariable(mcFeNames::DevResourcesVar, 1, 0);
	widgets->DevMenus = NEW uiVariable(mcFeNames::DevMenusVar, 1, 0);
}
// 0x0041C630
void mcFEHub::SetNetworkViews()
{
	for (int i = 0; i < NextRace.NumPlayers; i++) {
		if (i == NETMGR->GetMyIndex()) {
			NextRace.Players[i].View = 0;
			NextRace.Players[i].Unknown20 = 0;
		} else {
			NextRace.Players[i].View = -1;
			NextRace.Players[i].Unknown20 = -1;
		}
	}
	NextRace.NumViews = 1;
	NextRace.Layout = 0;
	NextRace.Unknown163 = false;
	if (IsHost())
		SetGameMode();
	PROGRESSMGR->ResetState();
	GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
}

// 0x0041C6C0
void mcFEHub::SetConditions()
{
	mcFEHubWidgets *widgets = Widgets;
	bool network = widgets->MainSelection->GetInteger() == SELECTION_NETWORK;
	if (widgets->IsRaceCustomized->GetInteger() == 1 && (!network || IsHost())) {
		NextRace.TimeOfDay = widgets->TimeOfDay->GetInteger();
		NextRace.Weather = widgets->Weather->GetInteger();
		NextRace.AmbientDensity = widgets->Traffic->GetInteger();
		NextRace.PedestrianDensity = widgets->Pedestrians->GetInteger();
		if (widgets->Traffic->GetInteger() == 0)
			NextRace.Unknown162 = false;
		if (widgets->Pedestrians->GetInteger() == 0)
			NextRace.Unknown164 = false;
		NextRace.Cops = widgets->Cops->GetInteger();
		NextRace.WeaponMode = widgets->PowerUpsMode->GetInteger();
		NextRace.TimeLimit = widgets->TimeLimit->GetInteger();
		NextRace.AllowedCars = widgets->AllowedCars->GetInteger();
		if (widgets->ArcadeRaceType->GetInteger() != ARCADE_BATTLE) {
			if (widgets->AIOpponentsOnOff->GetInteger() != 0) {
				NextRace.Unknown163 = true;
				NextRace.MaxOpponents = 100;
			} else {
				NextRace.Unknown163 = false;
				NextRace.MaxOpponents = 0;
			}
		}
		if (network) {
			NextRace.Unknown163 = false;
			NextRace.MaxOpponents = 0;
		}
		KeepConditions = true;
	} else {
		KeepConditions = false;
	}
}

// 0x0041C820
void mcFEHub::SetupRace()
{
	mcFEHubWidgets *widgets = Widgets;
	int selection = widgets->MainSelection->GetInteger();
	NextRace.NumPlayers = 1;
	NextRace.NumViews = 1;
	NextRace.Layout = 0;
	NextRace.Players[0].SetCar(widgets->VehiclePlayer1->GetInteger());
	NextRace.Players[0].Paint = widgets->VehicleColorPlayer1->GetInteger();
	NextRace.Players[0].Unknown20 = 0;
	NextRace.Players[1].SetCar(widgets->VehiclePlayer2->GetInteger());
	NextRace.Players[1].Paint = widgets->VehicleColorPlayer2->GetInteger();
	NextRace.Players[1].Unknown20 = 1;
	CameraChoices[0].Set(Options.Camera[0]);
	NextRace.Unknown159 = false;
	NextRace.Unknown15C = -1;
	NextRace.Unknown039 = false;
	if ((selection == SELECTION_ARCADE || selection == SELECTION_NETWORK) && widgets->ArcadeRaceType->GetInteger() == ARCADE_BATTLE)
		NextRace.WeaponMode = 1;
	else
		NextRace.WeaponMode = 0;
	NextRace.Teams = 0;
	NextRace.NumDrops = 3;
	NextRace.Unknown02C = true;
	NextRace.TimeLimit = 10;
	int i;
	for (i = 0; i < mcRaceConfig::MaxPlayers; i++)
		NextRace.Players[i].Team = 0;
	NextRace.Cops = 1;
	NextRace.AllowedCars = 0;
	NextRace.AmbientDensity = 4;
	NextRace.PedestrianDensity = 4;
	NextRace.Unknown162 = true;
	NextRace.Unknown164 = true;
	NextRace.MaxOpponents = 100;
	NextRace.Unknown163 = true;
	for (i = 0; i < 11; i++)
		NextRace.FUN_0053ac90(i, 33);
	if ((selection == SELECTION_ARCADE || selection == SELECTION_NETWORK) && widgets->ArcadeRaceType->GetInteger() == ARCADE_ROAM)
		NextRace.Unknown158 = false;
	else
		NextRace.Unknown158 = true;
	NextRace.SetLoadingScreen("");
	SetDevOptions();
}

// 0x0041C9C0
void mcFEHub::HostInternetGame()
{
	USES_UNICODE;
	int maxPlayers = Widgets->NetworkNumberOfPlayers->GetInteger();
	const wchar_t *name = Options.UserName;
	if (!wcslen(name))
		name = UNICODE_COPY("Internet Host");
	wchar_t hostName[200];
	wcscpy(hostName, name);
	NETMGR->SetPublicIP(mcFeInternet::GetPublicIP());
	NETMGR->SetRanked(true);
	NETMGR->Host(name, maxPlayers, 0, 0, 0);
	NETMGR->AnswersQueries = false;
	NETMGR->SetPhase(1);
	CreateMatch();
}


// 0x0041CA80
void mcFEHub::WriteSettings()
{
	mcFEHubWidgets *widgets = Widgets;
	WriteOptions();
	widgets->City->SetInteger(NextRace.City);
	widgets->NumberOfPlayers->SetInteger(Clamp(NextRace.NumPlayers, 0, 1));
	widgets->NetworkNumberOfPlayers->SetInteger(NextRace.NumPlayers);
	widgets->RaceEditorRace->SetInteger(EditorRaceIndex % mcEditorRaces::RacesPerCity);
	widgets->IsRaceCustomized->SetInteger(KeepConditions ? 1 : 0);
	widgets->VoiceVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Speech] + 0.3f));
	widgets->SfxVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Effects] + 0.3f));
	widgets->PlayerVehicleVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Engine] + 0.3f));
	widgets->MusicVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Music] + 0.3f));
	const char *driver = PCOptions.GetAudioDriver();
	widgets->StereoMono->SetInteger(AUDIOMGR->FindDevice(0, driver));
	widgets->TimeOfDay->SetInteger(NextRace.TimeOfDay);
	widgets->Weather->SetInteger(NextRace.Weather);
	widgets->Traffic->SetInteger(NextRace.AmbientDensity);
	widgets->Pedestrians->SetInteger(NextRace.PedestrianDensity);
	widgets->Cops->SetInteger(NextRace.Cops);
	widgets->PowerUpsMode->SetInteger(NextRace.WeaponMode);
	widgets->AllowedCars->SetInteger(NextRace.AllowedCars);
	widgets->TimeLimit->SetInteger(NextRace.TimeLimit);
	widgets->AIOpponentsOnOff->SetInteger(NextRace.Unknown163);
	widgets->TeamMode->SetInteger(NextRace.Teams);
	widgets->DevPeds->SetInteger(DevPeds);
	widgets->DevProps->SetInteger(DevProps);
	widgets->DevTraffic->SetInteger(DevTraffic);
	widgets->DevAI->SetInteger(DevAI);
	widgets->DevCPVs->SetInteger(DevCpvs);
	widgets->DevResources->SetInteger(NextRace.UseResources);
	widgets->DevMenus->SetInteger(NextRace.Unknown167);
}

// 0x0041CCF0
void mcFEHub::UpdateWindow()
{
	mcFEHubWidgets *widgets = Widgets;
	SetWindow(widgets->WindowMaster);
	widgets->Background->SetWindow(widgets->WindowMaster->GetX(), widgets->WindowMaster->GetY(), widgets->WindowMaster->GetWidth(),
		widgets->WindowMaster->GetHeight());
	ioMouse::SetScreenSize(gfxPipeline::m_iWidth, gfxPipeline::m_iHeight);
	gfxPipeline::OrthoVP->SetWindow(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0.0f, 1.0f);
	gfxPipeline::VP->SetWindow(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0.0f, 1.0f);
	gfxPipeline::VP->SetScreenOrtho();
}

// 0x0041CF50
void mcFEHub::Shutdown()
{
	if (MouseTexture) {
		gfxReleaseTexture(MouseTexture);
		MouseTexture = 0;
	}
	Widgets = 0;
	Base = 0;
	BANKMGR->Unload("ui");
}

// 0x0041CFB0
uiRef<uiWidget> mcFEHub::GetScreen(int screen)
{
	mcFEHubWidgets *widgets = Widgets;
	uiRef<uiWidget> widget;
	switch (screen) {
		case ScreenTitle:
			widget = widgets->TitleScreen;
			break;
		case ScreenGameCredits:
			widget = widgets->GameCredits;
			break;
		case ScreenCheatCodes:
			widget = widgets->CheatCodes;
			break;
		case ScreenLanguageSelect:
			widget = widgets->LanguageSelect;
			break;
		case ScreenSavegameSelect:
			widget = widgets->SavegameSelect;
			break;
		case ScreenMainMenu:
			widget = widgets->MainMenu;
			break;
		case ScreenRaceOptions:
			widget = widgets->RaceOptions;
			break;
		case ScreenWaitForPlayers:
			widget = widgets->WaitForPlayers;
			break;
		case ScreenHostSelect:
			widget = widgets->HostSelect;
			break;
		case ScreenControllerConfig:
			widget = widgets->ControllerConfig;
			break;
		case ScreenQuickMatch:
			widget = widgets->QuickMatch;
			break;
		case ScreenNetworkLogin:
			widget = widgets->NetworkLoginScreen;
			break;
		case ScreenNetCustomSettings:
			widget = widgets->NetCustomSettings;
			break;
		case ScreenUserNames:
			widget = widgets->UserNames;
			break;
		case ScreenNetErrorMessage:
			widget = widgets->NetErrorMessage;
			break;
		case ScreenHelpPopup:
			widget = widgets->HelpPopup;
			break;
		case ScreenMemCard:
			widget = widgets->MemCard;
			break;
	}
	return widget;
}

// 0x0041D160
void mcFEHub::StartRaceEditor()
{
	int city = Widgets->City->GetInteger();
	NextRace.City = city;
	SelectEditorRace(Widgets->RaceEditorRace->GetInteger() + city * mcEditorRaces::RacesPerCity);
	NextRace.SetRaceName("");
	SetupRace();
	NextRace.Unknown039 = true;
	GameMode = MODE_RACE_EDITOR;
	KeepConditions = false;
	GAMESTATE->Post(mcGameStateBase::REQUEST_RACE_EDITOR);
}

// 0x0041D1E0
void mcFEHub::SetupCareerRace()
{
	SetupRace();
	NextRace.NumPlayers = 1;
	NextRace.NumViews = 1;
	NextRace.Layout = 0;
	NextRace.Players[0].View = 0;
	NextRace.Players[0].Controller = 0;
	NextRace.Players[0].Unknown18 = 0;
	NextRace.Unknown158 = false;
	GameMode = MODE_CAREER;
}

// 0x0041D220
void mcFEHub::ResetBattleOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	int car = widgets->VehiclePlayer1->GetInteger();
	widgets->NumAIPlayers->SetInteger(4);
	widgets->NumPlayersPerTeam->SetInteger(3);
	widgets->TeamMode->SetInteger(0);
	widgets->TimeLimit->SetInteger(10);
	widgets->CaptureLimit->SetInteger(3);
	widgets->HeavyFlag->SetInteger(1);
	widgets->AIVehicle1->SetInteger(car);
	bool network = FindVariable(mcFeNames::MainSelectionVar)->GetInteger() == SELECTION_NETWORK;
	bool twoPlayers = !network && FindVariable(mcFeNames::NumberOfPlayersVar)->GetInteger() == 2;
	if (twoPlayers) {
		int car2 = widgets->VehiclePlayer2->GetInteger();
		widgets->AIVehicle2->SetInteger(car2);
	} else {
		widgets->AIVehicle2->SetInteger(car);
	}
}

// 0x0041D320
void mcFEHub::HostGame()
{
	Unknown52 = true;
	if (Widgets->NetworkType->GetInteger() == NETWORK_LAN) {
		if (Widgets->LANRole->GetInteger() == 0)
			HostLanGame();
	} else if (Widgets->NetworkType->GetInteger() == NETWORK_INTERNET && Widgets->InternetRole->GetInteger() == 2) {
		HostInternetGame();
	}
	Widgets->WaitForPlayers->ResetCountdown();
}

// 0x0041D3A0
void mcFEHub::InitOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	mcUnlocking &progress = PROGRESSMGR->Progress;
	int car = progress.GetLastUnlockedCar(true, true);
	ResetOptions();
	WriteSettings();
	widgets->City->SetInteger(mcRaceConfig::CITY_LA);
	widgets->MainSelection->SetInteger(SELECTION_CAREER);
	widgets->NetworkNumberOfPlayers->SetInteger(2);
	widgets->VehiclePlayer1->SetInteger(car);
	widgets->VehiclePlayer2->SetInteger(car);
	widgets->VehicleColorPlayer1->SetInteger(0);
	widgets->VehicleColorPlayer2->SetInteger(0);
	widgets->Race->SetInteger(0);
	widgets->ArcadeRaceType->SetInteger(ARCADE_ROAM);
	widgets->BattleMode->SetInteger(mcRaceConfig::TYPE_CTF);
	widgets->NetworkType->SetInteger(NETWORK_INTERNET);
	widgets->LANRole->SetInteger(1);
	widgets->InternetRole->SetInteger(0);
	SelectHookman(widgets->City->GetInteger(), widgets->Race->GetInteger());
}

// 0x0041D490
void mcFEHub::RestoreOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	widgets->NetworkType->SetInteger(NETWORK_LAN);
	widgets->LANRole->SetInteger(0);
	widgets->InternetRole->SetInteger(3);
	widgets->ArcadeRaceType->SetInteger(ARCADE_ROAM);
	WriteSettings();
	if (NextRace.Unknown039) {
		widgets->RaceEditorRace->SetInteger(EditorRaceIndex % mcEditorRaces::RacesPerCity);
		widgets->Race->SetInteger(0);
	} else if (NextRace.RaceName[0]) {
		int race;
		mcConfig::LookupRace(NextRace.City, NextRace.RaceName, race);
		widgets->Race->SetInteger(race);
	} else {
		widgets->Race->SetInteger(0);
	}
	switch (GameMode) {
		case MODE_CAREER:
			widgets->MainSelection->SetInteger(SELECTION_CAREER);
			break;
		case 0:
			if (NextRace.Unknown159)
				widgets->MainSelection->SetInteger(SELECTION_NETWORK);
			else
				widgets->MainSelection->SetInteger(SELECTION_ARCADE);
			widgets->ArcadeRaceType->SetInteger(ARCADE_ROAM);
			break;
		case MODE_1: {
			int type = NextRace.RaceType;
			if (NextRace.Unknown159)
				widgets->MainSelection->SetInteger(SELECTION_NETWORK);
			else
				widgets->MainSelection->SetInteger(SELECTION_ARCADE);
			if (type == mcRaceConfig::TYPE_CTF || type == mcRaceConfig::TYPE_DETONATE) {
				widgets->ArcadeRaceType->SetInteger(ARCADE_BATTLE);
				widgets->BattleMode->SetInteger(type);
			} else if (NextRace.Unknown039) {
				widgets->ArcadeRaceType->SetInteger(ARCADE_EDITOR_RACE);
			} else if (type == mcRaceConfig::TYPE_ROAM) {
				widgets->ArcadeRaceType->SetInteger(ARCADE_ROAM);
			} else {
				int city = NextRace.City;
				int hookman;
				if (mcConfig::FindHookman(city, widgets->Race->GetInteger(), hookman))
					widgets->ArcadeRaceType->SetInteger(ARCADE_HOOKMEN);
				else
					widgets->ArcadeRaceType->SetInteger(ARCADE_CIRCUIT);
			}
			break;
		}
		case MODE_RACE_EDITOR:
			widgets->MainSelection->SetInteger(SELECTION_RACE_EDITOR);
			break;
		default:
			widgets->MainSelection->SetInteger(SELECTION_ARCADE);
			break;
	}
	if (NextRace.Unknown159) {
		mcRaceConfig::Player *player = &NextRace.Players[NextRace.Unknown15C];
		widgets->VehiclePlayer1->SetInteger(player->PaintedCar);
		widgets->VehiclePlayer2->SetInteger(player->PaintedCar);
		widgets->VehicleColorPlayer1->SetInteger(player->Paint);
		widgets->VehicleColorPlayer2->SetInteger(player->Paint);
	} else {
		widgets->VehiclePlayer1->SetInteger(NextRace.Players[0].PaintedCar);
		widgets->VehiclePlayer2->SetInteger(NextRace.Players[1].PaintedCar);
		widgets->VehicleColorPlayer1->SetInteger(NextRace.Players[0].Paint);
		widgets->VehicleColorPlayer2->SetInteger(NextRace.Players[1].Paint);
	}
}

// 0x0041D6E0
void mcFEHub::Open(int screen)
{
	uiRef<mcUiGroup> current;
	Requests.Push(screen);
	current = static_cast<mcUiGroup *>((uiWidget *)GetScreen(Screens.back()));
	if (current)
		current->SetInputActive(false);
}

// 0x0041D760
void mcFEHub::Back()
{
	Open(ScreenBack);
}

// 0x0041D770
int mcFEHub::GetCurrentScreen()
{
	return Screens.back();
}

// 0x0041D780
bool mcFEHub::IsOpen(int screen)
{
	if (screen == Screens.back())
		return true;
	if (Changing)
		return screen == Screens.end()[-2];
	return false;
}

// 0x0041DB10
void mcFEHub::ActivateInput(int screen, int last, bool opening)
{
	uiRef<mcUiGroup> widget;
	widget = static_cast<mcUiGroup *>((uiWidget *)GetScreen(screen));
	if (widget)
		widget->SetInputActive(true);
}

// 0x0041DB60
void mcFEHub::HideScreen(int screen, int next, bool opening)
{
	mcFEHubWidgets *widgets = Widgets;
	uiRef<mcUiGroup> widget;
	bool stays = false;
	if (opening == true && ((next & ScreenPopup) || next == ScreenGame))
		stays = true;
	widget = static_cast<mcUiGroup *>((uiWidget *)GetScreen(screen));
	if (widget) {
		if (!widget->IsActive())
			return;
		widget->SetInputActive(false);
	}
	switch (screen) {
		case ScreenTitle:
			if (!stays)
				widgets->TitleScreen->Hide();
			break;
		case ScreenGameCredits:
			widgets->GameCredits->Hide();
			break;
		case ScreenCheatCodes:
			widgets->CheatCodes->Hide();
			break;
		case ScreenLanguageSelect:
			widgets->LanguageSelect->Hide();
			break;
		case ScreenSavegameSelect:
			if (!stays)
				widgets->SavegameSelect->Hide(next != ScreenTitle);
			break;
		case ScreenMainMenu:
			if (!stays)
				widgets->MainMenu->Hide();
			break;
		case ScreenRaceOptions:
			if (!stays)
				widgets->RaceOptions->Hide();
			break;
		case ScreenWaitForPlayers:
			if (!opening)
				ClearUnknown52();
			if (!stays)
				widgets->WaitForPlayers->Hide();
			break;
		case ScreenHostSelect:
			if (!stays)
				widgets->HostSelect->Hide();
			break;
		case ScreenControllerConfig:
			if (!stays)
				widgets->ControllerConfig->Hide();
			break;
		case ScreenNetworkLogin:
			if (!stays)
				widgets->NetworkLoginScreen->Hide();
			break;
		case ScreenNetCustomSettings:
			if (!stays)
				widgets->NetCustomSettings->Hide();
			break;
		case ScreenQuickMatch:
			if (!stays)
				widgets->QuickMatch->Hide();
			break;
		case ScreenUserNames:
			if (!stays)
				widgets->UserNames->Hide();
			break;
		case ScreenNetErrorMessage:
			NetError = -1;
			widgets->NetErrorMessage->Hide();
			break;
		case ScreenHelpPopup:
			widgets->HelpPopup->Hide();
			break;
		case ScreenMemCard:
			widgets->Colors->SetMessageMode(false, true);
			break;
	}
}

// 0x0041DE90
void mcFEHub::SetRace()
{
	mcFEHubWidgets *widgets = Widgets;
	int city = widgets->City->GetInteger();
	if (widgets->ArcadeRaceType->GetInteger() == ARCADE_ROAM)
		widgets->Race->SetInteger(widgets->MainMenu->RoamRaces[city]);
	int race;
	if (widgets->ArcadeRaceType->GetInteger() == ARCADE_EDITOR_RACE)
		race = widgets->RaceEditorRace->GetInteger() + city * mcEditorRaces::RacesPerCity;
	else
		race = -1;
	NextRace.Unknown038 = race;
	NextRace.Unknown039 = NextRace.Unknown038 != 255;
	if (NextRace.Unknown039) {
		race = widgets->RaceEditorRace->GetInteger() + city * mcEditorRaces::RacesPerCity;
		SelectEditorRace(race);
		NextRace.SetRaceName(EditorRaces.Races[race].Name);
		NextRace.City = city;
		NextRace.TimeOfDay = EditorRace.TimeOfDay;
		NextRace.Weather = EditorRace.Weather;
		NextRace.AmbientDensity = EditorRace.AmbientDensity;
		NextRace.PedestrianDensity = EditorRace.PedestrianDensity;
		if (EditorRace.NumCheckpoints > 1)
			NextRace.RaceType = EditorRace.RaceType;
		else
			NextRace.RaceType = mcRaceConfig::TYPE_ROAM;
	} else {
		NextRace.SetRace(city, widgets->Race->GetInteger());
		if (widgets->ArcadeRaceType->GetInteger() == ARCADE_BATTLE) {
			if (widgets->IsRaceCustomized->GetInteger() == 0 || (widgets->MainSelection->GetInteger() == SELECTION_NETWORK && !IsHost()))
				ResetBattleOptions();
			SetOpponents();
		}
	}
}

// 0x0041E000
void mcFEHub::AddChatMessage(const char *text, int player, const wchar_t *name)
{
	if (IsOpen(ScreenWaitForPlayers))
		Widgets->WaitForPlayers->AddChatMessage(text, player, name);
}

// 0x0041E030
void mcFEHub::NetworkingPostQuit(int peer, int reason, bool wasHost)
{
	Displayf("mcFeHUB::NetworkingPostQuit: index: %d  reason: %s", peer, 0);
	switch (GetCurrentScreen()) {
		case ScreenWaitForPlayers:
			Widgets->WaitForPlayers->NetworkingPostQuit(peer, reason, wasHost);
			break;
		case ScreenHostSelect:
			Widgets->HostSelect->NetworkingPostQuit(peer, reason, wasHost);
			break;
		default:
			Errorf("mcFeHUB::NetworkingPostQuit() - Got PostQuit in state %d", GetCurrentScreen());
			break;
	}
}

// 0x0041E0B0
void mcFEHub::HandleHostInfo(netPacket *packet, const netAddress &from)
{
	if (GetCurrentScreen() != ScreenWaitForPlayers) {
		Warningf("Got HOST_INFO but we're not in eWaitingForPlayersToJoin state");
		return;
	}
	if (Widgets->NetworkType->GetInteger() != NETWORK_LAN) {
		Warningf("Got HOST_INFO but we haven't selected eNetworkTypeLAN");
		return;
	}
	if (Widgets->LANRole->GetInteger() != 1) {
		Warningf("Got HOST_INFO but we haven't selected eLANRoleJoin");
		return;
	}
	Widgets->WaitForPlayers->HandleHostInfo(packet, from);
}

// 0x0041E130
void mcFEHub::ResetProgress()
{
	mcFEHubWidgets *widgets = Widgets;
	mcUnlocking &progress = PROGRESSMGR->Progress;
	int car = progress.GetLastUnlockedCar(true, true);
	InitOptions();
	widgets->City->SetInteger(progress.GetLastCity(0));
	widgets->NumberOfPlayers->SetInteger(1);
	widgets->RaceEditorRace->SetInteger(0);
	widgets->IsRaceCustomized->SetInteger(KeepConditions ? 1 : 0);
	widgets->VehiclePlayer1->SetInteger(car);
	widgets->VehiclePlayer2->SetInteger(car);
}

// 0x0041E770
void mcFEHub::QuitFeToGame()
{
	mcFEHubWidgets *widgets = Widgets;
	mcRaceConfig &race = NextRace;
	int players = widgets->NumberOfPlayers->GetInteger();
	SetupRace();
	race.NumPlayers = players;
	race.NumViews = players;
	SetRace();
	SetGameMode();
	switch (players) {
		case 1:
			race.Layout = 0;
			break;
		default:
			Quitf("mcFeHUB::QuitFeToGame() unsupported number of players: %d", widgets->NumberOfPlayers->GetInteger());
			break;
	}
	SetConditions();
	if (players > 1)
		race.MaxOpponents = Min(race.MaxOpponents, 4);
	race.Players[0].View = 0;
	race.Players[1].View = 1;
	race.Players[0].Controller = 0;
	race.Players[1].Controller = 1;
	race.Players[0].Unknown18 = 0;
	race.Players[1].Unknown18 = 1;
	if (race.Unknown039) {
		PROGRESSMGR->ResetState();
	} else {
		int city = race.City;
		mcProgressManager *progress = PROGRESSMGR;
		progress->SetRace(city, widgets->Race->GetInteger());
	}
	GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
}

// 0x0041E870
void mcFEHub::SetupNetworkRace()
{
	mcFEHubWidgets *widgets = Widgets;
	mcRaceConfig &race = NextRace;
	NetworkType = widgets->NetworkType->GetInteger();
	if (IsHost()) {
		int players = widgets->NetworkNumberOfPlayers->GetInteger();
		SetupRace();
		for (int i = 0; i < players; i++) {
			if (i == 0) {
				race.Players[i].View = 0;
				race.Players[i].Unknown18 = 0;
			} else {
				race.Players[i].View = -1;
				race.Players[i].Unknown18 = -1;
			}
			race.Players[i].Controller = i;
		}
		race.NumPlayers = players;
		SetRace();
		SetConditions();
		if (Widgets->NetworkType->GetInteger() == NETWORK_INTERNET) {
			if (players > 0)
				race.Unknown162 = false;
			if (players > 4)
				race.Unknown164 = false;
		} else {
			if (players > 4)
				race.Unknown162 = false;
			if (players > 2)
				race.Unknown164 = false;
		}
		race.Unknown15C = 0;
	}
	race.Unknown163 = false;
	race.Layout = 0;
	race.NumViews = 1;
	race.Unknown159 = true;
}

// 0x0041EAC0
mcFEHub::~mcFEHub()
{
	Shutdown();
	HUB = 0;
}

// 0x0041EB20
void mcFEHub::ShowScreen(int screen, int last, bool opening)
{
	mcFEHubWidgets *widgets = Widgets;
	bool stayed = false;
	uiRef<uiWidget> widget = GetScreen(screen);
	if (!opening && (last & ScreenPopup))
		stayed = true;
	if (widget)
		widget->SetActive(true);
	switch (screen) {
		case ScreenTitle:
			if (!stayed) {
				widgets->TitleScreen->Show(last == ScreenNone);
				int transition = -1;
				switch (last) {
					case ScreenMainMenu:
						transition = mcFePerimeter::FromMainMenu;
						break;
					case ScreenSavegameSelect:
						transition = mcFePerimeter::SavegameSelectToTitle;
						break;
				}
				if (transition != -1)
					widgets->Perimeter->SetLayout(mcFePerimeter::LayoutTitle, transition, true);
				else
					widgets->Perimeter->SetLayout(mcFePerimeter::LayoutTitle, mcFePerimeter::SavegameSelectToTitle, false);
			}
			break;
		case ScreenGameCredits:
			if (!stayed) {
				widgets->GameCredits->Show();
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutGameCredits, mcFePerimeter::ToGameCredits, true);
			}
			break;
		case ScreenCheatCodes:
			if (!stayed) {
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutCheatCodes, mcFePerimeter::ToCheatCodes, true);
				widgets->CheatCodes->Show();
			}
			break;
		case ScreenLanguageSelect:
			if (!stayed) {
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutLanguageSelect, mcFePerimeter::ToLanguageSelect, true);
				widgets->LanguageSelect->Show();
			}
			break;
		case ScreenSavegameSelect:
			if (!stayed) {
				int transition = mcFePerimeter::ToSavegameSelect;
				widgets->SavegameSelect->Show(last == ScreenTitle);
				switch (last) {
					case ScreenMainMenu:
						transition = mcFePerimeter::FromMainMenu;
						break;
					case ScreenTitle:
						transition = mcFePerimeter::TitleToSavegameSelect;
						break;
				}
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutSavegameSelect, transition, true);
			}
			break;
		case ScreenMainMenu:
			if (!stayed) {
				int transition = -1;
				widgets->MainMenu->Show();
				switch (last) {
					case ScreenControllerConfig:
						transition = mcFePerimeter::FromControllerConfig;
						break;
					case ScreenWaitForPlayers:
						transition = mcFePerimeter::FromWaitForPlayers;
						break;
					case ScreenHostSelect:
					case ScreenQuickMatch:
						transition = mcFePerimeter::FromHostSelect;
						break;
					case ScreenNetworkLogin:
					case ScreenUserNames:
						transition = mcFePerimeter::FromNetworkLogin;
						break;
					case ScreenGameCredits:
						transition = mcFePerimeter::FromGameCredits;
						break;
					case ScreenCheatCodes:
						transition = mcFePerimeter::FromCheatCodes;
						break;
					case ScreenLanguageSelect:
						transition = mcFePerimeter::FromLanguageSelect;
						break;
					case ScreenTitle:
					case ScreenSavegameSelect:
						transition = mcFePerimeter::ToMainMenu;
						break;
				}
				if (transition != -1)
					widgets->Perimeter->SetLayout(mcFePerimeter::LayoutMainMenu, transition, true);
			}
			break;
		case ScreenRaceOptions:
			if (!stayed) {
				widgets->RaceOptions->Show();
				if (last == ScreenWaitForPlayers)
					widgets->Perimeter->SetLayout(mcFePerimeter::LayoutMainMenu, mcFePerimeter::FromWaitForPlayers, true);
			}
			break;
		case ScreenWaitForPlayers:
			if (!stayed) {
				int transition = mcFePerimeter::ToWaitForPlayers;
				if (opening) {
					SetupNetworkRace();
					HostGame();
				}
				switch (last) {
					case ScreenMainMenu:
					case ScreenRaceOptions:
						transition = mcFePerimeter::ToWaitForPlayers;
						break;
					case ScreenHostSelect:
					case ScreenQuickMatch:
						transition = mcFePerimeter::HostSelectToWaitForPlayers;
						break;
				}
				widgets->WaitForPlayers->Show();
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutWaitForPlayers, transition, true);
			}
			break;
		case ScreenHostSelect:
			if (!stayed) {
				int transition = mcFePerimeter::ToHostSelect;
				widgets->HostSelect->Show();
				switch (last) {
					case ScreenWaitForPlayers:
						transition = mcFePerimeter::WaitForPlayersToHostSelect;
						break;
					case ScreenMainMenu:
					case ScreenQuickMatch:
					case ScreenNetCustomSettings:
						transition = mcFePerimeter::ToHostSelect;
						break;
				}
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutHostSelect, transition, true);
			}
			break;
		case ScreenControllerConfig:
			widgets->ControllerConfig->Show();
			widgets->Perimeter->SetLayout(mcFePerimeter::LayoutControllerConfig, mcFePerimeter::ToControllerConfig, true);
			break;
		case ScreenQuickMatch:
			widgets->QuickMatch->Show();
			widgets->Perimeter->SetLayout(mcFePerimeter::LayoutHostSelect, mcFePerimeter::ToHostSelect, true);
			mcFeInternet::Activate();
			break;
		case ScreenNetworkLogin:
			widgets->NetworkLoginScreen->Show();
			widgets->Perimeter->SetLayout(mcFePerimeter::LayoutNetworkLogin, mcFePerimeter::ToNetworkLogin, true);
			break;
		case ScreenNetCustomSettings:
			if (!stayed) {
				widgets->NetCustomSettings->Show();
				if (last == ScreenHostSelect || last == ScreenQuickMatch)
					widgets->Perimeter->SetLayout(mcFePerimeter::LayoutMainMenu, mcFePerimeter::FromHostSelect, true);
			}
			break;
		case ScreenUserNames:
			if (!stayed) {
				widgets->UserNames->Show();
				widgets->Perimeter->SetLayout(mcFePerimeter::LayoutNetworkLogin, mcFePerimeter::ToNetworkLogin, true);
				mcFeInternet::Activate();
			}
			break;
		case ScreenNetErrorMessage:
			widgets->NetErrorMessage->Show();
			break;
		case ScreenHelpPopup:
			widgets->HelpPopup->Show();
			break;
		case ScreenMemCard:
			widgets->Colors->SetMessageMode(true, true);
			break;
	}
}

// 0x0041F1B0
void mcFEHub::StartGame()
{
	mcFEHubWidgets *widgets = Widgets;
	switch (widgets->MainSelection->GetInteger()) {
		case SELECTION_ARCADE:
			QuitFeToGame();
			break;
		case SELECTION_CAREER:
			NextRace.Players[0].SetCar(widgets->VehiclePlayer1->GetInteger());
			SetupCareerRace();
			SetDevOptions();
			PROGRESSMGR->SetupNextCareerRace();
			PROGRESSMGR->PostRequest();
			break;
		case SELECTION_NETWORK:
			SetNetworkViews();
			break;
		case SELECTION_RACE_EDITOR:
			StartRaceEditor();
			break;
	}
	ReadOptions();
}

// 0x0041F250
void mcFEHub::RemoveScreen(int screen)
{
	std::vector<int>::iterator i = std::find(Screens.begin(), Screens.end(), screen);
	if (i != Screens.end())
		Screens.erase(i);
}

// 0x0041F2A0
void mcFEHub::SetupQuickMatch()
{
	uiBase *base = uiBase::Get();
	uiRef<uiVariable> customized = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::IsRaceCustomizedVar, "uiVariable"));
	Widgets->NetworkNumberOfPlayers->SetInteger(4);
	Widgets->NetworkType->SetInteger(NETWORK_INTERNET);
	Widgets->InternetRole->SetInteger(2);
	Widgets->ArcadeRaceType->SetInteger(ARCADE_CIRCUIT);
	if (customized->GetInteger() == 1) {
		uiRef<uiVariable> filterCity = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterCityVar, "uiVariable"));
		uiRef<uiVariable> filterRaceType = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterRaceTypeVar, "uiVariable"));
		uiRef<uiVariable> filterHookman = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterRaceHookmenVar, "uiVariable"));
		uiRef<uiVariable> filterRace = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterRaceIndexVar, "uiVariable"));
		uiRef<uiVariable> filterTimeOfDay = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterTimeOfDayVar, "uiVariable"));
		uiRef<uiVariable> filterWeather = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterWeatherVar, "uiVariable"));
		uiRef<uiVariable> filterPowerUps = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterPowerUpsModeVar, "uiVariable"));
		uiRef<uiVariable> filterCars = static_cast<uiVariable *>((uiWidget *)base->Find(mcFeNames::FilterAllowedCarsVar, "uiVariable"));
		int city = filterCity->GetInteger();
		int type = filterRaceType->GetInteger();
		int hookman = filterHookman->GetInteger();
		int race = filterRace->GetInteger();
		int timeOfDay = filterTimeOfDay->GetInteger();
		int weather = filterWeather->GetInteger();
		int powerUps = filterPowerUps->GetInteger();
		int cars = filterCars->GetInteger();
		if (city != -1)
			Widgets->City->SetInteger(city);
		if (type != -1)
			Widgets->ArcadeRaceType->SetInteger(type);
		if (hookman != -1)
			Widgets->RaceHookmen->SetInteger(hookman);
		if (race != -1)
			Widgets->Race->SetInteger(race);
		if (timeOfDay != -1)
			Widgets->TimeOfDay->SetInteger(timeOfDay);
		if (weather != -1)
			Widgets->Weather->SetInteger(weather);
		if (powerUps != -1)
			Widgets->PowerUpsMode->SetInteger(powerUps);
		if (cars != -1)
			Widgets->AllowedCars->SetInteger(cars);
	}
	RemoveScreen(ScreenNetCustomSettings);
	GetMainMenu()->SelectFromVariables();
}

// 0x0041FB70
mcFEHub::mcFEHub()
{
	Changing = false;
	Opening = false;
	Unknown52 = false;
	Unknown53 = false;
	NetError = -1;
	HUB = this;
	Screens.reserve(10);
	Screens.push_back(ScreenNone);
}

// 0x0041FBE0
void mcFEHub::Init()
{
#line 125
	Widgets = NEW mcFEHubWidgets;
	mcFEHubWidgets *widgets = Widgets;
	BANKMGR->Load("ui", 0, false, false);
	gfxRenderState::Default();
	PROGRESSMGR->ResetState();
#line 136
	Base = NEW uiBase(mcFeNames::Base);
	Base->SetLanguage("", LanguageID, 0, true);
	uiInput::SetDefaultDevices(0x77771);
	uiInput::SetDefaultScanCode(uiInput::Cancel, KEY_ESCAPE);
	CreateVariables();
	if (FirstStart) {
		InitOptions();
	} else {
		RestoreOptions();
		if (IsNetworkOpen() && NETMGR->IsActive())
			NETMGR->Quit(0);
	}

#line 156
	widgets->Colors = NEW mcFeColors(mcFeNames::Colors, 10000);
#line 160
	widgets->Background = NEW mcFeBackground(mcFeNames::Background, 10);
#line 162
	widgets->WindowMaster = NEW uiWindowedRendering(mcFeNames::WindowMaster, 0, 0);
	widgets->WindowMaster->Push();
	SetWindow(widgets->WindowMaster);
	widgets->Background->SetWindow(widgets->WindowMaster->GetX(), widgets->WindowMaster->GetY(), widgets->WindowMaster->GetWidth(),
		widgets->WindowMaster->GetHeight());
	char directory[100];
	formatf(directory, sizeof(directory), "tune/ui/%dx%d", widgets->WindowMaster->GetTextureWidth(), widgets->WindowMaster->GetTextureHeight());
	Base->SetDirectory(directory);

#line 192
	widgets->Mouse = NEW mcUiMouse;
	widgets->AsyncIo = NEW mcUiAsyncIo;
	widgets->Perimeter = NEW mcFePerimeter(mcFeNames::Perimeter, 20);
	widgets->Smoke = NEW mcFeSmoke(mcFeNames::Smoke, 40);
	widgets->Flare = NEW mcFeFlare(mcFeNames::Flare, 30);
#line 199
	widgets->TitleScreen = NEW mcFeTitleScreen(mcFeNames::TitleScreen, 0);
	widgets->GameCredits = NEW mcFeGameCredits(mcFeNames::GameCredits, 0);
	widgets->CheatCodes = NEW mcFeCheatCodes(mcFeNames::CheatCodes, 0);
	widgets->LanguageSelect = NEW mcFeLanguageSelect(mcFeNames::LanguageSelect, 0);
	widgets->SavegameSelect = NEW mcFeSavegameSelect(mcFeNames::SavegameSelect, 0);
	widgets->MainMenu = NEW mcFeMainMenu(mcFeNames::MainMenu, 0);
	widgets->MemCard = NEW mcFeMemCard(mcFeNames::MemcardUI, -10);
	widgets->HelpPopup = NEW mcFeHelpPopup(mcFeNames::HelpPopup, -10);
	widgets->NetErrorMessage = NEW mcFeNetErrorMessage(mcFeNames::NetErrorMessage, -10);
	widgets->RaceOptions = NEW mcFeRaceOptions(mcFeNames::RaceOptions, 0);
#line 210
	widgets->ControllerConfig = NEW mcFeControllerConfig(mcFeNames::ControllerConfigScreen, 0);
#line 212
	widgets->WaitForPlayers = NEW mcFeNetworkWaitForPlayersScreen(mcFeNames::WaitForPlayers, 0);
	widgets->HostSelect = NEW mcFeHostSelectScreen(mcFeNames::HostSelect, 0);
#line 215
	widgets->QuickMatch = NEW mcFeQuickMatchScreen(mcFeNames::QuickMatch, 0);
#line 220
	widgets->NetworkLoginScreen = NEW mcFeNetworkLoginScreen(mcFeNames::NetworkLogin, 0);
	widgets->NetCustomSettings = NEW mcFeNetCustomSettings(mcFeNames::NetworkSettings, 0);
	widgets->UserNames = NEW mcFeUserNames(mcFeNames::NetworkUserNames, 0);
#line 233
	widgets->LogoScroll = NEW mcFeLogoScroll(mcFeNames::CentralLogoScroller, 25);
	widgets->WindowMaster->Pop();
	Base->Init();
	Base->Load();
	mcUiAsyncIo::Instance->InitTextures();
	widgets->MainMenu->SelectFromVariables();
	datTimeManager::Update();
	widgets->NetworkLogin->SetInteger(-1);

	if (FirstStart) {
		Widgets->MemCard->NewGame();
		FirstStart = false;
		if (datArgParser::Get("nethost") && netIO::State == netIO::STATE_OPEN) {
			widgets->NetworkNumberOfPlayers->SetInteger(4);
			Open(ScreenWaitForPlayers);
			HostLanGame();
		} else if (datArgParser::Get("netjoin") && netIO::State == netIO::STATE_OPEN) {
			Open(ScreenWaitForPlayers);
		} else if (FUN_004af3a0() == -1 && !LanguageAsked) {
			LanguageID = 0;
			widgets->LanguageSelect->FirstStart = true;
			LanguageAsked = true;
			Open(ScreenLanguageSelect);
			FirstStart = true;
		} else if (datArgParser::Get("picklanguage") && !LanguageAsked) {
			LanguageID = 0;
			widgets->LanguageSelect->FirstStart = true;
			LanguageAsked = true;
			Open(ScreenLanguageSelect);
			FirstStart = true;
		} else if (datArgParser::Get("skipintro") || FromConfigurator) {
			widgets->Perimeter->SetLayout(mcFePerimeter::LayoutSavegameSelect, mcFePerimeter::TitleToSavegameSelect, false);
			Screens.push_back(ScreenTitle);
			Open(ScreenSavegameSelect);
		} else {
			Open(ScreenTitle);
		}
	} else {
		bool attract = AttractMode;
		mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_FRONTEND);
		if (attract) {
			mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_FRONTEND);
			AttractMode = false;
			Open(ScreenTitle);
		} else if (datArgParser::Get("autoprogressfe")) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_QUIT);
		} else {
			Screens.push_back(ScreenTitle);
			Screens.push_back(ScreenSavegameSelect);
			Open(ScreenMainMenu);
		}
	}
	GameMode = MODE_FRONTEND;
	if (PROGRESSMGR->State == mcProgressManager::STATE_DISABLED)
		PROGRESSMGR->Reset();
	MouseTexture = gfxGetTexture("ui_pc_cursor", true, false);
}

// 0x004207F0
void mcFEHub::StartChange()
{
	if (!Requests.IsEmpty() && !Changing) {
		int screen = Requests.Pop();
		int last, next;
		if (screen != ScreenGame)
			Changing = true;
		if (screen == ScreenBack) {
			Opening = false;
			last = Screens.back();
			next = Screens.end()[-2];
		} else {
			Opening = true;
			last = Screens.back();
			next = screen;
			Screens.push_back(screen);
		}
		HideScreen(last, next, Opening);
		ShowScreen(next, last, Opening);
	}
}

// 0x00420890
void mcFEHub::LeaveNetworkMenus(bool onlyInternet)
{
	mcFEHubWidgets *widgets = Widgets;
	int last = Screens.back();
	if (std::find(Screens.begin(), Screens.end(), (int)ScreenMainMenu) != Screens.end() &&
		widgets->MainSelection->GetInteger() == SELECTION_NETWORK) {
		int type = widgets->NetworkType->GetInteger();
		if ((type == NETWORK_LAN || type == NETWORK_INTERNET) &&
			(!onlyInternet || (type == NETWORK_INTERNET && widgets->InternetRole->GetInteger() != 0))) {
			widgets->MainSelection->SetInteger(SELECTION_ARCADE);
			ShowOptions();
			widgets->MainMenu->UpdateLocks();
			while (Screens.back() != ScreenMainMenu)
				Screens.pop_back();
			if (last != ScreenMainMenu) {
				Screens.push_back(last);
				Back();
			} else {
				widgets->MainMenu->Show();
			}
		}
	}
}

// 0x00420990
void mcFEHub::DeactivateScreen(int screen, int next, bool opening)
{
	uiRef<uiWidget> widget;
	if (screen == ScreenNetErrorMessage) {
		LeaveNetworkMenus(false);
		SetUnknown6957AC(false);
	}
	widget = GetScreen(screen);
	if (widget && !(opening && (next & ScreenPopup)))
		widget->SetActive(false);
}

// 0x00420A10
void mcFEHub::EndChange()
{
	int current = Screens.back();
	int last = Screens.end()[-2];
	if (!Opening) {
		Screens.pop_back();
		ActivateInput(last, current, Opening);
		DeactivateScreen(current, last, Opening);
	} else {
		ActivateInput(current, last, Opening);
		DeactivateScreen(last, current, Opening);
	}
	Changing = false;
}

// 0x00420A90
void mcFEHub::UpdateChange(uiRef<mcUiGroup> current, uiRef<mcUiGroup> last)
{
	if ((!current || !current->IsMoving()) && (!last || !last->IsMoving()))
		EndChange();
}

// 0x00420AF0
void mcFEHub::UpdateChange(int current, int last)
{
	uiRef<mcUiGroup> currentWidget;
	uiRef<mcUiGroup> lastWidget;
	currentWidget = static_cast<mcUiGroup *>((uiWidget *)GetScreen(current));
	lastWidget = static_cast<mcUiGroup *>((uiWidget *)GetScreen(last));
	UpdateChange(currentWidget, lastWidget);
}

// 0x00420BA0
void mcFEHub::Update()
{
	mcFEHubWidgets *widgets = Widgets;
	StartChange();
	widgets->AsyncIo->Update();
	mcFeInternet::Update();
	Base->Update();
	int current = Screens.back();
	if (current != ScreenGame) {
		if (Changing) {
			int last = Screens.end()[-2];
			if (current == ScreenMemCard || last == ScreenMemCard) {
				if (!widgets->Colors->IsMessageModeChanging())
					EndChange();
			} else {
				UpdateChange(current, last);
			}
		}
	} else {
		StartGame();
	}
}

// 0x004633F0
uiRef<uiVariable> mcFEHub::FindVariable(const char *name)
{
	return static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(name, "uiVariable"));
}
