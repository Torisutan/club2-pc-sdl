// Names: datArgParser in OpenMM2, code/midtown2/data7/datargparser.h (GPL-3.0), and the Midtown Madness 2 linker map.
#ifndef DATA_ARGS_H
#define DATA_ARGS_H

#include "data/hash.h"

// The command line as a table of options, each with its values: -name value value, or -name=value.
class datArgParser {
public:
	static void Init(int argc, char **argv);
	static void RestoreFromArchive(char *archive);
	static int SaveToArchive(char *archive);
	static bool Get(const char *name);
	static bool Get(const char *name, unsigned int index, int &value);
	static bool Get(const char *name, unsigned int index, float &value);
	static bool Get(const char *name, unsigned int index, const char **value);
	static int GetNum(const char *name);
	static void Kill();

	static const char CMD_OPTION_PREFIX;
	static char **Argv;
	static int Argc;

private:
	static HashTable ArgHash;
};

#endif
