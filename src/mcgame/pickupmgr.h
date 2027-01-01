// The file name is pickupmgr.c. The class name is in the exe (GetClassName, 0x00491CE0). The other names are ours.
#ifndef MCGAME_PICKUPMGR_H
#define MCGAME_PICKUPMGR_H

#include "data/fileio.h"

class mcPowerUp;

// All kinds of power-ups, with their tuning values.
class mcPowerUpMgr : public parFileIO {
public:
	// The names of the kinds in the files are in PowerUpNames. PULSE is called Teleport there.
	enum {
		NITRO, ICE, REVERSE_STEER, SWAP_POSITION, STEALTH, DISRUPTOR, SHIELD, QUAD_DAMAGE, BOUNCY, GO, STOP, PULSE, DECOY, GUNS, MISSILE,
		NumPowerUps
	};

	mcPowerUpMgr();
	virtual ~mcPowerUpMgr();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName();

	static void Create();
	static void Destroy();

	void Load(const char *name);

	mcPowerUp **PowerUps;                                // +0x0C
};

extern mcPowerUpMgr *POWERUPMGR;

#endif
