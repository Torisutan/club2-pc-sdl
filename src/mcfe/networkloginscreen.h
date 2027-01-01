// The file name (networkloginscreen.c), the class name and the names with values in the tuning file are in the exe. The other names are ours.
#ifndef MCFE_NETWORKLOGINSCREEN_H
#define MCFE_NETWORKLOGINSCREEN_H

#include "mcfe/fade.h"
#include "mcui/group.h"
#include "vector/vector4.h"

class mcFeNetworkLoginWidgets;

// Logs the player in for internet games, or out if he is logged in.
class mcFeNetworkLoginScreen : public mcUiGroup {
public:
	mcFeNetworkLoginScreen(const char *name, int priority);
	~mcFeNetworkLoginScreen();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeNetworkLoginScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeNetworkLoginScreen", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool Unknown44() { return false; }

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum {
		StateNone = 0,
		StateLogOut = 1,                                 // in the next update
		StateLogIn = 2,                                  // as soon as the text about it has faded in
		StateLoggingIn = 3,
		StateFailed = 4,                                 // the message about it is on the screen
		StateLoggedOut = 5,                              // the text about it fades in
		StateLoggedIn = 6,                               // the text about it fades in
		StateDone = 7
	};

	void ShowLoggedIn();

	int State;                           // +0x60
	datRef<mcFeNetworkLoginWidgets> Items; // +0x64
	Vector4 LoggingInTextColor;          // +0x68
	Vector4 LoginSucceededTextColor;     // +0x78
	Vector4 LoggedOutTextColor;          // +0x88
	Vector4 LoginMessageTextColor;       // +0x98
	Vector4 TextShadowColor;             // +0xA8
	float TextScale;                     // +0xB8
	int ShadowOffsetX, ShadowOffsetY;    // +0xBC
	mcFeFade LoggingInFade;              // +0xC4
	mcFeFade LoginSucceededFade;         // +0xDC
	mcFeFade LoggedOutFade;              // +0xF4
	mcFeFade LoginMessageFade;           // +0x10C, of a text that is never shown
	mcFeFadeTiming LoggingInTextAnim;    // +0x124
	mcFeFadeTiming LoginSucceededTextAnim; // +0x12C
	mcFeFadeTiming LoggedOutTextAnim;    // +0x134
	mcFeFadeTiming LoginMessageTextAnim; // +0x13C
};

#endif
