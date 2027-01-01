// Names: see eventq.h.
#include "eventq.h"


ioEvent ioEventQueue::Q[MaxEvents];
int ioEventQueue::m_Head;
int ioEventQueue::m_Tail;

// 0x00606030
void ioEventQueue::Queue(ioEvent::ioEventType type, int x, int y, int modifiers)
{
	// a move after a move replaces it
	if (m_Head != m_Tail && type == ioEvent::MOUSE_MOVE && Q[m_Head].Type == ioEvent::MOUSE_MOVE) {
		Q[m_Head].X = x;
		Q[m_Head].Y = y;
		return;
	}

	int next = (m_Head + 1) & (MaxEvents - 1);
	if (next != m_Tail) {
		Q[next].Type = type;
		Q[next].X = x;
		Q[next].Y = y;
		Q[next].Modifiers = modifiers;
		m_Head = next;
	}
}
