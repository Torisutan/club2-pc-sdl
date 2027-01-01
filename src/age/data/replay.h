#ifndef DATA_REPLAY_H
#define DATA_REPLAY_H

class datMemStream;

// The input of a race, stored so that the race can be played again.
class datReplay {
public:
	static void Reset();
	static int GetByte();
	static int GetShort();
	static int GetInt();
	static void RecordByte(unsigned char value);
	static void RecordShort(short value);
	static void RecordInt(int value);
	static bool IsPlaying() { return File && Playback; }		// our name
	static float GetFloat() { int value = GetInt(); return *(float *)&value; }		// our name
	static void RecordFloat(float value) { RecordInt(*(int *)&value); }		// our name
	static void Close();
	static void BeginFrame();
	static bool EndFrame();
	static bool BeginRecord(datMemStream *file);
	static bool BeginPlayback(datMemStream *file);

	static datMemStream *File;
	static bool Playback;
	static int FramesRecorded;
};

#endif
