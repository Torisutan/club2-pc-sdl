// The class has no name in the exe. The file name and the names are ours.
#ifndef MCFE_KEYBOARD_H
#define MCFE_KEYBOARD_H

#include "mcui/keyboard.h"

// A keyboard in the colors of the front end.
class mcFeKeyboard : public mcUiKeyboard {
public:
	mcFeKeyboard(const char *name, int priority);
	~mcFeKeyboard();

	virtual void Update();

	void SetIgnoresMessageMode(bool on) { IgnoresMessageMode = on; }

private:
	bool IgnoresMessageMode;             // +0x8E8
};

#endif
