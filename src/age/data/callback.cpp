// Names: Midtown Madness 2 linker map (callback.obj).
#include "data/callback.h"
#include <string.h>


// The tables are in front of the variable or behind it in memory: two arrays of their own, 0x00860308 and 0x00860508.
static datCallback ResetCallbackTable[32];
static datCallback FrameCallbackTable[16];

datCallbackArray ResetCallbacks(ResetCallbackTable, 32);	// 0x00860300, called before the device is reset
datCallback NullCallback;                                // 0x00860608
datCallbackArray gfxFrameCallbacks(FrameCallbackTable, 16);	// 0x00860618

// 0x006143A0
datCallback::datCallback()
{
	memset((void *)this, 0, sizeof(*this));
}

// 0x006143C0
datCallback::datCallback(void (datBase::*method)(), datBase *object)
{
	Method = method;
	Type = NoArguments;
	Object = object;
	Parameter = 0;
}

// 0x006143E0
datCallback::datCallback(void (datBase::*method)(void *), datBase *object, void *parameter, bool passData)
{
	Method1 = method;
	Type = passData ? PassData : PassParameter;
	Object = object;
	Parameter = parameter;
}

// 0x00614410
datCallback::datCallback(void (datBase::*method)(void *, void *), datBase *object, void *parameter)
{
	Method2 = method;
	Type = PassBoth;
	Object = object;
	Parameter = parameter;
}

// 0x00614430
datCallback::datCallback(void (*function)())
{
	Function = function;
	Type = NoArguments;
	Object = 0;
	Parameter = 0;
}

// 0x00614450
void datCallback::Call(void *data)
{
	if (Type == None)
		return;
	if (Object) {
		if (Type == NoArguments)
			(Object->*Method)();
		else if (Type == PassParameter)
			(Object->*Method1)(Parameter);
		else if (Type == PassData)
			(Object->*Method1)(data);
		else if (Type == PassBoth)
			(Object->*Method2)(Parameter, data);
	} else {
		if (Type == NoArguments)
			Function();
		else if (Type == PassParameter)
			Function1(Parameter);
		else if (Type == PassData)
			Function1(data);
		else if (Type == PassBoth)
			Function2(Parameter, data);
	}
}

// 0x006144E0
datCallbackArray::datCallbackArray(datCallback *callbacks, int size)
{
	Callbacks = callbacks;
	Count = 0;
	Size = (unsigned short)size;
}


// 0x00614500
void datCallbackArray::Add(const datCallback &callback)
{
	for (int i = 0; i < Count; i++)
		if (Callbacks[i] == callback)
			return;
	Callbacks[Count] = callback;
	Count++;
}

// 0x00614560
void datCallbackArray::Call(bool clear, void *data)
{
	int i = Count;
	while (i--)
		Callbacks[i].Call(data);
	if (clear)
		Count = 0;
}
