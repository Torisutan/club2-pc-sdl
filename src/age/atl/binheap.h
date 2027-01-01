// The file name is in the exe; the class and its members have our names.
// Everything here gives the retail code for netSendQueue. MoveDown (0x005E5E80) is in docs/wip/binheap.h.
#ifndef ATL_BINHEAP_H
#define ATL_BINHEAP_H

#include "core/new.h"

// A priority queue: the node with the lowest key is always the first. The nodes are numbered from 1.
template <class Key, class T> class atBinHeap {
public:
	struct Node {
		Key Priority;                    // +0x00
		T Data;                          // +0x04
		Node **Owner;                    // +0x0C, always points to this node
	};

	atBinHeap(int size);
	~atBinHeap() { delete[] Nodes; }

	unsigned int GetCount() const { return Count; }
	bool IsFull() const { return Count == Size; }
	Node *GetFirst()
	{
		if (Count <= 0)
			return 0;
		return &Nodes[1];
	}

	void Insert(Key priority, const T &data);
	bool RemoveFirst(Key &priority, T &data);
	void Remove(Node *node);
	Node *Find(const T &data);

private:
	void Swap(int i, int j);
	int MoveUp(unsigned int start);
	void MoveDown(unsigned int start);

	int Size;                            // +0x00
	unsigned int Count;                  // +0x04
	Node *Nodes;                         // +0x08
	Node *Unowned;                       // +0x0C, the owner of the nodes that nobody follows
};

template <class Key, class T> atBinHeap<Key, T>::atBinHeap(int size)
{
	Size = size;
	Count = 0;
#line 55 "..\\atl/binheap.h"
	Nodes = NEW Node[size + 1];
}

// 0x005E56A0
template <class Key, class T> inline void atBinHeap<Key, T>::Swap(int i, int j)
{
	Node &a = Nodes[i];
	Node &b = Nodes[j];
	Key priority = a.Priority;
	T data = a.Data;
	Node **owner = a.Owner;
	a.Priority = b.Priority;
	a.Data = b.Data;
	a.Owner = b.Owner;
	b.Priority = priority;
	b.Data = data;
	b.Owner = owner;
	*a.Owner = &a;
	*b.Owner = &b;
}

// 0x005E5FC0
template <class Key, class T> int atBinHeap<Key, T>::MoveUp(unsigned int start)
{
	Key priority = Nodes[start].Priority;
	T data = Nodes[start].Data;
	Node **owner = Nodes[start].Owner;
	unsigned int index = start;
	unsigned int parent = index >> 1;
	while (index > 1 && Nodes[parent].Priority > priority) {
		Nodes[index].Priority = Nodes[parent].Priority;
		Nodes[index].Data = Nodes[parent].Data;
		Nodes[index].Owner = Nodes[parent].Owner;
		*Nodes[index].Owner = &Nodes[index];
		index = parent;
		parent >>= 1;
	}
	if (index != start) {
		Nodes[index].Priority = priority;
		Nodes[index].Data = data;
		Nodes[index].Owner = owner;
		*Nodes[index].Owner = &Nodes[index];
	}
	return index;
}

// 0x005E60E0
template <class Key, class T> void atBinHeap<Key, T>::Remove(Node *node)
{
	if (Count > 0) {
		int index = node - Nodes;
		Swap(index, Count);
		Count--;
		MoveUp(index);
		MoveDown(index);
	}
}

// 0x005E5660
template <class Key, class T> typename atBinHeap<Key, T>::Node *atBinHeap<Key, T>::Find(const T &data)
{
	for (unsigned int i = 1; i <= Count; i++) {
		if (Nodes[i].Data == data)
			return &Nodes[i];
	}
	return 0;
}

template <class Key, class T> inline void atBinHeap<Key, T>::Insert(Key priority, const T &data)
{
	Count++;
	Nodes[Count].Priority = priority;
	Nodes[Count].Data = data;
	Nodes[Count].Owner = &Unowned;
	*Nodes[Count].Owner = &Nodes[Count];
	int index = MoveUp(Count);
	*Nodes[index].Owner = &Nodes[index];
}

template <class Key, class T> inline bool atBinHeap<Key, T>::RemoveFirst(Key &priority, T &data)
{
	if (Count > 0) {
		priority = Nodes[1].Priority;
		data = Nodes[1].Data;
		Swap(1, Count);
		Count--;
		MoveDown(1);
		return true;
	}
	return false;
}

// The rest of src/age/atl/binheap.h.
// MoveDown (0x005E5E80): same steps, other registers (over 100 lines differ).
// 0x005E5E80
template <class Key, class T> void atBinHeap<Key, T>::MoveDown(unsigned int start)
{
	Key priority = Nodes[start].Priority;
	T data = Nodes[start].Data;
	Node **owner = Nodes[start].Owner;
	unsigned int index = start;
	unsigned int smallest = index;
	if (index * 2 <= Count && Nodes[index * 2].Priority < Nodes[index].Priority)
		smallest = index * 2;
	if (index * 2 + 1 <= Count && Nodes[index * 2 + 1].Priority < Nodes[smallest].Priority)
		smallest = index * 2 + 1;
	while (smallest != index) {
		Nodes[index].Priority = Nodes[smallest].Priority;
		Nodes[index].Data = Nodes[smallest].Data;
		Nodes[index].Owner = Nodes[smallest].Owner;
		*Nodes[index].Owner = &Nodes[index];
		Nodes[smallest].Priority = priority;
		index = smallest;
		if (index * 2 <= Count && Nodes[index * 2].Priority < Nodes[index].Priority)
			smallest = index * 2;
		if (index * 2 + 1 <= Count && Nodes[index * 2 + 1].Priority < Nodes[smallest].Priority)
			smallest = index * 2 + 1;
	}
	if (index != start) {
		Nodes[index].Data = data;
		Nodes[index].Owner = owner;
		*Nodes[index].Owner = &Nodes[index];
	}
}

#endif
