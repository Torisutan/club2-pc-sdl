// The file name (listmenu.c), mcFeHostListMenu, mcFeSavegameSelectListMenu, mcFeLanguageSelectListMenu and mcFeMsgBoxListMenu are in the
// exe. The other names are ours: mcFeListMenu and mcFeHeadedListMenu return the class name of their base.
#ifndef MCFE_LISTMENU_H
#define MCFE_LISTMENU_H

#include "mcui/listmenu.h"

// A list in the colors of the front end.
class mcFeListMenu : public mcUiListMenu {
public:
	mcFeListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font, bool wordWrap);
	~mcFeListMenu();

	virtual void Update();

	void SetIgnoresMessageMode(bool on) { IgnoresMessageMode = on; }
	void SetCursorColor(float red, float green, float blue, float alpha) { CursorColor.Set(red, green, blue, alpha); }
	void SetHasCursorColor(bool on) { HasCursorColor = on; }

protected:
	bool IgnoresMessageMode;             // +0x1E8
	Vector4 CursorColor;                 // +0x1EC
	bool HasCursorColor;                 // +0x1FC, CursorColor counts, and not the one of mcFeColors
};

// The games in the network.
class mcFeHostListMenu : public mcFeListMenu {
public:
	enum { TextureCount = 10 };
	enum { TextureNone, TexturePingError, TexturePingUnknown, TexturePingPending, TexturePing0, TexturePing1, TexturePing2, TexturePing3,
		TexturePing4, TexturePadlock };
	// The types of a game, after the texts for them.
	enum { TYPE_ARCADE, TYPE_CHECKPOINT, TYPE_RACE_EDITOR, TYPE_BATTLE_MODES, TYPE_CRUISE, TYPE_CTF, TYPE_DETONATE };

	mcFeHostListMenu(const char *name, int priority);
	~mcFeHostListMenu();

	virtual const char *GetClassName() { return "mcFeHostListMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeHostListMenu", name)) return true; return mcUiListMenu::IsClass(name); }

	void AddMatch(long long key, bool hasPassword, const wchar_t *name, int city, int type, int hookman, int race, int numPlayers, int maxPlayers,
		int ping, int cars);

private:
	gfxTexture *Textures[TextureCount];  // +0x200
};

class mcFeSavegameSelectListMenu : public mcFeListMenu {
public:
	mcFeSavegameSelectListMenu(const char *name, int priority);
	~mcFeSavegameSelectListMenu();

	virtual const char *GetClassName() { return "mcFeSavegameSelectListMenu"; }
	virtual bool IsClass(const char *name)
	{
		if (!strcmp("mcFeSavegameSelectListMenu", name)) return true;
		return mcUiListMenu::IsClass(name);
	}

	void AddSavegame(long long key, const char *name, int city, int progress, int flags);
	void AddText(long long key, const wchar_t *text, int flags);
};

class mcFeLanguageSelectListMenu : public mcFeListMenu {
public:
	mcFeLanguageSelectListMenu(const char *name, int priority);
	~mcFeLanguageSelectListMenu();

	virtual const char *GetClassName() { return "mcFeLanguageSelectListMenu"; }
	virtual bool IsClass(const char *name)
	{
		if (!strcmp("mcFeLanguageSelectListMenu", name)) return true;
		return mcUiListMenu::IsClass(name);
	}

	void AddLanguage(long long key, const char *name, int flags);
};

class mcFeListMenuHeading;

// A list with a heading over each column. The headings are a list of their own, with one item.
class mcFeHeadedListMenu : public mcFeListMenu {
public:
	mcFeHeadedListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font, bool wordWrap);
	~mcFeHeadedListMenu();

	virtual void Update();
	virtual void Draw();
	virtual void Init() { mcFeListMenu::Init(); }        // 0x004465C0

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();

	// The headings are texts of the string table.
	void SetHeading(int column, const char *heading);
	void SetImageColumn(int column, const char *heading);
	void SetTextColumn(int column, int length, const char *heading);

private:
	Item *HeadingItem;                   // +0x200
	datRef<mcFeListMenuHeading> Heading; // +0x204
};

class mcFeMsgBoxListMenu : public mcFeListMenu {
public:
	mcFeMsgBoxListMenu(const char *name, int priority);
	~mcFeMsgBoxListMenu();

	virtual const char *GetClassName() { return "mcFeMsgBoxListMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeMsgBoxListMenu", name)) return true; return mcUiListMenu::IsClass(name); }
};

#endif
