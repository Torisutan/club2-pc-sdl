// The file name is netmanager.c. mcNetManagerDerived and most names of the handlers are in the messages of the exe; the other names are ours.
#include "mcgame/netmanager.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "mcai/ambienttraffic.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/names.h"
#include "mcfe/networkwaitforplayersscreen.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carpickups.h"
#include "mcgame/const.h"
#include "mcgame/input.h"
#include "mcgame/lobby.h"
#include "mcgame/mcdata.h"
#include "mcgame/netpacket.h"
#include "mcgame/pausemenu.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racecheckpoint.h"
#include "mcgame/racectf.h"
#include "mcgame/racedetonate.h"
#include "mcgame/racemgr.h"
#include "mcgame/racer.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/hudChat.h"
#include "mchud/popup.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/variable.h"


bool AttractMode;                                        // 0x00692EC0

// 0x00406980
mcNetManagerDerived::mcNetManagerDerived(unsigned short port, int maxSendBuffers) : mcNetManager(port, maxSendBuffers)
{
	ReadySent = false;
	WaitingForStart = false;
	LoadedTime = 0.0f;
}

// 0x004069D0
mcNetManagerDerived::~mcNetManagerDerived()
{
}

// 0x004069E0
mcNetManager *mcNetManager::Create()
{
	int port = 9741;
	datArgParser::Get("netport", 0, port);
	if (port < 0 || port > 65535) {
		Errorf("-netport must be between 0 and 65535");
		port = 3658;
	}
	int buffers = 100;
	datArgParser::Get("netbuffers", 0, buffers);
	NetManagerOwner = NEW mcNetManagerDerived((unsigned short)port, buffers);
	NETMGR = NetManagerOwner;
	return NETMGR;
}

// 0x00406A90
void mcNetManagerDerived::Update()
{
	USES_UNICODE;
	if (WaitingForStart && LoadedTime + 3.0f < datTimeManager::GetElapsedTime()) {
		WaitingForStart = false;
		GAMESTATE->Post(mcGameStateBase::REQUEST_START);
	}
	mcNetManager::Update();
	if (GAMESTATE->State == mcGameStateBase::STATE_GAME && !NetworkAvailable) {
		// The message comes again after 256 frames.
		static unsigned char frames;
		if (!frames)
			DisplayMessage(ASCII_COPY(STRINGTABLE.Get("net_cable_disconnected")->GetText()), CurrentRace.Unknown15C, 0);
		frames++;
	}
	if (NETMGR->GetStartingPhase()) {
		switch (NETMGR->GetStartingPhase()) {
		case PHASE_LOADING_GAME:
			if (!ReadySent) {
				NETMGR->PhaseReady(PHASE_LOADING_GAME);
				ReadySent = true;
			}
			break;
		case PHASE_READY:
			break;
		default:
			Quitf("Unhandled phase - %s", NETMGR->GetPhaseName(NETMGR->GetStartingPhase()));
			break;
		}
	}
}

// 0x00406BD0
void mcNetManagerDerived::UpdateTraffic()
{
	mcNetManager::UpdateTraffic();
}

// 0x00406BE0
void mcNetManagerDerived::Reset()
{
	ReadySent = false;
	LoadedTime = 0.0f;
	WaitingForStart = false;
	mcNetManager::Reset();
}

// 0x00406C00
void mcNetManagerDerived::ReceivePacket(netPacket *packet, int peer)
{
	mcNetManager::ReceivePacket(packet, peer);
}


// 0x00406C10
bool mcNetManagerDerived::HandleForeignPacket(int peer, const netAddress &from, const void *data, int size)
{
	const unsigned char *bytes = (const unsigned char *)data;
	if (size > 1 && bytes[0] == 0xFE && bytes[1] == 0xFD) {
		if (GameSpyReady) {
			if (p_mcLobby)
				p_mcLobby->ReceiveGameSpyPacket((const char *)data, size, from);
			else
				Warningf("Got GameSpy packet when mcLobby is uninitialized");
		} else {
			Warningf("Possible GameSpy packet received before GameSpy initialized");
			Displayf("%.*s", size, (const char *)data);
		}
		return true;
	}
	if (size > 5 && bytes[0] == 0xFD && bytes[1] == 0xFC && bytes[2] == 0x1E && bytes[3] == 0x66 && bytes[4] == 0x6A && bytes[5] == 0xB2) {
		if (GameSpyReady) {
			if (p_mcLobby)
				p_mcLobby->ReceiveNatPacket((const char *)data, size, from);
			else
				Warningf("Got NAT Negotiation packet when mcLobby is uninitialized");
		} else {
			Warningf("Possible NAT Negotiation packet received before GameSpy initialized");
			Displayf("%.*s", size, (const char *)data);
		}
		return true;
	}
	if (size > 0 && bytes[0] == '\\') {
		Warningf("Old-style gamespy packet of length %d ignored", size);
		return true;
	}
	return false;
}

// 0x00406D20
void mcNetManagerDerived::DisplayMessage(const char *text, int player, const char *name)
{
	USES_UNICODE;
	switch (GAMESTATE->State) {
	case mcGameStateBase::STATE_FRONTEND: {
		mcFEHub *hub = HUB;
		if (hub)
			hub->AddChatMessage(text, player, name ? NETMGR->GetPeerName(player) : UNICODE_COPY("???"));
		else
			Errorf("mcNetManagerDerived::DisplayMessage() - no mcFeHUB");
		break;
	}
	case mcGameStateBase::STATE_GAME:
	case mcGameStateBase::STATE_REPLAY:
		if (CurrentRace.Unknown159) {
			char message[256];
			if (name)
				formatf(message, sizeof(message), "%s: %s", name, text);
			else
				formatf(message, sizeof(message), "%s", text);
			hudHud *hud = GetPlayer(CurrentRace.Unknown15C)->GetHud();
			if (hud)
				hud->GetChat()->AddMessage(message, player);
			else
				Errorf("mcNetManagerDerived::DisplayMessage() - no HUD");
		}
		break;
	default:
		Warningf("mcNetManagerDerived::DisplayMessage() - Not state game, replay, or frontend");
		break;
	}
}

// 0x00406EA0
int mcNetManagerDerived::GetJoinFlags()
{
	int flags = 0;
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (progress.HasLACar())
		flags |= HAS_LA_CAR;
	if (progress.HasParisCar())
		flags |= HAS_PARIS_CAR;
	if (progress.HasTokyoCar())
		flags |= HAS_TOKYO_CAR;
	if (progress.HasBike())
		flags |= HAS_BIKE;
	if (progress.HasCopCar())
		flags |= HAS_COP_CAR;
	return flags;
}

// 0x00406F00
void mcNetManagerDerived::SetPeerName(int peer, const wchar_t *name)
{
	mcNetManager::SetPeerName(peer, name);
}

// 0x00406F10
void mcNetManagerDerived::PeerLeft(int peer, int reason, const wchar_t *name, bool wasHost)
{
	USES_UNICODE;
	wchar_t text[256];
	mcFEHub *hub = HUB;
	if (peer && MyIndex == 0 && mcFeInternet::MatchActive)
		mcFeInternet::UpdateMatch(GetPeerLimit(), GetPeerCount(), -1, -1, -1, -1, -1, -1, -1, -1, -1);
	if (GAMESTATE->State == mcGameStateBase::STATE_GAME && TRAFFIC)
		TRAFFIC->NetworkingPostQuit(peer);

	if (hub)
		hub->NetworkingPostQuit(peer, reason, wasHost);
	else {
		if (peer == 0) {
			bool disconnected = false;
			switch (reason) {
			case QUIT_HOST_LEFT:
				WStringFormat(text, STRINGTABLE.Get("host_left")->GetText(), name);
				disconnected = true;
				break;
			case QUIT_EJECTED:
				WStringFormat(text, STRINGTABLE.Get("host_ejected_me")->GetText());
				disconnected = true;
				break;
			case QUIT_LEFT:
				WStringFormat(text, STRINGTABLE.Get("host_me_left")->GetText());
				break;
			case QUIT_NOT_RESPONDING:
				WStringFormat(text, STRINGTABLE.Get("host_connection_lost")->GetText());
				disconnected = true;
				break;
			default:
				WStringFormat(text, STRINGTABLE.Get("host_disconnected")->GetText());
				disconnected = true;
				break;
			}
			if (CurrentRace.Unknown15C && disconnected) {
				mcPlayer *player = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C);
				if (player->GetHud() && player->GetHud()->IsChatActive())
					player->ToggleKeyboard();
				GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_LOCALLY);
				PAUSEMENU->OpenDisconnected(reason);
			}
			DisplayMessage(ASCII_COPY(text), 0, 0);
		} else {
			// The original passes 0 for the reason.
			Displayf("Peer with index %d just quit or got ejected.  Reason='%s'.", peer, 0);
			if (reason == QUIT_LEFT)
				WStringFormat(text, STRINGTABLE.Get("peer_left")->GetText(), name);
			else if (reason == QUIT_EJECTED)
				WStringFormat(text, STRINGTABLE.Get("peer_got_ejected")->GetText(), name);
			else if (reason == QUIT_NOT_RESPONDING)
				WStringFormat(text, STRINGTABLE.Get("peer_connection_lost")->GetText(), name);
			else
				WStringFormat(text, STRINGTABLE.Get("peer_left")->GetText(), name);
			DisplayMessage(ASCII_COPY(text), peer, 0);
		}
		RACEMGR->Race->KillPlayer(peer);
	}

	if (mcFeInternet::MatchActive && peer == 0 && GAMESTATE->State == mcGameStateBase::STATE_FRONTEND)
		mcFeInternet::MatchEnded(reason == QUIT_EJECTED);
	UpdateSendInterval();
	mcNetManager::PeerLeft(peer, reason, name, wasHost);
}

// 0x004071F0
void mcNetManagerDerived::PhaseStarted(int phase)
{
	USES_UNICODE;
	wchar_t text[256];
	GetPhaseName(phase);                                 // the original does not use it, probably for a message that is gone
	mcNetManager::PhaseStarted(phase);
	if (phase == PHASE_LOADING_GAME && GAMESTATE->State == mcGameStateBase::STATE_GAME) {
		bool otherRace;
		if (NextRace.Unknown039)
			otherRace = CurrentRace.Unknown038 != NextRace.Unknown038;
		else
			otherRace = strcmp(CurrentRace.RaceName, NextRace.RaceName) != 0;
		if (otherRace)
			WStringFormat(text, STRINGTABLE.Get("host_selected_next_race")->GetText(), GetPeerName(0));
		else
			WStringFormat(text, STRINGTABLE.Get("host_selected_restart")->GetText(), GetPeerName(0));
		PAUSEMENU->CloseAllBut(0);
		hudHud *hud = PLAYERMGR->GetPlayer(CurrentRace.GetPlayer())->GetHud();
		if (hud && hud->IsChatActive())
			hud->SetChatActive(false);
		DisplayMessage(ASCII_COPY(text), 0, 0);
	}
}

// 0x00407370
void mcNetManagerDerived::PhaseGone(int phase)
{
	GetPhaseName(phase);                                 // not used here either
	mcNetManager::PhaseGone(phase);
	if (phase == PHASE_LOADING_GAME) {
		if (HUB) {
			ShutdownNat();
			HUB->Open(mcFEHub::ScreenGame);
		} else {
			LoadedTime = datTimeManager::GetElapsedTime();
			WaitingForStart = true;
			AUDIOMGR->Resume();
		}
	} else if (phase == PHASE_READY)
		PointsDone = false;
	ReadySent = false;
}

// 0x00407400
void mcNetManagerDerived::UpdateSendInterval()
{
	if (NETMGR->GetUnknown68())
		SendInterval = 133;
	else if (GetPeerCount() > 5)
		SendInterval = 99;
	else if (GetPeerCount() > 3)
		SendInterval = 66;
	else
		SendInterval = 33;
}

// 0x00407460
int mcNetManagerDerived::HandleRequestJoin(netRequestJoinPacket *packet, const netAddress &from)
{
	mcRequestJoinPacket *request = static_cast<mcRequestJoinPacket *>(packet);
	int peer = netPeerManager::HandleRequestJoin(packet, from);
	if (peer != -1) {
		mcRaceConfig::Player &player = NextRace.Players[peer];
		unsigned char car = request->Car;
		player.Unknown2C = request->Flags & 1;
		player.SetCar(car);
		player.Paint = request->Paint;
	}
	return peer;
}

// 0x004074B0
void mcNetManagerDerived::HandleHostInfo(netPacket *packet, const netAddress &from)
{
	if (MyIndex < 0 && !IsValid(0) && static_cast<netHostInfoPacket *>(packet)->Version == GetVersion()) {
		if (GAMESTATE->State == mcGameStateBase::STATE_FRONTEND && HUB)
			HUB->HandleHostInfo(packet, from);
		else
			Warningf("mcNetManagerDerived::HandleHostInfo - ignoring HOST_INFO because we're not in the frontend");
	}
}

// 0x00407500
bool mcNetManagerDerived::HandleWelcome(netWelcomePacket *packet, const netAddress &from)
{
	return mcNetManager::HandleWelcome(packet, from);
}

// 0x00407510
void mcNetManagerDerived::HandleInput(mcInputPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(peer)) {
		Warningf("mcNetManagerDerived::HandleInput - invalid player %d", peer);
		return;
	}
	if (peer == CurrentRace.Unknown15C) {
		Errorf("mcNetManagerDerived::HandleInput - got inputs from me??");
		return;
	}
	PLAYERMGR->GetPlayer(peer)->GetCar()->GetInput()->SetState(packet->Input);
}

// 0x00407570
void mcNetManagerDerived::HandlePlayer(mcPlayerPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(peer)) {
		Errorf("mcNetManagerDerived::HandlePlayer - invalid player %d", peer);
		return;
	}
	if (peer == CurrentRace.Unknown15C) {
		Errorf("mcNetManagerDerived::HandlePlayer - got player message from me??");
		return;
	}
	PLAYERMGR->GetPlayer(peer)->SetState(packet->State);
}

// 0x004075D0
void mcNetManagerDerived::HandlePlayerAndInput(mcPlayerAndInputPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(peer)) {
		Errorf("mcNetManagerDerived::HandlePlayerAndInput - invalid player %d", peer);
		return;
	}
	if (peer == CurrentRace.Unknown15C) {
		Errorf("mcNetManagerDerived::HandlePlayerAndInput - got player and inputs message from me??");
		return;
	}
	PLAYERMGR->GetPlayer(peer)->SetState(packet->State);
	PLAYERMGR->GetPlayer(peer)->GetCar()->GetInput()->SetState(packet->Input);
}

// 0x00407650
void mcNetManagerDerived::HandlePause(mcPausePacket *packet, int peer)
{
	if (MyIndex == 0) {
		mcPausePacket relay(MCNET_PAUSE_SIMULATION);
		relay.Player = (unsigned char)peer;
		SendRel(&relay, -2);
	}
	GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
	PAUSEMENU->OpenPause(packet->Player);
	AUDIOMGR->Pause();
}

// 0x004076C0
void mcNetManagerDerived::HandleResume(mcPausePacket *packet, int peer)
{
	if (MyIndex == 0) {
		mcPausePacket relay(MCNET_RESUME_SIMULATION);
		relay.Player = (unsigned char)peer;
		SendRel(&relay, -2);
	}
	GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME_SIMULATION);
	mcPopup::MenuHeight = 50;
	mcPopup::XOffset = 0.35f;
	PAUSEMENU->Close();
	PLAYERMGR->EnableInput(true, true);
	if (RACESTATE->State == mcRaceState::STATE_RACING)
		PLAYERMGR->SetMode(0);
	AUDIOMGR->Resume();
}

// 0x00407770
void mcNetManagerDerived::HandleComplaint(mcComplaintPacket *packet, int peer)
{
	if (MyIndex == 0) {
		if (!IsValid(packet->Player)) {
			Warningf("mcNetManagerDerived::HandleComplaint - peer %d already gone", packet->Player);
			return;
		}
		Players[packet->Player].AddComplaint(peer);
		if (Players[packet->Player].GetNumComplaints() >= 2) {
			Displayf("Ejecting peer %d because of too many complaints (mask=0x%08X)", packet->Player, Players[packet->Player].Complaints);
			Eject(packet->Player, QUIT_NOT_RESPONDING);
		}
	}
}

// 0x00407810
void mcNetManagerDerived::HandleGameState(mcStatePacket *packet, int peer)
{
	if (MyIndex == 0) {
		mcStatePacket relay(MCNET_GAME_STATE);
		relay.State = packet->State;
		SendRel(&relay, -2);
	}
	GAMESTATE->Post(packet->State);
}

// 0x00407870
void mcNetManagerDerived::HandleRaceState(mcStatePacket *packet, int peer)
{
	if (MyIndex == 0) {
		mcStatePacket relay(MCNET_RACE_STATE);
		relay.State = packet->State;
		SendRel(&relay, -2);
	}
	RACESTATE->SetState(packet->State);
}

// 0x004078D0
void mcNetManagerDerived::HandleCheckpoint(mcCheckpointPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(peer)) {
		Warningf("mcNetManagerDerived::HandleCheckpoint - invalid player %d", peer);
		return;
	}
	if (MyIndex == 0) {
		mcCheckpointPacket relay;
		relay.Player = (unsigned char)peer;
		relay.Checkpoint = packet->Checkpoint;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		SendRel(&relay, -2);
	}
	((mcRaceCheckpoint *)RACEMGR->Race)->HitPlayerCheckpointLocal(packet->Checkpoint, packet->Player, packet->Time);
}

// 0x00407980
void mcNetManagerDerived::HandleResetFlag(mcResetFlagPacket *packet, int peer)
{
	int route = packet->Route;
	mcRaceBase *race = RACEMGR->Race;
	if (race->GetType() == mcRaceConfig::TYPE_CTF) {
		mcRaceCTF *ctf = (mcRaceCTF *)race;
		if (MyIndex == 0) {
			route = ctf->ChooseRoute();
			mcResetFlagPacket relay;
			relay.Route = (unsigned char)route;
			relay.Unknown1D = 255;
			relay.Time = packet->Time;
			relay.Clock = Clock;
			SendRel(&relay, -2);
		}
		ctf->SetRoute(route);
	} else if (race->GetType() == mcRaceConfig::TYPE_DETONATE) {
		mcRaceDetonate *detonate = (mcRaceDetonate *)race;
		if (MyIndex == 0) {
			Vector3 position;
			route = detonate->ChooseRoute(position);
			detonate->SetRoute(route);
			detonate->ResetCarsLocal();
			mcResetFlagPacket relay;
			relay.Route = (unsigned char)route;
			relay.Unknown1D = 255;
			relay.Time = packet->Time;
			relay.Clock = Clock;
			SendRel(&relay, -2);
		} else {
			detonate->SetRoute(route);
			detonate->ResetCarsLocal();
		}
	}
}

// 0x00407AA0
void mcNetManagerDerived::HandlePickupFlag(mcPickupFlagPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(packet->Player)) {
		Errorf("mcNetManagerDerived::HandlePickupFlag - invalid player %d", packet->Player);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	mcRaceBase *race = RACEMGR->Race;
	bool taken = false;
	if (race->GetType() == mcRaceConfig::TYPE_CTF)
		taken = ((mcRaceCTF *)race)->PickUpFlag(packet->Player, packet->Refused != 0);
	else if (race->GetType() == mcRaceConfig::TYPE_DETONATE)
		taken = ((mcRaceDetonate *)race)->PickUpBomb(packet->Player, packet->Refused != 0);
	if (MyIndex == 0) {
		mcPickupFlagPacket relay;
		relay.Player = (unsigned char)peer;
		relay.Refused = !taken;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		if (taken)
			SendRel(&relay, -2);
		else
			SendRel(&relay, 1 << packet->Player);
	}
}

// 0x00407BC0
void mcNetManagerDerived::HandleReturnFlag(mcReturnFlagPacket *packet, int peer)
{
	if (packet->Player >= 0 && PLAYERMGR && !PLAYERMGR->IsValid(packet->Player)) {
		Errorf("mcNetManagerDerived::HandleReturnFlag - invalid player %d", packet->Player);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcReturnFlagPacket relay;
		relay.Command = MCNET_RETURN_FLAG;
		relay.Size = sizeof(relay);
		relay.Player = packet->Player;
		relay.HoldTime = packet->HoldTime;
		relay.Delivered = packet->Delivered;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		SendRel(&relay, -2);
	}
	mcRaceBase *race = RACEMGR->Race;
	int type = race->GetType();
	if (packet->Player != MyIndex) {
		if (CurrentRace.Teams && CurrentRace.Players[packet->Player].Team == CurrentRace.Players[MyIndex].Team)
			AddFlagPoints(5, type);
		else
			AddFlagPoints(0, type);
	}
	if (type == mcRaceConfig::TYPE_CTF) {
		((mcRaceCTF *)race)->ReturnFlag(packet->Player, packet->HoldTime);
		if (MyIndex == 0)
			SendResetFlag(-1, packet->Time);
	} else if (type == mcRaceConfig::TYPE_DETONATE)
		((mcRaceDetonate *)race)->ReturnBomb(packet->Player, packet->HoldTime, packet->Delivered != 0);
}

// 0x00407D30
void mcNetManagerDerived::HandleDropFlag(mcDropFlagPacket *packet, int peer)
{
	if (!PLAYERMGR) {
		Errorf("mcNetManagerDerived::HandleDropFlag - no PLAYERMGR??");
		return;
	}
	if (MyIndex == 0) {
		mcDropFlagPacket relay;
		relay.Player = packet->Player;
		relay.Position = packet->Position;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		SendRel(&relay, -2);
	}
	mcRaceBase *race = RACEMGR->Race;
	if (race->GetType() == mcRaceConfig::TYPE_CTF)
		((mcRaceCTF *)race)->DropFlag(packet->Player, packet->Position);
}

// 0x00407DE0
void mcNetManagerDerived::HandleSwapFlag(mcSwapFlagPacket *packet, int peer)
{
	if (PLAYERMGR && (!PLAYERMGR->IsValid(packet->From) || !PLAYERMGR->IsValid(packet->To))) {
		Errorf("mcNetManagerDerived::HandleSwapFlag - invalid player %d or %d", packet->From, packet->To);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcSwapFlagPacket relay;
		relay.From = (unsigned char)peer;
		relay.To = packet->To;
		relay.HoldTime = packet->HoldTime;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		SendRel(&relay, -2);
	}
	mcRaceBase *race = RACEMGR->Race;
	if (race->GetType() == mcRaceConfig::TYPE_CTF)
		((mcRaceCTF *)race)->SwapFlagLocal(packet->From, packet->To, packet->HoldTime);
}

// 0x00407ED0
void mcNetManagerDerived::HandleSwapAndTriggerPickup(mcSwapAndTriggerPacket *packet, int peer)
{
	if (PLAYERMGR && (!PLAYERMGR->IsValid(packet->Player) || !PLAYERMGR->IsValid(packet->Target))) {
		Errorf("mcNetManagerDerived::HandleSwapAndTriggerPickup - invalid player %d or %d", packet->Player, packet->Target);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcSwapAndTriggerPacket relay;
		relay.Player = packet->Player;
		relay.Target = packet->Target;
		relay.Powerup = packet->Powerup;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		SendRel(&relay, -2);
	}
	PLAYERMGR->GetPlayer(packet->Target)->GetCar()->Pickups->SwapAndTriggerPickup(packet->Player, packet->Target, packet->Powerup);
}

// 0x00407FD0
void mcNetManagerDerived::HandleAmbients(mcAmbientsPacket *packet, int peer)
{
	int count = (packet->Size - (sizeof(*packet) - sizeof(packet->Events))) / sizeof(mcAmbientEvent);
	for (int i = 0; i < count; i++) {
		const mcAmbientEvent &event = packet->Events[i];
		switch (event.Type) {
		case mcAmbientEvent::ACTIVATE:
			if (TRAFFIC->ActivateVehicle(event.Activate.Index, event.Activate.VehicleType, event.Activate.Rail, event.Activate.Position, event.Activate.Variant) < 0)
				Warningf("TRAFFIC.ActivateVehicle() failed - index=%d  type=%d  variant=%d  rail=%d  position=%0.2f", event.Activate.Index,
					event.Activate.VehicleType, event.Activate.Variant, event.Activate.Rail, event.Activate.Position);
			break;
		case 2:
		case 3:
		case 4:
			break;
		case mcAmbientEvent::SET_POSITION: {
			Vector3 position(event.SetPosition.X, event.SetPosition.Y, event.SetPosition.Z);
			if (!TRAFFIC->SetVehiclePosition(event.SetPosition.Index, position))
				Warningf("TRAFFIC.SetVehiclePosition() failed - index=%d", event.SetPosition.Index);
			break;
		}
		case mcAmbientEvent::SET_NEXT_RAIL:
			if (!TRAFFIC->SetNextRail(event.SetNextRail.Index, event.SetNextRail.Rail, event.SetNextRail.NextRail))
				Warningf("TRAFFIC.SetNextRail() failed - index=%d  rail=%d  rail=%d", event.SetNextRail.Index, event.SetNextRail.Rail, event.SetNextRail.NextRail);
			break;
		case mcAmbientEvent::CHANGE_LANES:
			if (!TRAFFIC->ChangeLanes(event.ChangeLanes.Index, event.ChangeLanes.FromRail, event.ChangeLanes.ToRail, event.ChangeLanes.TargetT))
				Warningf("TRAFFIC.ChangeLanes() failed - index=%d  fromRail=%d  toRail=%d  targetT=%0.2f", event.ChangeLanes.Index,
					event.ChangeLanes.FromRail, event.ChangeLanes.ToRail, event.ChangeLanes.TargetT);
			break;
		case mcAmbientEvent::DEACTIVATE:
			if (!TRAFFIC->Deactivate(event.Deactivate.Index))
				Warningf("TRAFFIC.Deactivate() failed - index=%d", event.Deactivate.Index);
			break;
		default:
			Warningf("Ambient event %d not handled", event.Type);
			break;
		}
	}
}

// 0x004081A0
void mcNetManagerDerived::HandleChat(mcChatPacket *packet, int peer)
{
	USES_UNICODE;
	if (!IsValid(packet->Player)) {
		Errorf("mcNetManagerDerived::HandleChat - invalid player %d", packet->Player);
		return;
	}
	if (PLAYERMGR && !PLAYERMGR->IsValid(packet->Player)) {
		Warningf("Got chat from invalid player %d", packet->Player);
		return;
	}
	if (MyIndex == 0) {
		mcChatPacket relay;
		relay.Command = MCNET_CHAT;
		relay.Size = sizeof(relay);
		relay.Player = (unsigned char)peer;
		relay.To = packet->To;
		relay.Length = packet->Length;
		strncpy(relay.Text, packet->Text, relay.Length + 1);
		SendRel(&relay, -2);
	}
	DisplayMessage(packet->Text, packet->Player, ASCII_COPY(GetPeerName(packet->Player)));
}

// 0x004082D0
void mcNetManagerDerived::HandleNetworkAvailable()
{
	Displayf("Inside mcNetManagerDerived::HandleNetworkAvailable()");
}

// 0x004082E0
void mcNetManagerDerived::HandleNetworkShutdown()
{
	Displayf("Inside mcNetManagerDerived::HandleNetworkShutdown()");
}

// 0x00408310
void mcNetManagerDerived::HandleShootPlayer(mcShootPlayerPacket *packet, int peer)
{
	if (PLAYERMGR && (!PLAYERMGR->IsValid(packet->Player) || !PLAYERMGR->IsValid(packet->Target))) {
		Errorf("mcNetManagerDerived::HandleShootPlayer - invalid player %d or %d", packet->Player, packet->Target);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcShootPlayerPacket relay;
		relay.Player = (unsigned char)peer;
		relay.Target = packet->Target;
		relay.Powerup = packet->Powerup;
		relay.Time = packet->Time;
		relay.Clock = Clock;
		SendRel(&relay, -2);
	}
	mcRacer *racer = RACERS->Racers[packet->Player];
	mcRacer *target = RACERS->Racers[packet->Target];
	if (racer && target)
		racer->GetCar()->Pickups->ShootPlayer(target->GetCar(), packet->Powerup);
}

// 0x00408410
void mcNetManagerDerived::HandlePlayerDamage(mcPlayerDamagePacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(packet->Player)) {
		Errorf("mcNetManagerDerived::HandlePlayerDamage - invalid player %d", packet->Player);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcPlayerDamagePacket relay;
		relay.Player = (unsigned char)peer;
		relay.Damage = packet->Damage;
		relay.Position = packet->Position;
		// The others need it for certain only if it is about the one with the bomb.
		int mask = 1 << peer;
		SendRel(&relay, mask);
		mcRaceBase *race = RACEMGR->Race;
		if (race->GetType() == mcRaceConfig::TYPE_DETONATE && ((mcRaceDetonate *)race)->GetCarrier() == PLAYERMGR->GetPlayer(relay.Player))
			SendRel(&relay, ~mask & -2);
		else
			Send(&relay, ~mask & -2);
	}
	mcRacer *racer = RACERS->Racers[packet->Player];
	if (racer)
		racer->GetCar()->GetDamage()->SetState(packet->Damage, packet->Position);
}

// 0x00408570
void mcNetManagerDerived::HandlePickup(mcPickupPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(packet->Player)) {
		Errorf("mcNetManagerDerived::HandlePickup - invalid player %d", packet->Player);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcPickupPacket relay;
		relay.Player = (unsigned char)peer;
		relay.PickUp = packet->PickUp;
		relay.Powerup = packet->Powerup;
		SendRel(&relay, -2);
	}
	mcRacer *racer = RACERS->Racers[packet->Player];
	if (racer)
		RACEMGR->Race->PickUps.PickUp(racer, packet->PickUp, false, packet->Powerup);
}

// 0x00408670
bool mcNetManagerDerived::RequestJoin(const wchar_t *name, const char *password, unsigned long long unknown3, int unknown5)
{
	mcRequestJoinPacket packet;
	packet.Version = GetVersion();
	packet.Unknown20 = UnknownB4;
	packet.SetPassword(password);
	packet.SetName(name);
	packet.PublicIP = SwapBytes(PublicIP);
	packet.LocalIP = SwapBytes(netIO::LocalAddress.GetIP());
	packet.Port = SwapBytes(netIO::LocalAddress.GetPort());
	packet.Key = MakeKey();
	packet.Flags = GetJoinFlags();
	packet.Car = (unsigned char)(static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->GetInteger());
	packet.Paint = (unsigned char)(static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Paint, "uiVariable"))->GetInteger());
	return SendRel(&packet, 1);
}

// 0x00408880
void mcNetManagerDerived::HandleCustomRace(mcCustomRacePacket *packet, int peer)
{
	EditorRace = packet->Race;
	if (GAMESTATE->State == mcGameStateBase::STATE_FRONTEND)
		static_cast<mcFeNetworkWaitForPlayersScreen *>((uiWidget *)uiBase::Get()->Find(mcFeNames::WaitForPlayers, "mcFeNetworkWaitForPlayersScreen"))->ReceivedNewCustomRace();
}

// 0x004088E0
void mcNetManagerDerived::PeerJoined(int peer)
{
	mcNetManager::PeerJoined(peer);
	if (MyIndex == 0) {
		if (GAMESTATE->State == mcGameStateBase::STATE_FRONTEND && HUB) {
			HUB->GetWaitForPlayers()->ReceivedNewRaceConfig();
			if (mcFeInternet::MatchActive)
				mcFeInternet::UpdateMatch(GetPeerLimit(), GetPeerCount(), -1, -1, -1, -1, -1, -1, -1, -1, -1);
		}
		NextRace.Players[peer].Team = 0;
		SendRaceConfig(CONFIG_ALL, -1);
	}
	UpdateSendInterval();
}

// 0x00408990
void mcNetManagerDerived::HandleQuit(netQuitPacket *packet, int peer)
{
	if (packet->PeerIndex == MyIndex) {
		if (HUB)
			HUB->GetWaitForPlayers()->Leaving = true;
		else
			Warningf("mcNetManagerDerived::HandleQuit() - mcFeHUB Null");
	}
	mcNetManager::HandleQuit(packet, peer);
}


// 0x00408A00
void mcNetManagerDerived::HandleRaceConfig(mcRaceConfigPacket *packet, int peer)
{
	NextRace.City = packet->City;
	NextRace.TimeOfDay = packet->TimeOfDay;
	NextRace.Weather = packet->Weather;
	NextRace.RaceType = packet->RaceType;
	NextRace.Unknown038 = packet->Unknown038;
	NextRace.Unknown039 = NextRace.Unknown038 != 255;
	NextRace.NumPlayers = packet->NumPlayers;
	NextRace.Unknown161 = (packet->Flags & 0x01) != 0;
	NextRace.Unknown162 = (packet->Flags & 0x02) != 0;
	NextRace.Unknown163 = (packet->Flags & 0x04) != 0;
	NextRace.Unknown164 = (packet->Flags & 0x08) != 0;
	NextRace.UseCpvs = (packet->Flags & 0x10) != 0;
	NextRace.Unknown039 = (packet->Flags & 0x20) != 0;
	NextRace.Unknown02C = (packet->Flags & 0x40) != 0;
	NextRace.Teams = packet->TeamMode;
	NextRace.WeaponMode = packet->WeaponMode;
	NextRace.NumDrops = packet->NumDrops;
	NextRace.TimeLimit = packet->TimeLimit;
	NextRace.Unknown160 = packet->Unknown160;
	NextRace.SetRaceName(packet->RaceName);
	NextRace.AllowedCars = packet->Unknown030;

	int i;
	for (i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		if (packet->Reason == CONFIG_CHANGED && i == MyIndex) {
			if (NextRace.Players[i].Car != packet->Cars[i])
				Warningf("Crisis averted.  Race config car does not match local player config.");
		} else {
			NextRace.Players[i].SetCar(packet->Cars[i]);
			NextRace.Players[i].Paint = packet->Paints[i];
			NextRace.Players[i].Team = packet->GetTeam((unsigned char)i);
		}
	}
	for (i = 0; i < NextRace.NumPlayers; i++) {
		int view = 0;
		NextRace.Players[i].Controller = i;
		if (i != NETMGR->GetMyIndex())
			view = -1;
		NextRace.Players[i].View = view;
		NextRace.Players[i].Unknown20 = view;
		NextRace.Players[i].Unknown18 = view;
	}
	if (packet->RaceType == mcRaceConfig::TYPE_DETONATE || packet->RaceType == mcRaceConfig::TYPE_CTF)
		NextRace.PedestrianDensity = (packet->Flags & 0x08) ? 3 : 0;
	NextRace.Layout = 0;
	NextRace.NumViews = 1;
	NextRace.Unknown159 = true;
	NextRace.Unknown15C = NETMGR->GetMyIndex();

	int mode = MODE_1;
	if (!NextRace.Unknown039) {
		int index = -1;
		mcConfig::LookupRace(NextRace.City, NextRace.RaceName, index);
		mode = CityData[NextRace.City].RaceInfo[index].Type != 0;
	}
	GameMode = mode;
	if (GAMESTATE->State == mcGameStateBase::STATE_FRONTEND && HUB)
		HUB->GetWaitForPlayers()->ReceivedNewRaceConfig();
}

// 0x00408C60
void mcNetManagerDerived::HandleStartCountdown(netPacket *packet, int peer)
{
	if (MyIndex && !peer) {
		if (HUB)
			HUB->GetWaitForPlayers()->StartCountdown();
		else
			Warningf("mcNetManagerDerived::HandleStartCountdown() - not in frontend");
	}
}

// 0x00408CC0
void mcNetManagerDerived::HandleStopCountdown(netPacket *packet, int peer)
{
	if (MyIndex && !peer) {
		if (HUB)
			HUB->GetWaitForPlayers()->StopCountdown();
		else
			Warningf("mcNetManagerDerived::HandleStopCountdown() - not in frontend");
	}
}

// 0x00408D20
void mcNetManagerDerived::HandleTeamRequest(mcTeamRequestPacket *packet, int peer)
{
	if (MyIndex == 0) {
		// The next team in which there is room.
		mcRaceConfig::Player &player = NextRace.Players[peer];
		int team = (player.Team + 1) % 3;
		int count = NETMGR->GetPeerCount();
		if (team && count > 1) {
			int members = 0;
			for (int i = 0; i < mcRaceConfig::MaxPlayers; i++)
				if (i < NextRace.NumPlayers && IsValid(i) && NextRace.Players[i].Team == team)
					members++;
			if (NextRace.Teams == 2) {
				if (members >= (count + 1) / 2)
					team = (team + 1) % 3;
			} else if (NextRace.Teams == 3) {
				if (members >= count - 1)
					team = (team + 1) % 3;
			}
		}
		mcTeamRequestPacket reply = *packet;
		player.Team = team;
		reply.Team = (unsigned char)team;
		int mask = 1 << peer;
		SendRel(&reply, mask);
		SendRaceConfig(CONFIG_CHANGED, ~mask & -2);
	} else {
		if (peer || packet->Request != TeamRequest)
			return;
		NextRace.Players[MyIndex].Team = packet->Team;
	}
	if (HUB)
		HUB->GetWaitForPlayers()->ReceivedNewRaceConfig();
}

// 0x00408EF0
void mcNetManagerDerived::HandlePlayerConfig(mcPlayerConfigPacket *packet, int peer)
{
	if (PLAYERMGR && !PLAYERMGR->IsValid(packet->Player)) {
		Errorf("mcNetManagerDerived::HandlePlayerConfig - invalid player %d", packet->Player);
		if (MyIndex && !peer)
			Quit(QUIT_BAD_PACKET);
		return;
	}
	if (MyIndex == 0) {
		mcRaceConfig::Player &player = NextRace.Players[peer];
		switch (packet->What) {
		case mcPlayerConfigPacket::CAR_AND_PAINT:
			player.SetCar(packet->Car);
			player.Paint = packet->Paint;
			break;
		case mcPlayerConfigPacket::PAINT:
			player.Paint = packet->Paint;
			break;
		case mcPlayerConfigPacket::CAR:
			player.SetCar(packet->Car);
			break;
		}
		if (HUB)
			HUB->GetWaitForPlayers()->ReceivedNewRaceConfig();
		SendRaceConfig(CONFIG_CHANGED, ~(1 << peer) & -2);
	}
}

// Of the base class, but in manager.cpp the code of its caller would be different.
// 0x005C3560
void mcNetManager::KillAll()
{
}
