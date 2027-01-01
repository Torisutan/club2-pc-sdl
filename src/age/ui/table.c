// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/table.h"
#include "ui/base.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"


// PlaceCell and PlaceCells are in docs/wip/ui_table.c.
// #line gives an allocation its original line number, which the exe holds.

// 0x00564380
void uiTable::ArrangeLines()
{
	int x = 0;
	int y = 0;
	int i;
	for (i = 0; i < ColumnCount; i++) {
		Columns[i].Position = x;
		x += Columns[i].Size;
	}
	for (i = 0; i < RowCount; i++) {
		Rows[i].Position = y;
		y += Rows[i].Size;
	}
	if (!FixedScroll) {
		Line &column = Columns[SelectedColumn];
		if (ScrollX + column.Position < 0)
			ScrollX = -column.Position;
		if (ScrollX + column.Size + column.Position > Width)
			ScrollX = Width - column.Size - column.Position;
		Line &row = Rows[SelectedRow];
		if (ScrollY + row.Position < 0)
			ScrollY = -row.Position;
		if (ScrollY + row.Size + row.Position > Height)
			ScrollY = Height - row.Size - row.Position;
	}
	Changed = false;
}

// 0x00564450
uiTable::~uiTable()
{
	delete[] Cells;
	delete[] Rows;
	delete[] Columns;
}

// 0x00564550
void uiTable::Create(int columns, int rows)
{
#line 74
	Cells = NEW Cell[ColumnCount * rows];
	Rows = NEW Line[RowCount];
	Columns = NEW Line[ColumnCount];
#line 78
	CellPosition = NEW uiPositionEventData;
	CellsPosition = NEW uiPositionEventData;
	AddToMaster(10000);
	Changed = true;
	SetFileFromMaster(true);
}


template <class T> inline void CheckReferences(datRef<T> data) {}

inline void SetXY(uiPositionEventData *data, int x, int y) { data->X = x; data->Y = y; }

// 0x005646E0
void uiTable::PlaceCell(int column, int row)
{
	uiRef<uiWidget> widget;
	int x = Columns[column].Position + GetCell(column, row).OffsetX + ScrollX + X;
	int y = Rows[row].Position + GetCell(column, row).OffsetY + ScrollY + Y;
	SetXY(&*CellPosition, x, y);
	if (uiBase::Get()->Find(GetCell(column, row).Id, widget, 0)) {
		CheckReferences(CellPosition);
		{
			datRef<uiEventData> data(CellPosition);
			Call(widget, GetCell(column, row).Method, this, uiVisualSetPosition, data);
		}
		CheckReferences(CellPosition);
	}
}


// 0x00564840
void uiTable::PlaceCells()
{
	uiRef<uiWidget> widget;
	uiRef<uiBase> base = uiBase::Get();
	for (int column = 0; column < ColumnCount; column++) {
		for (int row = 0; row < RowCount; row++) {
			int x = Columns[column].Position + ScrollX + X;
			int y = Rows[row].Position + ScrollY + Y;
			Cell &cell = GetCell(column, row);
			CellsPosition->Y = cell.OffsetY + y;
			CellsPosition->X = cell.OffsetX + x;
			if (base->Find(GetCell(column, row).Id, widget, 0)) {
				CheckReferences(CellsPosition);
				Call(widget, GetCell(column, row).Method, this, uiVisualSetPosition, datRef<uiEventData>(CellsPosition));
				CheckReferences(CellsPosition);
				if (x >= X - MarginLeft && y >= Y - MarginTop && x + Columns[column].Size <= X + Width + MarginRight &&
					y + Rows[row].Size <= Y + Height + MarginBottom)
					Call(widget, GetCell(column, row).Method, this, uiTableCellShown, 0);
				else
					Call(widget, GetCell(column, row).Method, this, uiTableCellHidden, 0);
			}
		}
	}
	SendEvent(uiTableDrawn, 0);
}

// 0x00564B20
uiTable::uiTable(const char *name, int columns, int rows, int x, int y, const uiRef<uiMaster> &master)
	: uiWidget(name, master, true, true), Cells(0), ColumnCount(columns), RowCount(rows), Rows(0), Columns(0), Changed(false), X(x), Y(y),
	  Width(9999), Height(9999), ScrollX(0), ScrollY(0), FixedScroll(0), MarginLeft(5000), MarginTop(5000), MarginRight(5000),
	  MarginBottom(5000), SelectedColumn(0), SelectedRow(0)
{
	Create(columns, rows);
}

// 0x00564BC0
bool uiTable::Arrange()
{
	if (Changed) {
		ArrangeLines();
		PlaceCells();
		return true;
	}
	return false;
}

// 0x00564BE0
void uiTable::ArrangeCell(int column, int row)
{
	if (!Arrange())
		PlaceCell(column, row);
}

// 0x00564C10
void uiTable::Update()
{
	uiWidget::Update();
	if (IsActive())
		Arrange();
}

// 0x00564C30
void uiTable::SetPosition(const datRef<uiEventData> &data)
{
	if (X != static_cast<uiPositionEventData &>(*data).X || Y != static_cast<uiPositionEventData &>(*data).Y) {
		X = static_cast<uiPositionEventData &>(*data).X;
		Y = static_cast<uiPositionEventData &>(*data).Y;
		SendEvent(uiVisualPositionSet, data);
		Changed = true;
		Arrange();
	}
}

// 0x00564C80
void uiTable::SetCell(uiRef<uiWidget> widget, int column, int row, uiEventMethod method)
{
	int id = widget->GetId();
	GetCell(column, row).Id = id;
	GetCell(column, row).Method = method;
	ArrangeCell(column, row);
}

// 0x00564CE0
void uiTable::Select(int column, int row)
{
	SelectedColumn = column;
	SelectedRow = row;
	Changed = true;
}

// 0x00564D00
void uiTable::Rearrange()
{
	Changed = true;
	Arrange();
}

// 0x00564D10
void uiTable::AfterLoad()
{
	Rearrange();
}

// 0x00564D20
void uiTable::FileIO(datParser &parser)
{
	char name[160];
	int i;
	int j;
	formatf(name, sizeof(name), "%s.PosX", Name->Get());
	parser.AddValue(name, &X);
	formatf(name, sizeof(name), "%s.PosY", Name->Get());
	parser.AddValue(name, &Y);
	formatf(name, sizeof(name), "%s.BBoxWidth", Name->Get());
	parser.AddValue(name, &Width);
	formatf(name, sizeof(name), "%s.BBoxHeight", Name->Get());
	parser.AddValue(name, &Height);
	for (i = 0; i < ColumnCount; i++) {
		formatf(name, sizeof(name), "%s.Col:%x.Width", Name->Get(), i);
		parser.AddValue(name, &Columns[i].Size);
	}
	for (i = 0; i < RowCount; i++) {
		formatf(name, sizeof(name), "%s.Row:%x.Height", Name->Get(), i);
		parser.AddValue(name, &Rows[i].Size);
	}
	for (i = 0; i < RowCount; i++) {
		for (j = 0; j < ColumnCount; j++) {
			formatf(name, sizeof(name), "%s.Row:%x.Col:%x.OffsetX", Name->Get(), i, j);
			parser.AddValue(name, &GetCell(j, i).OffsetX);
			formatf(name, sizeof(name), "%s.Row:%x.Col:%x.OffsetY", Name->Get(), i, j);
			parser.AddValue(name, &GetCell(j, i).OffsetY);
		}
	}
	Rearrange();
}

// 0x00564F80
void uiTable::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiVisualSetPosition:
			if (object)
				SetPosition(object);
			break;
		case uiSelectionChanged:
			if (object)
				Select(static_cast<uiPositionEventData *>(object)->X, static_cast<uiPositionEventData *>(object)->Y);
			break;
		default:
			uiWidget::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiWidget::HandleEvent(sender, event, data);
}
