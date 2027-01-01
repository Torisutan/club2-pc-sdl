// Names: ioMapper and Load are in an error message of the exe, and "pcmap" and the magic number CMAP in its data. The rest is ours.
#ifndef INPUT_MAPPER_H
#define INPUT_MAPPER_H

class Stream;

// The state of an action of the game, from 0 to 255. The functions here have our names, and Invert is a guess: nothing sets it.
struct ioValue {
	enum { Threshold = 0x7F };

	ioValue()
	{
		Value = 0;
		LastValue = 0;
		Frame = 0;
		Invert = 0;
	}
	void Reset()
	{
		Value = 0;
		LastValue = 0;
		Frame = 0;
	}

	bool IsDown() const { return (Value ^ Invert) > Threshold; }
	bool WasDown() const { return (LastValue ^ Invert) > Threshold; }
	bool IsPressed() const { return IsDown() && !WasDown(); }
	float GetAxis(float deadZone) const;                                  // from -1 to 1

	void Clear() { Value = LastValue = Frame = Invert = 0; }

	unsigned char Value;
	unsigned char LastValue;
	unsigned char Frame;            // of the last update
	unsigned char Invert;
};

// Turns keys, buttons and axes into actions.
class ioMapper {
public:
	enum { MaxMappings = 64 };

	enum Source {
		KEY,                    // the parameter is a scan code
		MOUSE_POSITION,         // 0 for x, 1 for y
		MOUSE_MOVE,             // 0 for x, 1 for y
		MOUSE_ALL_BUTTONS,      // a mask of buttons that must all be down
		MOUSE_ANY_BUTTON,       // a mask of buttons of which one must be down
		MOUSE_WHEEL,            // 0 for up, 1 for down
		PAD_ALL_BUTTONS,
		PAD_ANY_BUTTON,
		NOTHING,
		PAD_AXIS,               // 0 to 3 for left x, left y, right x, right y
		JOYSTICK_BUTTON,        // the number of the button
		JOYSTICK_AXIS,          // the number of the axis
		JOYSTICK_POV            // the number of the hat * 4 + 0 for up, 1 for right, 2 for down, 3 for left
	};

	ioMapper();

	void Map(int source, unsigned int parameter, ioValue *value);
	void Map(int source, unsigned int parameter1, unsigned int parameter2, ioValue *value);
	void Update();
	void Clear() { Count = 0; }
	void SetStick(int stick) { Port = stick; }
	int Find(const ioValue *value) const
	{
		for (int i = 0; i < Count; i++)
			if (value == Values[i])
				return i;
		return -1;
	}
	bool Load(Stream *stream, int version);
	bool Save(Stream *stream, int version);
	bool Load(const char *name, int version);
	bool Save(const char *name, int version);

	enum { MAGIC = 0x50414D43 };    // CMAP

	int Count;                              // +0x000
	int Port;                               // +0x004, of the pad or joystick
	int Sources[MaxMappings];               // +0x008
	unsigned int Parameters[MaxMappings];   // +0x108
	ioValue *Values[MaxMappings];           // +0x208
};

#endif
