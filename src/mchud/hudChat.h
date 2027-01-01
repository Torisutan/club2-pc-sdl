// The file name is hudChat.c. The class names are in the exe; the other names are ours.
#ifndef MCHUD_HUDCHAT_H
#define MCHUD_HUDCHAT_H

#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "mcui/keyboard.h"
#include "ui/base.h"
#include "ui/input.h"

class hudChatBox;

// The keyboard to write a message with. The front end is not there during a race, so this has a uiBase of its own.
class hudChatShared : public hudShared {
public:
	hudChatShared();
	~hudChatShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudChatShared"; }

	uiRef<uiBase> Base;                  // +0x10
	uiRef<uiInput> Input;                // +0x14
	uiRef<mcUiKeyboard> Keyboard;        // +0x18
};

// The messages of the other players, and the keyboard to answer them.
class hudChat : public hudElement {
public:
	hudChat();
	~hudChat();

	virtual const char *GetClassName() { return "hudChat"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void Reset();
	virtual void Update();

	void Init(int player, hudHud *hud, int anchor);
	void AddMessage(const char *text, int player);
	void SetActive(bool active);         // shows the keyboard
	bool IsActive();

private:
	DataSingleton<hudChatShared> Shared; // +0x30
	hudChatBox *ChatBox;                 // +0x34
	bool ChatBoxVisible;                 // +0x38
};

#endif
