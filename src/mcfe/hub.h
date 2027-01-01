// The file name is hub.c. NetworkingPostQuit and QuitFeToGame are in messages of the exe, which spell the class mcFeHUB. The other names
// are ours. Only what other files use is declared.
#ifndef MCFE_HUB_H
#define MCFE_HUB_H

#include "atl/queue.h"
#include "mcfe/colors.h"
#include "mcfe/perimeter.h"

#include <vector>

class mcFeCheatCodes;
class mcFeControllerConfig;
class mcFeFlare;
class mcFeGameCredits;
class mcFeHelpPopup;
class mcFeHostSelectScreen;
class mcFeLanguageSelect;
class mcFeLogoScroll;
class mcFeMainMenu;
class mcFeMemCard;
class mcFeNetCustomSettings;
class mcFeNetErrorMessage;
class mcFeNetworkLoginScreen;
class mcFeNetworkWaitForPlayersScreen;
class mcFeQuickMatchScreen;
class mcFeRaceOptions;
class mcFeSavegameSelect;
class mcFeSmoke;
class mcFeTitleScreen;
class mcFeUserNames;
class mcUiGroup;
class mcUiAsyncIo;
class gfxTexture;
class netAddress;
struct netPacket;
class mcUiBackground;
class mcUiMouse;
class uiBase;
class uiVariable;
class uiWindowedRendering;

// Everything that the hub makes.
class mcFEHubWidgets : public datRefCount {
public:
	datRef<mcUiMouse> Mouse;                             // +0x08
	datRef<mcUiAsyncIo> AsyncIo;                         // +0x0C
	uiRef<uiWindowedRendering> WindowMaster;             // +0x10
	uiRef<mcUiBackground> Background;                    // +0x14
	uiRef<mcFeColors> Colors;                            // +0x18
	uiRef<mcFePerimeter> Perimeter;                      // +0x1C
	uiRef<mcFeSmoke> Smoke;                              // +0x20
	uiRef<mcFeFlare> Flare;                              // +0x24
	uiRef<mcFeLogoScroll> LogoScroll;                    // +0x28
	uiRef<mcFeTitleScreen> TitleScreen;                  // +0x2C
	uiRef<mcFeGameCredits> GameCredits;                  // +0x30
	uiRef<mcFeLanguageSelect> LanguageSelect;            // +0x34
	uiRef<mcFeCheatCodes> CheatCodes;                    // +0x38
	uiRef<mcFeSavegameSelect> SavegameSelect;            // +0x3C
	uiRef<mcFeMainMenu> MainMenu;                        // +0x40
	uiRef<mcFeMemCard> MemCard;                          // +0x44
	uiRef<mcFeHelpPopup> HelpPopup;                      // +0x48
	uiRef<mcFeRaceOptions> RaceOptions;                  // +0x4C
	uiRef<mcFeControllerConfig> ControllerConfig;        // +0x50
	uiRef<mcFeNetworkWaitForPlayersScreen> WaitForPlayers; // +0x54
	uiRef<mcFeHostSelectScreen> HostSelect;              // +0x58
	uiRef<mcFeQuickMatchScreen> QuickMatch;              // +0x5C
	uiRef<mcFeNetErrorMessage> NetErrorMessage;          // +0x60
	uiRef<mcFeNetworkLoginScreen> NetworkLoginScreen;    // +0x64
	uiRef<mcFeNetCustomSettings> NetCustomSettings;      // +0x68
	uiRef<mcFeUserNames> UserNames;                      // +0x6C
	// What is chosen in the menus. The names in the exe are these with "Var" at the end.
	uiRef<uiVariable> MainSelection;                    // +0x70
	uiRef<uiVariable> NumberOfPlayers;                  // +0x74
	uiRef<uiVariable> NetworkNumberOfPlayers;           // +0x78
	uiRef<uiVariable> VehiclePlayer1;                   // +0x7C
	uiRef<uiVariable> VehiclePlayer2;                   // +0x80
	uiRef<uiVariable> VehicleColorPlayer1;              // +0x84
	uiRef<uiVariable> VehicleColorPlayer2;              // +0x88
	uiRef<uiVariable> City;                             // +0x8C
	uiRef<uiVariable> Race;                             // +0x90
	uiRef<uiVariable> RaceHookmen;                      // +0x94
	uiRef<uiVariable> ArcadeRaceType;                   // +0x98
	uiRef<uiVariable> RaceEditorRace;                   // +0x9C
	uiRef<uiVariable> BattleMode;                       // +0xA0
	uiRef<uiVariable> AllowedCars;                      // +0xA4
	uiRef<uiVariable> IsRaceCustomized;                 // +0xA8
	uiRef<uiVariable> NetworkType;                      // +0xAC
	uiRef<uiVariable> LANRole;                          // +0xB0
	uiRef<uiVariable> InternetRole;                     // +0xB4
	uiRef<uiVariable> NetworkLogin;                     // +0xB8
	uiRef<uiVariable> NetworkConfig;                    // +0xBC
	uiRef<uiVariable> FilterCity;                       // +0xC0
	uiRef<uiVariable> FilterRaceType;                   // +0xC4
	uiRef<uiVariable> FilterAllowedCars;                // +0xC8
	uiRef<uiVariable> FilterTimeOfDay;                  // +0xCC
	uiRef<uiVariable> FilterWeather;                    // +0xD0
	uiRef<uiVariable> FilterTeamMode;                   // +0xD4
	uiRef<uiVariable> FilterPowerUpsMode;               // +0xD8
	uiRef<uiVariable> FilterRaceHookmen;                // +0xDC
	uiRef<uiVariable> FilterRaceIndex;                  // +0xE0
	uiRef<uiVariable> FilterHostName;                   // +0xE4
	uiRef<uiVariable> VoiceVolume;                      // +0xE8
	uiRef<uiVariable> SfxVolume;                        // +0xEC
	uiRef<uiVariable> MusicVolume;                      // +0xF0
	uiRef<uiVariable> PlayerVehicleVolume;              // +0xF4
	uiRef<uiVariable> StereoMono;                       // +0xF8
	uiRef<uiVariable> EntryType;                        // +0xFC
	uiRef<uiVariable> TimeOfDay;                        // +0x100
	uiRef<uiVariable> Weather;                          // +0x104
	uiRef<uiVariable> Traffic;                          // +0x108
	uiRef<uiVariable> Pedestrians;                      // +0x10C
	uiRef<uiVariable> Cops;                             // +0x110
	uiRef<uiVariable> PowerUpsMode;                     // +0x114
	uiRef<uiVariable> AIOpponentsOnOff;                 // +0x118
	uiRef<uiVariable> AIVehicle1;                       // +0x11C
	uiRef<uiVariable> AIVehicle2;                       // +0x120
	uiRef<uiVariable> NumPlayersPerTeam;                // +0x124
	uiRef<uiVariable> NumAIPlayers;                     // +0x128
	uiRef<uiVariable> TeamMode;                         // +0x12C
	uiRef<uiVariable> TimeLimit;                        // +0x130
	uiRef<uiVariable> CaptureLimit;                     // +0x134
	uiRef<uiVariable> HeavyFlag;                        // +0x138
	uiRef<uiVariable> DevPeds;                          // +0x13C
	uiRef<uiVariable> DevProps;                         // +0x140
	uiRef<uiVariable> DevTraffic;                       // +0x144
	uiRef<uiVariable> DevAI;                            // +0x148
	uiRef<uiVariable> DevCPVs;                          // +0x14C
	uiRef<uiVariable> DevResources;                     // +0x150
	uiRef<uiVariable> DevMenus;                         // +0x154
};

// The menus of the front end. The screens that are open are on a stack.
class mcFEHub : public datBase {
public:
	enum {
		ScreenBack = -1,                 // closes the one on top
		ScreenNone = 19999,              // below all of them
		ScreenTitle = 10,
		ScreenSavegameSelect = 20,
		ScreenMainMenu = 30,
		ScreenGameCredits = 35,
		ScreenLanguageSelect = 36,
		ScreenCheatCodes = 37,
		ScreenRaceOptions = 40,
		ScreenWaitForPlayers = 50,
		ScreenHostSelect = 60,
		ScreenControllerConfig = 65,
		ScreenQuickMatch = 70,
		ScreenNetworkLogin = 100,
		ScreenNetCustomSettings = 125,
		ScreenUserNames = 130,
		ScreenGame = 1000,
		ScreenPopup = 0x40000000,        // leaves the one below it on the screen
		ScreenMemCard = ScreenPopup | 200,
		ScreenHelpPopup = ScreenPopup | 250,
		ScreenNetErrorMessage = ScreenPopup | 300
	};
	// Values of the variables of the menus.
	enum { SELECTION_ARCADE, SELECTION_CAREER, SELECTION_NETWORK, SELECTION_RACE_EDITOR };
	enum { ARCADE_CIRCUIT, ARCADE_HOOKMEN, ARCADE_EDITOR_RACE, ARCADE_BATTLE, ARCADE_ROAM };	// the first two are guesses
	enum { NETWORK_LAN, NETWORK_INTERNET };

	mcFEHub();
	virtual ~mcFEHub();

	void Init();
	void Update();
	void Draw();
	void Shutdown();

	// NetworkingPostQuit tells the screen for the network game that a player has left.
	void NetworkingPostQuit(int peer, int reason, bool wasHost);	// 0x0041E030
	void AddChatMessage(const char *text, int player, const wchar_t *name);	// 0x0041E000
	void HandleHostInfo(netPacket *packet, const netAddress &from);	// 0x0041E0B0

	// Our names, up to HasNetworkRole.
	bool IsNetworkOpen();
	static void SetUnknown6957AC(bool value);
	void ClearUnknown52();
	void ResetOptions();
	int FindFreePad(int count);                          // -1 if all of them are connected
	void SetGameMode();
	void SetOpponents();
	void SetDevOptions();
	void HostLanGame();
	static void LanGameHosted();                         // empty, one of many at 0x005C3560
	void ShowOptions();                                  // in the menus
	void ReadOptions();
	void WriteOptions();
	void UpdateLocks();
	void SelectHookman(int city, int race);
	void CreateMatch();                                  // 0x0041A5D0, for mcFeInternet, with the settings of the menus
	bool IsHost();
	void SetWindow(uiRef<uiWindowedRendering> window);

	void SetNetworkViews();
	void SetConditions();
	void SetupRace();                                    // the cars and what is the same for every race
	void HostInternetGame();
	void WriteSettings();                                // of the game to the variables
	void UpdateWindow();                                 // after a change of the resolution
	void StartRaceEditor();
	void SetupCareerRace();
	void ResetBattleOptions();
	void HostGame();
	void InitOptions();
	void RestoreOptions();                               // those of the last race
	void SetRace();                                      // the city and the race that are chosen
	void ResetProgress();                                // after the career has been changed
	void QuitFeToGame();                                 // 0x0041E770
	void SetupNetworkRace();
	void StartGame();
	void SetupQuickMatch();                              // our own game with the settings of the search
	uiRef<uiVariable> FindVariable(const char *name);    // 0x004633F0

	void Open(int screen);
	void Back();
	int GetCurrentScreen();
	bool IsOpen(int screen);
	void RemoveScreen(int screen);

	bool IsChanging() const { return Changing; }         // a screen comes or goes
	uiRef<mcFeColors> GetColors() const { return Widgets->Colors; }
	uiRef<mcFePerimeter> GetPerimeter() const { return Widgets->Perimeter; }
	uiWindowedRendering *GetWindowMaster() const { return Widgets->WindowMaster; }
	uiRef<mcFeHelpPopup> GetHelpPopup() const;           // in helppopup.h
	uiRef<mcFeCheatCodes> GetCheatCodes() const;         // in cheatcodes.h
	uiRef<mcFeMemCard> GetMemCard() const;               // in memcard.h, one copy is at 0x0042A9F0
	uiRef<mcFeRaceOptions> GetRaceOptions() const;       // in raceoptions.h, one copy is at 0x0042A9B0
	uiRef<mcFeFlare> GetFlare() const;                   // in flare.h
	uiRef<mcFeMainMenu> GetMainMenu() const;             // in mainmenu.h
	uiRef<mcFeUserNames> GetUserNames() const;           // in usernames.h, one copy is at 0x0043D7B0
	uiRef<mcFeHostSelectScreen> GetHostSelect() const;   // in networkwaitforplayersscreen.h, one copy is at 0x004255D0
	uiRef<mcFeNetworkWaitForPlayersScreen> GetWaitForPlayers() const;	// in networkwaitforplayersscreen.h

	// The choices in the menus for a network game, which are kept while the front end is left. -1 for any.
	static int FilterRaceIndex;                          // 0x00695764
	static int FilterTimeOfDay;                          // 0x00695768
	static int FilterTeamMode;                           // 0x0069576C
	static int FilterAllowedCars;                        // 0x00695770
	static int LANRole;                                  // 0x00695774
	static char FilterHostName[16];                      // 0x00695778
	static bool HasPassword;                             // 0x00695788
	static int FilterRaceHookmen;                        // 0x0069578C
	static int FilterCity;                               // 0x00695790
	static int FilterPowerUpsMode;                       // 0x00695794
	static int FilterWeather;                            // 0x00695798
	static int FilterRaceType;                           // 0x0069579C
	static int NetworkType;                              // 0x006957A0
	static int InternetRole;                             // 0x006957A4
	static bool Unknown6957AC;                           // 0x006957AC
	static gfxTexture *MouseTexture;                     // 0x006957B0

	datRef<mcFEHubWidgets> Widgets;      // +0x04
	uiRef<uiBase> Base;                  // +0x08
	std::vector<int> Screens;            // +0x0C
	atQueue<int, 10> Requests;           // +0x1C, screens to open
	bool Changing;                       // +0x50, a screen comes or goes
	bool Opening;                        // +0x51
	bool Unknown52;                      // +0x52
	bool Unknown53;                      // +0x53
	int NetError;                        // +0x54

private:
	void CreateVariables();
	// A change from one screen to another. opening: the new one is put on top of the last one, which stays open.
	uiRef<uiWidget> GetScreen(int screen);
	void HideScreen(int screen, int next, bool opening);
	void ShowScreen(int screen, int last, bool opening);
	void ActivateInput(int screen, int last, bool opening);
	void DeactivateScreen(int screen, int next, bool opening);
	void StartChange();
	void UpdateChange(int current, int last);
	void UpdateChange(uiRef<mcUiGroup> current, uiRef<mcUiGroup> last);
	void EndChange();
	void LeaveNetworkMenus(bool onlyInternet);           // back to the main menu
};

extern mcFEHub *HUB;

#endif
