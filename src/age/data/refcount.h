// Names: datRefCount in mc2hook, mc2hook/age/data/refcount.h (MIT). The name datRef and its methods are ours.
#ifndef DATA_REFCOUNT_H
#define DATA_REFCOUNT_H

#include "data/base.h"

// An object that deletes itself when the last reference to it is gone.
class datRefCount : public datBase {
public:
	datRefCount();                       // 0x006060C0
	~datRefCount();                      // 0x006060B0

	virtual void IncRef() { RefCount++; }
	virtual void DecRef() { if (--RefCount == 0) delete this; }

protected:
	int RefCount;                        // +0x04
};

// Holds a reference to a datRefCount.
template <class T> class datRef {
public:
	datRef() { Object = 0; }
	datRef(T *object) { Object = object; if (Object) Object->IncRef(); }
	datRef(const datRef &ref) { Object = ref.Object; if (Object) Object->IncRef(); }
	~datRef() { if (Object) Object->DecRef(); }

	datRef &operator=(T *object)
	{
		if (object != Object) {
			if (Object)
				Object->DecRef();
			Object = object;
			if (Object)
				Object->IncRef();
		}
		return *this;
	}
	datRef &operator=(const datRef &ref) { return *this = ref.Object; }

	void Release() { if (Object) { Object->DecRef(); Object = 0; } }

	T *operator->() const { return Object; }
	T &operator*() const { return *Object; }
	operator T *() const { return Object; }

private:
	T *Object;
};

#endif
