// The file name is in the exe; the members' names are ours.
#ifndef ATL_ARRAY_H
#define ATL_ARRAY_H

#include "core/new.h"

// The path that the exe holds with each allocation. The engine and a few files of the game include this file by another path.
#ifndef ATL_ARRAY_FILE
#define ATL_ARRAY_FILE "../../../age/src\\atl/array.h"
#endif

// An array that grows by eight elements at a time.
template <class T> class atArray {
public:
	atArray() { Data = 0; Count = 0; Size = 0; }
	~atArray() { delete[] Data; }

	atArray &operator=(const atArray &array)
	{
		if (this != &array) {
			delete[] Data;
			Copy(array);
		}
		return *this;
	}
	T &operator[](int index) { return Data[index]; }
	const T &operator[](int index) const { return Data[index]; }
	int GetCount() const { return Count; }
	int GetSize() const { return Size; }

	void Clear() { delete[] Data; Data = 0; Count = 0; Size = 0; }

	T &Last() { return Data[Count - 1]; }

	void SetCount(int count)
	{
		if (count > Count)
			Resize(count);
		Count = count;
	}
	T &Append();
	void Append(T value) { Append() = value; }
	T *Resize(int size);
	void Reallocate(int count);          // the elements are lost
	void RemoveLast() { Count--; }
	void Delete(int index)
	{
		for (int i = index; i < Count - 1; i++)
			Data[i] = Data[i + 1];
		Count--;
	}

private:
	void Copy(const atArray &array);

	T *Data;                             // +0x00
	unsigned short Count;                // +0x04
	unsigned short Size;                 // +0x06
};

template <class T> inline T &atArray<T>::Append()
{
	if (Count == Size)
		Resize(Size + 8);
	return Data[Count++];
}

template <class T> inline T *atArray<T>::Resize(int size)
{
	T *data = 0;
	if (size > 0)
#line 119 ATL_ARRAY_FILE
		data = NEW T[size];
	int count = size < Count ? size : Count;
	for (int i = 0; i < count; i++)
		data[i] = Data[i];
	Size = size;
	Count = count;
	delete[] Data;
	Data = data;
	return Data;
}

template <class T> void atArray<T>::Reallocate(int count)
{
	if (count > Count) {
		delete[] Data;
		if (count % 8 != 0)
			Size = count / 8 * 8 + 8;
		else
			Size = count;
#line 154 ATL_ARRAY_FILE
		Data = NEW T[Size];
	}
	Count = count;
}

template <class T> void atArray<T>::Copy(const atArray<T> &array)
{
	Size = Count = array.Count;
#line 257 ATL_ARRAY_FILE
	Data = NEW T[Count];
	for (int i = 0; i < Count; i++)
		Data[i] = array.Data[i];
}

#endif
