// mcPlayerManager is in a message of the exe, the file name is playermgr.c and PLAYERMGR is in the community list. The other names are ours.
#ifndef MCGAME_PLAYERMGR_H
#define MCGAME_PLAYERMGR_H

#include "data/base.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mclevel/level.h"

class mcPlayerManager : public datBase {
public:
	enum { MaxPlayers = 8 };

	mcPlayerManager();
	~mcPlayerManager();

	static mcPlayerManager *Create();
	static void Destroy();

	void Init();
	void Update();
	void Reset();
	void Draw();
	void EnableInput(bool on, bool all);
	int GetMode(int player);
	void SetMode(int mode);
	void KillPlayer(int player);

	mcPlayer *GetPlayer(int index);
	bool IsValid(int index) const { return Players[index] != 0; }
	int GetNumPlayers() const { return NumPlayers; }
	int GetCurrent() const { return Current; }

private:
	void DrawPlayer(int player)
	{
		Current = player;
		LEVEL->View = CurrentRace.Players[player].View;
		Players[player]->Draw();
	}
	void UpdateDeadPlayers();

	int Current;                                         // +0x04, the one that is drawn now
	mcPlayer *Players[MaxPlayers];                       // +0x08
	int NumPlayers;                                      // +0x28
	int Unknown2C[MaxPlayers];                           // +0x2C, 2 for a player that is gone
	mcPlayer *DeadPlayers[MaxPlayers];                   // +0x4C
};

extern mcPlayerManager *PLAYERMGR;

#endif
