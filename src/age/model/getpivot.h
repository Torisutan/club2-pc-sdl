#ifndef MODEL_GETPIVOT_H
#define MODEL_GETPIVOT_H

class Matrix34;

bool GetPivot(Matrix34 &pivot, const char *baseName, const char *pivotName);
bool PivotExists(const char *baseName, const char *pivotName);
void FUN_00574d20();

#endif
