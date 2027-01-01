// Names: ioEvent and ioEventQueue in the Midtown Madness 2 linker map and in OpenMM2, code/midtown2/io/ioevent.h (GPL-3.0).
// The event types have our names.
#ifndef INPUT_EVENTQ_H
#define INPUT_EVENTQ_H

struct ioEvent {
	enum ioEventType {
		MOUSE_MOVE,
		LEFT_DOWN,
		LEFT_UP,
		RIGHT_DOWN,
		RIGHT_UP,
		MIDDLE_DOWN,
		MIDDLE_UP,
		X1_DOWN,
		X1_UP,
		X2_DOWN,
		X2_UP,
		KEY_DOWN,
		CHARACTER,
		KEY_UP
	};

	ioEventType Type;       // +0x00
	int X;                  // +0x04
	int Y;                  // +0x08
	int Modifiers;          // +0x0C, the buttons of the mouse, the key or the character
};

// What the window received. Nothing in this game takes the events out again.
class ioEventQueue {
public:
	static void Queue(ioEvent::ioEventType type, int x, int y, int modifiers);

private:
	enum { MaxEvents = 32 };

	static int m_Tail;
	static ioEvent Q[MaxEvents];
	static int m_Head;
};

#endif
