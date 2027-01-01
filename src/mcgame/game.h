// The names mcGame, loadTransition and the names of its values are in the exe; Execute and Update are from the community list or
// a message. The other names are ours.
#ifndef MCGAME_GAME_H
#define MCGAME_GAME_H

#include "core/new.h"
#include "data/fileio.h"
#include "mcgame/mcdata.h"
#include "vector/vector4.h"

class loadTransition : public parFileIO {
public:
	loadTransition();
	virtual ~loadTransition() {}

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName();
	virtual const char *GetDirName() { return "tune/city"; }

	bool Restart;                                        // +0x0C
	Vector4 FilterColor;                                 // +0x10
	float FadeTime1;                                     // +0x20
	float FadeTime2;                                     // +0x24
	float Alpha1;                                        // +0x28
	float Alpha2;                                        // +0x2C
};

// The legal screen was shown.
extern bool DisclaimerShown;

// The fade after a race is loaded.
extern bool TransitionActive;
extern bool TransitionStarting;

class mcGame;
extern mcGame *GAME;

class mcGame : public datBase {
public:
	mcGame();
	virtual ~mcGame();

	static mcGame *Create();
	static void Destroy();

	void Init();
	void Execute();
	void Update();
	void Draw();
	void Reset(bool replay);
	void Start();
	void BeginFrame();
	void EndFrame();

#line 66 "e:\\source\\mc2\\mc2\\src\\mcgame\\game.h"
	void CreateTransition() { Transition = NEW loadTransition; }
	void DestroyTransition() { delete Transition; }

	static void StartTransition()
	{
		TransitionStarting = true;
		if (NextRace.RaceName[0])
			GAME->Transition->SetName(NextRace.RaceName);
		GAME->Transition->Load();
		TransitionActive = true;
	}

	loadTransition *Transition;                          // +0x04
	bool PausePending;                                   // +0x08

private:
	// In frames.
	static int FrameCount;
	static int TransitionStart;
};

#endif
