// Names are ours, except the file name.
#ifndef MCAUDIO_MCAUDIOMGR_H
#define MCAUDIO_MCAUDIOMGR_H

#include "snd_control/control.h"
#include "snd_control/manager.h"

class mcCityWalla;
class mcMusic;
class mcRaceSpeech;
class mcVolumeGroup;
class sndBank;

// All sound of the game: the volume groups, the reverb of the player's surroundings, the music, the speech and the crowd.
class mcAudioMgr : public sndManager {
public:
	mcAudioMgr(bool enabled);
	~mcAudioMgr();

	static void Create(bool enabled);
	static void Destroy();

	virtual void Pause();
	virtual void Resume();
	virtual void StopAll();
	virtual void Update();

	void LoadCity();
	void UnloadCity();
	void LoadBanks();
	void LoadRace();
	void UnloadRace();
	void Reset(bool quiet);
	void MinimizeWindow();

	void StartFrontEnd();
	void StopFrontEnd();
	void StartRaceEditor();
	void StopMovie();
	void StartMovie();

	void SetReverb(float priority, float volume, int type, int feedback, int delay);

	void AddSequence(const char *name, int unknown);
	void RemoveSequence(const char *name);

	float RaceIntro();
	float RaceBrief();
	void StartRaceMusic();
	void RaceStart();
	void RaceDone();
	void PlayerWon();
	void OpponentWon();
	void LeaveRace();
	void StartReplay();
	void StopSpeech();
	void PlayerCheckpoint(int player);
	void OpponentCheckpoint(int opponent);
	void NextSong();
	void PreviousSong();
	void Follow(int, int opponent);

	// These pass the event on to the speech.
	void FUN_0052b240(int opponent);
	void FUN_0052b250(int opponent);
	void FUN_0052b260(int opponent);
	void FUN_0052b270(int opponent);
	void FUN_0052b280(int opponent);
	void FUN_0052b290(int opponent);
	void FUN_0052b2a0(int opponent);
	void FUN_0052b2b0(int opponent);
	void FUN_0052b2c0(int opponent);
	void CountDown(int player, int seconds);
	void PlayerArrested(int player);     // empty, merged with others at 0x004069C0
	void FUN_0052b2e0(int, int opponent);
	void FUN_0052b2f0(int player);
	void FUN_0052b300(int opponent);
	void FUN_0052b310(int player, bool);
	void FUN_0052b320(int player, bool);
	void FUN_0052b360();
	void FUN_0052b370();
	void FUN_0052b380();
	void FUN_0052b390(bool);
	void FUN_0052b3a0(bool);
	void FUN_0052b3b0(bool);
	void FUN_0052b3c0(bool);
	void FUN_0052b3d0();
	void FUN_0052b3e0(bool);

	mcMusic *Music;                      // +0x18
	mcRaceSpeech *Speech;                // +0x1C
	mcCityWalla *Walla;                  // +0x20
	mcVolumeGroup *MusicGroup;           // +0x24
	mcVolumeGroup *PlayerCarGroup;       // +0x28
	mcVolumeGroup *OpponentCarGroup;     // +0x2C
	mcVolumeGroup *TrafficGroup;         // +0x30
	mcVolumeGroup *WallaGroup;           // +0x34
	mcVolumeGroup *ImpactGroup;          // +0x38
	mcVolumeGroup *CarImpactGroup;       // +0x3C
	mcVolumeGroup *AmbientGroup;         // +0x40
	mcVolumeGroup *HudGroup;             // +0x44
	mcVolumeGroup *SpeechGroup;          // +0x48
	mcVolumeGroup *PauseGroup;           // +0x4C, still heard while the game is paused
	bool InFrontEnd;                     // +0x50
	bool Minimized;                      // +0x51, the window, in this frame
	bool PausedByWindow;                 // +0x52
	bool PausedByGame;                   // +0x53
	sndBank *RaceBank;                   // +0x54
	int Speakers;                        // +0x58
	float TunnelReverb;                  // +0x5C
	float ReverbVolume;                  // +0x60
	int ReverbType;                      // +0x64
	int ReverbFeedback;                  // +0x68
	int ReverbDelay;                     // +0x6C
	float NextReverbVolume;              // +0x70
	float ReverbPriority;                // +0x74, of what set it in this frame
	int NextReverbType;                  // +0x78
	int NextReverbFeedback;              // +0x7C
	int NextReverbDelay;                 // +0x80
	int ReverbChanges;                   // +0x84
	float InsideReverb;                  // +0x88
	int InsideReverbType;                // +0x8C
	float WorldFade;                     // +0x90
	bool RaceOver;                       // +0x94
	bool InReplay;                       // +0x95
	bool FadeMusic;                      // +0x96

private:
	void PauseSound();
	void ResumeSound();
	void StopReverb()
	{
		TunnelReverb = 0.0f;
		SetReverb(100.0f, 0.01f, -1, -1, -1);
		sndControl::SetReverbVolume(0.01f);
	}

	enum { VolumeChanged = 1, TypeChanged = 2, FeedbackChanged = 4, DelayChanged = 8 };
};

extern mcAudioMgr *AUDIOMGR;

#endif
