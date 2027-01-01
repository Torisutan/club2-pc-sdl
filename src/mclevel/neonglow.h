// The class name is in the exe ("neonglow", the name of its files), and so are the names that FileIO writes. The file name is ours.
#ifndef MCLEVEL_NEONGLOW_H
#define MCLEVEL_NEONGLOW_H

#include "data/fileio.h"
#include "vector/vector4.h"

// The settings of a glow around bright things. The PC version never draws it.
class mcNeonGlow : public parFileIO {
public:
	mcNeonGlow();                                        // 0x00516D70
	virtual ~mcNeonGlow();
	virtual void FileIO(datParser &parser);              // 0x00516DF0
	virtual const char *GetDirName() { return "tune/city"; }
	virtual const char *GetClassName() { return "neonglow"; }

	float BlurAmount;                                    // +0x0C
	Vector4 MinBlurColor;                                // +0x10
	int JitterAmt;                                       // +0x20
	bool BlurOn;                                         // +0x24
	Vector4 BlurOutputLevels;                            // +0x28
	bool Enabled;                                        // +0x38, our name
};

#endif
