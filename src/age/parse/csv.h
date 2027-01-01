// Names: parCsvFile in OpenMM2, code/midtown2/data7/parcsvfile.h (GPL-3.0), and the Midtown Madness 2 linker map.
// The path of this file is in the exe. The names of the data members are ours.
#ifndef PARSE_CSV_H
#define PARSE_CSV_H

#include "core/new.h"

// A table in a text file, with commas between the columns. The first line has the names of the columns.
class parCsvFile {
public:
#line 10 "../../../age/src\\parse/csv.h"
	parCsvFile() { MaxColumns = 22; LineSize = 512; Data = 0; Columns = 0; Rows = 0; Names = NEW char *[MaxColumns]; }
	~parCsvFile() { Kill(); }

	void Kill();
	bool Load(const char *dir, const char *name, bool hasComments, int skipLines);

	// Our names.
	int GetNumRows() const { return Rows; }
	const char *GetCell(int row, int column) const { return Data[row * Columns + column]; }	// 0 if it is empty

private:
	int MaxColumns;
	int LineSize;
	char **Names;
	char **Data;                         // Rows * Columns strings, empty cells are 0
	int Columns;
	int Rows;
};

#endif
