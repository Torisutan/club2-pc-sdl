// The file name (hostselectscreen.c), the class name, NetworkingPostQuit, JoinMatch and the names with values in the tuning file are in the
// exe. The other names are ours.
#ifndef MCFE_HOSTSELECTSCREEN_H
#define MCFE_HOSTSELECTSCREEN_H

#include "mcfe/fade.h"
#include "mcui/group.h"
#include "vector/vector4.h"

class mcFeHostSelectWidgets;
class sndControl;

// The list of the network games that were found.
class mcFeHostSelectScreen : public mcUiGroup {
public:
	mcFeHostSelectScreen(const char *name, int priority);
	~mcFeHostSelectScreen();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeHostSelectScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeHostSelectScreen", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();

	void NetworkingPostQuit(int peer, int reason, bool wasHost);
	int GetState() const { return State; }

	enum {
		StateList = 0,
		StatePassword = 1,                               // the keyboard is on the screen
		StateNat = 2,                                    // looks for a way to the host
		StateJoining = 3,
		StateWrongPassword = 4,                          // the message about it is on the screen
		State5 = 5,
		StateLocked = 6,                                 // the message about it is on the screen
		StateJoined = 7,
		StateLeaving = 8,
		StateShowBadCar = 9,                             // the message follows in the next update
		StateJoin = 10,                                  // joins in the next update
		StateCheckPassword = 11,                         // asks for the password in the next update if there is one
		StateBadCar = 12,                                // the message about it is on the screen
		StateSearchFailed = 13,                          // the message about it is on the screen
		StateError = 14                                  // another message is on the screen
	};

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { TextNone, TextSearching, TextNoGames };

	void JoinMatch(int match, const char *password);
	int GetSelectedMatch();                              // the one with the cursor, or -1
	void SelectMatch(int match);
	void UpdatePerimeter();
	void Search();
	static void Unknown5C3560();                         // empty, one of many at 0x005C3560

	datRef<mcFeHostSelectWidgets> Items; // +0x60
	unsigned int SearchTime;             // +0x64, when the search began
	int State;                           // +0x68
	Vector4 SearchingColor;              // +0x6C, "mSearchingColor" in the tuning file
	Vector4 NoGamesColor;                // +0x7C, "mNoGamesColor"
	Vector4 TextShadowColor;             // +0x8C
	mcFeFade SearchingFade;              // +0x9C
	mcFeFade NoGamesFade;                // +0xB4
	mcFeFadeTiming SearchingAnimConfig;  // +0xCC, "mSearchingAnimConfig"
	mcFeFadeTiming NoGamesAnimConfig;    // +0xD4, "mNoGamesAnimConfig"
	float TextScale;                     // +0xDC
	int ShadowOffsetX, ShadowOffsetY;    // +0xE0
	int VisibleText;                     // +0xE8
public:
	bool SearchByName;                   // +0xEC, for the game of one host
private:
	float JoinTime;                      // +0xF0, when it began to connect
	bool ConnectingShown;                // +0xF4
	bool AnyPassword;                    // +0xF5, a game in the list has one
	int NatMatch;                        // +0xF8, or -1
	__int64 BadCarMatch;                 // +0x100, the key of the match that does not allow the car
	__int64 PasswordMatch;               // +0x108, the key of the match that wants the password
	int SelectedMatch;                   // +0x110, or -1
	sndControl *AcceptSound;             // +0x114
};

#endif
