// The code is at 0x004C4090 to 0x004C411F. The names are ours.
#ifndef MCAI_CARDAMAGE_H
#define MCAI_CARDAMAGE_H

#include "mcgame/cardamage.h"

class aiOpponent;

// The damage of a car that the computer drives.
class aiCarDamage : public mcCarDamage {
public:
	aiCarDamage(aiOpponent *opponent);                   // 0x004C4090

	~aiCarDamage();

	virtual void Virtual28(phImpact *impact, phInst *inst);

	aiOpponent *Opponent;                                // +0xC8
};

#endif
