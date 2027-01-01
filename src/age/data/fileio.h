// Names: asFileIO in OpenMM2, code/midtown2/arts7/asfileio.h (GPL-3.0). The class name parFileIO is in the exe.
#ifndef DATA_FILEIO_H
#define DATA_FILEIO_H

#include "data/base.h"

class datParser;

// An object with a file of tuning values, read and written through FileIO.
class parFileIO : public datBase {
public:
	parFileIO();
	~parFileIO();

	virtual bool Save();
	virtual bool Load();
	virtual void FileIO(datParser &parser);
	virtual void AfterLoad() {}
	virtual void BeforeSave() {}
	virtual const char *GetDirName() { return "tune"; }
	virtual const char *GetClassName();

	void SetName(const char *name);

protected:
	char *Name;
	int Unknown08;
};

#endif
