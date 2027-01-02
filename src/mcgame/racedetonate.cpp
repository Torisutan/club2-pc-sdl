// The file name, mcRaceDetonate and ResetCarsLocal are in the exe, the other names are ours.
#include <new>
#include "mcgame/racedetonate.h"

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
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "gfx/vgl.h"
#include "mcgame/playercamera.h"


const char *const mcRaceDetonate::MessageNames[2][NumMessages] = {
	{ "detonator_you_pickup", "detonator_you_return", "detonator_you_destroyed" },
	{ "detonator_other_pickup", "detonator_other_return", "detonator_other_destroyed" }
};
const int mcRaceDetonate::MessageSplashes[2][NumMessages] = {
	{ hudSplashMgr::FLAG_PICKUP, hudSplashMgr::FLAG_DELIVERED, hudSplashMgr::FLAG_DELIVERED },
	{ hudSplashMgr::FLAG_LOST, hudSplashMgr::FLAG_LOST, hudSplashMgr::FLAG_LOST }
};

// 0x0048D570
mcRaceDetonate::mcRaceDetonate() : mcRaceBase(mcRaceConfig::TYPE_DETONATE)
{
	NumRoutes = 0;
	Routes = 0;
	MinRouteDist2 = 500.0f * 500.0f;
	RoundDelay = 0.0f;
	for (int i = 0; i < 2; i++) {
		for (int j = 0; j < NumMessages; j++) {
			if (MessageNames[i][j])
				Messages[i][j] = STRINGTABLE.Get(MessageNames[i][j]);
			else
				Messages[i][j] = 0;
		}
	}
}

// 0x0048D5F0
int mcRaceDetonate::UnknownAC()
{
	return CarrierTeam;
}

// 0x0048D600
int mcRaceDetonate::GetNumDrops()
{
	return NumDrops;
}

// 0x0048D610
void mcRaceDetonate::Unknown14()
{
	UpdatePlaces();
	mcRaceBase::Unknown14();
}

// 0x0048D620
bool mcRaceDetonate::Load(datBaseTokenizer &tokenizer, mcRaceBase *parent)
{
	if (!mcRaceBase::Load(tokenizer, parent))
		return false;
	return true;
}

// 0x0048D640
void mcRaceDetonate::SetRoute(int route)
{
	HoldTime = 0.0f;
	RouteIndex = route;
	CurrentRoute = &Routes[route];
	BombPosition = CurrentRoute->Bomb;
	GoalPosition = CurrentRoute->Goal;
	Carrier = 0;
	CarrierTeam = 0;
	BombVisible = true;
	WaitForNet = false;
}

// 0x0048D6C0
bool mcRaceDetonate::GetArrowTarget(int player, Vector3 &position)
{
	mcCar *car = GetPlayer(player)->GetCar();
	if (car->Pickups && car->Pickups->HasFlag)
		position = GoalPosition;
	else
		position = BombPosition;
	return true;
}

// 0x0048D730
void mcRaceDetonate::DrawNames(int player)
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
			mcCar *car = OPPONENTMGR->GetOpponent(i)->GetCar();
			bool hasBomb = false;
			if (TeamRace && car->Pickups && car->Pickups->HasFlag)
				hasBomb = true;
			int color;
			if (TeamRace)
				color = OPPONENTMGR->GetOpponent(i)->Team == 1 ? 3 : 4;
			else if (car->Pickups && car->Pickups->HasFlag)
				color = 0;
			else
				color = 1;
			int line = car->Pickups && car->Pickups->HasFlag ? 2 : 0;
			char name[32];
			formatf(name, sizeof(name), "Opponent #%d", i + 1);
			OPPONENTMGR->GetOpponent(i)->GetCar()->GetModel()->FUN_004c5030(color, line, UNICODE_COPY(name), hasBomb, false, line == 2);
		}
		for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
			if (!PLAYERMGR->IsValid(i))
				continue;
			mcCar *car = GetPlayer(i)->GetCar();
			if (i == PLAYERMGR->GetCurrent() && !car->Pickups->HasFlag)
				continue;
			int line = car->Pickups && car->Pickups->HasFlag ? 2 : 0;
			bool hasBomb = false;
			if (TeamRace && car->Pickups && car->Pickups->HasFlag)
				hasBomb = true;
			int color;
			if (TeamRace)
				color = PLAYERMGR->GetPlayer(i)->Team == 1 ? 3 : 4;
			else if (car->Pickups && car->Pickups->HasFlag)
				color = 0;
			else
				color = 2;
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
			PLAYERMGR->GetPlayer(i)->GetCar()->GetModel()->FUN_004c5030(color, line, text, hasBomb, false, line == 2);
		}
	}
	gfxRenderState::SetColor(0);
}

// Our name.
static inline Vector3 Scaled(const Vector4 &v, float s)
{
	return Vector3(v.x * s, v.y * s, v.z * s);
}

// 0x0048DA60
void mcRaceDetonate::DrawDamage()
{
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	if (!Carrier)
		return;
	if (Carrier->GetCar()->Player == PLAYERMGR->GetCurrent() && !Carrier->GetCar()->IsOpponent)
		return;
	if (Carrier->GetCar()->Pickups->GetActivePowerup() == mcCarPickups::PowerupStealthMode)
		return;
	mcCar *car = Carrier->GetCar();
	float damage = car->GetDamage()->GetDamage();
	float maxDamage = car->GetDamage()->GetMaxDamage();
	Vector3 position;
	position.Set(car->Matrix.d);
	gfxRenderState::SetWorld(M34_IDENTITY);
	const Matrix44 &camera = gfxRenderState::GetCamera();
	Vector3 side(camera.a.x, camera.a.y, camera.a.z);
	Vector3 up = Scaled(camera.b, 0.1f);
	Vector3 bar = Scaled(camera.a, (1.0f - damage / maxDamage) * 2.0f);
	if (damage > maxDamage)
		bar.Scale(0.0f);
	position.y += 3.0f;

	vglBegin(gfxTriangleStrip, 4);
	vglColor4f(1.0f, 0.0f, 0.0f, 1.0f);
	Vector3 corner;
	corner = position - side + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position + side + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position + side - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	vglEnd();

	vglBegin(gfxTriangleStrip, 4);
	vglColor4f(0.0f, 1.0f, 0.0f, 1.0f);
	corner = position - side + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side + bar + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side + bar - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	vglEnd();
}

// 0x0048DF80
void mcRaceDetonate::Reset()
{
	RaceStartTime = CurrentRace.TimeLimit * 60.0f;
	if (RaceStartTime > 0.0f)
		Timed = true;
	else
		Timed = false;
	mcRaceBase::Reset();
	HoldTime = 0.0f;
	BombRadius = 6.0f;
	Height = 300.0f;
	GoalRadius = 6.0f;
	RouteRacer = 0;
	RouteIndex = 0;
	RoundDelay = 0.0f;
	Carrier = 0;
	LastCarrier = 0;
	CarrierTeam = 0;
	WaitForNet = false;
	WaitForPickup = false;
	NumDrops = CurrentRace.NumDrops;
	Finished = false;
	for (int i = 0; i < RACERS->Count; i++) {
		if (RACERS->Racers[i]) {
			mcCarDamage *damage = RACERS->Racers[i]->GetCar()->GetDamage();
			damage->DamageScale = 1.0f;
			damage->Unknown4C = 1.0f;
		}
	}
}

// 0x0048E060
void mcRaceDetonate::PostLoad()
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
		Routes = NEW Route[NumRoutes];
		Markers = NEW mcCheckpointMarker[NumRoutes];
		Unknown114C = NEW bool[NumRoutes];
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
			Routes[route].Bomb.Set(pickup->Position);
			Routes[route].Goal.Set(pickup->Position);
			Unknown114C[route] = false;
			Markers[route].SetPosition(pickup->Position);
			Markers[route].Reset();
			Markers[route].SetState(0, mcCheckpointMarker::STATE_HIT);
			route++;
		} else if (pickup->Kind == mcPickUp::KIND_FLAG_RETURN) {
			if (hasGoal) {
				Routes[route].Bomb.Set(Routes[last].Bomb);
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
	ResetMatrices = NEW Matrix34[RACERS->Count];
	for (int n = 0; n < RACERS->Count; n++) {
		mcRacer *racer = RACERS->Racers[n];
		if (racer) {
			mcCar *car = racer->GetCar();
			if (car->GetDamage() && car->GetSim()->IsBike())
				car->GetDamage()->IsBike = true;
			ResetMatrices[n] = racer->GetMatrix();
		}
	}
	SetRoute(0);
	mcRaceBase::PostLoad();
}

// 0x0048E540
int mcRaceDetonate::ChooseRoute(Vector3 &)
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
		float dist2 = Routes[i].Bomb.FlatDist2(position);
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
			if (Routes[i].Bomb.FlatDist2(position) > MinRouteDist2 && i != route) {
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

// 0x0048E6C0
void mcRaceDetonate::EndRound(int player, bool destroyed)
{
	mcRacer *racer = 0;
	if (player >= 0)
		racer = RACERS->Racers[player];
	if (CurrentRace.Unknown159) {
		mcPlayer *local = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C);
		if (local->Hud->IsChatActive())
			local->Hud->SetChatActive(false);
		if (GAMESTATE->PausedLocally) {
			PLAYERMGR->EnableInput(true, true);
			PAUSEMENU->CloseAllBut(0);
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
		}
	}
	for (int i = 0; i < RACERS->Count; i++) {
		mcRacer *other = RACERS->Racers[i];
		if (!other)
			continue;
		mcCar *car = other->GetCar();
		if (destroyed) {
			if (player == i) {
				car->GetDamage()->Explode();
				car->GetDamage()->Unknown60 = 8.0f;
			} else
				car->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
		} else {
			car->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
			if (TeamRace) {
				if (!racer || other->Team != racer->Team) {
					car->GetDamage()->Explode();
					car->GetDamage()->Unknown60 = 8.0f;
				}
			} else if (i != player) {
				car->GetDamage()->Explode();
				car->GetDamage()->Unknown60 = 8.0f;
			}
		}
	}
}


// 0x0048E800
void mcRaceDetonate::ResetCarsLocal()
{
	for (int i = 0; i < RACERS->Count; i++) {
		mcRacer *racer = RACERS->Racers[i];
		if (!racer)
			continue;
		mcCar *car = racer->GetCar();
		if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN1)
			continue;
		// These survive the reset.
		int charges = car->GetSim()->Nitro->Charges;
		int powerup = car->Pickups->Powerup;
		const Matrix34 &matrix = ResetMatrices[i];
		Vector4 start = racer->StartPosition;
		Vector3 eulers = matrix.GetEulers("zxy");
		Vector4 position;
		position.x = matrix.d.x;
		position.y = matrix.d.y;
		position.z = matrix.d.z;
		position.w = eulers.y;
		racer->SetStartPosition(position);
		racer->Reset();
		car->GetSim()->Nitro->Charges = (short)charges;
		car->Pickups->TakePowerup(powerup, 0, 0);
		racer->SetStartPosition(start);
		Printf("mcRaceDetonate::ResetCarsLocal %d\n", i);
		if (i < PLAYERMGR->GetNumPlayers()) {
			PLAYERMGR->GetPlayer(i)->StartHandOfGod();
			if (PLAYERMGR->GetPlayer(i)->GetCamera())
				PLAYERMGR->GetPlayer(i)->GetCamera()->Reset();
		}
	}
	if (CurrentRace.Unknown159) {
		mcPlayer *local = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C);
		if (local->Hud->IsChatActive())
			local->Hud->SetChatActive(false);
		if (GAMESTATE->PausedLocally) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			PLAYERMGR->EnableInput(true, true);
			PAUSEMENU->CloseAllBut(0);
		}
	}
	WaitForNet = false;
}

// 0x0048E9E0
void mcRaceDetonate::Finish()
{
	if (NETMGR->IsActive()) {
		if (NETMGR->GetMyIndex() == 0) {
			Finished = true;
			NETMGR->SendRaceState(mcRaceState::STATE_ALL_FINISHED);
		}
	} else {
		Finished = true;
		for (int i = 0; i < RACERS->Count; i++) {
			if (RACERS->Racers[i])
				RACERS->Racers[i]->GetCar()->GetSim()->SetMode(vehCarSim::MODE_NEUTRAL);
		}
		RACESTATE->SetState(mcRaceState::STATE_ALL_FINISHED);
	}
}

// 0x0048EA60
void mcRaceDetonate::KillPlayer(int player)
{
	if (CurrentRace.Unknown159) {
		int end;
		if (player)
			end = player + 1;
		else
			end = PLAYERMGR->GetNumPlayers();
		for (int i = player; i < end; i++) {
			if (i == CurrentRace.Unknown15C) {
				WaitForNet = false;
				WaitForPickup = false;
			} else if (RACERS->Racers[i] && RACERS->Racers[i] == Carrier) {
				Carrier = 0;
				if (NETMGR->GetMyIndex() == 0)
					NETMGR->SendReturnFlag(-1, 1.0f, RACESTATE->GetTime(), false);
			}
		}
	}
	mcRaceBase::KillPlayer(player);
}

// 0x0048EB00
int mcRaceDetonate::FindWinners()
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
		if (RACERS->Racers[i])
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

// 0x0048EBD0
void mcRaceDetonate::ShowResult()
{
	int numWinners = FindWinners();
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
			char team = (char)GetPlayer(i)->Team;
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

// 0x0048EDD0
void mcRaceDetonate::Unknown98(bool quiet)
{
	Finished = true;
	FindWinners();
	mcRaceBase::Unknown98(quiet);
}

// 0x0048EDF0
void mcRaceDetonate::ShowMessage(int racer, int message)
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
		wchar_t text[80];
		int index;
		if (i == racer) {
			index = MessageSplashes[0][message];
			WStringCopy(text, Messages[0][message]->Text);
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
				WStringFormat(text, UNICODE_COPY("%s %s"), name, Messages[1][message]->Text);
			else
				WStringFormat(text, UNICODE_COPY("Player %d %s"), racer + 1, Messages[1][message]->Text);
		}
		for (int j = hudSplashMgr::FLAG_DELIVERED; j <= hudSplashMgr::FLAG_LOST; j++) {
			if (j != index)
				splash->Stop(j);
		}
		splash->SetText(index, text);
		splash->Start(index);
		if (CurrentRace.Teams && message != MESSAGE_DESTROYED && RACERS->Racers[racer]) {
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

// 0x0048F020
void mcRaceDetonate::DrawPickUps(int player)
{
	mcRaceBase::DrawPickUps(player);
	if (BombVisible)
		DrawGoal(BombPosition, Height, BombRadius, true, false);
	DrawGoal(GoalPosition, Height, BombRadius, false, false);
	DrawDamage();
	gfxRenderState::SetColor(0);
}

// 0x0048F090
mcRaceDetonate::~mcRaceDetonate()
{
	delete[] Routes;
	delete[] Markers;
	delete[] Unknown114C;
	delete[] ResetMatrices;
}

// 0x0048F110
void mcRaceDetonate::ResetBomb()
{
	if (NETMGR->IsActive()) {
		Printf("Send Reset Flag\n");
		WaitForNet = true;
		WaitForPickup = false;
		NETMGR->SendResetFlag(0, RACESTATE->GetTime());
	} else {
		Vector3 position;
		SetRoute(ChooseRoute(position));
	}
}

// 0x0048F180
void mcRaceDetonate::StartRound()
{
	RoundDelay = 0.0f;
	if (NETMGR->IsActive())
		ResetBomb();
	else {
		ResetBomb();
		ResetCarsLocal();
	}
}

// 0x0048F1B0
bool mcRaceDetonate::PickUpBomb(int player, bool refused)
{
	mcRacer *racer = RACERS->Racers[player];
	if (!racer)
		return false;
	if (NETMGR->IsActive()) {
		if (NETMGR->GetMyIndex() == 0 && !BombVisible)
			return false;
		if (player == CurrentRace.Unknown15C)
			WaitForPickup = false;
	} else
		WaitForPickup = false;
	if (refused)
		return false;
	if (Finished)
		return false;
	racer->GetCar()->Pickups->TakeFlag();
	BombVisible = false;
	Carrier = racer;
	LastCarrier = racer;
	ShowMessage(player, MESSAGE_PICKUP);
	return true;
}

// 0x0048F240
void mcRaceDetonate::ReturnBomb(int player, float, bool delivered)
{
	mcCar *car = 0;
	if (player >= 0 && RACERS->Racers[player])
		car = RACERS->Racers[player]->GetCar();
	if (delivered) {
		if (car) {
			car->Pickups->ReturnFlag();
			mcCarDamage *damage = car->GetDamage();
			damage->DamageScale = 1.0f;
			damage->Unknown4C = 1.0f;
		}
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
	} else if (car) {
		car->Pickups->ReturnFlag();
		mcCarDamage *damage = car->GetDamage();
		damage->DamageScale = 1.0f;
		damage->Unknown4C = 1.0f;
	}
	EndRound(player, !delivered);
	RoundDelay = 3.0f;
	if (player >= 0) {
		if (delivered)
			ShowMessage(player, MESSAGE_RETURN);
		else
			ShowMessage(player, MESSAGE_DESTROYED);
	}
}

// 0x0048F3E0
void mcRaceDetonate::Start()
{
	mcRaceBase::Start();
	if (!NETMGR->IsActive() || NETMGR->GetMyIndex() == 0)
		ResetBomb();
}

// 0x0048F400
void mcRaceDetonate::Unknown18()
{
	mcRaceBase::Unknown18();
	if (Finished)
		return;
	if (NETMGR->IsActive()) {
		if (NETMGR->GetMyIndex() == 0 && RoundDelay > 0.0f) {
			RoundDelay -= RACESTATE->GetSeconds();
			if (RoundDelay < 0.0f)
				StartRound();
		} else {
			int player = CurrentRace.Unknown15C;
			mcCar *car = RACERS->Racers[player]->GetCar();
			if (BombVisible) {
				const Vector3 &position = car->GetSim()->GetMatrix().d;
				if (!WaitForNet && !WaitForPickup && position.FlatDist(BombPosition) < BombRadius
					&& position.y > BombPosition.y - 0.5f && position.y < BombPosition.y + Height) {
					WaitForPickup = true;
					NETMGR->SendPickupFlag(CurrentRace.Unknown15C, RACESTATE->GetTime());
				}
			} else {
				if (car->Pickups->LosesFlag) {
					if (!WaitForNet) {
						WaitForNet = true;
						NETMGR->SendDropFlag(CurrentRace.Unknown15C, car->GetSim()->GetMatrix().d, RACESTATE->GetTime());
					}
				} else if (car->Pickups->HasFlag) {
					BombPosition = car->GetSim()->GetMatrix().d;
					if (!WaitForNet) {
						HoldTime += RACESTATE->GetSeconds();
						if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN2) {
							WaitForNet = true;
							NETMGR->SendReturnFlag(CurrentRace.Unknown15C, HoldTime, RACESTATE->GetTime(), false);
						} else if (GoalPosition.FlatDist(BombPosition) < GoalRadius
							&& BombPosition.y > GoalPosition.y - 0.5f && BombPosition.y < GoalPosition.y + Height) {
							WaitForNet = true;
							NETMGR->SendReturnFlag(CurrentRace.Unknown15C, HoldTime, RACESTATE->GetTime(), true);
						}
					}
				}
				if (Carrier)
					BombPosition = Carrier->GetMatrix().d;
			}
		}
	} else if (RoundDelay == 0.0f) {
		if (BombVisible) {
			for (int i = 0; BombVisible && i < RACERS->Count; i++) {
				if (RACERS->Racers[i]) {
					const Vector3 &position = RACERS->Racers[i]->GetCar()->GetSim()->GetMatrix().d;
					if (position.FlatDist(BombPosition) < BombRadius
						&& position.y > BombPosition.y - 0.5f && position.y < BombPosition.y + Height)
						PickUpBomb(i, false);
				}
			}
		} else {
			HoldTime += RACESTATE->GetSeconds();
			for (int i = 0; !BombVisible && i < RACERS->Count; i++) {
				mcRacer *racer = RACERS->Racers[i];
				if (!racer)
					continue;
				mcCar *car = racer->GetCar();
				if (car->Pickups->HasFlag) {
					BombPosition = car->GetSim()->GetMatrix().d;
					Carrier = racer;
					LastCarrier = racer;
					if (TeamRace)
						CarrierTeam = racer->Team;
					if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN2) {
						ReturnBomb(i, HoldTime, false);
						ResetBomb();
					} else if (GoalPosition.FlatDist(BombPosition) < GoalRadius
						&& BombPosition.y > GoalPosition.y - 0.5f && BombPosition.y < GoalPosition.y + Height) {
						ReturnBomb(i, HoldTime, true);
						ResetBomb();
					}
				}
			}
			HoldTime += RACESTATE->GetSeconds();
		}
	} else {
		RoundDelay -= RACESTATE->GetSeconds();
		if (RoundDelay < 0.0f)
			StartRound();
	}

	for (int i = 0; i < RACERS->Count; i++) {
		mcRacer *racer = RACERS->Racers[i];
		if (!racer)
			continue;
		mcCarDamage *damage = racer->GetCar()->GetDamage();
		if (damage->DamageScale > 0.0f) {
			if (Carrier == racer) {
				damage->DamageScale = 4.8f;
				damage->Unknown4C = 6.8f;
			} else {
				damage->DamageScale = 1.0f;
				damage->Unknown4C = 1.0f;
			}
		}
		vehCarSim *sim = racer->GetCar()->GetSim();
		if (sim->Mode == vehCarSim::MODE_DRIVE && sim->OnGround() == sim->WheelCount) {
			ResetMatrices[i] = racer->GetMatrix();
			const Matrix34 &matrix = ResetMatrices[i];
			Vector3 eulers;
			eulers = matrix.GetEulers("zxy");
			sim->SetResetPosition(matrix.d);
			sim->ResetRotation.Set(0.0f, eulers.y, 0.0f);
		}
	}
	if (Timed && Racers[0]->TimeLeft <= 0.0f)
		Finish();
}
