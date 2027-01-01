// The file name is in the exe, next to the allocations.
#include <new>
#include "mcui/keyboard.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "input/keyboard.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/input.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <string.h>


// Create (0x0044E7D0) and MoveCursor (0x0044EF50) are in docs/wip/mcui_keyboard.c.
// #line gives an allocation its original line number, which the exe holds.

txtFontTex *mcUiKeyboard::Font;                          // 0x006957E8

// 0x0044D560
void mcUiKey::SetTextTo(const char *text)
{
	if (Text)
		delete[] Text;
#line 48
	Text = NEW char[strlen(text) + 1];
	strcpy(Text, text);
}

// 0x0044D5B0
void mcUiKey::SetShiftText(const char *text)
{
	if (ShiftText)
		delete[] ShiftText;
#line 55
	ShiftText = NEW char[strlen(text) + 1];
	strcpy(ShiftText, text);
}

// 0x0044E530
mcUiKeyboard::mcUiKeyboard(const char *name, int priority) : uiWidget(name, 0, true, true)
{
	SetTuned(true);
	SetFileFromMaster(true);
	AddToMaster(priority);
	FadeInDelay = 0.75f;
	FadeOutDelay = 0.0f;
	Alpha = 0.0f;
	FadeStart = 0.0f;
	Visible = false;
	MessageTime = 0.0f;
	Texture = gfxGetTexture("ui_keyboardparts", false, false);
	Font = txtGetFontTex("chat", false);
	Text = 0;
	Unknown48 = false;
	Accepted = false;
	Cancelled = false;
	Row = 0;
	Column = 0;
	CurrentKey = 0;
	TextX = 2;
	TextY = 0;
	KeySpace = 23;
	MaxLength = 0;
	CharHeight = -1;
	X = 20;
	ShiftDown = false;
	Created = false;
	TextScale = 1.0f;
	Y = 100;
	KeyColor.Set(0.19f, 0.31f, 0.16f, 1.0f);
	CharColor.Set(0.5f, 0.7f, 0.6f, 1.0f);
	SelectColor.Set(0.66f, 1.0f, 0.82f, 1.0f);
	for (int i = 0; i < MaxKeys; i++)
		Keys[i] = 0;
#line 110
	Sound = NEW sndControl("ui:left");
	Saving = false;
	InSavedTexts = false;
	SetTextKey = NoKey;
	Format.Flags = 0;
	Format.SetWordWrap(false);
	Message = 0;
	RefCount++;
	SetActive(false);
	RefCount--;
}

// 0x0044E710
mcUiKeyboard::~mcUiKeyboard()
{
	for (int i = 0; i < MaxKeys; i++) {
		for (int j = i + 1; j < MaxKeys; j++) {
			if (Keys[j] == Keys[i])
				Keys[j] = 0;
		}
		delete Keys[i];
	}
	delete Text;
	txtFreeFontTex(Font);
	if (Texture)
		gfxReleaseTexture(Texture);
	delete Sound;
}

// 0x0044D600
mcUiKey *mcUiKeyboard::MakeKey(const char *text, const char *shiftText, int rows, int columns, int action)
{
#line 150
	mcUiKey *key = NEW mcUiKey;
	key->SetTextTo(text);
	key->SetShiftText(shiftText);
	key->Action = action;
	key->Rows = rows;
	key->Columns = columns;
	return key;
}

// 0x0044D660
mcUiKey *mcUiKeyboard::GetKey(int row, int column)
{
	if (row)
		return Keys[row * Columns + column];
	return Keys[column];
}

// 0x0044D690
void mcUiKeyboard::MoveRow(signed char step)
{
	Row += step;
	if (Row >= Rows) {
		if (step > 0)
			Row = 0;
		else
			Row = Rows - 1;
	}
}

// 0x0044D6C0
void mcUiKeyboard::MoveColumn(signed char step)
{
	Column += step;
	if (Column >= Columns) {
		if (step > 0)
			Column = 0;
		else
			Column = Columns - 1;
	}
}

// 0x0044D6F0
void mcUiKeyboard::SetCursorToCurrentKey()
{
	Row = CurrentKey / Columns;
	Column = CurrentKey % Columns;
}


// 0x0044E7D0
void mcUiKeyboard::Create(int rows, int columns, int size, const char *text, int keys)
{
	MaxLength = size - 1;
#line 167
	Text = NEW char[size];
	SetText(text);
	Rows = rows;
	Columns = columns;
	int index = 0;
	int i;
	if (keys & KEYS_DIGITS) {
		for (; index < 10; index++) {
			char digit[8];
			formatf(digit, sizeof(digit), "%d", index);
			Keys[index] = MakeKey(digit, digit, 1, 1, mcUiKey::Character);
		}
		index += Columns - 10;
	} else if (keys & KEYS_DIGITS_WITH_SIGNS) {
		for (i = 0; i < 10; i++) {
			switch (i) {
			case 0: Keys[index] = MakeKey("0", "!", 1, 1, mcUiKey::Character); break;
			case 1: Keys[index] = MakeKey("1", "?", 1, 1, mcUiKey::Character); break;
			case 2: Keys[index] = MakeKey("2", ",", 1, 1, mcUiKey::Character); break;
			case 3: Keys[index] = MakeKey("3", ".", 1, 1, mcUiKey::Character); break;
			case 4: Keys[index] = MakeKey("4", ";", 1, 1, mcUiKey::Character); break;
			case 5: Keys[index] = MakeKey("5", ":", 1, 1, mcUiKey::Character); break;
			case 6: Keys[index] = MakeKey("6", "-", 1, 1, mcUiKey::Character); break;
			case 7: Keys[index] = MakeKey("7", "(", 1, 1, mcUiKey::Character); break;
			case 8: Keys[index] = MakeKey("8", ")", 1, 1, mcUiKey::Character); break;
			case 9: Keys[index] = MakeKey("9", "=", 1, 1, mcUiKey::Character); break;
			}
			index++;
		}
		index += Columns - 10;
	}
	int count = 0;
	if (keys & KEYS_LETTERS) {
		char letter = 'A';
		for (i = 0; i < 26; i++) {
			char lower[8];
			char upper[8];
			formatf(lower, sizeof(lower), "%c", (char)(letter + ('a' - 'A')));
			formatf(upper, sizeof(upper), "%c", letter);
			Keys[index++] = MakeKey(lower, upper, 1, 1, mcUiKey::Character);
			letter++;
		}
		Keys[index] = MakeKey("KB_Shift", "KB_Shift", 1, 4, mcUiKey::Shift);
		for (i = 1; i < Keys[index]->Columns; i++)
			Keys[index + i] = Keys[index];
		index += i;
		count += 30;
	}
	if (keys & KEYS_8) {
		Keys[index++] = MakeKey("?", "?", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("!", "!", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(".", ".", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(",", ",", 1, 1, mcUiKey::Character);
		count += 4;
	}
	if (keys & KEYS_10) {
		Keys[index++] = MakeKey(";", ";", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(":", ":", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("\\", "\\", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(")", ")", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("(", "(", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("=", "=", 1, 1, mcUiKey::Character);
		count += 6;
	}
	if (keys & KEYS_80) {
		Keys[index++] = MakeKey("-", "-", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("*", "*", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("+", "+", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("/", "/", 1, 1, mcUiKey::Character);
		count += 4;
	}
	if (keys & KEYS_20) {
		Keys[index++] = MakeKey(">", ">", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("<", "<", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("\"", "\"", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("'", "'", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("@", "@", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("#", "#", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("$", "$", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("%", "%", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("&", "&", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("_", "_", 1, 1, mcUiKey::Character);
		count += 10;
	}
	// The wide keys start a new row.
	int rest = count % Columns;
	if (rest)
		index += Columns - rest;
	Keys[index] = MakeKey("KB_Backspace", "KB_Backspace", 1, 3, mcUiKey::Backspace);
	for (i = 1; i < Keys[index]->Columns; i++)
		Keys[index + i] = Keys[index];
	BackspaceKey = index;
	index += i;
	Keys[index] = MakeKey("KB_Accept", "KB_Accept", 1, 4, mcUiKey::Accept);
	for (i = 1; i < Keys[index]->Columns; i++)
		Keys[index + i] = Keys[index];
	AcceptKey = index;
	index += i;
	Keys[index] = MakeKey("KB_Space", "KB_Space", 1, 3, mcUiKey::Space);
	for (i = 1; i < Keys[index]->Columns; i++)
		Keys[index + i] = Keys[index];
	SpaceKey = index;
	index += i;
	Rows = index / Columns;
	if (index % Columns)
		Rows++;
	if (keys & KEYS_SAVED_TEXTS) {
		for (i = 0; i < Rows - 1; i++) {
			Keys[index] = MakeKey("KB_Empty", "KB_Empty", 1, columns, mcUiKey::SavedText);
			SavedTextKeys[i] = index;
			index++;
		}
		Keys[index] = MakeKey("Back", "Back", 1, columns / 2, mcUiKey::Back);
		SavedTextKeys[i] = index;
		index++;
		Keys[index] = MakeKey("KB_Set", "KB_Set", 1, columns / 2, mcUiKey::SetText);
		SetTextKey = index;
		SavedTextKeys[i + 1] = index;
	}
	Created = true;
}


// 0x0044EF50
void mcUiKeyboard::MoveCursor(bool vertical, bool forward)
{
	if (vertical) {
		int step = forward ? 1 : -1;
		int column, row;
		do {
			MoveRow(step);
			column = Column;
			row = Row;
		} while (GetKey(row, column) == Keys[CurrentKey] || IsTextEmpty() && GetKey(row, column)->Action == mcUiKey::Accept ||
			!GetKey(row, column) || GetKey(row, column)->Action == mcUiKey::SavedText && !InSavedTexts ||
			GetKey(row, column)->Action == mcUiKey::Back && !InSavedTexts);
	} else {
		int step = forward ? 1 : -1;
		int column, row;
		do {
			MoveColumn(step);
			column = Column;
			row = Row;
		} while (GetKey(row, column) == Keys[CurrentKey] || IsTextEmpty() && GetKey(row, column)->Action == mcUiKey::Accept ||
			!GetKey(row, column) || GetKey(row, column)->Action == mcUiKey::SavedText && !InSavedTexts ||
			GetKey(row, column)->Action == mcUiKey::Back && !InSavedTexts);
	}
	CurrentKey = Columns * Row + Column;
	if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
		Sound->SetSound("HUD:locked");
	else
		Sound->SetSound("ui:locked");
	Sound->Play();
}

// 0x0044F310
void mcUiKeyboard::ResetCursor()
{
	CurrentKey = 1;
	Row = 0;
	Column = 1;
	MoveCursor(false, false);
}

// 0x0044D710
void mcUiKeyboard::MoveSavedText(int direction)
{
	if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
		Sound->SetSound("HUD:locked");
	else
		Sound->SetSound("ui:locked");
	Sound->Play();
	if (direction != Left && direction != Right) {
		if (direction == Up || direction == Down) {
			if (direction == Up && SavedText == Rows)
				SavedText--;
			SavedText += direction;
			if (SavedText < 0)
				SavedText = Rows - 1;
			if (SavedText > Rows - 1)
				SavedText = 0;
			CurrentKey = SavedTextKeys[SavedText];
		}
	} else {
		// From one of the two keys in the last row to the other.
		if (SavedText == Rows - 1)
			SavedText++;
		else if (SavedText == Rows)
			SavedText--;
		CurrentKey = SavedTextKeys[SavedText];
	}
}

// 0x0044D7E0
void mcUiKeyboard::ToggleSavedTexts()
{
	if (SetTextKey != NoKey) {
		InSavedTexts = !InSavedTexts;
		if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
			Sound->SetSound("HUD:accept");
		else
			Sound->SetSound("ui:accept");
		Sound->Play();
		if (InSavedTexts) {
			CurrentKey = SavedTextKeys[0];
			SavedText = 0;
		} else {
			Saving = false;
			CurrentKey = Columns * Row + Column;
		}
	}
}

// 0x0044E010
void mcUiKeyboard::LoadSavedTexts()
{
	if (SetTextKey != NoKey) {
		int count = Rows - 1;
		for (int i = 0; i < count; i++) {
			Keys[SavedTextKeys[i]]->SetTextTo(Options.ChatTexts[i]);
			Keys[SavedTextKeys[i]]->SetShiftText(Options.ChatTexts[count + i]);
		}
	}
}

// 0x0044D860
void mcUiKeyboard::SaveText(const char *text, int index)
{
	if (strlen(text)) {
		if (ShiftDown) {
			Options.SetChatText(Rows - 1 + index, text);
			Keys[CurrentKey]->SetShiftText(text);
		} else {
			Options.SetChatText(index, text);
			Keys[CurrentKey]->SetTextTo(text);
		}
	}
}

// 0x0044D8E0
void mcUiKeyboard::SetText(const char *text)
{
	strncpy(Text, text, MaxLength);
	Text[MaxLength] = 0;
}

// 0x0044DAB0
bool mcUiKeyboard::IsTextEmpty()
{
	int length = strlen(Text);
	if (length == 0)
		return true;
	for (int i = 0; i < length; i++) {
		if (Text[i] != ' ')
			return false;
	}
	return true;
}

// 0x0044F0E0
void mcUiKeyboard::PressKey(mcUiKey *key)
{
	key->PressTime = -4.0f;
	if (key->Action >= mcUiKey::SetText) {
		PressSavedTextKey(key);
		return;
	}
	if (strlen(Text) == MaxLength && (key->Action == mcUiKey::Character || key->Action == mcUiKey::Space))
		return;
	const char *text;
	if (ShiftDown)
		text = key->ShiftText;
	else
		text = key->Text;
	switch (key->Action) {
	case mcUiKey::Character:
		if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
			Sound->SetSound("HUD:x_button");
		else
			Sound->SetSound("ui:x_button");
		Sound->Play();
		strcat(Text, text);
		break;
	case mcUiKey::Shift:
		ShiftDown = !ShiftDown;
		break;
	case mcUiKey::Backspace:
		PressBackspace(key);
		break;
	case mcUiKey::Accept:
		if (!IsTextEmpty()) {
			if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
				Sound->SetSound("HUD:accept");
			else
				Sound->SetSound("ui:accept");
			Sound->Play();
			Accepted = true;
			SendEvent(mcUiKeyboardAccepted, 0);
		}
		break;
	case mcUiKey::Space:
		if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
			Sound->SetSound("HUD:x_button");
		else
			Sound->SetSound("ui:x_button");
		Sound->Play();
		strcat(Text, " ");
		break;
	}
}

// 0x0044D910
void mcUiKeyboard::PressBackspace(mcUiKey *key)
{
	key->PressTime = -4.0f;
	int length = strlen(Text);
	if (length)
		Text[length - 1] = 0;
	if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
		Sound->SetSound("HUD:x_button");
	else
		Sound->SetSound("ui:x_button");
	Sound->Play();
}

// 0x0044D9A0
void mcUiKeyboard::PressSavedTextKey(mcUiKey *key)
{
	if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
		Sound->SetSound("HUD:x_button");
	else
		Sound->SetSound("ui:x_button");
	Sound->Play();
	if (key->Action == mcUiKey::SavedText) {
		if (Saving) {
			SaveText(Text, SavedText);
			Saving = false;
		} else {
			Column = 4;
			Row = GetLastRow();
			CurrentKey = AcceptKey;
			InSavedTexts = false;
			if (ShiftDown)
				SetText(Keys[SavedTextKeys[SavedText]]->ShiftText);
			else
				SetText(Keys[SavedTextKeys[SavedText]]->Text);
		}
	} else if (key->Action == mcUiKey::Back) {
		InSavedTexts = false;
		Saving = false;
		CurrentKey = Columns * Row + Column;
	} else {
		Saving = !Saving;
	}
}

// 0x0044E080
void mcUiKeyboard::Show(bool atOnce)
{
	SetActive(true);
	FadeStart = datTimeManager::GetElapsedTime();
	Visible = true;
	if (atOnce)
		Alpha = 255.0f;
	LoadSavedTexts();
	char keys[32];                       // that are down already do not count
	while (ioKeyboard::GetBufferedText(keys, 31) > 0)
		;
}

// 0x0044E0D0
void mcUiKeyboard::Hide(bool atOnce)
{
	if (InSavedTexts)
		ToggleSavedTexts();
	if (atOnce) {
		FadeStart = 0.0f;
		Alpha = 0.0f;
		SetActive(false);
		Visible = false;
	} else {
		FadeStart = datTimeManager::GetElapsedTime();
		Visible = false;
	}
}

// 0x0044E120
bool mcUiKeyboard::IsFading()
{
	return Visible == true && Alpha < 255.0f || !Visible && Alpha > 10.0f;
}

// 0x0044E160
void mcUiKeyboard::SetColor(int which, const Vector4 &color)
{
	switch (which) {
	case COLOR_KEY:
		KeyColor.Set(color);
		break;
	case COLOR_CHAR:
		CharColor.Set(color);
		break;
	case COLOR_SELECT:
		SelectColor.Set(color);
		break;
	}
}

// 0x0044E1F0
void mcUiKeyboard::ShowDuplicateName()
{
	Message = 1;
	MessageTime = 1.5f;
	if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
		Sound->SetSound("HUD:left");
	else
		Sound->SetSound("ui:left");
	Sound->Play();
}

// 0x0044E250
int mcUiTrimText(char *dest, int size, const char *text)
{
	while (*text == ' ')
		text++;
	if (!*text) {
		*dest = 0;
		return 0;
	}
	const char *end = text + strlen(text) - 1;
	while (end > text && *end == ' ')
		end--;
	int length = end - text + 1;
	memmove(dest, text, length);
	dest[length] = 0;
	return length;
}

// 0x0044F330
void mcUiKeyboard::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive() && !IsFading()) {
		switch (event) {
		case uiInputUp:
			if (!InSavedTexts)
				MoveCursor(true, false);
			else
				MoveSavedText(Up);
			break;
		case uiInputDown:
			if (!InSavedTexts)
				MoveCursor(true, true);
			else
				MoveSavedText(Down);
			break;
		case uiInputLeft:
			if (!InSavedTexts)
				MoveCursor(false, false);
			else
				MoveSavedText(Left);
			break;
		case uiInputRight:
			if (!InSavedTexts)
				MoveCursor(false, true);
			else
				MoveSavedText(Right);
			break;
		case uiInputAccept:
			{
				mcUiKey key;
				key.Action = mcUiKey::Accept;
				PressKey(&key);
			}
			break;
		case uiInputCancel:
			if (!InSavedTexts) {
				Cancelled = true;
				SendEvent(mcUiKeyboardCancelled, 0);
			} else {
				InSavedTexts = false;
				CurrentKey = Columns * Row + Column;
			}
			break;
		case uiInputExtra1:
			if (!InSavedTexts)
				PressKey(Keys[SpaceKey]);
			break;
		case uiInputExtra2:
			if (!InSavedTexts)
				PressBackspace(Keys[BackspaceKey]);
			break;
		case uiInputStart:
			if (!IsTextEmpty()) {
				Column = 4;
				Row = GetLastRow();
				CurrentKey = AcceptKey;
				InSavedTexts = false;
			}
			break;
		case uiInputExtra3:
			ShiftDown = !ShiftDown;
			break;
		case uiInputExtra4:
			ToggleSavedTexts();
			break;
		default:
			uiWidget::HandleEvent(sender, event, data);
			break;
		}
	} else {
		uiWidget::HandleEvent(sender, event, data);
	}
	if (Keys[CurrentKey]->Action == mcUiKey::Accept && IsTextEmpty()) {
		Row = 0;
		Column = 0;
		CurrentKey = 0;
	}
}

// 0x0044F5A0
void mcUiKeyboard::Update()
{
	if (IsActive()) {
		if (!Created)
			Create(9, 10, 64, "default", KEYS_DIGITS | KEYS_LETTERS | KEYS_8 | KEYS_10 | KEYS_20 | KEYS_SAVED_TEXTS);
		if (MessageTime > 0.0f)
			MessageTime -= datTimeManager::GetSeconds();
		float step = 6.0f;
		float delay = FadeInDelay;
		if (!Visible) {
			step = -6.0f;
			delay = FadeOutDelay;
		}
		if (IsActive() && !IsFading()) {
			bool shiftDown = ioKeyboard::KeyDown(KEY_RSHIFT) || ioKeyboard::KeyDown(KEY_LSHIFT);
			ShiftDown = shiftDown;
			char keys[32];
			int count = ioKeyboard::GetBufferedText(keys, 31);
			for (int i = 0; i < count; i++) {
				Displayf("Key %c [%d]", keys[i], keys[i]);
				switch (keys[i]) {
				case ' ':
					{
						mcUiKey key;
						key.Action = mcUiKey::Space;
						PressKey(&key);
					}
					break;
				case '\n':
					{
						mcUiKey key;
						key.Action = mcUiKey::Accept;
						PressKey(&key);
					}
					break;
				case '\b':
				case KEY_BACKSPACE:
					{
						mcUiKey key;
						key.Action = mcUiKey::Backspace;
						PressKey(&key);
					}
					break;
				default:
					for (int j = 0; j < MaxKeys; j++) {
						if (Keys[j]) {
							if (Keys[j]->Text && !Keys[j]->Text[1] && Keys[j]->Text[0] == keys[i]) {
								bool shiftDown = ShiftDown;
								PressKey(Keys[j]);
								ShiftDown = shiftDown;
								break;
							}
							if (Keys[j]->ShiftText && !Keys[j]->ShiftText[1] && Keys[j]->ShiftText[0] == keys[i]) {
								bool shiftDown = ShiftDown;
								PressKey(Keys[j]);
								ShiftDown = shiftDown;
								break;
							}
						}
					}
					break;
				}
			}
		}
		if (FadeStart > 0.01f && datTimeManager::GetElapsedTime() - FadeStart > delay) {
			Alpha += step;
			if (Alpha > 255.0f) {
				FadeStart = 0.0f;
				Alpha = 255.0f;
			} else if (Alpha < 0.0f) {
				FadeStart = 0.0f;
				Alpha = 0.0f;
				SetActive(false);
			}
		}
		uiWidget::Update();
	}
}

// 0x0044E2C0
void mcUiKeyboard::FileIO(datParser &parser)
{
	char name[160];
	formatf(name, sizeof(name), "%s.left", Name->Get());
	parser.AddValue(name, &X);
	formatf(name, sizeof(name), "%s.top", Name->Get());
	parser.AddValue(name, &Y);
	formatf(name, sizeof(name), "%s.textLeft", Name->Get());
	parser.AddValue(name, &TextX);
	formatf(name, sizeof(name), "%s.textTop", Name->Get());
	parser.AddValue(name, &TextY);
	formatf(name, sizeof(name), "%s.keySpace", Name->Get());
	parser.AddValue(name, &KeySpace);
	formatf(name, sizeof(name), "%s.textScale", Name->Get());
	parser.AddValue(name, &TextScale);
	formatf(name, sizeof(name), "%s.keyColor", Name->Get());
	parser.AddValue(name, &KeyColor);
	formatf(name, sizeof(name), "%s.charColor", Name->Get());
	parser.AddValue(name, &CharColor);
	formatf(name, sizeof(name), "%s.selectColor", Name->Get());
	parser.AddValue(name, &SelectColor);
	formatf(name, sizeof(name), "%s.fadeInDelay", Name->Get());
	parser.AddValue(name, &FadeInDelay);
	formatf(name, sizeof(name), "%s.fadeOutDelay", Name->Get());
	parser.AddValue(name, &FadeOutDelay);
}

// Draws only the text. Keys on the screen are not needed on the PC.
// 0x0044DAF0
void mcUiKeyboard::Draw()
{
	static char blink;                                   // 0x00695840, counts the frames from 0 to 60

	if (!Created)
		Create(9, 10, 64, "default", KEYS_DIGITS | KEYS_LETTERS | KEYS_8 | KEYS_10 | KEYS_20 | KEYS_SAVED_TEXTS);
	USES_UNICODE;
	Format.SetBox(Y, 1000, X, X + Columns * KeySpace);
	txtFontTex *font = Font;
	if (CharHeight == -1) {
		int width;
		const wchar_t *text = UNICODE_COPY("W");
		font->Measure(width, CharHeight, text, TextScale, TextScale, &Format);
	}

	Vector4 color(KeyColor);
	color.Scale(255.0f);
	blink++;
	if (blink > 60)
		blink = 0;
	int x = X - KeySpace / 2;
	int y = Rows * KeySpace + Y;
	if (MessageTime > 0.0f) {
		if (blink < 10 || blink > 20 && blink < 30 || blink > 40 && blink < 50)
			color.Set(225.0f, 20.0f, 20.0f, Alpha);
	} else if (strlen(Text) == MaxLength) {
		blink = 0;
		color.Set(225.0f, 20.0f, 20.0f, Alpha);
	}
	int height = CharHeight * 2;
	gfxRenderState::SetTexture(Texture);
	gfxDrawRect(x, y - 15, x + Columns * KeySpace, y + height + 25, 1, Texture ? 48 : 0, 160, Texture ? 23 : 0,
		PackColor((int)color.x, (int)color.y, (int)color.z, (int)(color.w < Alpha ? color.w : Alpha)), 0, 0, 0.0f);

	int left = Clamp(x + 10, gfxPipeline::m_Viewport->CurrentWindow.X, gfxPipeline::m_Viewport->CurrentWindow.X + gfxPipeline::m_Viewport->CurrentWindow.Width);
	int top = Clamp(y + 5, gfxPipeline::m_Viewport->CurrentWindow.Y, gfxPipeline::m_Viewport->CurrentWindow.Y + gfxPipeline::m_Viewport->CurrentWindow.Height);
	int width = Clamp(x + Columns * KeySpace - 10, 0, gfxPipeline::m_Viewport->CurrentWindow.Width - left);
	int bottom = Clamp(y + height, 0, gfxPipeline::m_Viewport->CurrentWindow.Height - top);
	gfxRenderState::SetScissorRect(left, top, width, bottom);

	color.Set(CharColor);
	color.Scale(255.0f);
	const wchar_t *text;
	if (MessageTime > 0.0f) {
		switch (Message) {                               // the exe tests it too, although both texts are the same
		default:
			text = STRINGTABLE.Get("KB_Duplicate_Name")->GetText();
			break;
		case 1:
			text = STRINGTABLE.Get("KB_Duplicate_Name")->GetText();
			break;
		}
	} else {
		static char buffer[80];                          // 0x006957F0
		Message = 0;
		strcpy(buffer, Text);
		text = UNICODE_COPY(buffer);
	}
	Format.Color = PackColor((int)color.x, (int)color.y, (int)color.z, (int)(Alpha < color.w ? Alpha : color.w));
	Format.SetWordWrap(true);
	Format.SetAlign(txtFormat::LEFT);
	Format.SetBox(0, height * 3, 0, Columns * KeySpace - 20);
	Format.SetPosition(0, 0);
	int textWidth = 0;
	int textHeight = 0;
	font->Measure(textWidth, textHeight, text, TextScale, TextScale, &Format);
	if (textHeight > height)
		y += height - textHeight;
	font->Draw(x + 10, y + 3, text, TextScale, TextScale, &Format, false, 0);
	if (blink < 30)
		font->Draw(x + 10, y + 3, UNICODE_COPY("|"), TextScale, TextScale, &Format, false, 0);
	gfxRenderState::SetScissorRect(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight);
}
