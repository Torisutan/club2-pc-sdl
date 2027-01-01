#include "mcgame/memcard.h"

#include "core/file.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/unicode.h"
#include "input/memcard.h"
#include "mcgame/userdata.h"
#include "mcraceed/raceeditor.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

#include <new>
#include <stdio.h>
#include <string.h>


mcMemCard *MEMCARD;

// 0x00405760
bool EndsWith(const char *string, const char *end)
{
	int length = strlen(string);
	int endLength = strlen(end);
	return length > endLength && !strcmp(string + length - endLength, end);
}

// 0x004057E0
mcMemCard::~mcMemCard()
{
	delete[] Entries;
}

// 0x00405800
void mcMemCard::Destroy()
{
	delete MEMCARD;
	MEMCARD = 0;
}

// 0x00405820
void mcMemCard::SetCallback(datBase *user, Callback callback)
{
	User = user;
	UserCallback = callback;
}

// 0x00405840
bool mcMemCard::GetResult(int &result)
{
	if (State == STATE_IDLE && Finished == true) {
		Finished = false;
		result = Result;
		return true;
	}
	return false;
}

// 0x00405870
bool mcMemCard::ProbeCard(int slot)
{
	if (State != STATE_IDLE) {
		Warningf("ProbeCard: failed - already another operation in progress");
		return false;
	}
	Result = ERROR_NONE;
	Finished = true;
	return true;
}

// 0x004058A0
int mcMemCard::GetFreeSpace()
{
	return 0xFFFF;
}

// 0x004058B0
mcMemCard::Entry *mcMemCard::GetEntries(int &count)
{
	count = NumEntries;
	return Entries;
}

inline bool mcMemCard::Disabled()
{
	if (datArgParser::Get("nosave")) {
		Finished = true;
		Result = ERROR_NONE;
		return true;
	}
	return false;
}

// 0x004058D0
bool mcMemCard::Save(int, int, int, int, int)
{
	if (Disabled())
		return false;
	SaveTime.Reset();
	Saved = false;
	State = STATE_SAVE;
	return true;
}

// 0x00405920
bool mcMemCard::ReadAll(Stream *stream)
{
	int size = stream->Read(&Current.Version, sizeof(Current.Version));
	size += stream->Read(&Current.Options, sizeof(Current.Options));
	size += stream->Read(&Current.Progress, sizeof(Current.Progress));
	size += stream->Read(&EditorRaces.Cities, sizeof(EditorRaces.Cities));
	size += stream->Read(&EditorRaces.RaceSize, sizeof(EditorRaces.RaceSize));
	size += stream->Read(&EditorRaces.Initialized, sizeof(EditorRaces.Initialized));
	size += stream->Read(EditorRaces.Races, sizeof(EditorRaces.Races));
	return size == stream->Size() ? true : false;
}

// 0x004059C0
bool mcMemCard::ReadEntry(Stream *stream)
{
	mcEditorRaces races;
	int size = stream->Read(&Saves[NumRead].Version, sizeof(Saves[NumRead].Version));
	size += stream->Read(&Saves[NumRead].Options, sizeof(Saves[NumRead].Options));
	size += stream->Read(&Saves[NumRead].Progress, sizeof(Saves[NumRead].Progress));
	size += stream->Read(&races.Cities, sizeof(races.Cities));
	size += stream->Read(&races.RaceSize, sizeof(races.RaceSize));
	size += stream->Read(&races.Initialized, sizeof(races.Initialized));
	size += stream->Read(races.Races, sizeof(races.Races));
	return size == stream->Size() ? true : false;
}

// 0x00405A90
bool mcMemCard::Write(Stream *stream)
{
	if (!stream)
		return false;
	stream->Write(&Current.Version, sizeof(Current.Version));
	stream->Write(&Current.Options, sizeof(Current.Options));
	stream->Write(&Current.Progress, sizeof(Current.Progress));
	stream->Write(&EditorRaces.Cities, sizeof(EditorRaces.Cities));
	stream->Write(&EditorRaces.RaceSize, sizeof(EditorRaces.RaceSize));
	stream->Write(&EditorRaces.Initialized, sizeof(EditorRaces.Initialized));
	stream->Write(EditorRaces.Races, sizeof(EditorRaces.Races));
	return true;
}

// 0x00405B20
bool mcMemCard::LoadRaces(int)
{
	if (Disabled())
		return false;
	State = STATE_LOAD_RACES;
	return true;
}

// 0x00405B60
void mcMemCard::DoLoadRaces(int &result)
{
	char name[64];
	sprintf(name, "%s", Name);
	result = ERROR_NONE;
	LoadEditorRaces();
	State = STATE_IDLE;
}

// 0x00405BA0
void mcMemCard::SetName(const char *name)
{
	formatf(Name, MaxName, "%s", name);
}

// 0x00405BC0
bool mcMemCard::CreateSave()
{
	if (Disabled())
		return false;
	State = STATE_CREATE;
	return true;
}

// Only good to compare dates.
// 0x00405BF0
unsigned int mcMemCard::GetSeconds(const Date &date)
{
	return (((((date.Year * 12 + date.Month) * 31) + date.Day) * 24 + date.Hour) * 60 + date.Minute) * 60 + date.Second;
}

// 0x00405C30
bool mcMemCard::NeedsSave()
{
	return Options.Changed || PROGRESSMGR->Changed;
}

// 0x00405C50
void mcMemCard::Clear()
{
	for (int i = 0; i < MaxSaves; i++)
		Valid[i] = false;
	NumEntries = 0;
}

// 0x00405C70
mcMemCard::Entry &mcMemCard::Entry::operator=(const Entry &entry)
{
	strcpy(Name, entry.Name);
	strcpy(PlayerName, entry.PlayerName);
	Saved = entry.Saved;
	Unknown34 = entry.Unknown34;
	Unknown38 = entry.Unknown38;
	Valid = entry.Valid;
	return *this;
}

// 0x00405CC0
mcMemCard::mcMemCard() : State(STATE_IDLE), User(0), UserCallback(0)
{
#line 1879
	Entries = NEW Entry[MaxSaves + 1];
	NumEntries = 0;
	NumRead = 0;
	NumFound = 0;
	Name[0] = 0;
	Unknown1D28 = -1;
}

// 0x00405D80
mcMemCard *mcMemCard::Create()
{
#line 1904
	MEMCARD = NEW mcMemCard;
	return MEMCARD;
}

// 0x00405DB0
bool mcMemCard::WriteFile(const char *name, int what)
{
	Timer timer;
	char path[datAssetManager::MaxPath];
	GetUserdataFolder(path, sizeof(path));
	ASSETP->PushFolder(path);
	Stream *stream = ASSETP->Create("", name, "sav", false);
	ASSETP->PopFolder();
	if (!stream)
		return false;
	if (what == FILE_ALL)
		Write(stream);
	stream->Close();
	Displayf("%s - %1.5f secs to save.", name, timer.Time());
	return true;
}

// 0x00405E80
bool mcMemCard::ReadFile(const char *name, int what)
{
	bool ok = false;
	Timer timer;
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	char path[datAssetManager::MaxPath];
	GetUserdataFolder(path, sizeof(path));
	ASSETP->PushFolder(path);
	Stream *stream = ASSETP->Open("", name, "sav", false, true);
	if (what == FILE_ALL)
		ok = ReadAll(stream);
	else if (what == FILE_ENTRY)
		ok = ReadEntry(stream);
	stream->Close();
	CurrentFileMethods = methods;
	ASSETP->PopFolder();
	Displayf("%s - %1.5f secs to load.", name, timer.Time());
	return ok;
}


// 0x00405F70
void mcMemCard::AddFile(const char *name)
{
	int index = NumFound;
	if (index < MaxSaves && name && !EndsWith(name, "editor")) {
		if (ReadFile(name, FILE_ENTRY)) {
			if (Saves[NumRead].Version == SAVE_VERSION) {
				Valid[index] = true;
				formatf(Entries[index].Name, MaxName, "%s", name);
				formatf(Entries[index].PlayerName, MaxPlayerName, "%s", Saves[index].Options.PlayerName);
				Entries[index].Unknown34 = Saves[NumRead].Progress.NextCity;
				Entries[index].Unknown38 = Saves[NumRead].Progress.CountBeatenRaces();
				Entries[index].Valid = true;
			} else {
				Valid[index] = false;
				formatf(Entries[index].Name, MaxName, "%s", name);
				formatf(Entries[index].PlayerName, MaxPlayerName, "%s", Saves[index].Options.PlayerName);
				Entries[index].Valid = false;
			}
		} else {
			Valid[index] = false;
			formatf(Entries[index].Name, MaxName, "%s", name);
			formatf(Entries[index].PlayerName, MaxPlayerName, "%s", Saves[index].Options.PlayerName);
			Entries[index].Valid = false;
		}
		NumFound++;
		NumRead++;
	}
}

// 0x00406110
void mcMemCard::DoSave(int &result)
{
	if (!Saved) {
		mcProgressData &progress = PROGRESSMGR->GetData(true);
		Current.Version = SAVE_VERSION;
		Current.Options.Copy(Options);
		Current.Progress = progress;
		char name[64];
		sprintf(name, "%s", Name);
		result = WriteFile(name, FILE_ALL) ? ERROR_NONE : ERROR_FAILED;
		Options.SetChanged(false);
		PROGRESSMGR->Changed = false;
		Saved = true;
	} else if (SaveTime.Time() >= 1.0f) {
		State = STATE_IDLE;
	}
}

// 0x00406200
bool mcMemCard::Load(int)
{
	if (Disabled())
		return false;
	char name[64];
	sprintf(name, "%s", Name);
	if (ReadFile(name, FILE_ALL)) {
		PROGRESSMGR->GetData(false) = Current.Progress;
		Options.Copy(Current.Options);
		PROGRESSMGR->ForgetRace();
		Finished = true;
		Result = ERROR_NONE;
		return true;
	}
	return false;
}

// 0x004062B0
void mcMemCard::DoSaveAgain(int &result)
{
	if (!Saved) {
		char name[64];
		sprintf(name, "%s", Name);
		ASSETP->Exists("", name, "sav");
		Result = WriteFile(name, FILE_ALL) ? ERROR_NONE : ERROR_FAILED;
		Saved = true;
	} else if (SaveTime.Time() >= 1.0f) {
		State = STATE_IDLE;
	}
}


// 0x00406360
void mcMemCard::DoCreate(int &result)
{
	mcProgressData &progress = PROGRESSMGR->GetData(true);
	Current.Version = SAVE_VERSION;
	Current.Options.Copy(Options);
	Current.Progress = progress;
	char name[64];
	sprintf(name, "%s", Current.Options.PlayerName);
	for (int i = 0; i < NumEntries; i++) {
		if (!stricmp(Entries[i].PlayerName, Current.Options.PlayerName)) {
			result = ERROR_EXISTS;
			State = STATE_IDLE;
			return;
		}
	}
	if (WriteFile(name, FILE_ALL)) {
		SetName(name);
		result = ERROR_NONE;
	} else {
		result = ERROR_FAILED;
	}
	State = STATE_IDLE;
}

// 0x00406460
int mcMemCard::GetTheMostRecentlyPlayedSavegame()
{
	unsigned int newest = 0;
	int index = -1;
	if (NumEntries <= 0)
		return -1;
	for (int i = 0; i < NumEntries; i++) {
		if (Entries[i].Valid) {
			unsigned int seconds = GetSeconds(Entries[i].Saved);
			if (seconds > newest) {
				index = i;
				newest = seconds;
			}
		}
	}
	if (index >= 0)
		Displayf("mcMemCard::GetTheMostRecentlyPlayedSavegame: %d: %s", index, Entries[index].Name);
	else
		Displayf("mcMemCard::GetTheMostRecentlyPlayedSavegame: no valid savegame");
	return index;
}

// 0x00406510
void mcMemCard::Update()
{
	int state = State;
	int result = ERROR_NONE;
	switch (State) {
	case STATE_IDLE:
		FUN_00604360(&result);
		break;
	case STATE_CREATE:
		DoCreate(result);
		break;
	case STATE_SAVE:
		DoSave(result);
		break;
	case STATE_SAVE_AGAIN:
		DoSaveAgain(result);
		break;
	case STATE_LOAD_RACES:
		DoLoadRaces(result);
		break;
	default:
		Quitf("mcMemCard::Update(): unsupported state: %d", state);
		break;
	}
	if (state != STATE_IDLE && State == STATE_IDLE) {
		Result = result;
		Finished = true;
		if (UserCallback && User)
			(User->*UserCallback)(result);
	}
}

// 0x00406660
void mcMemCard::FileFound(const char *name, bool isFolder, void *data)
{
	if (isFolder)
		return;
	char copy[64];
	strncpy(copy, name, sizeof(copy));
	copy[sizeof(copy) - 1] = 0;
	if (strlen(copy) > 4 && !stricmp(name + strlen(copy) - 4, ".sav")) {
		copy[strlen(copy) - 4] = 0;
		static_cast<mcMemCard *>(data)->AddFile(copy);
	}
}

// 0x004066F0
void mcMemCard::FindFiles()
{
	char path[datAssetManager::MaxPath];
	ASSETP->EnumFiles(GetUserdataFolder(path, sizeof(path)), FileFound, this, true);
}

// 0x00406730
bool mcMemCard::ListSaves(int, int)
{
	if (Disabled())
		return false;
	Clear();
	NumRead = 0;
	NumFound = 0;

	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	char path[datAssetManager::MaxPath];
	GetUserdataFolder(path, sizeof(path));
	ASSETP->PushFolder(path);
	FindFiles();
	CurrentFileMethods = methods;
	ASSETP->PopFolder();
	NumEntries = NumFound;

	// Finds a name that no save has.
	USES_UNICODE;
	wchar_t name[32];
	int number = 1;
	bool used;
	do {
		swprintf(name, UNICODE_COPY("%s %d"), STRINGTABLE.Get("default_save_name")->Text, number);
		used = false;
		for (int i = 0; i < NumEntries; i++) {
			if (!strcmp(ASCII_COPY(name), Entries[i].PlayerName)) {
				used = true;
				number++;
			}
		}
	} while (used);
	swprintf(NewPlayerName, name);

	Finished = true;
	Result = ERROR_NONE;
	return true;
}

// LINK merged what follows with functions of other files.
// 0x004BD000
bool mcMemCard::Format()
{
	return false;
}

// 0x004BD000
bool mcMemCard::Unknown4BD000()
{
	return false;
}

// 0x004BB570
bool mcMemCard::Unknown4BB570()
{
	return true;
}
