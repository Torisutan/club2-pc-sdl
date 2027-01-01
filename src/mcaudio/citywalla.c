#include "mcaudio/citywalla.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "mcai/railnetwork.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcmusic.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mclevel/level.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"


#define MPH 0.44704f	// in m/s

#define MinSpeed (40.0f * MPH)
#define MaxSpeed (140.0f * MPH)
#define MinVolume 0.25f

// 0x00534440
void mcCityWalla::Stop()
{
	if (Control)
		Control->Stop();
}

// 0x00534450
void mcCityWalla::UnloadRace()
{
	delete Control;
	Control = 0;
}

// 0x00534470
void mcCityWalla::Reset()
{
	Stop();
	Hood = -1;
	Unknown10 = 1.5f;
}

// 0x00534490
void mcCityWalla::LoadRace(sndBank *bank)
{
#line 76
	Control = NEW sndControl;
	Control->SetGroup(AUDIOMGR->WallaGroup);
	for (int i = 0; i < Playlists.GetCount(); i++) {
		if (Playlists[i])
			Playlists[i]->AddStreams(bank, false);
	}
	Hood = -1;
	Unknown10 = 1.5f;
}

// The faster the player drives, the quieter the crowd is.
// 0x00534510
void mcCityWalla::Update()
{
	if (Control) {
		float volume = 1.0f;
		int index = CurrentRace.Unknown159 ? CurrentRace.Unknown15C : 0;
		mcPlayer *player = PLAYERMGR->GetPlayer(index);
		float speed = player->GetVelocity().Mag();
		if (speed > MinSpeed) {
			if (speed < MaxSpeed)
				volume = 1.0f - (speed - MinSpeed) * ((1.0f - MinVolume) / (MaxSpeed - MinSpeed));
			else
				volume = MinVolume;
		}
		int rail = aiRailNetwork::Get()->FindRail(player->GetMatrix().d);
		if (rail >= 0) {
			int hood = aiRailNetwork::Get()->GetRoad(aiRailNetwork::Get()->GetRail(rail)->Road)->Hood;
			if (hood != Hood) {
				if (Unknown10 > 2.0f || Hood < 0) {
					Unknown10 = 0.0f;
					Hood = hood;
					Control->Stop();
					if (Playlists[hood])
						Playlists[hood]->PlayRandom(Control, false);
				} else
					Unknown10 += datTimeManager::GetSeconds();
			} else {
				Unknown10 = 0.0f;
				if (Playlists[Hood] && !Control->IsPlaying())
					Playlists[Hood]->PlayRandom(Control, false);
			}
		}
		if (Control)
			Control->SetVolume(volume);
	}
}

// 0x00534690
mcCityWalla::mcCityWalla()
{
	Control = 0;
	Playlists.SetCount(LEVEL->NumHoods);
	for (int i = 0; i < LEVEL->NumHoods; i++) {
		char name[64];
		formatf(name, sizeof(name), "hood/%s", LEVEL->Hoods[i].Name);
#line 34
		Playlists[i] = NEW mcPlaylist;
		if (!Playlists[i]->Load(name)) {
			delete Playlists[i];
			Playlists[i] = 0;
		}
	}
	Unknown10 = 0.0f;
	Hood = -1;
}

// 0x00534770
mcCityWalla::~mcCityWalla()
{
	for (int i = 0; i < Playlists.GetCount(); i++) {
		delete Playlists[i];
		Playlists[i] = 0;
	}
	delete Control;
	BANKMGR->Unload("walla");
}
