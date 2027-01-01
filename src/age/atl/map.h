// The file name is in the exe; the class and its members have our names.
#ifndef ATL_MAP_H
#define ATL_MAP_H

#include "core/new.h"

#include <string.h>

// The path that the exe holds with each allocation. The game includes this file by another path.
#ifndef ATL_MAP_FILE
#define ATL_MAP_FILE "..\\atl/map.h"
#endif

unsigned int atHash(const char *string);
unsigned int atHash(const class atString &string);
inline unsigned int atHash(const void *pointer) { return (unsigned int)pointer; }
unsigned short atNextPrime(unsigned short size);

// A hash table that owns copies of its keys. #line gives an allocation its original line number, which the exe holds.
template <class Key, class T> class atMap {
public:
	struct Node {
		Node(Key name, T data, Node *next) : Name(name), Data(data), Next(next) {}

		Key Name;                        // +0x00
		T Data;                          // +0x08
		Node *Next;                      // +0x0C
	};

	atMap() { Count = 0; Size = 0; Buckets = 0; }
	~atMap() { Kill(); }

	void Insert(const Key &key, const T &data);
	bool Delete(const Key &key);
	T *Access(const char *key);
	T *Access(const Key &key);
	void Kill();
	void Resize(unsigned short size);

	int GetSize() const { return Size; }
	int GetCount() const { return Count; }
	Node *GetBucket(int index) { return Buckets[index]; }

private:
	void Init();

	Node **Buckets;                      // +0x00
	unsigned short Size;                 // +0x04
	unsigned short Count;                // +0x06
};

template <class Key, class T> void atMap<Key, T>::Kill()
{
	for (unsigned int i = 0; i < Size; i++) {
		Node *node = Buckets[i];
		while (node) {
			Node *old = node;
			node = node->Next;
			delete old;
		}
	}
	delete[] Buckets;
	Buckets = 0;
	Count = 0;
	Size = 0;
}

template <class Key, class T> void atMap<Key, T>::Init()
{
	Size = 11;
#line 222 ATL_MAP_FILE
	Buckets = NEW Node *[11];
	for (unsigned int i = 0; i < Size; i++)
		Buckets[i] = 0;
}

template <class Key, class T> void atMap<Key, T>::Resize(unsigned short size)
{
#line 199 ATL_MAP_FILE
	Node **buckets = NEW Node *[size];
	for (unsigned int i = 0; i < size; i++)
		buckets[i] = 0;

	for (unsigned int j = 0; j < Size; j++) {
		Node *node = Buckets[j];
		while (node) {
			Node *old = node;
			node = node->Next;
			unsigned int bucket = atHash(old->Name) % size;
			old->Next = buckets[bucket];
			buckets[bucket] = old;
		}
	}

	Size = size;
	delete[] Buckets;
	Buckets = buckets;
}

template <class Key, class T> void atMap<Key, T>::Insert(const Key &key, const T &data)
{
	if (Size == 0)
		Init();
	if (++Count == Size)
		Resize(atNextPrime(Size));

	unsigned int bucket = atHash(key) % Size;
#line 136 ATL_MAP_FILE
	Buckets[bucket] = NEW Node(key, data, Buckets[bucket]);
}

template <class Key, class T> bool atMap<Key, T>::Delete(const Key &key)
{
	Node **link = &Buckets[atHash(key) % Size];
	while (*link) {
		if (key == (*link)->Name) {
			Node *node = *link;
			*link = (*link)->Next;
			delete node;
			Count--;
			return true;
		}
		link = &(*link)->Next;
	}
	return false;
}

template <class Key, class T> T *atMap<Key, T>::Access(const Key &key)
{
	if (Size == 0)
		return 0;

	for (Node *node = Buckets[atHash(key) % Size]; node; node = node->Next) {
		if (key == node->Name)
			return &node->Data;
	}
	return 0;
}

template <class Key, class T> T *atMap<Key, T>::Access(const char *key)
{
	if (Size == 0)
		return 0;

	for (Node *node = Buckets[atHash(key) % Size]; node; node = node->Next) {
		if (strcmp(key, node->Name) == 0)
			return &node->Data;
	}
	return 0;
}

#endif
