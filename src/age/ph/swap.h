// The file name and Swap are our names.
#ifndef PH_SWAP_H
#define PH_SWAP_H

inline void Swap(int &a, int &b)
{
	int old = a;
	a = b;
	b = old;
}

// Not inlined: 0x005902A0 for a pointer, 0x005902C0 for a phContactObject and 0x005902F0 for a Vector3 and 0x005A05E0 for a
// Matrix34.
template<class T> void Swap(T &a, T &b)
{
	T old = a;
	a = b;
	b = old;
}

#endif
