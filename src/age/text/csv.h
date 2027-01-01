// The file name and the function name are ours.
#ifndef TEXT_CSV_H
#define TEXT_CSV_H

// Splits a line of a .csv file. After size come count buffers of that size, one for each column.
// A column can be in quotes. Returns the number of columns in the line.
int SplitCsvLine(const char *line, int count, int size, ...);

#endif
