// The class name, ProbeCard, Update and GetTheMostRecentlyPlayedSavegame are in messages of the exe or in the community list, the file
// name is memcard.c. The other names are ours.
#ifndef MCGAME_MEMCARD_H
#define MCGAME_MEMCARD_H

#include "data/base.h"
#include "data/timer.h"
#include "mcgame/options.h"
#include "mcgame/progressmanager.h"

#include <string.h>

class Stream;

// Loads and saves the games of the player. On the consoles they are on memory cards.
class mcMemCard : public datBase {
public:
	enum { MaxSaves = 12, MaxName = 33, MaxPlayerName = 9 };
	enum { SAVE_VERSION = 13 };

	enum {
		ERROR_NONE = 0,
		ERROR_FAILED = -9,
		ERROR_EXISTS = -15
	};

	typedef void (datBase::*Callback)(int result);

	struct Date {
		unsigned char Second;
		unsigned char Minute;
		unsigned char Hour;
		unsigned char Day;
		unsigned char Month;
		unsigned short Year;                             // +0x06
	};

	// A line in the menu.
	struct Entry {
		Entry &operator=(const Entry &entry);

		char Name[MaxName];                              // +0x00, of the file
		char PlayerName[MaxPlayerName];                  // +0x21
		Date Saved;                                      // +0x2A
		int Unknown34;                                   // +0x34
		int Unknown38;                                   // +0x38
		bool Valid;                                      // +0x3C
	};

	mcMemCard();
	virtual ~mcMemCard();

	static mcMemCard *Create();
	static void Destroy();

	void SetCallback(datBase *user, Callback callback);
	bool GetResult(int &result);

	bool ProbeCard(int slot);
	int GetFreeSpace();
	Entry *GetEntries(int &count);
	bool ListSaves(int, int);
	int GetTheMostRecentlyPlayedSavegame();
	void SetName(const char *name);
	const char *GetName() const { return Name; }
	bool HasName() const { return Name[0] != 0; }
	void ClearName() { Name[0] = 0; }
	bool NeedsSave();

	// These begin something that Update does.
	bool CreateSave();
	bool Save(int, int, int, int, int);
	bool LoadRaces(int);

	bool Load(int);

	// For the cards of the consoles. Here both do nothing: false, merged with others at 0x004BD000.
	bool Format();
	bool Unknown4BD000();
	bool Unknown4BB570();                                // true, merged with others at 0x004BB570. Perhaps whether there is a card

	void Update();

private:
	// How much of a file to use.
	enum { FILE_ALL = 1, FILE_ENTRY = 3 };

	enum {
		STATE_IDLE = 0,
		STATE_CREATE = 10,
		STATE_SAVE = 100,
		STATE_SAVE_AGAIN = 120,
		STATE_LOAD_RACES = 130
	};

	struct SaveData {
		short Version;                                   // +0x000
		mcOptionsData Options;                           // +0x004
		mcProgressData Progress;                         // +0x200
	};

	bool Disabled();
	bool ReadAll(Stream *stream);
	bool ReadEntry(Stream *stream);
	bool Write(Stream *stream);
	bool WriteFile(const char *name, int what);
	bool ReadFile(const char *name, int what);
	unsigned int GetSeconds(const Date &date);
	void Clear();
	void AddFile(const char *name);
	void FindFiles();
	static void FileFound(const char *name, bool isFolder, void *data);

	void DoCreate(int &result);
	void DoSave(int &result);
	void DoSaveAgain(int &result);
	void DoLoadRaces(int &result);

	int State;                                           // +0x0004
	int Result;                                          // +0x0008
	bool Finished;                                       // +0x000C, Result is new
	SaveData Saves[MaxSaves];                            // +0x0010
	bool Valid[MaxSaves];                                // +0x1AB0
	int Unknown1ABC;
	SaveData Current;                                    // +0x1AC0
	char Name[MaxName];                                  // +0x1CF8
	datBase *User;                                 // +0x1D1C
	Callback UserCallback;                               // +0x1D20
	Entry *Entries;                                      // +0x1D24
	int Unknown1D28;
	int NumEntries;                                      // +0x1D2C
	int NumRead;                                         // +0x1D30, both count while the files are read
	int NumFound;                                        // +0x1D34
	wchar_t NewPlayerName[32];                           // +0x1D38
	Timer SaveTime;                                      // +0x1D78
	bool Saved;                                          // +0x1D7C
};

extern mcMemCard *MEMCARD;

#endif
