#include "mcgame/pickupmgr.h"

#include "core/new.h"
#include "data/parser.h"
#include "mcgame/powerup.h"

#include <string.h>


mcPowerUpMgr *POWERUPMGR;

// #line gives an allocation its original line number, which the exe holds.

// 0x00491A60
mcPowerUpMgr::mcPowerUpMgr()
{
#line 23
	PowerUps = NEW mcPowerUp *[NumPowerUps];
	memset(PowerUps, 0, NumPowerUps * sizeof(mcPowerUp *));

	PowerUps[NITRO] = NEW mcPowerUpNitro;
	PowerUps[ICE] = NEW mcPowerUpIce;
	PowerUps[REVERSE_STEER] = NEW mcPowerUpReverseSteer;
	PowerUps[SWAP_POSITION] = NEW mcPowerUpSwapPosition;
	PowerUps[STEALTH] = NEW mcPowerUpStealth;
	PowerUps[DISRUPTOR] = NEW mcPowerUpDisruptor;
	PowerUps[SHIELD] = NEW mcPowerUpShield;
	PowerUps[QUAD_DAMAGE] = NEW mcPowerUpQuadDamage;
	PowerUps[BOUNCY] = NEW mcPowerUpBouncy;
	PowerUps[GO] = NEW mcPowerUpGo;
	PowerUps[STOP] = NEW mcPowerUpStop;
	PowerUps[PULSE] = NEW mcPowerUpPulse;
	PowerUps[DECOY] = NEW mcPowerUpDecoy;
	PowerUps[GUNS] = NEW mcPowerUpGuns;
	PowerUps[MISSILE] = NEW mcPowerUpMissile;
}

// 0x00491D00
mcPowerUpMgr::~mcPowerUpMgr()
{
	for (int i = 0; i < NumPowerUps; i++) {
		if (PowerUps[i])
			delete PowerUps[i];
	}
	delete[] PowerUps;
}

// 0x00491D40
void mcPowerUpMgr::Create()
{
#line 55
	POWERUPMGR = NEW mcPowerUpMgr;
}

// 0x00491D70
void mcPowerUpMgr::Destroy()
{
	if (POWERUPMGR)
		delete POWERUPMGR;
	POWERUPMGR = 0;
}

// LINK merged this with vehChassis::Init.
// 0x00569AB0
void mcPowerUpMgr::Load(const char *name)
{
	SetName(name);
	Unknown08 |= 1;
	parFileIO::Load();
}

// 0x00491D90
void mcPowerUpMgr::FileIO(datParser &parser)
{
	for (int i = 0; i < NumPowerUps; i++) {
		if (PowerUps[i])
			PowerUps[i]->FileIO(*parser.AddParser(PowerUpNames[i]));
	}
}

// 0x00491CF0
const char *mcPowerUpMgr::GetDirName()
{
	return "tune/powerup";
}

// 0x00491CE0
const char *mcPowerUpMgr::GetClassName()
{
	return "mcPowerUpMgr";
}
