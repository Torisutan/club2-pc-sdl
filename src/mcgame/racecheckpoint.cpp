// The file name, HitPlayerCheckpointLocal, PlayerQuitGame and OpponentFinished are in the exe, the other names are ours.
#include "mcgame/racecheckpoint.h"

#include "core/new.h"
#include "core/output.h"
#include "data/unicode.h"
#include "mcai/manager.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/car.h"
#include "mcgame/carsim.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/hudClock.h"
#include "mchud/hudTimer.h"
#include "mchud/splash.h"
#include "snd_control/control.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"
#include "mcai/brain.h"
#include "mcai/pathgraph.h"


// 0x0048B500
mcRaceCheckpoint::~mcRaceCheckpoint()
{
	delete Sound;
}

// 0x0048B530
int mcRaceCheckpoint::GetFinishedPlayers()
{
	return FinishedPlayers;
}

// 0x0048B540
int mcRaceCheckpoint::GetNumFinishedPlayers()
{
	return NumFinishedPlayers;
}

// 0x0048B550
void mcRaceCheckpoint::Reset()
{
	NumFinishedPlayers = 0;
	NumFinishedOpponents = 0;
	FinishedPlayers = 0;
	mcRaceBase::Reset();
	for (int i = 0; i < NumCheckpoints; i++)
		Checkpoints[i].Marker.Reset();
}

// 0x0048B5A0
bool mcRaceCheckpoint::IsTimeLocal()
{
	if (Type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL || Type == mcRaceConfig::TYPE_ORDERED_TIME_LOCAL)
		return true;
	return false;
}

// 0x0048B5C0
bool mcRaceCheckpoint::IsTimeGlobal()
{
	if (Type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL || Type == mcRaceConfig::TYPE_ORDERED_TIME_GLOBAL || Type == mcRaceConfig::TYPE_DESTROY)
		return true;
	return false;
}

// 0x0048B5E0
bool mcRaceCheckpoint::HasWon(int player)
{
	mcPlayerProgress *progress = &Players[player];
	if (Type == mcRaceConfig::TYPE_LOSE_COPS) {
		Displayf("Its a lose the cops race...");
		return progress->Won;
	}
	if (progress->Won) {
		Displayf("Player m_wonrace was already true!");
		return true;
	}
	if (progress->Arrested) {
		Displayf("Player was Arrested");
		return false;
	}
	if ((IsTimeLocal() || IsTimeGlobal()) && progress->TimeLeft == 0.0f) {
		Displayf("Ran Outta Time?");
		return false;
	}
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (i == player)
			continue;
		mcPlayerProgress *other = &Players[i];
		if (other) {                                     // always true, but the exe has the test
			if (other->Won)
				return false;
			if (other->Finished && other->Time < progress->Time)
				Displayf("player %d has a time of %0.2f compared to your %0.2f", i, other->Time, progress->Time);
		}
	}
	if (CurrentRace.Unknown159) {
		Displayf("Networked, returning true");
		return true;
	}
	if (NumFinishedOpponents) {
		Displayf("someone else finished");
		return false;
	}
	return true;
}

// 0x0048B760
void mcRaceCheckpoint::PlayerLapDone(int player, float time)
{
	mcPlayerProgress *progress = &Players[player];
	if (progress->LapsLeft <= 0)
		return;
	progress->LapsLeft--;
	progress->LapTime = time;
	Displayf("mcRaceCheckpoint:HitPlayerCheckpointLocal - player %d, laps left %d", player, progress->LapsLeft);
	if (progress->LapsLeft == 0) {
		progress->Time = time;
		progress->Won = HasWon(player);
		PlayerFinished(player);
		progress->Finished = true;
		int state;
		if (NETMGR->IsActive() && FinishedPlayers == NETMGR->GetValidMask())
			state = mcRaceState::STATE_ALL_FINISHED;
		else if (!NETMGR->IsActive() && NumFinishedPlayers == CurrentRace.NumPlayers)
			state = mcRaceState::STATE_ALL_FINISHED;
		else
			state = mcRaceState::STATE_FIRST_FINISHED;
		if (NETMGR->IsActive()) {
			if (NETMGR->GetMyIndex() == 0)
				NETMGR->SendRaceState(state);
		} else if (RACESTATE->State != mcRaceState::STATE_ALL_FINISHED)
			RACESTATE->SetState(state);
	} else {
		progress->ClearCheckpoints();
		if (!CurrentRace.Unknown159 || CurrentRace.Unknown15C == player) {
			Sound->SetSound("HUD:lap_complete");
			Sound->Play();
		}
		carNitro *nitro = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim()->Nitro;
		if (nitro)
			nitro->Refill();
	}
}

// 0x0048B890
void mcRaceCheckpoint::OpponentLapDone(int opponent, float time)
{
	mcOpponentProgress *progress = &Opponents[opponent];
	progress->LapsLeft--;
	progress->LapTime = time;
	if (progress->LapsLeft == 0) {
		progress->Time = time;
		progress->Finished = true;
		NumFinishedOpponents++;
		OpponentFinished(opponent);
	} else
		progress->ClearCheckpoints();
	carNitro *nitro = OPPONENTMGR->GetOpponent(opponent)->GetCar()->GetSim()->Nitro;
	if (nitro)
		nitro->Refill();
	Triggers.OpponentLapDone(opponent, progress->LapsLeft);
}

// 0x0048B920
int mcRaceCheckpoint::GetNumMissed(int checkpoint, int opponent)
{
	mcOpponentProgress *progress = &Opponents[opponent];
	int passed = progress->Checkpoints;
	if (passed < checkpoint + 1)
		return checkpoint - passed + 1;
	if (progress->LapsLeft > 0) {
		if (IsOrderedRace(Type))
			return NumCheckpoints - passed + checkpoint + 1;
		return NumCheckpoints - passed + 1;
	}
	return -1;
}

// 0x0048B980
bool mcRaceCheckpoint::MayPassLast(int opponent)
{
	return NumCheckpoints - Opponents[opponent].Checkpoints <= OPPONENTMGR->GetOpponent(opponent)->Teleports + 1;
}

// 0x0048B9C0
bool mcRaceCheckpoint::GetArrowTarget(int player, Vector3 &position)
{
	if (NumCheckpoints <= 0) {
		position.Set(ORIGIN);
		return false;
	}
	mcPlayerProgress *progress = &Players[player];
	mcCheckpoint *checkpoint;
	if (!progress->Finished && progress->Checkpoint >= 0)
		checkpoint = &Checkpoints[progress->Checkpoint % NumCheckpoints];
	else
		checkpoint = &Checkpoints[NumCheckpoints - 1];
	position.Set(checkpoint->Position);
	return true;
}

// 0x0048BA60
void mcRaceCheckpoint::SetNextCheckpoint(mcRaceProgress *progress, const Vector3 &position)
{
	int checkpoint = progress->Checkpoint;
	if (progress->Checkpoints < NumCheckpoints) {
		progress->Checkpoint = progress->Checkpoints;
		progress->CheckpointDist2 = Checkpoints[progress->Checkpoint].Position.FlatDist2(position);
	} else {
		progress->Checkpoint = -1;
		progress->CheckpointDist2 = 0.0f;
	}
	UpdateDistance(checkpoint, progress);
}

// 0x0048BAE0
void mcRaceCheckpoint::SetCheckpoint(int checkpoint, mcRaceProgress *progress, const Vector3 &position)
{
	int old = progress->Checkpoint;
	progress->Checkpoint = checkpoint;
	if (progress->Checkpoint >= 0)
		progress->CheckpointDist2 = Checkpoints[progress->Checkpoint].Position.FlatDist2(position);
	else
		progress->CheckpointDist2 = 0.0f;
	UpdateDistance(old, progress);
}

// 0x0048BB50
void mcRaceCheckpoint::ShowTime(int player, float seconds, bool add)
{
	if (CurrentRace.Players[player].View != -1 && !Players[player].Finished) {
		hudSplashMgr *splash = GetPlayer(player)->GetHud()->GetSplash();
		int count = (int)seconds;
		if (count > 0) {
			char text[20];
			if (add)
				formatf(text, sizeof(text), "+%i", count);
			else
				formatf(text, sizeof(text), "%i", count);
			splash->SetText(hudSplashMgr::TIME_CHANGED, text);
			splash->Start(hudSplashMgr::TIME_CHANGED);
		}
	}
}

// 0x0048BBE0
void mcRaceCheckpoint::PlayerFinished(int player)
{
	USES_UNICODE;
	FinishedPlayers |= 1 << player;
	if (PLAYERMGR->IsValid(player))
		GetPlayer(player)->GetCar()->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
	if (Players[player].Finished) {
		Displayf("Player %d Is already finished", player);
		return;
	}
	NumFinishedPlayers++;
	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY)
		return;

	if (!HasWon(player) && Players[player].TimeLeft == 0.0f) {
		int state;
		if (NETMGR->IsActive() && FinishedPlayers == NETMGR->GetValidMask())
			state = mcRaceState::STATE_ALL_FINISHED;
		else if (!NETMGR->IsActive() && NumFinishedPlayers == CurrentRace.NumPlayers)
			state = mcRaceState::STATE_ALL_FINISHED;
		else
			state = mcRaceState::STATE_FIRST_FINISHED;
		if (NETMGR->IsActive()) {
			if (IsTimeGlobal() || IsTimeLocal()) {
				if (player == CurrentRace.Unknown15C) {
					Displayf("Requesting state because I am the one who finished");
					NETMGR->SendRaceState(state);
				}
			} else if (NETMGR->GetMyIndex() == 0) {
				Displayf("requesting the state cuz I'm the freakin host");
				NETMGR->SendRaceState(state);
			}
		} else if (RACESTATE->State != mcRaceState::STATE_ALL_FINISHED) {
			Displayf("race state not equal to all finished");
			RACESTATE->SetState(state);
		} else
			Displayf("already all finished");
	}

	if (CurrentRace.Unknown159) {
		bool resumed = false;
		if (GAMESTATE->PausedLocally) {
			PAUSEMENU->CloseAllBut(0);
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			resumed = true;
		}
		hudHud *hud = GetPlayer(CurrentRace.Unknown15C)->GetHud();
		hudSplashMgr *splash = hud->GetSplash();
		mcPlayerProgress *me = &Players[CurrentRace.Unknown15C];
		if (player == CurrentRace.Unknown15C) {
			hud->GetClock()->SetVisible(false);
			hud->GetTimer()->SetVisible(false);
			if (HasWon(player)) {
				splash->SetText(hudSplashMgr::WIN, STRINGTABLE.Get("hud_you_win")->GetText());
				splash->Start(hudSplashMgr::WIN);
			} else {
				splash->SetText(hudSplashMgr::LOSE, STRINGTABLE.Get("hud_you_lose")->GetText());
				splash->Start(hudSplashMgr::LOSE);
			}
		} else if (me->Finished && !splash->IsActive(hudSplashMgr::WIN) && !splash->IsActive(hudSplashMgr::LOSE))
			Unknown98(true);
		else if (CurrentRace.Unknown159 && !Players[player].OutOfTime) {
			wchar_t text[64];
			swprintf(text, UNICODE_COPY("%s %s"), Players[player].Name, STRINGTABLE.Get("PL_Finished")->GetText());
			splash->SetText(hudSplashMgr::FINISHED, text);
			splash->Start(hudSplashMgr::FINISHED);
			if (resumed)
				PLAYERMGR->EnableInput(true, true);
		}
	} else {
		hudHud *hud = GetPlayer(player)->GetHud();
		hudSplashMgr *splash = hud->GetSplash();
		hud->GetClock()->SetVisible(false);
		hud->GetTimer()->SetVisible(false);
		int message = hudSplashMgr::LOSE;
		if (HasWon(player)) {
			message = hudSplashMgr::WIN;
			if (CurrentRace.RaceType == mcRaceConfig::TYPE_LOSE_COPS) {
				message = hudSplashMgr::PREPARE;
				splash->SetText(message, STRINGTABLE.Get("hud_lost_cops_and_won")->GetText());
			} else
				splash->SetText(hudSplashMgr::WIN, STRINGTABLE.Get("hud_you_win")->GetText());
			AUDIOMGR->PlayerWon();
		} else {
			if (Players[player].Arrested)
				splash->SetText(hudSplashMgr::LOSE, STRINGTABLE.Get("arrested")->GetText());
			else if (Players[player].Time == 0.0f)           // TimeLeft was probably meant
				splash->SetText(hudSplashMgr::LOSE, STRINGTABLE.Get("hud_time_up")->GetText());
			else if (CurrentRace.RaceType == mcRaceConfig::TYPE_LOSE_COPS) {
				message = hudSplashMgr::PREPARE;
				splash->SetText(message, STRINGTABLE.Get("hud_brought_cops_and_lost")->GetText());
			} else
				splash->SetText(hudSplashMgr::LOSE, STRINGTABLE.Get("hud_you_lose")->GetText());
			AUDIOMGR->OpponentWon();
		}
		splash->Start(message);
		int state;
		if (NumFinishedPlayers == CurrentRace.NumPlayers)
			state = mcRaceState::STATE_ALL_FINISHED;
		else
			state = mcRaceState::STATE_FIRST_FINISHED;
		RACESTATE->SetState(state);
	}
}


// 0x0048C090
void mcRaceCheckpoint::OpponentFinished(int opponent)
{
	USES_UNICODE;
	if (!OPPONENTMGR->GetOpponent(opponent)->Brain->PathGraph->IsAtEnd())
		Errorf("mcRaceCheckpoint:OpponentFinished - before finishing path");
	Displayf("mcRaceCheckpoint:OpponentFinished - %d, time %f, telports %d", opponent, RACESTATE->GetTime(),
		(int)OPPONENTMGR->GetOpponent(opponent)->Brain->Race->Teleports);

	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (CurrentRace.Players[i].View != -1 && RACESTATE->State != mcRaceState::STATE_SAVE_TO_MEM_CARD &&
			RACESTATE->State != mcRaceState::STATE_RESULTS && RACESTATE->State != mcRaceState::STATE_RACE_OVER) {
			hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
			wchar_t text[80];
			char name[80];
			if (opponent > 0) {
				GetOpponentIdentifier(name, CurrentRace.NumPlayers + opponent);
				swprintf(text, UNICODE_COPY("%s %s"), STRINGTABLE.Get(name)->GetText(), STRINGTABLE.Get("PL_Finished")->GetText());
			} else {
				const char *hookman = FUN_004857f0(0);
				if (hookman)
					swprintf(text, UNICODE_COPY("%s %s"), UNICODE_COPY(hookman), STRINGTABLE.Get("PL_Finished")->GetText());
				else {
					GetOpponentIdentifier(name, CurrentRace.NumPlayers + opponent);
					swprintf(text, UNICODE_COPY("%s %s"), STRINGTABLE.Get(name)->GetText(), STRINGTABLE.Get("PL_Finished")->GetText());
				}
			}
			splash->SetText(hudSplashMgr::FINISHED, text);
			splash->Start(hudSplashMgr::FINISHED);
		}
	}

	if (GAMESTATE->State == mcGameStateBase::STATE_REPLAY || RACESTATE->State == mcRaceState::STATE_RACE_OVER)
		return;
	if (CurrentRace.Unknown159) {
		int me = CurrentRace.Unknown15C;
		hudSplashMgr *splash = GetPlayer(me)->GetHud()->GetSplash();
		if (Players[me].Finished && !splash->IsActive(hudSplashMgr::WIN) && !splash->IsActive(hudSplashMgr::LOSE))
			Unknown98(true);
	} else {
		bool active = false;
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
			if (splash->IsActive(hudSplashMgr::WIN) || splash->IsActive(hudSplashMgr::WIN_RACE) || splash->IsActive(hudSplashMgr::LOSE) ||
				splash->IsActive(hudSplashMgr::PREPARE))
				active = true;
		}
		if (NumFinishedPlayers == CurrentRace.NumPlayers && RACESTATE->State == mcRaceState::STATE_RESULTS && !active)
			Unknown98(true);
	}
}

// 0x0048C3A0
void mcRaceCheckpoint::Unknown98(bool quiet)
{
	if (!CurrentRace.Unknown159 || Players[CurrentRace.Unknown15C].Finished)
		mcRaceBase::Unknown98(quiet);
}

// 0x0048C3D0
float mcRaceCheckpoint::GetOrderedDistance(mcRaceProgress *progress)
{
	float distance = 0.0f;
	for (int i = progress->Checkpoint; i < NumCheckpoints - 1; i++)
		distance += Checkpoints[i].Position.FlatDist(Checkpoints[i + 1].Position);
	return distance;
}

// 0x0048C4A0
mcRaceCheckpoint::mcRaceCheckpoint(int type) : mcRaceBase(type)
{
	Timed = IsTimeLocal() || IsTimeGlobal();
	NumFinishedPlayers = 0;
	NumFinishedOpponents = 0;
	FinishedPlayers = 0;
#line 54                                                 // the original line, which the exe holds for NEW
	Sound = NEW sndControl;
	Sound->SetGroup(AUDIOMGR->HudGroup);
}

// 0x0048C540
void mcRaceCheckpoint::Unknown14()
{
	mcRaceBase::Unknown14();
	UpdatePlaces();
	for (int i = 0; i < NumCheckpoints; i++)
		Checkpoints[i].Marker.Update();
	if (RACESTATE->State == mcRaceState::STATE_SAVE_TO_MEM_CARD)
		return;
	if (CurrentRace.Unknown3C0 && RACESTATE->GetTime() > 4.0f) {
		Players[CurrentRace.GetPlayer()].Won = true;
		PlayerLapDone(0, RACESTATE->GetTime());
	}
	if (CurrentRace.Unknown3C1 && RACESTATE->GetTime() > 4.0f) {
		static int cycleCount;
		Displayf("-------------------------------------------");
		Displayf("-------------------------------------------");
		Displayf("cycleCount %d", cycleCount++);
		Displayf("-------------------------------------------");
		Displayf("-------------------------------------------");
		GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
	}
}

// 0x0048C650
void mcRaceCheckpoint::PostLoad()
{
	mcRaceConfig race = CurrentRace;
	if (race.WeaponMode && PickUps.GetCount() == 0) {
		bool boost = BoostUnlocked || CurrentRace.Unknown159;
		PickUps.Virtual1C(NumCheckpoints, Checkpoints, boost);
	}
	mcRaceBase::PostLoad();
}

// 0x0048C6D0
void mcRaceCheckpoint::HitOpponentCheckpoint(int checkpoint, int opponent, bool last)
{
	float time = RACESTATE->GetTime();
	mcOpponentProgress *progress = &Opponents[opponent];
	progress->CheckpointTime = time;
	progress->SetPassed(checkpoint);
	if (last)
		AUDIOMGR->OpponentCheckpoint(opponent);
	if (progress->Checkpoints == NumCheckpoints)
		OpponentLapDone(opponent, time);
}

// 0x0048C750
void mcRaceCheckpoint::HitOpponentCheckpoints(int checkpoint, int opponent)
{
	float time = RACESTATE->GetTime();
	mcOpponentProgress *progress = &Opponents[opponent];
	int first, last;
	if (checkpoint == NumCheckpoints - 1 && !MayPassLast(opponent))
		return;
	if (checkpoint == NumCheckpoints - 1) {
		first = 0;
		last = NumCheckpoints - 1;
	} else {
		first = checkpoint;
		last = checkpoint;
	}
	for (int i = first; i <= last; i++) {
		if (!progress->IsPassed(i)) {
			progress->SetPassed(i);
			AUDIOMGR->OpponentCheckpoint(opponent);
			if (progress->Checkpoints == NumCheckpoints)
				OpponentLapDone(opponent, time);
		}
	}
}

// 0x0048C800
void mcRaceCheckpoint::HitPlayerCheckpointLocal(int checkpoint, int player, float time)
{
	mcPlayerProgress *progress = &Players[player];
	if (!progress->IsPassed(checkpoint)) {
		mcCheckpoint *c = &Checkpoints[checkpoint];
		progress->SetPassed(checkpoint);
		AUDIOMGR->PlayerCheckpoint(player);
		c->Marker.SetState(player, mcCheckpointMarker::STATE_HIT);
		if (progress->Checkpoints == NumCheckpoints)
			PlayerLapDone(player, time);
		else if (!CurrentRace.Unknown159 || CurrentRace.Unknown15C == player) {
			Sound->SetSound("HUD:waypoint");
			Sound->Play();
		}
		if (IsTimeLocal()) {
			ShowTime(player, c->Time, false);
			if (!progress->Finished)
				progress->TimeLeft = c->Time;
			progress->ExtraTime = true;
		} else if (IsTimeGlobal()) {
			ShowTime(player, c->Time, true);
			if (!progress->Finished)
				progress->TimeLeft += c->Time;
			progress->ExtraTime = true;
		}
		if (c->RespawnAllowed) {
			if (PLAYERMGR->IsValid(player)) {
				mcPlayer *racer = GetPlayer(player);
				Vector3 angles;
				angles = racer->GetCar()->GetSim()->GetInst()->Matrix.GetEulers("zxy");
				racer->GetCar()->GetSim()->SetResetPosition(c->Position);
				racer->GetCar()->GetSim()->ResetRotation.Set(0.0f, angles.y, 0.0f);
			} else
				Warningf("mcRaceCheckpoint::HitPlayerCheckpointLocal - player %d not valid", player);
		}
	} else
		Warningf("Checkpoint already hit?");
}

// 0x0048C9C0
void mcRaceCheckpoint::UpdateOpponentsOrdered()
{
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		Vector3 position = opponent->GetCar()->GetPosition();
		mcOpponentProgress *progress = &Opponents[i];
		for (int j = 0; j < NumCheckpoints; j++) {
			if (progress->IsPassed(j))
				continue;
			int missed = GetNumMissed(j, i);
			int teleports = opponent->NewTeleports;
			if (missed < 0 || missed > teleports + 1)
				continue;
			float dist2;
			if (HitCheckpoint(j, position, true, &dist2)) {
				int first = progress->Checkpoints;
				int last;
				if (j < first) {
					last = NumCheckpoints - 1;
					for (int k = first; k <= last; k++)
						HitOpponentCheckpoint(k, i, false);
					first = 0;
					last = j;
				} else
					last = j - 1;
				for (int k = first; k <= last; k++)
					HitOpponentCheckpoint(k, i, false);
				HitOpponentCheckpoint(j, i, true);
				if (teleports > 0)
					opponent->NewTeleports = 0;
			}
		}
		SetNextCheckpoint(progress, position);
	}
}

// 0x0048CB60
void mcRaceCheckpoint::UpdateOpponentsUnordered()
{
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		Vector3 position = OPPONENTMGR->GetOpponent(i)->GetCar()->GetPosition();
		mcOpponentProgress *progress = &Opponents[i];
		int nearest = -1;
		float nearestDist2 = FLT_MAX;
		int last = MayPassLast(i) ? NumCheckpoints - 1 : NumCheckpoints - 2;
		for (int j = 0; j <= last; j++) {
			if (!progress->IsPassed(j)) {
				float dist2;
				if (HitCheckpoint(j, position, true, &dist2))
					HitOpponentCheckpoints(j, i);
				else if (dist2 < nearestDist2) {
					nearestDist2 = dist2;
					nearest = j;
				}
			}
		}
		SetCheckpoint(nearest, progress, position);
	}
}

// 0x0048CC90
void mcRaceCheckpoint::KillPlayer(int player)
{
	if (player == 0) {
		int me = CurrentRace.Unknown15C;
		mcPlayerProgress *progress = &Players[me];
		for (int i = 0; i < NumCheckpoints; i++) {
			if (!progress->IsPassed(i) && progress->IsSent(i)) {
				Displayf("mcRaceCheckpoint::PlayerQuitGame() - marking checkpoint %d hit for player %d", i, me);
				HitPlayerCheckpointLocal(i, me, RACESTATE->GetTime());
			}
		}
	}
	mcRaceBase::KillPlayer(player);
}

// 0x0048CD20
float mcRaceCheckpoint::GetUnorderedDistance(mcRaceProgress *progress)
{
	float distance = 0.0f;
	int left[64];
	Vector3 path[64];
	int count = 0;
	int current = progress->Checkpoint;
	bool atLast = current == NumCheckpoints - 1;
	int last = atLast ? NumCheckpoints - 1 : NumCheckpoints - 2;
	for (int i = 0; i <= last; i++) {
		if (!progress->IsPassed(i) && !progress->IsSent(i))
			left[count++] = i;
	}
	if (count == 0 || count == 1 && atLast)
		return 0.0f;

	// From each checkpoint to the nearest one that is left.
	int numLeft = count;
	path[0].Set(Checkpoints[current].Position);
	for (i = 0; i < count; i++) {
		if (left[i] == current) {
			left[i] = left[numLeft - 1];
			left[count - 1] = -1;
			numLeft--;
		}
	}
	for (i = 0; i < count - 1; i++) {
		float nearestDist2 = FLT_MAX;
		int nearest = -1;
		for (int j = 0; j < numLeft; j++) {
			float dist2 = path[i].FlatDist2(Checkpoints[left[j]].Position);
			if (dist2 < nearestDist2) {
				nearestDist2 = dist2;
				nearest = j;
			}
		}
		path[i + 1].Set(Checkpoints[left[nearest]].Position);
		left[nearest] = left[numLeft - 1];
		left[numLeft - 1] = -1;
		numLeft--;
	}
	for (i = 0; i < count - 1; i++)
		distance += path[i].FlatDist(path[i + 1]);
	if (!atLast)
		distance += path[count - 1].FlatDist(Checkpoints[NumCheckpoints - 1].Position);
	return distance;
}

// 0x0048D0D0
void mcRaceCheckpoint::HitPlayerCheckpoint(int checkpoint, int player, float time)
{
	if (NETMGR->IsActive()) {
		if (player == NETMGR->GetMyIndex()) {
			mcPlayerProgress *progress = &Players[player];
			if (!progress->IsPassed(checkpoint) && !progress->IsSent(checkpoint)) {
				progress->SetSent(checkpoint);
				NETMGR->SendCheckpoint(player, checkpoint, time);
			}
		}
	} else
		HitPlayerCheckpointLocal(checkpoint, player, time);
}

// 0x0048D140
void mcRaceCheckpoint::UpdatePlayersOrdered()
{
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		mcPlayerProgress *progress = &Players[i];
		if (!PLAYERMGR->IsValid(i)) {
			progress->Checkpoint = -1;
			progress->CheckpointDist2 = FLT_MAX;
			progress->Distance = FLT_MAX;
			progress->DistanceAfterCheckpoint = FLT_MAX;
			continue;
		}
		Vector3 position = GetPlayer(i)->GetMatrix().d;
		if (!NETMGR->IsActive() || i == NETMGR->GetMyIndex()) {
			int next = progress->Checkpoint;
			if (next >= 0 && next < 64 && NumCheckpoints > 0 && !progress->IsPassed(next) && !progress->IsSent(next)) {
				float dist2;
				if (HitCheckpoint(next, position, false, &dist2))
					HitPlayerCheckpoint(next, i, RACESTATE->GetTime());
			}
		}
		SetNextCheckpoint(progress, position);
	}
}

// 0x0048D270
void mcRaceCheckpoint::UpdatePlayersUnordered()
{
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		mcPlayerProgress *progress = &Players[i];
		if (!PLAYERMGR->IsValid(i)) {
			progress->Checkpoint = -1;
			progress->CheckpointDist2 = FLT_MAX;
			progress->Distance = FLT_MAX;
			progress->DistanceAfterCheckpoint = FLT_MAX;
			continue;
		}
		Vector3 position = GetPlayer(i)->GetMatrix().d;
		int nearest = -1;
		float nearestDist2 = FLT_MAX;
		int first, last;
		if (progress->Checkpoints == NumCheckpoints - 1 || progress->NumSentCheckpoints == NumCheckpoints - 1) {
			first = NumCheckpoints - 1;
			last = NumCheckpoints - 1;
		} else {
			first = 0;
			last = NumCheckpoints - 2;
		}
		bool local = !CurrentRace.Unknown159 || i == CurrentRace.Unknown15C;
		for (int j = first; j <= last; j++) {
			if (progress->IsPassed(j) || progress->IsSent(j))
				continue;
			float dist2;
			if (HitCheckpoint(j, position, false, &dist2)) {
				if (!local)
					dist2 = 0.0f;
				else {
					HitPlayerCheckpoint(j, i, RACESTATE->GetTime());
					if (Max(progress->Checkpoints == NumCheckpoints - 1, progress->NumSentCheckpoints == NumCheckpoints - 1) && last == NumCheckpoints - 2)
						last++;
					continue;
				}
			}
			if (dist2 < nearestDist2) {
				nearestDist2 = dist2;
				nearest = j;
			}
		}
		SetCheckpoint(nearest, progress, position);
	}
}

// 0x0048D460
void mcRaceCheckpoint::Unknown18()
{
	mcRaceBase::Unknown18();
	if (IsUnorderedRace(GetType())) {
		UpdatePlayersUnordered();
		UpdateOpponentsUnordered();
	} else if (IsOrderedRace(GetType()) || GetType() == mcRaceConfig::TYPE_DESTROY) {
		UpdatePlayersOrdered();
		UpdateOpponentsOrdered();
	}
}

// 0x0048D4B0
void mcRaceCheckpoint::UpdateDistance(int checkpoint, mcRaceProgress *progress)
{
	if (progress->Finished && progress->Checkpoint >= 0) {
		progress->Distance = 0.0f;
		progress->DistanceAfterCheckpoint = 0.0f;
		return;
	}
	if (checkpoint != progress->Checkpoint || progress->Distance < 0.0f) {
		float distance;
		if (IsOrderedRace(Type))
			distance = GetOrderedDistance(progress);
		else if (IsUnorderedRace(Type))
			distance = GetUnorderedDistance(progress);
		else
			distance = 0.0f;
		progress->DistanceAfterCheckpoint = distance;
		progress->DistanceAfterCheckpoint += Max(progress->LapsLeft - 1, 0) * 100000.0f;
	}
	progress->Distance = sqrtf(progress->CheckpointDist2) + progress->DistanceAfterCheckpoint;
}
