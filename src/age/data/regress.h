#ifndef DATA_REGRESS_H
#define DATA_REGRESS_H

// Test runs: the same script gives the same state in each frame, in every build. Does nothing without MC2_REGRESS_OUT.
//
//   MC2_REGRESS_OUT=FILE     a line for each frame: "FRAME HASH name=digest .."
//   MC2_REGRESS_FRAMES=N     the run ends after N frames (3600)
//   MC2_REGRESS_INPUT=FILE   the script, lines "FIRST LAST KEY[,KEY..]" with the keys that are down from frame FIRST to LAST; # starts a comment
//   MC2_REGRESS_ARGS=ARGS    arguments behind those that Main sets
//   MC2_REGRESS_SHOTS=N,N..  frames whose picture is saved as FRAME.bmp in the current folder. Without any, no pixel is drawn in the whole run
//   MC2_REGRESS_CLOCK=FILE   no more than 60 frames a second, as the sound plays in real time. Lines "FRAME MILLISECONDS" say when each ended
//   MC2_REGRESS_TURNS=1      for several instances in one network game: each waits for a line on stdin before it goes on after a frame or a Sleep,
//                            and says "regress: turn TIME" on stdout. If the one that is behind in time always goes next, the game repeats exactly
//
// Time is virtual: it stands still within a frame and moves on by 1/60 second from one to the next. The window stays behind the
// others and never takes the focus; mouse and joysticks are not read.
class datRegress {
public:
	enum { TicksPerMillisecond = 60000, TicksPerFrame = 1000000, MaxLines = 4096, MaxShots = 64 };

	static bool IsActive();
	static unsigned int GetFrame() { return Frame; }

	static unsigned long long GetTicks();
	static unsigned int GetMilliseconds();
	static void Sleep(int milliseconds);                 // moves the time on
	static void GetKeys(unsigned char *keys);            // 256, 0x80 for those that are down
	static int GetPresses(char *codes, int size);           // the keys that go down in this frame, for the first who asks
	static const char *GetArgs();
	static bool HasShots() { return NumShots != 0; }
	static bool IsShotFrame();                           // the picture of this frame is wanted
	static void SaveShot(int width, int height, const void *pixels, int pitch);	// 32 bits each: blue, green, red

	static void NotePacket(const void *data, int size);	// one that is sent: a line in packets.txt when several instances take turns

	// Parts of this frame's line.
	static void Begin(const char *name);
	static void Add(const void *data, int size);
	static void End();
	[[gnu::format(printf, 1, 2)]] static void Note(const char *format, ...);           // for people to read, part of the line but not of the hash

	static void EndFrame();

private:
	struct Line {
		unsigned int First, Last;
		unsigned char Keys[8];
		int NumKeys;
	};

	static void Init();
	static void LoadScript(const char *name);
	static void WaitForTurn();

	static int State;                                    // 0 until the environment is read, then 1 or -1
	static unsigned int Frame;
	static unsigned int NumFrames;
	static unsigned long long Time;                      // in ticks
	static unsigned int Hash;                            // of the frame
	static unsigned int PartHash;
	static Line Lines[MaxLines];
	static int NumLines;
	static unsigned int Shots[MaxShots];
	static int NumShots;
};

#endif
