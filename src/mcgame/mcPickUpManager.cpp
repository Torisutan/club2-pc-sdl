// The powerups that lie on the streets in a race. The file name is in the exe, the names are ours.
#include "mcgame/mcpickupmanager.h"

#include <string.h>

#include "data/random.h"
#include "gfx/rstate.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mcgame/car.h"
#include "mcgame/carpickups.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcpickuploader.h"
#include "mcgame/netmgr.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "mclevel/level.h"


void operator delete[](void *block);

// 0x00527F50
void mcPickUpManager::Draw(int player)
{
	if (Cells) {
		gfxRenderState::SetTexture(0);
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetZWriteEnable(false);
		gfxCullMode savedCull = gfxRenderState::GetCull();
		gfxRenderState::SetCull(gfxCullNone);

		mcRaceProgress &progress = RACEMGR->Race->Players[player];
		bool lastLap = progress.LapsLeft <= 1 && progress.Checkpoints > 0;
		int range = CurrentRace.NumViews == 1 ? 4 : 2;
		if (LEVEL->FUN_00518000())
			range = 2;

		int cellX = 0;
		int cellZ = 0;
		Vector3 position = LEVEL->Camera->d;
		position.x += 40.0f;
		position.z += 40.0f;
		LEVEL->GetCell(position, cellX, cellZ);
		cellX >>= 1;
		cellZ >>= 1;
		for (int z = cellZ - range; z <= cellZ + range; z++) {
			for (int x = cellX - range; x <= cellX + range; x++) {
				int cell = z * CellsX + x;
				if (cell > 0 && cell < NumCells) {
					for (mcPickUp *pickup = Cells[cell]; pickup; pickup = pickup->Next) {
						if (pickup->State == mcPickUp::STATE_THERE && (!lastLap || !pickup->OnlyLastLap))
							pickup->Draw();
					}
				}
			}
		}
		gfxRenderState::SetCull(savedCull);
	}
}

// 0x00528100
void mcPickUpManager::Shutdown()
{
	PickUps.Clear();
}

// 0x00528140
void mcPickUpManager::Reset()
{
	int count = PickUps.GetCount();
	for (int i = 0; i < count; i++)
		PickUps[i].Reset(i);
}

// 0x00528170
void mcPickUpManager::InitCells(bool swap, bool boost)
{
	if (PickUps.GetCount() != 0) {
		NumCells = (LEVEL->NumCells + 3) >> 2;
		CellsX = (LEVEL->CellsX + 1) >> 1;
#line 90 "mcPickUpManager.cpp"
		Cells = NEW mcPickUp *[NumCells];
		memset(Cells, 0, NumCells * sizeof(mcPickUp *));
		for (int i = 0; i < PickUps.GetCount(); i++) {
			int x = 0;
			int z = 0;
			LEVEL->GetCell(PickUps[i].Position, x, z);
			int cell = (z >> 1) * CellsX + (x >> 1);
			if (cell >= 0 && cell < NumCells) {
				PickUps[i].Next = Cells[cell];
				Cells[cell] = &PickUps[i];
			}
			if (!boost)
				PickUps[i].AllowPowerUp(mcPowerUpMgr::NITRO, false);
			if (!swap)
				PickUps[i].AllowPowerUp(mcPowerUpMgr::SWAP_POSITION, false);
			PickUps[i].AllowPowerUp(mcPowerUpMgr::DECOY, false);
			PickUps[i].AllowPowerUp(mcPowerUpMgr::GUNS, false);
			PickUps[i].AllowPowerUp(mcPowerUpMgr::MISSILE, false);
		}
	}
}

// 0x005282B0
mcPickUp *mcPickUpManager::GetPickUp(int index)
{
	return &PickUps[index];
}

// 0x005282C0
bool mcPickUpManager::UpdateAll()
{
	int count = PickUps.GetCount();
	for (int i = 0; i < count; i++)
		PickUps[i].Update();
	return true;
}

// 0x005282F0
void mcPickUpManager::PickUp(mcRacer *racer, int index, bool putBack, int seed)
{
	if (putBack) {
		PickUps[index].PutBack();
	} else {
		PickUps[index].Take();
		racer->GetCar()->Pickups->TakePowerup(PickUps[index].PowerUp, false, &PickUps[index].Position);
		PickUps[index].ChoosePowerUp(seed);
	}
}

// 0x00528360
mcPickUpManager::mcPickUpManager()
{
	Cells = 0;
}

// 0x00528380
mcPickUpManager::~mcPickUpManager()
{
	Shutdown();
	delete[] Cells;
}

// 0x005283D0
bool mcPickUpManager::Load(datBaseTokenizer &tokenizer, bool swap, bool boost)
{
	mcPickUpLoader loader;
	loader.Load(tokenizer, PickUps);
	InitCells(swap, boost);
	return true;
}

// 0x00528400
void mcPickUpManager::Virtual1C(int numCheckpoints, mcCheckpoint *checkpoints, bool boost)
{
	mcPickUpLoader loader;
	loader.PlaceAtCheckpoints(numCheckpoints, checkpoints, PickUps);
	InitCells(false, boost);
}

// 0x00528430
bool mcPickUpManager::Test(int player, mcRacer *racer, mcPickUp *pickup)
{
	if (pickup->State == mcPickUp::STATE_THERE && pickup->Test(racer)) {
		int index = pickup - &PickUps[0];
		if (NETMGR->IsActive()) {
			pickup->Take();
			NETMGR->SendPickup(player, index, Random.irand());
		} else {
			PickUp(racer, index, false, Random.irand());
		}
		return true;
	}
	return false;
}


// 0x00528510
void mcPickUpManager::TestOpponent(int opponent)
{
	if (Cells) {
		mcRacer *racer = OPPONENTMGR->GetOpponent(opponent);
		mcCar *car = racer->GetCar();
		int powerUp = car->Pickups->Powerup;
		bool hasPowerUp = powerUp != mcCarPickups::NoPowerup;
		bool nitroFull = false;
		if (car->GetSim()->Nitro && car->GetSim()->Nitro->Charges >= car->GetSim()->Nitro->MaxCharges) {
			nitroFull = true;
			if (hasPowerUp)
				return;
		}
		mcRaceProgress &progress = RACEMGR->Race->Opponents[opponent];
		bool lastLap = progress.LapsLeft <= 1 && progress.Checkpoints > 0;
		int cellX = 0;
		int cellZ = 0;
		Vector3 position = car->Matrix.d;
		position.x += 40.0f;
		position.z += 40.0f;
		LEVEL->GetCell(position, cellX, cellZ);
		cellX >>= 1;
		cellZ >>= 1;
		for (int z = cellZ - 1; z <= cellZ; z++) {
			for (int x = cellX - 1; x <= cellX; x++) {
				int cell = z * CellsX + x;
				if (cell >= 0 && cell < NumCells) {
					for (mcPickUp *pickup = Cells[cell]; pickup; pickup = pickup->Next) {
						int powerUp = pickup->PowerUp;
						if (hasPowerUp && powerUp != mcPowerUpMgr::NITRO)
							continue;
						if (lastLap && pickup->OnlyLastLap)
							continue;
						if (nitroFull && powerUp == mcPowerUpMgr::NITRO)
							continue;
						if (Test(-1, racer, pickup))
							return;
					}
				}
			}
		}
	}
}


// 0x005286E0
void mcPickUpManager::TestPlayer(int player)
{
	if (Cells && PLAYERMGR->IsValid(player)) {
		mcRacer *racer = GetPlayer(player);
		mcCar *car = racer->GetCar();
		int powerUp = car->Pickups->Powerup;
		bool hasPowerUp = powerUp != mcCarPickups::NoPowerup;
		bool nitroFull = false;
		if (car->GetSim()->Nitro && car->GetSim()->Nitro->Charges >= car->GetSim()->Nitro->MaxCharges) {
			nitroFull = true;
			if (hasPowerUp)
				return;
		}
		mcRaceProgress &progress = RACEMGR->Race->Players[player];
		bool lastLap = progress.LapsLeft <= 1 && progress.Checkpoints > 0;
		int cellX = 0;
		int cellZ = 0;
		Vector3 position = car->Matrix.d;
		position.x += 40.0f;
		position.z += 40.0f;
		LEVEL->GetCell(position, cellX, cellZ);
		cellX >>= 1;
		cellZ >>= 1;
		for (int z = cellZ - 1; z <= cellZ; z++) {
			for (int x = cellX - 1; x <= cellX; x++) {
				int cell = z * CellsX + x;
				if (cell >= 0 && cell < NumCells) {
					for (mcPickUp *pickup = Cells[cell]; pickup; pickup = pickup->Next) {
						int powerUp = pickup->PowerUp;
						if (hasPowerUp && powerUp != mcPowerUpMgr::NITRO)
							continue;
						if (lastLap && pickup->OnlyLastLap)
							continue;
						if (nitroFull && powerUp == mcPowerUpMgr::NITRO)
							continue;
						if (Test(player, racer, pickup))
							return;
					}
				}
			}
		}
	}
}

// 0x00528880
void mcPickUpManager::Update()
{
	if (NETMGR->IsActive()) {
		TestPlayer(NETMGR->GetMyIndex());
	} else {
		for (int i = 0; i < CurrentRace.NumPlayers; i++)
			TestPlayer(i);
	}
	for (int i = OPPONENTMGR->GetNumOpponents() - 1; i >= 0; i--)
		TestOpponent(i);
	UpdateAll();
}
