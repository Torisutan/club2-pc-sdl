// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "mcui/listmenu.h"
#include "mcui/mouse.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "input/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <wchar.h>


// #line gives an allocation its original line number, which the exe holds.

// 0x00462430, the constructor, is in docs/wip/mcui_listmenu.c.

// 0x00461370
mcUiListMenu::~mcUiListMenu()
{
	for (int i = 0; i < ColumnCount; i++) {
		if (Columns[i].HasText)
			delete[] Columns[i].Texts;
	}
	delete[] Items;
	delete[] Cells;
	delete[] Columns;
	txtFreeFontTex(Font);
	delete UpSound;
	delete DownSound;
	delete SlideInSound;
	delete SlideOutSound;
}

// 0x00461440
void mcUiListMenu::Init()
{
	CreateTexts();
#line 110
	UpSound = NEW sndControl("ui:save_game_select");
	DownSound = NEW sndControl("ui:save_game_select");
	SlideInSound = NEW sndControl("ui:flyin");
	SlideOutSound = NEW sndControl("ui:off_screen");
	UpSound->SetGroup(AUDIOMGR->PauseGroup);
	DownSound->SetGroup(AUDIOMGR->PauseGroup);
	SlideInSound->SetGroup(AUDIOMGR->PauseGroup);
	SlideOutSound->SetGroup(AUDIOMGR->PauseGroup);
}

// 0x004606A0
void mcUiListMenu::CreateTexts()
{
	int listCount = Buffered == true ? ListCount : 1;
	if (!HasTexts) {
		for (int i = 0; i < ColumnCount; i++) {
			if (Columns[i].HasText)
#line 142
				Columns[i].Texts = NEW wchar_t[(Columns[i].TextLength + 1) * MaxItems * listCount];
		}
		HasTexts = true;
	}
}

// 0x00460720
mcUiListMenu::Item *mcUiListMenu::GetItem(int row, int list)
{
	return &Items[list * MaxItems + row];
}

// 0x00460740
mcUiListMenu::Cell *mcUiListMenu::GetCell(int row, int column, int list)
{
	return &Cells[(list * MaxItems + row) * ColumnCount + column];
}

// 0x00460770
wchar_t *mcUiListMenu::GetText(mcUiListColumn *column, int row, int list)
{
	return &column->Texts[(list * MaxItems + row) * (column->TextLength + 1)];
}

// 0x00460790
void mcUiListMenu::Show()
{
	if (Animation == NoAnimation) {
		Animation = SlidingIn;
		AnimationStart = datTimeManager::GetElapsedTime();
		AnimationLength = SlideInAnimLength;
		SetVisible(true);
		SlideInSoundPlayed = false;
		LinesToGo = 0;
		Hiding = false;
	} else {
		Displayf("Couldn't show because anim %d is already playing", Animation);
	}
}

// 0x00460800
void mcUiListMenu::Hide()
{
	if (Animation == NoAnimation) {
		Animation = SlidingOut;
		AnimationStart = datTimeManager::GetElapsedTime();
		AnimationLength = SlideOutAnimLength;
		SlideOutSoundPlayed = false;
		Hiding = true;
	}
}

// 0x00460840
bool mcUiListMenu::IsMoving()
{
	if (Animation == SlidingIn || Animation == SlidingOut)
		return true;
	return false;
}

// 0x00460860
bool mcUiListMenu::IsIdle()
{
	return Animation == NoAnimation;
}

// 0x00460870
void mcUiListMenu::SetImageColumn(int column)
{
	Columns[column].HasText = false;
}

// 0x00460890
void mcUiListMenu::SetTextColumn(int column, int length)
{
	Columns[column].HasText = true;
	Columns[column].TextLength = length;
}

// 0x004608B0
void mcUiListMenu::Clear(bool onlyNext)
{
	if (Buffered) {
		Counts[NextList] = 0;
		Cursors[NextList].Valid = false;
		Cursors[NextList].Row = 0;
		LastCursors[NextList].Valid = false;
		LastCursors[NextList].Row = 0;
		if (!onlyNext) {
			Counts[CurrentList] = 0;
			Cursors[CurrentList].Valid = false;
			Cursors[CurrentList].Row = 0;
			LastCursors[CurrentList].Valid = false;
			LastCursors[CurrentList].Row = 0;
			Counts[LastList] = 0;
			Cursors[LastList].Valid = false;
			Cursors[LastList].Row = 0;
			LastCursors[LastList].Valid = false;
			LastCursors[LastList].Row = 0;
		}
	} else {
		Counts[CurrentList] = 0;
		Cursors[CurrentList].Valid = false;
		Cursors[CurrentList].Row = 0;
		LastCursors[CurrentList].Valid = false;
		LastCursors[CurrentList].Row = 0;
	}
	Changed = true;
	CursorChanged = false;
}

// 0x004609F0
bool mcUiListMenu::SetCursorRow(int row, int list)
{
	if (list == -1)
		list = NextList;
	if (row < Counts[list]) {
		Cursors[list].Key = GetItem(row, list)->Key;
		Cursors[list].Valid = true;
		Cursors[list].Row = row;
		if (list == NextList)
			Changed = true;
		CursorChanged = true;
		return true;
	}
	return false;
}

// 0x00460A60
void mcUiListMenu::SetColor(int which, const Vector4 &color)
{
	Colors[which] = color;
}

// 0x00460A90
mcUiListMenu::Item *mcUiListMenu::AddItem(__int64 key, int flags)
{
	int list = NextList;
	int row = Counts[list];
	Item *item = GetItem(row, list);
	item->Key = key;
	item->Cells = GetCell(row, 0, list);
	item->Flags = flags;
	for (int i = 0; i < ColumnCount; i++) {
		Cell *cell = GetCell(row, i, list);
		if (Columns[i].HasText) {
			cell->Text = GetText(&Columns[i], row, list);
			*cell->Text = 0;
		} else {
			cell->Texture = 0;
		}
	}
	if (!Cursors[list].Valid && !(flags & ItemDisabled)) {
		Cursors[list].Valid = true;
		Cursors[list].Row = row;
		Cursors[list].Key = GetItem(row, list)->Key;
	}
	Counts[list]++;
	Changed = true;
	return GetItem(row, list);
}

// 0x00460BA0
void mcUiListMenu::SetText(Item *item, int column, const wchar_t *text)
{
	wcsncpy(item->Cells[column].Text, text, Columns[column].TextLength);
	item->Cells[column].Text[Columns[column].TextLength] = 0;
}

// 0x00460BF0
void mcUiListMenu::SetTexture(Item *item, int column, gfxTexture *texture)
{
	item->Cells[column].Texture = texture;
}

// 0x00460C10
int mcUiListMenu::Find(__int64 key, int list)
{
	int i;
	for (i = 0; i < Counts[list]; i++) {
		if (GetItem(i, list)->Key == key)
			break;
	}
	if (i < Counts[list])
		return i;
	return -1;
}

// 0x00460C60
void mcUiListMenu::GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse)
{
	if (row == cursorRow)
		color.Lerp(progress * pulse, Colors[ColorRegular], Colors[ColorCursor]);
	else if (row == lastCursorRow)
		color.Lerp(1.0f - progress, Colors[ColorRegular], Colors[ColorCursor]);
	else
		color = Colors[ColorRegular];
}

// 0x00460D30
void mcUiListMenu::GetVisibleRows(int list, int cursorRow, int y, int &top, int &first, int &last)
{
	top = y;
	int visible = BoundingBoxHeight / RowHeight;
	first = cursorRow - visible / 2;
	int row = first;
	first = Min(first, Counts[list] - visible);
	first = Max(0, first);
	last = Min(first + visible - 1, Counts[list] - 1);
	if (Counts[list] > visible && row == first && (first != 0 || Scroll[list] < 0.0f) && (last != Counts[list] - 1 || Scroll[list] > 0.0f))
		top += (int)Scroll[list];
	if (cursorRow != 0 && first > 0) {
		first--;
		top -= RowHeight;
	}
	if (cursorRow != Counts[list] - 1 && last < Counts[list] - 1)
		last++;
}

// 0x00460E30
void mcUiListMenu::DrawTexture(Cell *cell, Vector4 color, mcUiListColumn *column, int x, int y)
{
	if (cell) {
		gfxTexture *texture = cell->Texture;
		if (texture) {
			int width = (int)(texture->Width * column->ImageScale);
			int height = (int)(texture->Height * column->ImageScale);
			int left = x;
			int top = y + column->OffsetY;
			switch (column->AlignmentH) {
			case mcUiListColumn::AlignCenter:
				left = x + (column->Width - width) / 2;
				break;
			case mcUiListColumn::AlignLeft:
				left = x;
				break;
			case mcUiListColumn::AlignRight:
				left = x + column->Width - width - 1;
				break;
			}
			gfxRenderState::SetTexture(texture);
			gfxDrawRect(left, top, left + width, top + height, 0, height, width, 0, PackColor(color), 1, 0, 0);
		}
	}
}

// 0x00460F00
void mcUiListMenu::ShowNextList()
{
	int list = CurrentList;
	CurrentList = NextList;
	NextList = LastList;
	LastList = list;
}

// 0x00460F30
void mcUiListMenu::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[100];
	formatf(name, sizeof(name), "%sBoundingBoxHeight", prefix);
	parser.AddValue(name, &BoundingBoxHeight);
	formatf(name, sizeof(name), "%sRowHeight", prefix);
	parser.AddValue(name, &RowHeight);
	formatf(name, sizeof(name), "%sTextZoom", prefix);
	parser.AddValue(name, &TextZoom);
	formatf(name, sizeof(name), "%sCrossFadeAnimLength", prefix);
	parser.AddValue(name, &CrossFadeAnimLength);
	formatf(name, sizeof(name), "%sCursorPulseSpeed", prefix);
	parser.AddValue(name, &CursorPulseSpeed);
	formatf(name, sizeof(name), "%sCursorMinPulseValue", prefix);
	parser.AddValue(name, &CursorMinPulseValue);
	formatf(name, sizeof(name), "%sUpDownAnimLengthMin", prefix);
	parser.AddValue(name, &UpDownAnimLengthMin);
	formatf(name, sizeof(name), "%sUpDownAnimLengthMax", prefix);
	parser.AddValue(name, &UpDownAnimLengthMax);
	formatf(name, sizeof(name), "%sNumLinesToMaxUpDownSpeed", prefix);
	parser.AddValue(name, &NumLinesToMaxUpDownSpeed);
	formatf(name, sizeof(name), "%sSlideInAnimLength", prefix);
	parser.AddValue(name, &SlideInAnimLength);
	formatf(name, sizeof(name), "%sSlideInInitialPauseLength", prefix);
	parser.AddValue(name, &SlideInInitialPauseLength);
	formatf(name, sizeof(name), "%sSlideInOffScreenPos", prefix);
	parser.AddValue(name, &SlideInOffScreenPos);
	formatf(name, sizeof(name), "%sSlideOutAnimLength", prefix);
	parser.AddValue(name, &SlideOutAnimLength);
	formatf(name, sizeof(name), "%sSlideOutOffScreenPos", prefix);
	parser.AddValue(name, &SlideOutOffScreenPos);
	for (int i = 0; i < ColumnCount; i++) {
		formatf(name, sizeof(name), "%sColumn_%d", prefix, i);
		Columns[i].FileIO(name, parser);
	}
}

// 0x00461280
void mcUiListColumn::FileIO(const char *name, datParser &parser)
{
	char value[100];
	formatf(value, sizeof(value), "%s.Width", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.AlignmentH", name);
	parser.AddValue(value, &AlignmentH);
	formatf(value, sizeof(value), "%s.OffsetY", name);
	parser.AddValue(value, &OffsetY);
	formatf(value, sizeof(value), "%s.ImageScale", name);
	parser.AddValue(value, &ImageScale);
}

// 0x00461350
void mcUiListMenu::Cursor::Set(const Cursor &cursor)
{
	Valid = cursor.Valid;
	Key = cursor.Key;
	Row = cursor.Row;
}

// 0x00461550
bool mcUiListMenu::SetCursor(__int64 key, int list)
{
	if (list == -1)
		list = NextList;
	int row = Find(key, list);
	if (row >= 0) {
		Cursors[list].Key = key;
		Cursors[list].Valid = true;
		Cursors[list].Row = row;
		Changed = true;
		CursorChanged = true;
		return true;
	}
	return false;
}

// 0x004615C0
void mcUiListMenu::GetCursor(Cursor &cursor, int list, bool last)
{
	if (last)
		cursor.Set(LastCursors[list]);
	else
		cursor.Set(Cursors[list]);
}

// Puts the cursor back on its item, or on its row if that item is gone.
// 0x00461600
void mcUiListMenu::RestoreCursor(const Cursor &cursor, int list, bool last)
{
	Cursor *target = last ? &LastCursors[list] : &Cursors[list];
	target->Set(cursor);
	if (cursor.Valid == true) {
		int row = Find(cursor.Key, list);
		if (row >= 0) {
			target->Row = row;
			return;
		}
	}
	if (Counts[list] > 0 && !(GetItem(target->Row, list)->Flags & ItemDisabled)) {
		target->Row = Min(target->Row, Counts[list] - 1);
		target->Key = GetItem(target->Row, list)->Key;
		target->Valid = true;
	} else {
		target->Row = 0;
		target->Valid = false;
	}
}

// 0x004616B0
void mcUiListMenu::Move()
{
	if (UpWanted && Counts[CurrentList] > 1) {
		int count = 0;
		int i;
		for (i = 0; i < Counts[CurrentList]; i++) {
			if (!(GetItem(i, CurrentList)->Flags & ItemDisabled))
				count++;
		}
		if (count > 1) {
			Animation = MovingUp;
			AnimationStart = datTimeManager::GetElapsedTime();
			float speed = Min(1.0f, Max(0.0f, (float)RepeatCount / NumLinesToMaxUpDownSpeed));
			AnimationLength = (UpDownAnimLengthMax - UpDownAnimLengthMin) * (1.0f - speed) + UpDownAnimLengthMin;
			for (i = 0; i < GetListCount(); i++) {
				LastCursors[i].Set(Cursors[i]);
				int row = Cursors[i].Row;
				if (Counts[i]) {
					do {
						if (Cursors[i].Row > 0) {
							Cursors[i].Row--;
							Scroll[i] = (float)RowHeight;
						} else {
							Cursors[i].Row = Max(0, Counts[i] - 1);
							Scroll[i] = 0.0f;
						}
					} while (Cursors[i].Row != row && GetItem(Cursors[i].Row, i)->Flags & ItemDisabled);
				}
				Cursors[i].Key = GetItem(Cursors[i].Row, i)->Key;
				Cursors[i].Valid = true;
			}
			UpSound->Stop();
			UpSound->Play();
		}
	}
	if (DownWanted && Counts[CurrentList] > 1) {
		int count = 0;
		int i;
		for (i = 0; i < Counts[CurrentList]; i++) {
			if (!(GetItem(i, CurrentList)->Flags & ItemDisabled))
				count++;
		}
		if (count > 1) {
			Animation = MovingDown;
			AnimationStart = datTimeManager::GetElapsedTime();
			float speed = Min(1.0f, Max(0.0f, (float)RepeatCount / NumLinesToMaxUpDownSpeed));
			AnimationLength = (UpDownAnimLengthMax - UpDownAnimLengthMin) * (1.0f - speed) + UpDownAnimLengthMin;
			for (i = 0; i < GetListCount(); i++) {
				LastCursors[i].Set(Cursors[i]);
				int row = Cursors[i].Row;
				if (Counts[i]) {
					do {
						if (Counts[i] > Cursors[i].Row + 1) {
							Cursors[i].Row++;
							Scroll[i] = -(float)RowHeight;
						} else {
							Cursors[i].Row = 0;
							Scroll[i] = 0.0f;
						}
					} while (Cursors[i].Row != row && GetItem(Cursors[i].Row, i)->Flags & ItemDisabled);
				}
				Cursors[i].Key = GetItem(Cursors[i].Row, i)->Key;
				Cursors[i].Valid = true;
			}
			DownSound->Stop();
			DownSound->Play();
		}
	}
}

// Draws two lists, one fading into the other. They are the same one if the menu is not buffered.
// 0x00461A20
void mcUiListMenu::DrawLists(int list, int lastList, int cursorRow, int cursorRowInLast, float alpha, float fade, int x, int y,
	int rowHeight, float progress, float pulse, int lastCursorRow, int lastCursorRowInLast)
{
	txtFormat format;
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	gfxViewport::Window window = viewport->CurrentWindow;
	Vector4 lastColor;
	lastColor.Set(0.0f);
	if (WordWrap)
		format.Flags |= txtFormat::WORD_WRAP;
	else
		format.Flags &= ~txtFormat::WORD_WRAP;
	format.Top = 0;
	format.Left = 0;
	format.Bottom = 100;
	int top, first, last;
	GetVisibleRows(list, cursorRow, y, top, first, last);
	int lastTop, lastFirst, lastLast;
	GetVisibleRows(lastList, cursorRowInLast, y, lastTop, lastFirst, lastLast);
	Vector4 textureColor;
	textureColor = Colors[ColorMultiplier];
	textureColor.w *= alpha;
	int count = Max(last - first, lastLast - lastFirst) + 1;
	int left = x;
	int height = BoundingBoxHeight;
	if (y + height > gfxPipeline::m_iHeight)
		height = gfxPipeline::m_iHeight - y;
	viewport->SetWindow(0, y, gfxPipeline::m_iWidth, height, window.Near, window.Far);
	for (int column = 0; column < ColumnCount; column++) {
		int row = first;
		int rowY = top;
		int lastRowY = lastTop;
		if (Columns[column].HasText) {
			format.Right = Columns[column].Width - 1;
			switch (Columns[column].AlignmentH) {
			case mcUiListColumn::AlignCenter:
				format.Flags = format.Flags & ~(txtFormat::LEFT | txtFormat::RIGHT) | txtFormat::CENTER;
				break;
			case mcUiListColumn::AlignLeft:
				format.Flags = format.Flags & ~(txtFormat::CENTER | txtFormat::RIGHT) | txtFormat::LEFT;
				break;
			case mcUiListColumn::AlignRight:
				format.Flags = format.Flags & ~(txtFormat::CENTER | txtFormat::LEFT) | txtFormat::RIGHT;
				break;
			}
		}
		for (int i = 0; i < count; i++) {
			Cell *cell = row <= last && Counts[list] > 0 ? GetCell(row, column, list) : 0;
			Cell *lastCell = fade != 1.0f && Counts[lastList] && row + lastFirst - first <= lastLast ?
				GetCell(row + lastFirst - first, column, lastList) : 0;
			if (Columns[column].HasText) {
				Vector4 color;
				GetItemColor(color, row, cursorRow, lastCursorRow, progress, pulse);
				GetItemColor(lastColor, row + lastFirst - first, cursorRowInLast, lastCursorRowInLast, progress, pulse);
				int same = cell && lastCell && !wcscmp(cell->Text, lastCell->Text);
				bool fades = !same;
				if (fades) {
					color.w *= fade;
					lastColor.w *= 1.0f - fade;
				}
				if (cell) {
					color.w *= alpha;
					format.SetPosition(0, 0);
					Vector4 textColor = color;
					if (row == MouseRow) {
						textColor.x = Clamp(color.x * 1.35f, 0.0f, 1.0f);
						textColor.y = Clamp(color.y * 1.35f, 0.0f, 1.0f);
						textColor.z = Clamp(color.z * 1.35f, 0.0f, 1.0f);
					}
					format.Color = PackColor(textColor);
					Font->Draw(left, rowY + Columns[column].OffsetY, cell->Text, TextZoom, TextZoom, &format, false, 0);
				}
				if (lastCell && fades == true) {	// the exe compares with 1 here
					lastColor.w *= alpha;
					format.SetPosition(0, 0);
					format.Color = PackColor(lastColor);
					Font->Draw(left, lastRowY + Columns[column].OffsetY, lastCell->Text, TextZoom, TextZoom, &format, false, 0);
				}
			} else if (cell && lastCell && cell->Texture == lastCell->Texture) {
				DrawTexture(cell, textureColor, &Columns[column], left, rowY);
			} else {
				Vector4 color = textureColor;
				Vector4 color2 = textureColor;
				color.w *= fade;
				color2.w *= 1.0f - fade;
				DrawTexture(cell, color, &Columns[column], left, rowY);
				DrawTexture(lastCell, color2, &Columns[column], left, lastRowY);
			}
			row++;
			rowY += rowHeight;
			lastRowY += rowHeight;
		}
		left += Columns[column].Width;
	}
	viewport->SetWindow(window.X, window.Y, window.Width, window.Height, window.Near, window.Far);
}

// The rows that the mouse wants the cursor to move.
// 0x004621A0
int mcUiListMenu::GetMouseLines(bool &fromWheel)
{
	int list = CurrentList;
	int lines = 0;
	bool clicked = false;
	mcUiMouse *mouse = mcUiMouse::Instance;
	int mouseX = mouse->GetX();
	int mouseY = mouse->GetY();
	int width = 0;
	fromWheel = false;
	for (int i = 0; i < ColumnCount; i++)
		width += Columns[i].Width;
	MouseRow = -1;
	if (X < mouseX && X + width > mouseX && Y < mouseY && Y + BoundingBoxHeight > mouseY) {
		int rowHeight = RowHeight;
		int top, first, last;
		GetVisibleRows(list, Cursors[list].Row, Y, top, first, last);
		int left = X;
		int count = last - first + 1;
		int row = first;
		int rowY = top;
		for (int i = 0; i < count; i++, row++) {
			if (left < mouseX && left + width > mouseX && rowY < mouseY && rowY + rowHeight > mouseY &&
				!(GetItem(row, list)->Flags & ItemDisabled)) {
				MouseRow = row;
				if (ioMouse::GetPressedButtons() & 1) {
					clicked = true;
					lines = row - Cursors[list].Row;
					Displayf("Clicked on line: %d (%d), itemsToGo: %d", i, row, lines);
					ItemData->Index = row;
					ItemData->Value = (int)GetItem(row, list)->Key;
					datRef<uiEventData> data(ItemData);
					SendEvent(mcUiListMenuClicked, data);
				}
			}
			rowY += rowHeight;
		}
	}
	if (clicked) {
		if (lines) {
			int start = Cursors[list].Row;
			int step = lines > 0 ? 1 : -1;
			int end = start + lines;
			for (int row = start; row != end; row += step) {
				if (GetItem(row, list)->Flags & ItemDisabled)
					lines -= step;
			}
		}
	} else if (ioMouse::HasWheel() && ioMouse::GetWheel()) {
		lines = ioMouse::GetWheel() > 0 ? -1 : 1;
		fromWheel = true;
	}
	return lines;
}


// 0x00462430
mcUiListMenu::mcUiListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font, bool wordWrap)
	: uiVisual(name, 0, 0, 0), Buffered(buffered), MaxItems(maxItems), ColumnCount(columnCount), Columns(0), Items(0), Cells(0),
	BoundingBoxHeight(250), RowHeight(20), HasTexts(false), Font(0), TextZoom(1.0f), NextList(0), CurrentList(0), LastList(0),
	Changed(false), CursorChanged(false), CursorPulseSpeed(2.75f), CursorMinPulseValue(0.7f), CrossFadeStart(0.0f), CrossFading(false),
	CrossFadeAnimLength(0.5f), Animation(NoAnimation), AnimationStart(0.0f), AnimationLength(0.0f), WordWrap(wordWrap),
	UpDownAnimLengthMin(0.13f), UpDownAnimLengthMax(0.25f), NumLinesToMaxUpDownSpeed(4), SlideInAnimLength(1.3f),
	SlideInInitialPauseLength(0.5f), SlideInOffScreenPos(700), SlideOutAnimLength(0.7f), SlideOutOffScreenPos(-700), DownWanted(false),
	UpWanted(false), LinesToGo(0), UpSound(0), DownSound(0), SlideInSound(0), SlideOutSound(0), SlideInSoundPlayed(true),
	SlideOutSoundPlayed(true), MouseRow(-1), RepeatCount(0), Hiding(true)
{
	int listCount = buffered == true ? ListCount : 1;
	AddToMaster(priority);
	SetTuned(true);
	for (int i = 0; i < ListCount; i++) {
		Counts[i] = 0;
		Scroll[i] = 0.0f;
	}
#line 52
	Items = NEW Item[MaxItems * listCount];
	Cells = NEW Cell[MaxItems * listCount * ColumnCount];
	Columns = NEW mcUiListColumn[columnCount];
#line 56
	ItemData = NEW uiItemEventData;
	Font = txtGetFontTex(font, false);
	Font->SetHalfPixel(true);
	Colors[ColorRegular].Set(0.0f, 0.6f, 0.6f, 1.0f);
	Colors[ColorCursor].Set(0.8f, 0.8f, 0.8f, 1.0f);
	Colors[ColorMultiplier].Set(1.0f, 1.0f, 1.0f, 1.0f);
	if (Buffered) {
		NextList = 0;
		CurrentList = 1;
		LastList = 2;
	} else {
		NextList = CurrentList = LastList = 0;
	}
}

// 0x00462820
void mcUiListMenu::Update()
{
	uiVisual::Update();
	if (Changed == true && !CrossFading) {
		Cursor cursor, lastCursor;
		if (!CursorChanged || !Buffered) {
			int list = CurrentList;
			GetCursor(cursor, list, false);
			GetCursor(lastCursor, list, true);
		}
		ShowNextList();
		if (!CursorChanged || !Buffered) {
			RestoreCursor(cursor, CurrentList, false);
			RestoreCursor(lastCursor, CurrentList, true);
		}
		if (GetItem(Cursors[CurrentList].Row, CurrentList)->Flags & ItemDisabled) {
			int row = Cursors[CurrentList].Row;
			do {
				if (Cursors[CurrentList].Row > 0) {
					Cursors[CurrentList].Row--;
					Scroll[CurrentList] = (float)RowHeight;
				} else {
					Cursors[CurrentList].Row = Counts[CurrentList] - 1;
					Scroll[CurrentList] = 0.0f;
				}
			} while (Cursors[CurrentList].Row != row && GetItem(Cursors[CurrentList].Row, CurrentList)->Flags & ItemDisabled);
			if (row != Cursors[CurrentList].Row) {
				Cursors[CurrentList].Key = GetItem(Cursors[CurrentList].Row, CurrentList)->Key;
				Cursors[CurrentList].Valid = true;
			}
		}
		Changed = false;
		CursorChanged = false;
		if (Buffered) {
			CrossFading = true;
			CrossFadeStart = datTimeManager::GetElapsedTime();
		}
	}
	UpdateInput();
}

// 0x00462A00
void mcUiListMenu::Draw()
{
	if (IsActive()) {
		float time = datTimeManager::GetElapsedTime();
		float progress = 1.0f;
		int x = X;
		int y = Y;
		int rowHeight = RowHeight;
		float pulse = (1.0f - CursorMinPulseValue) * Abs(sinf(datTimeManager::GetElapsedTime() * CursorPulseSpeed)) + CursorMinPulseValue;
		switch (Animation) {
		case MovingUp:
		case MovingDown: {
			float moved = Min(1.0f, Max(0.0f, (time - AnimationStart) / AnimationLength));
			if (moved == 1.0f && (UpWanted == true && Animation == MovingUp || DownWanted == true && Animation == MovingDown)) {
				RepeatCount++;
				Move();
				moved = Min(1.0f, Max(0.0f, (time - AnimationStart) / AnimationLength));
				if (LinesToGo)
					LinesToGo += LinesToGo > 0 ? -1 : 1;
			}
			progress = moved;
			for (int i = 0; i < GetListCount(); i++)
				Scroll[i] = RowHeight * (1.0f - moved) * (Animation == MovingDown ? 1.0f : -1.0f);
			if (moved == 1.0f)
				Animation = NoAnimation;
			break;
		}
		case SlidingIn:
			if (SlideInInitialPauseLength + AnimationStart > datTimeManager::GetElapsedTime()) {
				x = SlideInOffScreenPos;
			} else if (SlideInAnimLength + AnimationStart > datTimeManager::GetElapsedTime()) {
				if (!SlideInSoundPlayed) {
					if (Counts[CurrentList] >= 1) {
						SlideInSound->Stop();
						SlideInSound->Play();
					}
					SlideInSoundPlayed = true;
				}
				int start = SlideInOffScreenPos;
				x = (int)(start + (X - start) * EaseOut((datTimeManager::GetElapsedTime() - (SlideInInitialPauseLength + AnimationStart)) /
					(SlideInAnimLength - SlideInInitialPauseLength)));
			} else {
				Animation = NoAnimation;
			}
			break;
		case SlidingOut:
			if (SlideOutAnimLength + AnimationStart > datTimeManager::GetElapsedTime()) {
				if (!SlideOutSoundPlayed) {
					if (Counts[CurrentList] >= 1) {
						SlideOutSound->Stop();
						SlideOutSound->Play();
					}
					SlideOutSoundPlayed = true;
				}
				int start = X;
				x = (int)(start + (SlideOutOffScreenPos - start) * EaseIn((datTimeManager::GetElapsedTime() - AnimationStart) / SlideOutAnimLength));
			} else {
				SetVisible(false);
				Animation = NoAnimation;
			}
			break;
		}
		float fade;
		if (CrossFading) {
			fade = Min(1.0f, Max(0.0f, (time - CrossFadeStart) / CrossFadeAnimLength));
			if (fade == 1.0f)
				CrossFading = false;
		} else {
			fade = 1.0f;
		}
		if (IsVisible() == true)
			DrawLists(CurrentList, LastList, Cursors[CurrentList].Row, Cursors[LastList].Row, 1.0f, Buffered ? fade : 1.0f, x, y, rowHeight,
				progress, pulse, LastCursors[CurrentList].Row, LastCursors[LastList].Row);
	}
}

// 0x00462E70
void mcUiListMenu::SetInput(const uiRef<uiInput> &input)
{
	Input = input;
}

// 0x00462EA0
void mcUiListMenu::UpdateInput()
{
	UpWanted = false;
	DownWanted = false;
	if (IsActive() && Input && Input->IsActive() && !Hiding) {
		bool fast = false;
		bool fromWheel;
		int lines = GetMouseLines(fromWheel);
		if (fromWheel && lines) {
			if (Animation == MovingUp && lines < 0)
				LinesToGo = Min(LinesToGo, -1);
			else if (Animation == MovingDown && lines > 0)
				LinesToGo = Max(LinesToGo, 1);
		}
		if (LinesToGo) {
			UpWanted = LinesToGo < 0;
			DownWanted = LinesToGo > 0;
		} else if (lines < 0) {
			UpWanted = true;
			RepeatCount = 10;
			LinesToGo = lines + 1;
			Displayf("mLinesToGoBuffered: %d", LinesToGo);
			fast = true;
		} else if (lines > 0) {
			DownWanted = true;
			RepeatCount = 10;
			LinesToGo = lines - 1;
			Displayf("mLinesToGoBuffered: %d", LinesToGo);
			fast = true;
		} else if (Input->IsKeyDown(uiInput::Up)) {
			UpWanted = true;
		} else if (Input->IsKeyDown(uiInput::Down)) {
			DownWanted = true;
		}
		if (Animation == NoAnimation) {
			RepeatCount = fast ? 10 : 0;
			Move();
		}
	} else {
		LinesToGo = 0;
	}
}
