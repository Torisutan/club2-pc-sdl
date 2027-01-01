// "Idle" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "mcai/brain.h"


// 0x004C2A00
aiStateIdle::aiStateIdle(aiBrain *brain) : aiState(brain)
{
}

// 0x004C2A20
const char *aiStateIdle::GetName()
{
	return "Idle";
}

// Stays where it is.
// 0x004C2A30
bool aiStateIdle::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	position.Set(Brain->GetPosition());
	direction = -Brain->GetBackward();
	speed = 0.0f;
	return true;
}
