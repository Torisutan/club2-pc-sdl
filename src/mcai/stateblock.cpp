// "Block" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"


// 0x004C1520
aiStateBlock::aiStateBlock(aiBrain *brain) : aiState(brain)
{
}

// 0x004C1540
const char *aiStateBlock::GetName()
{
	return "Block";
}

bool aiStateBlock::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	return false;
}
