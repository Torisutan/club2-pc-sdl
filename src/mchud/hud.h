// The file name is hud.c. The class name is in the exe, and so are the names of the anchors. The other names are ours.
#ifndef MCHUD_HUD_H
#define MCHUD_HUD_H

#include "data/fileio.h"

class hudArrow;
class hudChat;
class hudDamage;
class hudDropCounter;
class hudFlag;
class hudGear;
class hudLapCounter;
class hudMapGlobal;
class hudMapLocal;
class hudNitro;
class hudPowerup;
class hudRankDisplay;
class hudRearViewMirror;
class hudSpeedometer;
class hudSplashMgr;
class hudSSTurbo;
class hudTachometer;
class mcHudClock;
class mcHudTimer;

// Everything that is drawn over the view of one player.
class hudHud : public parFileIO {
public:
	// Where the elements are. The names are those of the tuning file.
	enum {
		ANCHOR_SPEEDOMETER,
		ANCHOR_LOCAL_MAP,
		ANCHOR_GLOBAL_MAP,
		ANCHOR_REAR_VIEW_MIRROR,
		ANCHOR_LEFT_STATS,
		ANCHOR_RIGHT_STATS,
		ANCHOR_CHAT,
		ANCHOR_NOTIFY,
		ANCHOR_NONE,                                     // "origin"
		NumAnchors
	};

	hudHud();
	~hudHud();

	static hudHud *Create(int player);

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName() { return "hudHud"; }

	void Init(int player);
	void Reset();
	void Update();
	void Draw();
	void SetVisible(bool visible) { Visible = visible; }
	bool IsVisible() const { return Visible; }
	void SetElementsVisible(bool visible);               // all but the splash messages and the global map
	void SetChatActive(bool active);
	bool IsChatActive();
	hudChat *GetChat() const { return Chat; }
	void GetAnchor(int anchor, int &x, int &y);
	hudLapCounter *GetLapCounter() const { return LapCounter; }
	hudSplashMgr *GetSplash() const { return Splash; }
	mcHudTimer *GetTimer() const { return Timer; }
	mcHudClock *GetClock() const { return Clock; }
	hudMapGlobal *GetGlobalMap() const { return GlobalMap; }

	// "tune/hud/dynamic-hires" for a large screen.
	static const char *GetTuneDirName();

private:
	// A coordinate between two sides of a view.
	struct Side {
		Side();

		int GetPosition(int first, int last);
		void FileIO(datParser &parser, const char *name);

		float RelativePosition;                          // 0 to 1
		int MinDistance;                                 // to a side
		int MaxDistance;                                 // to the closer side
	};

	struct AnchorPoint {
		int GetX(int left, int right);
		int GetY(int top, int bottom);
		void FileIO(datParser &parser, const char *name);

		Side X;
		Side Y;
	};

	hudArrow *Arrow;                                     // +0x0C
	hudMapLocal *LocalMap;                               // +0x10
	hudMapGlobal *GlobalMap;                             // +0x14
	hudRearViewMirror *RearViewMirror;                   // +0x18
	hudSpeedometer *Speedometer;                         // +0x1C
	hudTachometer *Tachometer;                           // +0x20
	hudGear *Gear;                                       // +0x24
	hudDamage *Damage;                                   // +0x28
	hudSSTurbo *SSTurbo;                                 // +0x2C
	hudNitro *Nitro;                                     // +0x30
	mcHudTimer *Timer;                                   // +0x34
	mcHudClock *Clock;                                   // +0x38
	hudSplashMgr *Splash;                                // +0x3C
	hudRankDisplay *RankDisplay;                         // +0x40
	hudLapCounter *LapCounter;                           // +0x44
	hudDropCounter *DropCounter;                         // +0x48
	hudPowerup *Powerup;                                 // +0x4C
	hudFlag *Flag;                                       // +0x50
	hudChat *Chat;                                       // +0x54
	int Player;                                          // +0x58
	bool Visible;                                        // +0x5C
	bool ChatActive;                                     // +0x5D
	AnchorPoint Anchors[NumAnchors];                     // +0x60

	static const char *AnchorNames[NumAnchors];
};

#endif
