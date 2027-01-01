// The file name (quickmatchscreen.c) and the class name are in the exe. The other names are ours.
#ifndef MCFE_QUICKMATCHSCREEN_H
#define MCFE_QUICKMATCHSCREEN_H

#include "mcui/group.h"

class mcFeQuickMatchWidgets;

// Looks for internet games with the settings of the menus and shows them one by one. If there is none the player can host one.
class mcFeQuickMatchScreen : public mcUiGroup {
public:
	mcFeQuickMatchScreen(const char *name, int priority);
	~mcFeQuickMatchScreen();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser) { mcUiGroup::FileIO(parser); }
	virtual const char *GetClassName() { return "mcFeQuickMatchScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeQuickMatchScreen", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum {
		StateSearching = 0,
		StateList = 1,
		StateNoMatches = 2,                              // the message about it is on the screen
		StateLeaving = 3
	};
	enum { AnswerHost = 1, AnswerBack = 2 };

	void UpdatePerimeter();
	void Search();
	static void Unknown5C3560();                         // empty, one of many at 0x005C3560

	int Match;                           // +0x60, the one that is on the screen
	bool Visible;                        // +0x64
	int State;                           // +0x68
	datRef<mcFeQuickMatchWidgets> Items; // +0x6C
};

#endif
