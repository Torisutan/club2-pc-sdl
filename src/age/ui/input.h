// The file name is as those of the other classes; uiInput and GetEventIdMatchingKeyId are in the exe. Every other name here is ours.
#ifndef UI_INPUT_H
#define UI_INPUT_H

#include "ui/widget.h"

enum : unsigned int {
	uiInputAccept = uiNotice | 3000,
	uiInputCancel = uiNotice | 3001,
	uiInputUp = uiNotice | 3002,
	uiInputDown = uiNotice | 3003,
	uiInputLeft = uiNotice | 3004,
	uiInputRight = uiNotice | 3005,
	uiInputStart = uiNotice | 3020,
	uiInputSelect = uiNotice | 3021,
	uiInputExtra1 = uiNotice | 3050,
	uiInputExtra2 = uiNotice | 3051,
	uiInputExtra3 = uiNotice | 3052,
	uiInputExtra4 = uiNotice | 3053,
	uiInputAny = 0x80000000 | 3100       // stands for all of these
};

class ioPad;

// Turns the keyboard and the pads into the events that menus work with. A key that is held down is sent again and again.
class uiInput : public uiWidget {
public:
	enum Key {
		Accept, Cancel, Start, Select,
		Up, Down, Left, Right,
		Extra1, Extra2, Extra3, Extra4,
		KeyCount
	};

	// The devices to read. Each pad has the last three.
	enum {
		Keyboard = 0x1,
		PadDirections = 0x10,
		PadStick = 0x20,
		PadExtras = 0x40,
		PadAll = PadDirections | PadStick | PadExtras,
		PadShift = 4
	};

	// Keys that block each other when both are down.
	enum {
		UpBlocksDown = 1,
		LeftBlocksRight = 2,
		CancelBlocksAccept = 4,
		StartBlocksAccept = 8
	};

	uiInput(const char *name, const uiRef<uiMaster> &master);
	~uiInput();

	virtual void Update();
	virtual void AddReceiver(const uiRef<uiWidget> &receiver, unsigned int event, uiEventMethod method);
	virtual void RemoveReceiver(const uiRef<uiWidget> &receiver, unsigned int event);
	virtual const char *GetClassName() { return "uiInput"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiInput", name)) return true; return uiWidget::IsClass(name); }

	void Reset();
	bool IsKeySent(int key);
	bool IsKeyDown(int key);
	bool IsKeyPressed(int key);

	void SetDevices(int devices);
	void SetScanCode(int key, int scanCode);
	void SetButton(int key, unsigned int button);

	static void InitClass();
	static void SetDefaultDevices(int devices);
	static void SetDefaultScanCode(int key, int scanCode);

private:
	// A button of a pad and the place of its pressure in the data of the pad.
	struct Pressure {
		unsigned int Button;
		int Index;
	};

	unsigned int GetEventIdMatchingKeyId(int key);
	bool IsKeyDue(int key);
	bool IsKeyAllowed(int key, const bool *down, int blocks);

	void ReadStick(int pad, bool *down);
	void ReadKeys(bool *down);

	void AddStickStrength(float x, float y);
	static float GetPressure(const ioPad &pad, unsigned int button);
	float GetButtonStrength(int pad, int key);
	void ReadStickStrength(int pad);
	void ReadButtonStrengths(int pad);
	void ReadDirectionStrengths(int pad);
	void ReadExtraStrengths(int pad);
	void ReadStrengths();

	int Devices;                         // +0x48
	int Blocks;                          // +0x4C
	unsigned int Buttons[KeyCount];      // +0x50, of a pad
	int ScanCodes[KeyCount];             // +0x80
	bool Repeats[KeyCount];              // +0xB0
	float StickThreshold;                // +0xBC
	float KeyStrength;                   // +0xC0
	bool KeysDown[KeyCount];             // +0xC4
	bool LastKeysDown[KeyCount];         // +0xD0
	float SendTimes[KeyCount];           // +0xDC
	float Strengths[KeyCount];           // +0x10C
	bool FirstSend[KeyCount];            // +0x13C, the key has not been repeated yet
	bool KeysSent[KeyCount];             // +0x148, in this update
	bool IgnoreKeysDown;                 // +0x154, keys that are down already do not count

	static unsigned int DefaultButtons[KeyCount];
	static int DefaultScanCodes[KeyCount];
	static bool DefaultRepeats[KeyCount];
	static Pressure Pressures[KeyCount];
	static bool Initialized;
	static int DefaultDevices;
	static int DefaultBlocks;
	static float RepeatInterval;
	static float RepeatDelay;
	static float DefaultStickThreshold;
	static float DefaultKeyStrength;
};

#endif
