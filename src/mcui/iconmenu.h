// The file name (iconmenu.c), mcUiIconMenu and the names of the members in the tuning file are in the exe. The other names are ours.
#ifndef MCUI_ICONMENU_H
#define MCUI_ICONMENU_H

#include "mcui/flowcontrol.h"
#include "ui/visual.h"
#include "vector/vector4.h"

class gfxTexture;
class sndControl;

// A row of small pictures, one for each option of the current group of a flow control. The one of the selected option is in the middle,
// and the first follows the last. A picture without a number is the cursor, a frame around the middle.
class mcUiIconMenu : public uiVisual {
public:
	mcUiIconMenu(const char *name, int priority);        // 0x00464330
	~mcUiIconMenu();                                     // 0x00463F90

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void AfterLoad();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiIconMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiIconMenu", name)) return true; return uiVisual::IsClass(name); }

	virtual void UpdateLayout();                         // takes over the path if nothing moves

	bool IsSliding();                                    // 0x00463560, it comes in or leaves
	bool IsIdle();                                       // 0x00463580, ends a movement whose time is over; whether there is none
	int GetInput();                                      // 0x00463890, of the mouse. Returns how many steps
	void Move(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);	// 0x004652E0
	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);	// 0x00464620
	void Show();                                         // 0x004652A0
	void Hide();                                         // 0x004652C0
	void SetRegularColor(const Vector4 &color);          // 0x00463620
	void SetCursorColor(const Vector4 &color);           // 0x00463640

private:
	enum { MaxIcons = 12 };
	enum { INDEX_CURSOR = -1, INDEX_COVER = -2 };        // in place of the number of an option
	enum { COLOR_REGULAR, COLOR_CURSOR, COLOR_CURSOR_TRANSPARENT, COLOR_REGULAR_HIDDEN, COLOR_CURSOR_HIDDEN, COLOR_COUNT };
	enum { ANIM_NONE, ANIM_CHANGE, ANIM_NEW_GROUP, ANIM_ENTER, ANIM_EXIT };

	struct Icon {
		Icon();                                              // 0x00463E70

		int Index;                                           // +0x00, of the option in its group
		gfxTexture *Texture;                                 // +0x04
		int Color;                                           // +0x08
		Vector4 Rgba;                                        // +0x0C
		int Depth;                                           // +0x1C, the lowest is drawn first
		int PosX;                                            // +0x20, from the middle
		int PosY;                                            // +0x24
		float ScaleX;                                        // +0x28
		float ScaleY;                                        // +0x2C
		bool Extra;                                          // +0x30, one of two with the same number during a movement
		bool Highlighted;                                    // +0x31, the mouse is on it
	};

	struct Layout {
		Layout();                                            // 0x00464290

		Icon Icons[MaxIcons];                                // +0x000
		int Count;                                           // +0x270
		int Current;                                         // +0x274
		int OptionCount;                                     // +0x278, without the cursor
	};

	static bool IsBehind(const Icon *a, const Icon *b);  // 0x004639E0

	float GetChangeLength(const mcUiFlowControl::Path *path);	// 0x00464130, shorter if options that can not be chosen are skipped
	void SetLayout(Layout *layout, const mcUiFlowControl::Path *path, bool hideCursor);	// 0x00464660
	void UpdateColors(Layout *layout);                   // 0x00463790

	// between two icons, or between the icons that are in both layouts
	void Blend(const Icon *from, const Icon *to, Icon *result, float t);	// 0x00463670
	void Blend(const Layout *from, const Layout *to, Layout *result, float t);	// 0x00464060

	void DrawIcon(gfxTexture *texture, int x, int y, const Vector4 &color, float scaleX, float scaleY);	// 0x004637F0
	void DrawLayout(const Layout *layout, float alpha, bool drawCursor);	// 0x00465510

	void ChangeSelection(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);	// 0x00464890
	void ChangeGroup(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);	// 0x00464C10
	void Enter(const mcUiFlowControl::Path *path);       // 0x00464DD0
	void Exit(const mcUiFlowControl::Path *path);        // 0x00464F60

	Layout *Current;                     // +0x58
	Layout *From;                        // +0x5C, before the movement
	Layout *Blended;                     // +0x60, between the two
	Layout *To;                          // +0x64
	Layout *Corner;                      // +0x68, where a movement in three parts changes its direction again
	int MaxNumberOfItemsShown;           // +0x6C
	float IconScale;                     // +0x70
	int CenterItemHSpacing;              // +0x74
	int RegularHSpacing;                 // +0x78
	Vector4 Colors[COLOR_COUNT];         // +0x7C
	Vector4 CursorTransparentColor;      // +0xCC
	datRef<mcUiFlowControl> FlowControl; // +0xDC
	float AnimStart;                     // +0xE0
	int Anim;                            // +0xE4
	float AnimOvertime;                  // +0xE8, since the end of the last movement
	int LastAnim;                        // +0xEC
	float LeftRightAnimLength;           // +0xF0
	float LeftRightMinimalAnimLength;    // +0xF4
	int LeftRightNumLockedIconsForMaxSpeed;                // +0xF8
	float ChangeLength;                  // +0xFC, of this movement to the left or right
	float UpDownAnimLength;              // +0x100
	float SlideInAnimLength;             // +0x104
	float SlideInInitialPauseLength;     // +0x108
	float SlideInSlidePartLength;        // +0x10C
	int SlideInOffScreenPos;             // +0x110
	float SlideOutAnimLength;            // +0x114
	float SlideOutShrinkPartLength;      // +0x118
	float SlideOutToSecondCornerPartLength;                // +0x11C
	int SlideOutCorner1PosX;             // +0x120
	int SlideOutCorner2PosX;             // +0x124
	int SlideOutCorner2PosYOffset;       // +0x128
	int SlideOutEndPosX;                 // +0x12C
	gfxTexture *StrokeTexture;           // +0x130, the cursor
	gfxTexture *CoverTexture;            // +0x134, black
	gfxTexture *LockedTexture;           // +0x138, for an option that can not be chosen
	sndControl *LockedSound;             // +0x13C
	sndControl *FlyInSound;              // +0x140
	sndControl *OffScreenSound;          // +0x144
	bool FlyInSoundPlayed;               // +0x148
	bool OffScreenSoundPlayed;           // +0x149
};

#endif
