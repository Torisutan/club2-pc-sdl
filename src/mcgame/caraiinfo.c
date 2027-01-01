// The file name and the names of the methods are ours; the settings have the names in the files.
#include "carsim.h"
#include "data/parser.h"


// 0x004DB880
carAIInfo::~carAIInfo()
{
}

// 0x004DB890
void carAIInfo::FileIO(datParser &parser)
{
	parser.AddValue("TurnConst", &TurnConst);
	parser.AddValue("HBEarlyTime", &HandbrakeEarlyTime);
	parser.AddValue("HBSteerMultiplier", &HandbrakeSteerMultiplier);
	parser.AddValue("MaxBrakeDecel", &MaxBrakeDeceleration);
	parser.AddValue("SteerScalar", &SteerScalar);
	parser.AddValue("SteerGamma", &SteerGamma);
	parser.AddValue("CarFrictionHandling", &CarFrictionHandling);
	parser.AddValue("FrictionMultiplier", &FrictionMultiplier);
	parser.AddValue("SlidingFrictionFactor", &SlidingFrictionFactor);
}

// 0x004DB970
carAIInfo::carAIInfo()
{
	TurnConst = 15.0f;
	HandbrakeEarlyTime = 0.05f;
	MaxBrakeDeceleration = 20.0f;
	HandbrakeSteerMultiplier = 3.0f;
	SteerScalar = 7.0f;
	SteerGamma = 1.0f;
	CarFrictionHandling = 0.7f;
	FrictionMultiplier = 1.1f;
	SlidingFrictionFactor = 0.85f;
}
