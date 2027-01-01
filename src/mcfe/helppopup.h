// The file name (helppopup.c), mcFeHelpPopup and MsgFadeDuration are in the exe. The other names are ours.
#ifndef MCFE_HELPPOPUP_H
#define MCFE_HELPPOPUP_H

#include "mcfe/hub.h"
#include "mcui/group.h"

#include <wchar.h>

class mcFeHelpPopupWidgets;

// A text over the current screen.
class mcFeHelpPopup : public mcUiGroup {
public:
	mcFeHelpPopup(const char *name, int priority);
	~mcFeHelpPopup();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeHelpPopup"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeHelpPopup", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();

	void Open(const wchar_t *text);

	static bool Exists;

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	// How far an animation is that takes length seconds and is over at the time end.
	float GetProgress(float end, float length);
	void UpdatePerimeter();

	datRef<mcFeHelpPopupWidgets> Items;  // +0x60
	float MsgFadeDuration;               // +0x64
	sndControl *OpenSound;               // +0x68
	float FadeEnd;                       // +0x6C
	bool Shown;                          // +0x70
	const wchar_t *Text;                    // +0x74
};

inline uiRef<mcFeHelpPopup> mcFEHub::GetHelpPopup() const { return Widgets->HelpPopup; }

#endif
