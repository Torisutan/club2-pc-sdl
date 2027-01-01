// The file name is splash.c. These class names are in the exe, except those of the animations. The other names are ours.
#ifndef MCHUD_SPLASH_H
#define MCHUD_SPLASH_H

#include "data/base.h"
#include "data/fileio.h"
#include "text/format.h"
#include "text/string.h"
#include "vector/vector4.h"

class gfxTexture;
class hudSplash;
class sndControl;
class txtFontTex;

// Moves and scales a message while it is on the screen.
class hudSplashAnim : public datBase {
public:
	virtual void Attach(hudSplash *splash) { Splash = splash; Reset(); }
	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser, const char *name) {}

	hudSplash *Splash;                   // +0x04
	float Time;                          // +0x08, since the start
};

// A value that changes at an even speed.
struct hudSplashRange {
	hudSplashRange() { StartValue = 0.1f; EndValue = 1.0f; AnimLength = 1.0f; }

	void FileIO(datParser &parser, const char *name);
	float Get(float time) const { float start = StartValue; return start + (EndValue - start) / AnimLength * time; }

	float StartValue;                    // +0x00
	float EndValue;                      // +0x04
	float AnimLength;                    // +0x08, in seconds
};

// Fades a message in, and out at the end.
class hudSplashFade : public hudSplashAnim {
public:
	hudSplashFade();

	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser, const char *name);

private:
	hudSplashRange FadeIn;               // +0x0C
	hudSplashRange FadeOut;              // +0x18
	hudSplashRange ScaleIn;              // +0x24
	hudSplashRange ScaleOut;             // +0x30
	float StartOffset;                   // +0x3C, the message appears after this time
	float Length;                        // +0x40
	float Height;                        // +0x44, 0 to 1
	bool SoundPlayed;                    // +0x48
};

// The same, but at the end the message moves to the timer.
class hudSplashMoveToTimer : public hudSplashAnim {
public:
	hudSplashMoveToTimer();
	virtual ~hudSplashMoveToTimer() {}

	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser, const char *name);

private:
	hudSplashRange FadeIn;               // +0x0C
	hudSplashRange FadeOut;              // +0x18
	hudSplashRange ScaleIn;              // +0x24
	hudSplashRange ScaleOut;             // +0x30
	float Length;                        // +0x3C
	float MoveLength;                    // +0x40
	int DestOffsetX;                     // +0x44
	int DestOffsetY;                     // +0x48
	int SoundsPlayed;                    // +0x4C
};

// A message in the middle of the screen.
class hudSplash : public parFileIO {
public:
	hudSplash(int player, const char *name, hudSplashAnim *anim, const char *startSound, const char *endSound);
	~hudSplash();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName() { return "hudSplash"; }

	virtual void Draw(int offsetY);
	virtual void Init();
	virtual void Reset();
	virtual void SetActive(bool active);

	void SetReady(bool ready);
	void PlaySound(bool end);
	void SetPosition(float x, float y) { X = x; Y = y; }
	void SetScale(float scale) { Scale = scale; }
	void SetBlendColor(const Vector4 &color) { BlendColor = color; }

	hudSplashAnim *Anim;                 // +0x0C
	float X;                             // +0x10, the middle
	float Y;                             // +0x14
	float Scale;                         // +0x18
	Vector4 BlendColor;                  // +0x1C
	int Player;                          // +0x2C
	sndControl *StartSound;              // +0x30
	sndControl *EndSound;                // +0x34
	bool Active;                         // +0x38
	bool Ready;                          // +0x39
	char *DirName;                       // +0x3C
};

class hudSplashImage : public hudSplash {
public:
	hudSplashImage(int player, const char *textureName, const char *name, hudSplashAnim *anim, const char *sound);
	~hudSplashImage();

	virtual const char *GetClassName() { return "hudSplashImage"; }
	virtual void Draw(int offsetY);

private:
	gfxTexture *Texture;                 // +0x40
};

class hudSplashText : public hudSplash {
public:
	hudSplashText(int player, const char *name, hudSplashAnim *anim, const char *startSound, const char *endSound);
	~hudSplashText() {}

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "hudSplashText"; }
	virtual void Draw(int offsetY);

protected:
	txtFormat Format;                    // +0x40
};

// A text of the string table.
class hudSplashTranslatedText : public hudSplashText {
public:
	hudSplashTranslatedText(int player, const char *identifier, const char *name, hudSplashAnim *anim, const char *sound);
	virtual ~hudSplashTranslatedText();

	virtual const char *GetClassName() { return "hudSplashTranslatedText"; }
	virtual void Draw(int offsetY);

private:
	txtString String;                    // +0x80
};

// A text that the game makes up.
class hudSplashDynamicText : public hudSplashText {
public:
	hudSplashDynamicText(int player, int size, const char *fontName, const char *name, hudSplashAnim *anim, const char *startSound, const char *endSound);
	~hudSplashDynamicText();

	virtual const char *GetClassName() { return "hudSplashDynamicText"; }
	virtual void Draw(int offsetY);

	void SetText(const char *text);
	void SetText(const wchar_t *text);

private:
	wchar_t *Text;                       // +0x80
	txtFontTex *Font;                    // +0x84
};

class hudSplashMgr : public parFileIO {
public:
	// The messages. Those from TIME_CHANGED on, but for the first, are texts that the game makes up.
	enum {
		START_1,
		START_2,
		START_3,
		START_GO,
		LOSE_COPS,
		LOSE_COPS_2,
		LOST_COPS,
		TIME_CHANGED,
		WIN,
		LOSE,
		FINISHED,
		HOOKMAN,
		HOOKMAN_WIDE,
		HOOKMAN_TIMER,
		HOOKMAN_TIMER_2,
		FLAG_DELIVERED,
		FLAG_PICKUP,
		FLAG_LOST,
		PICKUP,
		PREPARE,
		WIN_RACE,
		PREPARE_2,
		MUSIC,
		FLAG_TEAM,
		FLAG_TEAM_BLUE,
		NumSplashes
	};

	hudSplashMgr();
	~hudSplashMgr();

	virtual const char *GetClassName() { return "hudSplashMgr"; }

	void Init(int player);
	void Draw();
	void Reset();
	void SetVisible(bool visible);
	void Start(int index);
	void Stop(int index);
	bool IsActive(int index);
	void SetText(int index, const char *text);
	void SetText(int index, const wchar_t *text);

private:
	hudSplash *Splashes[NumSplashes];    // +0x0C
	bool Visible;                        // +0x70
	bool Ready;                          // +0x71
	int OffsetY;                         // +0x74, of all messages
};

#endif
