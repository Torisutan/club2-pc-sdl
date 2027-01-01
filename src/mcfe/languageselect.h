// The file name (languageselect.c), the class name and the names of the four times in the tuning file are in the exe. The other names are ours.
#ifndef MCFE_LANGUAGESELECT_H
#define MCFE_LANGUAGESELECT_H

#include "mcui/group.h"
#include "vector/vector4.h"

class mcFeLanguageSelectWidgets;

// The language of the texts, with a picture for each.
class mcFeLanguageSelect : public mcUiGroup {
public:
	mcFeLanguageSelect(const char *name, int priority);
	~mcFeLanguageSelect();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeLanguageSelect"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeLanguageSelect", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual bool AcceptsInput();
	virtual bool HasCancelSound() { return !FirstStart; }

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { StateActive, StateDone };
	enum { FadeNone, FadeListIn, FadeIn, FadeOut };      // as in mcFeSavegameSelect. Nothing starts one.

	void UpdatePerimeter();

	datRef<mcFeLanguageSelectWidgets> Items; // +0x60
	int State;                           // +0x64
	int Fade;                            // +0x68
	float FadeEnd;                       // +0x6C
	float FadeInAnimLength;              // +0x70
	float FadeInAnimDelay;               // +0x74, not used
	float FadeOutAnimLength;             // +0x78
	float ListShowDelay;                 // +0x7C, not used
	bool ListShown;                      // +0x80

public:
	bool FirstStart;                     // +0x81, the player has to choose before anything else, a guess

private:
	int Selected;                        // +0x84, a txtLanguage::eLanguage
	Vector4 Color;                       // +0x88, not used
};

#endif
