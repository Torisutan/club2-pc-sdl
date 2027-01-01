// The file name (savegameselect.c), the class name and the names of the four times in the tuning file are in the exe. The other names are ours.
#ifndef MCFE_SAVEGAMESELECT_H
#define MCFE_SAVEGAMESELECT_H

#include "mcui/group.h"
#include "vector/vector4.h"

class mcFeSavegameSelectWidgets;

// The saved games, to go on with one or to start a new one.
class mcFeSavegameSelect : public mcUiGroup {
public:
	mcFeSavegameSelect(const char *name, int priority);
	~mcFeSavegameSelect();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeSavegameSelect"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeSavegameSelect", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void SetInputActive(bool active);
	virtual bool IsMoving();
	virtual bool AcceptsInput();

	// The title screen has the same pictures, so they stay on the screen if the player comes from there or goes back.
	virtual void Show(bool fromTitle);                   // +0xBC
	virtual void Hide(bool fade);                        // +0xC0

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum {
		StateList = 0,
		StateWaiting = 1,                                // the list is on the screen, and a new card would be noticed
		StateLoad = 2,                                   // in the next update, like the ones for Create, UpdateList, ShowList and Back
		StateCreate = 3,
		StateUpdateList = 4,
		StateKeyboard = 5,                               // asks for the name of the player
		StateShowList = 6,
		StateLoading = 7,
		StateCreating = 8,
		StateWithoutSaving = 9,
		StateBack = 10,
		StateDone = 11
	};
	enum { FadeNone, FadeListIn, FadeIn, FadeOut };      // FadeListIn leaves the pictures as they are
	// The keys of the items of the list that are no saved games.
	enum { ItemNoSpace = -8, ItemNewGame = -9, ItemNoCard = -10, ItemInvalid = -7 };

	void UpdatePerimeter();
	void GoBack();
	void CardFinished(int result);

	datRef<mcFeSavegameSelectWidgets> Items; // +0x60
	int State;                           // +0x64
	int Unknown68;
	int Fade;                            // +0x6C
	float FadeEnd;                       // +0x70
	float FadeInAnimLength;              // +0x74
	float FadeInAnimDelay;               // +0x78
	float FadeOutAnimLength;             // +0x7C
	float ListShowDelay;                 // +0x80, not used
	bool ListShown;                      // +0x84
	int Selected;                        // +0x88, the key in the list
	Vector4 Color;                       // +0x8C, of the pictures
};

#endif
