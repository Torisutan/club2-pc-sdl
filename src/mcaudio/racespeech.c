#include "mcaudio/racespeech.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcmusic.h"
#include "agesnd/stream.h"
#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/opponent.h"
#include "mcai/manager.h"
#include "mcgame/car.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcgame/playermgr.h"
#include "mcgame/racer.h"

#include <string.h>


// In memory/allocator.c. core/new.h only has the one for single objects.
void operator delete[](void *block);

#define MPH 0.44704f	// in m/s

static const float HeavyTraffic = 0.666f;
static const float GenericDelay = 15.0f;
static const float CruiseDelay = 25.0f;

// Which lines a race has: a flag for each of these kinds. The kinds before LINES_FOLLOW are in the order of RaceDurAudio. Our names.
enum {
	LINES_COPS,
	LINES_CONDITIONS,
	LINES_TRAFFIC,
	LINES_CHECKPOINT,
	LINES_TIME,
	LINES_GENERIC,
	LINES_UNKNOWN6,
	LINES_FOLLOW,
	LINES_END,
	NUM_LINE_KINDS
};

// The text files of the lines of an opponent, by LINE_. That of LINE_CONDITIONS depends on the race.
struct speechLineInfo {
	int Kind;
	bool OfOpponent;
	bool Strict;
	const char *Name;
};

static const speechLineInfo LineInfo[mcRaceSpeech::LINE_COUNT] = {
	{ LINES_CHECKPOINT, false, false, "%s/dur/dur_chkpoint" },
	{ LINES_CHECKPOINT, true, false, "%s/dur/dur_hook_chkpoint" },
	{ LINES_TRAFFIC, false, true, "%s/dur/dur_traffic_light" },
	{ LINES_TRAFFIC, false, true, "%s/dur/dur_traffic_heavy" },
	{ LINES_CONDITIONS, false, true, 0 },
	{ LINES_GENERIC, false, true, "%s/dur/dur_generic" },
	{ LINES_CHECKPOINT, false, true, "%s/dur/dur_ahead" },
	{ LINES_CHECKPOINT, false, true, "%s/dur/dur_wayahead" },
	{ LINES_CHECKPOINT, true, true, "%s/dur/dur_hook_ahead" },
	{ LINES_CHECKPOINT, true, true, "%s/dur/dur_hook_wayahead" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_damage" },
	{ LINES_GENERIC, true, false, "%s/dur/dur_hook_damage" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_hit_hook" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_hit_ambient" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_hit_ped" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_hit_prop" },
	{ LINES_GENERIC, true, false, "%s/dur/dur_hook_hit_ambient" },
	{ LINES_GENERIC, true, false, "%s/dur/dur_hook_hit_ped" },
	{ LINES_GENERIC, true, false, "%s/dur/dur_hook_hit_prop" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_damageout" },
	{ LINES_GENERIC, true, false, "%s/dur/dur_hook_damageout" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_air" },
	{ LINES_GENERIC, true, false, "%s/dur/dur_hook_air" },
	{ LINES_COPS, false, true, "%s/dur/dur_chopper" },
	{ LINES_COPS, false, true, "%s/dur/dur_cops" },
	{ LINES_COPS, true, false, "%s/dur/dur_hook_cops" },
	{ LINES_TIME, false, false, "%s/dur/dur_5sec_remain" },
	{ LINES_TIME, false, false, "%s/dur/dur_10sec_remain" },
	{ LINES_TIME, false, false, "%s/dur/dur_20sec_remain" },
	{ LINES_TIME, false, false, "%s/dur/dur_30sec_remain" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_charging" },
	{ LINES_GENERIC, true, true, "%s/dur/dur_hook_charging" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_sst" },
	{ LINES_GENERIC, true, true, "%s/dur/dur_hook_sst" },
	{ LINES_GENERIC, false, true, "%s/dur/dur_nitro" },
	{ LINES_GENERIC, true, true, "%s/dur/dur_hook_nitro" },
	{ LINES_FOLLOW, false, false, "%s/follow/dur_start_follow" },
	{ LINES_FOLLOW, false, false, "%s/follow/dur_failing_follow" },
	{ LINES_FOLLOW, false, false, "%s/follow/dur_keepup_follow" },
	{ LINES_FOLLOW, false, false, "%s/follow/end_lost_hook" },
	{ LINES_FOLLOW, false, true, "%s/follow/dur_generic_follow" },
	{ LINES_FOLLOW, false, false, "%s/follow/dur_welcome_back" },
	{ LINES_END, false, false, "%s/end/end_arrested" },
	{ LINES_END, true, false, "%s/end/end_hookwin_small" },
	{ LINES_END, true, false, "%s/end/end_hookwin_big" },
	{ LINES_END, true, false, "%s/end/end_hookwin_normal" },
	{ LINES_END, false, false, "%s/end/end_loose_bad" },
	{ LINES_END, false, false, "%s/end/end_loose_encourage" },
	{ LINES_END, false, false, "%s/end/end_win_multipleopponents" },
	{ LINES_END, false, false, "%s/end/end_win_singleopponent" },
	{ LINES_END, false, false, "%s/end/end_win_big" },
	{ LINES_END, false, false, "%s/end/end_win" },
};

static const char *const BreakNames[mcRaceSpeech::BREAK_COUNT] = {
	0,
	"%s/breakin/break_encourage",
	"%s/breakin/break_ahead",
	"%s/breakin/break_hook_ahead",
	"%s/breakin/break_cruise"
};

static const char *const StreetNames[3][mcRaceSpeech::STREET_COUNT] = {
	{ "%s_ped_male_hit", "%s_ped_male_near_miss", "%s_ambient_hit" },
	{ "%s_ped_female_hit", "%s_ped_female_near_miss", 0 },
	{ 0, 0, 0 },
};

static const char *const PoliceNames[2][mcRaceSpeech::POLICE_COUNT] = {
	{
		"%s_cop_entering_pursuit",
		"%s_cop_request_backup",
		"%s_cop_responding_to_call",
		"%s_cop_whacky",
		"%s_cop_warning",
		"%s_cop_loses_player",
		"%s_cop_barricade",
		"%s_cop_damage_out",
		"%s_cop_detain"
	},
	{
		"%s_heli_entering_pursuit",
		"%s_heli_request_backup",
		"%s_heli_responding_to_call",
		0,
		"%s_heli_warning",
		"%s_heli_loses_player",
		0,
		0,
		0
	},
};

// 0x005318C0
mcSpeechPair::mcSpeechPair()
{
	Playlists[0] = 0;
	Playlists[1] = 0;
	OfOpponent = false;
	Strict = false;
}

// 0x00531890
mcSpeechPair::~mcSpeechPair()
{
	delete Playlists[0];
	delete Playlists[1];
}

// 0x00531720
inline bool mcSpeechPair::HasPlaylist() const
{
	return Playlists[0] || Playlists[1];
}

// 0x00531740
void mcRaceSpeech::SetGroup(sndVolumeGroup *group)
{
	Group = group;
}

// 0x00531750
void mcRaceSpeech::Stop()
{
	if (Control) {
		Control->Stop();
		while (Control->HasStarted()) {
			Timer::Sleep(10);
			Control->Stop();
		}
	}
	Speaking = false;
}

// 0x005317A0
void mcRaceSpeech::FUN_005317a0()
{
	RaceOver = true;
}

// 0x005317B0
void mcRaceSpeech::PoliceResponds(bool)
{
	RespondLeft = true;
}

// 0x005317C0
void mcRaceSpeech::Pause()
{
	Paused = true;
}

// 0x005317D0
void mcRaceSpeech::Resume()
{
	Paused = false;
}

// Says something if the last line of this kind was more than delay seconds ago.
// 0x005317E0
bool mcRaceSpeech::Play(mcPlaylist *playlist, float delay, bool other, int index)
{
	if (Paused)
		return false;
	if (Quiet)
		return false;
	if (!playlist || !Control || Speaking || !((!other && SinceLine > delay) || (other && SinceOther > delay)))
		return false;

	if (index == -1)
		playlist->PlayRandom(Control, false);
	else
		playlist->Play(Control, index, false);
	Speaking = true;
	if (other)
		SinceOther = 0.0f;
	else
		SinceLine = 0.0f;
	return true;
}

// 0x005318E0
void mcSpeechPair::Load(const char *name, sndBank *bank, bool ofOpponent, bool strict)
{
	OfOpponent = ofOpponent;
	Strict = strict;
#line 1701
	Playlists[0] = NEW mcPlaylist;
	if (!Playlists[0]->Load(name)) {
		delete Playlists[0];
		Playlists[0] = 0;
	} else
		Playlists[0]->AddStreams(bank, false);

	char bikeName[256];
	formatf(bikeName, sizeof(bikeName), "%s_bike", name);
#line 1711
	Playlists[1] = NEW mcPlaylist;
	if (!Playlists[1]->Load(bikeName)) {
		delete Playlists[1];
		Playlists[1] = 0;
	} else
		Playlists[1]->AddStreams(bank, false);
}

// 0x005319E0
mcPlaylist *mcSpeechPair::GetPlaylist(bool bike)
{
	if (!bike || (!Playlists[1] && !Strict))
		return Playlists[0];
	return Playlists[1];
}

// Each line may be said count times.
// 0x00531A00
void mcSpeechPair::SetRepeats(int count)
{
	if (Playlists[0])
		Playlists[0]->SetPlays(Playlists[0]->GetCount() * count);
	if (Playlists[1])
		Playlists[1]->SetPlays(Playlists[1]->GetCount() * count);
}

// Reads the text files with the names of the lines for the next race.
// 0x00531A40
void mcRaceSpeech::LoadRace(sndBank *bank)
{
	Bank = bank;
	delete CameraIntro;
	CameraIntro = 0;
	delete Intro;
	Intro = 0;
	delete BurnoutLines;
	BurnoutLines = 0;
	delete WinLines;
	WinLines = 0;
	delete LoseLines;
	LoseLines = 0;

	bool isCareer = GameMode == MODE_CAREER && !CurrentRace.Unknown159;
#line 228
	Control = NEW sndControl;
	Control->SetGroup(Group);

	char name[256];
	int i, j, k;
	if (isCareer) {
#line 233
		CameraIntro = NEW mcPlaylist;
		Intro = NEW mcPlaylist;
		WinLines = NEW mcPlaylist;
		LoseLines = NEW mcPlaylist;
		mcRaceBase *race = RACEMGR->Race;
		int numOpponents = race->FUN_004857c0();
		if (race) {
			const char *raceName = CurrentRace.RaceName;
			if (CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN) {
				int cruise = CurrentRace.CruiseRaces[0];
				int follow = CurrentRace.FollowRaces[0];
				if (cruise >= 0)
					raceName = CityData[CurrentRace.City].RaceNames[cruise];
				else if (follow >= 0)
					raceName = CityData[CurrentRace.City].RaceNames[follow];
			}
			formatf(name, sizeof(name), "%s_precam", raceName);
			CameraIntro->Load(name);
			formatf(name, sizeof(name), "%s_pre", raceName);
			Intro->Load(name);
			Intro->AddStreams(Bank, false);
			formatf(name, sizeof(name), "%s_end_win", raceName);
			if (!WinLines->Load(name)) {
				delete WinLines;
				WinLines = 0;
			} else
				WinLines->AddStreams(Bank, false);
			formatf(name, sizeof(name), "%s_end_lose", raceName);
			if (!LoseLines->Load(name)) {
				delete LoseLines;
				LoseLines = 0;
			} else
				LoseLines->AddStreams(Bank, false);

			if (numOpponents) {
				if (CurrentRace.RaceType != mcRaceConfig::TYPE_HOOKMEN) {
					const char *hookman = race->FUN_004857f0(0);
					for (i = 0; i < MaxCheckpointsLeft; i++) {
#line 295
						CheckpointsLeft[i] = NEW mcPlaylist;
						formatf(name, sizeof(name), "%s/dur/dur_chk_left_%d", hookman, i);
						if (!CheckpointsLeft[i]->Load(name)) {
							delete CheckpointsLeft[i];
							CheckpointsLeft[i] = 0;
						} else
							CheckpointsLeft[i]->AddStreams(Bank, false);
#line 304
						HookCheckpointsLeft[i] = NEW mcPlaylist;
						formatf(name, sizeof(name), "%s/dur/dur_hook_chk_left_%d", hookman, i);
						if (!HookCheckpointsLeft[i]->Load(name)) {
							delete HookCheckpointsLeft[i];
							HookCheckpointsLeft[i] = 0;
						} else
							HookCheckpointsLeft[i]->AddStreams(Bank, false);
					}
				}

				bool isRoaming = CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN || CurrentRace.RaceType == mcRaceConfig::TYPE_CRUISE ||
					CurrentRace.RaceType == mcRaceConfig::TYPE_FOLLOW;
				bool hasLines[NUM_LINE_KINDS];
				hasLines[LINES_COPS] = race->RaceDurAudio[0];
				hasLines[LINES_CONDITIONS] = race->RaceDurAudio[1];
				hasLines[LINES_TRAFFIC] = race->RaceDurAudio[2];
				hasLines[LINES_CHECKPOINT] = race->RaceDurAudio[3] && !isRoaming;
				hasLines[LINES_TIME] = race->RaceDurAudio[4] && !isRoaming;
				hasLines[LINES_GENERIC] = race->RaceDurAudio[5];
				hasLines[LINES_UNKNOWN6] = race->RaceDurAudio[6] && !isRoaming;
				hasLines[LINES_FOLLOW] = isRoaming;
				hasLines[LINES_END] = true;

				Lines.SetCount(numOpponents);
				for (i = 0; i < numOpponents; i++) {
					const char *hookman = race->FUN_004857f0(i);
					if (!CameraIntro->GetCount() && !isRoaming) {
						if (race->RacePreAudio[4]) {
							formatf(name, sizeof(name), "%s/pre/pre_%s", hookman, RaceTypeNames[CurrentRace.RaceType]);
							CameraIntro->Load(name);
						}
						if (race->RacePreAudio[1]) {
							formatf(name, sizeof(name), "%s/pre/pre_%s_%s", hookman, CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
							CameraIntro->Load(name);
						}
						if (race->RacePreAudio[2]) {
							formatf(name, sizeof(name), "%s/pre/pre_traffic_%s", hookman, race->TrafficDensity >= HeavyTraffic ? "heavy" : "light");
							CameraIntro->Load(name);
						}
						if (race->RacePreAudio[3]) {
							formatf(name, sizeof(name), "%s/pre/pre_vehicle", hookman);
							CameraIntro->Load(name);
						}
						if (race->RacePreAudio[0]) {
							formatf(name, sizeof(name), "%s/pre/pre_cops", hookman);
							CameraIntro->Load(name);
						}
						if (race->RacePreAudio[5]) {
							formatf(name, sizeof(name), "%s/pre/pre_generic", hookman);
							CameraIntro->Load(name);
						}
					}
					if (!Intro->GetCount() && !isRoaming) {
#line 378
						BurnoutLines = NEW mcPlaylist[2];
						if (race->RacePreAudio[5]) {
							formatf(name, sizeof(name), "%s/pre/pre_burn", hookman);
							BurnoutLines[0].Load(name);
							BurnoutLines[0].AddStreams(Bank, false);
						}
						if (race->RacePreAudio[5]) {
							formatf(name, sizeof(name), "%s/pre/pre_hook_burn", hookman);
							BurnoutLines[1].Load(name);
							BurnoutLines[1].AddStreams(Bank, false);
						}
					}
#line 397
					Lines[i] = NEW mcSpeechPair[LINE_COUNT];
					for (j = 0; j < LINE_COUNT; j++) {
						if (LineInfo[j].Name && hasLines[LineInfo[j].Kind]) {
							formatf(name, sizeof(name), LineInfo[j].Name, hookman);
							Lines[i][j].Load(name, Bank, LineInfo[j].OfOpponent, LineInfo[j].Strict);
						}
					}
					formatf(name, sizeof(name), "%s/dur/dur_%s_%s", hookman, CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
					Lines[i][LINE_CONDITIONS].Load(name, Bank, false, true);
				}
			}

			if (CameraIntro->GetCount())
				CameraIntro->AddStreams(Bank, false);
			else {
				delete CameraIntro;
				CameraIntro = 0;
			}

			for (i = 0; i < BREAK_COUNT; i++)
				BreakLines[i] = 0;
			const char *breakinHookman = race->BreakinHookman;
			const char *hookman = race->FUN_004857f0(0);
			if (breakinHookman && (!hookman || stricmp(hookman, breakinHookman) != 0)) {
				for (i = 0; i < BREAK_COUNT; i++) {
					if (BreakNames[i] && (i != BREAK_CRUISE || CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN)) {
						formatf(name, sizeof(name), BreakNames[i], breakinHookman);
						if (!BreakLines[i])
#line 435
							BreakLines[i] = NEW mcPlaylist;
						BreakLines[i]->Load(name);
					}
				}
				if (numOpponents == 1) {
					formatf(name, sizeof(name), "%s/break/break_%s_warn", breakinHookman, race->FUN_004857f0(0));
					if (!BreakLines[BREAK_WARN])
#line 445
						BreakLines[BREAK_WARN] = NEW mcPlaylist;
					BreakLines[BREAK_WARN]->Load(name);
				}
			}
			for (i = 0; i < BREAK_COUNT; i++) {
				if (BreakLines[i] && BreakLines[i]->GetCount())
					BreakLines[i]->AddStreams(Bank, false);
				else {
					delete BreakLines[i];
					BreakLines[i] = 0;
				}
			}
		}
	}

	for (i = 0; i < 2; i++) {
		for (j = 0; j < POLICE_COUNT; j++) {
			if (PoliceNames[i][j]) {
				formatf(name, sizeof(name), PoliceNames[i][j], CurrentRace.GetCityName());
#line 472
				PoliceLines[i][j] = NEW mcPlaylist;
				if (!PoliceLines[i][j]->Load(name)) {
					delete PoliceLines[i][j];
					PoliceLines[i][j] = 0;
				} else
					PoliceLines[i][j]->AddStreams(Bank, false);
			} else
				PoliceLines[i][j] = 0;
		}
	}
	for (i = 0; i < 3; i++) {
		for (j = 0; j < STREET_COUNT; j++) {
			if (StreetNames[i][j]) {
				for (k = 0; k < 2; k++) {
					formatf(name, sizeof(name), StreetNames[i][j], CurrentRace.GetCityName());
					if (k == 1)
						strcat(name, "_quick");
#line 499
					StreetLines[i][j][k] = NEW mcPlaylist;
					if (!StreetLines[i][j][k]->Load(name)) {
						delete StreetLines[i][j][k];
						StreetLines[i][j][k] = 0;
					} else
						StreetLines[i][j][k]->AddStreams(Bank, false);
				}
			} else {
				StreetLines[i][j][0] = 0;
				StreetLines[i][j][1] = 0;
			}
		}
	}
}

// 0x005326E0
void mcRaceSpeech::UnloadRace()
{
	delete Control;
	Control = 0;
	AUDIOMGR->Update();

	delete CameraIntro;
	CameraIntro = 0;
	delete Intro;
	Intro = 0;
	delete[] BurnoutLines;
	BurnoutLines = 0;
	delete WinLines;
	WinLines = 0;
	delete LoseLines;
	LoseLines = 0;

	int i, j, k;
	for (i = 0; i < MaxCheckpointsLeft; i++) {
		delete CheckpointsLeft[i];
		delete HookCheckpointsLeft[i];
		CheckpointsLeft[i] = 0;
		HookCheckpointsLeft[i] = 0;
	}
	for (i = 0; i < Lines.GetCount(); i++)
		delete[] Lines[i];
	Lines.Resize(0);
	for (i = 0; i < BREAK_COUNT; i++) {
		delete BreakLines[i];
		BreakLines[i] = 0;
	}
	for (i = 0; i < 3; i++) {
		for (j = 0; j < STREET_COUNT; j++) {
			for (k = 0; k < 2; k++) {
				delete StreetLines[i][j][k];
				StreetLines[i][j][k] = 0;
			}
		}
	}
	for (i = 0; i < 2; i++) {
		for (j = 0; j < POLICE_COUNT; j++) {
			delete PoliceLines[i][j];
			PoliceLines[i][j] = 0;
		}
	}
	RaceOver = true;
	Paused = false;
	Quiet = false;
}

// 0x005328B0
void mcRaceSpeech::Reset(bool quiet)
{
	TrafficLeft = true;
	ConditionsLeft = true;
	SinceLine = 0.0f;
	SinceOther = 0.0f;
	Speaking = false;
	PlayerCheckpoints = 0;
	PlayerTime = 0.0f;
	OpponentCheckpoints = 0;
	OpponentTime = 0.0f;
	PlayerPlace = 0;
	OpponentPlace = 0;
	RaceOver = false;
	LastCheckpoint = false;
	RespondLeft = false;
	BackupLeft = false;

	if (CurrentRace.RaceType != 1 && Lines.GetCount()) {
		Opponent = 0;
		OpponentOnBike = OPPONENTMGR->Opponents[0].GetCar()->GetSim()->IsBike();
	} else {
		Opponent = -1;
		OpponentOnBike = false;
	}
	if (CurrentRace.Unknown159) {
		if (PLAYERMGR->IsValid(CurrentRace.Unknown15C))
			PlayerOnBike = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C)->GetCar()->GetSim()->IsBike();
		else
			PlayerOnBike = false;
	} else
		PlayerOnBike = PLAYERMGR->GetPlayer(0)->GetCar()->GetSim()->IsBike();
	Paused = false;
	Quiet = quiet;
	if (Control)
		Control->Stop();

	int i, j, k;
	for (i = 0; i < Lines.GetCount(); i++) {
		for (j = 0; j < LINE_COUNT; j++)
			Lines[i][j].SetRepeats(1);
	}
	for (i = 0; i < BREAK_COUNT; i++) {
		if (BreakLines[i])
			BreakLines[i]->SetPlays(BreakLines[i]->GetCount());
	}
	for (i = 0; i < 3; i++) {
		for (j = 0; j < STREET_COUNT; j++) {
			for (k = 0; k < 2; k++) {
				if (StreetLines[i][j][k])
					StreetLines[i][j][k]->SetPlays(StreetLines[i][j][k]->GetCount() * 2);
			}
		}
	}
	for (i = 0; i < 2; i++) {
		for (j = 0; j < POLICE_COUNT; j++) {
			if (PoliceLines[i][j])
				PoliceLines[i][j]->SetPlays(PoliceLines[i][j]->GetCount());
		}
	}
	if (Intro)
		Intro->SetPlays(1);
	if (BurnoutLines) {
		BurnoutLines[0].SetPlays(1);
		BurnoutLines[1].SetPlays(1);
	}
	if (LoseLines)
		LoseLines->SetPlays(1);
	if (WinLines)
		WinLines->SetPlays(1);
	if (CameraIntro)
		CameraIntro->SetPlays(1);
	FollowLines = 0;
}

// Starts the speech of the camera flight and returns how long it takes, from the size of the file.
// 0x00532AC0
float mcRaceSpeech::RaceIntro()
{
	if (CameraIntro && CameraIntro->GetCount()) {
		SinceLine = 10.0f;
		if (Quiet)
			Play(CameraIntro, 0.0f, false, CameraIntroIndex);
		else {
			Play(CameraIntro, 0.0f, false, -1);
			CameraIntroIndex = CameraIntro->GetCurrent();
		}
		char name[128];
		if (CameraIntro->GetCurrentName(name, sizeof(name))) {
			unsigned int start, size;
			strcat(name, ".mp3");
			if (sndStream::FindFile(name, &start, &size))
				return size * (1.0f / 5000.0f) + 0.5f;
		}
	}
	return 0.0f;
}

// 0x00532BB0
float mcRaceSpeech::RaceBrief()
{
	if (Intro && Intro->GetCount()) {
		SinceLine = 10.0f;
		if (Quiet)
			Play(Intro, 0.0f, false, IntroIndex);
		else {
			Play(Intro, 0.0f, false, -1);
			IntroIndex = Intro->GetCurrent();
		}
		char name[128];
		if (Intro->GetCurrentName(name, sizeof(name))) {
			unsigned int start, size;
			strcat(name, ".mp3");
			if (sndStream::FindFile(name, &start, &size))
				return size * (1.0f / 5000.0f) + 0.5f;
		}
	} else if (BurnoutLines) {
		bool burnout = BurnoutLines[0].GetCount() && PLAYERMGR->IsValid(0) && PLAYERMGR->GetPlayer(0)->GetCar()->GetSim()->Burnout > 0.5f;
		bool hook = BurnoutLines[1].GetCount() != 0;
		if ((burnout || hook) && !(LocalRandom.frand() > 0.1f)) {
			if (burnout && LocalRandom.frand() > 0.5f)
				Play(&BurnoutLines[0], 0.0f, false, -1);
			else
				Play(&BurnoutLines[1], 0.0f, false, -1);
		}
	}
	return 0.0f;
}

// 0x00532DA0
void mcRaceSpeech::PlayerMissedPed(int player, bool female)
{
	int quick = 0;
	float speed = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim()->GetSpeed();
	if (speed > 140.0f * MPH)
		return;
	if (speed > 85.0f * MPH)
		quick = 1;
	Play(StreetLines[female ? 1 : 0][STREET_PED_NEAR_MISS][quick], 2.0f, true, -1);
}

// 0x00532E20
void mcRaceSpeech::PoliceEntersPursuit(bool helicopter)
{
	Play(PoliceLines[helicopter ? 1 : 0][POLICE_ENTERING_PURSUIT], 8.0f, false, -1);
}

// 0x00532E50
void mcRaceSpeech::PoliceRequestsBackup(bool helicopter)
{
	int kind = helicopter ? 1 : 0;
	if (!Play(PoliceLines[kind][POLICE_REQUEST_BACKUP], 8.0f, false, -1)) {
		BackupLeft = true;
		BackupKind = kind;
	}
}

// 0x00532EA0
void mcRaceSpeech::PoliceLosesPlayer(bool helicopter)
{
	Play(PoliceLines[helicopter ? 1 : 0][POLICE_LOSES_PLAYER], 2.0f, false, -1);
}

// 0x00532ED0
void mcRaceSpeech::PoliceDetains()
{
	Play(PoliceLines[0][POLICE_DETAIN], 5.0f, false, -1);
}

// 0x00532EF0
void mcRaceSpeech::PoliceWarns(bool helicopter)
{
	Play(PoliceLines[helicopter ? 1 : 0][POLICE_WARNING], 4.0f, false, -1);
}

// The place and the time of the best player, the time of the winner, and the place of the first opponent.
// 0x00532F20
void mcRaceSpeech::GetResult(int *place, float *winnerTime, bool *arrested, float *playerTime, int *opponentPlace)
{
	*place = 1000;
	*playerTime = 0.0f;
	*winnerTime = 0.0f;
	*opponentPlace = 100;
	*arrested = false;

	mcRaceBase *race = RACEMGR->Race;
	if (race) {
		float times[20];
		int places[20];
		int count = RACERS->Count;
		int i;
		for (i = 0; i < count; i++) {
			if (race->Racers[i]->Finished && !race->Racers[i]->Arrested)
				times[i] = race->Racers[i]->Time;
			else
				times[i] = 999999.0f;
		}
		for (i = 0; i < count; i++) {
			places[i] = 0;
			for (int j = 0; j < count; j++) {
				if (times[j] <= times[i])
					places[i]++;
			}
		}
		for (i = 0; i < CurrentRace.NumPlayers; i++) {
			if (places[i] < *place) {
				*place = places[i];
				*playerTime = times[i];
			}
			if (race->Players[i].Arrested)
				*arrested = true;
		}
		for (i = 0; i < count; i++) {
			if (places[i] == 1)
				*winnerTime = times[i];
		}
		*opponentPlace = places[CurrentRace.NumPlayers];
	}
}

// 0x00533130
bool mcRaceSpeech::Say(mcSpeechPair *lines, float delay)
{
	if (!lines)
		return false;
	bool bike = lines->OfOpponent ? OpponentOnBike : PlayerOnBike;
	return Play(lines->GetPlaylist(bike), delay, false, -1);
}

// 0x00533180
mcRaceSpeech::mcRaceSpeech()
{
	Group = 0;
	Control = 0;
	CameraIntro = 0;
	Intro = 0;
	BurnoutLines = 0;
	WinLines = 0;
	LoseLines = 0;
	Bank = 0;
	TrafficLeft = true;
	ConditionsLeft = true;
	SinceLine = 0.0f;
	CameraIntroIndex = 0;
	IntroIndex = 0;
	int i, j;
	for (i = 0; i < MaxCheckpointsLeft; i++) {
		CheckpointsLeft[i] = 0;
		HookCheckpointsLeft[i] = 0;
	}
	for (i = 0; i < BREAK_COUNT; i++)
		BreakLines[i] = 0;
	for (i = 0; i < 3; i++) {
		for (j = 0; j < STREET_COUNT; j++) {
			StreetLines[i][j][0] = 0;
			StreetLines[i][j][1] = 0;
		}
	}
	for (i = 0; i < 2; i++) {
		for (j = 0; j < POLICE_COUNT; j++)
			PoliceLines[i][j] = 0;
	}
	Quiet = false;
	FollowLines = 0;
	Paused = true;
	RaceOver = true;
}

// 0x00533240
mcRaceSpeech::~mcRaceSpeech()
{
	UnloadRace();
}

// 0x00533270
void mcRaceSpeech::Update()
{
	if (!Control)
		return;

	if (Control->IsPlaying())
		Speaking = true;
	else {
		Speaking = false;
		SinceLine += datTimeManager::GetSeconds();
		SinceOther += datTimeManager::GetSeconds();
	}

	mcRaceMgr *raceMgr = RACEMGR;
	if (Paused || Quiet || !raceMgr)
		return;

	mcRaceBase *race = raceMgr->Race;
	if (BackupLeft && !Speaking) {
		if (Play(PoliceLines[BackupKind][POLICE_REQUEST_BACKUP], 4.0f, false, -1))
			BackupLeft = false;
	} else if (RespondLeft && !Speaking) {
		if (Play(PoliceLines[0][POLICE_RESPONDING], 1.0f, false, -1))
			RespondLeft = false;
	}

	if (race && !RaceOver && !LastCheckpoint && race->NumOpponents && Opponent >= 0) {
		mcRaceProgress *opponent = &race->Opponents[Opponent];
		if (opponent) {
			int opponentPlace = opponent->Place;
			int playerPlace = race->Players[0].Place;
			if (PlayerPlace == opponentPlace && OpponentPlace == playerPlace) {
				// They have just changed places.
				if (playerPlace > opponentPlace) {
					vehCarSim *sim = OPPONENTMGR->Opponents[Opponent].GetCar()->GetSim();
					carSSTurbo *turbo = sim->SSTurbo;
					carNitro *nitro = sim->Nitro;
					if (turbo && turbo->Active)
						Say(&Lines[Opponent][LINE_HOOK_SST], 5.0f);
					else if (nitro && nitro->Active)
						Say(&Lines[Opponent][LINE_HOOK_NITRO], 5.0f);
				} else if (playerPlace < opponentPlace) {
					int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
					if (PLAYERMGR->IsValid(player)) {
						vehCarSim *sim = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim();
						carSSTurbo *turbo = sim->SSTurbo;
						carNitro *nitro = sim->Nitro;
						if (turbo && turbo->Active)
							Say(&Lines[Opponent][LINE_SST], 5.0f);
						else if (nitro && nitro->Active)
							Say(&Lines[Opponent][LINE_NITRO], 5.0f);
					}
				}
			} else {
				int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
				if (PLAYERMGR->IsValid(player)) {
					carSSTurbo *turbo = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim()->SSTurbo;
					mcCar *car = OPPONENTMGR->Opponents[Opponent].GetCar();
					if (turbo) {
						if (turbo->Leader == car) {
							if (turbo->Charge > 0.5f)
								Say(&Lines[Opponent][LINE_CHARGING], 10.0f);
						} else if (turbo->Follower == car) {
							carSSTurbo *other = car->GetSim()->SSTurbo;
							if (other && other->Charge > 0.5f)
								Say(&Lines[Opponent][LINE_HOOK_CHARGING], 10.0f);
						}
					}
				}
			}
			PlayerPlace = playerPlace;
			OpponentPlace = opponentPlace;
		}

		if (FollowLines) {
			if (Speaking)
				return;
			if (SinceLine > 0.5f) {
				Say(FollowLines, 0.0f);
				FollowLines = 0;
			}
		}
	}

	if (!Speaking && SinceLine > GenericDelay && !RaceOver && !LastCheckpoint) {
		mcSpeechPair *lines = 0;
		if (Opponent >= 0) {
			if (TrafficLeft && !(LocalRandom.irand() & 4)) {
				if (race) {
					bool heavy = race->TrafficDensity >= HeavyTraffic;
					lines = &Lines[Opponent][LINE_TRAFFIC_LIGHT + heavy ? 1 : 0];
					if (!lines->HasPlaylist())
						lines = 0;
				}
				TrafficLeft = false;
			}
			if (!lines) {
				if (ConditionsLeft && Lines[Opponent][LINE_CONDITIONS].HasPlaylist() && (LocalRandom.irand() & 4) == 1) {
					lines = &Lines[Opponent][LINE_CONDITIONS];
					ConditionsLeft = false;
				} else if (Lines[Opponent][LINE_GENERIC_FOLLOW].HasPlaylist())
					lines = &Lines[Opponent][LINE_GENERIC_FOLLOW];
				else if (Lines[Opponent][LINE_GENERIC].HasPlaylist())
					lines = &Lines[Opponent][LINE_GENERIC];
			}
		} else if (BreakLines[BREAK_CRUISE] && SinceLine > CruiseDelay)
			Play(BreakLines[BREAK_CRUISE], 1.0f, false, -1);

		int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
		if (lines && lines->HasPlaylist())
			Say(lines, 1.0f);
		else {
			int car = CurrentRace.Players[player].Car;
			if (IsCopCar(car) && GenericDelay * 8.0f < SinceLine) {
				int random = LocalRandom.irand();
				mcPlaylist *playlist = 0;
				int line = random % 4;
				if (line != POLICE_WHACKY || (random & 7) == 6)
					playlist = PoliceLines[0][line];
				Play(playlist, 1.0f, false, -1);
			}
		}
	}
}

// 0x00533860
void mcRaceSpeech::PlayerCheckpoint(int player)
{
	mcRaceBase *race = RACEMGR->Race;
	if (Opponent >= 0 && race && race->NumOpponents) {
		mcRaceProgress *progress = &race->Players[player];
		mcRaceProgress *opponent = race->Opponents;
		int left = race->NumCheckpoints - progress->Checkpoints - 1;
		if (left == 0)
			LastCheckpoint = true;
		PlayerCheckpoints = progress->Checkpoints;
		PlayerTime = datTimeManager::GetElapsedTime();
		if (progress->Place > opponent->Place) {
			mcSpeechPair *lines;
			if (OpponentCheckpoints == PlayerCheckpoints) {
				float seconds = PlayerTime - OpponentTime;
				if (seconds < 1.0f)
					lines = &Lines[Opponent][LINE_HOOK_AHEAD];
				else if (seconds > 10.0f)
					lines = &Lines[Opponent][LINE_HOOK_WAY_AHEAD];
				else
					return;
			} else
				lines = &Lines[Opponent][LINE_HOOK_WAY_AHEAD];
			mcPlaylist *playlist = BreakLines[BREAK_HOOK_AHEAD];
			if (playlist && !(LocalRandom.irand() & 3))
				Play(playlist, 4.0f, false, -1);
			if (lines)
				Say(lines, 4.0f);
		} else if (left >= 0) {
			mcPlaylist *playlist = 0;
			if (left < MaxCheckpointsLeft && CheckpointsLeft[left])
				playlist = CheckpointsLeft[left];
			if (LocalRandom.frand() < 0.33f) {
				if (playlist && playlist->GetPlays())
					Play(playlist, 8.0f, false, -1);
				else
					Say(&Lines[Opponent][LINE_CHECKPOINT], 8.0f);
			}
		}
	}
}

// 0x00533A00
void mcRaceSpeech::OpponentCheckpoint(int opponent)
{
	if (opponent == Opponent && Lines.GetCount()) {
		mcRaceBase *race = RACEMGR->Race;
		if (race && !LastCheckpoint) {
			OpponentCheckpoints = race->Opponents[opponent].Checkpoints;
			OpponentTime = datTimeManager::GetElapsedTime();
			if (race->Opponents[opponent].Place > race->Players[0].Place) {
				mcSpeechPair *lines = 0;
				mcPlaylist *playlist;
				if (OpponentCheckpoints == PlayerCheckpoints) {
					float seconds = OpponentTime - PlayerTime;
					if (seconds < 1.0f)
						lines = &Lines[opponent][LINE_AHEAD];
					else if (seconds > 10.0f)
						lines = &Lines[opponent][LINE_WAY_AHEAD];
					playlist = BreakLines[BREAK_ENCOURAGE];
				} else {
					lines = &Lines[opponent][LINE_WAY_AHEAD];
					playlist = BreakLines[BREAK_AHEAD];
				}
				if (playlist && (!lines || !lines->HasPlaylist() || (LocalRandom.irand() & 3) == 1))
					Play(playlist, 5.0f, false, -1);
				if (lines)
					Say(lines, 5.0f);
			} else {
				int left = race->NumCheckpoints - race->Opponents[opponent].Checkpoints + 1;
				if (left >= 0 && left < MaxCheckpointsLeft && HookCheckpointsLeft[left])
					Play(HookCheckpointsLeft[left], 10.0f, false, -1);
				else
					Say(&Lines[opponent][LINE_HOOK_CHECKPOINT], 10.0f);
			}
		}
	}
}

// 0x00533B90
void mcRaceSpeech::PlayerDamaged(int)
{
	if (Lines.GetCount() && Opponent >= 0)
		Say(&Lines[Opponent][LINE_DAMAGE], 8.0f);
}

// 0x00533BC0
void mcRaceSpeech::OpponentDamaged(int opponent)
{
	if (Lines.GetCount() && opponent == Opponent && RACEMGR->Race)
		Say(&Lines[opponent][LINE_HOOK_DAMAGE], 8.0f);
}

// 0x00533C00
void mcRaceSpeech::PlayerHitOpponent(int, int opponent)
{
	if (Lines.GetCount() && opponent == Opponent)
		Say(&Lines[opponent][LINE_HIT_HOOK], 1.0f);
}

// 0x00533C40
void mcRaceSpeech::PlayerHitTraffic(int player)
{
	int random = LocalRandom.irand() & 3;
	int quick = 0;
	float speed = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim()->GetSpeed();
	if (speed > 100.0f * MPH)
		return;
	if (speed > 35.0f * MPH)
		quick = 1;
	if (random & 1)
		Play(StreetLines[0][STREET_AMBIENT_HIT][quick], 3.0f, true, -1);
	else if (Lines.GetCount() && Opponent >= 0)
		Say(&Lines[Opponent][LINE_HIT_AMBIENT], 3.0f);
}

// 0x00533D00
void mcRaceSpeech::OpponentHitTraffic(int opponent)
{
	if (Lines.GetCount() && opponent == Opponent && RACEMGR->Race)
		Say(&Lines[opponent][LINE_HOOK_HIT_AMBIENT], 3.0f);
}

// 0x00533D40
void mcRaceSpeech::PlayerHitPed(int player, bool female)
{
	int random = LocalRandom.irand() & 3;
	int quick = 0;
	float speed = PLAYERMGR->GetPlayer(player)->GetCar()->GetSim()->GetSpeed();
	if (speed > 140.0f * MPH)
		return;
	if (speed > 85.0f * MPH)
		quick = 1;
	if (random == 0 && Lines.GetCount() && Opponent >= 0)
		Say(&Lines[Opponent][LINE_HIT_PED], 3.0f);
	else
		Play(StreetLines[female ? 1 : 0][STREET_PED_HIT][quick], 0.5f, true, -1);
}

// 0x00533E10
void mcRaceSpeech::PlayerDamagedOut(int)
{
	if (Lines.GetCount() && Opponent >= 0)
		Say(&Lines[Opponent][LINE_DAMAGE_OUT], 1.0f);
}

// 0x00533E40
void mcRaceSpeech::OpponentDamagedOut(int opponent)
{
	if (Lines.GetCount()) {
		mcRaceBase *race = RACEMGR->Race;
		if (opponent == Opponent)
			Say(&Lines[opponent][LINE_HOOK_DAMAGE_OUT], 1.0f);
		else if (race && IsCopCar(race->OpponentInfo[opponent].Car))
			Play(PoliceLines[0][POLICE_DAMAGE_OUT], 1.0f, false, -1);
	}
}

// 0x00533EC0
void mcRaceSpeech::PlayerInAir(int)
{
	if (Lines.GetCount() && Opponent >= 0)
		Say(&Lines[Opponent][LINE_AIR], 3.0f);
}

// 0x00533EF0
void mcRaceSpeech::OpponentInAir(int opponent)
{
	if (Lines.GetCount() && opponent == Opponent)
		Say(&Lines[opponent][LINE_HOOK_AIR], 3.0f);
}

// 0x00533F20
void mcRaceSpeech::HelicopterFollows(int opponent)
{
	if (Lines.GetCount() && opponent == Opponent)
		Say(&Lines[opponent][LINE_CHOPPER], 4.0f);
}

// 0x00533F50
void mcRaceSpeech::PolicePlayer(int)
{
	if (Lines.GetCount() && Opponent >= 0)
		Say(&Lines[Opponent][LINE_COPS], 3.0f);
}

// 0x00533F80
void mcRaceSpeech::PoliceOpponent(int opponent)
{
	if (Lines.GetCount() && opponent == Opponent)
		Say(&Lines[opponent][LINE_HOOK_COPS], 3.0f);
}

// 0x00533FB0
void mcRaceSpeech::CountDown(int, int seconds)
{
	if (Lines.GetCount() && Opponent >= 0) {
		if (seconds == 5)
			Say(&Lines[Opponent][LINE_5_SECONDS], 1.0f);
		else if (seconds == 10)
			Say(&Lines[Opponent][LINE_10_SECONDS], 2.0f);
		else if (seconds == 20)
			Say(&Lines[Opponent][LINE_20_SECONDS], 3.0f);
		else if (seconds == 30)
			Say(&Lines[Opponent][LINE_30_SECONDS], 4.0f);
	}
}


// 0x00534060
void mcRaceSpeech::Follow(int, int opponent)
{
	if (opponent < Lines.GetCount()) {
		Opponent = opponent;
		OpponentOnBike = OPPONENTMGR->Opponents[opponent].GetCar()->GetSim()->IsBike();
		int race = CurrentRace.FollowRaces[opponent];
		mcSpeechPair *lines = 0;
		if (PROGRESSMGR->IsRaceBeaten(CurrentRace.City, race)) {
			lines = &Lines[opponent][LINE_WELCOME_BACK];
			if (!lines->HasPlaylist())
				lines = 0;
		}
		if (!lines)
			lines = &Lines[opponent][LINE_START_FOLLOW];
		FollowLines = lines;
		if (Say(lines, 0.0f))
			FollowLines = 0;
	}
}

// 0x00534110
void mcRaceSpeech::FollowFailing()
{
	if (Opponent >= 0) {
		RaceOver = false;
		Say(&Lines[Opponent][LINE_FAILING_FOLLOW], 2.0f);
	}
}

// 0x00534140
void mcRaceSpeech::FollowKeepUp()
{
	if (Opponent >= 0) {
		RaceOver = false;
		Say(&Lines[Opponent][LINE_KEEP_UP_FOLLOW], 1.0f);
	}
}

// 0x00534170
void mcRaceSpeech::PlayerWon()
{
	RaceOver = true;
	if (Opponent >= 0 && RACEMGR->Race) {
		if (WinLines)
			Play(WinLines, 0.0f, false, -1);
		else {
			mcSpeechPair *lines;
			if (OPPONENTMGR->NumCompetitors > 1)
				lines = &Lines[Opponent][LINE_WIN_MULTIPLE];
			else if (OPPONENTMGR->NumCompetitors)
				lines = &Lines[Opponent][LINE_WIN_SINGLE];
			else
				lines = &Lines[Opponent][LINE_WIN_BIG];
			if (lines)
				Say(lines, 0.0f);
		}
	}
}

// 0x005341F0
void mcRaceSpeech::LeaveRace()
{
	if (Opponent >= 0) {
		RaceOver = false;
		Say(&Lines[Opponent][LINE_LOST_HOOK], 0.0f);
		Opponent = -1;
	}
}

// 0x00534230
void mcRaceSpeech::OpponentWon()
{
	mcRaceBase *race = RACEMGR->Race;
	RaceOver = true;
	if (Opponent >= 0) {
		const char *name = race->FUN_004857f0(0);
		if (race && name) {
			bool arrested;
			int place = 100, opponentPlace;
			float winnerTime = 99999.0f, playerTime = 99999.0f;
			GetResult(&place, &winnerTime, &arrested, &playerTime, &opponentPlace);
			if (arrested)
				Say(&Lines[Opponent][LINE_ARRESTED], 0.0f);
			else if (LoseLines)
				Play(LoseLines, 0.0f, false, -1);
			else {
				mcSpeechPair *lines = 0;
				float seconds = playerTime - winnerTime;
				if (opponentPlace == 1) {
					if (seconds < 1.0f)
						lines = &Lines[Opponent][LINE_HOOK_WIN_SMALL];
					else if (seconds > 20.0f)
						lines = &Lines[Opponent][LINE_HOOK_WIN_BIG];
					if (!lines || !lines->HasPlaylist())
						lines = &Lines[Opponent][LINE_HOOK_WIN];
				} else if (seconds > 40.0f)
					lines = &Lines[Opponent][LINE_LOSE_BAD];
				Say(lines, 0.0f);
			}
		}
	}
}

// 0x005343A0
void mcRaceSpeech::PlayerFinished()
{
	if (Opponent >= 0) {
		bool arrested;
		int place, opponentPlace;
		float winnerTime, playerTime;
		GetResult(&place, &winnerTime, &arrested, &playerTime, &opponentPlace);
		if (!arrested && place > 1 && place > opponentPlace && Lines[Opponent][LINE_LOSE_ENCOURAGE].HasPlaylist())
			Say(&Lines[Opponent][LINE_LOSE_ENCOURAGE], 0.5f);
	}
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcRaceSpeech::RaceStart()
{
}
