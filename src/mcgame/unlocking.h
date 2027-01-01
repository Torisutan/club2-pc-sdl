// mcUnlocking, BuildCondition, ConvertRuleIdsToNumerical and CheckRule are in the messages of the exe, the file name is unlocking.c.
// The other names are ours.
#ifndef MCGAME_UNLOCKING_H
#define MCGAME_UNLOCKING_H

#include <vector>

class mcProgressManager;

// Decides what the player may use. tune/unlockingrules.csv has a line for each thing, with the conditions that open it.
class mcUnlocking {
public:
	// What a rule opens. The names in the file are at 0x00673688.
	enum {
		ITEM_CAR,
		ITEM_HOOKMAN,
		ITEM_CITY,
		ITEM_NITRO,
		ITEM_TWO_WHEEL,
		ITEM_SLIPSTREAM,
		ITEM_BURNOUT,
		ITEM_GYRO,
		// These are taken away again after some races.
		ITEM_TEMP_TWO_WHEEL,
		ITEM_TEMP_SLIPSTREAM,
		ITEM_TEMP_BURNOUT,
		ITEM_TEMP_GYRO,
		NUM_ITEMS
	};

	mcUnlocking();
	virtual ~mcUnlocking();

	void Load(mcProgressManager *progress, const char *name);

	int GetLastCity(int) const;                          // 0x0053EA50

	// What the player can do with the car. With true only what the first of two rules says, without the temporary one.
	bool IsBoostUnlocked() const;                        // 0x0053FD30
	bool IsTwoWheelUnlocked(bool permanently) const;     // 0x0053FD50
	bool IsSlipstreamUnlocked(bool permanently) const;   // 0x0053FDA0
	bool IsBurnoutUnlocked(bool permanently) const;      // 0x0053FDF0
	unsigned __int64 GetUnlockedCars() const;            // 0x0053FED0, a bit for each car
	bool IsGyroUnlocked(bool permanently) const;         // 0x0053FE40
	bool IsRaceOpen(int city, int race) const;           // 0x0053E9B0, false for the race of a hookman who is not beaten yet
	bool IsCityOpen(int city, bool career) const;        // 0x0053E960, career: even if all cities are open
	bool IsRaceCustomizable(int city, int race) const;   // 0x0053EA00, false for a career race that is not beaten yet
	bool IsCarUnlocked(int car) const;                   // 0x0053FCE0
	bool IsHookmanUnlocked(int city, int hookman) const; // 0x0053FD00

	int GetLastUnlockedCar(bool, bool career) const;     // 0x0053FE90, career: only those of the career

	// Whether there is at least one unlocked car of the kind.
	bool HasLACar() const;                               // 0x0053FF10
	bool HasParisCar() const;                            // 0x0053FF40
	bool HasTokyoCar() const;                            // 0x0053FF70
	bool HasBike() const;                                // 0x0053FFA0
	bool HasCopCar() const;                              // 0x0053FFD0

private:
	// What has to be done. The names in the file are at 0x00673670.
	enum {
		CONDITION_RACE,
		CONDITION_HOOKMAN,
		CONDITION_HOOKMAN_THIS_CAREER,
		CONDITION_CITY,
		CONDITION_IN_RACE,
		CONDITION_CAR,
		NUM_CONDITIONS
	};

	struct Condition {
		int Type;                                        // +0x00
		int Id;                                          // +0x04
	};

	struct Rule {
		int Type;                                        // +0x00
		unsigned int Id;                                 // +0x04
		int NumConditions;                               // +0x08
		Condition *Conditions;                           // +0x0C
	};

	struct RuleLess {
		bool operator()(const Rule &a, const Rule &b) const
{ return a.Type != b.Type ? a.Type < b.Type : a.Id < b.Id; }
	};

	void SplitId(unsigned int id, int &city, int &index) const;
	int MakeId(int city, int index) const;
	void BuildCondition(Condition &condition, const char *type, const char *name) const;
	bool ConvertRuleIdsToNumerical(const char *typeName, const char *name, int &type, int &id) const;
	bool CheckRule(const Rule &rule) const;
	bool IsUnlocked(int type, int id) const;

	bool Loaded;                                         // +0x04
	mcProgressManager *Progress;                         // +0x08
	std::vector<Rule> Rules;                             // +0x0C, sorted
};

#endif
