// The file name is ours, and so are the names of the class and its methods.
#include "mcgame/raceroam.h"

#include "mcgame/mcdata.h"


// 0x00496C20
mcRaceRoam::mcRaceRoam() : mcRaceBase(mcRaceConfig::TYPE_ROAM)
{
}

// 0x00496C40
mcRaceRoam::~mcRaceRoam()
{
}

// 0x00496C50
void mcRaceRoam::Unknown14()
{
	mcRaceBase::Unknown14();
}

// 0x00496C60
void mcRaceRoam::Reset()
{
	mcRaceBase::Reset();
}

// 0x00496C70
void mcRaceRoam::PostLoad()
{
	mcRaceBase::PostLoad();
}
