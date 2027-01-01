// The file name, uiVariable and the class names of the event data are in the exe. Every other name here is ours.
#ifndef UI_VARIABLE_H
#define UI_VARIABLE_H

#include "core/new.h"
#include "ui/string.h"
#include "ui/widget.h"

enum {
	uiVariableSetInteger = uiCommand | 9000,
	uiVariableSetString = uiCommand | 9010,
	uiVariableClear = uiCommand | 9200,
	uiVariableIntegerSet = uiNotice | 9000,
	uiVariableStringSet = uiNotice | 9010,
	uiVariableCleared = uiNotice | 9200
};

// The value of a variable.
class uiValueEventData : public uiEventData {
public:
	virtual const char *GetClassName() = 0;
	virtual bool IsClass(const char *name) { return !strcmp(GetClassName(), name); }
	virtual bool operator==(uiValueEventData &data) = 0;
	virtual bool operator<(uiValueEventData &data) = 0;
};

class uiIntegerEventData : public uiValueEventData {
public:
	uiIntegerEventData() { Value = 0; }

#line 52 "..\\ui/variable.h"
	virtual datRef<uiEventData> New() { return NEW uiIntegerEventData; }
	virtual const char *GetClassName() { return "IntegerEventData"; }
	virtual bool IsClass(const char *name) { if (!strcmp("IntegerEventData", name)) return true; return uiValueEventData::IsClass(name); }
	virtual bool operator==(uiValueEventData &data)
	{
		if (GetClassName() == data.GetClassName())
			return Value == static_cast<uiIntegerEventData &>(data).Value;
		return false;
	}
	virtual bool operator<(uiValueEventData &data)
	{
		if (GetClassName() == data.GetClassName())
			return Value < static_cast<uiIntegerEventData &>(data).Value;
		return false;
	}

	int Value;                           // +0x08
};

class uiStringEventData : public uiValueEventData {
public:
	uiStringEventData() { Value = ""; }

	// The original makes the wrong class here.
#line 75 "..\\ui/variable.h"
	virtual datRef<uiEventData> New() { return NEW uiIntegerEventData; }
	virtual const char *GetClassName() { return "ASCIIStringEventData"; }
	virtual bool IsClass(const char *name) { if (!strcmp("ASCIIStringEventData", name)) return true; return uiValueEventData::IsClass(name); }
	virtual bool operator==(uiValueEventData &data)
	{
		if (GetClassName() == data.GetClassName())
			return !strcmp(Value, static_cast<uiStringEventData &>(data).Value);
		return false;
	}
	virtual bool operator<(uiValueEventData &data)
	{
		if (GetClassName() == data.GetClassName())
			return strcmp(Value, static_cast<uiStringEventData &>(data).Value) < 0;
		return false;
	}

	const char *Value;                   // +0x08
};

// A number or a string that tells the other widgets when it changes.
class uiVariable : public uiWidget {
public:
	enum Type { None, Integer, String };

	uiVariable(const char *name, int stringLength, const uiRef<uiMaster> &master);
	~uiVariable();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual const char *GetClassName() { return "uiVariable"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiVariable", name)) return true; return uiWidget::IsClass(name); }

	int GetType();
	int GetInteger();
	const char *GetString();
	void SetInteger(const datRef<uiEventData> &data);
	void SetString(const datRef<uiEventData> &data);
	void SetInteger(int value);
	void SetString(const char *string);
	void Clear();

private:
	void CreateData(int stringLength);

	int IntegerValue;                    // +0x48
	uiString StringValue;                // +0x4C
	int ValueType;                       // +0x5C
	datRef<uiIntegerEventData> IntegerData;                // +0x60, sent with the events
	datRef<uiStringEventData> StringData;                  // +0x64
};

#endif
