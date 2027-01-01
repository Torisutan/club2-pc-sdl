// The file name (credits.c) and the class name are in the exe. So are the names of the values in the tuning
// file. The other names are ours.
#ifndef MCFE_CREDITS_H
#define MCFE_CREDITS_H

#include "mcui/group.h"
#include "text/format.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

class mcFeGameCreditsWidgets;
class txtFontTex;

// The names of those who made the game.
class mcFeGameCredits : public mcUiGroup {
public:
	mcFeGameCredits(const char *name, int priority);
	~mcFeGameCredits();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeGameCredits"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeGameCredits", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	enum { MaxText = 64 };
	enum { LastRow = 10 };

	// Someone, or a company.
	struct Entry {
		Entry();
		~Entry() {}

		unsigned char Row;               // +0x000, from 1 on
		unsigned char Unknown001;        // +0x001, always 1
		unsigned char Page;              // +0x002, from 1 on
		char Name[MaxText];              // +0x003
		char Title[MaxText];             // +0x043, of the page
		int NumLines;                    // +0x084, how many of the next two there are
		char Text1[MaxText];             // +0x088
		char Text2[MaxText];             // +0x0C8
		Entry *Next;                     // +0x108
	};

	// Three pages are on the screen: the next one far away, the current one, and the previous one that fades out in front of it.
	enum { LayerNext, LayerCurrent, LayerPrevious, LayerCount };
	enum { PhaseWaiting, PhaseFirst, PhaseRunning };     // nothing on the screen, only the current page, all

	void Load(const char *name);
	void ResetColors();
	void UpdateColors();
	void UpdateScales();
	void GoToFirstPage();
	void GoToNextPage();
	void UpdatePerimeter();

	int NumPages;                                        // +0x060
	datRef<mcFeGameCreditsWidgets> Items;                // +0x064
	Entry *FirstEntry;                                   // +0x068
	Entry *LastEntry;                                    // +0x06C
	Entry *NextPage;                                     // +0x070, the first entry of each page
	Entry *PreviousPage;                                 // +0x074
	Entry *CurrentPage;                                  // +0x078
	txtFontTex *Font;                                    // +0x07C
	txtFormat Format;                                    // +0x080
	unsigned char Visible;                               // +0x0C0
	int UnknownC4;                                       // +0x0C4
	int UnknownC8;                                       // +0x0C8
	int Phase;                                           // +0x0CC
	int UnknownD0;
	int ColumnWidth;                                     // +0x0D4
	int RowHeight;                                       // +0x0D8
	int ColorStep;                                       // +0x0DC
	float TitleTop;                                      // +0x0E0
	float ColumnLeft;                                    // +0x0E4
	float Progress;                                      // +0x0E8, from 0 to 1 while a page comes closer
	float TimeStep;                                      // +0x0EC, how long a page stays
	float ScaleStep;                                     // +0x0F0
	float BGScaleStep;                                   // +0x0F4
	float Time;                                          // +0x0F8, since the page is the current one
	Vector2 TopLeft;                                     // +0x0FC
	float Scales[LayerCount];                            // +0x104
	int Unknown110[2];
	Vector4 BackgroundText;                              // +0x118
	Vector4 ForegroundText;                              // +0x128
	Vector4 LastText;                                    // +0x138, after the last page
	Vector4 TitleText;                                   // +0x148
	Vector4 FullFadedText;                               // +0x158
	Vector4 Colors[LayerCount];                          // +0x168, from 0 to 255
	Vector4 TextColors[LayerCount];                      // +0x198, for the lines below a name
};

#endif
