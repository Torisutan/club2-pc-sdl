// The names of the widgets of the front end, by which uiBase finds them. The strings are in the exe, the names of the variables are ours.
#ifndef MCFE_NAMES_H
#define MCFE_NAMES_H

namespace mcFeNames {
	extern const char *Base;             // 0x00662344
	extern const char *WindowMaster;     // 0x00662348
	extern const char *Background;       // 0x0066234C
	extern const char *Smoke;            // 0x00662350
	extern const char *Colors;           // 0x00662354
	extern const char *Perimeter;        // 0x00662358
	extern const char *Flare;            // 0x0066235C
	extern const char *TitleScreen;      // 0x00662360
	extern const char *GameCredits;      // 0x00662364
	extern const char *CheatCodes;       // 0x00662368
	extern const char *SavegameSelect;   // 0x0066236C
	extern const char *SavegameSelectList; // 0x00662370
	extern const char *LanguageSelect;   // 0x00662374
	extern const char *LanguageSelectList;	// 0x00662378
	extern const char *LanguageSelectBigIcons;	// 0x0066237C
	extern const char *MainMenu;         // 0x00662380
	extern const char *CentralNavigator; // 0x00662388
	extern const char *CentralMenu;      // 0x0066238C
	extern const char *CentralIconMenu;  // 0x00662390
	extern const char *CentralBigIcons;  // 0x00662394
	extern const char *CentralVehicles;  // 0x00662398
	extern const char *CentralCarStats;  // 0x0066239C
	extern const char *CentralLogoScroller; // 0x006623A0
	extern const char *NetworkSettingsMenu; // 0x006623B4
	extern const char *NetworkSettingsIconMenu; // 0x006623B8
	extern const char *NetworkSettingsBigIcons; // 0x006623BC
	extern const char *NetworkSettingsNavigator; // 0x006623C0
	extern const char *MemcardUI;        // 0x006623C4
	extern const char *HelpPopup;        // 0x006623C8
	extern const char *NetErrorMessage;  // 0x006623CC
	extern const char *WaitForPlayers;   // 0x006623D0
	extern const char *HostSelect;       // 0x006623D4
	extern const char *QuickMatch;       // 0x006623D8
	extern const char *NetworkLogin;     // 0x006623E0
	extern const char *NetworkUserNames; // 0x006623E4
	extern const char *NetworkSettings;  // 0x006623EC
	extern const char *ControllerConfigScreen; // 0x006623F0
	extern const char *RaceOptions;      // 0x006623F4
	extern const char *RaceOptionsNavigator; // 0x006623FC
	extern const char *RaceOptionsMenu;  // 0x00662400
	extern const char *RaceOptionsIconMenu; // 0x00662404
	extern const char *RaceOptionsBigIcons; // 0x00662408
	extern const char *RaceOptionsVehicles; // 0x0066240C
	extern const char *MainSelectionVar; // 0x00662410, this and the next ones are of type uiVariable
	extern const char *NumberOfPlayersVar; // 0x00662418
	extern const char *NetworkNumberOfPlayersVar; // 0x0066241C
	extern const char *Player1Car;       // 0x00662420
	extern const char *VehiclePlayer2Var; // 0x00662424
	extern const char *Player1Paint;     // 0x00662428
	extern const char *VehicleColorPlayer2Var; // 0x0066242C
	extern const char *CityVar;          // 0x00662430
	extern const char *RaceVar;          // 0x00662434
	extern const char *RaceHookmenVar;   // 0x00662438
	extern const char *ArcadeRaceTypeVar; // 0x0066243C
	extern const char *RaceEditorRaceVar; // 0x00662440
	extern const char *BattleModeVar;    // 0x00662444
	extern const char *AllowedCarsVar;   // 0x00662448
	extern const char *IsRaceCustomizedVar; // 0x0066244C
	extern const char *NetworkTypeVar;   // 0x00662450
	extern const char *LANRoleVar;       // 0x00662454
	extern const char *InternetRoleVar;  // 0x00662458
	extern const char *NetworkConfigVar; // 0x0066245C
	extern const char *NetworkLoginVar;  // 0x00662464
	extern const char *FilterCityVar;    // 0x00662468
	extern const char *FilterRaceTypeVar; // 0x0066246C
	extern const char *FilterAllowedCarsVar; // 0x00662470
	extern const char *FilterPowerUpsModeVar; // 0x00662474
	extern const char *FilterTeamModeVar; // 0x00662478
	extern const char *FilterWeatherVar; // 0x0066247C
	extern const char *FilterTimeOfDayVar; // 0x00662480
	extern const char *FilterRaceHookmenVar; // 0x00662484
	extern const char *FilterRaceIndexVar; // 0x00662488
	extern const char *FilterHostNameVar; // 0x00662490
	extern const char *EntryTypeVar;     // 0x0066249C
	extern const char *TimeOfDayVar;     // 0x006624A0
	extern const char *WeatherVar;       // 0x006624A4
	extern const char *TrafficVar;       // 0x006624A8
	extern const char *PedestriansVar;   // 0x006624AC
	extern const char *CopsVar;          // 0x006624B0
	extern const char *PowerUpsModeVar;  // 0x006624B4
	extern const char *AIOpponentsOnOffVar; // 0x006624B8
	extern const char *NumPlayersPerTeamVar; // 0x006624BC
	extern const char *NumAIPlayersVar;  // 0x006624C0
	extern const char *TeamModeVar;      // 0x006624C4
	extern const char *TimeLimitVar;     // 0x006624C8
	extern const char *CaptureLimitVar;  // 0x006624CC
	extern const char *AIVehicle1Var;    // 0x006624D0
	extern const char *AIVehicle2Var;    // 0x006624D4
	extern const char *HeavyFlagVar;     // 0x006624D8
	extern const char *VoiceVolumeVar;   // 0x006624DC
	extern const char *MusicVolumeVar;   // 0x006624E0
	extern const char *SfxVolumeVar;     // 0x006624E4
	extern const char *PlayerVehicleVolumeVar; // 0x006624E8
	extern const char *StereoMonoVar;    // 0x006624EC
	extern const char *DevPedsVar;       // 0x006624F0
	extern const char *DevPropsVar;      // 0x006624F4
	extern const char *DevTrafficVar;    // 0x006624F8
	extern const char *DevAIVar;         // 0x006624FC
	extern const char *DevCPVsVar;       // 0x00662500
	extern const char *DevResourcesVar;  // 0x00662504
	extern const char *DevMenusVar;      // 0x00662508

	extern const int VolumeSteps;        // 0x00630F64, 10: how far the sliders for the volumes go
}

#endif
