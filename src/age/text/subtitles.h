// The file name is in the exe. All names here are ours.
#ifndef TEXT_SUBTITLES_H
#define TEXT_SUBTITLES_H

#include "data/fileio.h"
#include "text/language.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

class txtFontTex;
struct txtFormat;

// The subtitles of a movie.
class txtSubtitles : public parFileIO {
public:
	enum { MaxLines = 20, NumLanguages = 5 };

	txtSubtitles();
	virtual ~txtSubtitles();

	void SetBox(int top, int bottom, int left, int right, bool wordWrap, bool center);
	void SetFont(const char *name);
	void SetLanguage(int language) { Language = language; }
	bool LoadLines(const char *movie);
	void Draw();
	void Update();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/subtitle"; }

private:
	struct Line {
		float Start;                                     // +0x00, in seconds, 100000 if there is no line
		float End;                                       // +0x04
		char *Text[NumLanguages];                        // +0x08
		bool Thought;                                    // +0x1C, not said aloud
	};

	Line Lines[MaxLines];                                // +0x00C
	char Unknown28C[0x20];                               // +0x28C
	int Language;                                        // +0x2AC
	int Current;                                         // +0x2B0
	int Unknown2B4;                                      // +0x2B4
	Vector2 Position;                                    // +0x2B8, 1 is the size of the screen
	Vector4 TalkColor;                                   // +0x2C0
	Vector4 ThoughtColor;                                // +0x2D0
	float Time;                                          // +0x2E0
	txtFormat *Format;                                   // +0x2E4
	txtFontTex *Font;                                    // +0x2E8
};

#endif
