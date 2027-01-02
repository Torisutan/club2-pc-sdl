// The file name (networkwaitforplayersscreen.c), the class names mcFeNetworkWaitForPlayersScreen and mcFeChatListMenu, AddItem,
// ReceivedNewCustomRace, ReceivedNewRaceConfig, AutoAssignColorsForNeutralTeamMembers, NetworkingPostQuit, UpdateRaceInfo,
// UpdateAllowedCars and mLines (Lines) are in the exe. The other names are ours.
#ifndef MCFE_NETWORKWAITFORPLAYERSSCREEN_H
#define MCFE_NETWORKWAITFORPLAYERSSCREEN_H

#include "mcfe/fade.h"
#include "mcfe/hostselectscreen.h"
#include "mcfe/hub.h"
#include "mcfe/listmenu.h"
#include "mcgame/mcdata.h"
#include "mcui/group.h"

class mcFeNetworkWaitForPlayersWidgets;
class sndControl;

// The players with their connection and their car. The player of this machine can change his car in the list. The exe has only the class
// name of the base.
class mcFePlayerListMenu : public mcUiListMenu {
public:
	mcFePlayerListMenu(const char *name, int priority);
	~mcFePlayerListMenu();

	virtual void Update();                               // 0x004246D0
	virtual void FileIO(datParser &parser);
	virtual void Clear(bool onlyNext);
	virtual void UpdateInput();                          // 0x004233F0
	virtual void GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse);

	// connection is one of the PING_ values of mcFeInternet. The last argument is not used.
	void AddPlayer(long long key, const wchar_t *name, int car, bool local, bool valid, int connection, int unused);
	void Reset();
	void SendCar(bool now);

	// The cars that the player can change to.
	void ClearCars() { CarCount = 0; }
	void AddCar(int car) { Cars[CarCount] = car; CarCount++; }
	void SetCanChangeCar(bool on) { CanChangeCar = on; }

	bool IsPlayerValid(int row) const { return (ValidMask & (1 << row)) != 0; }
	int GetLocalRow() const { return LocalRow; }
	float GetCarChangeTime() const { return CarChangeTime; }

	enum { MaxCars = 32 };
	enum { ColumnConnection, ColumnName, ColumnLeft, ColumnCar, ColumnRight, NumColumns };
	enum { TextureNone, TextureArrowLeft, TextureArrowRight, TexturePingError, TexturePingUnknown, TexturePingPending, TexturePing0, TexturePing1,
		TexturePing2, TexturePing3, TexturePing4, TextureCount };
	enum { NumTeams = 3 };

private:
	bool IsMouseOnArrow(bool left);

	gfxTexture *Textures[TextureCount];  // +0x1E8
	int LocalRow;                        // +0x214, the player of this machine
	unsigned int ValidMask;              // +0x218
	int RowCount;                        // +0x21C
	int CarCount;                        // +0x220
	bool CanChangeCar;                   // +0x224
	float CarChangeTime;                 // +0x228, or 0 if the others know the car
	int Cars[MaxCars];                   // +0x22C, the ones to choose from
	Vector4 Multiplier;                  // +0x2AC
	Vector4 TeamColors[NumTeams];        // +0x2BC
	Vector4 CursorTeamColors[NumTeams];  // +0x2EC
};

// The last lines of the chat, in the colors of the players.
class mcFeChatListMenu : public mcFeListMenu {
public:
	mcFeChatListMenu(const char *name, int priority);
	~mcFeChatListMenu();

	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual void GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse);

	void AddItem(int player, const wchar_t *name, const char *text);	// 0x004226C0
	void Reset() { LineCount = 0; }

	enum { MaxLines = 8, LineLength = 51 };

private:
	unsigned int LineCount;              // +0x200
	wchar_t Lines[MaxLines][LineLength];	// +0x204
	unsigned char LinePlayers[MaxLines]; // +0x534
	Vector4 LineColors[mcRaceConfig::MaxPlayers];	// +0x53C, "LineColor0" and so on in the tuning file
};

// The players of a network game before the race.
class mcFeNetworkWaitForPlayersScreen : public mcUiGroup {
public:
	mcFeNetworkWaitForPlayersScreen(const char *name, int priority);
	~mcFeNetworkWaitForPlayersScreen();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeNetworkWaitForPlayersScreen"; }
	virtual bool IsClass(const char *name)
	{
		if (!strcmp("mcFeNetworkWaitForPlayersScreen", name)) return true;
		return mcUiGroup::IsClass(name);
	}

	virtual void Show();                                 // 0x00426180
	virtual void Hide();                                 // 0x00422F50
	virtual bool IsMoving();                             // 0x00422FF0
	virtual bool AcceptsInput();
	virtual bool HasAcceptSound();

	void ReceivedNewCustomRace();
	void ReceivedNewRaceConfig();                        // 0x004247E0
	void StartCountdown();                               // 0x004237A0
	void StopCountdown();                                // 0x004238C0

	void ResetCountdown();                               // 0x00422ED0, a guess
	void HandleHostInfo(netPacket *packet, const netAddress &from);
	void AddChatMessage(const char *text, int player, const wchar_t *name);	// 0x00422EF0
	void NetworkingPostQuit(int peer, int reason, bool wasHost);	// 0x00424860

	void Leave();
	void RemoveExtraTeamMembers(bool onlyPresent);
	void AutoAssignColorsForNeutralTeamMembers();

	// The names of StateHostLost, StateExitingAfterHostLost and StateQuitting follow the messages of NetworkingPostQuit.
	enum {
		StateCreateFailed = 1,                           // the message about it is on the screen
		StateSearching = 2,                              // for a host in the local network
		StateJoining = 3,
		StateWaiting = 4,                                // for the other players
		State5 = 5,                                      // a message; the player leaves after it
		State6 = 6,
		StateHostLost = 7,                               // the message about it is on the screen
		StateMismatchedUnlocks = 8,                      // the message follows in the next update
		StateExitingAfterHostLost = 9,
		StateExitingAfterCreateFailed = 10,
		StateStartingRace = 11,
		StateConfirmingExitHostLost = 12,                // the host has gone while the question is on the screen
		StateShowHostLost = 13,                          // the message follows in the next update
		StateConfirmingExit = 14,
		StateQuitting = 15,
		StateChatKeyboard = 16,
		StateClosingChatKeyboard = 17
	};

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	void AddAllowedCar(int car);
	void UpdateAllowedCars();
	void UpdateRaceInfo();
	void ShowQuitMessage(int reason);                    // reason is one of the QUIT_ values of netPeerManager
	void UpdateText(mcFeFade &fade, const uiRef<uiWidget> &text, Vector4 color, const Vector4 &multiplier, float scale);
	void StartRace();
	void UpdatePerimeter();
	void Unknown5C3560();                                // empty, one of many at 0x005C3560

public:
	datRef<mcFeNetworkWaitForPlayersWidgets> Items;      // +0x60
	Vector4 DescriptionTextColor;                        // +0x64
	Vector4 WaitingForDataTextColor;                     // +0x74
	Vector4 RaceStartingTextColor;                       // +0x84
	Vector4 TextShadowColor;                             // +0x94
	Vector4 DescriptionTextShadowColor;                  // +0xA4
	float StateTime;                                     // +0xB4, when it began to search or to join
	float TextScale;                                     // +0xB8
	float RaceStartTextScale;                            // +0xBC
	int ShadowOffsetX, ShadowOffsetY;                    // +0xC0
	mcFeFadeTiming DescriptionTextAnim;                  // +0xC8
	mcFeFadeTiming WaitingForDataTextAnim;               // +0xD0
	mcFeFadeTiming RaceStartingAnimConfig;               // +0xD8
	mcFeFade DescriptionTextFade;                        // +0xE0
	mcFeFade WaitingForDataTextFade;                     // +0xF8
	mcFeFade ClientRaceStartingFade;                     // +0x110, instead of the next two if this machine is not the host
	mcFeFade RaceStartingFade;                           // +0x128
	mcFeFade RaceStarting3Fade;                          // +0x140, the countdown
	mcFeFade RaceStarting2Fade;                          // +0x158
	mcFeFade RaceStarting1Fade;                          // +0x170
	mcFeFade RaceStartingGoFade;                         // +0x188
	mcFeFade RaceStartingNumPlayersFade;                 // +0x1A0
	bool HasRaceConfig;                                  // +0x1B8
	bool HidePlayers;                                    // +0x1B9, the list goes as soon as it does not move
	bool CreateFailureShown;                             // +0x1BA
	bool ConfirmingBoot;                                 // +0x1BB, asks whether a player shall be thrown out
	unsigned int BootIP;                                 // +0x1BC, the address of that player
	int State;                                           // +0x1C0
	bool Leaving;                                        // +0x1C4, this machine has left the game, a guess
	bool HostLost;                                       // +0x1C5
	unsigned int CountdownStart;                         // +0x1C8, or 0 without a countdown
	unsigned int LastCountdownTime;                      // +0x1CC, how long the countdown was running in the last update
	sndControl *SelectSound;                             // +0x1D0
	int QuitReason;                                      // +0x1D4, for the message if the game is gone when the screen opens
};

inline uiRef<mcFeHostSelectScreen> mcFEHub::GetHostSelect() const { return Widgets->HostSelect; }
inline uiRef<mcFeNetworkWaitForPlayersScreen> mcFEHub::GetWaitForPlayers() const { return Widgets->WaitForPlayers; }

#endif
