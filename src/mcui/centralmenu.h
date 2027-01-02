// The class name is in the exe, and so are the names of the members in the tuning file. The other names are ours.
#ifndef MCUI_CENTRALMENU_H
#define MCUI_CENTRALMENU_H

#include "mcui/flowcontrol.h"
#include "ui/group.h"
#include "vector/vector4.h"


class gfxTexture;
class sndControl;
class txtFontTex;

// The menu in the middle of the screen. Each line shows what is selected in one group of the path of the flow control: up and down go
// to another group, left and right select something else in the group. The menu can fly in and out with a trail behind it.
class mcUiCentralMenu : public uiGroup {
public:
	mcUiCentralMenu(const char *name, int priority);     // 0x004530A0

	~mcUiCentralMenu();                                  // 0x00453CA0

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void AfterLoad();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiCentralMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiCentralMenu", name)) return true; return uiGroup::IsClass(name); }

	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);	// 0x004523B0
	bool IsSliding();                                    // 0x00450530, it comes in or leaves
	bool IsIdle();                                       // 0x00450560, ends a movement whose time is over; whether there is none
	void Show();                                         // 0x00453620, slides in
	void Hide();                                         // 0x00453660, slides out
	int GetInput(int &direction);                        // 0x004546D0, of the mouse. Returns how many steps
	void Move(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);	// 0x00453690

	void SetTextColors(const Vector4 &text, const Vector4 &shadow);	// 0x00450420
	void SetCursorColors(const Vector4 &cursor, const Vector4 &nextToCursor, const Vector4 &secondNextToCursor);	// 0x00450470
	void SetArrowColors(const Vector4 &arrow, const Vector4 &highlighted);	// 0x004504E0
	void SetPlaysChangeSounds(bool on) { PlaysChangeSounds = on; }

protected:
	virtual void CreateWidgets() {}
	virtual void DeleteWidgets() {}
	virtual void Reset() {}
	virtual void UpdateLayout();                         // takes over the path if nothing moves

private:
	enum { MaxLines = mcUiFlowControl::Path::MaxGroups, MaxFrames = 22, StyleCount = 4 };
	enum {
		COLOR_REST_OF_TEXT, COLOR_CURSOR, COLOR_NEXT_TO_CURSOR, COLOR_SECOND_NEXT_TO_CURSOR, COLOR_SHADOW, COLOR_ARROW,
		COLOR_HIGHLIGHTED_ARROW, COLOR_NONE, COLOR_COUNT
	};
	enum {
		ANIM_NONE, ANIM_CURSOR, ANIM_CHANGE, ANIM_CHANGE_OUT, ANIM_CHANGE_IN,
		ANIM_ENTER_FROM_RIGHT, ANIM_ENTER_FROM_LEFT, ANIM_EXIT_TO_LEFT, ANIM_EXIT_TO_RIGHT
	};
	enum { DRAW_SHADOWS = 1, DRAW_UP = 2, DRAW_DOWN = 4, DRAW_LEFT = 8, DRAW_RIGHT = 16, DRAW_ALL = 31 };

	struct Point {
		Point();

		float X, Y;
	};

	// A group of the path.
	struct Line {
		Line();

		datRef<mcUiFlowControl::SelectionGroup> Group;       // +0x00
		int Selected;                                        // +0x04
		int Color;                                           // +0x08
		int ShadowColor;                                     // +0x0C
		Vector4 ShadowRgba;                                  // +0x10
		int Distance;                                        // +0x20, from the current line
		float Height;                                        // +0x24
		float ShadowX;                                       // +0x28
		float ShadowY;                                       // +0x2C
		float ScaleX;                                        // +0x30
		float ScaleY;                                        // +0x34
		bool Highlighted;                                    // +0x38, the mouse is on it
		Point Position;                                      // +0x3C
		Vector4 Rgba;                                        // +0x44
	};

	struct Arrow {
		int Color;                                           // +0x00
		Point Position;                                      // +0x04
		Vector4 Rgba;                                        // +0x0C
		float PulseSpeed;                                    // +0x1C
		bool Highlighted;                                    // +0x20
	};

	struct Layout {
		Layout() : Count(0), Current(0) {}

		Line Lines[MaxLines];                                // +0x000
		int Count;                                           // +0x3F0
		int Current;                                         // +0x3F4
		Arrow Up;                                            // +0x3F8
		Arrow Down;                                          // +0x41C
		Arrow Left;                                          // +0x440, of the current line
		Arrow Right;                                         // +0x464
	};

	// A copy of the layout in the trail.
	struct BlurItem {
		Point Position;                                      // +0x00
		Vector4 Rgba;                                        // +0x08
	};
	struct BlurFrame {
		BlurItem Lines[MaxLines];                            // +0x000
		BlurItem Up, Down, Left, Right;                      // +0x120
	};

	// A line with its number, to sort them.
	struct SortedLine {
		SortedLine() {}
		SortedLine(int index, const Line *item) : Index(index), Item(item) {}
		SortedLine(const SortedLine &line);
		SortedLine &operator=(const SortedLine &line) = default;

		int Index;
		const Line *Item;
	};

	struct ArrowTexture {
		ArrowTexture();
		void FileIO(datParser &parser, const char *prefix, const char *name);	// 0x004510D0

		gfxTexture *Texture;                                 // +0x00
		float XOffset, YOffset;                              // +0x04
		float TexSegmentX, TexSegmentY;                      // +0x0C, the part of it that the mouse can click
		float TexSegmentWidth, TexSegmentHeight;             // +0x14
	};

	// The index in FontScaling and the arrays after it.
	static int GetStyle(int distance)
	{
		return distance > StyleCount - 1 ? StyleCount - 1 : distance;
	}
	float GetHeight(int distance)
	{
		int style = GetStyle(distance < 0 ? -distance : distance);
		return VTopSpacing[style] + VSpacing[style];
	}
	static bool IsCloser(const Line *a, const Line *b);  // 0x00451040, to the current line
	static bool IsLineCloser(const SortedLine &a, const SortedLine &b);	// 0x00451060

	void MeasureText(int &width, int &height, const wchar_t *text, txtFontTex *font, float scaleX, float scaleY);
	void SetLayout(Layout *layout, const mcUiFlowControl::Path *path);
	void MoveOut(Layout *layout, int side, int first);   // puts the lines from the first one on beside the screen
	void UpdateColors(Arrow *arrow);
	void UpdateColors(Layout *layout);

	// between two layouts. The trail has only the places and colors, and there the lines start one after the other.
	void Blend(const Arrow &from, const Arrow &to, Arrow &result, float t);
	void Blend(const Layout *from, const Layout *to, Layout *result, float t, int line);
	void Blend(const Layout *from, const Layout *to, Layout *result, float t);
	void Blend(const Arrow &from, const Arrow &to, BlurItem &result, float t, float alpha);
	void Blend(const Layout *from, const Layout *to, BlurFrame *result, float t, int line, float alpha);
	void Slide(const Layout *from, const Layout *to, BlurFrame *result, float start, float length, float time, float delay, int first, float alpha);
	void MakeShadow(int count, const BlurFrame *frame, BlurFrame *shadow, const Vector4 &color, float x, float y, int current);

	void DrawArrow(gfxTexture *texture, float x, float y, const Vector4 &color, float scale);
	void DrawText(const wchar_t *text, txtFontTex *font, float x, float y, const Vector4 &color, float scaleX, float scaleY);
	void DrawTrail(int count, const BlurFrame *frames, int line, const wchar_t *text, txtFontTex *font, float scaleX, float scaleY);
	void DrawLayout(const Layout *layout, int first, int last, float alpha, int parts);	// last: -1 for all
	void DrawTrail(const Layout *layout, int first, int last, int parts, int count, const BlurFrame *frames);

	int GetWheel(int &direction);
	bool HighlightArrow(const ArrowTexture &texture, Arrow &arrow, int x, int y);

	void MoveCursor(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);
	void ChangeSelection(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);
	void Enter(int direction);
	void Exit(int direction);

	Layout *Current;                     // +0x50
	Layout *Last;                        // +0x54, before the movement
	Layout *Blended;                     // +0x58, between the two
	Layout *Unknown5C;
	Layout *Outside;                     // +0x60, the goal of the lines that leave
	Layout *Incoming;                    // +0x64, the start of the ones that come
	float PosX;                          // +0x68
	float PosY;                          // +0x6C
	int Indentation;                     // +0x70
	ArrowTexture ArrowUp;                // +0x74
	ArrowTexture ArrowDown;              // +0x90
	ArrowTexture ArrowLeft;              // +0xAC
	ArrowTexture ArrowRight;             // +0xC8
	float ShadowXOffset;                 // +0xE4
	float ShadowYOffset;                 // +0xE8
	Vector4 Colors[COLOR_COUNT];         // +0xEC
	float FontScaling[StyleCount];       // +0x16C, the first one for the current line, then for the ones next to it...
	float VSpacing[StyleCount];          // +0x17C
	float VTopSpacing[StyleCount];       // +0x18C
	float HorizontalFontScaling;         // +0x19C
	float AnimStart;                     // +0x1A0
	int Anim;                            // +0x1A4
	float CursorLeftRightAnimLength;     // +0x1A8
	float CursorUpDownAnimLength;        // +0x1AC
	float CursorUpDownAnimLengthExt;     // +0x1B0
	bool UsesAnimLengthExt;              // +0x1B4, not if the cursor goes on in the same direction
	int MotionBlurIterations;            // +0x1B8, how many copies follow the lines
	float MotionBlurTimeOffset;          // +0x1BC, between two of them, in ms
	float MotionBlurFadeOff;             // +0x1C0
	float PerLineDelayForSlideEffect;    // +0x1C4
	float LeftSlideOffScreenPos;         // +0x1C8
	float RightSlideOffScreenPos;        // +0x1CC
	float InitialLeftSlideAnimLength;    // +0x1D0, for the slide to the left
	float InitialRightSlideAnimLength;   // +0x1D4
	int InitalSlideMotionBlurIterations; // +0x1D8
	float InitalSlideMotionBlurTimeOffset;                 // +0x1DC
	float InitalSlideMotionBlurFadeOff;  // +0x1E0
	float InitalSlidePerLineDelayLeft;   // +0x1E4
	float InitalSlidePerLineDelayRight;  // +0x1E8
	float ExitLeftSlideAnimLength;       // +0x1EC
	float ExitRightSlideAnimLength;      // +0x1F0
	int ExitSlideMotionBlurIterations;   // +0x1F4
	float ExitSlideMotionBlurTimeOffset; // +0x1F8
	float ExitSlideMotionBlurFadeOff;    // +0x1FC
	float ExitSlidePerLineDelayLeft;     // +0x200
	float ExitSlidePerLineDelayRight;    // +0x204
	txtFontTex *Font;                    // +0x208
	datRef<mcUiFlowControl> FlowControl; // +0x20C
	sndControl *UpSound;                 // +0x210
	sndControl *DownSound;               // +0x214
	sndControl *LeftSound;               // +0x218
	sndControl *RightSound;              // +0x21C
	bool PlaysChangeSounds;              // +0x220, false for a group with sounds of its own
	float RegularArrowPulseSpeed;        // +0x224
	float FastArrowPulseSpeed;           // +0x228
	float MinOriginalArrowPulseColor;    // +0x22C
	bool InitalSlideFromLeft;            // +0x230
	bool ExitSlideToLeft;                // +0x231
	bool CursorMovedUp;                  // +0x232, the movement ended in the last update
	bool CursorMovedDown;                // +0x233
	int WheelSteps;                      // +0x234, a turn of the wheel during the movement: 1 down, -1 up
};

#endif
