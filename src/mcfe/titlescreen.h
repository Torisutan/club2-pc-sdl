// The file name (titlescreen.c), the class name and the names of the values in the tuning file are in the exe. The other names are ours.
#ifndef MCFE_TITLESCREEN_H
#define MCFE_TITLESCREEN_H

#include "mcui/group.h"
#include "vector/vector4.h"

class mcFeTitleScreenWidgets;

// The first screen, which asks for a key.
class mcFeTitleScreen : public mcUiGroup {
public:
	mcFeTitleScreen(const char *name, int priority);
	~mcFeTitleScreen();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeTitleScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeTitleScreen", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();
	virtual bool Unknown44() { return false; }
	virtual bool HasCancelSound() { return false; }
	virtual void Show(bool first);                       // first: when the front end comes up

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { Still, ShowingAll, ShowingText, HidingText };
	enum { Normal, AskingToQuit };
	enum { AnswerYes = 1, AnswerNo };

	void UpdatePerimeter();

	datRef<mcFeTitleScreenWidgets> Items;                // +0x60
	int State;                                           // +0x64
	float AnimEnd;                                       // +0x68
	float FadeInAnimLength;                              // +0x6C
	float FadeInAnimDelay;                               // +0x70
	float FadeOutAnimLength;                             // +0x74
	Vector4 PressStartColor;                             // +0x78
	int Mode;                                            // +0x88
	Vector4 ImageColor;                                  // +0x8C, what is on the screen
	Vector4 TextColor;                                   // +0x9C
};

#endif
