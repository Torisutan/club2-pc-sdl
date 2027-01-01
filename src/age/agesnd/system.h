// The file name, the class and all names in it are ours. The code sits before stream.c in the exe.
#ifndef AGESND_SYSTEM_H
#define AGESND_SYSTEM_H

#include "agesnd/agesnd.h"
#include <string.h>

class Matrix34;

// What the sound hardware can do by itself.
struct sndCaps {
	bool Positional;                     // +0x00, places sounds in the world
	bool Doppler;                        // +0x01, changes their pitch as they move
	char ListenerCount;                  // +0x02
};

// Volumes go to the driver as whole numbers: 0 is full volume, -5000 is silence.
inline int sndDriverVolume(float volume)
{
	return (int)((volume - 1.0f) * 5000.0f);
}

// Fills the command buffers and keeps the last status of the driver.
class sndSystem {
public:
	static void Init(int sfxCount, int songCount, int streamCount, int memory);
	static void Quit();
	static bool IsStarted();
	static void Reset();
	static void StopAll();
	static void Update();

	static void SetMasterVolume(float left, float right);
	static void SetReverbVolume(int core, float left, float right);
	static void SetReverbType(int core, int type, int delay, int feedback);
	static void SetOutputMode(int mode);
	static void SetListener(int listener, const Matrix34 &matrix);
	static void SetDebugLevel(int level);

	static void LoadBank(int bank, int type, const char *name);
	static void UnloadBank(int bank);
	static int GetBankStatus(int bank);

	// The parameters of a command: three words, or as many as Count says.
	static void AddCommand(char type, short command, const int *parameters);
	static void AddCommand(char type, short command, const int *parameters, unsigned char count);

	// Where a command is put together. A name takes the place of the words from Text on.
	enum { MaxParameters = 64 };
	union sndParameters {
		int Int[MaxParameters];
		float Float[MaxParameters];
		struct {
			int Header[2];
			char Text[(MaxParameters - 2) * sizeof(int)];
		};
	};
	static sndParameters Parameters;

	static sndCaps Caps;

private:
	enum { BufferSize = 1024 };

	static void SendCommands(bool wait);
	static void ReadStatus();

	static sAgeSndStatus StatusBuffers[2];
	static int CommandCount;
	static sAgeSndStatus *Status;
	static int *Commands;
	static int CurrentBuffer;
	static int CommandBuffers[2][BufferSize];
	static bool Started;
	static int DriverStarted;
};

// The words of a command that ends in a name: two numbers, then the text with its zero.
inline unsigned char sndTextCommandSize(const char *text)
{
	return strlen(text) / sizeof(int) + 3;
}

#endif
