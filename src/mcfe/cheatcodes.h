// The file name (cheatcodes.c) and the class name are in the exe. The other names are ours.
#ifndef MCFE_CHEATCODES_H
#define MCFE_CHEATCODES_H

#include "mcfe/hub.h"
#include "mcui/group.h"

class mcFeCheatCodesWidgets;
class sndControl;

// A bit of Cheats for each. For the codes see mcFeCheatCodes::EnterCode.
enum {
	CHEAT_ALL_IN_RACE = 0x0001,                          // infinite nitro, weapons and no damage
	CHEAT_ALL_OPEN = 0x0002,
	CHEAT_NO_DAMAGE = 0x0004,
	CHEAT_8 = 0x0008,
	CHEAT_WEAPONS = 0x0010,
	CHEAT_RACES_OPEN = 0x0020,
	CHEAT_CITIES_OPEN = 0x0040,
	CHEAT_VEHICLES_OPEN = 0x0080,                        // has no code
	CHEAT_CUSTOMIZATION_OPEN = 0x0100,
	CHEAT_ABILITIES_OPEN = 0x0200,
	CHEAT_INFINITE_NITRO = 0x0400,
	CHEAT_GYRO = 0x1000,                                 // for mcCarGyro, which turns the car in the air
	CHEAT_2000 = 0x2000,
	CHEAT_TURBO_BLUR = 0x4000,
	CHEAT_GAME_SPEED = 0x10000
};

// Where the player types cheat codes.
class mcFeCheatCodes : public mcUiGroup {
public:
	mcFeCheatCodes(const char *name, int priority);
	~mcFeCheatCodes();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void FileIO(datParser &parser) { mcUiGroup::FileIO(parser); }
	virtual const char *GetClassName() { return "mcFeCheatCodes"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeCheatCodes", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual bool IsMoving();

	// For the cheats up to CHEAT_TURBO_BLUR. Those that open something or change the blur are only ever turned on.
	void SetCheat(int cheat, bool on);

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	void UpdatePerimeter();
	bool EnterCode(const char *text);                    // false if it is none

	datRef<mcFeCheatCodesWidgets> Items; // +0x60
	bool Opening;                        // +0x64, the keyboard starts to work when nothing moves any more
	bool Shown;                          // +0x65, not used
	int Unknown68;
	int Unknown6C;                       // +0x6C, 1 after Show
	sndControl *Sound;                   // +0x70
};

// The cheats that the player has typed.
extern int Cheats;                                       // 0x006957C0

// What the cheats change elsewhere. The names are guesses.
extern float AIDifficulty;                               // 0x006630C8, 0 to 1
extern bool Unknown0069939C;                             // read at 0x004C78A4, for the lights of the car of the player
extern bool Unknown006C38D4;                             // doubles a value in 0x005428F0

inline uiRef<mcFeCheatCodes> mcFEHub::GetCheatCodes() const { return Widgets->CheatCodes; }

#endif
