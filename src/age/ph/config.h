// The file, class and method names are those of later versions of the engine, as far as we know them: not proven here.
#ifndef PH_CONFIG_H
#define PH_CONFIG_H

class phConfig {
public:
	// Our names, for IsDebugFlagOn. IsDebugOn takes the number of the bit.
	enum { DEBUG_EMPTY = 1, DEBUG_BAD_POLYGONS = 2, DEBUG_REMOVE_POLYGONS = 4, DEBUG_CHECK_POLYGONS = 8 };

	static void EnableRefCounting();
	static bool IsRefCountingEnabled() { return RefCountingEnabled; }
	static bool IsDebugOn(int bit) { return (DebugFlags >> bit) & 1; }	// our name
	static bool IsDebugFlagOn(int flag) { return (DebugFlags & flag) != 0; }	// our name, not inlined at 0x0057FDB0
	static void SetDebug(int bit, bool on)	// our name
	{
		if (on)
			DebugFlags |= 1 << bit;
		else
			DebugFlags &= ~(1 << bit);
	}

private:
	static unsigned int DebugFlags;
	static bool RefCountingEnabled;
};

#endif
