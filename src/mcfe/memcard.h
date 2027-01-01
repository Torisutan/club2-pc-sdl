// The file name (memcard.c), the class name, MsgFadeDuration and AccessWarningMinDuration are in the exe. The other names are ours.
#ifndef MCFE_MEMCARD_H
#define MCFE_MEMCARD_H

#include "mcfe/hub.h"
#include "mcgame/memcard.h"
#include "mcui/group.h"

class mcFeMemCardWidgets;

// Reads and writes the saved games, and says what it does. What is left to do is on a stack. The texts are for the memory cards of the
// consoles.
class mcFeMemCard : public mcUiGroup {
public:
	// What the player can answer, also for the user of this class.
	enum {
		ResultCancelled = -9,
		ResultExists = -15,
		ResultTitleScreen = -0x1000D,
		ResultForward = -0x1000E             // go on without a card
	};

	mcFeMemCard(const char *name, int priority);
	~mcFeMemCard();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeMemCard"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeMemCard", name)) return true; return mcUiGroup::IsClass(name); }

	void SetCallback(datBase *user, mcMemCard::Callback callback);
	bool IsBusy();
	void NewGame();                                      // forgets the progress
	void ShowOptions();                                  // after they have changed
	mcMemCard *GetCard() const { return Card; }

	// Empty here. From the places that call them they begin and end the watch for a new card.
	void Unknown4069C0(bool);                            // one of many at 0x004069C0
	void Unknown5C3560();                                // one of many at 0x005C3560

	// With showWarning a text says that the card is in use.
	void Probe(bool alone);
	void List(bool showWarning);
	void Create(bool showWarning);
	void Save(bool showWarning);
	void Load(const char *name, bool showWarning);
	void Load(int index, bool showWarning);

	// These fill the list of the saved games.
	void ShowSaves();
	void ShowNoValidCard();
	void ShowNoCard();
	void ShowNoSpace();

	static bool Exists;

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { ActionNone, ActionProbe, ActionUnknown2, ActionCreate, ActionSave, ActionLoad, ActionList, ActionFormat };
	enum { AnswerRetry = 1, AnswerCancel, AnswerFormat, AnswerShowSaves, AnswerForward, AnswerTitleScreen, AnswerExists };
	enum { WarningRead, WarningWrite, WarningAccess, WarningFormat };
	// In each pair the first one begins something and the second one waits for it.
	enum State {
		StateMessage,                        // waits for the answer of the player
		StateProbe, StateProbing,
		StateUnknown3, StateUnknown4, StateUnknown5,
		StateOpenWarning, StateOpeningWarning,
		StateCloseWarning, StateClosingWarning,
		StateCreate, StateCreating,
		StateSave, StateSaving,
		StateLoad, StateLoading, StateLoadingRaces,
		StateList, StateListing,
		StateFormat, StateFormatting
	};

	// How far an animation is that takes length seconds and is over at the time end.
	float GetProgress(float end, float length);
	void ShowWarning(int warning);
	void HideWarning();
	void OpenWarning(int warning);
	void CloseWarning();
	void UpdateWarning();
	void UpdatePerimeter();

	void SetState(State state);
	void Reset(bool keepWarning);
	void Format();
	void Repeat(int action);

	// These return true when it goes on with the next state at once.
	bool UpdateProbe();
	bool UpdateUnknown3();
	bool UpdateCreate();
	bool UpdateList();
	bool UpdateSave();
	bool UpdateLoad();
	bool UpdateFormat();
	bool UpdateOpenWarning();
	bool UpdateCloseWarning();
	void UpdateStates();

	bool ShowError(int action, int result);              // true if there is no question for the player
	void CardFinished(int result);

	datRef<mcFeMemCardWidgets> Items;    // +0x60
	std::vector<State> States;           // +0x64
	int Unknown74;
	int Action;                          // +0x78
	int SecondAction;                    // +0x7C, one for a problem with the first
	mcMemCard *Card;                     // +0x80
	mcMemCard::Entry *Entries;           // +0x84, as they are in the list
	int NumEntries;                      // +0x88
	datBase *User;                       // +0x8C
	mcMemCard::Callback Callback;        // +0x90
	float MsgFadeDuration;               // +0x94
	float AccessWarningMinDuration;      // +0x98
	sndControl *Sound;                   // +0x9C
	bool UnknownA0;
	int Result;                          // +0xA4
	float FadeEnd;                       // +0xA8
	bool Shown;                          // +0xAC
	float WarningEnd;                    // +0xB0
	int Warning;                         // +0xB4
};

inline uiRef<mcFeMemCard> mcFEHub::GetMemCard() const { return Widgets->MemCard; }

#endif
