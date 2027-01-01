// The class names and the names in the tuning files are in the exe. The other names are ours.
#ifndef MCHUD_HUDSPEEDOMETER_H
#define MCHUD_HUDSPEEDOMETER_H

// The file that makes this class reached the header through "..", its allocation lines show that path.
#undef DATASINGLETON_FILE
#define DATASINGLETON_FILE "..\\mchud/datasingleton.h"
#include "mchud/datasingleton.h"
#include "mchud/hudElement.h"
#include "mchud/hudShared.h"
#include "text/format.h"
#include "vector/vector4.h"

class txtFontTex;
class vehSim;

class hudSpeedometerShared : public hudShared {
public:
	hudSpeedometerShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudSpeedometerShared"; }

	Vector4 RegularColor;                // +0x10
	Vector4 HighlightColor;              // +0x20
	float LowerHighlightThreshold;       // +0x30, a part of the speed that counts as high
	float UpperHighlightThreshold;       // +0x34
};

// Read again for each number of players on the screen.
class hudSpeedometerSharedNumViewports : public hudShared {
public:
	hudSpeedometerSharedNumViewports();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudSpeedometerSharedNumViewports"; }

	float Scaling;                       // +0x10
};

// The speed as a number.
class hudSpeedometer : public hudElement {
public:
	hudSpeedometer();
	~hudSpeedometer();

	virtual const char *GetClassName() { return "hudSpeedometer"; }
	virtual void FileIO(datParser &parser) { hudElement::FileIO(parser); }
	virtual void Draw();
	virtual void PositionChanged();
	virtual void Init(int player, hudHud *hud, int anchor);

private:
	void SetFormat();
	void SetMetric(bool metric);

	DataSingleton<hudSpeedometerShared> Shared;        // +0x30
	DataSingleton<hudSpeedometerSharedNumViewports> SharedNumViewports; // +0x31
	txtFontTex *Font;                    // +0x34
	vehSim *Sim;                         // +0x38
	txtFormat Format;                    // +0x3C
	bool Metric;                         // +0x7C, km/h in place of mph
};

#endif
