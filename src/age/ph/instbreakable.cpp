#include "ph/inst.h"
#include "ph/level.h"


// 0x005913E0
phInstBreakable::phInstBreakable()
{
	Unknown42 = 0;
	Unknown44 = 0.0f;
	Unknown48 = 0.0f;
	Unknown4C = 0;
	StartLevelIndex = NoLevelIndex;
}

// 0x00591410
bool phInstBreakable::Break(phImpact *impact, phLevel *level, phBreakResult &result)
{
	result.Type = phBreakResult::SELF;
	return true;
}

// 0x00591420
void phInstBreakable::PutBack(phLevel *level)
{
	level->PutBack(LevelIndex, StartLevelIndex);
}
