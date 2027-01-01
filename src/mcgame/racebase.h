// The file name is racebase.c. mcRaceBase, Load and LoadPathFindingShortcuts are in the messages of the exe; the other names are ours.
#ifndef MCGAME_RACEBASE_H
#define MCGAME_RACEBASE_H

#include "atl/array.h"
#include "cam/pointcs.h"
#include "data/base.h"
#include "mcai/shortcut.h"
#include "mcgame/checkpoint.h"
#include "mcgame/controlledambient.h"
#include "mcgame/mcpickupmanager.h"
#include "mcgame/preracecam.h"
#include "mcgame/racepeds.h"
#include "mcgame/triggermgr.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

#include <string.h>
#include <wchar.h>

class aiCopHelicopter;
class aiPathGraph;
class datBaseTokenizer;
class mcPopup;
class mcRacer;
class mcSoundFxArea;
class txtFontTex;

// A bit for each checkpoint. Our name.
struct mcCheckpointSet {
	mcCheckpointSet() { Clear(); }

	void Clear()
	{
		for (int i = 0; i < 2; i++)
			Bits[i] = 0;
	}
	bool IsSet(int checkpoint) const { return (1 << (checkpoint & 31) & Bits[checkpoint >> 5]) != 0; }
	void Set(int checkpoint) { Bits[checkpoint >> 5] |= 1 << (checkpoint & 31); }

	unsigned int Bits[2];
};

// How far someone is in the race.
struct mcRaceProgress {
	mcRaceProgress();

	virtual void Reset();
	virtual bool IsPlayer() { return false; }

	void ClearCheckpoints();

	bool Finished;                                       // +0x04
	bool Arrested;                                       // +0x05
	bool OutOfTime;                                      // +0x06
	bool ExtraTime;                                      // +0x07, there is more now
	float TimeLeft;                                      // +0x08
	float Time;                                          // +0x0C
	int Place;                                           // +0x10
	int LapsLeft;                                        // +0x14
	float LapTime;                                       // +0x18, when the last lap was done
	float CheckpointTime;                                // +0x1C, when an opponent passed the last checkpoint
	short Checkpoint;                                    // +0x20, the next one, -1 for none
	float CheckpointDist2;                               // +0x24, to it
	float Distance;                                      // +0x28, still to go, with all laps
	float DistanceAfterCheckpoint;                       // +0x2C, the part of it after the next checkpoint
	int Drops;                                           // +0x30, brought in
	unsigned char Checkpoints;                           // +0x34, passed so far
	unsigned char NumSentCheckpoints;                    // +0x35
	mcCheckpointSet PassedCheckpoints;                   // +0x38
	mcCheckpointSet SentCheckpoints;                     // +0x40, reported to the host, which has not answered yet

	bool IsPassed(int checkpoint) const { return PassedCheckpoints.IsSet(checkpoint); }	// not inlined at 0x0048C440
	bool IsSent(int checkpoint) const { return SentCheckpoints.IsSet(checkpoint); }
	void SetPassed(int checkpoint)
	{
		if (!PassedCheckpoints.IsSet(checkpoint)) {
			Checkpoints++;
			PassedCheckpoints.Set(checkpoint);
		}
	}
	void SetSent(int checkpoint)                         // not inlined at 0x0048C470
	{
		if (!SentCheckpoints.IsSet(checkpoint)) {
			NumSentCheckpoints++;
			SentCheckpoints.Set(checkpoint);
		}
	}
};

struct mcPlayerProgress : public mcRaceProgress {
	mcPlayerProgress();

	virtual void Reset();
	virtual bool IsPlayer() { return true; }

	void SetName(int player);

	bool Unknown48;
	bool Won;                                            // +0x49
	bool Unknown4A;
	wchar_t Name[32];                                    // +0x4C
};

struct mcOpponentProgress : public mcRaceProgress {
	mcOpponentProgress();

	int Unknown48;
};

struct mcTeamProgress {
	mcTeamProgress();

	virtual void Reset();

	int Place;                                           // +0x04
	int Drops;                                           // +0x08, brought in
	Vector4 Color;                                       // +0x0C
};

// Whom the race is against.
struct mcRaceOpponent {
	mcRaceOpponent();
	~mcRaceOpponent();

	void Reset();
	void LoadPreRacePath(datBaseTokenizer &tokenizer);

	enum { KIND_CAR = 0, KIND_HOOKMAN = 1, KIND_COP = 2 };

	// What an opponent does, and how often. The names are in the files of the races.
	enum {
		RAMS_PLAYER,
		FISHTAIL_PLAYER,
		BLOCK_PLAYER,
		AVOID_SST,
		USE_SST,
		PERSONALITY_5,
		ATTACK_COPS,
		PERSONALITY_7,
		PERSONALITY_8,
		USE_BURNOUT_START,
		NUM_PERSONALITY
	};

	signed char Car;                                     // +0x00
	signed char Kind;                                    // +0x01
	char Enabled;                                        // +0x02, not with DisabledAtStart
	char RespawnCop;                                     // +0x03
	char AttackPlayersOnly;                              // +0x04
	char CopBehaveRam;                                   // +0x05
	char CopBehaveNudge;                                 // +0x06
	char CopBehaveBlock;                                 // +0x07
	char CopBehaveAlongside;                             // +0x08
	signed char Unknown09;
	char Competitor;                                     // +0x0A, takes part. Not with NonCompetitorAI.
	float ThrottleLimit;                                 // +0x0C
	float InitialSpeed;                                  // +0x10
	float RubberBandMinDist;                             // +0x14
	float RubberBandMaxDist;                             // +0x18
	float RubberBandMinThrottle;                         // +0x1C
	float RubberBandMinSpeed;                            // +0x20
	float RubberBandBehindMinDist;                       // +0x24
	float RubberBandBehindMaxDist;                       // +0x28
	float RubberBandBehindMaxThrottle;                   // +0x2C
	Vector4 StartPosition;                               // +0x30, w is the heading
	aiPathGraph *Route;                                  // +0x40
	aiPathGraph *Unknown44;
	signed char Personality[NUM_PERSONALITY];            // +0x48, less than 0 for a default: -1, -4 or -5
	float UseEarlyStart;                                 // +0x54
	aiShortcut *PreRacePath;                             // +0x58
	float TurnConst;                                     // +0x5C, from here on less than 0 for a default
	float HandbrakeEarlyTime;                            // +0x60
	float HandbrakeSteerMultiplier;                      // +0x64
	float MaxBrakeDeceleration;                          // +0x68
	float SteerScalar;                                   // +0x6C
	float CarFrictionHandling;                           // +0x70
	float FrictionMultiplier;                            // +0x74
	float SlidingFrictionFactor;                         // +0x78
};

// Where a cop may come from. The radius is squared.
struct mcAutoCopNode {
	mcAutoCopNode();                                     // 0x004AF2F0
	~mcAutoCopNode();                                    // empty, merged with others at 0x005C3560

	void SetRadius(float radius) { Radius2 = radius * radius; }
	bool IsInside(const Vector3 &position) const { return Radius2 > Position.FlatDist2(position); }	// our name

	Vector3 Position;                                    // +0x00
	float Radius2;                                       // +0x0C
};

// One of the points that a race goes through.
struct mcCheckpoint {
	mcCheckpoint()                                       // not inlined at 0x00482CD0
	{
		SetPosition(ORIGIN);
		SetRadius(0.0f);
		SetUnknown100(0.0f);
		Time = 0.0f;
		Height = 1.0f;
		ArrowHeight = 10.0f;
		ArrowScale = 0;
		DifferentHeight = false;
	}

	void SetPosition(const Vector3 &position) { Position.Set(position); Marker.SetPosition(position); }	// not inlined at 0x0040BCE0
	void SetRadius(float radius) { Radius = radius; Marker.Radius = radius; }
	void SetUnknown100(float value) { Unknown100 = value; Marker.Unknown38 = value; }
	void SetHeight(float height) { Height = height; Marker.Height = height; }
	float GetHeight() const { return Height; }           // our name
	void SetArrowHeight(float height) { ArrowHeight = height; }
	void Draw(int player);

	float Time;                                          // +0x000, more time for the one who gets here
	mcCheckpointMarker Marker;                           // +0x004
	Vector3 Position;                                    // +0x0F0
	float Height;                                        // +0x0FC
	float Unknown100;                                    // +0x100
	float Radius;                                        // +0x104
	float ArrowHeight;                                   // +0x108, 'Arrow' in the files, the rest is a guess
	int ArrowScale;                                      // +0x10C
	bool DifferentHeight;                                // +0x110, above or below the street that the player is on, a guess
	bool RespawnAllowed;                                 // +0x111
};

class mcRaceBase : public datBase {
public:
	virtual ~mcRaceBase();

	virtual void Init();
	virtual void Shutdown();
	virtual void Reset();
	virtual void Start();
	virtual void Unknown14();
	virtual void Unknown18();
	virtual void Unknown1C();
	virtual void KillPlayer(int player);                 // or all others, for 0
	virtual void UpdateDistance(int checkpoint, mcRaceProgress *progress);	// checkpoint: the next one before this update
	virtual bool Load(datBaseTokenizer &tokenizer, mcRaceBase *parent);
	virtual int GetFinishedPlayers();                    // a bit for each, 0 here
	virtual void PlayerFinished(int player);
	virtual void OpponentFinished(int opponent);
	virtual void UpdateTriggers();
	virtual void DrawTriggers();
	virtual void SetNumAmbients(int count);
	virtual void ResetTriggers();
	virtual void DisableTriggers();
	virtual void ResetPickUps();
	virtual void DrawPickUps(int player);
	virtual void SwapFlag(int from, int to);             // empty, only for the flag
	virtual void SetupTraffic();
	virtual void SetupPeds();
	virtual void SetupRoads();                           // the traffic on them
	virtual void ResetRoads();                           // opens the closed ones
	virtual void SkipFlythrough();
	virtual bool UpdateFlythrough();                     // false when all cameras are at the end
	virtual bool StartFlythrough();
	virtual float GetFlythroughLength();                 // in seconds
	virtual int Unknown78();                             // when the camera goes back to the players: 0 after the flythrough, 1 with the countdown, 2 with the start
	virtual void PostLoad();
	virtual bool GetArrowTarget(int player, Vector3 &position);	// where the arrow of the hud points
	virtual int LoadStartPositions(const char *city);    // always 0
	virtual void Unknown88(int);                         // empty in every race, nothing in the exe is known to call it
	virtual void Unknown8C(mcPopup *popup);             // empty in every race: more items for the pause menu, a guess
	virtual void ShowName(int racer, int item);          // in the results
	virtual void ShowTeam(int item, int team);           // in the results
	virtual void Unknown98(bool quiet);                  // reports the result and shows it
	virtual void ShowUnlockedCars();
	virtual void ShowUnlockedAbilities();
	virtual void UnknownA4(bool accept);                 // shows the results. accept: with an item to close them.
	virtual int GetNumDrops();                           // to win, or 0
	virtual int UnknownAC();
	virtual void DrawNames(int player);                  // of the others, over their cars
	virtual int GetNumFinishedPlayers();

	mcRaceBase(int type);

	// The file with the race, and the one with the shortcuts of the city. parent: the race that this one is a part of, or 0.
	bool Load(const char *city, const char *name, mcRaceBase *parent);
	bool LoadPathFindingShortcuts(const char *city, const char *name);
	void LoadResetPositions();
	bool FUN_00489710();                                 // the race of the race editor
	void FUN_00489670();                                 // the shortcuts of the city for a race without its own
	void FUN_00485560();                                 // counts the time left down

	void DrawCheckpoints(int player);
	void FUN_004869f0();                                 // draws the messages about saving

	const char *GetName() const { return ActualHookman; }
	int GetType() const { return Type; }                 // our name; hudMap::DrawCheckpoints calls it
	void ReportResult(int result);                       // of mcProgressManager
	int FUN_004857c0();
	const char *FUN_004857f0(int index);

	aiCopHelicopter *GetHelicopter(int index);
	mcSoundFxArea *GetSoundArea(int index);
	bool HitCheckpoint(int checkpoint, const Vector3 &position, bool extra, float *dist2);	// extra: a larger radius, but not for the last one
	void AddDrops(int racer, int count);
	void UpdatePlaces();
	int FindShortcuts(int source, int max, aiShortcut **shortcuts);
	aiShortcut *GetShortcut(int index) { return index >= 0 && index < NumShortcuts ? &Shortcuts[index] : 0; }
	aiShortcut *GetPathFindingShortcut(int index)
	{
		return index >= 0 && index < NumPathFindingShortcuts ? &PathFindingShortcuts[index] : 0;
	}
	int AddShortcut(int first, int second, int source, int destination);	// second after first, or less than 0. Returns the index.
	void RetrySave();
	void CancelSave();
	void FUN_00485540();                                 // to STATE_RACE_OVER
	void ClosePopup();
	void GetOpponentIdentifier(char *identifier, int opponent);	// of the name in STRINGTABLE, for a buffer of 64 bytes

private:
	bool LoadCheckpoints(datBaseTokenizer &tokenizer);
	bool LoadOpponents(datBaseTokenizer &tokenizer);
	bool LoadShortcuts(datBaseTokenizer &tokenizer);
	bool LoadPathFindingShortcuts(datBaseTokenizer &tokenizer);
	bool LoadHelicopters(datBaseTokenizer &tokenizer);
	bool LoadBangers(datBaseTokenizer &tokenizer);
	bool LoadWeather(datBaseTokenizer &tokenizer);
	bool LoadAmbientRoads(datBaseTokenizer &tokenizer);
	bool LoadClosedRoads(datBaseTokenizer &tokenizer);
	bool LoadAutoCopNodes(datBaseTokenizer &tokenizer);
	bool LoadCarAiInfo(int opponent, datBaseTokenizer &tokenizer);
	bool LoadPersonality(int opponent, datBaseTokenizer &tokenizer);
	bool LoadCamera(mcPreRaceCam *camera, datBaseTokenizer &tokenizer);
	bool LoadPreRaceCameras(datBaseTokenizer &tokenizer);
	bool LoadControlledPeds(datBaseTokenizer &tokenizer);
	bool LoadControlledAmbients(datBaseTokenizer &tokenizer);
	bool LoadSounds(datBaseTokenizer &tokenizer);
	void SetPreRaceCameras();
	void SetDefaultAudio()
	{
		RacePreAudio[0] = false;
		RacePreAudio[1] = false;
		RacePreAudio[2] = false;
		RacePreAudio[3] = false;
		RacePreAudio[4] = true;
		RacePreAudio[5] = false;
		RaceDurAudio[0] = true;
		RaceDurAudio[1] = true;
		RaceDurAudio[2] = true;
		RaceDurAudio[3] = true;
		RaceDurAudio[4] = true;
		RaceDurAudio[5] = true;
		RaceDurAudio[6] = true;
	}
	void LinkCheckpoints();
	void PlacePlayers(const Vector4 *positions);
	void UpdateSounds();
	void StopSounds();
	bool IsOutOfWorld(mcRacer *racer);                   // 0x00485760

	void UpdateOrder();
	void AddToOrder(int racer);

public:
	bool Unknown04Data;                                  // +0x004
	bool ResultReported;                                 // +0x005
	int Type;                                            // +0x008
	int NumOpponents;                                    // +0x00C
	int Unknown010;                                      // +0x010, the same before some are left out
	int NumCheckpoints;                                  // +0x014
	mcCheckpoint *Checkpoints;                           // +0x018
	mcRaceOpponent *OpponentInfo;                        // +0x01C
	int NumHelicopters;                                  // +0x020
	aiCopHelicopter *Helicopters;                        // +0x024
	int NumSounds;                                       // +0x028
	mcSoundFxArea *Sounds;                               // +0x02C
	int NumAutoCopNodes;                                 // +0x030
	mcAutoCopNode *AutoCopNodes;                         // +0x034
	int NumShortcuts;                                    // +0x038
	int MaxShortcuts;                                    // +0x03C
	aiShortcut *Shortcuts;                               // +0x040
	int NumPathFindingShortcuts;                         // +0x044
	aiShortcut *PathFindingShortcuts;                    // +0x048
	mcTriggerMgr Triggers;                               // +0x04C
	mcPickUpManager PickUps;                             // +0x070
	mcPlayerProgress Players[8];                         // +0x088
	mcOpponentProgress *Opponents;                         // +0x4E8
	mcRaceProgress **Racers;                             // +0x4EC, the players and the opponents
	mcTeamProgress Teams[3];                             // +0x4F0, the number of the first team is 1
	int NumLaps;                                         // +0x544
	float RaceStartTime;                                 // +0x548
	float TrafficDensity;                                // +0x54C, RaceDensity in the files has both
	float PedestrianDensity;                             // +0x550
	char *ActualHookman;                                 // +0x554
	char *BreakinHookman;                                // +0x558
	bool RacePreAudio[6];                                // +0x55C
	bool RaceDurAudio[7];                                // +0x562
	float FollowMaxDistance;                             // +0x56C
	float FollowCountdown;                               // +0x570
	bool Timed;                                          // +0x574, against the clock
	int NumBangers;                                      // +0x578
	char ResultText[19][0x18];                           // +0x57C, for the popup with the results
	atArray<mcControlledAmbient> ControlledAmbients;     // +0x744
	atArray<mcControlledPed> ControlledPeds;             // +0x74C
	atArray<mcPreRaceCam> PreRaceCameras;                // +0x754
	int CameraTransition;                                // +0x75C, for Unknown78
	unsigned __int64 UnlockedCars;                       // +0x760, before the race
	bool BoostUnlocked;                                  // +0x768, the same
	bool SlipstreamUnlocked;                             // +0x769
	bool BurnoutUnlocked;                                // +0x76A
	bool TwoWheelUnlocked;                               // +0x76B
	bool GyroUnlocked;                                   // +0x76C
	Vector4 *ResetPositions;                             // +0x770, the first is the start of the race
	char **ResetNames;                                   // +0x774
	int NumResetPositions;                               // +0x778
	int ResetPosition;                                   // +0x77C
	mcPopup *Popup;                                      // +0x780, with the results
	camPointCS Cameras[8];                               // +0x784
	camPointCS OtherCameras[8];                          // +0xC24
	unsigned char Order[12];                             // +0x10C4, the finished racers, the fastest first
	unsigned char NumOrder;                              // +0x10D0
	unsigned char SaveError;                             // +0x10D1, 1 or 2 after a save that failed
	txtFontTex *Font;                                    // +0x10D4
	Vector3 MessageColor;                                // +0x10D8, of the message about saving
};

#endif
