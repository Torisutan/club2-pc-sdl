// ArchInit is a function of the Midtown Madness 2 linker map; PrintUsage is a community name.
#include "data/param.h"
#include "core/output.h"
#include <string.h>


datParam *datParam::First;

static const char *ProgramName;
static bool UsagePrinted;
static char NoValue[1];

// 0x00612FB0
datParam::datParam(int index, const char *name, const char *help)
{
	Index = index;
	Name = name;
	Help = help;
	Value = 0;
	Next = First;
	First = this;
}

// 0x00612FE0
void PrintUsage()
{
	if (UsagePrinted)
		return;
	UsagePrinted = true;

	int count = 0;
	datParam *param;
	for (param = datParam::First; param; param = param->Next)
		if (param->Index && count < param->Index)
			count = param->Index;

	if (count) {
		Printf("%s ", ProgramName);
		for (int i = 0; i < count; i++)
			for (param = datParam::First; param; param = param->Next)
				if (i + 1 == param->Index)
					Printf("%s ", param->Name);
		Printf("[options]\nWhere [options] are one or more of:\n");
	}

	// First the arguments without a name, then the options.
	for (int pass = 0; pass < 2; pass++) {
		for (param = datParam::First; param; param = param->Next) {
			int column;
			if (!param->Index && pass) {
				Printf("-%s: ", param->Name);
				column = strlen(param->Name) + 3;
			} else if (param->Index && !pass) {
				Printf("%s: ", param->Name);
				column = strlen(param->Name) + 2;
			} else {
				continue;
			}
			while (column < 10) {
				Printf(" ");
				column++;
			}

			// Wrap the help text at spaces and minus signs.
			int width = 79 - column;
			const char *s = param->Help;
			while (*s) {
				const char *word = s;
				while (s[1] && s[1] != ' ' && *s != '-')
					s++;
				if (s - word >= width) {
					Printf("\n");
					for (int i = 0; i < 10; i++)
						Printf(" ");
					width = 69;
				}
				while (word <= s) {
					Printf("%c", *word++);
					width--;
				}
				s++;
				if (*s == ' ') {
					s++;
					width--;
					if (width > 1)
						Printf(" ");
				}
			}
			Printf("\n");
		}
	}
}

// 0x00613210
void ArchInit(int argc, char **argv)
{
	if (argc && argv)
		ProgramName = argv[0];
	else
		ProgramName = "unknown";

	bool optionSeen = false;
	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "-help")) {
			PrintUsage();
		} else {
			// A minus sign before a digit is a negative number, not an option.
			bool isValue = argv[i][0] != '-' || (argv[i][1] >= '0' && argv[i][1] <= '9');
			if (isValue) {
				if (!optionSeen)
					for (datParam *param = datParam::First; param; param = param->Next)
						if (param->Index == i)
							param->Value = argv[i];
			} else {
				const char *option = argv[i] + 1;
				optionSeen = true;
				for (datParam *param = datParam::First; param; param = param->Next)
					if (!param->Index) {
						int length = strlen(param->Name);
						if (!_strnicmp(option, param->Name, length) && (!option[length] || option[length] == '=')) {
							param->Value = !option[length] ?
								(i + 1 < argc && (argv[i + 1][0] != '-' || (argv[i + 1][1] >= '0' && argv[i + 1][1] <= '9')) ?
									argv[i + 1] : NoValue) :
								option + length + 1;
						}
					}
			}
		}
	}
}
