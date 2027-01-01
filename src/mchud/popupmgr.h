// The file name is popupmgr.c. The class name is in the exe, and so are the names of the colors and Scale. The other names are ours.
#ifndef MCHUD_POPUPMGR_H
#define MCHUD_POPUPMGR_H

#include "data/fileio.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

class mcPopup;

// Owns the popups. Each is in one of three lists.
class mcPopupMgr : public parFileIO {
public:
	mcPopupMgr(int count);
	~mcPopupMgr();

	static mcPopupMgr *Create(int count);
	static void Destroy();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName();

	void Update();
	void Draw(bool);

	// Takes a popup that nobody uses.
	mcPopup *Allocate(char player);
	// Gives it back. Without a list, the manager finds out in which of the two it is.
	void Free(mcPopup *popup, mcPopup **list);
	// Puts the popup on top of the open ones. deactivate: the one below it no longer reacts to the buttons.
	void Open(mcPopup *popup, bool deactivate);
	void Close(mcPopup *popup);

private:
	void DeleteList(mcPopup *list);
	void DrawBackground();
	bool IsInList(mcPopup *popup, mcPopup **list);
	void Remove(mcPopup *popup, mcPopup **list);
	void Add(mcPopup *popup, mcPopup **list, bool front);

	int Count;                                           // +0x0C, of all popups
	int UsedCount;                                       // +0x10
	mcPopup *OpenList;                                   // +0x14, the one on top first
	mcPopup *FreeList;                                   // +0x18
	mcPopup *ClosedList;                                 // +0x1C, someone has them, but they are not on the screen
	Vector4 BackgroundColor;                             // +0x20
	Vector4 RegularTextColor;                            // +0x30
	Vector4 SelectedTextColor;                           // +0x40
	Vector4 SelectedTextFadedOutColor;                   // +0x50
	Vector4 HeadingColor;                                // +0x60
	Vector2 Scale;                                       // +0x70
};

extern mcPopupMgr *POPUPMGR;

#endif
