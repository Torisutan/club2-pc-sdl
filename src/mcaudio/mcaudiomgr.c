#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/citywalla.h"
#include "mcaudio/mcmusic.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcaudio/racespeech.h"
#include "agesnd/system.h"
#include "core/new.h"
#include "data/args.h"
#include "data/timemgr.h"
#include "mcai/manager.h"
#include "mcgame/caraudio.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "snd_control/bank.h"
#include "snd_control/control3d.h"
#include "snd_control/sound.h"

#include <string.h>


mcAudioMgr *AUDIOMGR;                                    // 0x006CE2E4

// 0x0052AA90
void mcAudioMgr::Destroy()
{
	delete AUDIOMGR;
	AUDIOMGR = 0;
}

// 0x0052B6F0
void mcAudioMgr::Create(bool enabled)
{
	AUDIOMGR = NEW mcAudioMgr(enabled);
}

// 0x0052AAB0
mcAudioMgr::mcAudioMgr(bool enabled) : sndManager(enabled, true, 0x60000)
{
	Music = 0;
	Speech = 0;
	Walla = 0;
	ReverbVolume = 0.0f;
	ReverbType = 4;
	ReverbFeedback = 0;
	ReverbDelay = 0;
	NextReverbVolume = 0.0f;
	ReverbPriority = 0.0f;
	NextReverbType = 4;
	NextReverbDelay = 0;
	ReverbChanges = 0;
	InsideReverb = 0.3f;
	InsideReverbType = 4;
	InFrontEnd = false;
	Minimized = false;
	PausedByWindow = false;
	PausedByGame = false;

	PauseGroup = mcVolumeGroup::Create(false, "Pause", mcVolumeGroup::NoOption, false);
	WallaGroup = mcVolumeGroup::Create(true, "CityWalla", mcVolumeGroup::Effects, false);
	TrafficGroup = mcVolumeGroup::Create(true, "Traffic", mcVolumeGroup::Effects, false);
	AmbientGroup = mcVolumeGroup::Create(true, "Ambient Effects", mcVolumeGroup::Effects, false);
	HudGroup = mcVolumeGroup::Create(true, "Hud And Checkpoints", mcVolumeGroup::Effects, false);
	ImpactGroup = mcVolumeGroup::Create(true, "Impacts", mcVolumeGroup::Effects, false);
	CarImpactGroup = mcVolumeGroup::Create(true, "Car Impacts", mcVolumeGroup::Effects, false);
	OpponentCarGroup = mcVolumeGroup::Create(true, "Opponent Car", mcVolumeGroup::Effects, false);
	PlayerCarGroup = mcVolumeGroup::Create(true, "Player Car", mcVolumeGroup::Engine, false);
	SpeechGroup = mcVolumeGroup::Create(true, "Speech", mcVolumeGroup::Speech, false);
	MusicGroup = mcVolumeGroup::Create(true, "Music", mcVolumeGroup::Music, true);
	sndVolumeGroup::First->parFileIO::Load();

	RaceBank = 0;
	TunnelReverb = 0.0f;
	WorldFade = 1.0f;

	if (!datArgParser::Get("nomusic")) {
		Music = NEW mcMusic;
		Music->SetGroup(MusicGroup);
	}
	if (!datArgParser::Get("nospeech")) {
		Speech = NEW mcRaceSpeech;
		Speech->SetGroup(SpeechGroup);
	}

	BANKMGR->Reserve(29);
	if (IsEnabled()) {
		Speakers = mcOptions::Stereo;
		SetOutputMode(32);
		BANKMGR->Load("surfaces", sndBank::Samples, true, false);
		BANKMGR->Load("hud", sndBank::Samples, true, false);
		snd3DControl::SetDopplerFactor(0.1f);
	}
}

// 0x0052AE00
mcAudioMgr::~mcAudioMgr()
{
	BANKMGR->Unload("racestreams");
	if (IsEnabled()) {
		BANKMGR->Unload("hud");
		BANKMGR->Unload("surfaces");
	}
	delete Music;
	PlayerCarGroup->Release();
	OpponentCarGroup->Release();
	TrafficGroup->Release();
	WallaGroup->Release();
	MusicGroup->Release();
	ImpactGroup->Release();
	CarImpactGroup->Release();
	AmbientGroup->Release();
	HudGroup->Release();
	SpeechGroup->Release();
	PauseGroup->Release();
}

// 0x0052AEF0
void mcAudioMgr::Reset(bool quiet)
{
	RaceOver = false;
	InReplay = false;
	FadeMusic = false;
	if (Music)
		Music->Reset();
	if (Speech)
		Speech->Reset(quiet);
	if (Walla)
		Walla->Reset();
}

// 0x0052AF40
void mcAudioMgr::StopAll()
{
	if (Music)
		Music->Stop();
	sndManager::StopAll();
}

// 0x0052AF60
void mcAudioMgr::LoadCity()
{
	if (!CurrentRace.Unknown159 && !datArgParser::Get("nowalla")) {
		Walla = NEW mcCityWalla;
	}
}

// 0x0052BBE0
void mcAudioMgr::UnloadCity()
{
	delete Walla;
	Walla = 0;
}

// 0x0052AFB0
void mcAudioMgr::LoadBanks()
{
	RaceBank = BANKMGR->Add("racestreams", sndBank::Streams);
}

// 0x0052BC10
void mcAudioMgr::LoadRace()
{
	if (InFrontEnd)
		StopFrontEnd();

	sndBank *bank = BANKMGR->Find("surfaces");
	if (bank)
		bank->AddUser(true);
	bank = BANKMGR->Find("hud");
	if (bank)
		bank->AddUser(true);

	if (Music)
		Music->LoadRace();
	if (Speech && RaceBank)
		Speech->LoadRace(RaceBank);
	if (Walla && RaceBank)
		Walla->LoadRace(RaceBank);
}

// 0x0052AFD0
void mcAudioMgr::UnloadRace()
{
	sndBank *bank = BANKMGR->Find("hud");
	if (bank)
		bank->RemoveUser();
	bank = BANKMGR->Find("surfaces");
	if (bank)
		bank->RemoveUser();

	if (Walla)
		Walla->UnloadRace();
	if (Music)
		Music->UnloadRace();
	if (Speech)
		Speech->UnloadRace();
	if (RaceBank)
		BANKMGR->Unload("racestreams");
	RaceBank = 0;
	BANKMGR->DebugCheckForBankHoles();
}

// 0x0052B060
void mcAudioMgr::PauseSound()
{
	sndManager::Pause();
	if (Speech)
		Speech->Pause();
}

// 0x0052B080
void mcAudioMgr::ResumeSound()
{
	sndManager::Resume();
	if (Speech)
		Speech->Resume();
}

// 0x0052BC90
void mcAudioMgr::Pause()
{
	if (!PausedByWindow)
		PauseSound();
	PausedByGame = true;
}

// 0x0052BCB0
void mcAudioMgr::Resume()
{
	if (!PausedByWindow)
		ResumeSound();
	PausedByGame = false;
}

// 0x0052B0A0
void mcAudioMgr::PlayerWon()
{
	if (Music)
		Music->PlayerWon();
	if (Speech)
		Speech->PlayerWon();
}

// 0x0052B0C0
void mcAudioMgr::LeaveRace()
{
	if (Speech)
		Speech->LeaveRace();
	if (Music)
		Music->LeaveRace();
}

// 0x0052B0E0
void mcAudioMgr::OpponentWon()
{
	if (Music)
		Music->OpponentWon();
	if (Speech)
		Speech->OpponentWon();
}

// 0x0052B100
float mcAudioMgr::RaceIntro()
{
	if (Music)
		Music->RaceIntro();
	if (Speech)
		return Speech->RaceIntro();
	return 0.0f;
}

// 0x0052B130
float mcAudioMgr::RaceBrief()
{
	if (Speech)
		return Speech->RaceBrief();
	return 0.0f;
}

// 0x0052B150
void mcAudioMgr::StartRaceMusic()
{
	if (Music)
		Music->StartRaceMusic();
}

// 0x0052B160
void mcAudioMgr::RaceStart()
{
	RaceOver = false;
	InReplay = false;
	FadeMusic = false;
	if (Music)
		Music->RaceStart();
	if (Speech)
		Speech->RaceStart();
}

// 0x0052B1A0
void mcAudioMgr::RaceDone()
{
	if (!RaceOver) {
		RaceOver = true;
		if (Music)
			Music->RaceDone();
		if (Speech)
			Speech->PlayerFinished();
	}
}

// 0x0052B1D0
void mcAudioMgr::StartReplay()
{
	mcVolumeGroup::PauseMusic();
	InReplay = true;
	FadeMusic = true;
	if (Speech)
		Speech->Pause();
}

// 0x0052B200
void mcAudioMgr::StopSpeech()
{
	if (Speech)
		Speech->Stop();
}

// 0x0052B210
void mcAudioMgr::PlayerCheckpoint(int player)
{
	if (Music)
		Music->PlayerCheckpoint();
	if (Speech)
		Speech->PlayerCheckpoint(player);
}

// 0x0052B230
void mcAudioMgr::OpponentCheckpoint(int opponent)
{
	if (Speech)
		Speech->OpponentCheckpoint(opponent);
}

// 0x0052B240
void mcAudioMgr::FUN_0052b240(int opponent)
{
	if (Speech)
		Speech->PlayerDamaged(opponent);
}

// 0x0052B250
void mcAudioMgr::FUN_0052b250(int opponent)
{
	if (Speech)
		Speech->OpponentDamaged(opponent);
}

// 0x0052B260
void mcAudioMgr::FUN_0052b260(int opponent)
{
	if (Speech)
		Speech->PlayerInAir(opponent);
}

// 0x0052B270
void mcAudioMgr::FUN_0052b270(int opponent)
{
	if (Speech)
		Speech->OpponentInAir(opponent);
}

// 0x0052B280
void mcAudioMgr::FUN_0052b280(int opponent)
{
	if (Speech)
		Speech->HelicopterFollows(opponent);
}

// 0x0052B290
void mcAudioMgr::FUN_0052b290(int opponent)
{
	if (Speech)
		Speech->PolicePlayer(opponent);
}

// 0x0052B2A0
void mcAudioMgr::FUN_0052b2a0(int opponent)
{
	if (Speech)
		Speech->PoliceOpponent(opponent);
}

// 0x0052B2B0
void mcAudioMgr::FUN_0052b2b0(int opponent)
{
	if (Speech)
		Speech->PlayerDamagedOut(opponent);
}

// 0x0052B2C0
void mcAudioMgr::FUN_0052b2c0(int opponent)
{
	if (Speech)
		Speech->OpponentDamagedOut(opponent);
}

// 0x0052B2D0
void mcAudioMgr::CountDown(int player, int seconds)
{
	if (Speech)
		Speech->CountDown(player, seconds);
}

// 0x0052B2E0
void mcAudioMgr::FUN_0052b2e0(int player, int opponent)
{
	if (Speech)
		Speech->PlayerHitOpponent(player, opponent);
}

// 0x0052B2F0
void mcAudioMgr::FUN_0052b2f0(int player)
{
	if (Speech)
		Speech->PlayerHitTraffic(player);
}

// 0x0052B300
void mcAudioMgr::FUN_0052b300(int opponent)
{
	if (Speech)
		Speech->OpponentHitTraffic(opponent);
}

// 0x0052B310
void mcAudioMgr::FUN_0052b310(int player, bool police)
{
	if (Speech)
		Speech->PlayerHitPed(player, police);
}

// 0x0052B320
void mcAudioMgr::FUN_0052b320(int player, bool police)
{
	if (Speech)
		Speech->PlayerMissedPed(player, police);
}

// 0x0052B330
void mcAudioMgr::Follow(int player, int opponent)
{
	if (Speech)
		Speech->Follow(player, opponent);
	if (Music)
		Music->Follow(opponent);
}

// 0x0052B360
void mcAudioMgr::FUN_0052b360()
{
	if (Speech)
		Speech->FollowFailing();
}

// 0x0052B370
void mcAudioMgr::FUN_0052b370()
{
	if (Speech)
		Speech->FollowKeepUp();
}

// 0x0052B380
void mcAudioMgr::FUN_0052b380()
{
	if (Speech)
		Speech->FUN_005317a0();
}

// 0x0052B390
void mcAudioMgr::FUN_0052b390(bool on)
{
	if (Speech)
		Speech->PoliceRequestsBackup(on);
}

// 0x0052B3A0
void mcAudioMgr::FUN_0052b3a0(bool on)
{
	if (Speech)
		Speech->PoliceResponds(on);
}

// 0x0052B3B0
void mcAudioMgr::FUN_0052b3b0(bool on)
{
	if (Speech)
		Speech->PoliceEntersPursuit(on);
}

// 0x0052B3C0
void mcAudioMgr::FUN_0052b3c0(bool on)
{
	if (Speech)
		Speech->PoliceLosesPlayer(on);
}

// 0x0052B3D0
void mcAudioMgr::FUN_0052b3d0()
{
	if (Speech)
		Speech->PoliceDetains();
}

// 0x0052B3E0
void mcAudioMgr::FUN_0052b3e0(bool on)
{
	if (Speech)
		Speech->PoliceWarns(on);
}

// 0x0052B3F0
void mcAudioMgr::NextSong()
{
	if (Music)
		Music->NextSong(true);
}

// 0x0052B400
void mcAudioMgr::PreviousSong()
{
	if (Music)
		Music->PreviousSong(true);
}

// 0x0052B410
void mcAudioMgr::StartFrontEnd()
{
	InReplay = false;
	FadeMusic = false;
	PausedByGame = false;
	MusicGroup->SetFade(1.0f);
	if (InFrontEnd) {
		Music->FadeFrontEnd(false);
	} else {
		InFrontEnd = true;
		if (Music)
			Music->StartFrontEnd(false, false);
		Update();
	}
}

// 0x0052B460
void mcAudioMgr::StopFrontEnd()
{
	if (InFrontEnd) {
		if (Music)
			Music->StopFrontEnd();
		InFrontEnd = false;
	}
}

// 0x0052B480
void mcAudioMgr::StartRaceEditor()
{
	InReplay = false;
	FadeMusic = false;
	MusicGroup->SetFade(1.0f);
	if (InFrontEnd) {
		Music->FadeFrontEnd(true);
	} else {
		InFrontEnd = true;
		if (Music)
			Music->StartFrontEnd(false, true);
		Update();
	}
}

// 0x0052B4D0
void mcAudioMgr::StopMovie()
{
	if (InFrontEnd) {
		Music->StopMovie();
		Update();
	}
}

// 0x0052B4F0
void mcAudioMgr::SetReverb(float priority, float volume, int type, int feedback, int delay)
{
	if (ReverbPriority <= priority) {
		ReverbPriority = priority;
		ReverbChanges = 0;
		if (ReverbVolume != volume) {
			ReverbChanges = VolumeChanged;
			NextReverbVolume = volume;
		}
		if (type != -1 && ReverbType != type) {
			ReverbChanges |= TypeChanged;
			NextReverbType = type;
		}
		if (feedback != -1 && ReverbFeedback != feedback) {
			ReverbChanges |= FeedbackChanged;
			NextReverbFeedback = feedback;
		}
		if (delay != -1 && ReverbDelay != delay) {
			ReverbChanges |= DelayChanged;
			NextReverbDelay = delay;
		}
	}
}

// 0x0052B580
void mcAudioMgr::AddSequence(const char *name, int unknown)
{
	if (strncmp(name, "Sequence:", 9))
		return;

	char bankName[64];
	strncpy(bankName, name + 9, sizeof(bankName) - 1);
	bankName[sizeof(bankName) - 1] = 0;
	if (!BANKMGR)
		return;

	sndBank *bank = BANKMGR->Find(bankName);
	if (!bank) {
		char *end = &bankName[strlen(bankName) - 1];
		while (*end >= '0' && *end <= '9')
			end--;
		end++;
		if (*end) {
			*end = 0;
			bank = BANKMGR->Find(bankName);
		}
		if (!bank)
			bank = BANKMGR->Add(bankName, sndBank::Sequences);
	}
	if (bank && !BANKMGR->FindSound(name))
		bank->AddSequence(name + 9, bankName, unknown);
}

// 0x0052B670
void mcAudioMgr::RemoveSequence(const char *name)
{
	if (strncmp(name, "Sequence:", 9))
		return;
	sndSoundSong *song = (sndSoundSong *)BANKMGR->FindSound(name);
	if (song && song->Bank)
		BANKMGR->Unload(song->Bank->GetName());
}

// 0x0052B6E0
void mcAudioMgr::MinimizeWindow()
{
	Minimized = true;
}

// 0x0052BCD0
void mcAudioMgr::StartMovie()
{
	InReplay = false;
	FadeMusic = false;
	if (InFrontEnd)
		Music->PauseFrontEnd();
	StopReverb();
	Update();
	StopReverb();
}

// 0x0052B750
void mcAudioMgr::Update()
{
	if (Minimized) {
		if (!PausedByWindow && !PausedByGame)
			PauseSound();
		PausedByWindow = true;
	} else if (PausedByWindow) {
		if (!PausedByGame)
			ResumeSound();
		PausedByWindow = false;
	}
	Minimized = false;

	mcVolumeGroup::UpdateOptions();
	sndManager::Update();
	if (PCOptions.AudioDriverChanged) {
		SetDevice(0, PCOptions.GetAudioDriver());
		PCOptions.AudioDriverChanged = false;
	}

	if (Options.Speakers != Speakers) {
		Speakers = Options.Speakers;
		int mode;
		switch (Speakers) {
		case mcOptions::Mono:
			mode = 31;
			break;
		case mcOptions::Stereo:
			mode = 32;
			break;
		case mcOptions::Surround:
			mode = 34;
			break;
		case mcOptions::FourSpeakers:
			mode = 33;
			break;
		default:
			mode = 30;
			break;
		}
		SetOutputMode(mode);
	}

	if (ReverbChanges && IsEnabled()) {
		if (ReverbChanges & (TypeChanged | FeedbackChanged | DelayChanged)) {
			if (ReverbChanges & TypeChanged)
				ReverbType = NextReverbType;
			if (ReverbChanges & FeedbackChanged)
				ReverbFeedback = NextReverbFeedback;
			if (ReverbChanges & DelayChanged)
				ReverbDelay = NextReverbDelay;
			sndSystem::SetReverbType(0, ReverbType, ReverbDelay, ReverbFeedback);
		}
		if (ReverbChanges & VolumeChanged) {
			ReverbVolume = NextReverbVolume;
			sndControl::SetReverbVolume(NextReverbVolume);
		}
		ReverbChanges = 0;
	}
	ReverbPriority = 0.0f;

	float reverb = 0.0f;
	if (PLAYERMGR && PLAYERMGR->GetNumPlayers()) {
		int player = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
		if (PLAYERMGR->IsValid(player)) {
			if (PLAYERMGR->GetPlayer(player)->GetCar()->GetAudio()->IsInTunnel()) {
				reverb = InsideReverb;
				if (TunnelReverb < 0.1f)
					reverb += 0.4f;
			}

			int nearCars = 0;
			const Vector3 &camera = PLAYERMGR->GetPlayer(player)->GetCamera()->GetMatrix().d;
			int i;
			for (i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
				if (OPPONENTMGR->GetOpponent(i)->GetMatrix().d.Dist2(camera) < 900.0f)
					nearCars++;
			}
			for (i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
				if (i != player && PLAYERMGR->IsValid(i) && PLAYERMGR->GetPlayer(i)->GetMatrix().d.Dist2(camera) < 900.0f)
					nearCars++;
			}
			if (nearCars > 4)
				nearCars = 4;
			OpponentCarGroup->SetFade(1.0f - nearCars * 0.23f);

			WorldFade += ((PLAYERMGR->GetPlayer(player)->GetCar()->GetAudio()->IsMuffled() ? 0.25f : 1.0f) - WorldFade) * 0.05f;
			if (WallaGroup)
				WallaGroup->SetFade(WorldFade);
			if (TrafficGroup)
				TrafficGroup->SetFade(WorldFade);
		}
	}

	if (InReplay) {
		if (FadeMusic) {
			float fade = MusicGroup->Fade;
			fade -= datTimeManager::GetUnwarpedSeconds() * 0.1666f;
			if (fade > 0.0f)
				MusicGroup->SetFade(fade);
		}
	} else if (Speech && Speech->IsSpeaking()) {
		MusicGroup->SetFade(0.7f);
	} else {
		MusicGroup->SetFade(1.0f);
	}

	if (reverb < TunnelReverb)
		TunnelReverb += (reverb - TunnelReverb) * 0.1f;
	else
		TunnelReverb = reverb;
	if (TunnelReverb > 0.05f)
		SetReverb(2.0f, TunnelReverb, InsideReverbType, -1, -1);

	if (PlayerCarGroup)
		PlayerCarGroup->SetReverb(reverb);
	if (CarImpactGroup)
		CarImpactGroup->SetReverb(reverb);
	if (ImpactGroup)
		ImpactGroup->SetReverb(reverb);
	if (TrafficGroup)
		TrafficGroup->SetReverb(reverb);

	if (Speech)
		Speech->Update();
	if (Walla)
		Walla->Update();
	if (Music)
		Music->Update();
}

// LINK merged what follows with functions of other files.
// 0x004069C0
void mcAudioMgr::PlayerArrested(int)
{
}
