// The class name is in the exe, and so are the names of the members in the tuning file. The file name and the other names are ours.
#ifndef MCUI_HEADING_H
#define MCUI_HEADING_H

#include "ui/visual.h"
#include "vector/vector4.h"

#include <wchar.h>

class txtFontTex;

// The title of a page, that flies in and out with a trail behind it.
class mcUiHeading : public uiVisual {
public:
	mcUiHeading(const char *name, const char *text, int priority);
	~mcUiHeading();

	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiHeading"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiHeading", name)) return true; return uiVisual::IsClass(name); }

	void Show(bool atOnce);
	void Hide(bool atOnce);
	bool IsMoving();

	void SetText(const wchar_t *text)
	{
		Text = text;
		Identifier = 0;
	}
	void SetTextColor(const Vector4 &color);
	void SetShadowColor(const Vector4 &color);

private:
	enum { ANIM_NONE, ANIM_ENTER_FROM_RIGHT, ANIM_ENTER_FROM_LEFT, ANIM_EXIT_TO_RIGHT, ANIM_EXIT_TO_LEFT };

	float ShadowXOffset;                 // +0x58
	float ShadowYOffset;                 // +0x5C
	float FontScalingXY;                 // +0x60
	Vector4 TextColor;                   // +0x64
	Vector4 ShadowColor;                 // +0x74
	float AnimStart;                     // +0x84
	int Anim;                            // +0x88
	int MotionBlurIterations;            // +0x8C, how many copies of the text follow it
	float MotionBlurTimeOffset;          // +0x90, between two of them, in ms
	float MotionBlurFadeOff;             // +0x94
	float LeftX;                         // +0x98, outside of the screen
	float RightX;                        // +0x9C
	float InitialLeftSlideAnimLength;    // +0xA0, for the slide to the left
	float InitialRightSlideAnimLength;   // +0xA4
	float ExitLeftSlideAnimLength;       // +0xA8, used for the exit to the right
	float ExitRightSlideAnimLength;      // +0xAC, used for the exit to the left
	txtFontTex *Font;                    // +0xB0
	bool InitialSlideFromLeft;           // +0xB4
	bool ExitSlideToLeft;                // +0xB5
	const char *Identifier;              // +0xB8, of a text in the string table
	const wchar_t *Text;                 // +0xBC, if there is no identifier
};

#endif
