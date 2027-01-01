// The sound driver's interface. The commands reach the driver in a buffer, because it is a program on the other processor
// on the PlayStation 2. The names in capitals and the members of sAgeSndStatus come from the debug information of that
// driver (AGESND_D.IRX, preview version of 2003-03-11). Its last sfx commands have other numbers here.
#ifndef AGESND_AGESND_H
#define AGESND_AGESND_H

enum CommandTypes { NULL_COMMAND, SYSTEM_COMMAND, SONG_COMMAND, SFX_COMMAND, STREAM_COMMAND };

enum SystemCommands {
	SYSTEM_INIT = 0x1000,
	SYSTEM_QUIT,
	SYSTEM_RESET,
	SYSTEM_GET_ERROR,
	SYSTEM_SET_DEBUG_LEVEL,
	SYSTEM_LOAD_SFX,
	SYSTEM_LOAD_BANK,
	SYSTEM_UNLOAD_BANK,
	SYSTEM_SET_ZIPFILE,
	SYSTEM_SET_MASTER_VOLUME,
	SYSTEM_SET_REVERB_VOLUME,
	SYSTEM_SET_REVERB_TYPE,
	SYSTEM_SET_STREAM_VOLUME,
	SYSTEM_STARTED,
	SYSTEM_STOPPED,
	SYSTEM_BANK_SFX,
	SYSTEM_BANK_SONG,
	SYSTEM_STOP_ALL,
	SYSTEM_SET_OUTPUTMODE,
	SYSTEM_SET_LISTENER
};

enum StreamCommands {
	STREAM_PLAY = 0x2000,
	STREAM_PLAY_OFFSET,
	STREAM_STOP,
	STREAM_PAUSE,
	STREAM_RESUME,
	STREAM_SET_VOLUME,
	STREAM_SET_PAN,
	STREAM_SET_REVERB_VOLUME,
	STREAM_SET_ZIPFILE,
	STREAM_DIRECT,
	STREAM_DIRECT_START,
	STREAM_SET_SIZE,
	STREAM_UNMOUNT_ZIP
};

enum SongCommands {
	SONG_LOAD = 0x3000,
	SONG_UNLOAD,
	SONG_PLAY,
	SONG_STOP,
	SONG_PAUSE,
	SONG_RESUME,
	SONG_SET_ATTR,
	SONG_SET_VOLUME,
	SONG_SET_TEMPO
};

enum SfxCommands {
	SFX_LOAD = 0x4000,
	SFX_ATTACH_BANK,
	SFX_PLAY,
	SFX_PLAY_MIDI,
	SFX_PLAY_MIDI_EX,
	SFX_PLAY_MIDI_EXP,
	SFX_STOP,
	SFX_PAUSE,
	SFX_RESUME,
	SFX_SET_VOLUME,
	SFX_SET_PAN,
	SFX_SET_SPAN,
	SFX_SET_ATTR,
	SFX_SET_PITCH,
	SFX_SET_POSITION,
	SFX_SET_RADIUS,
	SFX_SET_REVERB_VOLUME = 0x4011,
	SFX_SET_PROVIDER	// our name
};

enum AudioStatus {
	HW_VOICE_FREE,
	HW_VOICE_PENDING,
	HW_VOICE_STOPPING,
	HW_VOICE_BUSY,
	STREAM_PLAYING,
	STREAM_PLAYING_LOOPED,
	STREAM_STOPPED,
	STREAM_PAUSED,
	STREAM_PAUSED_LOOPED,
	STREAM_PENDING,
	STREAM_LOADED,
	STREAM_STOPPING,
	SONG_PLAYING,
	SONG_PLAYING_LOOPED,
	SONG_STOPPED,
	SONG_PAUSED,
	SONG_PAUSED_LOOPED,
	SONG_PENDING,
	SONG_LOADED,
	SONG_FREE,
	SONG_LOAD_PENDING,
	SFX_PLAYING,
	SFX_PLAYING_LOOPED,
	SFX_STOPPED,
	SFX_PAUSED,
	SFX_PAUSED_LOOPED,
	SFX_PENDING,
	SYSTEM_BANK_LOADED,
	SYSTEM_BANK_FREE,
	SYSTEM_BANK_PENDING
};

enum DSPModes {
	REV_MODE_OFF,
	REV_MODE_ROOM,
	REV_MODE_STUDIO_A,
	REV_MODE_STUDIO_B,
	REV_MODE_STUDIO_C,
	REV_MODE_HALL,
	REV_MODE_SPACE,
	REV_MODE_ECHO,
	REV_MODE_DELAY,
	REV_MODE_PIPE
};

enum { MAX_BANKS = 64, MAX_VOICES = 64, MAX_SONGS = 4, MAX_STREAMS = 4 };	// our names

// What the driver writes back after each update.
struct sAgeSndStatus {
	short SystemStatus;                  // +0x000, 1: running, -1: an error
	short SystemError;                   // +0x002
	char BankStatus[MAX_BANKS];          // +0x004
	char SongStatus[4];                  // +0x044
	char StreamStatus[4];                // +0x048
	char HwStatus[MAX_VOICES];           // +0x04C
	char SfxStatus[MAX_VOICES];          // +0x08C
	short VirtualVoice[MAX_VOICES];      // +0x0CC, the sndSfx that has the voice, or -1
	int Unknown14C[24];                  // +0x14C
};

// A command as it stands in the buffer. Type 0 ends the list. The names are ours.
struct sndCommand {
	unsigned char Type;                  // +0x00
	unsigned char Size;                  // +0x01, of the whole command, in words
	unsigned short Command;              // +0x02
	int Parameters[1];                   // +0x04, as many as there are
};

#endif
