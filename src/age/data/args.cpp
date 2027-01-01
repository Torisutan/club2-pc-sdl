// The file name is in the exe, next to its allocations.
#include "data/args.h"
#include "core/new.h"
#include "data/string.h"
#include <stdlib.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

// The values of one option. The names of this struct and its members are ours.
struct datArgValues {
	unsigned int Count;
	char **Values;

	datArgValues() { Count = 0; Values = 0; }
};

const char datArgParser::CMD_OPTION_PREFIX = '-';
char **datArgParser::Argv;
int datArgParser::Argc;
HashTable datArgParser::ArgHash(101, false, 32, true, false);

// 0x00612940
void datArgParser::Init(int argc, char **argv)
{
	Argc = argc;
	Argv = argv;
	int i = 0;
	while (Argv && i < argc) {
		if (argv[i][0] == CMD_OPTION_PREFIX && !ArgHash.Access(argv[i] + 1)) {
			char *equals = strchr(argv[i], '=');
#line 88
			datArgValues *option = NEW datArgValues;
			option->Count = equals != 0;

			// A minus sign before a digit is a negative number, not an option.
			int next = i + 1;
			while (next < argc && (argv[next][0] != CMD_OPTION_PREFIX || (argv[next][1] >= '0' && argv[next][1] <= '9'))) {
				option->Count++;
				next++;
			}

			if (equals) {
				*equals = 0;
				ArgHash.Insert(argv[i] + 1, option);
				argv[i] = equals + 1;
			} else {
				ArgHash.Insert(argv[i] + 1, option);
			}

			int first = equals == 0;
#line 113
			option->Values = NEW char *[option->Count];
			for (unsigned int j = 0; j < option->Count; j++)
				option->Values[j] = StringDuplicate(argv[i + first + j], __FILE__, __LINE__);
			i = next;
		} else {
			i++;
		}
	}
	ArgHash.MakePermanent();
}

// 0x00612AB0
void datArgParser::RestoreFromArchive(char *archive)
{
	Argc = 0;
	Argv = 0;

	char *s = archive;
	while (*s && *s != ' ')
		s++;
	if (*s) {
		*s = 0;
#line 211
		Argv = NEW char *[1];
		char *program = NEW char[strlen(archive) + 1];
		strcpy(program, archive);
		Argv[0] = program;
		*s++ = ' ';
	}

	while (*s) {
		while (*s && *s != CMD_OPTION_PREFIX)
			s++;
		if (*s == CMD_OPTION_PREFIX) {
			Argc++;
			char *end = s;
			while (*end && *end != '=' && *end != ' ')
				end++;
			if (*end)
				*end++ = 0;

			char *name = s + 1;
			if (ArgHash.Access(name)) {
				s = end;
			} else {
#line 249
				datArgValues *option = NEW datArgValues;
				option->Count = 0;
				s = end;
				while (*s && *s != CMD_OPTION_PREFIX) {
					option->Count++;
					while (*s && *s != '=' && *s != ' ')
						s++;
					while (*s && (*s == '=' || *s == ' '))
						s++;
				}
				ArgHash.Insert(name, option);

#line 273
				option->Values = NEW char *[option->Count];
				for (unsigned int i = 0; i < option->Count; i++) {
					char *value = end;
					while (*end && *end != ' ')
						end++;
					if (*end)
						*end++ = 0;
#line 285
					option->Values[i] = StringDuplicate(value, __FILE__, __LINE__);
				}
			}
		}
	}
	ArgHash.MakePermanent();
}

// 0x00612CA0
int datArgParser::SaveToArchive(char *archive)
{
	HashPosition position;
	char *s = archive;

	if (archive) {
		bool more = ArgHash.GetFirstEntry(position);
		if (Argv && Argv[0]) {
			strcpy(s, Argv[0]);
			s += strlen(archive);
			strcpy(s, " ");
			s++;
		}
		while (more) {
			strcpy(s, "-");
			s++;
			strcpy(s, position.Name);
			s += strlen(position.Name);
			datArgValues *option = (datArgValues *)position.Data;
			if (option->Count) {
				strcpy(s, "=");
				s++;
				for (unsigned int i = 0; i < option->Count; i++) {
					strcpy(s, option->Values[i]);
					s += strlen(option->Values[i]);
					strcpy(s, " ");
					s++;
				}
			} else {
				strcpy(s, " ");
				s++;
			}
			more = ArgHash.GetNextEntry(position);
		}
		*s = 0;
		return s - archive + 1;
	}

	// Without a buffer, only count.
	bool more = ArgHash.GetFirstEntry(position);
	int size = strlen(Argv[0]) + 1;
	while (more) {
		size += strlen(position.Name) + 1;
		datArgValues *option = (datArgValues *)position.Data;
		if (option->Count) {
			size++;
			for (unsigned int i = 0; i < option->Count; i++)
				size += strlen(option->Values[i]) + 1;
		} else {
			size++;
		}
		more = ArgHash.GetNextEntry(position);
	}
	return size + 1;
}

// 0x00612E40
bool datArgParser::Get(const char *name)
{
	return ArgHash.Access(name) ? true : false;
}

// 0x00612E60
bool datArgParser::Get(const char *name, unsigned int index, int &value)
{
	datArgValues *option = (datArgValues *)ArgHash.Access(name);
	if (option && index < option->Count) {
		value = atoi(option->Values[index]);
		return true;
	}
	return false;
}

// 0x00612EA0
bool datArgParser::Get(const char *name, unsigned int index, float &value)
{
	datArgValues *option = (datArgValues *)ArgHash.Access(name);
	if (option && index < option->Count) {
		value = atof(option->Values[index]);
		return true;
	}
	return false;
}

// 0x00612EE0
bool datArgParser::Get(const char *name, unsigned int index, const char **value)
{
	datArgValues *option = (datArgValues *)ArgHash.Access(name);
	if (option && index < option->Count) {
		*value = option->Values[index];
		return true;
	}
	return false;
}

// 0x00612F10
int datArgParser::GetNum(const char *name)
{
	datArgValues *option = (datArgValues *)ArgHash.Access(name);
	return option ? option->Count : 0;
}

// 0x00612F30
void datArgParser::Kill()
{
	HashPosition position;
	bool more = ArgHash.GetFirstEntry(position);
	while (more) {
		datArgValues *option = (datArgValues *)position.Data;
		if (option) {
			while (option->Count) {
				option->Count--;
				delete[] option->Values[option->Count];
			}
			delete[] option->Values;
			delete option;
		}
		more = ArgHash.GetNextEntry(position);
	}
	ArgHash.Kill();
}
