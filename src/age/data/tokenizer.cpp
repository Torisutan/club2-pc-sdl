// Class and method names: see tokenizer.h.
#include "tokenizer.h"
#include "stream.h"
#include "core/output.h"
#include "vector/vec.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int datBaseTokenizer::CommentChar = ';';

inline bool IsSpace(int ch)
{
	return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == 0;
}

// 0x00615160
void datBaseTokenizer::Init(const char *name, Stream *stream)
{
	Name = name;
	Line = 1;
	File = stream;
	CurrentChar = ' ';
	PushedBackCount = 0;
	PushedBack[0] = 0;
	Delimiters = 0;
}

// 0x00615190
void datBaseTokenizer::PushBack(const char *token, int length)
{
	PushedBackCount = length + 1;
	bool quoted = *token == '"';
	if (!quoted) {
		length += 2;
		PushedBackCount += 2;
		PushedBack[length--] = '"';
	}
	while (*token)
		PushedBack[length--] = *token++;
	if (!quoted)
		PushedBack[1] = '"';
	PushedBack[0] = ' ';
}

// 0x006151E0
int datBaseTokenizer::GetTokenCh()
{
	if (PushedBackCount)
		return PushedBack[--PushedBackCount];
	return File->FastGetCh();
}

// 0x00615210
void datBaseTokenizer::SkipComment()
{
	while (CurrentChar == CommentChar)
		while (CurrentChar != -1 && CurrentChar != '\n' && CurrentChar != '\r')
			CurrentChar = GetTokenCh();
}

// 0x00615250
int datBaseTokenizer::GetToken(char *buffer, int size)
{
	while (IsSpace(CurrentChar)) {
		if (CurrentChar == '\n')
			Line++;
		CurrentChar = GetTokenCh();
	}

	int length = 0;
	if (CurrentChar == '"') {
		CurrentChar = GetTokenCh();
		while (CurrentChar != -1 && CurrentChar != '"') {
			if (length < size - 1)
				buffer[length++] = (char)CurrentChar;
			CurrentChar = GetTokenCh();
		}
		CurrentChar = GetTokenCh();
	} else {
		while (CurrentChar != -1 && !IsSpace(CurrentChar) && !(Delimiters && strchr(Delimiters, CurrentChar))) {
			while (CurrentChar == CommentChar) {
				SkipComment();
				if (length)
					break;
				while (IsSpace(CurrentChar))
					CurrentChar = GetTokenCh();
			}
			if (CurrentChar != -1 && length < size - 1)
				buffer[length++] = (char)CurrentChar;
			CurrentChar = GetTokenCh();
		}
	}
	if (Delimiters && strchr(Delimiters, CurrentChar))
		CurrentChar = GetTokenCh();
	buffer[length] = 0;
	return length;
}

// 0x00615410
void datBaseTokenizer::MatchToken(const char *expected)
{
	char token[64];
	token[0] = 0;
	if (!GetToken(token, sizeof(token)) || strcmp(expected, token))
		Quitf("%s(%d): Expected '%s', got '%s'.", Name, Line, expected, token);
}

// 0x006154A0
void datBaseTokenizer::MatchIToken(const char *expected)
{
	char token[64];
	token[0] = 0;
	if (!GetToken(token, sizeof(token)) || stricmp(expected, token))
		Quitf("%s(%d): Expected '%s', got '%s'.", Name, Line, expected, token);
}

// 0x00615500
bool datBaseTokenizer::CheckToken(const char *expected, bool consume)
{
	char token[128];
	int ch = CurrentChar;
	token[0] = 0;
	int length = GetToken(token, sizeof(token));
	if (length && !strcmp(expected, token)) {
		if (!consume) {
			PushBack(token, length);
			CurrentChar = ch;
		}
		return true;
	}
	PushBack(token, length);
	CurrentChar = ch;
	return false;
}

// 0x006155B0
bool datBaseTokenizer::CheckIToken(const char *expected, bool consume)
{
	char token[128];
	int ch = CurrentChar;
	token[0] = 0;
	int length = GetToken(token, sizeof(token));
	if (length && !stricmp(expected, token)) {
		if (!consume) {
			PushBack(token, length);
			CurrentChar = ch;
		}
		return true;
	}
	PushBack(token, length);
	CurrentChar = ch;
	return false;
}


// 0x00615640
int datBaseTokenizer::GetTokenToChar(char *buffer, int size, char end)
{
	int length = 0;
	bool leading = true;
	while (length < size) {
		int ch = GetTokenCh();
		if (ch == CommentChar)
			SkipComment();
		if (ch == -1) {
			if (!length)
				length = -1;
			break;
		}
		if (ch == end)
			break;
		if (leading && IsSpace(ch))
			continue;
		leading = false;
		buffer[length++] = (char)ch;
	}
	for (int i = length - 1; i >= 0 && IsSpace(buffer[i]); i--)
		length--;
	if (length >= 0)
		buffer[length] = 0;
	return length;
}

// 0x00615700
void datBaseTokenizer::SkipToEndOfLine()
{
	int ch;
	do
		ch = File->GetCh();
	while (ch != -1 && ch != '\n');
}

// 0x00615720
bool datBaseTokenizer::Put(char ch)
{
	return File->FastPutCh(ch) == 1;
}

// 0x00615770
bool datBaseTokenizer::PutStr(const char *format, ...)
{
	char buffer[512];
	va_list args;
	va_start(args, format);
	vsprintf(buffer, format, args);
	return Put(buffer, 0);
}

// 0x006157B0
int datAsciiTokenizer::GetByte()
{
	return GetInt();
}

// 0x006157B0
int datAsciiTokenizer::GetShort()
{
	return GetInt();
}

// 0x006157C0
int datAsciiTokenizer::GetInt()
{
	char token[32];
	if ((GetToken(token, sizeof(token)) && token[0] == '-') || (token[0] >= '0' && token[0] <= '9'))
		return atoi(token);
	Quitf("%s(%d): Expected integer.", Name, Line);
	return 0;
}

// 0x00615820
float datAsciiTokenizer::GetFloat()
{
	char token[32];
	if ((GetToken(token, sizeof(token)) && token[0] == '-') || token[0] == '.' || (token[0] >= '0' && token[0] <= '9'))
		return (float)atof(token);
	Quitf("%s(%d): Expected float.", Name, Line);
	return 0.0f;
}

// 0x00615880
void datAsciiTokenizer::GetVector(Vector2 &v)
{
	v.x = GetFloat();
	v.y = GetFloat();
}

// 0x006158A0
void datAsciiTokenizer::GetVector(Vector3 &v)
{
	v.x = GetFloat();
	v.y = GetFloat();
	v.z = GetFloat();
}

// 0x00615900
void datAsciiTokenizer::GetVector(Vector4 &v)
{
	v.x = GetFloat();
	v.y = GetFloat();
	v.z = GetFloat();
	v.w = GetFloat();
}

// 0x006158D0
void datAsciiTokenizer::GetVector(Vec3 &v)
{
	v.x = GetFloat();
	v.y = GetFloat();
	v.z = GetFloat();
	v.w = 1.0f;
}

// 0x00615900
void datAsciiTokenizer::GetVector(Vec4 &v)
{
	v.x = GetFloat();
	v.y = GetFloat();
	v.z = GetFloat();
	v.w = GetFloat();
}

// 0x00615940
void datAsciiTokenizer::GetDelimiter(const char *delimiter)
{
	MatchToken(delimiter);
}

// 0x00615950
int datAsciiTokenizer::MatchInt(const char *name)
{
	MatchToken(name);
	return GetInt();
}

// 0x00615970
float datAsciiTokenizer::MatchFloat(const char *name)
{
	MatchToken(name);
	return GetFloat();
}

// 0x00615990
void datAsciiTokenizer::MatchVector(const char *name, Vector2 &v)
{
	MatchToken(name);
	GetVector(v);
}

// 0x006159B0
void datAsciiTokenizer::MatchVector(const char *name, Vector3 &v)
{
	MatchToken(name);
	GetVector(v);
}

// 0x006159D0
void datAsciiTokenizer::MatchVector(const char *name, Vector4 &v)
{
	MatchToken(name);
	GetVector(v);
}

// 0x006159F0
void datAsciiTokenizer::MatchVector(const char *name, Vec3 &v)
{
	MatchToken(name);
	GetVector(v);
}

// 0x00615A10
void datAsciiTokenizer::MatchVector(const char *name, Vec4 &v)
{
	MatchToken(name);
	GetVector(v);
}

// 0x00615A30
int datAsciiTokenizer::MatchIInt(const char *name)
{
	MatchIToken(name);
	return GetInt();
}

// 0x00615A50
float datAsciiTokenizer::MatchIFloat(const char *name)
{
	MatchIToken(name);
	return GetFloat();
}

// 0x00615A70
void datAsciiTokenizer::MatchIVector(const char *name, Vector2 &v)
{
	MatchIToken(name);
	GetVector(v);
}

// 0x00615A90
void datAsciiTokenizer::MatchIVector(const char *name, Vector3 &v)
{
	MatchIToken(name);
	GetVector(v);
}

// 0x00615AB0
void datAsciiTokenizer::MatchIVector(const char *name, Vector4 &v)
{
	MatchIToken(name);
	GetVector(v);
}

// 0x00615AD0
void datAsciiTokenizer::MatchIVector(const char *name, Vec3 &v)
{
	MatchIToken(name);
	GetVector(v);
}

// 0x00615AF0
void datAsciiTokenizer::MatchIVector(const char *name, Vec4 &v)
{
	MatchIToken(name);
	GetVector(v);
}

// 0x00615B10
void datAsciiTokenizer::EndLine()
{
	File->FastPutCh('\r');
	File->FastPutCh('\n');
}

// 0x00615B60
void datAsciiTokenizer::PutIndent(int tabs)
{
	while (tabs--)
		File->FastPutCh('\t');
}

// 0x00615BA0
bool datAsciiTokenizer::Put(const char *string, unsigned int tabs)
{
	if (!*string)
		string = "\"\"";
	unsigned int length = strlen(string);
	unsigned int size = length + tabs;
	unsigned int written = File->Write(string, length);
	if (tabs) {
		written += tabs;
		while (tabs--)
			File->FastPutCh('\t');
	}
	return written == size;
}

// 0x00615C20
bool datAsciiTokenizer::Put(int value)
{
	char buffer[64];
	int length = sprintf(buffer, "%d ", value);
	return File->Write(buffer, length) == length;
}

// 0x00615C60
bool datAsciiTokenizer::Put(float value)
{
	char buffer[64];
	int length = sprintf(buffer, "%f ", HalfAwayFromZero(value));
	return File->Write(buffer, length) == length;
}

// 0x00615CB0
bool datAsciiTokenizer::Put(const Vector2 &v)
{
	char buffer[128];
	int length = sprintf(buffer, "%f\t%f ", HalfAwayFromZero(v.x), HalfAwayFromZero(v.y));
	return File->Write(buffer, length) == length;
}

// 0x00615D10
bool datAsciiTokenizer::Put(const Vector3 &v)
{
	char buffer[128];
	int length = sprintf(buffer, "%f\t%f\t%f ", HalfAwayFromZero(v.x), HalfAwayFromZero(v.y), HalfAwayFromZero(v.z));
	return File->Write(buffer, length) == length;
}

// 0x00615D70
bool datAsciiTokenizer::Put(const Vector4 &v)
{
	char buffer[128];
	int length = sprintf(buffer, "%f\t%f\t%f\t%f ", HalfAwayFromZero(v.x), HalfAwayFromZero(v.y), HalfAwayFromZero(v.z), HalfAwayFromZero(v.w));
	return File->Write(buffer, length) == length;
}

// 0x00615C20
bool datAsciiTokenizer::PutByte(int value)
{
	char buffer[64];
	int length = sprintf(buffer, "%d ", value);
	return File->Write(buffer, length) == length;
}

// 0x00615C20
bool datAsciiTokenizer::PutShort(int value)
{
	char buffer[64];
	int length = sprintf(buffer, "%d ", value);
	return File->Write(buffer, length) == length;
}

// 0x00615DD0
bool datAsciiTokenizer::PutDelimiter(const char *delimiter)
{
	return Put(delimiter, 0);
}

// 0x00615DF0
int datBinTokenizer::GetByte()
{
	unsigned char value;
	if (File->ReadByte(&value, 1) < 0) {
		Quitf("%s(%d): Expected byte.", Name, Line);
		return 0;
	}
	return value;
}

// 0x00615E30
int datBinTokenizer::GetShort()
{
	unsigned short value;
	if (File->ReadShort(&value, 1) < 0) {
		Quitf("%s(%d): Expected short.", Name, Line);
		return 0;
	}
	return value;
}

// 0x00615E70
int datBinTokenizer::GetInt()
{
	int value;
	if (File->ReadInt(&value, 1) < 0) {
		Quitf("%s(%d): Expected integer.", Name, Line);
		return 0;
	}
	return value;
}

// 0x00615EB0
float datBinTokenizer::GetFloat()
{
	float value;
	if (File->ReadFloat(&value, 1) < 0) {
		Quitf("%s(%d): Expected float.", Name, Line);
		return 0.0f;
	}
	return value;
}

// 0x00615EF0
void datBinTokenizer::GetVector(Vector2 &v)
{
	if (File->ReadFloat(&v, 2) != 2)
		Quitf("%s(%d): Expected Vector2.", Name, Line);
}

// 0x00615F30
void datBinTokenizer::GetVector(Vector3 &v)
{
	if (File->ReadFloat(&v, 3) != 3)
		Quitf("%s(%d): Expected Vector3.", Name, Line);
}

// 0x00615F70
void datBinTokenizer::GetVector(Vector4 &v)
{
	if (File->ReadFloat(&v, 4) != 4)
		Quitf("%s(%d): Expected Vector4.", Name, Line);
}

// 0x00615FB0
void datBinTokenizer::GetVector(Vec3 &v)
{
	if (File->ReadFloat(&v, 3) != 3)
		Quitf("%s(%d): Expected Vec.", Name, Line);
	v.w = 1.0f;
}

// 0x00615FF0
void datBinTokenizer::GetVector(Vec4 &v)
{
	if (File->ReadFloat(&v, 4) != 4)
		Quitf("%s(%d): Expected Vec.", Name, Line);
}

// 0x00616030
int datBinTokenizer::MatchInt(const char *)
{
	return GetInt();
}

// 0x00616040
float datBinTokenizer::MatchFloat(const char *)
{
	return GetFloat();
}

// 0x00616050
void datBinTokenizer::MatchVector(const char *, Vector2 &v)
{
	GetVector(v);
}

// 0x00616060
void datBinTokenizer::MatchVector(const char *, Vector3 &v)
{
	GetVector(v);
}

// 0x00616070
void datBinTokenizer::MatchVector(const char *, Vector4 &v)
{
	GetVector(v);
}

// 0x00616080
void datBinTokenizer::MatchVector(const char *, Vec3 &v)
{
	GetVector(v);
}

// 0x00616090
void datBinTokenizer::MatchVector(const char *, Vec4 &v)
{
	GetVector(v);
}

// 0x00616030
int datBinTokenizer::MatchIInt(const char *)
{
	return GetInt();
}

// 0x00616040
float datBinTokenizer::MatchIFloat(const char *)
{
	return GetFloat();
}

// 0x00616050
void datBinTokenizer::MatchIVector(const char *, Vector2 &v)
{
	GetVector(v);
}

// 0x00616060
void datBinTokenizer::MatchIVector(const char *, Vector3 &v)
{
	GetVector(v);
}

// 0x00616070
void datBinTokenizer::MatchIVector(const char *, Vector4 &v)
{
	GetVector(v);
}

// 0x00616080
void datBinTokenizer::MatchIVector(const char *, Vec3 &v)
{
	GetVector(v);
}

// 0x00616090
void datBinTokenizer::MatchIVector(const char *, Vec4 &v)
{
	GetVector(v);
}

// 0x006160A0
bool datBinTokenizer::Put(const char *string, unsigned int)
{
	int length = strlen(string);
	return File->Write(string, length) == length && File->Write("", 1);
}

// 0x006160F0
bool datBinTokenizer::PutByte(int value)
{
	unsigned char byte = (unsigned char)value;
	return File->Write(&byte, sizeof(byte)) == sizeof(byte);
}

// 0x00616110
bool datBinTokenizer::PutShort(int value)
{
	short word = (short)value;
	return File->Write(&word, sizeof(word)) == sizeof(word);
}

// 0x00616140
bool datBinTokenizer::Put(int value)
{
	return File->Write(&value, sizeof(value)) == sizeof(value);
}

// 0x00616140
bool datBinTokenizer::Put(float value)
{
	return File->Write(&value, sizeof(value)) == sizeof(value);
}

// 0x00616160
bool datBinTokenizer::Put(const Vector2 &v)
{
	return File->Write(&v, sizeof(v)) == sizeof(v);
}

// 0x00616180
bool datBinTokenizer::Put(const Vector3 &v)
{
	return File->Write(&v, sizeof(v)) == sizeof(v);
}

// 0x006161A0
bool datBinTokenizer::Put(const Vector4 &v)
{
	return File->Write(&v, sizeof(v)) == sizeof(v);
}

// 0x006161C0
datBaseTokenizer &datMultiTokenizer::GetReadTokenizer(const char *name, Stream *stream, const char *asciiHeader, const char *binaryHeader)
{
	char header[32];
	int length = strlen(asciiHeader);
	if (stream->Read(header, length) < 0)
		Errorf("couldn't get header string");
	header[length] = 0;
	if (!strcmp(header, asciiHeader)) {
		Ascii.Init(name, stream);
		return Ascii;
	}
	if (!strcmp(header, binaryHeader)) {
		Binary.Init(name, stream);
		return Binary;
	}
	Quitf("%s(%d): unknown version string: '%s'.", name, 0, header);
	Ascii.Init(name, stream);
	return Ascii;
}

// 0x006162D0
datBaseTokenizer &datMultiTokenizer::GetWriteTokenizer(const char *name, Stream *stream, bool binary, const char *header)
{
	datBaseTokenizer *tokenizer;
	if (binary) {
		Binary.Init(name, stream);
		tokenizer = &Binary;
	} else {
		Ascii.Init(name, stream);
		tokenizer = &Ascii;
	}
	tokenizer->Put(header, 0);
	tokenizer->PutDelimiter("\n");
	return *tokenizer;
}

// 0x00616320
void datAsciiTokenizer::StartBlock()
{
	PutIndent(IndentLevel);
	File->FastPutCh('{');
	File->FastPutCh('\n');
	IndentLevel++;
}

// 0x00616390
void datAsciiTokenizer::EndBlock()
{
	PutIndent(--IndentLevel);
	File->FastPutCh('}');
	File->FastPutCh('\n');
}

// 0x00616400
void datAsciiTokenizer::StartLine()
{
	PutIndent(IndentLevel);
}

// 0x00616410
datMultiTokenizer::datMultiTokenizer()
{
}

// 0x00616430
datTokenizer::datTokenizer()
{
}

// 0x00616450
datTokenizer::datTokenizer(const char *name, Stream *stream)
{
	Init(name, stream);
}
