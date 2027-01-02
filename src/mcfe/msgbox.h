// The file name (msgbox.c) and mcFeMsgBox are in the exe. The other names are ours.
#ifndef MCFE_MSGBOX_H
#define MCFE_MSGBOX_H

#include "mcui/group.h"

enum : unsigned int {
	mcFeMsgBoxAccepted = uiInputEvent | 124700,          // comes at once, with a uiItemEventData
	mcFeMsgBoxClosed = uiInputEvent | 124710             // comes when the box has faded out
};

class mcFeMsgBoxWidgets;

// A question over the current screen, with up to four answers. Everything behind it gets darker.
class mcFeMsgBox : public mcUiGroup {
public:
	mcFeMsgBox(const char *name, int priority);
	~mcFeMsgBox();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeMsgBox"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeMsgBox", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();

	// The texts are of the string table. The first answer that is 0 ends the list.
	void SetText(const char *text, const char *answer1, unsigned int value1, const char *answer2, unsigned int value2,
		const char *answer3, unsigned int value3, const char *answer4, unsigned int value4);
	void Select(unsigned int value);

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { Still, Appearing, Disappearing };

	void SetAnswers(const char *answer1, unsigned int value1, const char *answer2, unsigned int value2,
		const char *answer3, unsigned int value3, const char *answer4, unsigned int value4);
	void UpdatePerimeter();

	datRef<mcFeMsgBoxWidgets> Items;     // +0x60
	int State;                           // +0x64
	float FadeEnd;                       // +0x68
	float TextFadeAnimLength;            // +0x6C
	bool HidesWhenAccepted;              // +0x70
	bool Accepted;                       // +0x71
};

#endif
