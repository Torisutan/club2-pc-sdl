// The class and its names are ours; the queue is written out where mcGameState uses it.
#ifndef ATL_QUEUE_H
#define ATL_QUEUE_H

// A ring of a fixed size.
template <class T, int Size> class atQueue {
public:
	atQueue() { Tail = Head = Count = 0; }

	bool IsEmpty() const { return Count == 0; }
	bool IsFull() const { return Count == Size; }

	void Push(const T &item)
	{
		if (IsFull())
			return;
		if (++Tail == Size)
			Tail = 0;
		Items[Tail] = item;
		Count++;
	}

	T &Pop()
	{
		Count--;
		if (++Head == Size)
			Head = 0;
		return Items[Head];
	}

private:
	T Items[Size];
	int Tail;
	int Head;
	int Count;
};

#endif
