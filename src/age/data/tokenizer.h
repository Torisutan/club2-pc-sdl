#ifndef DATA_TOKENIZER_H
#define DATA_TOKENIZER_H

// Class and most method names: datBaseTokenizer and its subclasses in OpenMM2, code/midtown2/data7/dat*tokenizer.h (GPL-3.0),
// and the Midtown Madness 2 linker map. The names that Midtown Madness 2 does not have are ours: IsBinary, MatchIToken, CheckIToken,
// MatchIInt, MatchIFloat, MatchIVector, StartBlock, EndBlock, StartLine, EndLine, Indent, PutIndent, PutByte, PutShort and the
// data members.

class Stream;
class Vector2;
class Vector3;
class Vector4;
class Vec3;
class Vec4;

class datBaseTokenizer {
public:
	void Init(const char *name, Stream *stream);
	Stream *GetStream() const { return File; }	// our name, as is the next
	const char *GetName() const { return Name; }	// not inlined at 0x005D3E30

	virtual bool IsBinary() = 0;
	virtual int GetToken(char *buffer, int size);

	// The versions with an I ignore the case.
	void MatchToken(const char *expected);
	void MatchIToken(const char *expected);
	bool CheckToken(const char *expected, bool consume = true);
	bool CheckIToken(const char *expected, bool consume = true);
	int GetTokenToChar(char *buffer, int size, char end);
	// The next line that is not empty. Our name. The compiler's own copy is at 0x0047C950.
	int GetLine(char *buffer, int size)
	{
		int length;
		do
			length = GetTokenToChar(buffer, size, '\n');
		while (length == 0);
		return length;
	}
	void SkipToEndOfLine();

	virtual int GetByte() = 0;
	virtual int GetShort() = 0;
	virtual int GetInt() = 0;
	virtual float GetFloat() = 0;
	virtual void GetVector(Vector2 &v) = 0;
	virtual void GetVector(Vector3 &v) = 0;
	virtual void GetVector(Vector4 &v) = 0;
	virtual void GetVector(Vec3 &v) = 0;
	virtual void GetVector(Vec4 &v) = 0;
	virtual void GetDelimiter(const char *delimiter) = 0;

	virtual int MatchInt(const char *name) = 0;
	virtual float MatchFloat(const char *name) = 0;
	virtual void MatchVector(const char *name, Vector2 &v) = 0;
	virtual void MatchVector(const char *name, Vector3 &v) = 0;
	virtual void MatchVector(const char *name, Vector4 &v) = 0;
	virtual void MatchVector(const char *name, Vec3 &v) = 0;
	virtual void MatchVector(const char *name, Vec4 &v) = 0;
	virtual int MatchIInt(const char *name) = 0;
	virtual float MatchIFloat(const char *name) = 0;
	virtual void MatchIVector(const char *name, Vector2 &v) = 0;
	virtual void MatchIVector(const char *name, Vector3 &v) = 0;
	virtual void MatchIVector(const char *name, Vector4 &v) = 0;
	virtual void MatchIVector(const char *name, Vec3 &v) = 0;
	virtual void MatchIVector(const char *name, Vec4 &v) = 0;

	virtual void StartBlock() = 0;
	virtual void EndBlock() = 0;
	virtual void StartLine() = 0;
	virtual void EndLine() = 0;
	virtual void Indent(int tabs) = 0;

	virtual bool Put(const char *string, unsigned int tabs) = 0;
	virtual bool Put(char ch);
	virtual bool Put(int value) = 0;
	virtual bool Put(float value) = 0;
	virtual bool Put(const Vector2 &v) = 0;
	virtual bool Put(const Vector3 &v) = 0;
	virtual bool Put(const Vector4 &v) = 0;
	virtual bool PutDelimiter(const char *delimiter) = 0;
	virtual bool PutByte(int value) = 0;
	virtual bool PutShort(int value) = 0;
	[[gnu::format(printf, 2, 3)]] bool PutStr(const char *format, ...);

	static int CommentChar;

	const char *Name;                    // +0x04

protected:
	enum { MaxPushedBack = 128 };

	void SkipComment();

	int Line;                            // +0x08
	Stream *File;                        // +0x0C
	int CurrentChar;                     // +0x10
	int PushedBackCount;                 // +0x14
	char PushedBack[MaxPushedBack];      // +0x18, last character first
	const char *Delimiters;              // +0x98, characters that end a token besides white space

private:
	void PushBack(const char *token, int length);
	int GetTokenCh();
};

class datAsciiTokenizer : public datBaseTokenizer {
public:
	datAsciiTokenizer() { IndentLevel = 0; }

	bool IsBinary() { return false; }
	int GetByte();
	int GetShort();
	int GetInt();
	float GetFloat();
	void GetVector(Vector2 &v);
	void GetVector(Vector3 &v);
	void GetVector(Vector4 &v);
	void GetVector(Vec3 &v);
	void GetVector(Vec4 &v);
	void GetDelimiter(const char *delimiter);
	int MatchInt(const char *name);
	float MatchFloat(const char *name);
	void MatchVector(const char *name, Vector2 &v);
	void MatchVector(const char *name, Vector3 &v);
	void MatchVector(const char *name, Vector4 &v);
	void MatchVector(const char *name, Vec3 &v);
	void MatchVector(const char *name, Vec4 &v);
	int MatchIInt(const char *name);
	float MatchIFloat(const char *name);
	void MatchIVector(const char *name, Vector2 &v);
	void MatchIVector(const char *name, Vector3 &v);
	void MatchIVector(const char *name, Vector4 &v);
	void MatchIVector(const char *name, Vec3 &v);
	void MatchIVector(const char *name, Vec4 &v);
	void StartBlock();
	void EndBlock();
	void StartLine();
	void EndLine();
	void Indent(int tabs) { IndentLevel += tabs; }
	bool Put(const char *string, unsigned int tabs);
	bool Put(int value);
	bool Put(float value);
	bool Put(const Vector2 &v);
	bool Put(const Vector3 &v);
	bool Put(const Vector4 &v);
	bool PutDelimiter(const char *delimiter);
	bool PutByte(int value);
	bool PutShort(int value);

private:
	void PutIndent(int tabs);

	int IndentLevel;                     // +0x9C
};

class datBinTokenizer : public datBaseTokenizer {
public:
	bool IsBinary() { return true; }
	int GetByte();
	int GetShort();
	int GetInt();
	float GetFloat();
	void GetVector(Vector2 &v);
	void GetVector(Vector3 &v);
	void GetVector(Vector4 &v);
	void GetVector(Vec3 &v);
	void GetVector(Vec4 &v);
	void GetDelimiter(const char *) {}
	int MatchInt(const char *name);
	float MatchFloat(const char *name);
	void MatchVector(const char *name, Vector2 &v);
	void MatchVector(const char *name, Vector3 &v);
	void MatchVector(const char *name, Vector4 &v);
	void MatchVector(const char *name, Vec3 &v);
	void MatchVector(const char *name, Vec4 &v);
	int MatchIInt(const char *name);
	float MatchIFloat(const char *name);
	void MatchIVector(const char *name, Vector2 &v);
	void MatchIVector(const char *name, Vector3 &v);
	void MatchIVector(const char *name, Vector4 &v);
	void MatchIVector(const char *name, Vec3 &v);
	void MatchIVector(const char *name, Vec4 &v);
	void StartBlock() {}
	void EndBlock() {}
	void StartLine() {}
	void EndLine() {}
	void Indent(int) {}
	bool Put(const char *string, unsigned int tabs);
	bool Put(int value);
	bool Put(float value);
	bool Put(const Vector2 &v);
	bool Put(const Vector3 &v);
	bool Put(const Vector4 &v);
	bool PutDelimiter(const char *) { return true; }
	bool PutByte(int value);
	bool PutShort(int value);
};

// Reads or writes either format. The first bytes of a file tell which one it is.
class datMultiTokenizer {
public:
	datMultiTokenizer();

	datBaseTokenizer &GetReadTokenizer(const char *name, Stream *stream, const char *asciiHeader, const char *binaryHeader);
	datBaseTokenizer &GetWriteTokenizer(const char *name, Stream *stream, bool binary, const char *header);

private:
	datAsciiTokenizer Ascii;             // +0x00
	datBinTokenizer Binary;              // +0xA0
};

class datTokenizer : public datAsciiTokenizer {
public:
	datTokenizer();
	datTokenizer(const char *name, Stream *stream);
};

#endif
