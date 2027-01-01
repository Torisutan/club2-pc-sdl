// The file name (bigicons.c), mcUiBigIcons, RenderIcon and PrepareForUsage are in the exe. The other names are ours.
#ifndef MCUI_BIGICONS_H
#define MCUI_BIGICONS_H

#include "mcui/iconbase.h"

class sndControl;

// Shows a large picture of the selected option.
class mcUiBigIcons : public mcUiIconBase {
public:
	enum { MaxDisplayTypes = 2, MaxIcons = 170 };
	enum { RENDER_BLENDED, RENDER_ADDED };

	// How to show a picture.
	class DisplayType : public mcUiIconBase::DisplayType {
	public:
		DisplayType();

		virtual void FileIO(datParser &parser, const char *prefix, const char *name, bool colors);

		float Scale;                     // +0x44
		int RenderType;                  // +0x48
	};

	class BigIconId : public IconId {
	public:
		BigIconId();

		int DisplayTypeIdx;              // +0x0C
		char Name[30];                   // +0x10, of the texture
	};

	mcUiBigIcons(const char *name, int priority);        // 0x004660F0
	~mcUiBigIcons();                                     // 0x00465AF0

	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiBigIcons"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiBigIcons", name)) return true; return mcUiIconBase::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual void PrepareForUsage();
	virtual void Select(datRef<mcUiFlowControl::SelectionGroup> group, datRef<mcUiFlowControl::SelectionOption> option, bool start);
	virtual bool IsLoaded(int icon, bool current);
	virtual void RenderIcon(int icon, float alpha, bool current);
	virtual void PlayIconSound();
	virtual void SetColor(const Vector4 &color, int displayType);

	// Returns the index, for SetColor.
	int AddDisplayType(const char *name, int renderType);	// 0x00465E70
	// picture is the number that the options have, -1 for those without a picture of their own.
	void AddPicture(int pictures, const char *name, int displayType, int picture);	// 0x00465ED0

private:
	DisplayType DisplayTypes[MaxDisplayTypes];           // +0x007C
	int DisplayTypeCount;                // +0x0114
	BigIconId Icons[MaxIcons];           // +0x0118
	int IconCount;                       // +0x20F8
	sndControl *DissolveSound;           // +0x20FC
};

#endif
