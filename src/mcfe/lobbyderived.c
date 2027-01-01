// The file name is in the exe, next to the allocation. For the names see the header.
#include "mcfe/lobbyderived.h"
#include "core/new.h"
#include "core/output.h"
#include "data/unicode.h"
#include "mcfe/internet.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "net/netaddress.h"
#include <winsock2.h>
#undef GetClassName	// it would rename the virtual functions of the classes that follow


// #line gives an allocation its original line number, which the exe holds.

// 0x00426840
mcLobby *mcLobbyDerived::Create()
{
#line 25
	p_mcLobby = NEW mcLobbyDerived;
	return p_mcLobby;
}

// 0x00426880
void mcLobbyDerived::Destroy()
{
	mcLobby::Destroy();
}

// 0x00426890
void mcLobbyDerived::HandleCreateStagingRoom(void *peer, int success, int result, int room)
{
	mcLobby::HandleCreateStagingRoom(peer, success, result, room);
	if (success) {
		mcFeInternet::CreateMatchResult = mcFeInternet::RESULT_OK;
		mcFeInternet::MatchActive = true;
		mcFeInternet::MatchReported = true;
	} else {
		mcFeInternet::CreateMatchResult = mcFeInternet::MATCH_FAILED;
		mcFeInternet::MatchActive = true;
		mcFeInternet::MatchReported = false;
	}
}

// 0x004268E0
void mcLobbyDerived::HandleListingGames(void *peer, int success, const char *name, SBServer server, int staging, int message, int progress)
{
	if (!success) {
		if (mcFeInternet::LoginState == mcFeInternet::LOGIN_BUSY) {
			Errorf("mcLobbyDerived::HandleListingGames() - Error during Login");
			mcFeInternet::Initialized = false;
			mcFeInternet::LoginState = mcFeInternet::LOGIN_NONE;
			mcFeInternet::PublicIP = 0xffffffff;
		}
		mcFeInternet::SearchState = mcFeInternet::SEARCH_FAILED;
	} else if (mcFeInternet::LoginState != mcFeInternet::LOGIN_BUSY && message == PEER_COMPLETE) {
		mcFeInternet::SearchState = mcFeInternet::SEARCH_DONE;
		mcFeInternet::PublicIP = GetPublicIP();
	}
	mcLobby::HandleListingGames(peer, success, name, server, staging, message, progress);
}

// What the list of games says about ours. The names of the keys are not used: messages that this build does not have, a guess.
// 0x00426980
void mcLobbyDerived::HandleQRServerKey(void *peer, int key, qr2_buffer_t buffer)
{
	USES_UNICODE;
	GetKeyName(key);
	switch (key) {
		case HOSTNAME_KEY:
			{
				wchar_t name[20];
				mcFeInternet::GetLastName(name, sizeof(name));
				qr2_buffer_add(buffer, ASCII_COPY(name));
			}
			break;
		case NUMPLAYERS_KEY:
			NETMGR->GetPeerCount();
			qr2_buffer_add_int(buffer, NETMGR->GetPeerCount());
			break;
		case MAXPLAYERS_KEY:
			qr2_buffer_add_int(buffer, NETMGR->GetPeerLimit());
			break;
		case GAMEMODE_KEY:
			qr2_buffer_add(buffer, "openstaging");
			break;
		case KEY_CITY:
			qr2_buffer_add_int(buffer, Match.City);
			break;
		case KEY_TYPE:
			qr2_buffer_add_int(buffer, Match.Type);
			break;
		case KEY_HOOK:
			qr2_buffer_add_int(buffer, Match.Hook);
			break;
		case KEY_RACE:
			qr2_buffer_add_int(buffer, Match.Race);
			break;
		case KEY_TEAM:
			qr2_buffer_add_int(buffer, Match.Team);
			break;
		case KEY_TIME_OF_DAY:
			qr2_buffer_add_int(buffer, Match.TimeOfDay);
			break;
		case KEY_WEATHER:
			qr2_buffer_add_int(buffer, Match.Weather);
			break;
		case KEY_POWERUPS:
			qr2_buffer_add_int(buffer, Match.Powerups);
			break;
		case KEY_CARS:
			qr2_buffer_add_int(buffer, Match.Cars);
			break;
		case KEY_HAS_PASSWORD:
			qr2_buffer_add_int(buffer, Match.HasPassword);
			break;
		case KEY_UNMANGLED_NAME:
			Warningf("Got UNMANGLEDNAME_KEY - ignoring");
			qr2_buffer_add(buffer, "UPGRADE_HOSER");
			break;
		case KEY_VERSION:
			qr2_buffer_add_int(buffer, NETMGR->GetVersion());
			break;
		default:
			qr2_buffer_add(buffer, "");
			break;
	}
}

// 0x00426C70
void mcLobbyDerived::HandleQRPlayerKey(void *peer, int key, int index, qr2_buffer_t buffer)
{
	USES_UNICODE;
	GetKeyName(key);
	if (index >= 0 && index < NextRace.NumPlayers) {
		switch (key) {
			case PLAYER__KEY:
				qr2_buffer_add(buffer, ASCII_COPY(NETMGR->GetPeerName(index)));
				break;
			case PING__KEY:
				qr2_buffer_add_int(buffer, NETMGR->Players[index].Ping);
				break;
			default:
				qr2_buffer_add(buffer, "");
				break;
		}
	} else {
		Warningf("mcLobbyDerived::HandleQRPlayerKey() - index=%d", index);
		qr2_buffer_add(buffer, "");
	}
}

// 0x00426D90
void mcLobbyDerived::HandleQRTeamKey(void *peer, int key, int index, qr2_buffer_t buffer)
{
	Warningf("Got QR Team Key - index=%d  key=%s", index, GetKeyName(key));
	qr2_buffer_add(buffer, "");
}

// 0x00426DC0
void mcLobbyDerived::HandleQRKeyList(void *peer, int type, qr2_keybuffer_t keys)
{
	GetKeyTypeName(type);
	switch (type) {
		case key_server:
			qr2_keybuffer_add(keys, MAXPLAYERS_KEY);
			qr2_keybuffer_add(keys, KEY_CITY);
			qr2_keybuffer_add(keys, KEY_TYPE);
			qr2_keybuffer_add(keys, KEY_HOOK);
			qr2_keybuffer_add(keys, KEY_RACE);
			qr2_keybuffer_add(keys, KEY_TEAM);
			qr2_keybuffer_add(keys, KEY_TIME_OF_DAY);
			qr2_keybuffer_add(keys, KEY_WEATHER);
			qr2_keybuffer_add(keys, KEY_POWERUPS);
			qr2_keybuffer_add(keys, KEY_CARS);
			qr2_keybuffer_add(keys, KEY_HAS_PASSWORD);
			qr2_keybuffer_add(keys, KEY_VERSION);
			break;
	}
}

// 0x00426E40
int mcLobbyDerived::HandleQRCount(void *peer, int type)
{
	GetKeyTypeName(type);
	if (type == key_player)
		return NextRace.NumPlayers;
	if (type != key_team)
		Warningf("HandleQRCount - type=%d", type);
	return 0;
}

// 0x00426E80
void mcLobbyDerived::HandleNatCompleted(int result, int socket, const sockaddr_in *from)
{
	switch (result) {
		case NatSuccess:
			{
				netAddress address;
				address.Set(SwapBytes((unsigned int)from->sin_addr.s_addr), SwapBytes(from->sin_port));
				mcFeInternet::NatAddress = address;
				mcFeInternet::NatState = mcFeInternet::NAT_CONNECTED;
			}
			break;
		case NatInitTimeout:
			Errorf("Unable to communicate with NAT negotiation server");
			mcFeInternet::NatState = mcFeInternet::NAT_ERROR;
			break;
		case NatPingTimeout:
			Errorf("NAT negotiation port guess didn't seem to work");
			mcFeInternet::NatState = mcFeInternet::NAT_ERROR_PORT;
			break;
		case NatUnknownError:
			Errorf("Unknown error with NAT negotiation server");
			mcFeInternet::NatState = mcFeInternet::NAT_ERROR_UNKNOWN;
			break;
		case NatDeadbeatPartner:
			Errorf("Partner did not register with the NAT server");
			mcFeInternet::NatState = mcFeInternet::NAT_ERROR_PARTNER;
			break;
	}
}
