// The file name is in the exe, next to its allocation.
#include "mcgame/unlocking.h"

#include <algorithm>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/progressmanager.h"
#include "parse/csv.h"


// At the end of the file.
extern const char *ConditionNames[];
extern const char *ItemNames[];

// 0x0053E930
void mcUnlocking::SplitId(unsigned int id, int &city, int &index) const
{
	city = id >> 16;
	index = id & 0xffff;
}

// 0x0053E950
int mcUnlocking::MakeId(int city, int index) const
{
	return (city << 16) + index;
}

// 0x0053E960
bool mcUnlocking::IsCityOpen(int city, bool career) const
{
	if (career)
		return IsUnlocked(ITEM_CITY, city);
	return AllCitiesOpen == true ? true : IsUnlocked(ITEM_CITY, city);
}

// 0x0053E9B0
bool mcUnlocking::IsRaceOpen(int city, int race) const
{
	if (AllRacesOpen == true)
		return true;
	int hookman;
	if (mcConfig::FindHookman(city, race, hookman))
		return Progress->IsRaceBeaten(city, race);
	return true;
}

// 0x0053EA00
bool mcUnlocking::IsRaceCustomizable(int city, int race) const
{
	if (AllCustomizationOpen == true)
		return true;
	int type = CityData[city].RaceInfo[race].Type;
	if (type != mcRaceConfig::TYPE_ROAM && type != mcRaceConfig::TYPE_CTF && type != mcRaceConfig::TYPE_DETONATE)
		return Progress->IsRaceBeaten(city, race);
	return true;
}

// 0x0053EA50
int mcUnlocking::GetLastCity(int) const
{
	for (int city = mcRaceConfig::CITY_TOKYO; city >= 0; city--)
		if (IsCityOpen(city, false))
			return city;
	return 0;
}


// 0x0053EB20
void mcUnlocking::BuildCondition(Condition &condition, const char *type, const char *name) const
{
	int id = 0;
	int i;
	for (i = 0; i < NUM_CONDITIONS; i++)
		if (stricmp(type, ConditionNames[i]) == 0)
			break;
	if (i >= NUM_CONDITIONS) {
		Warningf("mcUnlocking: undefined type identifier for condition: >%s<. Using bogus default condition instead.", type);
		condition.Type = CONDITION_RACE;
		condition.Id = id;
		return;
	}
	condition.Type = i;
	switch (i) {
	case CONDITION_CITY:
		condition.Id = mcConfig::LookupCity(name);
		break;
	case CONDITION_HOOKMAN:
	case CONDITION_HOOKMAN_THIS_CAREER: {
		int city;
		int hookman;
		if (mcConfig::FindHookmanByName(name, city, hookman))
			id = MakeId(city, hookman);
		else
			Warningf("mcUnlocking::BuildCondition: hookman %s does not exist, using bogus default value instead.", name);
		condition.Id = id;
		break;
	}
	case CONDITION_RACE:
	case CONDITION_IN_RACE: {
		int city;
		int race;
		if (mcConfig::FindRace(name, city, race))
			id = MakeId(city, race);
		else
			Warningf("mcUnlocking::BuildCondition: race %s does not exist, using bogus default value instead.", name);
		condition.Id = id;
		break;
	}
	case CONDITION_CAR:
		condition.Id = mcConfig::LookupCar(name);
		break;
	default:
		Quitf("mcUnlocking::BuildCondition: unhandled condition type (switch statement)");
	}
}

// 0x0053EC80
bool mcUnlocking::ConvertRuleIdsToNumerical(const char *typeName, const char *name, int &type, int &id) const
{
	int i;
	for (i = 0; i < NUM_ITEMS; i++)
		if (stricmp(typeName, ItemNames[i]) == 0)
			break;
	if (i >= NUM_ITEMS) {
		Warningf("mcUnlocking: undefined type identifier for the thing to unlock: %s.", typeName);
		return false;
	}
	type = i;
	switch (i) {
	case ITEM_CAR:
		id = mcConfig::LookupCar(name);
		break;
	case ITEM_HOOKMAN: {
		int city;
		int hookman;
		if (mcConfig::FindHookmanByName(name, city, hookman)) {
			id = MakeId(city, hookman);
		} else {
			Warningf("mcUnlocking:: hookman (%s) to unlock does not exist, ignoring rule.", name);
			return false;
		}
		break;
	}
	case ITEM_CITY:
		id = mcConfig::LookupCity(name);
		break;
	case ITEM_NITRO:
	case ITEM_TWO_WHEEL:
	case ITEM_SLIPSTREAM:
	case ITEM_BURNOUT:
	case ITEM_GYRO:
	case ITEM_TEMP_TWO_WHEEL:
	case ITEM_TEMP_SLIPSTREAM:
	case ITEM_TEMP_BURNOUT:
	case ITEM_TEMP_GYRO:
		id = 0;
		break;
	default:
		Quitf("mcUnlocking::ConvertRuleIdsToNumerical: unhandled item type");
	}
	return true;
}

// 0x0053EDB0
bool mcUnlocking::CheckRule(const Rule &rule) const
{
	bool open = true;
	for (int i = 0; i < rule.NumConditions && open == true; i++) {
		const Condition &condition = rule.Conditions[i];
		switch (condition.Type) {
		case CONDITION_RACE: {
			int city;
			int race;
			SplitId(condition.Id, city, race);
			if (!Progress->IsRaceBeaten(city, race))
				open = false;
			break;
		}
		case CONDITION_HOOKMAN:
		case CONDITION_HOOKMAN_THIS_CAREER: {
			int city;
			int hookman;
			SplitId(condition.Id, city, hookman);
			if (!Progress->IsHookmanBeaten(city, hookman, condition.Type == CONDITION_HOOKMAN_THIS_CAREER))
				open = false;
			break;
		}
		case CONDITION_CITY:
			if (!IsCityOpen(condition.Id, false))
				open = false;
			break;
		case CONDITION_IN_RACE: {
			int city;
			int race;
			SplitId(condition.Id, city, race);
			if (Progress->GetCity() != city || Progress->GetRace() != race)
				open = false;
			break;
		}
		case CONDITION_CAR:
			if (!IsCarUnlocked(condition.Id))
				open = false;
			break;
		default:
			Quitf("mcUnlocking::CheckRule: unhandled condition type (switch statement)");
		}
	}
	return open;
}

// Without a rule it is open.
// 0x0053FC40
bool mcUnlocking::IsUnlocked(int type, int id) const
{
	bool unlocked = false;
	Rule wanted = { type, (unsigned int)id, 0, 0 };
	std::vector<Rule>::const_iterator end = Rules.end();
	std::vector<Rule>::const_iterator rule = std::lower_bound(Rules.begin(), end, wanted, RuleLess());
	if (rule == end || rule->Type != type || rule->Id != (unsigned int)id)
		return true;
	do {
		if (rule->Type != type || rule->Id != (unsigned int)id)
			break;
		unlocked |= CheckRule(*rule);
		++rule;
	} while (rule != Rules.end());
	return unlocked;
}

// 0x0053FCE0
bool mcUnlocking::IsCarUnlocked(int car) const
{
	return AllVehiclesOpen == true ? true : IsUnlocked(ITEM_CAR, car);
}

// 0x0053FD00
bool mcUnlocking::IsHookmanUnlocked(int city, int hookman) const
{
	return IsUnlocked(ITEM_HOOKMAN, MakeId(city, hookman));
}

// 0x0053FD30
bool mcUnlocking::IsBoostUnlocked() const
{
	return AllAbilitiesOpen == true ? true : IsUnlocked(ITEM_NITRO, 0);
}

// 0x0053FD50
bool mcUnlocking::IsTwoWheelUnlocked(bool permanently) const
{
	if (AllAbilitiesOpen == true)
		return true;
	if (permanently)
		return IsUnlocked(ITEM_TWO_WHEEL, 0);
	return IsUnlocked(ITEM_TWO_WHEEL, 0) || IsUnlocked(ITEM_TEMP_TWO_WHEEL, 0);
}

// 0x0053FDA0
bool mcUnlocking::IsSlipstreamUnlocked(bool permanently) const
{
	if (AllAbilitiesOpen == true)
		return true;
	if (permanently)
		return IsUnlocked(ITEM_SLIPSTREAM, 0);
	return IsUnlocked(ITEM_SLIPSTREAM, 0) || IsUnlocked(ITEM_TEMP_SLIPSTREAM, 0);
}

// 0x0053FDF0
bool mcUnlocking::IsBurnoutUnlocked(bool permanently) const
{
	if (AllAbilitiesOpen == true)
		return true;
	if (permanently)
		return IsUnlocked(ITEM_BURNOUT, 0);
	return IsUnlocked(ITEM_BURNOUT, 0) || IsUnlocked(ITEM_TEMP_BURNOUT, 0);
}

// 0x0053FE40
bool mcUnlocking::IsGyroUnlocked(bool permanently) const
{
	if (AllAbilitiesOpen == true)
		return true;
	if (permanently)
		return IsUnlocked(ITEM_GYRO, 0);
	return IsUnlocked(ITEM_GYRO, 0) || IsUnlocked(ITEM_TEMP_GYRO, 0);
}

// 0x0053FE90
int mcUnlocking::GetLastUnlockedCar(bool, bool career) const
{
	for (int car = NUM_CARS - 1; car >= 0; car--)
		if ((!career || IsCareerCar(car) == true) && IsCarUnlocked(car))
			return car;
	return 0;
}

// 0x0053FED0
unsigned long long mcUnlocking::GetUnlockedCars() const
{
	unsigned long long cars = 0;
	for (int car = 0; car < NUM_CARS; car++)
		if (IsCarUnlocked(car))
			cars |= (unsigned long long)1 << car;
	return cars;
}

// 0x0053FF10
bool mcUnlocking::HasLACar() const
{
	for (int car = 0; car < NUM_CARS; car++)
		if (IsLACar(car) && IsCarUnlocked(car))
			return true;
	return false;
}

// 0x0053FF40
bool mcUnlocking::HasParisCar() const
{
	for (int car = 0; car < NUM_CARS; car++)
		if (IsParisCar(car) && IsCarUnlocked(car))
			return true;
	return false;
}

// 0x0053FF70
bool mcUnlocking::HasTokyoCar() const
{
	for (int car = 0; car < NUM_CARS; car++)
		if (IsTokyoCar(car) && IsCarUnlocked(car))
			return true;
	return false;
}

// 0x0053FFA0
bool mcUnlocking::HasBike() const
{
	for (int car = 0; car < NUM_CARS; car++)
		if (IsBike(car) && IsCarUnlocked(car))
			return true;
	return false;
}

// 0x0053FFD0
bool mcUnlocking::HasCopCar() const
{
	for (int car = 0; car < NUM_CARS; car++)
		if (IsCopCar(car) && IsCarUnlocked(car))
			return true;
	return false;
}

// 0x00540120
mcUnlocking::~mcUnlocking()
{
	for (std::vector<Rule>::iterator rule = Rules.begin(); rule != Rules.end(); ++rule)
		delete[] rule->Conditions;
}

// 0x00540430
mcUnlocking::mcUnlocking() : Loaded(false), Progress(0)
{
}

// 0x005404C0
void mcUnlocking::Load(mcProgressManager *progress, const char *name)
{
	if (!Loaded) {
		parCsvFile file;
		if (file.Load("", name, true, 6)) {
			int numRows = file.GetNumRows();
			for (int row = 0; row < numRows; row++) {
				if (*file.GetCell(row, 0) != 0 && *file.GetCell(row, 1) != 0) {
					int type;
					int id;
					if (ConvertRuleIdsToNumerical(file.GetCell(row, 0), file.GetCell(row, 1), type, id)) {
						Rule newRule = { type, (unsigned int)id, 0, 0 };
						Rules.push_back(newRule);
						Rule &rule = Rules.back();
						// The rest of the line has a type and a name for each condition.
						int numConditions = 0;
						for (int column = 2; column < 22; column += 2, numConditions++) {
							const char *cell = file.GetCell(row, column);
							if (!cell || *cell == 0)
								break;
						}
						rule.NumConditions = numConditions;
						rule.Conditions = NEW Condition[numConditions];
						for (int column = 2, condition = 0; column < numConditions * 2 + 2; column += 2, condition++)
							BuildCondition(rule.Conditions[condition], file.GetCell(row, column), file.GetCell(row, column + 1));
					}
				} else {
					Warningf("mcUnlocking: invalid rule in row %d", row);
				}
			}
			std::sort(Rules.begin(), Rules.end(), RuleLess());
			Loaded = true;
			Progress = progress;
		} else {
			Warningf("mcUnlocking: Unable to load unlocking rules %s", name);
		}
	}
}

// The names of the file for the conditions and for what they unlock, in the order of the ITEM_ constants. Our names. They stand here because Load is
// not EXACT with the strings in front of it.
const char *ConditionNames[] = { "R", "H", "HTCIO", "C", "IR", "V" };	// 0x00673670
// 0x00673688
const char *ItemNames[] = { "V", "H", "C", "NITRO", "2WD", "SST", "BO", "IAC", "TEMP_2WD", "TEMP_SST", "TEMP_BO", "TEMP_IAC" };
