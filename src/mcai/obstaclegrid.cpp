// The file name and the class name are from texts in the exe; the names of the methods are ours.
#include "mcai/railnetwork.h"

#include <string.h>

#include "core/new.h"
#include "core/output.h"
#include "mcai/ambientvehicle.h"
#include "vector/matrix34.h"


// 0x004FB090
aiObstacleGrid::aiObstacleGrid()
{
	NumRows = 0;
	NumColumns = 0;
	NumCells = 0;
	Min.x = 0.0f;
	Min.y = 0.0f;
	Max.x = 0.0f;
	Max.y = 0.0f;
	Cells = 0;
}

// 0x004FB0B0
aiObstacleGrid::~aiObstacleGrid()
{
	for (int i = 0; i < NumCells; i++) {
		if (Cells[i]) {
			Errorf("~aiObstacleGrid - not empty");
			int type = Cells[i]->Virtual14();
			Errorf("  - obstacle of type %d remains", type);
			if (type == 2)
				Errorf(" - ambient %s", ((aiAmbientVehicle *)Cells[i])->Type->Name);
			Cells[i]->GetObstacleMatrix().d.Print("obstacle location", false);
		}
	}
	delete[] Cells;
}

// 0x004FB150
void aiObstacleGrid::Init(const Vector2 &min, const Vector2 &max)
{
	int left = min.x >= 0.0f ? 0 : 1 - (int)(min.x * 0.05f);
	int right = max.x <= 0.0f ? 0 : 1 - (int)(max.x * -0.05f);
	int top = min.y >= 0.0f ? 0 : 1 - (int)(min.y * 0.05f);
	int bottom = max.y <= 0.0f ? 0 : 1 - (int)(max.y * -0.05f);
	NumColumns = right + left;
	if (NumColumns < 1)
		NumColumns = 1;
	NumRows = bottom + top;
	if (NumRows < 1)
		NumRows = 1;
	Min.x = left * -20.0f;
	Min.y = top * -20.0f;
	Max.x = NumColumns * 20.0f + Min.x;
	Max.y = NumRows * 20.0f + Min.y;
	NumCells = NumRows * NumColumns;
	Cells = NEW aiObstacle *[NumCells];
	memset(Cells, 0, NumCells * sizeof(aiObstacle *));
}

// 0x004FB2C0
unsigned short aiObstacleGrid::FindCell(int &column, int &row, const Vector3 &position)
{
	if (position.x < Min.x || position.x >= Max.x || position.z < Min.y || position.z >= Max.y) {
		row = 0;
		column = 0;
		return 0xffff;
	}
	column = (int)((position.x - Min.x) * 0.05f);
	row = (int)((position.z - Min.y) * 0.05f);
	return (unsigned short)(row * NumColumns + column);
}

// 0x004FB360
aiObstacle *aiObstacleGrid::GetFirst(unsigned short cell)
{
	if (cell >= NumCells)
		return 0;
	return Cells[cell];
}

// 0x004FB380
void aiObstacleGrid::GetNeighbors(unsigned short cell, aiObstacle **lists)
{
	if (cell >= NumCells) {
		memset(lists, 0, 9 * sizeof(aiObstacle *));
		return;
	}
	int row = cell / NumColumns;
	int column = cell - row * NumColumns;
	unsigned short count = 0;
	for (int i = row - 1; i <= row + 1; i++) {
		if (i >= 0 && i < NumRows) {
			for (int j = column - 1; j <= column + 1; j++) {
				if (j >= 0 && j < NumColumns)
					lists[count] = Cells[i * NumColumns + j];
				else
					lists[count] = 0;
				count++;
			}
		} else {
			lists[count] = lists[count + 1] = lists[count + 2] = 0;
			count += 3;
		}
	}
}

// 0x004FB450
void aiObstacleGrid::GetCellsAhead(unsigned short cell, const Vector3 &direction, aiObstacle **lists)
{
	if (cell >= NumCells) {
		memset(lists, 0, 9 * sizeof(aiObstacle *));
		return;
	}
	int row = cell / NumColumns;
	int column = cell - row * NumColumns;
	int left = direction.x > 0.1f ? column : column - 1;
	if (left < 0)
		left = 0;
	int right = direction.x < -0.1f ? column : column + 1;
	if (right >= NumColumns)
		right = NumColumns - 1;
	int top = direction.z > 0.1f ? row : row - 1;
	if (top < 0)
		top = 0;
	int bottom = direction.z < -0.1f ? row : row + 1;
	if (bottom >= NumRows)
		bottom = NumRows - 1;
	unsigned short count = 0;
	aiObstacle **cells = &Cells[top * NumColumns];
	for (int i = top; i <= bottom; i++) {
		for (int j = left; j <= right; j++) {
			*lists++ = cells[j];
			count++;
		}
		cells += NumColumns;
	}
	while (count < 9) {
		*lists++ = 0;
		count++;
	}
}

// 0x004FB580
void aiObstacleGrid::GetCellsAhead(unsigned short cell, const Vector3 &position, float distance, const Vector3 &direction, aiObstacle **lists)
{
	if (cell >= NumCells) {
		memset(lists, 0, 9 * sizeof(aiObstacle *));
		return;
	}
	int row = cell / NumColumns;
	int column = cell - row * NumColumns;
	int left;
	if (direction.x > 0.1f)
		left = column;
	else
		left = column - 1;
	int right;
	if (direction.x < -0.1f)
		right = column;
	else
		right = column + 1;
	int top;
	if (direction.z > 0.1f)
		top = row;
	else
		top = row - 1;
	int bottom;
	if (direction.z < -0.1f)
		bottom = row;
	else
		bottom = row + 1;
	float x = position.x - Min.x - column * 20;
	float z = position.z - Min.y - row * 20;
	if (x > distance && left < column)
		left = column;
	if (20.0f - x > distance && right > column)
		right = column;
	if (z > distance && top < row)
		top = row;
	if (20.0f - z > distance && bottom > row)
		bottom = row;
	if (left < 0)
		left = 0;
	else if (right >= NumColumns)
		right = NumColumns - 1;
	if (top < 0)
		top = 0;
	else if (bottom >= NumRows)
		bottom = NumRows - 1;
	unsigned short count = 0;
	aiObstacle **cells = &Cells[top * NumColumns];
	for (int i = top; i <= bottom; i++) {
		for (int j = left; j <= right; j++) {
			*lists++ = cells[j];
			count++;
		}
		cells += NumColumns;
	}
	while (count < 9) {
		*lists++ = 0;
		count++;
	}
}

// 0x004FB740
void aiObstacleGrid::GetNeighborsAhead(unsigned short cell, const Vector3 &direction, aiObstacle **lists)
{
	if (cell >= NumCells) {
		memset(lists, 0, 9 * sizeof(aiObstacle *));
		return;
	}
	int row = cell / NumColumns;
	int column = cell - row * NumColumns;
	int left = column - 1;
	int top = row - 1;
	if (direction.x < -0.5f)
		left--;
	else if (direction.x > 0.5f)
		left++;
	if (direction.z < -0.5f)
		top--;
	else if (direction.z > 0.5f)
		top++;
	int right = left + 2;
	int bottom = top + 2;
	if (left < 0)
		left = 0;
	else if (right >= NumColumns)
		right = NumColumns - 1;
	if (top < 0)
		top = 0;
	else if (bottom >= NumRows)
		bottom = NumRows - 1;
	unsigned short count = 0;
	aiObstacle **cells = &Cells[top * NumColumns];
	for (int i = top; i <= bottom; i++) {
		for (int j = left; j <= right; j++) {
			*lists++ = cells[j];
			count++;
		}
		cells += NumColumns;
	}
	while (count < 9) {
		*lists++ = 0;
		count++;
	}
}

// 0x004FB870
void aiObstacleGrid::GetMoreNeighborsAhead(unsigned short cell, const Vector3 &direction, aiObstacle **lists)
{
	if (cell >= NumCells) {
		memset(lists, 0, 12 * sizeof(aiObstacle *));
		return;
	}
	int row = cell / NumColumns;
	int column = cell - row * NumColumns;
	int left = column - 1;
	int top = row - 1;
	int right = left + 2;
	int bottom = top + 2;
	if (direction.x < -0.7071068f)
		left--;
	else if (direction.x > 0.7071068f)
		right++;
	else if (direction.z < -0.7071068f)
		top--;
	else
		bottom++;
	if (left < 0)
		left = 0;
	else if (right >= NumColumns)
		right = NumColumns - 1;
	if (top < 0)
		top = 0;
	else if (bottom >= NumRows)
		bottom = NumRows - 1;
	unsigned short count = 0;
	aiObstacle **cells = &Cells[top * NumColumns];
	for (int i = top; i <= bottom; i++) {
		for (int j = left; j <= right; j++) {
			*lists++ = cells[j];
			count++;
		}
		cells += NumColumns;
	}
	while (count < 12) {
		*lists++ = 0;
		count++;
	}
}

// 0x004FB9A0
void aiObstacleGrid::Remove(aiObstacle *obstacle)
{
	if (obstacle->Cell < NumCells) {
		if (!obstacle->Previous) {
			Cells[obstacle->Cell] = obstacle->Next;
			if (Cells[obstacle->Cell])
				Cells[obstacle->Cell]->Previous = 0;
		} else {
			obstacle->Previous->Next = obstacle->Next;
			if (obstacle->Previous->Next)
				obstacle->Next->Previous = obstacle->Previous;
		}
		obstacle->Next = 0;
		obstacle->Previous = 0;
		obstacle->Cell = 0xffff;
	}
}

// 0x004FBA10
unsigned short aiObstacleGrid::GetCell(const Vector3 &position)
{
	int column, row;
	return FindCell(column, row, position);
}

// 0x004FBA30
void aiObstacleGrid::Update(aiObstacle *obstacle)
{
	unsigned short cell = GetCell(obstacle->GetObstacleMatrix().d);
	if (obstacle->Cell != cell) {
		Remove(obstacle);
		obstacle->Cell = cell;
		if (cell < NumCells) {
			obstacle->Previous = 0;
			obstacle->Next = Cells[cell];
			if (Cells[cell])
				Cells[cell]->Previous = obstacle;
			Cells[cell] = obstacle;
		}
	}
}

// 0x004FBA90
void aiObstacleGrid::FUN_004fba90()
{
	for (int i = 0; i < NumCells; i++) {
		for (const aiObstacle *obstacle = Cells[i]; obstacle; obstacle = obstacle->Next)
			;
	}
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void aiObstacleGrid::Draw()
{
}
