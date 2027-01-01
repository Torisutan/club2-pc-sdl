// Names: datCallback in OpenMM2, code/midtown2/data7/datcallback.h (GPL-3.0), and the Midtown Madness 2 linker map.
#ifndef DATA_CALLBACK_H
#define DATA_CALLBACK_H

#include "data/base.h"

// A function, or a method with its object, to call later. The third argument of the constructors is passed to it first.
class datCallback {
public:
	datCallback();
	datCallback(void (datBase::*method)(), datBase *object);
	datCallback(void (datBase::*method)(void *), datBase *object, void *parameter, bool passData);
	datCallback(void (datBase::*method)(void *, void *), datBase *object, void *parameter);
	datCallback(void (*function)());

	void Call(void *data);

	bool IsSet() const { return Type != None; }          // our name
	void SetParameter(void *parameter) { Parameter = parameter; }	// our name

	bool operator==(const datCallback &callback) const { return Function == callback.Function && Object == callback.Object; }

private:
	enum { None, NoArguments, PassParameter, PassBoth, PassData };	// our names

	datBase *Object;                                     // +0x00, 0 for a plain function
	union {                                              // +0x04
		void (*Function)();
		void (*Function1)(void *);
		void (*Function2)(void *, void *);
		void (datBase::*Method)();
		void (datBase::*Method1)(void *);
		void (datBase::*Method2)(void *, void *);
	};
	void *Parameter;                                     // +0x08
	int Type;                                            // +0x0C
};

// Does nothing. 0x00860608
extern datCallback NullCallback;

// A list of callbacks without duplicates. The names of the class and its members are ours.
class datCallbackArray {
public:
	datCallbackArray(datCallback *callbacks, int size);

	void Add(const datCallback &callback);
	void Call(bool clear, void *data);

private:
	datCallback *Callbacks;                              // +0x00
	unsigned short Count;                                // +0x04
	unsigned short Size;                                 // +0x06
};

#endif
