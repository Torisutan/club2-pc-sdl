#include "getpivot.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/resource.h"
#include "data/stream.h"
#include "vector/matrix34.h"
#include <string.h>


static HashTable PivotHash(101);

char GeometryDir[64] = "geometry";                       // 0x00673EA0, the size is a guess: it has 64 to 80 bytes

// 0x00574B20
bool GetPivot(const char *dir, Matrix34 &pivot, const char *baseName, const char *pivotName)
{
	char name[64];
	formatf(name, sizeof(name), "%s_%s", baseName, pivotName);

	Matrix34 *resource = (Matrix34 *)FUN_00614ef0(name, MAKE_MAGIC('P', 'I', 'V', '0'));
	if (resource) {
		pivot.Set(*resource);
		return true;
	}

	const void *data;
	if (PivotHash.Access(name, &data) == true) {
		if (data) {
			pivot = *(const Matrix34 *)data;
			return true;
		}
		return false;
	}

	Stream *stream = ASSETP->Open(dir, name, "mtx", true, true);
	if (stream) {
		stream->Read(&pivot, sizeof(pivot));
#line 61
		Matrix34 *copy = NEW Matrix34;
		memcpy(copy, &pivot, sizeof(pivot));
		PivotHash.Insert(name, copy);
		stream->Close();
		return true;
	}
	PivotHash.Insert(name, 0);
	return false;
}

// Our name.
// 0x00574C70
bool PivotExists(const char *dir, const char *baseName, const char *pivotName)
{
	char name[64];
	formatf(name, sizeof(name), "%s_%s", baseName, pivotName);

	const void *data = 0;
	if (PivotHash.Access(name, &data) == true)
		return data != 0;
	if (FUN_00614ef0(name, MAKE_MAGIC('P', 'I', 'V', '0')))
		return true;
	if (ASSETP->Exists(dir, name, "mtx"))
		return true;
	PivotHash.Insert(name, 0);
	return false;
}

// 0x00574D20
void FUN_00574d20()
{
	HashPosition position;
	for (bool found = PivotHash.GetFirstEntry(position); found; found = PivotHash.GetNextEntry(position))
		delete position.Data;
	PivotHash.Kill();
}

// 0x00574D70
bool GetPivot(Matrix34 &pivot, const char *baseName, const char *pivotName)
{
	return GetPivot(GeometryDir, pivot, baseName, pivotName);
}

// 0x00574D90
bool PivotExists(const char *baseName, const char *pivotName)
{
	return PivotExists(GeometryDir, baseName, pivotName);
}
