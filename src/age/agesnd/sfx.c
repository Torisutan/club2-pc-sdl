#include "agesnd/sfx.h"
#include "agesnd/system.h"
#include "core/new.h"
#include "core/output.h"


int sndSfx::Count;
sndSfx *sndSfx::Sfx;

// 0x005D83B0
sndSfx *sndSfx::Get(int number)
{
	return &Sfx[number];
}

// 0x005D83D0
int sndSfx::GetCount()
{
	return Count;
}

// #line gives an allocation its original line number, which the exe holds.
// 0x005D83E0
void sndSfx::Init(int count)
{
#line 23
	Sfx = NEW sndSfx[count];
	Count = count;
}

// 0x005D8410
void sndSfx::Reset()
{
	for (int i = 0; i < Count; i++) {
		Sfx[i].Voice = -1;
		Sfx[i].Number = i;
	}
}

// 0x005D8460
void sndSfx::Quit()
{
	delete[] Sfx;
}

// 0x005D8470
int sndSfx::Load(const char *name)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = 0;
	strcpy(sndSystem::Parameters.Text, name);
	sndSystem::AddCommand(SFX_COMMAND, SFX_LOAD, sndSystem::Parameters.Int, sndTextCommandSize(name));
	return 1;
}

// 0x005D84D0
void sndSfx::PlayMidiEx(int bank, int program, int note, int volume, int pan, bool positional)
{
	if (sndSystem::GetBankStatus(bank) != SYSTEM_BANK_LOADED) {
		Errorf("sndSfx: Bank[%d] Not loaded", bank);
		return;
	}

	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SFX_COMMAND, SFX_STOP, sndSystem::Parameters.Int);

	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = bank;
	sndSystem::Parameters.Int[2] = program;
	sndSystem::Parameters.Int[3] = note;
	sndSystem::Parameters.Int[4] = volume;
	sndSystem::Parameters.Int[5] = pan;
	sndSystem::Parameters.Int[6] = positional ? 1 : 0;
	sndSystem::AddCommand(SFX_COMMAND, SFX_PLAY_MIDI_EX, sndSystem::Parameters.Int, 7);
	Status = SFX_PENDING;
}

// 0x005D8580
void sndSfx::PlayMidiExPitch(int bank, int program, int note, int volume, int pan, int pitch, bool positional)
{
	if (sndSystem::GetBankStatus(bank) != SYSTEM_BANK_LOADED) {
		Errorf("sndSfx: Bank[%d] Not loaded", bank);
		return;
	}

	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SFX_COMMAND, SFX_STOP, sndSystem::Parameters.Int);

	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = bank;
	sndSystem::Parameters.Int[2] = program;
	sndSystem::Parameters.Int[3] = note;
	sndSystem::Parameters.Int[4] = volume;
	sndSystem::Parameters.Int[5] = pan;
	sndSystem::Parameters.Int[6] = pitch;
	sndSystem::Parameters.Int[7] = positional ? 1 : 0;
	sndSystem::AddCommand(SFX_COMMAND, SFX_PLAY_MIDI_EXP, sndSystem::Parameters.Int, 8);
	Status = SFX_PENDING;
}

// 0x005D8640
void sndSfx::Stop()
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::AddCommand(SFX_COMMAND, SFX_STOP, sndSystem::Parameters.Int);
}

// 0x005D8660
void sndSfx::SetVolume(float volume)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = sndDriverVolume(volume);
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_VOLUME, sndSystem::Parameters.Int);
}

// The driver takes cents.
// 0x005D86A0
void sndSfx::SetPitch(float octaves)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = (int)(octaves * 1200.0f);
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_PITCH, sndSystem::Parameters.Int);
}

// 0x005D86E0
void sndSfx::SetPan(float pan)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = (int)(pan * 127.0f);
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_PAN, sndSystem::Parameters.Int);
}

// Not on the PC.
// 0x004069C0
void sndSfx::SetSurroundPan(int)
{
}

// 0x005D8720
void sndSfx::SetReverbVolume(float volume)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = sndDriverVolume(volume);
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_REVERB_VOLUME, sndSystem::Parameters.Int);
}

// The driver takes millimetres.
// 0x005D8760
void sndSfx::SetPosition(float x, float y, float z, bool relative)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = (int)(x * 1000.0f);
	sndSystem::Parameters.Int[2] = (int)(y * 1000.0f);
	sndSystem::Parameters.Int[3] = (int)(z * 1000.0f);
	sndSystem::Parameters.Int[4] = relative ? 1 : 0;
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_POSITION, sndSystem::Parameters.Int, 5);
}

// 0x005D87D0
void sndSfx::SetRadius(float inner, float outer)
{
	sndSystem::Parameters.Int[0] = Number;
	sndSystem::Parameters.Int[1] = (int)(inner * 1000.0f);
	sndSystem::Parameters.Int[2] = (int)(outer * 1000.0f);
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_RADIUS, sndSystem::Parameters.Int, 3);
}

// 0x005D8820
int sndSfx::IsPlaying()
{
	return Status == SFX_PLAYING || Status == SFX_PLAYING_LOOPED || Status == SFX_PENDING;
}

// 0x005D8840
int sndSfx::IsPaused()
{
	return Status == SFX_PAUSED || Status == SFX_PAUSED_LOOPED;
}

// 0x005D82A0
int sndSfx::GetStatus()
{
	return Status;
}

// 0x005D8860
void sndSfx::SetVoice(int voice)
{
	Voice = voice;
}

// 0x00614DC0
void sndSfx::SetStatus(int status)
{
	Status = status;
}

// 0x005D8870
void sndSfx::SetProvider(int type, int provider)
{
	sndSystem::Parameters.Int[0] = 0;
	sndSystem::Parameters.Int[1] = type;
	sndSystem::Parameters.Int[2] = provider;
	sndSystem::AddCommand(SFX_COMMAND, SFX_SET_PROVIDER, sndSystem::Parameters.Int, 3);
}

// 0x005D88B0
void sndSfx::StopAll()
{
	for (int i = 0; i < Count; i++) {
		Sfx[i].Stop();
		sndSystem::Update();
	}
}
