// mcFePerimeter is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_PERIMETER_H
#define MCFE_PERIMETER_H

#include "mcui/perimeter.h"

class sndControl;

class mcFePerimeter : public mcUiPerimeter {
public:
	enum Layout {
		LayoutTitle, LayoutSavegameSelect, LayoutMainMenu, LayoutControllerConfig, LayoutWaitForPlayers, LayoutHostSelect,
		LayoutNetworkLogin, LayoutGameCredits, LayoutLanguageSelect, LayoutCheatCodes
	};
	// The animations from one layout to another. From the main menu to most of the others, and back.
	enum Transition {
		TitleToSavegameSelect, SavegameSelectToTitle,
		ToMainMenu, FromMainMenu,
		ToControllerConfig, FromControllerConfig,
		ToWaitForPlayers, FromWaitForPlayers,
		ToHostSelect, FromHostSelect,
		HostSelectToWaitForPlayers, WaitForPlayersToHostSelect,
		ToNetworkLogin, FromNetworkLogin,
		ToGameCredits, FromGameCredits,
		ToLanguageSelect, FromLanguageSelect,
		ToCheatCodes, FromCheatCodes,
		ToSavegameSelect
	};

	mcFePerimeter(const char *name, int priority);       // 0x004388B0

	~mcFePerimeter();

	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFePerimeter"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFePerimeter", name)) return true; return mcUiPerimeter::IsClass(name); }

	virtual void SetButton(int button, const wchar_t *text, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);
	// The text is one of the string table. The base class has another method for that, which always fades.
	virtual void SetTranslatedButton(int button, const char *identifier, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);

	void SetLayout(int layout, int transition, bool animate);	// 0x004390B0

	void ClearButtons();

private:
	enum { LayoutCount = 10, TransitionCount = 20 };

	// Where everything is while a screen is open.
	struct LayoutData {
		float TopPosX;                       // +0x00
		float TopPosY;                       // +0x04
		float BottomPosX;                    // +0x08
		float BottomPosY;                    // +0x0C
		float TopBarAlpha;                   // +0x10
		float BottomBarAlpha;                // +0x14
		bool HasFlare;                       // +0x18
		ButtonPosition Text[ButtonCount];    // +0x1C
	};

	// How a change from one layout to another goes, in seconds.
	struct Timing {
		float PositionTimingX;               // +0x00
		float PositionTimingY;               // +0x04
		float PositionDelay;                 // +0x08
		bool PositionXBeforeY;               // +0x0C
		float TopBarAlphaTiming;             // +0x10
		float TopBarAlphaDelay;              // +0x14
		float BottomBarAlphaTiming;          // +0x18
		float BottomBarAlphaDelay;           // +0x1C
		float ButtonPosSwitchDelay;          // +0x20
	};

	LayoutData Layouts[LayoutCount];     // +0xF8, of the tuning file, by Layout
	Timing Timings[TransitionCount];     // +0x648, by Transition
	int CurrentLayout;                   // +0x918
	int CurrentTransition;               // +0x91C
	LayoutData Current;                  // +0x920, what is on the screen
	LayoutData Last;                     // +0x9A8, what was there when the change began
	float PositionXEnd;                  // +0xA30, when each part of the change is over
	float PositionYEnd;                  // +0xA34
	float TopBarAlphaEnd;                // +0xA38
	float BottomBarAlphaEnd;             // +0xA3C
	float ButtonPosSwitchTime;           // +0xA40
	bool ButtonsSwitched;                // +0xA44
	bool ButtonsCleared;                 // +0xA45, the next texts do not fade in
	sndControl *StopSound;               // +0xA48, when the frame has arrived
	bool StopSoundPlayed;                // +0xA4C
	bool Silent;                         // +0xA4D, for the first change
};

#endif
