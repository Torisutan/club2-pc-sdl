#include "agesnd/system_miles.h"
#include "agesnd/sfx_miles.h"
#include "agesnd/stream_miles.h"
#include "agesnd/song_dx.h"
#include "agesnd/system.h"
#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "zipfile/zipfile.h"

#include <string.h>


float milesSystem::MasterVolume = 1.0f;
HDIGDRIVER milesSystem::Driver;
int milesSystem::DebugLevel;
sAgeSndStatus *milesSystem::Status;
bool milesSystem::Started;
milesBank milesSystem::Banks[MAX_BANKS];
int milesSystem::ReverbVolume;
int *milesSystem::Commands;
coreFileMethods *milesSystem::ZipMethods;
zipFile *milesSystem::ZipFiles[MaxZipFiles];
int milesSystem::ZipFileCount;

// 0x005D8B70
void milesSystem::GetCaps(int memory, sndCaps *caps)
{
	caps->Positional = true;
	caps->Doppler = false;
	caps->ListenerCount = 0;
	Driver = 0;
	DebugLevel = 1;
}

// 0x005D8B90
void milesSystem::RemoveZipFile()
{
	if (ZipFileCount == 0)
		return;
	ZipFileCount--;
	if (ZipFiles[ZipFileCount]) {
		delete ZipFiles[ZipFileCount];
		ZipFiles[ZipFileCount] = 0;
	}
	if (ZipFileCount == 0)
		ZipMethods = 0;
}

// 0x005D8BE0
void milesSystem::UnLoadBank(int bank)
{
	if (Banks[bank].Status != SYSTEM_BANK_LOADED) {
		Warningf("milesSystem::UnLoadBank(): Cannot unload bank %d.  Was never loaded!", bank);
		return;
	}
	milesSfx::StopBank(bank);
	Banks[bank].Status = SYSTEM_BANK_FREE;
	int programCount = Banks[bank].Header->ProgramCount;
	for (int i = 0; i < programCount; i++) {
		milesProgram *program = Banks[bank].Header->Programs[i];
		int splitCount = program->SplitCount;
		for (int j = 0; j < splitCount; j++) {
			milesSplit *split = program->Splits[j];
			int sampleCount = split->SampleCount;
			for (int k = 0; k < sampleCount; k++)
				delete split->Samples[k];
			delete[] split->Samples;
			delete split;
		}
		delete[] program->Splits;
		delete program;
	}
	delete[] Banks[bank].Header->Programs;
	if (Banks[bank].Header)
		delete Banks[bank].Header;
	if (Banks[bank].Data)
		delete[] Banks[bank].Data;
	Banks[bank].Data = 0;
	Banks[bank].Header = 0;
}

// 0x005D8D20
void milesSystem::Quit()
{
	int i;

	dxSong::Quit();
	milesStream::Quit();
	milesSfx::Quit();
	for (i = 0; i < MAX_BANKS; i++)
		UnLoadBank(i);
	for (i = MaxZipFiles - 1; i >= 0; i--) {
		if (ZipFiles[i]) {
			delete ZipFiles[i];
			ZipFiles[i] = 0;
		}
	}
	ZipFileCount = 0;
	ZipMethods = 0;
	CoUninitialize();
	Started = false;
}

// 0x005D8DA0
void milesSystem::SetMasterVolume(int left, int right)
{
	MasterVolume = ((left + right) / 2 + 5000) * 0.0002f;
}

// 0x005D8DD0
void milesSystem::StopAll()
{
	dxSong::StopAll();
}

// 0x005D8DE0
void milesSystem::SetStreamVolume(int left, int right)
{
	milesStream::SetMasterVolume((left + 5000.0f) * 0.0002f, (right + 5000.0f) * 0.0002f);
}

// 0x005D8E20
void milesSystem::SetDebugLevel(int level)
{
	DebugLevel = level + 1;
}

// 0x005D8E30
int milesSystem::LoadBank(int bank, int type, const char *name)
{
	int result = 1;
	char bodyName[256];

	if (Banks[bank].Status == SYSTEM_BANK_LOADED) {
		Warningf("milesSystem::LoadBank(): Bank %d already loaded...unloading first...", bank);
		UnLoadBank(bank);
	}
	if (Banks[bank].Status != SYSTEM_BANK_FREE) {
		Errorf("milesSystem::LoadBank(): Bank %d already loaded!", bank);
		return -1;
	}
	Stream *stream = Stream::Open(name, true);
	if (!stream) {
		Errorf("milesSystem::LoadBank(): Cannot open %s!\n", name);
		return -1;
	}
	strcpy(bodyName, name);
	*strrchr(bodyName, '.') = 0;
	strcat(bodyName, ".xbd");
	Stream *body = Stream::Open(bodyName, true);
	if (!body) {
		Errorf("milesSystem::LoadBank(): Cannot open body data file %s!\n", bodyName);
		result = -1;
	}
	else if (!Banks[bank].Data && !Banks[bank].Header) {
		int size = body->Size();
#line 673 "system_miles.cpp"
		Banks[bank].Data = NEW char[size];
		Banks[bank].Header = NEW milesBankHeader;
		if (Banks[bank].Data && Banks[bank].Header) {
			body->Read(Banks[bank].Data, size);
			stream->Seek(0);
			stream->Read(&Banks[bank].Header->Magic, 4);
			stream->Read(&Banks[bank].Header->Version, 1);
			stream->Read(&Banks[bank].Header->ProgramCount, 1);
			if (Banks[bank].Header->Magic != 'DHXA') {
				Errorf("milesSystem::LoadBank(): %s does not appear to be a valid .xhd file!\n", name);
				result = -1;
			}
			else if (Banks[bank].Header->Version < 0x82) {
				Errorf("milesSystem::LoadBank(): Invalid .xhd version number: 0x%02X!\n", Banks[bank].Header->Version);
				result = -1;
			}
			else {
				int programCount = Banks[bank].Header->ProgramCount;
#line 713
				unsigned short *programOffsets = NEW unsigned short[programCount];
				stream->Read(programOffsets, programCount * sizeof(unsigned short));
#line 716
				Banks[bank].Header->Programs = NEW milesProgram *[programCount];
				for (int i = 0; i < programCount; i++) {
#line 720
					Banks[bank].Header->Programs[i] = NEW milesProgram;
					stream->Seek(programOffsets[i]);
					milesProgram *program = Banks[bank].Header->Programs[i];
					stream->Read(&program->SplitCount, 1);
					stream->Read(&program->Volume, 1);
					stream->Read(&program->Pan, 1);
					stream->Read(&program->Transpose, 1);
					stream->Read(&program->FineTune, 1);
					int splitCount = program->SplitCount;
#line 736
					unsigned short *splitOffsets = NEW unsigned short[splitCount];
					stream->Read(splitOffsets, splitCount * sizeof(unsigned short));
#line 739
					program->Splits = NEW milesSplit *[splitCount];
					for (int j = 0; j < splitCount; j++) {
#line 743
						program->Splits[j] = NEW milesSplit;
						stream->Seek(splitOffsets[j]);
						milesSplit *split = program->Splits[j];
						stream->Read(&split->SampleCount, 1);
						stream->Read(&split->Volume, 1);
						stream->Read(&split->Pan, 1);
						stream->Read(&split->Transpose, 1);
						stream->Read(&split->FineTune, 1);
						stream->Read(&split->LowNote, 1);
						stream->Read(&split->HighNote, 1);
						int sampleCount = split->SampleCount;
#line 761
						unsigned short *sampleOffsets = NEW unsigned short[sampleCount];
						stream->Read(sampleOffsets, sampleCount * sizeof(unsigned short));
#line 765
						split->Samples = NEW milesSample *[sampleCount];
						for (int k = 0; k < sampleCount; k++) {
#line 769
							split->Samples[k] = NEW milesSample;
							stream->Seek(sampleOffsets[k]);
							milesSample *sample = split->Samples[k];
							stream->Read(&sample->Offset, 4);
							stream->Read(&sample->Volume, 1);
							stream->Read(&sample->Unknown05, 1);
							stream->Read(&sample->FineTune, 1);
							stream->Read(&sample->Note, 1);
							stream->Read(&sample->Unknown08, 4);
							stream->Read(&sample->Unknown0C, 4);
							stream->Read(&sample->Unknown10, 4);
							stream->Read(&sample->Unknown14, 4);
							stream->Read(&sample->Unknown18, 4);
							stream->Read(&sample->LoopStart, 4);
							stream->Read(&sample->Looped, 1);
							stream->Read(&sample->FormatSize, 1);
							stream->Read(&sample->Size, 4);
							unsigned char formatSize = sample->FormatSize;
							stream->Read(&sample->Format, formatSize);
							if (formatSize < sizeof(WAVEFORMATEX))
								sample->Format.Format.cbSize = 0;
							sample->Data = Banks[bank].Data + sample->Offset;
						}
						delete[] sampleOffsets;
					}
					delete[] splitOffsets;
				}
				delete[] programOffsets;
			}
		}
		else {
			Errorf("milesSystem::LoadBank(): Cannot load bank %d, out of memory!\n", bank);
			result = -1;
		}
	}
	else {
		Errorf("milesSystem::LoadBank(): Bank %d has not been properly unloaded!\n", bank);
		result = -1;
	}
	body->Close();
	stream->Close();
	if (result == 1)
		Banks[bank].Status = SYSTEM_BANK_LOADED;
	else {
		if (Banks[bank].Data) {
			delete[] Banks[bank].Data;
			Banks[bank].Data = 0;
		}
		if (Banks[bank].Header) {
			delete Banks[bank].Header;
			Banks[bank].Header = 0;
		}
	}
	return result;
}

// 0x005D9470
void milesSystem::SetReverbVolume(int left, int right)
{
	ReverbVolume = milesDecibels((left + right) / 2 * 0.0002f + 1.0f);
}

// 0x005D94D0
unsigned int __stdcall milesSystem::OpenFile(const char *name, unsigned int *handle)
{
	*handle = (unsigned int)Stream::Open(name, ZipFileCount > 0 ? ZipMethods : &coreFileStandard, true);
	if (!*handle && ZipFileCount)
		*handle = (unsigned int)Stream::Open(name, &coreFileStandard, true);
	if (*handle)
		return 1;
	return 0;
}

// 0x005D9530
void __stdcall milesSystem::CloseFile(unsigned int handle)
{
	((Stream *)handle)->Close();
}

// 0x005D9540
int __stdcall milesSystem::SeekFile(unsigned int handle, int offset, unsigned int type)
{
	Stream *stream = (Stream *)handle;

	if (type == AIL_FILE_SEEK_CURRENT)
		offset += stream->Tell();
	else if (type == AIL_FILE_SEEK_END)
		offset += stream->Size();
	return stream->Seek(offset);
}

// 0x005D9580
unsigned int __stdcall milesSystem::ReadFile(unsigned int handle, void *buffer, unsigned int size)
{
	return ((Stream *)handle)->Read(buffer, size);
}

// 0x005D95A0
void milesSystem::Init()
{
	HMDIDRIVER midi;
	HDLSDEVICE dls;

	CoInitialize(0);
	AIL_set_redist_directory("audio\\drivers");
	if (!AIL_quick_startup(1, 0, 44100, 16, 2)) {
		Errorf("milesSystem::Init() Cannot startup miles sound system, error = \"%s\"", AIL_last_error());
		return;
	}
	AIL_quick_handles(&Driver, &midi, &dls);
	AIL_set_file_callbacks(OpenFile, CloseFile, SeekFile, ReadFile);
	for (int i = 0; i < MAX_BANKS; i++) {
		Banks[i].Data = 0;
		Banks[i].Header = 0;
		Banks[i].Status = SYSTEM_BANK_FREE;
	}
	milesStream::Init(Driver);
	dxSong::Init();
	milesSfx::Init(Driver);
	Started = true;
	ReverbVolume = -10000;
}

// #line gives an allocation its original line number, which the exe holds.
// 0x005D9670
int milesSystem::SetZipFile(const char *name)
{
	if (ZipFileCount + 1 > MaxZipFiles)
		return -1;
	if (ZipFiles[ZipFileCount])
		delete ZipFiles[ZipFileCount];
#line 280 "system_miles.cpp"
	ZipFiles[ZipFileCount] = NEW zipFile;
	if (ZipFiles[ZipFileCount] && ZipFiles[ZipFileCount]->InitStandard(name)) {
		ZipMethods = zipFile::GetMethods();
		ZipFileCount++;
	}
	else {
		Errorf("milesSystem::SetZipFile - Cannot mount '%s' as zipfile", name);
		if (ZipFiles[ZipFileCount]) {
			delete ZipFiles[ZipFileCount];
			ZipFiles[ZipFileCount] = 0;
			return -1;
		}
	}
	return 1;
}

// 0x005D9740
int milesSystem::HandleCommand(unsigned short command, int *parameters)
{
	switch (command) {
	case SYSTEM_INIT:
		Init();
		return 1;
	case SYSTEM_QUIT:
		Quit();
		return 1;
	case SYSTEM_SET_MASTER_VOLUME:
		SetMasterVolume(parameters[0], parameters[1]);
		return 1;
	case SYSTEM_SET_STREAM_VOLUME:
		SetStreamVolume(parameters[0], parameters[1]);
		return 1;
	case SYSTEM_LOAD_BANK:
		LoadBank((unsigned short)parameters[0], parameters[1], (char *)&parameters[2]);
		return 1;
	case SYSTEM_UNLOAD_BANK:
		UnLoadBank((unsigned short)parameters[0]);
		return 1;
	case SYSTEM_SET_REVERB_VOLUME:
		SetReverbVolume(parameters[1], parameters[2]);
		return 1;
	case SYSTEM_SET_DEBUG_LEVEL:
		SetDebugLevel(parameters[0]);
		return 1;
	case SYSTEM_SET_ZIPFILE:
		return SetZipFile((char *)&parameters[2]);
	case SYSTEM_STOP_ALL:
		StopAll();
		break;
	case SYSTEM_RESET:
	case SYSTEM_LOAD_SFX:
	case SYSTEM_SET_REVERB_TYPE:
	case SYSTEM_SET_OUTPUTMODE:
	case SYSTEM_SET_LISTENER:
		break;
	default:
		if (parameters[0])
			Warningf("AgeSnd: milesSystem: Not a milesSystem command: command = 0x%04X, data = %d", command, parameters[0]);
		return -1;
	}
	return 1;
}

// 0x005D9890
int milesSystem::HandleCommands()
{
	int i;

	for (sndCommand *command = (sndCommand *)Commands; command->Type; command = (sndCommand *)((int *)command + command->Size)) {
		switch (command->Type) {
		case SYSTEM_COMMAND:
			HandleCommand(command->Command, command->Parameters);
			break;
		case SONG_COMMAND:
			dxSong::HandleCommand(command->Command, command->Parameters);
			break;
		case SFX_COMMAND:
			milesSfx::HandleCommand(command->Command, command->Parameters);
			break;
		case STREAM_COMMAND:
			milesStream::HandleCommand(command->Command, command->Parameters);
			break;
		default:
			Warningf("AgeSnd Driver Error: unknown command type %d ", command->Type);
			break;
		}
	}
	if (Started) {
		Status->SystemStatus = 1;
		Status->SystemError = 1;
		for (i = 0; i < MAX_BANKS; i++)
			Status->BankStatus[i] = Banks[i].Status;
		for (i = 0; i < MAX_SONGS; i++) {
			dxSong::Get(i)->Update();
			Status->SongStatus[i] = dxSong::Get(i)->GetStatus();
		}
		for (i = 0; i < MAX_STREAMS; i++)
			Status->StreamStatus[i] = milesStream::Get(i)->GetStatus();
		for (i = 0; i < MAX_VOICES; i++) {
			milesSfx::Get(i)->Update();
			if (milesSfx::Get(i)->GetStatus() == SFX_PLAYING || milesSfx::Get(i)->GetStatus() == SFX_PLAYING_LOOPED)
				Status->HwStatus[i] = HW_VOICE_BUSY;
			else
				Status->HwStatus[i] = HW_VOICE_FREE;
			Status->VirtualVoice[i] = milesSfx::Get(i)->GetNumber();
			Status->SfxStatus[i] = milesSfx::Get(i)->GetStatus();
		}
		return 1;
	}
	Status->SystemStatus = -1;
	Status->SystemError = SYSTEM_STOPPED;
	return 1;
}

// 0x005D9A90
void milesSystem::Execute(int *commands, int count, sAgeSndStatus *status, bool wait)
{
	Status = status;
	Commands = commands;
	HandleCommands();
	milesStream::UpdateAll();
}

// Not in sfx_miles.cpp: the compiler would know there which registers it keeps.
// 0x004069C0
void milesSfx::SetReverbVolume(int volume)
{
}
