// The file name (keyboard.c) and the names in the tuning file are in the exe. The class has no name there: GetClassName returns "uiWidget".
// The other names are ours.
#ifndef MCUI_KEYBOARD_H
#define MCUI_KEYBOARD_H

#include "text/format.h"
#include "ui/widget.h"
#include "vector/vector4.h"

class gfxTexture;
class sndControl;
class txtFontTex;

enum {
	mcUiKeyboardAccepted = uiInputEvent | 141200,
	mcUiKeyboardCancelled = uiInputEvent | 141201
};

// A key of mcUiKeyboard.
class mcUiKey {
public:
	enum Action {
		Space, Backspace, Accept, Character, Shift,
		SetText = 10,                    // writes the text into the key that is selected next
		Back,
		SavedText                        // a text of the player, for messages
	};

	mcUiKey() { PressTime = 0.0f; Text = 0; ShiftText = 0; }
	~mcUiKey() { delete[] Text; delete[] ShiftText; }

	void SetTextTo(const char *text);
	void SetShiftText(const char *text);

	unsigned char Columns;               // +0x00, its width
	unsigned char Rows;                  // +0x01
	short Action;                        // +0x02
	float PressTime;                     // +0x04, a guess: nothing reads it
	char *Text;                          // +0x08
	char *ShiftText;                     // +0x0C
};

// Keys to write a text with. The keyboard of the PC works too, and this version draws only the text and no keys. There can be a page
// with texts that the player has saved.
class mcUiKeyboard : public uiWidget {
public:
	mcUiKeyboard(const char *name, int priority);
	~mcUiKeyboard();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);

	// Which keys Create makes. The parentheses, quotes and signs are in several groups.
	enum {
		KEYS_DIGITS = 0x01,
		KEYS_DIGITS_WITH_SIGNS = 0x02,
		KEYS_LETTERS = 0x04,
		KEYS_8 = 0x08,
		KEYS_10 = 0x10,
		KEYS_20 = 0x20,
		KEYS_SAVED_TEXTS = 0x40,
		KEYS_80 = 0x80
	};
	// size is that of the text, with the 0 at its end.
	virtual void Create(int rows, int columns, int size, const char *text, int keys);

	void Show(bool atOnce);
	void Hide(bool atOnce);
	bool IsFading();
	void SetText(const char *text);
	const char *GetText() const { return Text; }
	bool IsInSavedTexts() const { return InSavedTexts; }
	void ShowDuplicateName();                            // tells that another one has this name
	void ResetCursor();                                  // goes back to the first key
	void SetCursorToCurrentKey();
	void SetCursorToAcceptKey() { CurrentKey = AcceptKey; SetCursorToCurrentKey(); }

	enum { COLOR_KEY, COLOR_CHAR, COLOR_SELECT };
	void SetColor(int which, const Vector4 &color);

private:
	enum { MaxKeys = 100, MaxSavedTexts = 10, NoKey = 250 };
	// The directions of MoveSavedText.
	enum { Up = -1, Down = 1, Left = 3, Right = 5 };

	mcUiKey *MakeKey(const char *text, const char *shiftText, int rows, int columns, int action);
	mcUiKey *GetKey(int row, int column);
	bool IsTextEmpty();
	void MoveRow(signed char step);
	void MoveColumn(signed char step);
	void MoveCursor(bool vertical, bool forward);
	void MoveSavedText(int direction);
	void ToggleSavedTexts();
	void LoadSavedTexts();
	void SaveText(const char *text, int index);
	unsigned char GetLastRow() const { if (Rows) return Rows - 1; return 0; }
	void SetCursorToAccept() { Column = 4; Row = GetLastRow(); CurrentKey = AcceptKey; InSavedTexts = false; }
	void PressKey(mcUiKey *key);
	void PressBackspace(mcUiKey *key);
	void PressSavedTextKey(mcUiKey *key);

	bool Unknown48;                      // +0x48
	bool Created;                        // +0x49
	bool ShiftDown;                      // +0x4A
public:
	bool Accepted;                       // +0x4B, until the owner clears it
	bool Cancelled;                      // +0x4C
private:
	bool InSavedTexts;                   // +0x4D
	bool Saving;                         // +0x4E, the next saved text that is pressed gets the text
	bool Visible;                        // +0x4F
	unsigned char Message;               // +0x50, any other number shows the same one as 1
	unsigned char Row;                   // +0x51, of the cursor
	unsigned char Rows;                  // +0x52
	unsigned char Column;                // +0x53
	unsigned char Columns;               // +0x54
	unsigned char CurrentKey;            // +0x55, these are indices into Keys
	unsigned char SavedTextKeys[MaxSavedTexts];            // +0x56, with Back and SetText at the end
	unsigned char SpaceKey;              // +0x60
	unsigned char BackspaceKey;          // +0x61
	unsigned char SetTextKey;            // +0x62, or NoKey if there are no saved texts
	unsigned char AcceptKey;             // +0x63
	int SavedText;                       // +0x64, the selected one
	int MaxLength;                       // +0x68
	int X;                               // +0x6C
	int Y;                               // +0x70
	int CharHeight;                      // +0x74, or -1 if it is not measured yet
	int TextX;                           // +0x78
	int TextY;                           // +0x7C
	int KeySpace;                        // +0x80
	float TextScale;                     // +0x84
	float Alpha;                         // +0x88, 0 to 255
	float FadeInDelay;                   // +0x8C
	float FadeOutDelay;                  // +0x90
	float FadeStart;                     // +0x94, or 0
	float MessageTime;                   // +0x98, that is left
	mcUiKey *Keys[MaxKeys];              // +0x9C, a wide key is in here several times
	char *Text;                          // +0x22C
	char Unknown230[0x640];              // +0x230
	gfxTexture *Texture;                 // +0x870
	Vector4 KeyColor;                    // +0x874
	Vector4 CharColor;                   // +0x884
	Vector4 SelectColor;                 // +0x894
	sndControl *Sound;                   // +0x8A4
	txtFormat Format;                    // +0x8A8

	static txtFontTex *Font;
};

// Copies a text without the spaces at its start and end. Returns the length.
int mcUiTrimText(char *dest, int size, const char *text);

#endif
