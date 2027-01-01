// The file name is racecheckpoint.cpp. The class name, HitPlayerCheckpointLocal, PlayerQuitGame and OpponentFinished are in the messages of the exe;
// the other names are ours.
#ifndef MCGAME_RACECHECKPOINT_H
#define MCGAME_RACECHECKPOINT_H

#include "mcgame/mcdata.h"
#include "mcgame/racebase.h"

class sndControl;

// A race through checkpoints, types 4 to 9.
class mcRaceCheckpoint : public mcRaceBase {
public:
	mcRaceCheckpoint(int type);
	virtual ~mcRaceCheckpoint();

	virtual void Reset();
	virtual void Unknown14();
	virtual void Unknown18();
	virtual void KillPlayer(int player);                 // PlayerQuitGame in a message
	virtual void UpdateDistance(int checkpoint, mcRaceProgress *progress);
	virtual int GetFinishedPlayers();
	virtual void PlayerFinished(int player);
	virtual void OpponentFinished(int opponent);
	virtual void PostLoad();
	virtual bool GetArrowTarget(int player, Vector3 &position);
	virtual void Unknown98(bool quiet);
	virtual int GetNumFinishedPlayers();

	void HitPlayerCheckpointLocal(int checkpoint, int player, float time);

	int NumFinishedPlayers;                              // +0x10E8
	int NumFinishedOpponents;                            // +0x10EC
	unsigned int FinishedPlayers;                        // +0x10F0, a bit for each

private:
	bool IsTimeLocal();                                  // each checkpoint sets the time that is left
	bool IsTimeGlobal();                                 // each checkpoint adds to it
	bool HasWon(int player);
	void PlayerLapDone(int player, float time);
	void OpponentLapDone(int opponent, float time);
	int GetNumMissed(int checkpoint, int opponent);
	bool MayPassLast(int opponent);
	void SetNextCheckpoint(mcRaceProgress *progress, const Vector3 &position);
	void SetCheckpoint(int checkpoint, mcRaceProgress *progress, const Vector3 &position);
	void ShowTime(int player, float seconds, bool add);
	float GetOrderedDistance(mcRaceProgress *progress);
	float GetUnorderedDistance(mcRaceProgress *progress);
	void HitOpponentCheckpoint(int checkpoint, int opponent, bool last);
	void HitOpponentCheckpoints(int checkpoint, int opponent);
	void HitPlayerCheckpoint(int checkpoint, int player, float time);
	void UpdateOpponentsOrdered();
	void UpdateOpponentsUnordered();
	void UpdatePlayersOrdered();
	void UpdatePlayersUnordered();

	sndControl *Sound;                                   // +0x10F4
};

#endif
