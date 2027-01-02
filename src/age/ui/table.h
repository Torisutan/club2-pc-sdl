// The file name, uiTable and the names in its tuning file (Col, Row, Width, Height, OffsetX, OffsetY, BBoxWidth, BBoxHeight) are in
// the exe. Every other name here is ours.
#ifndef UI_TABLE_H
#define UI_TABLE_H

#include "ui/visual.h"

enum : unsigned int {
	uiTableDrawn = uiNotice | 11000,     // every cell is in its place
	uiTableCellHidden = uiNotice | 11010,
	uiTableCellShown = uiNotice | 11020,
	uiSelectionChanged = uiNotice | 7000
};

// Widgets in columns and rows. If they need more room than the table has, it moves them to keep the selected cell in view.
class uiTable : public uiWidget {
public:
	uiTable(const char *name, int columns, int rows, int x, int y, const uiRef<uiMaster> &master);
	~uiTable();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void AfterLoad();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "uiTable"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiTable", name)) return true; return uiWidget::IsClass(name); }

	void SetCell(uiRef<uiWidget> widget, int column, int row, uiEventMethod method);
	void Select(int column, int row);
	void SetPosition(const datRef<uiEventData> &data);
	void Rearrange();

private:
	struct Cell {
		Cell() { Id = 0; OffsetX = 0; OffsetY = 0; Method = 0; }

		int Id;                          // of the widget
		int OffsetX;
		int OffsetY;
		uiEventMethod Method;            // gets the position of the cell
	};

	// A column or a row.
	struct Line {
		Line() { Size = 20; Position = 0; }

		int Size;
		int Position;
	};

	void Create(int columns, int rows);
	void ArrangeLines();
	void PlaceCell(int column, int row);
	void PlaceCells();
	bool Arrange();
	void ArrangeCell(int column, int row);

	Cell &GetCell(int column, int row) { return Cells[column * RowCount + row]; }

	Cell *Cells;                         // +0x48, one column after the other
	int ColumnCount;                     // +0x4C
	int RowCount;                        // +0x50
	Line *Rows;                          // +0x54
	Line *Columns;                       // +0x58
	bool Changed;                        // +0x5C
	int X;                               // +0x60
	int Y;                               // +0x64
	int Width;                           // +0x68
	int Height;                          // +0x6C
	int ScrollX;                         // +0x70
	int ScrollY;                         // +0x74
	int FixedScroll;                     // +0x78, set if the table does not follow the selected cell
	int MarginLeft;                      // +0x7C, cells further out than these are hidden
	int MarginTop;                       // +0x80
	int MarginRight;                     // +0x84
	int MarginBottom;                    // +0x88
	int SelectedColumn;                  // +0x8C
	int SelectedRow;                     // +0x90
	datRef<uiPositionEventData> CellPosition;              // +0x94, for PlaceCell
	datRef<uiPositionEventData> CellsPosition;             // +0x98, for PlaceCells
};

#endif
