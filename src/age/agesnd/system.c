#include "agesnd/system.h"
#include "agesnd/sfx.h"
#include "agesnd/song.h"
#include "agesnd/stream.h"
#include "agesnd/system_miles.h"
#include "core/output.h"
#include "data/args.h"
#include "vector/matrix34.h"


sndSystem::sndParameters sndSystem::Parameters;
sAgeSndStatus sndSystem::StatusBuffers[2];
sndCaps sndSystem::Caps;
int sndSystem::CommandCount;
sAgeSndStatus *sndSystem::Status;
int *sndSystem::Commands;
int sndSystem::CurrentBuffer;
int sndSystem::CommandBuffers[2][BufferSize];
bool sndSystem::Started;
int sndSystem::DriverStarted;

// The driver may still work on a buffer when this returns, so the next commands go into the other one.
// 0x005D7860
void sndSystem::SendCommands(bool wait)
{
	Commands[CommandCount++] = NULL_COMMAND;
	milesSystem::Execute(Commands, CommandCount, &StatusBuffers[CurrentBuffer], wait);
	if (!wait)
		CurrentBuffer ^= 1;
	Status = &StatusBuffers[CurrentBuffer];
	Commands = CommandBuffers[CurrentBuffer];
	CommandCount = 0;
}

// 0x005D78F0
void sndSystem::ReadStatus()
{
	int i;

	if (Status->SystemStatus == 1) {
		for (i = 0; i < sndSfx::GetCount(); i++) {
			if (sndSfx::Get(i)->GetStatus() == SFX_PENDING)
				sndSfx::Get(i)->SetStatus(SFX_PLAYING);
			else
				sndSfx::Get(i)->SetStatus(SFX_STOPPED);
		}

		for (i = 0; i < MAX_VOICES; i++) {
			if (Status->VirtualVoice[i] != -1) {
				sndSfx::Get(Status->VirtualVoice[i])->SetVoice(i);
				sndSfx::Get(Status->VirtualVoice[i])->SetStatus(Status->SfxStatus[i]);
			}
		}

		for (i = 0; i < sndSong::GetCount(); i++) {
			if (sndSong::Get(i)->GetStatus() == SONG_PENDING)
				sndSong::Get(i)->SetStatus(SONG_PLAYING);
			else
				sndSong::Get(i)->SetStatus(Status->SongStatus[i]);
		}

		for (i = 0; i < sndStream::GetCount(); i++) {
			if (sndStream::Get(i)->GetStatus() == STREAM_PENDING)
				sndStream::Get(i)->SetStatus(STREAM_PLAYING);
			else
				sndStream::Get(i)->SetStatus(Status->StreamStatus[i]);
		}
	} else if (Status->SystemStatus == -1) {
		int error = Status->SystemError;
		if (error != SYSTEM_STOPPED)
			Quitf("AgeSnd : Error : Something Broke in the Sound System.\nSystemError = %d\n", error);
		else
			Displayf("Agesnd: Driver Stopped");
	}
}

// 0x005D7A70
void sndSystem::AddCommand(char type, short command, const int *parameters)
{
	Commands[CommandCount] = command << 16 | type | 4 << 8;
	CommandCount++;
	Commands[CommandCount++] = parameters[0];
	Commands[CommandCount++] = parameters[1];
	Commands[CommandCount++] = parameters[2];
}

// 0x005D7AF0
void sndSystem::AddCommand(char type, short command, const int *parameters, unsigned char count)
{
	Commands[CommandCount++] = command << 16 | (count + 1) << 8 | type;
	for (int i = 0; i < count; i++)
		Commands[CommandCount++] = parameters[i];
}

// 0x005D7B70
void sndSystem::SetMasterVolume(float left, float right)
{
	Parameters.Int[0] = sndDriverVolume(left);
	Parameters.Int[1] = sndDriverVolume(right);
	AddCommand(SYSTEM_COMMAND, SYSTEM_SET_MASTER_VOLUME, Parameters.Int);
}

// 0x005D7BC0
void sndSystem::SetOutputMode(int mode)
{
	Parameters.Int[0] = mode;
	AddCommand(SYSTEM_COMMAND, SYSTEM_SET_OUTPUTMODE, Parameters.Int);
}

// The driver's x and z axes point the other way.
// 0x005D7BE0
void sndSystem::SetListener(int listener, const Matrix34 &matrix)
{
	Parameters.Int[0] = listener;
	Parameters.Float[1] = matrix.d.x;
	Parameters.Float[2] = matrix.d.y;
	Parameters.Float[3] = matrix.d.z;

	Vector3 direction;
	direction.Set(matrix.c);
	direction.Normalize();
	Parameters.Float[4] = -direction.x;
	Parameters.Float[5] = direction.y;
	Parameters.Float[6] = -direction.z;
	AddCommand(SYSTEM_COMMAND, SYSTEM_SET_LISTENER, Parameters.Int, 7);
}

// 0x005D7C70
bool sndSystem::IsStarted()
{
	return Started;
}

// 0x005D7C80
void sndSystem::SetReverbVolume(int core, float left, float right)
{
	Parameters.Int[0] = core;
	Parameters.Int[1] = sndDriverVolume(left);
	Parameters.Int[2] = sndDriverVolume(right);
	AddCommand(SYSTEM_COMMAND, SYSTEM_SET_REVERB_VOLUME, Parameters.Int);
}

// 0x005D7CE0
void sndSystem::SetReverbType(int core, int type, int delay, int feedback)
{
	Parameters.Int[0] = core;
	Parameters.Int[1] = type;
	Parameters.Int[2] = delay;
	Parameters.Int[3] = feedback;
	AddCommand(SYSTEM_COMMAND, SYSTEM_SET_REVERB_TYPE, Parameters.Int, 4);
}

// 0x005D7D30
void sndSystem::LoadBank(int bank, int type, const char *name)
{
	Parameters.Int[0] = bank;
	Parameters.Int[1] = type;
	strcpy(Parameters.Text, name);
	AddCommand(SYSTEM_COMMAND, SYSTEM_LOAD_BANK, Parameters.Int, sndTextCommandSize(name));
}

// 0x005D7D90
void sndSystem::UnloadBank(int bank)
{
	Parameters.Int[0] = bank;
	AddCommand(SYSTEM_COMMAND, SYSTEM_UNLOAD_BANK, Parameters.Int);
}

// 0x005D7DB0
int sndSystem::GetBankStatus(int bank)
{
	return Status->BankStatus[bank];
}

// 0x005D7DC0
void sndSystem::SetDebugLevel(int level)
{
	Parameters.Int[0] = level;
	AddCommand(SYSTEM_COMMAND, SYSTEM_SET_DEBUG_LEVEL, Parameters.Int);
}

// 0x005D7DE0
void sndSystem::Init(int sfxCount, int songCount, int streamCount, int memory)
{
	CurrentBuffer = 0;
	CommandCount = 0;
	Commands = CommandBuffers[0];
	StatusBuffers[0].SystemStatus = -1;
	StatusBuffers[0].SystemError = SYSTEM_STOPPED;
	StatusBuffers[1].SystemStatus = -1;
	StatusBuffers[1].SystemError = SYSTEM_STOPPED;
	memset(&Caps, 0, sizeof(Caps));

	if (!DriverStarted) {
		milesSystem::GetCaps(memory, &Caps);
		DriverStarted = 1;
	}

	AddCommand(SYSTEM_COMMAND, SYSTEM_INIT, Parameters.Int);

	int level = 0;
	if (datArgParser::Get("debugsnd", 0, level))
		SetDebugLevel(level);

	sndSong::Init(songCount);
	sndStream::Init(streamCount);
	sndSfx::Init(sfxCount);

	SendCommands(true);
	if (Status->SystemStatus == 1)
		Started = true;
}

// 0x005D7ED0
void sndSystem::Quit()
{
	AddCommand(SYSTEM_COMMAND, SYSTEM_QUIT, Parameters.Int);
	do {
		SendCommands(true);
	} while (Status->SystemError != SYSTEM_STOPPED);

	sndSong::Quit();
	sndStream::Quit();
	sndSfx::Quit();
	Started = false;
}

// 0x005D7F20
void sndSystem::Update()
{
	if (Started) {
		SendCommands(false);
		ReadStatus();
	}
}

// 0x005D7F40
void sndSystem::Reset()
{
	if (Started) {
		SetMasterVolume(0.0f, 0.0f);
		SetReverbVolume(0, 0.0f, 0.0f);
		SetReverbType(0, REV_MODE_OFF, 0, 0);
		Update();
		SetMasterVolume(1.0f, 1.0f);
		Update();
		sndSong::Reset();
		sndStream::Reset();
		sndSfx::Reset();
	}
}

// 0x005D7FA0
void sndSystem::StopAll()
{
	SetMasterVolume(0.0f, 0.0f);
	SetReverbVolume(0, 0.0f, 0.0f);
	SetReverbType(0, REV_MODE_OFF, 0, 0);
	Update();
	sndSong::StopAll();
	sndStream::StopAll();
	sndSfx::StopAll();
	Update();
}
