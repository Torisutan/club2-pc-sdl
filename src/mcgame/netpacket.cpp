// The names of the packets of the game, for messages. The file name is ours.
#include "vector/vector3.h"
#include "mcgame/cardamage.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/netpacket.h"


// MCNET_STOP_COUNTDOWN is missing in the exe too.
// 0x00539950
const char *mcNetManager::GetPacketName(int command)
{
	switch (command) {
	case MCNET_INPUT:
		return "INPUT";
	case MCNET_PLAYER:
		return "PLAYER";
	case MCNET_PLAYER_AND_INPUT:
		return "PLAYER_AND_INPUT";
	case MCNET_RACE_CONFIG:
		return "RACE_CONFIG";
	case MCNET_PAUSE_SIMULATION:
		return "PAUSE_SIMULATION";
	case MCNET_RESUME_SIMULATION:
		return "RESUME_SIMULATION";
	case MCNET_LOAD_RACE:
		return "LOAD_RACE";
	case MCNET_RESET:
		return "RESET";
	case MCNET_COMPLAINT:
		return "COMPLAINT";
	case MCNET_GAME_STATE:
		return "GAME_STATE";
	case MCNET_RACE_STATE:
		return "RACE_STATE";
	case MCNET_PLAYER_CONFIG:
		return "PLAYER_CONFIG";
	case MCNET_CHECKPOINT:
		return "CHECKPOINT";
	case MCNET_RESET_FLAG:
		return "RESET_FLAG";
	case MCNET_PICKUP_FLAG:
		return "PICKUP_FLAG";
	case MCNET_RETURN_FLAG:
		return "RETURN_FLAG";
	case MCNET_DROP_FLAG:
		return "DROP_FLAG";
	case MCNET_SWAP_FLAG:
		return "SWAP_FLAG";
	case MCNET_SHOOT_PLAYER:
		return "SHOOT_PLAYER";
	case MCNET_SWAP_AND_TRIGGER:
		return "SWAP_AND_TRIGGER";
	case MCNET_AMBIENTS:
		return "AMBIENTS";
	case MCNET_HEARTBEAT:
		return "HEARTBEAT";
	case MCNET_PLAYER_DAMAGE:
		return "PLAYER_DAMAGE";
	case MCNET_PICKUP:
		return "PICKUP";
	case MCNET_CHAT:
		return "CHAT";
	case MCNET_CUSTOM_RACE:
		return "CUSTOM_RACE";
	case MCNET_START_COUNTDOWN:
		return "MCNET_START_COUNTDOWN";
	case MCNET_NAT_START:
		return "MCNET_NAT_START";
	case MCNET_NAT_STOP:
		return "MCNET_NAT_STOP";
	case MCNET_NAT_RESULT:
		return "MCNET_NAT_RESULT";
	case MCNET_CONNECTION_STATUS:
		return "MCNET_CONNECTION_STATUS";
	case MCNET_TEAM_REQUEST:
		return "TEAM_REQUEST";
	case '\\':                                           // the first character of a query of GameSpy
		return "GAMESPY";
	default:
		return netPeerManager::GetPacketName(command);
	}
}
