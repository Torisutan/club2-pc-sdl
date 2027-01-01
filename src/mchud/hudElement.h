// The exe has the class names of the parts of the hud, but not of their base classes. All names here are ours.
#ifndef MCHUD_HUDELEMENT_H
#define MCHUD_HUDELEMENT_H

#include "data/fileio.h"

class hudHud;

// One thing on the hud of a player: a map, a counter, a gauge.
class hudElement : public parFileIO {
public:
	hudElement();
	~hudElement();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual const char *GetDirName();

	virtual void Init(int player, hudHud *hud, int anchor, const char *name);
	virtual void Init(int player, const char *name);
	virtual void Draw() = 0;
	virtual void Reset() {}
	virtual void Update();
	virtual void SetVisible(bool visible) { Visible = visible; }
	virtual void PositionChanged() {}

	void SetReady(bool ready);
	bool IsVisible() const { return Visible; }
	void GetPosition(int &x, int &y);    // merged with mcUiMouse::GetScale at 0x0044D4C0

protected:
	void UpdatePosition();

	int Player;                          // +0x0C
	int X;                               // +0x10, on the screen
	int Y;                               // +0x14
	hudHud *Hud;                         // +0x18
	int Anchor;                          // +0x1C, the place of the hud that Offset counts from
	int OffsetX;                         // +0x20
	int OffsetY;                         // +0x24
	bool Visible;                        // +0x28
	bool Ready;                          // +0x29, the textures are loaded
	int NumViews;                        // +0x2C, players on this screen
};

#endif
