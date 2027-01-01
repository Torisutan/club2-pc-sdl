// The file name, hudChatBox::AddLine, hudChatBoxShared and the names in its tuning file are in the exe. The other names are ours.
#ifndef MCHUD_HUDCHATBOX_H
#define MCHUD_HUDCHATBOX_H

#include "mchud/hudShared.h"
#include "vector/vector3.h"

class txtFontTex;
struct txtFormat;

// The look of all chat boxes.
class hudChatBoxShared : public hudShared {
public:
	hudChatBoxShared();
	~hudChatBoxShared();

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudChatBoxShared"; }

	txtFontTex *Font;                    // +0x10
	int Top;                             // +0x14
	int Bottom;                          // +0x18
	int Left;                            // +0x1C
	int Right;                           // +0x20
	float FadeInLength;                  // +0x24, in seconds
	float OnLength;                      // +0x28
	float FadeOutLength;                 // +0x2C
	float ScrollRate;                    // +0x30, in pixels per second
};

// The last messages of the players. The newest one is at the bottom.
class hudChatBox : public datBase {
public:
	hudChatBox(int maxLength, int numLines);
	~hudChatBox();

	static void InitShared();
	static void KillShared();

	void AddLine(const char *text, const Vector3 &color);
	void Update();
	void Draw();

private:
	class Line {
	public:
		Line();
		~Line();

		void Init(int maxLength);
		void Show();
		bool Update();                                   // false if there is nothing to see
		void Draw(txtFormat *format, bool measureOnly);
		int Measure(txtFormat *format);

		enum { OFF = 1, FADE_IN, ON, FADE_OUT };

		Vector3 Color;                                   // +0x00
		char *Text;                                      // +0x0C
		float Age;                                       // +0x10, in this state
		int Height;                                      // +0x14
		int State;                                       // +0x18
	};

	Line *Lines;                         // +0x04, a ring
	int NumLines;                        // +0x08
	int MaxLength;                       // +0x0C, of a line
	int Next;                            // +0x10, the line for the next message
	float Scroll;                        // +0x14, how far the lines still have to move up
	int Height;                          // +0x18, of all lines

	static hudChatBoxShared *Shared;
};

#endif
