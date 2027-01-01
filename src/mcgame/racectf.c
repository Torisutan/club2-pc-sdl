// The file name is in the exe, the other names are ours.
#include <new>
#include "mcgame/racectf.h"

#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/string.h"
#include "data/unicode.h"
#include "gfx/rstate.h"
#include "mcai/manager.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/racer.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/splash.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "text/stringdata.h"
#include "text/stringtable.h"


const char *const mcRaceCTF::MessageNames[2][NumMessages] = {
	{ "flag_you_pickup", "flag_you_return", "flag_you_drop", "flag_you_swap" },
	{ "flag_other_pickup", "flag_other_return", "flag_other_drop", "flag_other_swap" }
};
const int mcRaceCTF::MessageSplashes[2][NumMessages] = {
	{ hudSplashMgr::FLAG_PICKUP, hudSplashMgr::FLAG_DELIVERED, hudSplashMgr::FLAG_LOST, hudSplashMgr::FLAG_PICKUP },
	{ hudSplashMgr::FLAG_LOST, hudSplashMgr::FLAG_LOST, hudSplashMgr::FLAG_LOST, hudSplashMgr::FLAG_LOST }
};

// 0x0048FA20
mcRaceCTF::mcRaceCTF() : mcRaceBase(mcRaceConfig::TYPE_CTF)
{
	NumRoutes = 0;
	Routes = 0;
	MinRouteDist2 = 500.0f * 500.0f;
	for (int i = 0; i < 2; i++) {
		for (int j = 0; j < NumMessages; j++) {
			if (MessageNames[i][j])
				Messages[i][j] = STRINGTABLE.Get(MessageNames[i][j]);
			else
				Messages[i][j] = 0;
		}
	}
	CurrentRoute = 0;
}

// 0x0048FAA0
int mcRaceCTF::UnknownAC()
{
	return CarrierTeam;
}

// 0x0048FAB0
int mcRaceCTF::GetNumDrops()
{
	return NumDrops;
}

// 0x0048FAC0
void mcRaceCTF::Unknown14()
{
	UpdatePlaces();
	mcRaceBase::Unknown14();
	NearestOpponent = -1;
	SecondOpponent = -1;
	NearestDist = 9999.0f;
	SecondDist = 9999.0f;
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		mcRacer *racer = OPPONENTMGR->GetOpponent(i);
		if (!racer)
			continue;
		Vector3 delta;
		delta.Subtract(racer->GetMatrix().d, FlagPosition);
		float dist = delta.Mag();
		if (dist < NearestDist) {
			SecondDist = NearestDist;
			SecondOpponent = NearestOpponent;
			NearestDist = dist;
			NearestOpponent = i;
		} else if (dist < SecondDist) {
			SecondDist = dist;
			SecondOpponent = i;
		}
	}
}

// Merged by LINK with the one of mcRaceDetonate.
// 0x0048D620
bool mcRaceCTF::Load(datBaseTokenizer &tokenizer, mcRaceBase *parent)
{
	if (!mcRaceBase::Load(tokenizer, parent))
		return false;
	return true;
}

// 0x0048FBC0
void mcRaceCTF::Reset()
{
	RaceStartTime = CurrentRace.TimeLimit * 60.0f;
	if (RaceStartTime > 0.0f)
		Timed = true;
	else
		Timed = false;
	mcRaceBase::Reset();
	HoldTime = 0.0f;
	FlagRadius = 6.0f;
	Height = 300.0f;
	GoalRadius = 6.0f;
	ResetTime = 0.0f;
	LastCarDelay = 0.0f;
	LastCar = 0;
	LastCarrier = 0;
	RouteRacer = 0;
	RouteIndex = 0;
	Carrier = 0;
	CarrierTeam = 0;
	WaitForNet = false;
	WaitForPickup = false;
	NumDrops = CurrentRace.NumDrops;
	Finished = false;
	NearestDist = 9999.0f;
	NearestOpponent = -1;
	SecondDist = 9999.0f;
	SecondOpponent = -1;
}

// 0x0048FC90
bool mcRaceCTF::GetArrowTarget(int player, Vector3 &position)
{
	mcCar *car = GetPlayer(player)->GetCar();
	if (car->Pickups && car->Pickups->HasFlag)
		position = GoalPosition;
	else
		position = FlagPosition;
	return true;
}

// 0x0048FD00
void mcRaceCTF::DrawNames(int player)
{
	USES_UNICODE;
	hudHud *hud = PLAYERMGR->GetPlayer(player)->GetHud();
	if (hud && hud->IsVisible()) {
		gfxRenderState::SetFog(false);
		gfxRenderState::SetZWriteEnable(false);
		if (CurrentRace.Players[player].GetIconTransparency() == 0)
			gfxRenderState::SetZCompare(gfxCompareAlways);
		else
			gfxRenderState::SetZCompare(gfxCompareLessEqual);
		for (int i = 0; i < NumOpponents; i++) {
			if (!OpponentInfo[i].Competitor)
				continue;
			mcRacer *racer = OPPONENTMGR->GetOpponent(i);
			mcCar *car = racer->GetCar();
			bool hasFlag = false;
			if (TeamRace && racer == Carrier)
				hasFlag = true;
			int color;
			if (TeamRace)
				color = racer->Team == 1 ? 3 : 4;
			else if (car->Pickups && racer == Carrier)
				color = 0;
			else
				color = 1;
			bool delayed = false;
			int line;
			if (car->Pickups && racer == Carrier) {
				line = 1;
				if (!car->Pickups->IsFlagDelayOver())
					delayed = true;
			} else
				line = 0;
			char name[32];
			formatf(name, sizeof(name), "Opponent #%d", i + 1);
			OPPONENTMGR->GetOpponent(i)->GetCar()->GetModel()->FUN_004c5030(color, line, UNICODE_COPY(name), hasFlag, delayed, line == 1);
		}
		for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
			if (!PLAYERMGR->IsValid(i))
				continue;
			mcRacer *racer = GetPlayer(i);
			mcCar *car = racer->GetCar();
			if (i == PLAYERMGR->GetCurrent() && !car->Pickups->HasFlag)
				continue;
			bool delayed = false;
			int line;
			if (racer == Carrier) {
				line = 1;
				if (!car->Pickups->IsFlagDelayOver())
					delayed = true;
			} else
				line = 0;
			bool hasFlag = false;
			if (TeamRace && racer == Carrier)
				hasFlag = true;
			int color;
			if (TeamRace)
				color = PLAYERMGR->GetPlayer(i)->Team == 1 ? 3 : 4;
			else
				color = racer == Carrier ? 0 : 2;
			const wchar_t *text;
			if (CurrentRace.Unknown159) {
				if (CurrentRace.Unknown15C == i)
					text = 0;
				else
					text = NETMGR->GetPeerName(i);
			} else {
				char name[32];
				formatf(name, sizeof(name), "Player #%d", i + 1);
				text = UNICODE_COPY(name);
			}
			PLAYERMGR->GetPlayer(i)->GetCar()->GetModel()->FUN_004c5030(color, line, text, hasFlag, delayed, line == 1);
		}
	}
	gfxRenderState::SetColor(0);
}

// 0x00490060
void mcRaceCTF::DrawPickUps(int player)
{
	mcRaceBase::DrawPickUps(player);
	if (FlagVisible)
		DrawGoal(FlagPosition, Height, FlagRadius, true, true);
	DrawGoal(GoalPosition, Height, FlagRadius, false, true);
	gfxRenderState::SetColor(0);
}

// 0x004900D0
void mcRaceCTF::SetRoute(int route)
{
	RouteIndex = route;
	CurrentRoute = &Routes[route];
	ResetTime = 360.0f;
	LastCarDelay = 0.0f;
	LastCar = 0;
	HoldTime = 0.0f;
	FlagPosition = CurrentRoute->Flag;
	GoalPosition = CurrentRoute->Goal;
	Carrier = 0;
	CarrierTeam = 0;
	FlagVisible = true;
	for (int i = 0; i < RACERS->Count; i++) {
		if (RACERS->Racers[i])
			RACERS->Racers[i]->GetCar()->Pickups->HasFlag = false;
	}
	WaitForNet = false;
}

// 0x00490190
int mcRaceCTF::ChooseRoute()
{
	do {
		RouteRacer++;
		if (RouteRacer >= RACERS->Count)
			RouteRacer = 0;
	} while (!RACERS->Racers[RouteRacer]);
	const Vector3 &position = RACERS->Racers[RouteRacer]->GetMatrix().d;
	int route = RouteIndex;
	int farthest = 0;
	int count = 0;
	float maxDist2 = 0.0f;
	for (int i = 0; i < NumRoutes; i++) {
		float dist2 = Routes[i].Flag.FlatDist2(position);
		if (dist2 > MinRouteDist2 && i != route)
			count++;
		if (dist2 > maxDist2) {
			maxDist2 = dist2;
			farthest = i;
		}
	}
	if (count) {
		int index = irand() % count;
		for (int i = 0; i < NumRoutes; i++) {
			if (Routes[i].Flag.FlatDist2(position) > MinRouteDist2 && i != route) {
				if (index)
					index--;
				else {
					route = i;
					i = NumRoutes;
				}
			}
		}
		return route;
	}
	return farthest;
}

// 0x00490310
void mcRaceCTF::Finish()
{
	if (NETMGR->IsActive()) {
		if (NETMGR->GetMyIndex() == 0) {
			Finished = true;
			NETMGR->SendRaceState(mcRaceState::STATE_ALL_FINISHED);
		}
	} else {
		Finished = true;
		for (int i = 0; i < RACERS->Count; i++) {
			if (RACERS->Racers[i]) {
				RACERS->Racers[i]->GetCar()->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
				Racers[i]->Finished = true;
			}
		}
		RACESTATE->SetState(mcRaceState::STATE_ALL_FINISHED);
	}
}

// 0x00490390
void mcRaceCTF::PlaceOnGround(Vector3 &position)
{
	phSegment segment;
	phIntersection intersection;
	Vector3 start(position.x, position.y + 1.0f, position.z);
	Vector3 end(position.x, position.y - 30.0f, position.z);
	segment.Set(start, end);
	if (PHLEVEL->TestSegment(&segment, &intersection, 0, phLevel::AllTypes))
		position = intersection.Position;
}

// 0x00490430
int mcRaceCTF::FindWinners(bool stopCars)
{
	int count = 0;
	float best = -1.0f;
	int winners[mcRacerList::MaxRacers];
	for (int i = 0; i < RACERS->Count; i++) {
		float drops = (float)Racers[i]->Drops;
		if (drops > best) {
			best = drops;
			count = 1;
			winners[0] = i;
		} else if (drops == best)
			winners[count++] = i;
		if (stopCars && RACERS->Racers[i])
			RACERS->Racers[i]->GetCar()->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
		Players[i].Won = false;
		Players[i].Arrested = false;
	}
	for (int j = 0; j < count; j++) {
		if (winners[j] < CurrentRace.NumPlayers)
			Players[winners[j]].Won = true;
	}
	return count;
}

// 0x00490500
void mcRaceCTF::ShowResult()
{
	int numWinners = FindWinners(true);
	char identifier[80];
	if (TeamRace) {
		char winner = 0;
		if (Teams[2].Drops < Teams[1].Drops)
			winner = 1;
		else if (Teams[2].Drops > Teams[1].Drops)
			winner = 2;
		for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
			if (!PLAYERMGR->IsValid(i))
				continue;
			hudHud *hud = GetPlayer(i)->GetHud();
			if (!hud)
				continue;
			int message = hudSplashMgr::WIN;
			char team = GetPlayer(i)->Team;
			if (!winner)
				formatf(identifier, sizeof(identifier), "TIE");
			else if (team == winner)
				formatf(identifier, sizeof(identifier), "hud_you_win");
			else {
				message = hudSplashMgr::LOSE;
				formatf(identifier, sizeof(identifier), "hud_you_lose");
			}
			hudSplashMgr *splash = hud->GetSplash();
			splash->SetText(message, STRINGTABLE.Get(identifier)->Text);
			splash->Start(message);
		}
	} else {
		for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
			if (!PLAYERMGR->IsValid(i))
				continue;
			hudHud *hud = GetPlayer(i)->GetHud();
			if (!hud)
				continue;
			hudSplashMgr *splash = hud->GetSplash();
			int message = hudSplashMgr::WIN;
			if (Players[i].Won) {
				if (numWinners > 1)
					formatf(identifier, sizeof(identifier), "TIE");
				else
					formatf(identifier, sizeof(identifier), "hud_you_win");
			} else {
				message = hudSplashMgr::LOSE;
				formatf(identifier, sizeof(identifier), "hud_you_lose");
			}
			splash->SetText(message, STRINGTABLE.Get(identifier)->Text);
			splash->Start(message);
		}
	}
}

// 0x00490700
void mcRaceCTF::Unknown98(bool quiet)
{
	if (!quiet)
		Finished = true;
	FindWinners(!quiet);
	mcRaceBase::Unknown98(quiet);
}

// 0x00490730
void mcRaceCTF::ShowMessage(int racer, int message)
{
	USES_UNICODE;
	int first = 0;
	int count = 1;
	if (CurrentRace.Unknown159)
		first = CurrentRace.Unknown15C;
	else
		count = PLAYERMGR->GetNumPlayers();
	for (int i = first; i < first + count; i++) {
		hudSplashMgr *splash = GetPlayer(i)->GetHud()->GetSplash();
		wchar_t text[40];
		int index;
		if (i == racer) {
			index = MessageSplashes[0][message];
			wcscpy(text, Messages[0][message]->Text);
		} else {
			index = MessageSplashes[1][message];
			const wchar_t *name = 0;
			if (NETMGR->IsActive())
				name = NETMGR->GetPeerName(racer);
			else if (racer >= CurrentRace.NumPlayers) {
				char identifier[64];
				GetOpponentIdentifier(identifier, racer);
				name = STRINGTABLE.Get(identifier)->Text;
			}
			if (name)
				swprintf(text, UNICODE_COPY("%s %s"), name, Messages[1][message]->Text);
			else
				swprintf(text, UNICODE_COPY("Player %d %s"), racer + 1, Messages[1][message]->Text);
		}
		for (int j = hudSplashMgr::FLAG_DELIVERED; j <= hudSplashMgr::FLAG_LOST; j++) {
			if (j != index)
				splash->Stop(j);
		}
		splash->SetText(index, text);
		splash->Start(index);
		if (CurrentRace.Teams && message != MESSAGE_DROP && RACERS->Racers[racer]) {
			if (RACERS->Racers[racer]->Team == 1) {
				splash->SetText(hudSplashMgr::FLAG_TEAM, STRINGTABLE.Get("HUD_for_red_team")->Text);
				splash->Start(hudSplashMgr::FLAG_TEAM);
			} else {
				splash->SetText(hudSplashMgr::FLAG_TEAM_BLUE, STRINGTABLE.Get("HUD_for_blue_team")->Text);
				splash->Start(hudSplashMgr::FLAG_TEAM_BLUE);
			}
		}
	}
}

// 0x00490950
mcRaceCTF::~mcRaceCTF()
{
	delete[] Routes;
	delete[] Markers;
	delete[] Unknown1160;
}

// 0x004909D0
void mcRaceCTF::PostLoad()
{
	bool returned = false;
	NumRoutes = 0;
	for (int i = 0; i < PickUps.GetCount(); i++) {
		mcPickUp *pickup = PickUps.GetPickUp(i);
		if (!pickup)
			continue;
		if (pickup->DisableInAIGame && OPPONENTMGR && OPPONENTMGR->GetNumOpponents())
			continue;
		if (pickup->Kind == mcPickUp::KIND_FLAG) {
			returned = false;
			NumRoutes++;
		} else if (pickup->Kind == mcPickUp::KIND_FLAG_RETURN) {
			if (returned)
				NumRoutes++;
			returned = true;
		}
	}
	if (NumRoutes) {
#line 229
		Routes = NEW Route[NumRoutes];
		Markers = NEW mcCheckpointMarker[NumRoutes];
		Unknown1160 = NEW bool[NumRoutes];
	}

	int route = 0;
	bool hasGoal = false;
	int first = 0;
	int last = 0;
	for (int j = 0; j < PickUps.GetCount(); j++) {
		mcPickUp *pickup = PickUps.GetPickUp(j);
		if (!pickup)
			continue;
		if (pickup->DisableInAIGame && OPPONENTMGR && OPPONENTMGR->GetNumOpponents())
			continue;
		if (pickup->Kind == mcPickUp::KIND_FLAG) {
			if (hasGoal)
				first = route;
			last = route;
			hasGoal = false;
			Routes[route].Flag.Set(pickup->Position);
			Routes[route].Goal.Set(pickup->Position);
			Unknown1160[route] = false;
			Markers[route].SetPosition(pickup->Position);
			Markers[route].Reset();
			Markers[route].SetState(0, mcCheckpointMarker::STATE_HIT);
			route++;
		} else if (pickup->Kind == mcPickUp::KIND_FLAG_RETURN) {
			if (hasGoal) {
				Routes[route].Flag.Set(Routes[last].Flag);
				Routes[route].Goal.Set(pickup->Position);
				route++;
			} else {
				for (int k = first; k < route; k++)
					Routes[k].Goal.Set(pickup->Position);
			}
			hasGoal = true;
		}
	}
	TeamRace = CurrentRace.Teams != 0;
	for (int n = 0; n < RACERS->Count; n++) {
		if (RACERS->Racers[n]) {
			mcCar *car = RACERS->Racers[n]->GetCar();
			if (car->GetDamage() && car->GetSim()->IsBike())
				car->GetDamage()->IsBike = true;
		}
	}
	SetRoute(0);
	mcRaceBase::PostLoad();
}

// 0x00490E30
void mcRaceCTF::ResetFlag()
{
	if (NETMGR->IsActive()) {
		WaitForNet = true;
		NETMGR->SendResetFlag(0, RACESTATE->GetTime());
	} else
		SetRoute(ChooseRoute());
}

// 0x00490E80
bool mcRaceCTF::PickUpFlag(int player, bool refused)
{
	mcRacer *racer = RACERS->Racers[player];
	if (!racer)
		return false;
	if (NETMGR->IsActive()) {
		if (player == CurrentRace.Unknown15C)
			WaitForPickup = false;
		if (NETMGR->GetMyIndex() == 0 && !FlagVisible)
			return false;
	} else
		WaitForPickup = false;
	if (refused)
		return false;
	if (Finished)
		return false;
	racer->GetCar()->Pickups->TakeFlag();
	FlagVisible = false;
	LastCar = 0;
	LastCarrier = 0;
	Carrier = racer;
	ShowMessage(player, MESSAGE_PICKUP);
	return true;
}

// 0x00490F20
void mcRaceCTF::ReturnFlag(int player, float)
{
	mcCar *car = 0;
	if (RACERS->Racers[player]) {
		car = RACERS->Racers[player]->GetCar();
		car->Pickups->ReturnFlag();
	}
	FlagVisible = true;
	WaitForNet = false;
	LastCar = car;
	LastCarDelay = 2.0f;
	LastCarrier = 0;
	Carrier = 0;
	CarrierTeam = 0;
	AddDrops(player, 1);
	if (!CurrentRace.Teams) {
		if (NumDrops && Racers[player]->Drops >= NumDrops) {
			for (int i = 0; i < RACERS->Count; i++)
				Racers[i]->Finished = true;
			Finish();
		}
	} else {
		if (NumDrops && Teams[RACERS->Racers[player]->Team].Drops >= NumDrops) {
			for (int i = 0; i < RACERS->Count; i++)
				Racers[i]->Finished = true;
			Finish();
		}
	}
	ShowMessage(player, MESSAGE_RETURN);
}

// 0x00491030
void mcRaceCTF::DropFlag(int player, const Vector3 &position)
{
	mcRacer *racer = 0;
	mcCar *car = 0;
	if (player >= 0) {
		racer = RACERS->Racers[player];
		if (racer)
			car = racer->GetCar();
	}
	FlagVisible = true;
	if (CurrentRoute && position == CurrentRoute->Flag)
		ResetTime = 360.0f;
	else
		ResetTime = 30.0f;
	LastCarDelay = 2.0f;
	LastCar = car;
	FlagPosition = position;
	Carrier = 0;
	CarrierTeam = 0;
	if (car)
		car->Pickups->DropFlag();
	Carrier = 0;
	CarrierTeam = 0;
	LastCarrier = racer;
	WaitForNet = false;
	if (racer)
		ShowMessage(player, MESSAGE_DROP);
}


// 0x00491120
void mcRaceCTF::KillPlayer(int player)
{
	if (CurrentRace.Unknown159) {
		int end;
		if (player == 0) {
			if (Carrier) {
				WaitForPickup = false;
				WaitForNet = false;
				DropFlag(-1, CurrentRoute->Flag);
			}
			end = PLAYERMGR->GetNumPlayers();
		} else
			end = player + 1;
		for (int i = player; i < end; i++) {
			if (i == CurrentRace.Unknown15C)
				WaitForNet = false;
			else if (RACERS->Racers[i]) {
				mcRacer *racer = RACERS->Racers[i];
				mcCar *car = racer->GetCar();
				if (racer == LastCarrier)
					LastCarrier = 0;
				if (car == LastCar)
					LastCar = 0;
				if (racer == Carrier) {
					Carrier = 0;
					if (NETMGR->GetMyIndex() == 0)
						NETMGR->SendDropFlag(-1, CurrentRoute->Flag, RACESTATE->GetTime());
				}
			}
		}
	}
	mcRaceBase::KillPlayer(player);
}

// 0x00491210
void mcRaceCTF::SwapFlagLocal(int from, int to, float holdTime)
{
	mcRacer *racer = RACERS->Racers[from];
	mcRacer *other = RACERS->Racers[to];
	WaitForNet = false;
	if (racer && other) {
		racer->GetCar()->Pickups->HasFlag = false;
		other->GetCar()->Pickups->TakeFlag();
		if (racer != other && (!TeamRace || racer->Team != other->Team))
			HoldTime = 0.0f;
		else
			HoldTime = holdTime;
		Carrier = other;
		ShowMessage(to, MESSAGE_SWAP);
	}
}

// 0x004912C0
void mcRaceCTF::Start()
{
	mcRaceBase::Start();
	if (!NETMGR->IsActive() || NETMGR->GetMyIndex() == 0)
		ResetFlag();
}

// 0x004912E0
void mcRaceCTF::Unknown18()
{
	mcRaceBase::Unknown18();
	if (Finished)
		return;
	if (NETMGR->IsActive()) {
		int player = CurrentRace.Unknown15C;
		mcCar *car = RACERS->Racers[player]->GetCar();
		if (FlagVisible && NETMGR->GetMyIndex() == 0) {
			ResetTime -= RACESTATE->GetSeconds();
			if (ResetTime < 0.0f)
				ResetFlag();
		}
		if (LastCarDelay > 0.0f)
			LastCarDelay -= RACESTATE->GetSeconds();
		else
			LastCar = 0;
		if (FlagVisible) {
			const Vector3 &position = car->GetSim()->GetMatrix().d;
			if (!WaitForNet && !WaitForPickup && car != LastCar && position.FlatDist(FlagPosition) < FlagRadius
				&& position.y > FlagPosition.y - 0.5f && position.y < FlagPosition.y + Height) {
				WaitForPickup = true;
				NETMGR->SendPickupFlag(CurrentRace.Unknown15C, RACESTATE->GetTime());
			}
		} else {
			if (car->Pickups->LosesFlag) {
				if (!WaitForNet) {
					WaitForNet = true;
					Vector3 position = car->GetSim()->GetMatrix().d;
					PlaceOnGround(position);
					NETMGR->SendDropFlag(CurrentRace.Unknown15C, position, RACESTATE->GetTime());
				}
			} else if (car->Pickups->HasFlag) {
				FlagPosition = car->GetSim()->GetMatrix().d;
				if (!WaitForNet) {
					HoldTime += RACESTATE->GetSeconds();
					int powerup = car->Pickups->GetActivePowerup();
					if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN2) {
						WaitForNet = true;
						NETMGR->SendDropFlag(CurrentRace.Unknown15C, CurrentRoute->Flag, RACESTATE->GetTime());
					} else if (GoalPosition.FlatDist(FlagPosition) < GoalRadius
						&& FlagPosition.y > GoalPosition.y - 0.5f && FlagPosition.y < GoalPosition.y + Height) {
						WaitForNet = true;
						NETMGR->SendReturnFlag(CurrentRace.Unknown15C, HoldTime, RACESTATE->GetTime(), true);
					} else if (powerup != mcCarPickups::PowerupStealthMode && powerup != mcCarPickups::PowerupShield) {
						for (int i = 0; !WaitForNet && i < RACERS->Count; i++) {
							if (RACERS->Racers[i]) {
								mcCar *other = RACERS->Racers[i]->GetCar();
								int otherPowerup = other->Pickups->GetActivePowerup();
								const Vector3 &position = other->GetSim()->GetMatrix().d;
								if (otherPowerup == mcCarPickups::PowerupStealthMode
									&& FlagPosition.Dist2(position) < 2.0f && car->Pickups->IsFlagDelayOver())
									SwapFlag(CurrentRace.Unknown15C, i);
							}
						}
					}
				}
			}
			if (Carrier)
				FlagPosition = Carrier->GetMatrix().d;
		}
	} else if (FlagVisible) {
		ResetTime -= RACESTATE->GetSeconds();
		if (ResetTime < 0.0f)
			ResetFlag();
		else {
			if (LastCarDelay > 0.0f) {
				LastCarDelay -= RACESTATE->GetSeconds();
				if (LastCarDelay <= 0.0f)
					LastCar = 0;
			}
			for (int i = 0; FlagVisible && i < RACERS->Count; i++) {
				if (RACERS->Racers[i]) {
					mcCar *car = RACERS->Racers[i]->GetCar();
					const Vector3 &position = car->GetSim()->GetMatrix().d;
					if (car != LastCar && position.FlatDist(FlagPosition) < FlagRadius
						&& position.y > FlagPosition.y - 0.5f && position.y < FlagPosition.y + Height)
						PickUpFlag(i, false);
				}
			}
		}
	} else {
		HoldTime += RACESTATE->GetSeconds();
		for (int i = 0; !FlagVisible && i < RACERS->Count; i++) {
			mcRacer *racer = RACERS->Racers[i];
			if (!racer)
				continue;
			mcCar *car = racer->GetCar();
			if (car->Pickups->HasFlag) {
				FlagPosition = car->GetSim()->GetMatrix().d;
				Carrier = racer;
				if (TeamRace)
					CarrierTeam = racer->Team;
				int powerup = car->Pickups->GetActivePowerup();
				if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN2)
					DropFlag(i, CurrentRoute->Flag);
				else if (GoalPosition.FlatDist(FlagPosition) < GoalRadius
					&& FlagPosition.y > GoalPosition.y - 0.5f && FlagPosition.y < GoalPosition.y + Height) {
					ReturnFlag(i, HoldTime);
					ResetFlag();
				} else if (powerup != mcCarPickups::PowerupStealthMode && powerup != mcCarPickups::PowerupShield) {
					bool swapped = false;
					for (int j = 0; !swapped && j < RACERS->Count; j++) {
						if (i != j && RACERS->Racers[j]) {
							mcCar *other = RACERS->Racers[j]->GetCar();
							int otherPowerup = other->Pickups->GetActivePowerup();
							const Vector3 &position = other->GetSim()->GetMatrix().d;
							if (otherPowerup == mcCarPickups::PowerupStealthMode
								&& FlagPosition.Dist2(position) < 2.0f && car->Pickups->IsFlagDelayOver()) {
								SwapFlagLocal(i, j, HoldTime);
								swapped = true;
							}
						}
					}
				}
			} else if (car->Pickups->LosesFlag) {
				Vector3 position = car->GetSim()->GetMatrix().d;
				PlaceOnGround(position);
				DropFlag(i, position);
			}
		}
		HoldTime += RACESTATE->GetSeconds();
	}
	if (Timed && Racers[0]->TimeLeft <= 0.0f)
		Finish();
}

// 0x004919E0
void mcRaceCTF::SwapFlag(int from, int to)
{
	if (NETMGR->IsActive()) {
		if (!WaitForNet && from == CurrentRace.Unknown15C) {
			WaitForNet = true;
			NETMGR->SendSwapFlag(from, to, HoldTime, RACESTATE->GetTime());
		}
	} else
		SwapFlagLocal(from, to, HoldTime);
}
