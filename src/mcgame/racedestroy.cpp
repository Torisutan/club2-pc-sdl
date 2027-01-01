// The file name and the names are ours.
#include "mcgame/racedestroy.h"

#include "mcai/brain.h"
#include "mcai/manager.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/carsim.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"


// 0x004951D0
mcRaceDestroy::mcRaceDestroy() : mcRaceCheckpoint(mcRaceConfig::TYPE_DESTROY)
{
}

// 0x004951F0
int mcRaceDestroy::GetNumDestroyed()
{
	int count = 0;
	for (int i = 0; i < NumOpponents; i++) {
		if (Destroyed[i])
			count++;
	}
	return count;
}

// 0x00495220
void mcRaceDestroy::Unknown14()
{
	mcRaceCheckpoint::Unknown14();
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		bool allDestroyed = true;
		bool lost = false;
		for (int j = 0; j < NumOpponents; j++) {
			aiOpponent *opponent = OPPONENTMGR->GetOpponent(j);
			mcCar *car = opponent->GetCar();
			if (!Destroyed[j]) {
				mcCarDamage *damage = car->GetDamage();
				if (damage->GetDamage() - LastDamage[j] > 0.0f)
					damage->AddDamage(damage->GetMaxDamage());
				if (car->GetDamage()->GetDamage() / car->GetDamage()->GetMaxDamage() > 0.99f) {
					Destroyed[j] = true;
					car->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
				}
				LastDamage[j] = damage->GetDamage();
			}
			if (opponent->Brain->HasEscaped())
				lost = true;
			if (Destroyed[j])
				car->GetModel()->Unknown965C = false;
			else {
				car->GetModel()->Unknown965C = true;
				allDestroyed = false;
			}
		}
		if (!Players[i].Finished) {
			if (allDestroyed) {
				Players[i].Won = true;
				Players[i].Time = RACESTATE->GetTime();
				FinishedPlayers |= 1 << i;
				PlayerFinished(i);
				Players[i].Finished = true;
			} else if (lost) {
				Players[i].Won = false;
				FinishedPlayers |= 1 << i;
				PlayerFinished(i);
				Players[i].Finished = true;
			}
		}
	}
}

// 0x00495410
void mcRaceDestroy::Reset()
{
	mcRaceCheckpoint::Reset();
	for (int i = 0; i < NumOpponents; i++) {
		LastDamage[i] = 0.0f;
		Destroyed[i] = false;
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		mcCar *car = opponent->GetCar();
		car->Unknown7E = true;
		car->GetDamage()->ImpactThreshold = 0.0f;
		opponent->Brain->Hookman = -1;
	}
}

// 0x00495470
bool mcRaceDestroy::GetArrowTarget(int player, Vector3 &position)
{
	mcCar *car = PLAYERMGR->GetPlayer(player)->GetCar();
	int nearest = -1;
	float nearestDist2 = FLT_MAX;
	for (int i = 0; i < NumOpponents; i++) {
		if (!Destroyed[i]) {
			mcCar *other = OPPONENTMGR->GetOpponent(i)->GetCar();
			float dist2 = (other->GetPosition() - car->GetPosition()).Mag2();
			if (dist2 < nearestDist2) {
				nearestDist2 = dist2;
				nearest = i;
				position.Set(other->GetPosition());
			}
		}
	}
	return nearest >= 0;
}
