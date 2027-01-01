// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "ui/variable.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x0055E950
int uiVariable::GetType()
{
	return ValueType;
}

// 0x0055E960
int uiVariable::GetInteger()
{
	return IntegerValue;
}

// 0x0055E970
const char *uiVariable::GetString()
{
	return StringValue.Get();
}

// 0x0055EC20
void uiVariable::SetInteger(const datRef<uiEventData> &data)
{
	if (ValueType != Integer || IntegerValue != static_cast<uiIntegerEventData &>(*data).Value) {
		IntegerValue = static_cast<uiIntegerEventData &>(*data).Value;
		ValueType = Integer;
		SendEvent(uiVariableIntegerSet, data);
	}
}

// 0x0055EC60
void uiVariable::SetString(const datRef<uiEventData> &data)
{
	if (ValueType != String || strcmp(StringValue.Get(), static_cast<uiStringEventData &>(*data).Value)) {
		StringValue = static_cast<uiStringEventData &>(*data).Value;
		ValueType = String;
		SendEvent(uiVariableStringSet, data);
	}
}

// 0x0055ECE0
void uiVariable::Clear()
{
	if (ValueType != None) {
		ValueType = None;
		SendEvent(uiVariableCleared, 0);
	}
}

// 0x0055ED20
uiVariable::~uiVariable()
{
}

// 0x0055EDF0
void uiVariable::CreateData(int stringLength)
{
#line 36
	IntegerData = NEW uiIntegerEventData;
	StringData = NEW uiStringEventData;
}


template <class T> inline void CheckReferences(datRef<T> data) {}

// 0x0055EEA0
void uiVariable::SetInteger(int value)
{
	IntegerData->Value = value;
	CheckReferences(IntegerData);
	SetInteger(datRef<uiEventData>(IntegerData));
	CheckReferences(IntegerData);
}


// 0x0055EF10
void uiVariable::SetString(const char *string)
{
	StringData->Value = string;
	CheckReferences(StringData);
	SetString(datRef<uiEventData>(StringData));
	CheckReferences(StringData);
}

// 0x0055EF80
uiVariable::uiVariable(const char *name, int stringLength, const uiRef<uiMaster> &master)
	: uiWidget(name, master, true, true), IntegerValue(0), StringValue(stringLength), ValueType(None)
{
	CreateData(stringLength);
}

// 0x0055EFF0
void uiVariable::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (IsActive()) {
		uiEventData *object = data;
		switch (event) {
		case uiVariableSetInteger:
			if (object)
				SetInteger(object);
			break;
		case uiVariableSetString:
			if (object)
				SetString(object);
			break;
		case uiVariableClear:
			Clear();
			break;
		default:
			uiWidget::HandleEvent(sender, event, data);
			break;
		}
	} else
		uiWidget::HandleEvent(sender, event, data);
}
