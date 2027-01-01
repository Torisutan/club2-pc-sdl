// The file name is popup.c. The exe does not have the class name: mcPopup is ours, after mcPopupMgr and the mmPopup of Midtown Madness 2.
// The other names are ours too, except MenuHeight, XOffset and YOffset.
#ifndef MCHUD_POPUP_H
#define MCHUD_POPUP_H

#include "data/callback.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

#include <wchar.h>

class datParser;
class gfxModel;
class gfxShader;
class gfxTexture;
class gfxViewport;
class sndControl;
class txtFontTex;
struct txtFormat;

// A box with a heading and a list of items, one of which is selected.
class mcPopup : public datBase {
public:
	enum { MaxItems = 15, MaxColumns = 3 };
	enum {
		KIND_OPTIONS = 1,
		KIND_2,
		KIND_MEMORY_CARD,
		KIND_AUDIO_OPTIONS,
		KIND_CONTROLLER_LOST,
		KIND_6,
		KIND_NONE
	};
	enum {
		FLAG_PAUSE = 0x01,                               // the menu of the player who paused the game
		FLAG_DISABLED_COLOR_SAME = 0x02,                 // items that cannot be selected look like the others
		FLAG_LEFT_RIGHT = 0x04,                          // the left and right buttons change the selected item
		FLAG_RESTART = 0x08,                             // the question whether to restart with what was changed
		FLAG_SELECT_EACH_FRAME = 0x10,                   // calls the selection callback again in each frame
		FLAG_ITEM_TYPES = 0x20                           // left and right are only for some items
	};
	enum { ITEM_BUTTON, ITEM_VALUE, ITEM_VALUE_BUTTON };	// what left and right do nothing with, only they, or both
	enum { ALIGN_CENTER, ALIGN_LEFT, ALIGN_RIGHT };

	mcPopup();
	virtual ~mcPopup();

	virtual void Update();

	static void FileIO(datParser &parser);

	void Reset();
	void Clear();                                        // removes the items
	void Draw(bool);
	void Select(char item);                              // or the first one after it that can be selected
	void SelectFirst();
	bool IsSelectable(int item);

	void SetHeading(const char *identifier);
	// copy: the popup makes a copy of the text.
	void SetItem(const wchar_t *text, int item, int column, datCallback accept, datCallback select, bool copy, char type);
	void SetItem(const char *identifier, int item, int column, datCallback accept, char type, datCallback select);
	void SetAlign(int item, int column, char align);
	void SetColumnSpan(int item, int column, char span);
	void Disable(int item) { Enabled[item >> 3] &= ~(1 << (item & 7)); }	// it cannot be selected
	datCallback *GetAcceptCallback(int item);

	void SetBackCallback(datCallback callback) { BackCallback = callback; }

	void SetFont(const char *name, bool fixedWidth);
	void SetFixedWidth(bool fixedWidth);
	void SetNumColumns(int count);
	void SetPosition(float x, float y, bool);            // of the center. Negative: the middle of the screen.
	void SetScale(const Vector2 &scale);

	// The place on the screen, for all popups. The height moves while the menu opens and closes.
	static int MenuHeight;
	static float XOffset;
	static float YOffset;
	static bool UseModelTexture;                         // 0x00698528, for the frame, instead of the border of the popups

	bool Unknown04;                                      // +0x004
	gfxTexture *Textures[MaxItems][MaxColumns];          // +0x008
	const wchar_t *Texts[MaxItems][MaxColumns];          // +0x0BC
	const wchar_t *Heading;                              // +0x170
	unsigned int Flags;                                  // +0x174
	char Kind;                                           // +0x178, what the popup shows
	unsigned char Aligns[MaxItems][MaxColumns];          // +0x179
	unsigned char ColumnSpans[MaxItems][MaxColumns];     // +0x1A6
	char ItemTypes[MaxItems];                            // +0x1D3
	datCallback SelectCallbacks[MaxItems];               // +0x1E4
	datCallback AcceptCallbacks[MaxItems];               // +0x2D4
	Vector4 RegularTextColor;                            // +0x3C4
	Vector4 SelectedTextColor;                           // +0x3D4
	Vector4 SelectedTextFadedOutColor;                   // +0x3E4
	Vector4 HeadingColor;                                // +0x3F4
	const Vector4 *TeamColors[2];                        // +0x404
	Vector2 Scale;                                       // +0x40C
	int HeadingSpacing;                                  // +0x414, between it and the items
	int MinColumnWidths[MaxColumns];                     // +0x418
	int TextureOffsets[MaxColumns];                      // +0x424
	int ColumnWidths[MaxColumns];                        // +0x430, or the space after the column if that has a variable width
	int ColumnWidthFixed[MaxColumns];                    // +0x43C
	int NumColumns;                                      // +0x448
	int ColumnSpacing;                                   // +0x44C
	unsigned char Unknown450[(MaxItems + 7) / 8];        // +0x450, a bit for each item as well
	unsigned char Enabled[(MaxItems + 7) / 8];           // +0x452, a bit for each item that can be selected
	datCallback ResetCallback;                           // +0x454
	datCallback BackCallback;                            // +0x464
	datCallback UpdateCallback;                          // +0x474
	char Selected;                                       // +0x484
	char Player;                                         // +0x485, whose buttons it reads
	bool Used;                                           // +0x486, false until the manager has given it to someone
	bool Active;                                         // +0x487
	bool Unknown488;                                     // +0x488
	bool Unknown489;                                     // +0x489
	bool Unknown48A;                                     // +0x48A
	bool Unknown48B;                                     // +0x48B
	bool FixedWidth;                                     // +0x48C, of the characters
	bool InputDisabled;                                  // +0x48D
	bool Unknown48E;                                     // +0x48E
	bool TextOwned[MaxItems][MaxColumns];                // +0x48F
	mcPopup *Previous;                                   // +0x4BC, in a list of the manager
	mcPopup *Next;                                       // +0x4C0
	txtFontTex *Font;                                    // +0x4C4
	float BlinkTime;                                     // +0x4C8
	float RepeatTime;                                    // +0x4CC, since the last time that a stick could move the selection
	float X;                                             // +0x4D0
	float Y;                                             // +0x4D4
	int TextOffsetY;                                     // +0x4D8
	int ItemTeams[MaxItems];                             // +0x4DC, 1, 2 or 0: items in the color of a team. All else is a color.
	gfxTexture *Background;                              // +0x518
	int BackgroundX;                                     // +0x51C
	int BackgroundY;                                     // +0x520
	int BackgroundWidth;                                 // +0x524, -1 for that of the texture
	int BackgroundHeight;                                // +0x528
	gfxViewport *TopViewport;                            // +0x52C
	gfxViewport *BottomViewport;                         // +0x530
	gfxModel *Model;                                     // +0x534, of the frame around the screen
	gfxTexture *BorderTexture;                           // +0x538
	gfxTexture *ModelTexture;                            // +0x53C, that the model came with
	gfxShader *ModelShader;                              // +0x540
	sndControl *ItemSound;                               // +0x544
	sndControl *VisorSound;                              // +0x548

private:
	bool UpdateLeftRight();
	void UpdateModelTexture();
	void PlayVisorSound();
	void DrawText();
	void DrawMemoryCard(bool);
	void SetFormat(txtFormat &format, const Vector4 &color, int width, int align);
};

#endif
