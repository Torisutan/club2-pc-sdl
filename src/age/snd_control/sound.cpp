#include "snd_control/sound.h"


// 0x005D69D0
sndSound::sndSound()
{
	UserCount = 0;
	Unknown08 = 0;
}

// 0x005D69F0
void sndSoundSfx::SetFile(const char *file)
{
	File = file;
}

// 0x005D6A20
void sndSoundSong::Set(sndBank *bank, const char *name)
{
	Name = name;
	Bank = bank;
}
