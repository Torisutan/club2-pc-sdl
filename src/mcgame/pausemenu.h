// The file name is pausemenu.cpp, and DoResetRace is in a message of the exe. The other names are ours. Many of the methods are named after the
// menu items that call them.
#ifndef MCGAME_PAUSEMENU_H
#define MCGAME_PAUSEMENU_H

#include "data/base.h"

class mcPopup;
class sndControl;

class mcPauseMenu : public datBase {
public:
	enum { NumCars = 32, ColorsPerCar = 4, MaxVolume = 10 };

	mcPauseMenu();
	virtual ~mcPauseMenu();

	static mcPauseMenu *Create();
	static void Destroy();

	void Open(const char *title);                        // while a replay runs, and after the race
	void OpenPause(int player);
	void OpenControllerLost(int player);
	void OpenDisconnected(int reason);
	void Close();
	void CloseAllBut(mcPopup *popup);                    // popup may be 0
	int GetPlayer();                                     // who paused the game, or -1
	bool IsOpen();
	void Reset();
	void RestoreHuds();                                  // hides those that the players have switched off

	bool RaceWon;                                        // +0x04
	int Car[2];                                          // +0x08, chosen in the menu, for the two players of a split screen
	int OldCar[2];                                       // +0x10
	int Paint[2];                                        // +0x18
	int OldPaint[2];                                     // +0x20
	int Device;                                          // +0x28, of InputDevices
	int ControllerConfig;                                // +0x2C
	int EffectsVolume;                                   // +0x30, the volumes go from 0 to MaxVolume
	int EngineVolume;                                    // +0x34
	int SpeechVolume;                                    // +0x38
	int MusicVolume;                                     // +0x3C
	int Speakers;                                        // +0x40
	int Playlist;                                        // +0x44
	sndControl *Counter;                                 // +0x48, plays when a volume changes
	mcPopup *Popup;                                      // +0x4C, the menu itself
	mcPopup *CarPopup;                                   // +0x50, and the question that follows a new controller configuration
	mcPopup *OptionsPopup;                               // +0x54, for the controller that is lost as well
	mcPopup *ConfirmPopup;                               // +0x58
	int Action;                                          // +0x5C, what the player is asked to confirm
	bool ControllerLost;                                 // +0x60, the pause button does nothing while the game is paused
	bool Disconnected;                                   // +0x61
	bool Unknown62;                                      // +0x62, never set. The menu would have the title of the finished race.
	bool CanResume;                                      // +0x63, with the pause button
	unsigned char CarColors[NumCars][ColorsPerCar];      // +0x64, from index.carpal. The first is 0 for a car with one color.
	unsigned char UnlockedCar;                           // +0xE4, the first car that the race unlocked, or 0

private:
	enum { ACTION_NONE, ACTION_NEXT_RACE, ACTION_RESTART, ACTION_FRONT_END, ACTION_RACE_EDITOR, ACTION_QUIT };
	enum { CHANGED_CONTROLLER = 1, CHANGED_CAR, CHANGED_COLOR };

	void CloseCarPopup();
	void CloseOptionsPopup();
	void ClosePopup(mcPopup *popup);

	void OpenOptions(int item);
	void OpenAudioOptions(int item);
	void OpenCarMenu(int item);
	void AskRestart(int change);
	void Reopen();
	void BackToPauseMenu();
	void CloseCarMenu();
	void CloseOptions();
	void AcceptOptions();
	void ApplyDevice();

	void ChangePlaylist(int delta);
	void ChangeSong(int delta);
	void ChangeEffectsVolume(int delta);
	void ChangeMusicVolume(int delta);
	void ChangeSpeechVolume(int delta);
	void ChangeEngineVolume(int delta);
	void ChangeDevice(int delta);
	void ToggleHud(int);
	void ToggleCinematicCamera(int);
	void ChangeCar(int delta);
	void ChangePaint(int delta, void *);
	void ChangeSecondPaint(int delta, void *);

	void Continue();
	void ContinueReplay();
	void RestartReplay();
	void ContinueCareer();
	void ContinueCareerNewCar();
	void ContinueDisconnected();
	void StartCruise();
	void RestartWithNewCar();
	void RestartWithNewConfig();
	void DoResetRace();
	void StartNextRace();
	void InstantReplay();
	void KillRace();
	void KillConditions();
	void KillAmbients();
	void KillCity();
	void PlayMovie();
	void ExitToFrontEnd();
	void ExitToRaceEditor();
	void Quit();

	bool HasAction() const
	{
		return Action == ACTION_NEXT_RACE || Action == ACTION_RESTART || Action == ACTION_FRONT_END || Action == ACTION_RACE_EDITOR || Action == ACTION_QUIT;
	}
	void Confirm(int action);
	void AcceptConfirm();
	void CancelConfirm();
	void CloseConfirm();
};

extern mcPauseMenu *PAUSEMENU;

#endif
