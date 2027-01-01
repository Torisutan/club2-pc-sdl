// The file name is in the exe, the names in this file are ours. Those of the lines and of the police follow the file names in the exe.
#ifndef MCAUDIO_RACESPEECH_H
#define MCAUDIO_RACESPEECH_H

#include "atl/array.h"
#include "snd_control/control.h"

class mcPlaylist;
class sndBank;

// What an opponent says on one occasion: one playlist for cars and one for bikes.
class mcSpeechPair : public datBase {
public:
	mcSpeechPair();
	~mcSpeechPair();

	bool HasPlaylist() const;
	void Load(const char *name, sndBank *bank, bool ofOpponent, bool strict);
	mcPlaylist *GetPlaylist(bool bike);
	void SetRepeats(int count);

	mcPlaylist *Playlists[2];            // +0x04, for a car and for a bike
	bool OfOpponent;                     // +0x0C, about what the opponent drives, not the player
	bool Strict;                         // +0x0D, a biker does not say what is meant for a car
};

// What the opponents, the police and the passengers say during a race.
class mcRaceSpeech : public datBase {
public:
	// The lines of an opponent.
	enum {
		LINE_CHECKPOINT,
		LINE_HOOK_CHECKPOINT,
		LINE_TRAFFIC_LIGHT,
		LINE_TRAFFIC_HEAVY,
		LINE_CONDITIONS,                 // the weather and the time of day
		LINE_GENERIC,
		LINE_AHEAD,
		LINE_WAY_AHEAD,
		LINE_HOOK_AHEAD,
		LINE_HOOK_WAY_AHEAD,
		LINE_DAMAGE,
		LINE_HOOK_DAMAGE,
		LINE_HIT_HOOK,
		LINE_HIT_AMBIENT,
		LINE_HIT_PED,
		LINE_HIT_PROP,
		LINE_HOOK_HIT_AMBIENT,
		LINE_HOOK_HIT_PED,
		LINE_HOOK_HIT_PROP,
		LINE_DAMAGE_OUT,
		LINE_HOOK_DAMAGE_OUT,
		LINE_AIR,
		LINE_HOOK_AIR,
		LINE_CHOPPER,
		LINE_COPS,
		LINE_HOOK_COPS,
		LINE_5_SECONDS,
		LINE_10_SECONDS,
		LINE_20_SECONDS,
		LINE_30_SECONDS,
		LINE_CHARGING,
		LINE_HOOK_CHARGING,
		LINE_SST,
		LINE_HOOK_SST,
		LINE_NITRO,
		LINE_HOOK_NITRO,
		LINE_START_FOLLOW,
		LINE_FAILING_FOLLOW,
		LINE_KEEP_UP_FOLLOW,
		LINE_LOST_HOOK,
		LINE_GENERIC_FOLLOW,
		LINE_WELCOME_BACK,
		LINE_ARRESTED,
		LINE_HOOK_WIN_SMALL,
		LINE_HOOK_WIN_BIG,
		LINE_HOOK_WIN,
		LINE_LOSE_BAD,
		LINE_LOSE_ENCOURAGE,
		LINE_WIN_MULTIPLE,
		LINE_WIN_SINGLE,
		LINE_WIN_BIG,
		LINE_WIN,
		LINE_COUNT
	};

	// Those of a radio host who breaks in.
	enum { BREAK_WARN, BREAK_ENCOURAGE, BREAK_AHEAD, BREAK_HOOK_AHEAD, BREAK_CRUISE, BREAK_COUNT };

	// Those of the police, in cars and in the helicopter.
	enum {
		POLICE_ENTERING_PURSUIT,
		POLICE_REQUEST_BACKUP,
		POLICE_RESPONDING,
		POLICE_WHACKY,
		POLICE_WARNING,
		POLICE_LOSES_PLAYER,
		POLICE_BARRICADE,
		POLICE_DAMAGE_OUT,
		POLICE_DETAIN,
		POLICE_COUNT
	};

	// Those of the people in the street.
	enum { STREET_PED_HIT, STREET_PED_NEAR_MISS, STREET_AMBIENT_HIT, STREET_COUNT };

	enum { MaxCheckpointsLeft = 6 };

	mcRaceSpeech();
	~mcRaceSpeech();

	void SetGroup(sndVolumeGroup *group);
	void LoadRace(sndBank *bank);
	void UnloadRace();
	void Reset(bool quiet);
	void Update();
	void Stop();
	void Pause();
	void Resume();
	bool Play(mcPlaylist *playlist, float delay, bool other, int index);
	bool Say(mcSpeechPair *lines, float delay);

	float RaceIntro();
	float RaceBrief();
	void RaceStart();
	void PlayerCheckpoint(int player);
	void PlayerWon();
	void OpponentWon();
	void PlayerFinished();
	void LeaveRace();
	void OpponentCheckpoint(int opponent);
	void PlayerDamaged(int opponent);
	void OpponentDamaged(int opponent);
	void PlayerInAir(int opponent);
	void OpponentInAir(int opponent);
	void HelicopterFollows(int opponent);
	void PolicePlayer(int opponent);
	void PoliceOpponent(int opponent);
	void PlayerDamagedOut(int opponent);
	void OpponentDamagedOut(int opponent);
	void CountDown(int player, int seconds);
	void PlayerHitOpponent(int, int opponent);
	void PlayerHitTraffic(int player);
	void OpponentHitTraffic(int opponent);
	void PlayerHitPed(int player, bool);
	void PlayerMissedPed(int player, bool);
	void Follow(int, int opponent);
	void FollowFailing();
	void FollowKeepUp();
	void FUN_005317a0();
	void PoliceRequestsBackup(bool);
	void PoliceResponds(bool);
	void PoliceEntersPursuit(bool);
	void PoliceLosesPlayer(bool);
	void PoliceDetains();
	void PoliceWarns(bool);

	bool IsSpeaking() const { return Speaking && SinceLine < SinceOther; }

private:
	void GetResult(int *place, float *winnerTime, bool *arrested, float *playerTime, int *opponentPlace);

	sndControl *Control;                 // +0x004
	mcPlaylist *CameraIntro;             // +0x008
	mcPlaylist *Intro;                   // +0x00C
	mcPlaylist *BurnoutLines;            // +0x010, two of them: for the player's and for the opponent's
	mcPlaylist *WinLines;                // +0x014
	mcPlaylist *LoseLines;               // +0x018
	sndVolumeGroup *Group;               // +0x01C
	sndBank *Bank;                       // +0x020
	bool Paused;                         // +0x024
	bool Quiet;                          // +0x025
	int CameraIntroIndex;                // +0x028
	int IntroIndex;                      // +0x02C
	mcPlaylist *CheckpointsLeft[MaxCheckpointsLeft];     // +0x030
	atArray<mcSpeechPair *> Lines;       // +0x048, LINE_COUNT for each opponent
	mcPlaylist *HookCheckpointsLeft[MaxCheckpointsLeft]; // +0x050
	mcPlaylist *BreakLines[BREAK_COUNT];                 // +0x068
	mcPlaylist *StreetLines[3][STREET_COUNT][2];         // +0x07C, of men and women; the second for high speed
	mcPlaylist *PoliceLines[2][POLICE_COUNT];            // +0x0C4, of the cars and of the helicopter
	int Opponent;                        // +0x10C, who speaks, or -1
	bool OpponentOnBike;                 // +0x110
	bool PlayerOnBike;                   // +0x111
	float SinceLine;                     // +0x114, seconds since the last line of each of two kinds
	float SinceOther;                    // +0x118
	bool Speaking;                       // +0x11C
	int PlayerCheckpoints;               // +0x120
	int OpponentCheckpoints;             // +0x124
	float PlayerTime;                    // +0x128, when the last one was passed
	float OpponentTime;                  // +0x12C
	int PlayerPlace;                     // +0x130
	int OpponentPlace;                   // +0x134
	bool TrafficLeft;                    // +0x138, still to be said
	bool ConditionsLeft;                 // +0x139
	bool LastCheckpoint;                 // +0x13A
	bool RaceOver;                       // +0x13B
	bool RespondLeft;                    // +0x13C
	bool BackupLeft;                     // +0x13D
	int BackupKind;                      // +0x140
	mcSpeechPair *FollowLines;           // +0x144
};

#endif
