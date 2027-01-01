// Names: datParser in OpenMM2, code/midtown2/data7/datparser.h (GPL-3.0), and the Midtown Madness 2 linker map.
// The file name is in the exe, next to its allocations.
#include "data/parser.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/callback.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"
#include <string.h>


int (*StringCompare)(const char *, const char *) = strcmp;	// our name; only used here

// #line gives an allocation its original line number, which the exe holds.

// 0x005E2920
datParser::datParser(const char *name)
{
	formatf(Name, sizeof(Name), "%s", name);
	Count = 0;
	First = 0;
	Unknown50 = 0;
	Depth = 0;
	Quiet = false;
}

// 0x005E2960
datParser::~datParser()
{
	datParserRecord *record = First;
	while (record) {
		datParserRecord *next = record->Next;
		delete record;
		record = next;
	}
}

// 0x005E2990
datParserRecord::~datParserRecord()
{
	if (Type == Parser)
		delete (datParser *)Data;
}

// 0x005E29B0
datParserRecord &datParser::AddRecord(int type, const char *name, void *data, unsigned short count, datCallback *callback)
{
#line 80
	datParserRecord *record = NEW datParserRecord;

	int length = 0;
	while (length < datParserRecord::NameSize - 1) {
		char c = *name++;
		if (!c)
			break;
		if (c != ' ')
			record->Name[length++] = c;
	}
	record->Name[length] = 0;
	record->Data = data;
	record->Type = type;
	record->Count = count;
	record->Callback = callback;

	if (!First) {
		First = record;
		Count++;
	} else {
		datParserRecord *last = First;
		while (last->Next)
			last = last->Next;
		last->Next = record;
		Count++;
	}
	return *record;
}

// 0x005E2A60
void datParser::Read(datBaseTokenizer &tokenizer)
{
	char token[64];
	tokenizer.GetToken(token, sizeof(token));
	while (token[0]) {
		if (!StringCompare(token, "}"))
			break;
		if (StringCompare(token, "{")) {
			datParserRecord *record;
			for (record = First; record; record = record->Next)
				if (!StringCompare(token, record->Name))
					break;

			if (!record) {
				if (!Quiet)
					Warningf("datParser::Read()- Unrecognized token '%s'", token);
				tokenizer.GetToken(token, sizeof(token));
				if (!StringCompare(token, "{")) {
					int depth = 1;
					do {
						tokenizer.GetToken(token, sizeof(token));
						if (!StringCompare(token, "{"))
							depth++;
						else if (!StringCompare(token, "}"))
							depth--;
					} while (depth);
				} else {
					tokenizer.SkipToEndOfLine();
				}
			} else {
				void *data = record->Data;
				int count = record->Count;
				switch (record->Type) {
				case datParserRecord::String:
					for (; count; count--, data = (char *)data + record->Size)
						tokenizer.GetToken((char *)data, record->Size);
					break;
				case datParserRecord::Bool:
					for (bool *value = (bool *)data; count; count--, value++)
						*value = tokenizer.GetInt() != 0;
					break;
				case datParserRecord::Char:
					for (char *value = (char *)data; count; count--, value++)
						*value = tokenizer.GetInt();
					break;
				case datParserRecord::UnsignedChar:
					for (unsigned char *value = (unsigned char *)data; count; count--, value++)
						*value = tokenizer.GetInt();
					break;
				case datParserRecord::Short:
					for (short *value = (short *)data; count; count--, value++)
						*value = tokenizer.GetInt();
					break;
				case datParserRecord::Int:
					for (int *value = (int *)data; count; count--, value++)
						*value = tokenizer.GetInt();
					break;
				case datParserRecord::Float:
					for (float *value = (float *)data; count; count--, value++)
						*value = tokenizer.GetFloat();
					break;
				case datParserRecord::Vec2:
					for (Vector2 *value = (Vector2 *)data; count; count--, value++)
						tokenizer.GetVector(*value);
					break;
				case datParserRecord::Vec3:
					for (Vector3 *value = (Vector3 *)data; count; count--, value++)
						tokenizer.GetVector(*value);
					break;
				case datParserRecord::Vec4:
					for (Vector4 *value = (Vector4 *)data; count; count--, value++)
						tokenizer.GetVector(*value);
					break;
				case datParserRecord::Parser:
					((datParser *)data)->Read(tokenizer);
					break;
				}
				if (record->Callback)
					record->Callback->Call(0);
			}
		}
		tokenizer.GetToken(token, sizeof(token));
	}
}

// 0x005E2D40
void datParser::Indent(datBaseTokenizer &tokenizer)
{
	for (int i = 0; i < Depth; i++)
		tokenizer.PutDelimiter(" ");
}

// 0x005E2DB0
datParser *datParser::AddParser(const char *name, datCallback *callback)
{
#line 73
	datParser *parser = NEW datParser(name);
	parser->Depth = Depth + 2;
	AddRecord(datParserRecord::Parser, name, parser, 1, callback);
	return parser;
}

// 0x005E2E00
bool datParser::Load(datBaseTokenizer &tokenizer)
{
	tokenizer.GetToken(Name, sizeof(Name));
	Read(tokenizer);
	return true;
}

// 0x005E2E30
bool datParser::Load(Stream *stream, const char *name)
{
	datMultiTokenizer tokenizer;
	return Load(tokenizer.GetReadTokenizer(name, stream, "type: a", "type: b"));
}

// 0x005E2E80
bool datParser::Load(const char *dir, const char *name, const char *extension)
{
	Stream *stream = ASSETP->Open(dir, name, extension, false, true);
	if (!stream)
		return false;
	Load(stream, name);
	stream->Close();
	return true;
}

// 0x005E2ED0
void datParser::Write(datBaseTokenizer &tokenizer, const char *name)
{
	tokenizer.Put("{\n", 0);
	for (datParserRecord *record = First; record; record = record->Next) {
		Indent(tokenizer);
		tokenizer.PutDelimiter("  ");
		tokenizer.Put(record->Name, 0);
		tokenizer.PutDelimiter(" ");

		int count = record->Count;
		void *data = record->Data;
		switch (record->Type) {
		case datParserRecord::String:
			for (; count; count--, data = (char *)data + record->Size)
				tokenizer.Put((char *)data, 1);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Bool:
			for (bool *value = (bool *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Char:
			for (char *value = (char *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::UnsignedChar:
			for (unsigned char *value = (unsigned char *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Short:
			for (short *value = (short *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Int:
			for (int *value = (int *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Float:
			for (float *value = (float *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Vec2:
			for (Vector2 *value = (Vector2 *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Vec3:
			for (Vector3 *value = (Vector3 *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Vec4:
			for (Vector4 *value = (Vector4 *)data; count; count--, value++)
				tokenizer.Put(*value);
			tokenizer.PutDelimiter("\n");
			break;
		case datParserRecord::Parser:
			((datParser *)data)->Write(tokenizer, name);
			break;
		}
	}
	Indent(tokenizer);
	tokenizer.Put("}\n", 0);
}

// 0x005E3180
bool datParser::Save(datBaseTokenizer &tokenizer, const char *name)
{
	tokenizer.Put(Name, 0);
	tokenizer.PutDelimiter(" ");
	Write(tokenizer, name);
	return true;
}

// 0x005E31C0
bool datParser::Save(Stream *stream, const char *name, bool binary)
{
	datMultiTokenizer tokenizer;
	datBaseTokenizer &writer = tokenizer.GetWriteTokenizer(name, stream, binary, binary ? "type: b" : "type: a");
	return Save(writer, name);
}

// 0x005E3220
bool datParser::Save(const char *dir, const char *name, const char *extension, bool binary)
{
	Stream *stream = ASSETP->Create(dir, name, extension, false);
	if (!stream) {
		char path[256];
		ASSETP->FullPath(path, sizeof(path), dir, name, extension);
		return false;
	}
	Save(stream, name, binary);
	stream->Close();
	return true;
}
