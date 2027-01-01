// The file name is ours. mcRaceLoseCops is in the messages, the other names are ours.
#include "mcgame/racelosecops.h"

#include "core/output.h"
#include "mcai/manager.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/splash.h"


// 0x00495540
mcRaceLoseCops::mcRaceLoseCops() : mcRaceCheckpoint(mcRaceConfig::TYPE_LOSE_COPS)
{
	Timed = true;
}

// 0x00495560
void mcRaceLoseCops::Reset()
{
	mcRaceCheckpoint::Reset();
	SkipCheckpoints = NumCheckpoints > 1;
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++)
		NumCops[i] = 0;
}

// 0x00495590
bool mcRaceLoseCops::HitFinish(int player)
{
	int count = NumCheckpoints;
	if (count > 0 && HitCheckpoint(count - 1, GetPlayer(player)->GetMatrix().d, false, 0))
		return true;
	return false;
}

// 0x004955E0
void mcRaceLoseCops::Unknown18()
{
	mcRaceBase::Unknown18();
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		mcPlayerProgress *progress = &Players[i];
		if (progress->Finished)
			continue;
		int cops = aiCopMgr::CountPursuers(GetPlayer(i));
		if (HitFinish(i)) {
			if (cops) {
				Displayf("mcRaceLoseCops - player %d hit finish whilst being pursued", i);
				progress->Won = false;
				progress->Time = RACESTATE->GetTime();
				PlayerFinished(i);
				progress->Finished = true;
			} else {
				Displayf("mcRaceLoseCops - player %d avoided the cops and made it to the finish", i);
				progress->Won = true;
				progress->Time = RACESTATE->GetTime();
				PlayerFinished(i);
				progress->Finished = true;
			}
		} else if (cops > NumCops[i] && NumCops[i] == 0) {
			hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
			if (!splash->IsActive(hudSplashMgr::LOSE_COPS_2) && !splash->IsActive(hudSplashMgr::LOSE_COPS) && !splash->IsActive(hudSplashMgr::LOST_COPS)) {
				splash->Start(hudSplashMgr::LOSE_COPS_2);
				NumCops[i] = cops;
			}
		} else if (cops < NumCops[i] && cops == 0) {
			hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
			if (!splash->IsActive(hudSplashMgr::LOSE_COPS_2) && !splash->IsActive(hudSplashMgr::LOSE_COPS) && !splash->IsActive(hudSplashMgr::LOST_COPS)) {
				splash->Start(hudSplashMgr::LOST_COPS);
				NumCops[i] = cops;
			}
		}
	}
}

// 0x00495790
void mcRaceLoseCops::DoSkipCheckpoints()
{
	Displayf("mcRaceLoseCops:Update - abort race! lose those cops and meet up at the final checkpoint!");
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		mcPlayerProgress *progress = &Players[i];
		for (int j = 0; j < NumCheckpoints - 1; j++) {
			progress->SetPassed(j);
			mcCheckpoint *checkpoint = &Checkpoints[j];
			checkpoint->Marker.SetState(i, mcCheckpointMarker::STATE_HIT);
		}
		// Retail cuts the number to a byte first, perhaps in an inline method with such a parameter.
		progress->Checkpoint = (unsigned char)(NumCheckpoints - 1);
	}
	SkipCheckpoints = false;
}

// 0x00495850
void mcRaceLoseCops::Unknown14()
{
	mcRaceCheckpoint::Unknown14();
	if (SkipCheckpoints && RACESTATE->State == mcRaceState::STATE_COUNTDOWN)
		DoSkipCheckpoints();
}
