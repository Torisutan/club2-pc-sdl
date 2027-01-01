// The file name is opponenticon.c. The class name and the names of the members with m_ are in the exe. Only what other files
// use is declared; the other names are ours.
#ifndef MCGAME_OPPONENTICON_H
#define MCGAME_OPPONENTICON_H

#include "data/fileio.h"
#include "vector/vector4.h"

// The settings of the icons above the cars.
class mcIconGlobal : public parFileIO {
public:
	enum { NumColors = 5 };

	Vector4 m_laserStartColor[NumColors];                // +0x0C
	Vector4 m_laserEndColor[NumColors];                  // +0x5C
	Vector4 m_iconColor[NumColors];                      // +0xAC
	Vector4 m_flagFlashColor;                            // +0xFC
	float m_flagFlashRate;                               // +0x10C
	float m_flagImmuneFlashRate;                         // +0x110

	mcIconGlobal();
	~mcIconGlobal();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcIconGlobal"; }
	virtual const char *GetDirName() { return "tune/vehicle"; }
};

// The size of the icon above one kind of car, in the tuning file of its model.
class mcOpponentIcon {
public:
	mcOpponentIcon();
	~mcOpponentIcon();                                   // empty, merged by LINK with others at 0x005C3560

	void FileIO(datParser &parser);

	float m_iconHeight;                                  // +0x00
	float m_iconScale;                                   // +0x04
	float m_iconStartHeight;                             // +0x08
};

void CreateOpponentIcon();
void DestroyOpponentIcon();

extern mcIconGlobal *ICONGLOBAL;                             // 0x006993D4, our name

#endif
