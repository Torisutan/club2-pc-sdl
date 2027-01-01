// The file name is in the exe. The class has no other trace there: all names here are ours.
#ifndef UI_BITMAP_H
#define UI_BITMAP_H

class uiString;

class uiBitmap {
public:
	static void InitClass();
	static void KillClass();

private:
	static uiString *Folder;             // as in uiImage
};

#endif
