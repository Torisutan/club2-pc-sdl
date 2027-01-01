// The file name and the names are ours.
#include "mcai/state.h"


// 0x004C2AA0
aiState::aiState(aiBrain *brain)
{
	Brain = brain;
	AtEnd = false;
}

// 0x004C2AC0
void aiState::Enter()
{
	AtEnd = false;
}
