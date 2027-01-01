// The class name is in the exe, and so are the names of the members in the tuning file. The file name and the other names are ours.
#ifndef MCUI_ICONBASE_H
#define MCUI_ICONBASE_H

#include "mcui/flowcontrol.h"
#include "ui/widget.h"
#include "vector/vector4.h"

// Shows a picture of the selected option of a flow control. A derived class loads and draws the pictures.
class mcUiIconBase : public uiWidget {
public:
	// Where and how to show a picture, from the tuning file. The times are in seconds.
	class DisplayType {
	public:
		DisplayType();
		virtual ~DisplayType() {}

		// colors: the colors are in the file too.
		virtual void FileIO(datParser &parser, const char *prefix, const char *name, bool colors);

		char Name[16];                   // +0x04
		int PosX;                        // +0x14
		int PosY;                        // +0x18
		Vector4 BlendColor;              // +0x1C
		float LoadDelay;                 // +0x2C
		float FadeOutDuration;           // +0x30
		float FadeInDuration;            // +0x34
		float FadeInDelay;               // +0x38
		float StartFadeInDelay;          // +0x3C
		float ExitFadeOutDuration;       // +0x40
	};

	// The number of a picture: that of the set, and the one in the set.
	class IconId {
	public:
		IconId();
		virtual ~IconId() {}

		int Pictures;                    // +0x04
		int Picture;                     // +0x08
	};

	mcUiIconBase(const char *name, int priority);
	~mcUiIconBase();

	virtual void Update();
	virtual const char *GetClassName() { return "mcUiIconBase"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiIconBase", name)) return true; return uiWidget::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool Unknown36() { return false; }
	virtual void PrepareForUsage() {}                    // after the last picture has been added
	virtual bool IsIdle() { return true; }
	virtual void Select(datRef<mcUiFlowControl::SelectionGroup> group, datRef<mcUiFlowControl::SelectionOption> option, bool start) = 0;
	virtual bool IsLoaded(int icon, bool current) = 0;   // starts to load it if it is not
	virtual void RenderIcon(int icon, float alpha, bool current) {}
	virtual void PlayIconSound() {}                          // when the picture begins to appear

	void Move(int direction, mcUiFlowControl::Path *lastPath, mcUiFlowControl::Path *path);
	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);
	int GetCurrent();                                    // 0x0055E970, merged by LINK with others

protected:
	enum { STATE_IDLE, STATE_ENTER, STATE_EXIT };

	void DrawIcons(DisplayType *lastType, DisplayType *type);

	bool Unknown48;                      // +0x48, a guess: visible
	datRef<mcUiFlowControl> FlowControl; // +0x4C
	int Current;                         // +0x50
	int Last;                            // +0x54, the one that fades out
	int State;                           // +0x58
	float LastFadeStart;                 // +0x5C
	float ExitFadeStart;                 // +0x60, of the current one
	float SelectTime;                    // +0x64
	float FadeInStart;                   // +0x68
	bool FadesIn;                        // +0x6C
	float LastAlpha;                     // +0x70
	float Alpha;                         // +0x74
	bool Unknown78;                      // +0x78, a guess: the tuning file has the colors too
};

#endif
