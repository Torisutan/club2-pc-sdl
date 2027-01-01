// The file name is in the exe, next to its allocations.
#include "parse/csv.h"
#include "core/new.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/string.h"
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

// Ends the line at a comment. Our name.
inline void RemoveComment(char *line)
{
	if (strchr(line, '#'))
		*strchr(line, '#') = 0;
}

// 0x005E3420
void parCsvFile::Kill()
{
	if (Data) {
		int count = Rows * Columns;
		int i;
		for (i = 0; i < Columns; i++)
			delete[] Names[i];
		for (i = 0; i < count; i++)
			delete[] Data[i];
		delete[] Data;
		Data = 0;
	}
	delete[] Names;
	Names = 0;
}

// 0x005E34A0
bool parCsvFile::Load(const char *dir, const char *name, bool hasComments, int skipLines)
{
	Stream *stream = ASSETP->Open(dir, name, "csv", false, true);
	if (!stream)
		return false;

#line 77
	char *line = NEW char[LineSize];
	int i;
	if (hasComments) {
		for (i = 0; i < skipLines + 1; i++) {
			fgets(line, LineSize, stream);
			RemoveComment(line);
		}
	} else {
		fgets(line, LineSize, stream);
		RemoveComment(line);
	}

	Columns = 0;
	char *next = line;
	while (*next && Columns < MaxColumns) {
		while (*next && *next < ' ')
			next++;
		char *cell = next;
		while (*next >= ' ' && *next != ',')
			next++;
		if (*next)
			*next++ = 0;
		if (cell != next)
#line 105
			Names[Columns++] = StringDuplicate(cell, __FILE__, __LINE__);
	}

	Rows = 0;
	if (hasComments) {
		stream->Seek(0);
		for (i = 0; i < skipLines; i++)
			fgets(line, LineSize, stream);
	}
	while (fgets(line, LineSize, stream))
		Rows++;

	stream->Seek(0);
	if (hasComments) {
		for (i = 0; i < skipLines; i++)
			fgets(line, LineSize, stream);
	} else {
		fgets(line, LineSize, stream);
	}

#line 134
	Data = NEW char *[Rows * Columns];
	memset(Data, 0, Rows * Columns * sizeof(char *));

	Rows = 0;
	while (fgets(line, LineSize, stream)) {
		RemoveComment(line);
		int column = 0;
		bool found = false;
		next = line;
		while (*next && column < Columns) {
			while (*next && *next < ' ')
				next++;
			char *cell = next;
			while (*next >= ' ' && *next != ',')
				next++;
			if (*next)
				*next++ = 0;
			if (cell != next) {
#line 154
				Data[Rows * Columns + column] = StringDuplicate(cell, __FILE__, __LINE__);
				column++;
				found = true;
			}
		}
		if (found)
			Rows++;
	}
	stream->Close();
	delete[] line;
	return true;
}
