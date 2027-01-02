// Names: datParser and datParserRecord in OpenMM2, code/midtown2/data7 (GPL-3.0). The values of EnumType and
// Quiet are our names. mc2hook lists the types that AddValue takes.
#ifndef DATA_PARSER_H
#define DATA_PARSER_H

class Stream;
class Vector2;
class Vector3;
class Vector4;
class datBaseTokenizer;
class datCallback;

class datParserRecord {
public:
	enum { NameSize = 64 };
	enum EnumType { String, Bool, Char, UnsignedChar, Short, Int, Float, Vec2, Vec3, Vec4, Parser };

	datParserRecord() { Type = 0; Name[0] = 0; Data = 0; Callback = 0; Next = 0; }
	virtual ~datParserRecord();

	int Type;
	unsigned short Count;
	unsigned short Size;	// of a string's buffer
	char Name[NameSize];
	void *Data;
	datCallback *Callback;
	datParserRecord *Next;
};

// A list of named values that is read from and written to a text or binary file.
class datParser {
public:
	datParser(const char *name);
	virtual ~datParser();

	datParser *AddParser(const char *name, datCallback *callback = 0);
	void AddValue(const char *name, bool *value, int count = 1) { AddRecord(datParserRecord::Bool, name, value, (unsigned short)count, 0); }
	void AddValue(const char *name, unsigned char *value, int count = 1) { AddRecord(datParserRecord::UnsignedChar, name, value, (unsigned short)count, 0); }
	void AddValue(const char *name, short *value, int count = 1) { AddRecord(datParserRecord::Short, name, value, (unsigned short)count, 0); }
	void AddValue(const char *name, int *value, int count = 1) { AddRecord(datParserRecord::Int, name, value, (unsigned short)count, 0); }
	void AddValue(const char *name, float *value, int count = 1, datCallback *callback = 0) { AddRecord(datParserRecord::Float, name, value, (unsigned short)count, callback); }
	void AddValue(const char *name, Vector2 *value, int count = 1, datCallback *callback = 0) { AddRecord(datParserRecord::Vec2, name, value, (unsigned short)count, callback); }
	void AddValue(const char *name, Vector3 *value, int count = 1, datCallback *callback = 0) { AddRecord(datParserRecord::Vec3, name, value, (unsigned short)count, callback); }
	void AddValue(const char *name, Vector4 *value, int count = 1, datCallback *callback = 0) { AddRecord(datParserRecord::Vec4, name, value, (unsigned short)count, callback); }
	void AddString(const char *name, char *value, int size) { AddRecord(datParserRecord::String, name, value, 1, 0).Size = (unsigned short)size; }	// our name

	bool Load(datBaseTokenizer &tokenizer);
	bool Load(Stream *stream, const char *name);
	bool Load(const char *dir, const char *name, const char *extension);
	bool Save(datBaseTokenizer &tokenizer, const char *name);
	bool Save(Stream *stream, const char *name, bool binary);
	bool Save(const char *dir, const char *name, const char *extension, bool binary);

private:
	datParserRecord &AddRecord(int type, const char *name, void *data, unsigned short count, datCallback *callback);
	void Read(datBaseTokenizer &tokenizer);
	void Write(datBaseTokenizer &tokenizer, const char *name);
	void Indent(datBaseTokenizer &tokenizer);

	char Name[64];
	int Count;
	int Unknown48;
	datParserRecord *First;
	int Unknown50;
	int Depth;
	bool Quiet;	// no warning about a name that is not in the list
};

#endif
