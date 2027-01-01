// The file name (perimeter.c), mcUiPerimeter and the names of the values in the tuning file are in the exe. The other names are ours.
#ifndef MCUI_PERIMETER_H
#define MCUI_PERIMETER_H

#include "ui/group.h"
#include "ui/image.h"
#include "ui/text.h"
#include "vector/vector4.h"

#include <wchar.h>

// The frame around the screen, with the help texts of the buttons.
class mcUiPerimeter : public uiGroup {
public:
	enum { ButtonAccept, ButtonCancel, Button2, Button3, Button4, Button5, Button6, Button7, Button8, ButtonCount };

	// How all button texts look.
	struct ButtonLook {
		ButtonLook();

		void FileIO(datParser &parser, const char *prefix);

		float ShowOrHideAnimLength;          // +0x00, in seconds
		float Scale;                         // +0x04
		Vector4 Color;                       // +0x08
	};

	// Where the text of one button is.
	struct ButtonPosition {
		ButtonPosition();
		ButtonPosition &operator=(const ButtonPosition &position);

		void FileIO(datParser &parser, const char *prefix);

		float XPos;                          // +0x00
		float YPos;                          // +0x04
		bool RightAligned;                   // +0x08
	};

	// The text of one button. A new text fades in when the old one has faded out.
	class Button : public datRefCount {
	public:
		Button(const char *font, ButtonLook *look);

		void Show(bool atOnce);
		void Hide(bool atOnce);
		void FadeIn();
		void FadeOut();
		// A click on the text sends the event to the receiver.
		void SetText(const wchar_t *text, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);
		void SetText(const char *text, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);
		void SetTranslatedText(const char *identifier, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);
		void UseNewText();
		void Update();
		bool IsAt(int x, int y);

	private:
		enum { TextLength = 80 };
		enum { Still, Showing, Hiding, FadingIn, FadingOut };

		bool IsShowingOrHiding();

	public:
		uiRef<uiDynamicText> Widget;         // +0x08

	private:
		ButtonLook *Look;                    // +0x0C
		wchar_t Text[TextLength];            // +0x10
		wchar_t NewText[TextLength];         // +0xB0
		float Visibility;                    // +0x150
		float AnimStart;                     // +0x154
		float AnimLength;                    // +0x158
		int State;                           // +0x15C
		bool Hidden;                         // +0x160

	public:
		bool Highlighted;                    // +0x161, the mouse is over it

	private:
		bool FadeOutLater;                   // +0x162

	public:
		int ReceiverId;                      // +0x164
		unsigned int Event;                  // +0x168
		uiEventMethod Method;                // +0x16C
	};

	mcUiPerimeter(const char *name, int priority);
	~mcUiPerimeter();

	virtual void Update();
	virtual void AfterLoad();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiPerimeter"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiPerimeter", name)) return true; return uiGroup::IsClass(name); }

	// The text is one of the string table if translated is set. A click on it sends the event to the receiver.
	virtual void SetButton(int button, const char *text, bool translated, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);
	virtual void SetButton(int button, const wchar_t *text, bool translated, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);

	void SetColor(const Vector4 &color);
	void SetBarColor(const Vector4 &color);
	void SetGlowColor(const Vector4 &color);
	void SetButtonColor(const Vector4 &color);
	void SetTopBarOpacity(float opacity);
	void SetBottomBarOpacity(float opacity);
	void SetTopPosition(float x, float y);
	void SetBottomPosition(float x, float y);
	void SetButtonPosition(int button, float x, float y, bool rightAligned);
	void ShowButtons();
	void HideButtons();
	void ClearButtons();

	static const char *ButtonNames[ButtonCount];         // 0x00662790, in the tuning files

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum {
		ImageTopLeft, ImageTopRight, ImageTopLeftExt, ImageBottomLeft, ImageBottomRight,
		ImageBarTopLeft, ImageBarTopRight, ImageBarBottomLeft, ImageBarBottomRight,
		ImageGlowTop, ImageGlowBottom,
		ImageCount
	};

	struct Images : public datRefCount {
		uiRef<uiImage> Items[ImageCount];    // +0x08
	};

	void SetImageSize(uiRef<uiImage> image, int width, float heightScale);
	void SetImageSizes();
	void UpdateRenderWidth();

	datRef<Images> Pictures;             // +0x50

public:
	float TopPosX;                       // +0x54
	float TopPosY;                       // +0x58
	float BottomPosX;                    // +0x5C
	float BottomPosY;                    // +0x60
	Vector4 Color;                       // +0x64
	Vector4 BarColor;                    // +0x74
	Vector4 GlowColor;                   // +0x84
	float TopBarOpacity;                 // +0x94
	float BottomBarOpacity;              // +0x98
	int TopBarOffsetY;                   // +0x9C
	int BottomBarOffsetY;                // +0xA0
	int TopGlowOffsetY;                  // +0xA4
	int BottomGlowOffsetY;               // +0xA8
	float RenderScale;                   // +0xAC
	bool PicturesVisible;                // +0xB0
	int RenderWidth;                     // +0xB4
	datRef<Button> Buttons[ButtonCount]; // +0xB8
	ButtonLook ButtonTexts;              // +0xDC
	bool FileHasPositions;               // +0xF4
	bool FileHasColors;                  // +0xF5
};

#endif
