// All names here are ours.
#ifndef TEXT_FORMAT_H
#define TEXT_FORMAT_H

// How txtFontTex::Draw places a text. Draw also returns the end and the size of the text in it.
struct txtFormat {
	txtFormat();

	enum {
		CENTER = 1,
		LEFT = 2,
		RIGHT = 4,
		WORD_WRAP = 8,
		FIXED_WIDTH = 0x80,
		NEW_LINE = 0x100     // after drawing, X and Y are at the start of the next line
	};

	void SetPosition(int x, int y) { X = x; Y = y; }
	void SetBox(int top, int bottom, int left, int right) { Top = top; Bottom = bottom; Left = left; Right = right; }
	void SetAlign(unsigned int align) { Flags = (Flags & ~(CENTER | LEFT | RIGHT)) | align; }
	void SetFixedWidth(bool on) { if (on) Flags |= FIXED_WIDTH; else Flags &= ~FIXED_WIDTH; }
	void SetWordWrap(bool on) { if (on) Flags |= WORD_WRAP; else Flags &= ~WORD_WRAP; }
	void SetScale(float x, float y) { ScaleX = x; ScaleY = y; }

	unsigned int Flags;                                  // +0x00
	int X;                                               // +0x04
	int Y;                                               // +0x08
	int Top;                                             // +0x0C, nothing is drawn outside of this box
	int Bottom;                                          // +0x10
	int Left;                                            // +0x14
	int Right;                                           // +0x18
	int First;                                           // +0x1C, the characters to draw
	int Last;                                            // +0x20
	int FixedWidth;                                      // +0x24, 0 for the widest character
	int Width;                                           // +0x28
	int Height;                                          // +0x2C
	float ScaleX;                                        // +0x30
	float ScaleY;                                        // +0x34
	unsigned int Color;                                  // +0x38
	int BlendSet;                                        // +0x3C
};

#endif
