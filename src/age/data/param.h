// The file name, the class and its members have our names.
#ifndef DATA_PARAM_H
#define DATA_PARAM_H

// One command line option, declared as a global in the file that reads it. ArchInit fills in the values.
class datParam {
public:
	// index is the place of an argument without a name, or 0 for an option (-name).
	datParam(int index, const char *name, const char *help);

	const char *Name;
	const char *Help;
	const char *Value;   // 0 when the option is not given, empty when it has no value
	int Index;
	datParam *Next;

	static datParam *First;
};

void ArchInit(int argc, char **argv);

#endif
