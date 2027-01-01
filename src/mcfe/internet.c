// The internet part of the front end. mcFeInternet::GetMatchAttributeAddress is in a message. The file name and the other names are ours.
#include "mcfe/internet.h"
#include "mcfe/lobbyderived.h"
#include "mcfe/mainmenu.h"
#include "mcfe/names.h"
#include "mcfe/hostselectscreen.h"
#include "mcfe/networkwaitforplayersscreen.h"
#include "mcfe/quickmatchscreen.h"
#include "core/output.h"
#include "data/unicode.h"
#include "gamespy/sb_serverbrowsing.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/netmgr.h"
#include "mcgame/progressmanager.h"
#include "net/netio.h"
#include "ui/base.h"
#include "ui/variable.h"

#include <stdio.h>
#include <string.h>
#include "data/random.h"


bool mcFeInternet::Initialized;
bool mcFeInternet::Active;
int mcFeInternet::SearchState;
int mcFeInternet::CreateMatchResult;
bool mcFeInternet::MatchActive;
bool mcFeInternet::MatchReported;
int mcFeInternet::LoginState;
int mcFeInternet::ChosenMatch;                           // 0x0069570C
mcLobby *mcFeInternet::Lobby;
static bool WasInitialized;                              // 0x00695714, when the front end was left
static int NatCookie;                                    // 0x00695718, a random number, the same on both sides
int mcFeInternet::NatState;
static wchar_t MatchName[256];                           // 0x00695720, the size is a guess

static int SameVersionOnly = 1;                          // 0x006622D0
unsigned int mcFeInternet::PublicIP = 0xffffffff;
netAddress mcFeInternet::NatAddress;

// 0x00418000
void mcFeInternet::Update()
{
	if (Lobby) {
		Lobby->Update();
		if (LoginState == LOGIN_BUSY && Lobby->ListComplete) {
			Displayf("Search List Complete");
			Lobby->StopListing();
			Initialized = true;
			LoginState = RESULT_OK;
			SearchState = SEARCH_NONE;
			PublicIP = Lobby->GetPublicIP();
		}
	}
}

// 0x00418070
void mcFeInternet::Draw()
{
	Lobby->Draw();
}

// 0x00418080
int mcFeInternet::Activate()
{
	Active = true;
	return RESULT_OK;
}

// 0x00418090
int mcFeInternet::Deactivate()
{
	Active = false;
	return RESULT_OK;
}

// 0x004180A0
bool mcFeInternet::IsNatEnabled()
{
	if (Lobby && Lobby->NatEnabled)
		return true;
	return false;
}

// 0x004180C0
unsigned int mcFeInternet::GetNumNames()
{
	return Options.UserName[0] != 0;
}

// 0x004180D0
wchar_t *mcFeInternet::GetName(unsigned int index, wchar_t *buffer, int size)
{
	if (index > 1 || !Options.UserName[0])
		return 0;
	wcscpy(buffer, Options.UserName);
	return buffer;
}

// 0x00418100
wchar_t *mcFeInternet::GetLastName(wchar_t *buffer, int size)
{
	wcscpy(buffer, Options.UserName);
	return buffer;
}

int GetRandomNumber();                                   // 0x00418120


// 0x00418120
inline int GetRandomNumber()
{
	int number = 0;
	for (int i = 0; i < 4; i++)
		number |= (LocalRandom.irand() & 0xff) << (i * 8);
	return number;
}

// The nickname for the chat server, which must be unlike all others: MC, the length of the name as a letter, the name, and a random number.
// 0x004181A0
static void MakeNickname(const char *name, char *nickname, int size, unsigned int number)
{
	int length = 0;
	nickname[length++] = 'M';
	nickname[length++] = 'C';
	nickname[length++] = 'A' + strlen(name);
	while ((nickname[length++] = *name++) != 0)
		;
	length--;
	char digits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F' };
	for (int i = 0; i < 8; i++) {
		nickname[length + i] = digits[number >> 28];
		number <<= 4;
	}
	nickname[length + 8] = 0;
}

// 0x004182B0
int mcFeInternet::Init(const wchar_t *name)
{
	USES_UNICODE;
	char nickname[64];
	const char *ascii = ASCII_COPY(name);
	MakeNickname(ascii, nickname, sizeof(nickname), GetRandomNumber());
	Initialized = false;
	if (!Lobby->Init(ascii, nickname)) {
		Errorf("Failed to initialize gamespy");
		LoginState = LOGIN_NONE;
		return LOGIN_NONE;
	}
	if (PublicIP == -1) {
		// A search that finds nothing, only for our own address.
		LoginState = LOGIN_BUSY;
		Lobby->StartListing("city=999");
	} else {
		Initialized = true;
		LoginState = RESULT_OK;
	}
	SearchState = SEARCH_NONE;
	return RESULT_OK;
}

// 0x00418390
int mcFeInternet::CreateMatch(int city, int type, int hook, int race, int team, int timeOfDay, int weather, int powerups, int cars, bool hasPassword, int maxPlayers)
{
	mcLobbyMatch &match = Lobby->Match;
	match.HasPassword = hasPassword;
	match.City = city;
	match.Type = type;
	match.Hook = hook;
	match.Race = race;
	match.Team = team;
	match.TimeOfDay = timeOfDay;
	match.Weather = weather;
	match.Powerups = powerups;
	match.Cars = cars;
	if (Lobby->StartReporting()) {
		MatchActive = MatchReported = true;
		CreateMatchResult = RESULT_OK;
		return RESULT_OK;
	}
	CreateMatchResult = MATCH_FAILED;
	MatchReported = false;
	MatchActive = true;
	return RESULT_OK;
}

// 0x00418430
int mcFeInternet::UpdateMatch(int maxPlayers, int numPlayers, int city, int type, int hook, int race, int team, int timeOfDay, int weather, int powerups, int cars)
{
	Lobby->MatchChanged();
	return RESULT_OK;
}

// 0x00418440
int mcFeInternet::DeleteMatch()
{
	MatchActive = MatchReported = false;
	return Lobby->StopReporting() ? RESULT_OK : RESULT_FAILED;
}

// 0x00418460
void mcFeInternet::MatchJoined(int match)
{
	MatchActive = true;
}

// 0x00418470
void mcFeInternet::MatchEnded(bool ejected)
{
	if (MatchReported)
		DeleteMatch();
	MatchActive = false;
	CreateMatchResult = MATCH_NONE;
}

// 0x00418490
unsigned int mcFeInternet::GetPublicIP()
{
	return PublicIP;
}


// 0x004184A0
int mcFeInternet::FindMatchesByName(const wchar_t *name)
{
	char ascii[64];
	char filter[256];
	int length = 0;
	while (*name) {
		const wchar_t *c = name++;
		ascii[length++] = (char)*c;
	}
	ascii[length] = 0;
	if (SameVersionOnly)
		formatf(filter, sizeof(filter), "hostname like '%%%s%%' and protover=%d", ascii, NETMGR->GetVersion());
	else
		formatf(filter, sizeof(filter), "hostname like '%%%s%%'", ascii);
	Lobby->StartListing(filter);
	SearchState = SEARCH_BUSY;
	return RESULT_OK;
}

// 0x00418540
int mcFeInternet::FindMatches(int car, int city, int type, int hook, int race, int team, int timeOfDay, int weather, int powerups, int cars, bool noPassword)
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	char filter[256];
	char text[160];
	filter[0] = 0;
	if (city != -1) {
		formatf(text, sizeof(text), "%scity=%d", "", city);
		strcat(filter, text);
	} else if (!progress.IsCityOpen(mcRaceConfig::CITY_TOKYO, false)) {
		formatf(text, sizeof(text), "%scity<=%d", filter[0] ? " and " : "",
			progress.IsCityOpen(mcRaceConfig::CITY_PARIS, false) ? mcRaceConfig::CITY_PARIS : mcRaceConfig::CITY_LA);
		strcat(filter, text);
	}
	if (type != -1) {
		formatf(text, sizeof(text), "%stype=%d", filter[0] ? " and " : "", type);
		strcat(filter, text);
	}
	if (hook != -1) {
		formatf(text, sizeof(text), "%shook=%d", filter[0] ? " and " : "", hook);
		strcat(filter, text);
	}
	if (race != -1) {
		formatf(text, sizeof(text), "%srace=%d", filter[0] ? " and " : "", race);
		strcat(filter, text);
	}
	if (team != -1) {
		formatf(text, sizeof(text), "%steam=%d", filter[0] ? " and " : "", team);
		strcat(filter, text);
	}
	if (timeOfDay != -1) {
		formatf(text, sizeof(text), "%stod=%d", filter[0] ? " and " : "", timeOfDay);
		strcat(filter, text);
	}
	if (weather != -1) {
		formatf(text, sizeof(text), "%sweather=%d", filter[0] ? " and " : "", weather);
		strcat(filter, text);
	}
	if (powerups != -1) {
		formatf(text, sizeof(text), "%spowerups=%d", filter[0] ? " and " : "", powerups);
		strcat(filter, text);
	}

	// The cars that the player has decide which games can be joined.
	bool allowed[CARS_COPS + 1];
	memset(allowed, 0, sizeof(allowed));
	allowed[CARS_ALL] = true;
	if (progress.HasTokyoCar()) {
		allowed[CARS_TOKYO] = true;
		allowed[CARS_PARIS_TOKYO] = true;
		allowed[CARS_LA_PARIS_TOKYO] = true;
	}
	if (progress.HasParisCar()) {
		allowed[CARS_PARIS] = true;
		allowed[CARS_LA_PARIS] = true;
		allowed[CARS_PARIS_TOKYO] = true;
		allowed[CARS_LA_PARIS_TOKYO] = true;
	}
	if (progress.HasLACar()) {
		allowed[CARS_LA] = true;
		allowed[CARS_LA_PARIS] = true;
		allowed[CARS_LA_PARIS_TOKYO] = true;
	}
	if (progress.HasBike())
		allowed[CARS_BIKES] = true;
	if (progress.HasCopCar())
		allowed[CARS_COPS] = true;

	int i;
	switch (cars) {
	case CARS_LA:
	case CARS_PARIS:
	case CARS_TOKYO:
	case CARS_BIKES:
	case CARS_COPS:
		for (i = 0; i <= CARS_COPS; i++) {
			if (i != cars)
				allowed[i] = false;
		}
		break;
	case CARS_LA_PARIS:
		allowed[CARS_TOKYO] = false;
		allowed[CARS_PARIS_TOKYO] = false;
		allowed[CARS_LA_PARIS_TOKYO] = false;
		allowed[CARS_ALL] = false;
		allowed[CARS_BIKES] = false;
		allowed[CARS_COPS] = false;
		break;
	case CARS_PARIS_TOKYO:
		allowed[CARS_LA] = false;
		allowed[CARS_LA_PARIS] = false;
		allowed[CARS_LA_PARIS_TOKYO] = false;
		allowed[CARS_ALL] = false;
		allowed[CARS_BIKES] = false;
		allowed[CARS_COPS] = false;
		break;
	case CARS_LA_PARIS_TOKYO:
		allowed[CARS_ALL] = false;
		allowed[CARS_BIKES] = false;
		allowed[CARS_COPS] = false;
		break;
	}

	formatf(text, sizeof(text), "%s(", filter[0] ? " and " : "");
	strcat(filter, text);
	char carFilter[512];
	carFilter[0] = 0;
	for (i = 0; i <= CARS_COPS; i++) {
		if (allowed[i]) {
			formatf(text, sizeof(text), "%scars=%d", carFilter[0] ? " or " : "", i);
			strcat(carFilter, text);
		}
	}
	strcat(filter, carFilter);
	strcat(filter, ")");

	if (noPassword) {
		formatf(text, sizeof(text), "%shaspass=0", filter[0] ? " and " : "");
		strcat(filter, text);
	}
	formatf(text, sizeof(text), "%smaxplayers>0", filter[0] ? " and " : "");
	strcat(filter, text);
	if (SameVersionOnly) {
		formatf(text, sizeof(text), "%sprotover=%d", filter[0] ? " and " : "", NETMGR->GetVersion());
		strcat(filter, text);
	}
	Lobby->StartListing(filter);
	SearchState = SEARCH_BUSY;
	return RESULT_OK;
}

// 0x00418CC0
void mcFeInternet::StopSearch()
{
	Lobby->StopListing();
	SearchState = SEARCH_NONE;
}

// 0x00418CE0
bool mcFeInternet::IsSearching()
{
	return Lobby->Listing;
}

// 0x00418CF0
void mcFeInternet::StopNat()
{
	Lobby->StopNat(NatCookie);
	NatState = NAT_STOPPED;
}

// 0x00418D10
bool mcFeInternet::UpdateNat(int, bool *connected, netAddress *address)
{
	switch (NatState) {
	case NAT_NONE:
	case NAT_STOPPED:
		*connected = false;
		return true;
	case NAT_CONNECTED:
		*address = NatAddress;
		*connected = true;
		return true;
	case NAT_ERROR:
	case NAT_ERROR + 1:
	case NAT_ERROR + 2:
	case NAT_ERROR + 3:
		*connected = false;
		return true;
	case NAT_BUSY:
		return false;
	default:
		*connected = false;
		return false;
	}
}

// 0x00418D90
bool mcFeInternet::IsCarAllowed(int cars, int car)
{
	switch (cars) {
	case CARS_LA:
		return IsLACar(car);
	case CARS_PARIS:
		return IsParisCar(car);
	case CARS_TOKYO:
		return IsTokyoCar(car);
	case CARS_LA_PARIS:
		return IsLACar(car) || IsParisCar(car);
	case CARS_PARIS_TOKYO:
		return IsParisCar(car) || IsTokyoCar(car);
	case CARS_LA_PARIS_TOKYO:
		return IsLACar(car) || IsParisCar(car) || IsTokyoCar(car);
	case CARS_BIKES:
		return IsBike(car);
	case CARS_COPS:
		return IsCopCar(car);
	default:
		return true;
	}
}

// 0x00418E70
void mcFeInternet::Create()
{
	Lobby = mcLobbyDerived::Create();
	MatchActive = false;
	MatchReported = false;
	Active = false;
	Initialized = false;
	LoginState = LOGIN_NONE;
	CreateMatchResult = MATCH_NONE;
	NatCookie = 0;
	NatState = NAT_NONE;
	NatAddress.Reset();
	if (WasInitialized && netIO::State == 4) {
		wchar_t buffer[20];
		wchar_t *name = GetLastName(buffer, sizeof(buffer));
		if (name && *name)
			Init(name);
	}
}

// 0x00418F20
int mcFeInternet::InitGuest(int number)
{
	USES_UNICODE;
	char name[64];
	formatf(name, sizeof(name), "User%d", number);
	return Init(UNICODE_COPY(name));
}

// 0x00418F80
void mcFeInternet::Shutdown()
{
	if (NatState == NAT_BUSY)
		StopNat();
	Lobby->Shutdown();
	Initialized = false;
}

// 0x00418FB0
int mcFeInternet::GetNumMatches()
{
	return Lobby->Servers.Count;
}

// 0x00418FE0
void mcFeInternet::Destroy()
{
	WasInitialized = Initialized;
	if (Initialized)
		Shutdown();
	if (Active)
		Deactivate();
	mcLobbyDerived::Destroy();
	Lobby = 0;
	MatchActive = false;
}

// 0x00419020
__int64 mcFeInternet::GetMatchID(int match)
{
	return (int)Lobby->Servers[match].Server;
}

// 0x00419040
const wchar_t *mcFeInternet::GetMatchName(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	int length = strlen(SBServerGetStringValue(server, "hostname", "Unknown"));
	AsciiToUnicode(MatchName, SBServerGetStringValue(server, "hostname", "Unknown"), length + 1);
	return MatchName;
}

// 0x004190C0
int mcFeInternet::GetMatchCity(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "city", -1);
}

// 0x004190F0
int mcFeInternet::GetMatchType(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "type", -1);
}

// 0x00419120
int mcFeInternet::GetMatchHook(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "hook", -1);
}

// 0x00419150
int mcFeInternet::GetMatchRace(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "race", -1);
}

// 0x00419180
int mcFeInternet::GetMatchTeam(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "team", -1);
}

// 0x004191B0
int mcFeInternet::GetMatchTimeOfDay(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "tod", -1);
}

// 0x004191E0
int mcFeInternet::GetMatchWeather(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "weather", -1);
}

// 0x00419210
int mcFeInternet::GetMatchPowerups(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "powerups", -1);
}

// 0x00419240
int mcFeInternet::GetMatchCars(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "cars", -1);
}

// 0x00419270
bool mcFeInternet::MatchHasPassword(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "haspass", -1) == 1;
}


// 0x004192A0
int mcFeInternet::GetMatchAttributeAddress(int match, netAddress *address)
{
	SBServer server = Lobby->Servers[match].Server;
	unsigned int ip;
	int port;
	if (SBServerHasPrivateAddress(server)) {
		if (SwapBytes(SBServerGetPublicInetAddress(server)) == PublicIP) {
			// Both computers are behind the same router.
			ip = SwapBytes(SBServerGetPrivateInetAddress(server));
			port = SBServerGetPrivateQueryPort(server);
		} else if (SBServerDirectConnect(server)) {
			address->Set(SwapBytes(SBServerGetPublicInetAddress(server)), SBServerGetPublicQueryPort(server));
			return RESULT_OK;
		} else {
			Warningf("mcFeInternet::GetMatchAttributeAddress - Address is behind a NAT");
			return RESULT_BEHIND_NAT;
		}
	} else {
		ip = SwapBytes(SBServerGetPublicInetAddress(server));
		port = SBServerGetPublicQueryPort(server);
	}
	address->Set(ip, port);
	return RESULT_OK;
}

// 0x00419410
int mcFeInternet::GetMatchNumPlayers(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "numplayers", 0);
}

// 0x00419440
int mcFeInternet::GetMatchMaxPlayers(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "maxplayers", 0);
}

// Whether the host has sent more than what the list holds for every game.
// 0x00419470
bool mcFeInternet::HasMatchSettings(int match)
{
	const int NoValue = 123456;
	SBServer server = Lobby->Servers[match].Server;
	return SBServerGetIntValue(server, "cars", NoValue) != NoValue;
}

// 0x004194B0
int mcFeInternet::GetMatchPing(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	int ping = SBServerGetPing(server);
	if (ping == 9999)
		return PING_UNKNOWN;
	if (ping < 50)
		return PING_50;
	if (ping < 100)
		return PING_100;
	if (ping < 150)
		return PING_150;
	if (ping < 200)
		return PING_200;
	return PING_MORE;
}

// 0x00419520
bool mcFeInternet::MatchNeedsNat(int match)
{
	SBServer server = Lobby->Servers[match].Server;
	if (PublicIP == SwapBytes(SBServerGetPublicInetAddress(server)))
		return false;
	return SBServerDirectConnect(server) ? false : true;
}


// 0x00419590
void mcFeInternet::StartNat(int match)
{
	int cookie = 0;
	for (int i = 0; i < 4; i++)
		cookie |= (LocalRandom.irand() & 0xff) << (i * 8);
	NatCookie = cookie;
	SBServer server = Lobby->Servers[match].Server;
	unsigned int ip = SwapBytes(SBServerGetPublicInetAddress(server));
	int port = SBServerGetPublicQueryPort(server);
	netAddress address;
	address.Set(ip, port);
	Lobby->SendNatCookie(address, cookie);
	Lobby->BeginNat(cookie, 1, Lobby);
	NatState = NAT_BUSY;
}

// 0x004196E0
void mcFeInternet::ChooseAllowedCar(int cars)
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	int car = 0;
	switch (cars) {
	case CARS_LA:
		for (car = 9; car >= 0; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	case CARS_PARIS:
		for (car = 18; car >= 10; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	case CARS_TOKYO:
		for (car = 28; car >= 19; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	case CARS_LA_PARIS:
		for (car = 18; car >= 0; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	case CARS_PARIS_TOKYO:
		for (car = 28; car >= 10; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	case CARS_LA_PARIS_TOKYO:
		for (car = 28; car >= 0; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	case CARS_BIKES:
		if (progress.IsCarUnlocked(24))
			car = 24;
		else if (progress.IsCarUnlocked(15))
			car = 15;
		else if (progress.IsCarUnlocked(6))
			car = 6;
		break;
	case CARS_COPS:
		for (car = 31; car >= 29; car--) {
			if (progress.IsCarUnlocked(car))
				break;
		}
		break;
	}
	static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->SetInteger(car);
	HUB->GetMainMenu()->SelectFromVariables();
}

// Empty functions of the screens. In their own files the code of their callers would be different, so they stood in another one; that it was this
// one is a guess.
// 0x005C3560
void mcFeHostSelectScreen::Unknown5C3560()
{
}

// 0x005C3560
void mcFEHub::LanGameHosted()
{
}

// 0x005C3560
void mcFeNetworkWaitForPlayersScreen::Unknown5C3560()
{
}

// 0x005C3560
void mcFeQuickMatchScreen::Unknown5C3560()
{
}
