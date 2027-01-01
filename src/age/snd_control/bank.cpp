#include "snd_control/bank.h"
#include "snd_control/manager.h"
#include "snd_control/sound.h"
#include "agesnd/system.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/tokenizer.h"

#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

static inline int ToUpper(char c)
{
	return c >= 'a' && c <= 'z' ? c - ('a' - 'A') : c;
}

char *sndBankMgr::Path;
sndBankMgr *BANKMGR;

// 0x005D3FA0
void ReplaceSpaces(char *name)
{
	for (; *name; name++) {
		if (*name == ' ')
			*name = '_';
	}
}

// 0x005D3FD0
bool sndBank::IsLoaded()
{
	if (Type == Sequences)
		return true;
	if (Slot >= 0)
		return sndSystem::GetBankStatus(Slot) == SYSTEM_BANK_LOADED;
	return false;
}

// 0x005D4000
bool sndBank::IsLoading()
{
	if (Type == Sequences || Slot < 0)
		return false;
	return sndSystem::GetBankStatus(Slot) == SYSTEM_BANK_PENDING;
}

// 0x005D4030
void sndBankMgr::Destroy()
{
	delete BANKMGR;
	delete[] Path;
	Path = 0;
	BANKMGR = 0;
}

// 0x005D4070
void sndBankMgr::FreeSlot(int slot)
{
	UsedSlots &= ~((unsigned __int64)1 << slot);
}

// 0x005D40A0
void sndBankMgr::UseSlot(int slot)
{
	UsedSlots |= (unsigned __int64)1 << slot;
}

// The slot after the last one in use, or -1.
// 0x005D40D0
int sndBankMgr::FindSlot()
{
	unsigned __int64 slots = UsedSlots & 0x7fffffffffffffff;
	int slot = 0;
	while (slots) {
		slots >>= 1;
		slot++;
	}
	if (slot >= SlotCount - 1)
		slot = -1;
	return slot;
}

// 0x005D4290
sndSound *sndBank::Find(const char *name)
{
	if (name) {
		sndSound **sound = Sounds.Access(name);
		if (sound)
			return *sound;
	}
	return 0;
}

// 0x005D42B0
bool sndBank::AddUser(bool)
{
	if (UserCount++)
		return true;

	if (Type != Sequences && sndManager::Instance->IsEnabled()) {
		int slot;
		if (Permanent)
			slot = sndBankMgr::SlotCount - 1;
		else
			slot = BANKMGR->FindSlot();
		BANKMGR->UseSlot(slot);
		Slot = slot;

		char path[256];
		strcpy(path, sndBankMgr::Path);
		char *file = &path[strlen(path)];
		strcat(path, Name);
		strcat(path, ".XHD");
		for (; *file; file++)
			*file = ToUpper(*file);
		sndSystem::LoadBank(slot, 0, path);
		sndSystem::Update();

		if (Type == Samples) {
			int count = Sounds.GetSize();
			for (int i = 0; i < count; i++) {
				for (atMap<atString, sndSound *>::Node *node = Sounds.GetBucket(i); node; node = node->Next)
					((sndSoundSfx *)node->Data)->Slot = Slot;
			}
		}
	}
	return true;
}

// 0x005D4430
void sndBank::RemoveUser()
{
	if (--UserCount == 0 && Slot >= 0 && Type != Streams && Type != Sequences) {
		if (sndManager::Instance->IsEnabled()) {
			Printf("unload bank %s slot %d\n", (const char *)Name, Slot);
			BANKMGR->FreeSlot(Slot);
			if (IsLoaded()) {
				if (Type == Samples) {
					int count = Sounds.GetSize();
					for (int i = 0; i < count; i++) {
						for (atMap<atString, sndSound *>::Node *node = Sounds.GetBucket(i); node; node = node->Next)
							((sndSoundSfx *)node->Data)->Slot = -1;
					}
				}
				sndSystem::UnloadBank(Slot);
				sndSystem::Update();
			} else if (IsLoading()) {
				Errorf("sndBank::RemoveUser %s - trying to remove before loaded.\n", GetName());
			}
		}
		Slot = -1;
	}
}

// 0x005D4520
void sndBankMgr::Reserve(int count)
{
	BankCount = count;
	if (count && Banks.GetCount() < count)
		Banks.Resize(count);
}

// 0x005D4550
sndBank *sndBankMgr::Find(const char *name)
{
	sndBank **bank = Banks.Access(name);
	if (bank)
		return *bank;
	return 0;
}

// 0x005D4570
sndSound *sndBankMgr::FindSound(const char *name)
{
	for (int i = 0; i < Banks.GetSize(); i++) {
		for (atMap<atString, sndBank *>::Node *node = Banks.GetBucket(i); node; node = node->Next) {
			sndBank *bank = node->Data;
			sndSound *sound = bank->Find(name);
			if (sound)
				return sound;
		}
	}
	return 0;
}

// Prints every bank for each free slot below the last one in use.
// 0x005D45C0
void sndBankMgr::DebugCheckForBankHoles()
{
	int hole = 0;
	unsigned __int64 slots = UsedSlots & 0x7fffffffffffffff;
	while (slots) {
		if (!(slots & 1)) {
			int count = Banks.GetSize();
			for (int i = 0; i < count; i++) {
				for (atMap<atString, sndBank *>::Node *node = Banks.GetBucket(i); node; node = node->Next)
					Printf("sndBankMgr::DebugCheckForBankHoles : (%d) %s (hole %d)\n", node->Data->Slot, (const char *)node->Name, hole);
			}
		}
		slots >>= 1;
		hole++;
	}
}

// 0x005D4760
bool sndBank::Load(const char *name, int type, bool delayed, bool permanent)
{
	Stream *stream = ASSETP->Open("AUDIO/WBANKS", name, "td", false, true);
	if (!stream)
		return false;

	Type = type;
	Permanent = permanent;
	if (type != Streams && !delayed && !AddUser(true)) {
		stream->Close();
		return false;
	}

	datTokenizer tokenizer(name, stream);
	tokenizer.MatchToken("TD_FILE");
	float version = tokenizer.GetFloat();
	tokenizer.MatchToken("NUMPROG");
	ProgramCount = tokenizer.GetInt();
	for (int i = 0; i < ProgramCount; i++) {
		char program[32];
		tokenizer.MatchToken("PROGRAM");
		tokenizer.GetToken(program, sizeof(program) - 1);
		if (version < 2.0f)
			tokenizer.MatchToken("NUMSPLT");
		else
			tokenizer.MatchToken("NUMSPLIT");

		int splitCount = tokenizer.GetInt();
		for (int j = 0; j < splitCount; j++) {
			char split[32];
			tokenizer.GetToken(split, sizeof(split) - 1);
			int note = tokenizer.GetInt();
			tokenizer.GetInt();
			int looped = tokenizer.GetInt();
			if (type == Samples) {
#line 205 "bank.cpp"
				sndSoundSfx *sound = NEW sndSoundSfx;
				char fullName[260];
				strcpy(fullName, program);
				strcat(fullName, ":");
				strcat(fullName, split);
				ReplaceSpaces(fullName);
				sound->Slot = Slot;
				sound->Program = i;
				sound->Note = note;
				sound->Looped = looped;
				sound->SetName(fullName);
				Sounds.Insert(fullName, sound);

				char path[256];
				ASSETP->FullPath(path, sizeof(path), "AUDIO\\WBANKS\\WAV", split, "wav");
				sound->SetFile(path);
			}
		}
	}
	stream->Close();
	return true;
}

// 0x005D4AA0
void sndBank::AddStream(const char *name, bool looped)
{
#line 457 "bank.cpp"
	sndSoundStream *sound = NEW sndSoundStream;
	char fullName[260];
	strcpy(fullName, "Stream");
	strcat(fullName, ":");
	strcat(fullName, name);
	ReplaceSpaces(fullName);
	sound->Name = name;
	sound->Looped = looped;
	Sounds.Insert(fullName, sound);
}

// 0x005D4C00
void sndBank::AddSequence(const char *name, const char *bankName, int)
{
#line 473 "bank.cpp"
	sndSoundSong *sound = NEW sndSoundSong;
	char fullName[260];
	strcpy(fullName, "Sequence");
	strcat(fullName, ":");
	strcat(fullName, name);
	ReplaceSpaces(fullName);
	sndBank *bank = BANKMGR->Find(bankName);
	sound->Set(bank, name);
	Sounds.Insert(fullName, sound);
}

// 0x005D4E20
void sndBankMgr::Unload(const char *name)
{
	sndBank **found = Banks.Access(name);
	if (found) {
		sndBank *bank = *found;
		if (--bank->RefCount == 0) {
			Banks.Delete(name);
			delete bank;
		}
	}
}

// 0x005D4EA0
sndBank::sndBank(const char *name)
{
	Slot = 0;
	Type = Samples;
	Name = name;
	UserCount = 0;
	RefCount = 0;
}

// 0x005D4F00
sndBank::~sndBank()
{
	int count = Sounds.GetSize();
	for (int i = 0; i < count; i++) {
		for (atMap<atString, sndSound *>::Node *node = Sounds.GetBucket(i); node; node = node->Next)
			delete node->Data;
	}
	Sounds.Kill();
	if (UserCount)
		RemoveUser();
}

// 0x005D4F70
sndBankMgr::sndBankMgr()
{
	UsedSlots = 0;
	BankCount = 0;
}

// 0x005D4F90
sndBankMgr::~sndBankMgr()
{
	for (int i = 0; i < Banks.GetSize(); i++) {
		for (atMap<atString, sndBank *>::Node *node = Banks.GetBucket(i); node; node = node->Next)
			delete node->Data;
	}
	Banks.Kill();
}

// 0x005D4FF0
sndBankMgr *sndBankMgr::Create(const char *path)
{
#line 513 "bank.cpp"
	BANKMGR = NEW sndBankMgr;
	Path = StringDuplicate(path, __FILE__, __LINE__);
	return BANKMGR;
}

// 0x005D5050
sndBank *sndBankMgr::Create(const char *name, int type)
{
#line 543 "bank.cpp"
	sndBank *bank = NEW sndBank(name);
	bank->Slot = -1;
	bank->Type = type;
	bank->RefCount++;
	return bank;
}

// 0x005D5090
sndBank *sndBankMgr::Load(const char *name, int type, bool delayed, bool permanent)
{
	sndBank *bank = Find(name);
	if (bank) {
		bank->RefCount++;
		return bank;
	}

	bank = Create(name, type);
	if (bank->Load(name, type, delayed, permanent)) {
		Banks.Insert(name, bank);
		return bank;
	}
	bank->RefCount--;
	delete bank;
	return 0;
}

// 0x005D5190
sndBank *sndBankMgr::Add(const char *name, int type)
{
	sndBank *bank = Create(name, type);
	Banks.Insert(name, bank);
	return bank;
}
