// The file name (listmenu.c), mcUiListMenu and the names in its tuning file are in the exe. The other names are ours.
#ifndef MCUI_LISTMENU_H
#define MCUI_LISTMENU_H

#include "ui/input.h"
#include "ui/visual.h"

class datParser;
class gfxTexture;
class sndControl;
class txtFontTex;

enum : unsigned int {
	mcUiListMenuClicked = uiInputEvent | 130100          // comes with a uiItemEventData
};

// A column of a list, with texts or with pictures.
class mcUiListColumn {
public:
	mcUiListColumn() : Width(75), HasText(false), AlignmentH(AlignLeft), TextLength(0), Texts(0), OffsetY(0), ImageScale(1.0f) {}

	virtual void FileIO(const char *name, datParser &parser);

	enum { AlignCenter, AlignLeft, AlignRight };

	int Width;                           // +0x04
	bool HasText;                        // +0x08
	int AlignmentH;                      // +0x0C
	int TextLength;                      // +0x10
	wchar_t *Texts;                      // +0x14, of all items
	int OffsetY;                         // +0x18
	float ImageScale;                    // +0x1C
};

// A list of items with a cursor in the middle, that scrolls. If it is buffered, a second list can be filled while the first one is on
// the screen; then the menu fades from one to the other.
class mcUiListMenu : public uiVisual {
public:
	// The things of an item in all columns.
	union Cell {
		wchar_t *Text;
		gfxTexture *Texture;
	};

	enum { ItemDisabled = 1 };

	struct Item {
		Item() { Key = 0; Cells = 0; Flags = 0; }

		long long Key;
		Cell *Cells;
		int Flags;
	};

	mcUiListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font, bool wordWrap);
	~mcUiListMenu();

	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiListMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiListMenu", name)) return true; return uiVisual::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();
	virtual void Clear(bool onlyNext);
	virtual void UpdateInput();
	virtual void GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse);

	void SetInput(const uiRef<uiInput> &input);

	void SetImageColumn(int column);
	void SetTextColumn(int column, int length);
	void CreateTexts();

	// List -1 is the one that is being filled.
	Item *AddItem(long long key, int flags);
	void SetText(Item *item, int column, const wchar_t *text);
	void SetTexture(Item *item, int column, gfxTexture *texture);
	bool SetCursorRow(int row, int list);
	bool SetCursor(long long key, int list);
	int Find(long long key, int list);

	bool HasCursor() const { return Cursors[CurrentList].Valid == true && Counts[CurrentList]; }
	bool IsAtLastRow() const { return Cursors[CurrentList].Row == Counts[CurrentList] - 1; }
	int GetCursorRow() const { return Cursors[CurrentList].Row; }
	long long GetCursorKey() const { return Cursors[CurrentList].Key; }
	bool IsIdle();

	enum { ColorRegular, ColorCursor, ColorMultiplier, ColorCount };
	void SetColor(int which, const Vector4 &color);

protected:
	enum { ListCount = 3 };
	enum { NoAnimation, MovingUp, MovingDown, SlidingIn, SlidingOut };

	struct Cursor {
		Cursor() { Valid = false; Key = -1; Row = 0; }

		void Set(const Cursor &cursor);

		bool Valid;
		long long Key;
		int Row;
	};

	int GetListCount() const { return Buffered ? 3 : 1; }
	Item *GetItem(int row, int list);
	Cell *GetCell(int row, int column, int list);
	wchar_t *GetText(mcUiListColumn *column, int row, int list);
	void GetVisibleRows(int list, int cursorRow, int y, int &top, int &first, int &last);
	void DrawTexture(Cell *cell, Vector4 color, mcUiListColumn *column, int x, int y);
	void DrawLists(int list, int lastList, int cursorRow, int cursorRowInLast, float alpha, float fade, int x, int y, int rowHeight,
		float progress, float pulse, int lastCursorRow, int lastCursorRowInLast);
	void ShowNextList();
	void GetCursor(Cursor &cursor, int list, bool last);
	void RestoreCursor(const Cursor &cursor, int list, bool last);
	void Move();
	int GetMouseLines(bool &fromWheel);

	uiRef<uiInput> Input;                // +0x58
	datRef<uiItemEventData> ItemData;    // +0x5C, sent with the events
	bool Buffered;                       // +0x60
	int MaxItems;                        // +0x64, of each list
	int ColumnCount;                     // +0x68
	int Counts[ListCount];               // +0x6C
	mcUiListColumn *Columns;             // +0x78
	Item *Items;                         // +0x7C
	Cell *Cells;                         // +0x80
	int BoundingBoxHeight;               // +0x84
	int RowHeight;                       // +0x88
	bool HasTexts;                       // +0x8C
	txtFontTex *Font;                    // +0x90
	float TextZoom;                      // +0x94
	int NextList;                        // +0x98
	int CurrentList;                     // +0x9C
	int LastList;                        // +0xA0
	bool Changed;                        // +0xA4
	bool CursorChanged;                  // +0xA5
	Cursor Cursors[ListCount];           // +0xA8
	Cursor LastCursors[ListCount];       // +0xF0
	Vector4 Colors[ColorCount];          // +0x138
	float CursorPulseSpeed;              // +0x168
	float CursorMinPulseValue;           // +0x16C
	float CrossFadeStart;                // +0x170
	bool CrossFading;                    // +0x174
	float CrossFadeAnimLength;           // +0x178
	int Animation;                       // +0x17C
	float AnimationStart;                // +0x180
	float AnimationLength;               // +0x184
	bool WordWrap;                       // +0x188
	float Scroll[ListCount];             // +0x18C
	float UpDownAnimLengthMin;           // +0x198
	float UpDownAnimLengthMax;           // +0x19C
	int NumLinesToMaxUpDownSpeed;        // +0x1A0
	float SlideInAnimLength;             // +0x1A4
	float SlideInInitialPauseLength;     // +0x1A8
	int SlideInOffScreenPos;             // +0x1AC
	float SlideOutAnimLength;            // +0x1B0
	int Unknown1B4;                      // +0x1B4
	int SlideOutOffScreenPos;            // +0x1B8
	bool DownWanted;                     // +0x1BC
	bool UpWanted;                       // +0x1BD
	int LinesToGo;                       // +0x1C0, after a click
	sndControl *UpSound;                 // +0x1C4
	sndControl *DownSound;               // +0x1C8
	sndControl *SlideInSound;            // +0x1CC
	sndControl *SlideOutSound;           // +0x1D0
	bool SlideInSoundPlayed;             // +0x1D4
	bool SlideOutSoundPlayed;            // +0x1D5
	int MouseRow;                        // +0x1D8, or -1
	int RepeatCount;                     // +0x1DC
	bool Hiding;                         // +0x1E0
};

#endif
