// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/networkwaitforplayersscreen.h"
#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/texture.h"
#include "input/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcfe/heading.h"
#include "mcfe/internet.h"
#include "mcfe/keyboard.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "mcgame/cardamage.h"
#include "mcgame/const.h"
#include "mcgame/netmgr.h"
#include "mcgame/options.h"
#include "mcgame/netpacket.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcraceed/raceeditor.h"
#include "mcui/mouse.h"
#include "text/fonttex.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/input.h"
#include "ui/table.h"
#include "ui/text.h"
#include "ui/variable.h"


// #line gives an allocation its original line number, which the exe holds.

class mcFeNetworkWaitForPlayersWidgets : public datRefCount {
public:
	enum { NumDescriptions = 6 };

	mcFeNetworkWaitForPlayersWidgets();

	uiRef<uiWidget> Unknown08;           // +0x08, these three are not used
	uiRef<uiWidget> Unknown0C;           // +0x0C
	datRef<datRefCount> Unknown10;       // +0x10
	uiRef<uiTable> DescriptionsTable;    // +0x14
	uiRef<uiDynamicText> Descriptions[NumDescriptions];	// +0x18, the settings of the race
	uiRef<uiTranslatedText> WaitingForDataText;            // +0x30
	uiRef<uiTranslatedText> ClientRaceStartingText;        // +0x34
	uiRef<uiTranslatedText> RaceStartingText;              // +0x38
	uiRef<uiTranslatedText> RaceStarting3Text;             // +0x3C
	uiRef<uiTranslatedText> RaceStarting2Text;             // +0x40
	uiRef<uiTranslatedText> RaceStarting1Text;             // +0x44
	uiRef<uiTranslatedText> RaceStartingGoText;            // +0x48
	uiRef<uiDynamicText> RaceStartingNumPlayersText;       // +0x4C
	uiRef<mcFePlayerListMenu> Players;   // +0x50
	uiRef<uiInput> ChatInput;            // +0x54, used while the keyboard is on the screen
	uiRef<mcFeKeyboard> ChatKeyboard;    // +0x58
	uiRef<mcFeChatListMenu> Chat;        // +0x5C
	uiRef<mcFeHeading> ChatHeading;      // +0x60
	uiRef<mcFeMsgBox> ConfirmBox;        // +0x64, asks before the player leaves or throws out another one
	uiRef<mcFeMsgBox> ErrorBox;          // +0x68
};

// 0x00421610
bool mcFeNetworkWaitForPlayersScreen::AcceptsInput()
{
	return !IsMoving() && !ConfirmingBoot && (State == StateWaiting || State == StateChatKeyboard || State == StateJoining || State == StateSearching);
}

// 0x00421650
bool mcFeNetworkWaitForPlayersScreen::HasAcceptSound()
{
	return State == StateWaiting && NETMGR->GetMyIndex() == 0 && CountdownStart <= 0;
}

// 0x00421680
void mcFeNetworkWaitForPlayersScreen::ReceivedNewCustomRace()
{
	Displayf("mcFeNetworkWaitForPlayersScreen::ReceivedNewCustomRace");
	NextRace.Unknown039 = true;
}

// 0x004216A0
void mcFeNetworkWaitForPlayersScreen::HandleHostInfo(netPacket *packet, const netAddress &from)
{
	USES_UNICODE;
	if (State != StateSearching) {
		Warningf("Got HOST_INFO but we're not searching for a host");
		return;
	}
	const wchar_t *name = Options.UserName;
	if (!wcslen(name)) {
		if (strlen(Options.PlayerName))
			name = UNICODE_COPY(Options.PlayerName);
		else
			name = UNICODE_COPY("Player");
	}
	State = StateJoining;
	StateTime = datTimeManager::GetElapsedTime();
	NETMGR->SetPublicIP(0);
	NETMGR->SetRanked(false);
	NETMGR->Join(from, name, 0, 0, 0);
}

// 0x004217A0
void mcFeNetworkWaitForPlayersScreen::Leave()
{
	mcFEHub *hub = HUB;
	if (NETMGR->IsActive()) {
		if (NETMGR->GetMyIndex() == 0)
			NETMGR->Quit(QUIT_HOST_LEFT);
		else
			NETMGR->Quit(QUIT_LEFT);
	}
	hub->Back();
	State = StateQuitting;
	HasRaceConfig = false;
}


// 0x004217E0
void mcFeNetworkWaitForPlayersScreen::RemoveExtraTeamMembers(bool onlyPresent)
{
	int teams = NextRace.Teams;
	int red = 0;
	int blue = 0;
	int count = onlyPresent ? NETMGR->GetPeerCount() : NextRace.NumPlayers;
	int half = (count + 1) / 2;
	int i;
	for (i = 0; i < NextRace.NumPlayers; i++) {
		if (NETMGR->IsValid(i)) {
			switch (NextRace.Players[i].Team) {
				case 0:
					break;
				case 1:
					red++;
					break;
				case 2:
					blue++;
					break;
				default:
					Quitf("mcFeNetworkWaitForPlayersScreen::AutoAssignColorsForNeutralTeamMembers(): Unsupported team color");
					break;
			}
		}
	}
	for (i = NextRace.NumPlayers - 1; i >= 0; i--) {
		if (NETMGR->IsValid(i)) {
			if (NextRace.Players[i].Team == 1) {
				if ((teams == 2 && red > half) || (teams == 3 && red >= count)) {
					red--;
					NextRace.Players[i].Team = 0;
				}
			} else if (NextRace.Players[i].Team == 2) {
				if ((teams == 2 && blue > half) || (teams == 3 && blue >= count)) {
					blue--;
					NextRace.Players[i].Team = 0;
				}
			}
		}
	}
}

// 0x00421920
void mcFeNetworkWaitForPlayersScreen::AutoAssignColorsForNeutralTeamMembers()
{
	int red = 0;
	int blue = 0;
	int i;
	for (i = 0; i < NextRace.NumPlayers; i++) {
		if (NETMGR->IsValid(i)) {
			switch (NextRace.Players[i].Team) {
				case 0:
					break;
				case 1:
					red++;
					break;
				case 2:
					blue++;
					break;
				default:
					Quitf("mcFeNetworkWaitForPlayersScreen::AutoAssignColorsForNeutralTeamMembers(): Unsupported team color");
					break;
			}
		}
	}
	for (i = 0; i < NextRace.NumPlayers; i++) {
		if (NETMGR->IsValid(i) && NextRace.Players[i].Team == 0) {
			if (red < blue) {
				NextRace.Players[i].Team = 1;
				red++;
			} else if (red > blue) {
				NextRace.Players[i].Team = 2;
				blue++;
			} else if (LocalRandom.irand() % 2 == 0) {
				NextRace.Players[i].Team = 1;
				red++;
			} else {
				NextRace.Players[i].Team = 2;
				blue++;
			}
		}
	}
}

// 0x00421A10
void mcFeNetworkWaitForPlayersScreen::Draw()
{
	mcUiGroup::Draw();
	mcFeInternet::Draw();
}

// 0x00421A20
void mcFeNetworkWaitForPlayersScreen::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "%s.DescriptionTextColor", Name->Get());
	parser.AddValue(name, &DescriptionTextColor);
	formatf(name, sizeof(name), "%s.WaitingForDataTextColor", Name->Get());
	parser.AddValue(name, &WaitingForDataTextColor);
	formatf(name, sizeof(name), "%s.RaceStartingTextColor", Name->Get());
	parser.AddValue(name, &RaceStartingTextColor);
	formatf(name, sizeof(name), "%s.TextShadowColor", Name->Get());
	parser.AddValue(name, &TextShadowColor);
	formatf(name, sizeof(name), "%s.DescriptionTextShadowColor", Name->Get());
	parser.AddValue(name, &DescriptionTextShadowColor);
	formatf(name, sizeof(name), "%s.TextScale", Name->Get());
	parser.AddValue(name, &TextScale);
	formatf(name, sizeof(name), "%s.RaceStartTextScale", Name->Get());
	parser.AddValue(name, &RaceStartTextScale);
	formatf(name, sizeof(name), "%s.ShadowOffsetX", Name->Get());
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "%s.ShadowOffsetY", Name->Get());
	parser.AddValue(name, &ShadowOffsetY);
	DescriptionTextAnim.FileIO(parser, "DescriptionTextAnim");
	WaitingForDataTextAnim.FileIO(parser, "WaitingForDataTextAnim");
	RaceStartingAnimConfig.FileIO(parser, "RaceStartingAnimConfig");
}

// 0x00421C40
mcFePlayerListMenu::mcFePlayerListMenu(const char *name, int priority)
	: mcUiListMenu(name, NumColumns, mcRaceConfig::MaxPlayers, priority, true, "navigator_largest", false), Multiplier(1.0f, 1.0f, 1.0f, 1.0f)
{
	Textures[TextureNone] = 0;
	Textures[TextureArrowLeft] = gfxGetTexture("ui_arrowleft", true, false);
	Textures[TextureArrowRight] = gfxGetTexture("ui_arrowright", true, false);
	Textures[TexturePingError] = gfxGetTexture("ui_ping_error", true, false);
	Textures[TexturePingUnknown] = gfxGetTexture("ui_ping_unknown", true, false);
	Textures[TexturePingPending] = gfxGetTexture("ui_ping_pending", true, false);
	Textures[TexturePing0] = gfxGetTexture("ui_ping_0", true, false);
	Textures[TexturePing1] = gfxGetTexture("ui_ping_1", true, false);
	Textures[TexturePing2] = gfxGetTexture("ui_ping_2", true, false);
	Textures[TexturePing3] = gfxGetTexture("ui_ping_3", true, false);
	Textures[TexturePing4] = gfxGetTexture("ui_ping_4", true, false);
	SetTextColumn(ColumnName, 35);
	SetImageColumn(ColumnLeft);
	SetTextColumn(ColumnCar, 30);
	SetImageColumn(ColumnRight);
	SetImageColumn(ColumnConnection);
	TeamColors[0].Set(0.5f, 0.5f, 0.5f, 1.0f);
	TeamColors[1].Set(0.7f, 0.1f, 0.1f, 1.0f);
	TeamColors[2].Set(0.1f, 0.1f, 0.7f, 1.0f);
	CursorTeamColors[0].Set(0.7f, 0.7f, 0.7f, 1.0f);
	CursorTeamColors[1].Set(0.8f, 0.2f, 0.2f, 1.0f);
	CursorTeamColors[2].Set(0.2f, 0.2f, 0.8f, 1.0f);
	CreateTexts();
	RowCount = 0;
	CanChangeCar = false;
	CarChangeTime = 0.0f;
}

// 0x00421F00
mcFePlayerListMenu::~mcFePlayerListMenu()
{
	for (int i = 0; i < TextureCount; i++)
		gfxReleaseTexture(Textures[i]);
}

// 0x00421F40
void mcFePlayerListMenu::AddPlayer(__int64 key, const wchar_t *name, int car, bool local, bool valid, int connection, int unused)
{
	int flags = 0;
	if (!valid)
		flags = ItemDisabled;
	Item *item = AddItem(key, flags);
	int texture = TextureNone;
	switch (connection) {
		case mcFeInternet::PING_NONE:
			texture = TextureNone;
			break;
		case mcFeInternet::PING_ERROR:
			texture = TexturePingError;
			break;
		case mcFeInternet::PING_UNKNOWN:
			texture = TexturePingUnknown;
			break;
		case mcFeInternet::PING_PENDING:
			texture = TexturePingPending;
			break;
		case mcFeInternet::PING_MORE:
			texture = TexturePing0;
			break;
		case mcFeInternet::PING_200:
			texture = TexturePing1;
			break;
		case mcFeInternet::PING_150:
			texture = TexturePing2;
			break;
		case mcFeInternet::PING_100:
			texture = TexturePing3;
			break;
		case mcFeInternet::PING_50:
			texture = TexturePing4;
			break;
	}
	SetTexture(item, ColumnConnection, Textures[texture]);
	SetText(item, ColumnName, name);
	if (local && GetCursorRow() == RowCount) {
		SetTexture(item, ColumnLeft, Textures[TextureArrowLeft]);
		SetTexture(item, ColumnRight, Textures[TextureArrowRight]);
		LocalRow = RowCount;
	} else {
		SetTexture(item, ColumnLeft, Textures[TextureNone]);
		SetTexture(item, ColumnRight, Textures[TextureNone]);
	}
	if (car < 32) {
		char identifier[80];
		formatf(identifier, sizeof(identifier), "CM_%s", CarNames[car]);
		SetText(item, ColumnCar, STRINGTABLE.Get(identifier)->Text);
	}
	if (valid)
		ValidMask |= 1 << RowCount;
	RowCount++;
}

// 0x004220F0
void mcFePlayerListMenu::Reset()
{
	Clear(false);
	CarChangeTime = 0.0f;
}

// 0x00422110
void mcFePlayerListMenu::Clear(bool onlyNext)
{
	mcUiListMenu::Clear(onlyNext);
	RowCount = 0;
	ValidMask = 0;
}

// Tells the others the car, not before the player has stopped to change it unless now is true.
// 0x00422130
void mcFePlayerListMenu::SendCar(bool now)
{
	if (CarChangeTime > 0.0f || now) {
		mcRaceConfig::Player &player = NextRace.Players[NETMGR->GetMyIndex()];
		NETMGR->SendPlayerConfig(player.Car, player.Paint, mcPlayerConfigPacket::CAR_AND_PAINT);
		CarChangeTime = 0.0f;
	}
}

// 0x00422190
bool mcFePlayerListMenu::IsMouseOnArrow(bool left)
{
	int top, first, last;
	int row = GetCursorRow();
	mcUiMouse *mouse = mcUiMouse::Instance;
	int mouseX = mouse->GetX();
	int mouseY = mouse->GetY();
	int x = X;
	int column = left ? ColumnLeft : ColumnRight;
	if (row == LocalRow) {
		for (int i = 0; i < column; i++)
			x += Columns[i].Width;
		if (mouseX >= x && mouseX <= x + Columns[column].Width) {
			GetVisibleRows(CurrentList, row, Y, top, first, last);
			int y = (row - first) * RowHeight + top;
			return mouseY > y && mouseY < y + RowHeight;
		}
	}
	return false;
}

// 0x00422280
void mcFePlayerListMenu::GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse)
{
	if (NETMGR->IsValid(row) && (NextRace.Teams == 2 || NextRace.Teams == 3)) {
		int team = NextRace.Players[row].Team;
		float teamPulse = Abs(sinf(datTimeManager::GetElapsedTime() * CursorPulseSpeed));
		if (row == cursorRow)
			color.Lerp(teamPulse * progress, TeamColors[team], CursorTeamColors[team]);
		else if (row == lastCursorRow)
			color.Lerp(1.0f - progress, TeamColors[team], CursorTeamColors[team]);
		else
			color = TeamColors[team];
		color.Multiply(Multiplier);
	} else {
		mcUiListMenu::GetItemColor(color, row, cursorRow, lastCursorRow, progress, pulse);
	}
}

// 0x004223C0
void mcFePlayerListMenu::FileIO(datParser &parser)
{
	mcUiListMenu::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[100];
	formatf(name, sizeof(name), "%sTeamColorRed", prefix);
	parser.AddValue(name, &TeamColors[1]);
	formatf(name, sizeof(name), "%sTeamColorBlue", prefix);
	parser.AddValue(name, &TeamColors[2]);
	formatf(name, sizeof(name), "%sTeamColorUndecided", prefix);
	parser.AddValue(name, &TeamColors[0]);
	formatf(name, sizeof(name), "%sCursorTeamColorRed", prefix);
	parser.AddValue(name, &CursorTeamColors[1]);
	formatf(name, sizeof(name), "%sCursorTeamColorBlue", prefix);
	parser.AddValue(name, &CursorTeamColors[2]);
	formatf(name, sizeof(name), "%sCursorTeamColorUndecided", prefix);
	parser.AddValue(name, &CursorTeamColors[0]);
}

// 0x00422540
mcFeChatListMenu::mcFeChatListMenu(const char *name, int priority)
	: mcFeListMenu(name, 1, MaxLines, priority, true, "navigator_largest", false)
{
	SetTextColumn(0, LineLength);
	CreateTexts();
	LineCount = 0;
	LineColors[0].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[1].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[2].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[3].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[4].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[5].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[6].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[7].Set(0.75f, 0.75f, 0.75f, 1.0f);
	IgnoresMessageMode = true;
}

// 0x00422660
mcFeChatListMenu::~mcFeChatListMenu()
{
}

// 0x00422670
void mcFeChatListMenu::Update()
{
	Clear(true);
	for (unsigned int i = 0; i < LineCount; i++) {
		Item *item = mcFeListMenu::AddItem(i, 0);
		SetText(item, 0, Lines[i]);
	}
	mcFeListMenu::Update();
}

// Breaks the message into lines and moves the old lines up.
// 0x004226C0
void mcFeChatListMenu::AddItem(int player, const wchar_t *name, const char *text)
{
	USES_UNICODE;
	wchar_t message[200];
	wcscpy(message, name);
	wcscat(message, UNICODE_COPY(": "));
	wcscat(message, UNICODE_COPY(text));

	int length = wcslen(message);
	const wchar_t *line = message;
	float zoom = TextZoom;
	int maxWidth = Columns[0].Width - 1;
	short *glyphs = (short *)_alloca(length * sizeof(short));
	int nameLength = wcslen(name) + 1;
	int i;
	for (i = 0; i < length; i++) {
		wchar_t c = message[i];
		glyphs[i] = -1;
		if (c == '\n' || c == '\r' || c == ' ')
			continue;
		if (c < 256 && Font->GetLastAscii() > 0) {
			unsigned short glyph = Font->GetAsciiGlyph(c);
			if (Font->GetGlyph(glyph).Code == c)
				glyphs[i] = glyph;
		} else {
			unsigned short first = Font->GetLastAscii();
			unsigned short last = Font->GetNumGlyphs() - 1;
			if (Font->GetGlyph(first).Code <= c && Font->GetGlyph(last).Code >= c) {
				while (first <= last) {
					unsigned short middle = first + ((last - first) >> 1);
					if (Font->GetGlyph(middle).Code < c) {
						first = middle + 1;
						if (first >= Font->GetNumGlyphs())
							break;
					} else if (Font->GetGlyph(middle).Code > c) {
						last = middle - 1;
						if (last == 0xffff)
							break;
					} else {
						glyphs[i] = middle;
						break;
					}
				}
			}
		}
	}

	int lineLengths[32];
	int lastSpace = -1;
	int numLines = 0;
	float width = 0.499f;
	lineLengths[0] = 0;
	for (int index = 0; index < length; index++) {
		lineLengths[numLines]++;
		if (glyphs[index] < 0) {
			if (message[index] == '\n') {
				numLines++;
				lineLengths[numLines] = 0;
				lastSpace = -1;
				width = 0.499f;
			} else if (message[index] == ' ') {
				width += Font->GetSpaceWidth();
				if (index != nameLength)
					lastSpace = index;
			} else {
				width += Font->GetSpaceWidth();
			}
		} else {
			const txtGlyph &glyph = Font->GetGlyph(glyphs[index]);
			float glyphWidth = glyph.Width * zoom;
			if (width * zoom + glyphWidth >= maxWidth) {
				if (lastSpace >= 0) {
					lineLengths[numLines] -= index - lastSpace;
					index = lastSpace;
				} else {
					lineLengths[numLines]--;
					index--;
					Warningf("mcFeChatListMenu::AddItem - not enough room for word wrapping");
				}
				numLines++;
				lineLengths[numLines] = 0;
				lastSpace = -1;
				width = 0.499f;
			} else {
				width += glyph.Spacing + Font->GetSpacing() + glyph.Width;
			}
		}
	}
	numLines++;

	if (numLines + LineCount > MaxLines) {
		int removed = numLines + LineCount - MaxLines;
		for (i = 0; i < MaxLines - removed; i++) {
			LinePlayers[i] = LinePlayers[i + removed];
			wcscpy(Lines[i], Lines[i + removed]);
			Displayf("length mLines[%d] = %d", i, wcslen(Lines[i]));
		}
		LineCount -= removed;
	}
	for (i = 0; i < numLines; i++) {
		wcsncpy(Lines[LineCount], line, lineLengths[i]);
		Lines[LineCount][lineLengths[i]] = 0;
		LinePlayers[LineCount] = player & 7;
		LineCount++;
		line += lineLengths[i];
	}
	Displayf("# of lines: %d", LineCount);
}

// 0x00422B60
void mcFeChatListMenu::GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse)
{
	color = LineColors[LinePlayers[row]];
}

// 0x00422BA0
void mcFeChatListMenu::FileIO(datParser &parser)
{
	mcFeListMenu::FileIO(parser);
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		char name[100];
		formatf(name, sizeof(name), "LineColor%d", i);
		parser.AddValue(name, &LineColors[i]);
	}
}

// 0x00422C00
mcFeNetworkWaitForPlayersScreen::mcFeNetworkWaitForPlayersScreen(const char *name, int priority)
	: mcUiGroup(name, priority, 0),
	DescriptionTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	WaitingForDataTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	RaceStartingTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	TextShadowColor(0.0f, 0.0f, 0.0f, 0.3f),
	DescriptionTextShadowColor(0.0f, 0.0f, 0.0f, 0.3f),
	StateTime(0.0f),
	TextScale(1.0f),
	RaceStartTextScale(1.0f),
	ShadowOffsetX(3),
	ShadowOffsetY(3),
	DescriptionTextFade(&DescriptionTextAnim),
	WaitingForDataTextFade(&WaitingForDataTextAnim),
	ClientRaceStartingFade(&RaceStartingAnimConfig),
	RaceStartingFade(&RaceStartingAnimConfig),
	RaceStarting3Fade(&RaceStartingAnimConfig),
	RaceStarting2Fade(&RaceStartingAnimConfig),
	RaceStarting1Fade(&RaceStartingAnimConfig),
	RaceStartingGoFade(&RaceStartingAnimConfig),
	RaceStartingNumPlayersFade(&RaceStartingAnimConfig),
	HasRaceConfig(false),
	HidePlayers(false),
	CreateFailureShown(false),
	CountdownStart(0),
	SelectSound(0),
	QuitReason(QUIT_HOST_LEFT)
{
#line 63
	SelectSound = NEW sndControl("ui:save_game_select");
	SelectSound->SetGroup(AUDIOMGR->PauseGroup);
}

// 0x00422ED0
void mcFeNetworkWaitForPlayersScreen::ResetCountdown()
{
	Items->Chat->Reset();
}

// 0x00422EF0
void mcFeNetworkWaitForPlayersScreen::AddChatMessage(const char *text, int player, const wchar_t *name)
{
	Items->Chat->AddItem(player, name, text);
}

// 0x00422F10
void mcFeNetworkWaitForPlayersScreen::AddAllowedCar(int car)
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (progress.IsCarUnlocked(car))
		Items->Players->AddCar(car);
}

// 0x00422F50
void mcFeNetworkWaitForPlayersScreen::Hide()
{
	DescriptionTextFade.Hide(false);
	WaitingForDataTextFade.Hide(false);
	ClientRaceStartingFade.Hide(false);
	RaceStartingFade.Hide(false);
	RaceStarting3Fade.Hide(false);
	RaceStarting2Fade.Hide(false);
	RaceStarting1Fade.Hide(false);
	RaceStartingGoFade.Hide(false);
	RaceStartingNumPlayersFade.Hide(false);
	Items->Players->Hide();
	Items->Chat->Hide();
}

// 0x00422FF0
bool mcFeNetworkWaitForPlayersScreen::IsMoving()
{
	bool moving = DescriptionTextFade.IsMoving();
	moving |= WaitingForDataTextFade.IsMoving();
	moving |= Items->Players->IsMoving();
	return moving;
}

// 0x00423030
void mcFeNetworkWaitForPlayersScreen::ShowQuitMessage(int reason)
{
	State = StateHostLost;
	bool show = true;
	switch (reason) {
		case QUIT_EJECTED:
			Items->ErrorBox->SetText("WP_BootMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_HOST_LEFT:
			if (mcFEHub::NetworkType == mcFEHub::NETWORK_LAN) {
				// Another host may still come.
				show = false;
				State = StateSearching;
				HostLost = false;
			}
			Items->ErrorBox->SetText("WP_HostLostMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_NOT_RESPONDING:
			Items->ErrorBox->SetText("WP_BadConnectionMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_GAME_CLOSED:
			Items->ErrorBox->SetText("WP_SessionSealedMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_GAME_FULL:
			Items->ErrorBox->SetText("WP_SessionFullMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_NOT_HOSTING:
			Items->ErrorBox->SetText("WP_NotHostingMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_JOIN_FAILED:
			Items->ErrorBox->SetText("WP_JoinFailedMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
		case QUIT_LEFT:
			show = false;
			break;
		default:
			Items->ErrorBox->SetText("WP_HostLostMessage", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			break;
	}
	if (show) {
		Items->ErrorBox->Select(1);
		Items->ErrorBox->Show();
		Input->SetActive(false);
	}
}

// Shows a text with a fade, in the colors of the screen and of the front end.
// 0x00423210
void mcFeNetworkWaitForPlayersScreen::UpdateText(mcFeFade &fade, const uiRef<uiWidget> &text, Vector4 color, const Vector4 &multiplier, float scale)
{
	fade.Update();
	Vector4 textColor = color;
	textColor.Scale(fade.Value);
	textColor.Multiply(multiplier);
	Vector4 shadowColor = TextShadowColor;
	shadowColor.Scale(fade.Value);
	shadowColor.Multiply(multiplier);
	static_cast<uiText &>(*text).SetBlendColor(textColor, 0);
	static_cast<uiText &>(*text).SetShadowColor(shadowColor, 0);
	static_cast<uiText &>(*text).SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
	static_cast<uiText &>(*text).SetScale(scale, scale);
}

// 0x00423340
void mcFeNetworkWaitForPlayersScreen::StartRace()
{
	State = StateStartingRace;
	NETMGR->SetClosed(true);
	if (NextRace.IsDropRace() && (NextRace.Teams == 2 || NextRace.Teams == 3)) {
		RemoveExtraTeamMembers(true);
		AutoAssignColorsForNeutralTeamMembers();
	}
	if (NextRace.Unknown039)
		NETMGR->SendEditorRace(&EditorRace);
	NETMGR->SendRaceConfig(4, -2);
	NETMGR->StartPhase(mcNetManager::PHASE_LOADING_GAME, 5000, 5000);
}

// 0x004233F0
void mcFePlayerListMenu::UpdateInput()
{
	if (IsActive() && Input && Input->IsActive()) {
		mcUiListMenu::UpdateInput();
		if (CanChangeCar) {
			int row = GetCursorRow();
			if (row == LocalRow) {
				bool clicked = ioMouse::GetPressedButtons() & 1;
				if (Input->IsKeyPressed(uiInput::Left) || (clicked && IsMouseOnArrow(true))) {
					int car = NextRace.Players[row].Car;
					int i;
					for (i = 0; i < CarCount; i++) {
						if (car == Cars[i])
							break;
					}
					if (car == Cars[i])
						car = Cars[(i + CarCount - 1) % CarCount];
					else
						car = Cars[0];
					NextRace.Players[row].SetCar(car);
					CarChangeTime = datTimeManager::GetElapsedTime();
				}
				if (Input->IsKeyPressed(uiInput::Right) || (clicked && IsMouseOnArrow(false))) {
					int car = NextRace.Players[row].Car;
					int i;
					for (i = 0; i < CarCount; i++) {
						if (car == Cars[i])
							break;
					}
					if (car == Cars[i])
						car = Cars[(i + 1) % CarCount];
					else
						car = Cars[0];
					NextRace.Players[row].SetCar(car);
					CarChangeTime = datTimeManager::GetElapsedTime();
				}
			}
		}
	}
}

// 0x004235A0
mcFeNetworkWaitForPlayersScreen::~mcFeNetworkWaitForPlayersScreen()
{
	Items = 0;
	delete SelectSound;
}

// 0x004235F0, the same code as in other screens
void mcFeNetworkWaitForPlayersScreen::DeleteWidgets()
{
	Items = 0;
	mcUiGroup::DeleteWidgets();
}

// 0x00423610
void mcFeNetworkWaitForPlayersScreen::UpdateAllowedCars()
{
	Items->Players->ClearCars();
	int i;
	switch (NextRace.AllowedCars) {
		case mcFeInternet::CARS_ALL:
			for (i = 0; i < 32; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_LA:
			for (i = 0; i <= 9; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_PARIS:
			for (i = 10; i <= 18; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_TOKYO:
			for (i = 19; i <= 28; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_LA_PARIS:
			for (i = 0; i <= 9; i++)
				AddAllowedCar(i);
			for (i = 10; i <= 18; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_PARIS_TOKYO:
			for (i = 10; i <= 18; i++)
				AddAllowedCar(i);
			for (i = 19; i <= 28; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_LA_PARIS_TOKYO:
			for (i = 0; i <= 9; i++)
				AddAllowedCar(i);
			for (i = 10; i <= 18; i++)
				AddAllowedCar(i);
			for (i = 19; i <= 28; i++)
				AddAllowedCar(i);
			break;
		case mcFeInternet::CARS_BIKES:
			AddAllowedCar(6);
			AddAllowedCar(15);
			AddAllowedCar(24);
			break;
		case mcFeInternet::CARS_COPS:
			AddAllowedCar(29);
			AddAllowedCar(30);
			AddAllowedCar(31);
			break;
		case -1:
			Quitf("mcFeNetworkWaitForPlayersScreen::UpdateAllowedCars(): Unhandled car restriction type: %d", NextRace.AllowedCars);
			break;
	}
}

// 0x004237A0
void mcFeNetworkWaitForPlayersScreen::StartCountdown()
{
	LastCountdownTime = 0;
	CountdownStart = coreGetTime();
	if (NETMGR->GetMyIndex() == 0) {
		ClientRaceStartingFade.Hide(false);
		RaceStartingFade.Show(false);
		RaceStarting3Fade.Show(false);
	} else {
		ClientRaceStartingFade.Show(false);
		RaceStartingFade.Hide(false);
		RaceStarting3Fade.Hide(false);
	}
	RaceStarting2Fade.Hide(false);
	RaceStarting1Fade.Hide(false);
	RaceStartingGoFade.Hide(false);
	RaceStartingNumPlayersFade.Show(false);
	if (State == StateChatKeyboard) {
		Items->ChatInput->SetActive(false);
		Items->ChatKeyboard->Hide(false);
		Items->ChatHeading->Hide(false);
		State = StateClosingChatKeyboard;
	}
	Items->Players->SetCanChangeCar(false);
	uiRef<mcFeColors> colors = HUB->GetColors();
	colors->SetMessageMode(true, true);
}

// 0x004238C0
void mcFeNetworkWaitForPlayersScreen::StopCountdown()
{
	LastCountdownTime = 0;
	CountdownStart = 0;
	ClientRaceStartingFade.Hide(false);
	RaceStartingFade.Hide(false);
	RaceStarting3Fade.Hide(false);
	RaceStarting2Fade.Hide(false);
	RaceStarting1Fade.Hide(false);
	RaceStartingGoFade.Hide(false);
	RaceStartingNumPlayersFade.Hide(false);
	Items->Players->SetCanChangeCar(true);
	uiRef<mcFeColors> colors = HUB->GetColors();
	colors->SetMessageMode(false, true);
}

// 0x00423970
void mcFeNetworkWaitForPlayersScreen::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	if (ConfirmingBoot) {
		if (event == mcFeMsgBoxClosed) {
			switch (static_cast<uiItemEventData &>(*data).Value) {
				case 1:
					{
						int player = Items->Players->GetCursorRow();
						if (NETMGR->IsValid(player) && BootIP == NETMGR->GetPeerAddress(player).GetIP())
							NETMGR->Eject(player, QUIT_EJECTED);
					}
					break;
			}
			ConfirmingBoot = false;
			BootIP = 0;
			Input->SetActive(true);
			Input->Reset();
		}
		return;
	}
	switch (State) {
		case StateConfirmingExitHostLost:
		case StateConfirmingExit:
			if (event == mcFeMsgBoxClosed) {
				switch (static_cast<uiItemEventData &>(*data).Value) {
					case 1:
						if (CountdownStart > 0)
							StopCountdown();
						Leave();
						break;
					case 2:
						State = State == StateConfirmingExitHostLost ? StateShowHostLost : StateWaiting;
						break;
				}
				Input->SetActive(true);
				Input->Reset();
			}
			break;
		case StateCreateFailed:
			if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				State = StateExitingAfterCreateFailed;
				Leave();
			}
			break;
		case State5:
			if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				State = State6;
				Leave();
			}
			break;
		case StateHostLost:
			if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				State = StateExitingAfterHostLost;
				Leave();
			}
			break;
		case StateChatKeyboard:
			{
				bool accepted = event == uiInputAccept || event == mcUiKeyboardAccepted;
				if (accepted) {
					const char *text = Items->ChatKeyboard->GetText();
					if (text[0])
						NETMGR->SendChat(strlen(text), -1, text);
					Items->ChatKeyboard->SetText("");
					Items->ChatKeyboard->ResetCursor();
				} else if (event == mcUiKeyboardCancelled || event == uiInputCancel || (event == uiInputSelect && !Items->ChatKeyboard->IsFading())) {
					Items->ChatInput->SetActive(false);
					Items->ChatKeyboard->Hide(false);
					Items->ChatHeading->Hide(false);
					State = StateClosingChatKeyboard;
				}
			}
			break;
		case StateSearching:
		case StateJoining:
			if (AcceptsInput()) {
				if (event == uiInputCancel)
					Leave();
			}
			break;
		case StateWaiting:
			if (event == uiInputSelect) {
				if (AcceptsInput() && CountdownStart == 0) {
					State = StateChatKeyboard;
					Items->ChatInput->SetActive(true);
					Items->ChatKeyboard->Show(false);
					Items->ChatKeyboard->SetText("");
					Items->ChatKeyboard->ResetCursor();
					Items->ChatInput->Reset();
					Items->ChatHeading->Show(false);
					Input->SetActive(false);
				}
			} else if (event == uiInputCancel) {
				if (NETMGR->GetMyIndex() == 0 && CountdownStart > 0) {
					NETMGR->SetClosed(false);
					NETMGR->SendStopCountdown();
					StopCountdown();
				} else if (mcFEHub::NetworkType == mcFEHub::NETWORK_INTERNET) {
					State = StateConfirmingExit;
					Items->ConfirmBox->SetText(NETMGR->GetMyIndex() == 0 ? "MB_ConfirmExitScreen_Host" : "MB_ConfirmExitScreen", "IO_Yes", 1, "IO_No", 2, 0, 0, 0, 0);
					Items->ConfirmBox->Select(2);
					Items->ConfirmBox->Show();
					Input->SetActive(false);
					SelectSound->Stop();
					SelectSound->Play();
				} else {
					if (CountdownStart > 0)
						StopCountdown();
					Leave();
				}
			} else if (event == uiInputAccept) {
				if (NETMGR->GetMyIndex() == 0) {
					if (!NETMGR->IsNatDone()) {
						Errorf("Can't start the countdown because not everybody is done with NAT negotiation");
						return;
					}
					if (NETMGR->GetUnknown68() && mcFeInternet::CreateMatchResult) {
						Errorf("Can't start a match.  mcFeInternet::GetCreateMatchResult()==%d", mcFeInternet::CreateMatchResult);
						return;
					}
					if (!NETMGR->GetNetworkAvailable()) {
						Errorf("Can't start a match.  Cable disconnected?");
						return;
					}
					if (CountdownStart == 0) {
						NETMGR->SetClosed(true);
						NETMGR->SendStartCountdown();
						StartCountdown();
					}
				}
			} else if (event == uiInputExtra3) {
				int me = NETMGR->GetMyIndex();
				if (me >= 0 && State == StateWaiting && CountdownStart == 0) {
					int player = Items->Players->GetCursorRow();
					if (Items->Players->IsPlayerValid(player) && player != me && me == 0) {
						Items->ConfirmBox->SetText("MB_ConfirmBoot", "IO_OK", 1, "IO_Cancel", 2, 0, 0, 0, 0);
						Items->ConfirmBox->Select(2);
						Items->ConfirmBox->Show();
						BootIP = NETMGR->GetPeerAddress(player).GetIP();
						ConfirmingBoot = true;
						Input->SetActive(false);
						SelectSound->Stop();
						SelectSound->Play();
					}
				}
			} else if (event == uiInputExtra1) {
				if (CountdownStart == 0 && Items->Players->GetCursorRow() == Items->Players->GetLocalRow()) {
					NETMGR->SendTeamRequest();
					SelectSound->Stop();
					SelectSound->Play();
				}
			}
			break;
	}
}

// Writes what will be raced, and who may take part, to the lines at the top.
// 0x00423FC0
void mcFeNetworkWaitForPlayersScreen::UpdateRaceInfo()
{
	USES_UNICODE;
	mcFeNetworkWaitForPlayersWidgets *items = Items;
	const char *typeText = 0;
	int type = NextRace.RaceType;
	int hookman = -1;
	bool career = false;
	int line = 0;
	items->Players->SetCanChangeCar(HasRaceConfig);
	UpdateAllowedCars();
	if (HasRaceConfig && NETMGR->IsActive()) {
		char identifier[80];
		formatf(identifier, sizeof(identifier), "CM_%s", CityNames[NextRace.City]);
		items->Descriptions[line++]->SetTranslatedText(identifier);
		formatf(identifier, sizeof(identifier), "CM_%d_%s", NextRace.NumPlayers, NextRace.NumPlayers == 1 ? "Player" : "Players");
		items->Descriptions[line++]->SetTranslatedText(identifier);
		if (NextRace.Unknown039) {
			typeText = "JOIN_Race_Editor_Race";
		} else if (IsCheckpointRace(type) || type == mcRaceConfig::TYPE_LOSE_COPS) {
			int race;
			mcConfig::LookupRace(NextRace.City, NextRace.RaceName, race);
			if (mcConfig::FindHookman(NextRace.City, race, hookman)) {
				career = true;
				typeText = "JOIN_Career_Race";
			} else {
				typeText = "JOIN_Circuit_Race";
			}
		} else {
			switch (type) {
				case mcRaceConfig::TYPE_ROAM:
					typeText = "JOIN_Cruise";
					break;
				case mcRaceConfig::TYPE_CTF:
					typeText = "CM_Battle_Mode_Capture_The_Flag";
					break;
				case mcRaceConfig::TYPE_DETONATE:
					typeText = "CM_Battle_Mode_Detonation";
					break;
				default:
					Quitf("mcFeNetworkWaitForPlayersScreen::UpdateRaceInfo: unsupported race type: %d = %s", type, RaceTypeNames[type]);
					break;
			}
		}
		items->Descriptions[line++]->SetText(STRINGTABLE.Get(typeText)->GetText());
		if (NextRace.Unknown039) {
			wchar_t text[80];
			swprintf(text, L"%s%s", STRINGTABLE.Get("CM_Race_Prefix")->GetText(), UNICODE_COPY(NextRace.RaceName));
			items->Descriptions[line++]->SetText(text);
		} else if (type != mcRaceConfig::TYPE_ROAM) {
			formatf(identifier, sizeof(identifier), "CM_%s", NextRace.RaceName);
			if (career) {
				char hookmanIdentifier[80];
				formatf(hookmanIdentifier, sizeof(hookmanIdentifier), "HM_%s", CityData[NextRace.City].HookmanNames[hookman]);
				items->Descriptions[line++]->SetTranslatedText(hookmanIdentifier);
				items->Descriptions[line++]->SetTranslatedText(identifier);
			} else {
				items->Descriptions[line++]->SetTranslatedText(identifier);
			}
		}
		if (NextRace.IsDropRace()) {
			if (NextRace.Teams == 2)
				items->Descriptions[line++]->SetTranslatedText("CM_TeamsBalanced");
			else if (NextRace.Teams == 3)
				items->Descriptions[line++]->SetTranslatedText("CM_TeamsUnbalanced");
			else
				items->Descriptions[line++]->SetTranslatedText("CM_TeamsNone");
		}
		if (FindVariable(mcFeNames::NetworkTypeVar)->GetInteger() == mcFEHub::NETWORK_INTERNET) {
			switch (NextRace.AllowedCars) {
				case mcFeInternet::CARS_ALL:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_All");
					break;
				case mcFeInternet::CARS_LA:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_LA");
					break;
				case mcFeInternet::CARS_PARIS:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_Paris");
					break;
				case mcFeInternet::CARS_TOKYO:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_Tokyo");
					break;
				case mcFeInternet::CARS_LA_PARIS:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_LA_Paris");
					break;
				case mcFeInternet::CARS_PARIS_TOKYO:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_Paris_Tokyo");
					break;
				case mcFeInternet::CARS_LA_PARIS_TOKYO:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_LA_Paris_Tokyo");
					break;
				case mcFeInternet::CARS_BIKES:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_Motorcycles");
					break;
				case mcFeInternet::CARS_COPS:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_Police");
					break;
				default:
					formatf(identifier, sizeof(identifier), "CM_Net_Cars_All");
					break;
			}
			items->Descriptions[line++]->SetTranslatedText(identifier);
		}
	}
	for (; line < mcFeNetworkWaitForPlayersWidgets::NumDescriptions; line++)
		items->Descriptions[line]->SetText("");
}


// 0x004243E0
void mcFeNetworkWaitForPlayersScreen::UpdatePerimeter()
{
	mcFeNetworkWaitForPlayersWidgets *items = Items;
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	const char *cancelText = "";
	const char *bootText = "";
	const char *teamText = "";
	const char *acceptText = "";
	const char *chatText = "";
	const char *statusText = "";
	if (HUB->GetCurrentScreen() != mcFEHub::ScreenWaitForPlayers || HUB->Changing || !(AcceptsInput() || State == StateClosingChatKeyboard))
		return;
	switch (State) {
		case StateWaiting:
			if (CountdownStart == 0) {
				int teams = NextRace.Teams;
				if (NETMGR->GetMyIndex() == 0) {
					if (!NETMGR->GetNetworkAvailable())
						statusText = "net_cable_disconnected";
					else if (NETMGR->IsNatDone())
						statusText = "BT_NAT_Ready";
					else
						statusText = "BT_NAT_Waiting";
				}
				if (NETMGR->GetMyIndex() == 0) {
					if (items->Players->GetCursorRow() > 0) {
						bootText = "BT_boot_player";
						acceptText = "BT_ok_to_start_the_game";
					} else {
						acceptText = "BT_ok_to_start_the_game";
					}
				}
				if (!HostLost)
					chatText = "BT_to_show_chat_keyboard";
				if ((NextRace.RaceType == mcRaceConfig::TYPE_CTF || NextRace.RaceType == mcRaceConfig::TYPE_DETONATE) && (teams == 3 || teams == 2)) {
					if (items->Players->GetCursorRow() == NETMGR->GetMyIndex())
						teamText = "BT_change_team_membership";
				}
			}
			// fall through
		case StateSearching:
		case StateJoining:
			cancelText = "BT_back_to_previous_screen";
			break;
		case StateChatKeyboard:
			cancelText = "BT_back_to_cancel_input";
			acceptText = "BT_ok_to_press_key";
			teamText = "BT_for_hot_keys";
			chatText = items->ChatKeyboard->IsInSavedTexts() ? "BT_to_toggle_hotkey_pages" : "BT_to_shift";
			break;
	}
	if (!NETMGR->GetNetworkAvailable())
		teamText = "net_cable_disconnected";
	perimeter->SetButton(mcUiPerimeter::ButtonAccept, acceptText, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancelText, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button2, teamText, true, this, uiInputExtra1, &uiWidget::ReceiveEvent);
	if (State == StateChatKeyboard)
		perimeter->SetButton(mcUiPerimeter::Button5, chatText, true, this, uiInputSelect, &uiWidget::ReceiveEvent);
	else
		perimeter->SetButton(mcUiPerimeter::Button5, chatText, true, this, uiInputSelect, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button6, bootText, true, this, uiInputExtra3, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button3, statusText, true, 0, 0, &uiWidget::ReceiveEvent);
}

// 0x004246D0
void mcFePlayerListMenu::Update()
{
	uiRef<mcFeColors> colors = HUB->GetColors();
	SetColor(ColorRegular, colors->GetColor(mcFeColors::ListMenuRegular, false));
	SetColor(ColorCursor, colors->GetColor(mcFeColors::ListMenuCursor, false));
	SetColor(ColorMultiplier, colors->GetColor(mcFeColors::ListMenuMessageModeMultiplier, false));
	Multiplier = colors->GetColor(mcFeColors::ListMenuMessageModeMultiplier, false);
	if (CarChangeTime > 0.0f && datTimeManager::GetElapsedTime() - CarChangeTime >= 0.25f)
		SendCar(false);
	mcUiListMenu::Update();
}

// 0x004247E0
void mcFeNetworkWaitForPlayersScreen::ReceivedNewRaceConfig()
{
	Displayf("mcFeNetworkWaitForPlayersScreen::ReceivedNewRaceConfig");
	bool hadRaceConfig = HasRaceConfig;
	HasRaceConfig = true;
	UpdateRaceInfo();
	if (!hadRaceConfig) {
		Displayf("mcFeNetworkWaitForPlayersScreen::ReceivedNewRaceConfig: first valid race config");
		DescriptionTextFade.Show();
		WaitingForDataTextFade.Hide(false);
		State = StateJoining;
		HidePlayers = false;
		Items->Players->Show();
		Items->Players->SetCanChangeCar(true);
	}
}

// 0x00424860
void mcFeNetworkWaitForPlayersScreen::NetworkingPostQuit(int peer, int reason, bool wasHost)
{
	Displayf("mcFeNetworkWaitForPlayersScreen::NetworkingPostQuit - playerIndex=%d  reason=%s  stoppedHosting=%s", peer, 0, wasHost ? "true" : "false");
	if (wasHost)
		return;
	if (peer) {
		ReceivedNewRaceConfig();
		return;
	}
	UpdateRaceInfo();
	if (CountdownStart > 0) {
		StopCountdown();
	} else {
		DescriptionTextFade.Hide(false);
		ClientRaceStartingFade.Hide(false);
		RaceStartingFade.Hide(false);
		RaceStarting3Fade.Hide(false);
		RaceStarting2Fade.Hide(false);
		RaceStarting1Fade.Hide(false);
		RaceStartingGoFade.Hide(false);
		RaceStartingNumPlayersFade.Hide(false);
	}
	HidePlayers = true;
	HasRaceConfig = false;
	HostLost = true;
	switch (State) {
		case StateChatKeyboard:
			Items->ChatInput->SetActive(false);
			Items->ChatKeyboard->Hide(false);
			Items->ChatHeading->Hide(false);
			Input->SetActive(true);
			Input->Reset();
			// fall through
		case StateJoining:
		case StateWaiting:
			ShowQuitMessage(reason);
			break;
		case StateHostLost:
			Warningf("mcFeNetworkWaitForPlayersScreen::NetworkingPostQuit() - unhandled state 'Host Lost'");
			break;
		case StateExitingAfterHostLost:
			Warningf("mcFeNetworkWaitForPlayersScreen::NetworkingPostQuit() - unhandled state 'Exiting After Host Lost'");
			break;
		case StateQuitting:
			Warningf("mcFeNetworkWaitForPlayersScreen::NetworkingPostQuit() - unhandled state 'Quitting'");
			break;
		case StateConfirmingExit:
			State = StateConfirmingExitHostLost;
			break;
		default:
			Warningf("mcFeNetworkWaitForPlayersScreen::NetworkingPostQuit() - unhandled state %d", State);
			break;
	}
}

// 0x00424A30
void mcFeNetworkWaitForPlayersScreen::Update()
{
	mcFeNetworkWaitForPlayersWidgets *items = Items;
	if (!IsActive())
		return;
	if (State == StateShowHostLost)
		ShowQuitMessage(QUIT_HOST_LEFT);
	if (State == StateMismatchedUnlocks) {
		NETMGR->Quit(QUIT_LEFT);
		Items->ErrorBox->SetText("FE_Mismatched_Unlock_State", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
		Items->ErrorBox->Select(1);
		Items->ErrorBox->Show();
		Input->SetActive(false);
		State = StateHostLost;
	}
	if (HidePlayers && !Items->Players->IsMoving()) {
		Items->Players->Hide();
		if (mcFEHub::NetworkType == mcFEHub::NETWORK_LAN && State == StateSearching)
			WaitingForDataTextFade.Show();
		HidePlayers = false;
	}
	if (State == StateSearching && !IsMoving() && mcFEHub::NetworkType == mcFEHub::NETWORK_LAN && datTimeManager::GetElapsedTime() - StateTime > 2.0f) {
		Displayf("Re-query hosts");
		NETMGR->SearchHosts();
		StateTime = datTimeManager::GetElapsedTime();
	}
	if (mcFeInternet::CreateMatchResult == mcFeInternet::MATCH_FAILED && !Items->Players->IsMoving() && !CreateFailureShown) {
		CreateFailureShown = true;
		Items->ErrorBox->SetText("WP_CreateGameFailed", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
		Items->ErrorBox->Select(1);
		Items->ErrorBox->Show();
		Input->SetActive(false);
		State = StateCreateFailed;
	}
	if (State == StateClosingChatKeyboard && !items->ChatKeyboard->IsFading() && !items->ChatHeading->IsMoving()) {
		Input->Reset();
		Input->SetActive(true);
		State = StateWaiting;
	}
	if (State == State6) {
		Leave();
		return;
	}
	Unknown5C3560();
	Vector4 multiplier = HUB->GetColors()->GetColor(mcFeColors::GenericMessageModeMultiplier, false);
	int me = -1;
	DescriptionTextFade.Update();
	uiRef<mcFeColors> colors = HUB->GetColors();
	Vector4 color;
	color = colors->GetColor(mcFeColors::CentralMenuRestOfText, true);
	color.Scale(DescriptionTextFade.Value);
	Vector4 shadowColor = DescriptionTextShadowColor;
	shadowColor.Scale(DescriptionTextFade.Value);
	color.Multiply(multiplier);
	shadowColor.Multiply(multiplier);
	int i;
	for (i = 0; i < mcFeNetworkWaitForPlayersWidgets::NumDescriptions; i++) {
		items->Descriptions[i]->SetBlendColor(color, 0);
		items->Descriptions[i]->SetShadowColor(shadowColor, 0);
		items->Descriptions[i]->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->Descriptions[i]->SetScale(TextScale, TextScale);
	}
	UpdateText(WaitingForDataTextFade, items->WaitingForDataText, WaitingForDataTextColor, multiplier, TextScale);
	Vector4 raceStartingMultiplier;
	if (State == StateConfirmingExit)
		raceStartingMultiplier = multiplier;
	else
		raceStartingMultiplier.Set(1.0f);
	UpdateText(ClientRaceStartingFade, items->ClientRaceStartingText, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	UpdateText(RaceStartingFade, items->RaceStartingText, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	UpdateText(RaceStarting3Fade, items->RaceStarting3Text, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	UpdateText(RaceStarting2Fade, items->RaceStarting2Text, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	UpdateText(RaceStarting1Fade, items->RaceStarting1Text, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	UpdateText(RaceStartingGoFade, items->RaceStartingGoText, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	UpdateText(RaceStartingNumPlayersFade, items->RaceStartingNumPlayersText, RaceStartingTextColor, raceStartingMultiplier, RaceStartTextScale);
	if (CountdownStart > 0) {
		if (NETMGR->GetMyIndex() == 0) {
			unsigned int time = coreGetTime() - CountdownStart;
			if (LastCountdownTime < 1000 && time >= 1000) {
				RaceStarting3Fade.Hide(false);
				RaceStarting2Fade.Show(false);
			} else if (LastCountdownTime < 2000 && time >= 2000) {
				RaceStarting2Fade.Hide(false);
				RaceStarting1Fade.Show(false);
			} else if (LastCountdownTime < 3000 && time >= 3000) {
				RaceStarting1Fade.Hide(false);
				RaceStartingGoFade.Show(false);
			} else if (time >= 3000 && !RaceStartingGoFade.IsMoving()) {
				CountdownStart = 0;
				if (NETMGR->GetMyIndex() == 0)
					StartRace();
			}
			LastCountdownTime = time;
		}
		const wchar_t *label = STRINGTABLE.Get("JOIN_Starting_Game_Num_Players")->GetText();
		wchar_t text[80];
		swprintf(text, L"%s %d", label, NETMGR->GetPeerCount());
		Items->RaceStartingNumPlayersText->SetText(text);
	}
	items->Players->Clear(true);
	if (NETMGR->IsActive()) {
		me = NETMGR->GetMyIndex();
		for (i = 0; i < mcRaceConfig::MaxPlayers; i++) {
			if (i < NextRace.NumPlayers) {
				int connection = mcFeInternet::PING_UNKNOWN;
				if (NETMGR->IsValid(i)) {
					wchar_t name[30];
					if (NETMGR->GetPeerName(i)[0]) {
						wcscpy(name, NETMGR->GetPeerName(i));
					} else if (i == 0) {
						wcscpy(name, STRINGTABLE.Get("JOIN_Host")->GetText());
					} else {
						char identifier[20];
						formatf(identifier, sizeof(identifier), "CM_%d_Players", i + 1);
						wcscpy(name, STRINGTABLE.Get(identifier)->GetText());
					}
					switch (NETMGR->GetConnection(i)) {
						case mcNetManager::CONNECTION_NONE:
						case mcNetManager::CONNECTION_ERROR:
							connection = mcFeInternet::PING_ERROR;
							break;
						case mcNetManager::CONNECTION_PENDING:
							connection = mcFeInternet::PING_PENDING;
							break;
						case mcNetManager::CONNECTION_OK:
							// The numbers are not those of GetConnection. A function that rates the ping was meant, a guess.
							switch (NETMGR->GetConnection(i)) {
								case 0:
									connection = mcFeInternet::PING_UNKNOWN;
									break;
								case 1:
									connection = mcFeInternet::PING_50;
									break;
								case 2:
									connection = mcFeInternet::PING_100;
									break;
								case 3:
									connection = mcFeInternet::PING_150;
									break;
								case 4:
									connection = mcFeInternet::PING_200;
									break;
								case 5:
									connection = mcFeInternet::PING_MORE;
									break;
							}
							break;
					}
					items->Players->AddPlayer(i, name, NextRace.Players[i].Car, i == me, true, connection, 0);
				} else {
					items->Players->AddPlayer(i, STRINGTABLE.Get("JOIN_WaitingForPlayerToJoin")->GetText(), 32, i == me, false, 0, 0);
				}
			}
		}
	} else if (NETMGR->GetPhase() == 1 && State == StateJoining && datTimeManager::GetElapsedTime() - StateTime > 6.0f) {
		NetworkingPostQuit(0, QUIT_JOIN_FAILED, false);
	}
	if (State == StateJoining && me >= 0 && me < NextRace.NumPlayers) {
		items->Players->SetCursorRow(me, -1);
		if (!IsMoving())
			State = StateWaiting;
	}
	UpdatePerimeter();
	mcUiGroup::Update();
	if (items->Players->GetCarChangeTime() == datTimeManager::GetElapsedTime()) {
		SelectSound->Stop();
		SelectSound->Play();
	}
}

// 0x00425440
mcFeNetworkWaitForPlayersWidgets::mcFeNetworkWaitForPlayersWidgets()
{
}

// 0x004255F0
void mcFeNetworkWaitForPlayersScreen::CreateWidgets()
{
	char name[80];
#line 78
	mcFeNetworkWaitForPlayersWidgets *items = Items = NEW mcFeNetworkWaitForPlayersWidgets;
	mcUiGroup::CreateWidgets();
#line 86
	items->Players = NEW mcFePlayerListMenu("PlayerList", 10);
	items->Players->SetInput(Input);
	Input->AddReceiver(this, uiInputExtra3, &uiWidget::ReceiveEvent);
	Input->SetDevices(-1);
	Input->AddReceiver(this, uiInputExtra1, &uiWidget::ReceiveEvent);
	Input->SetButton(10, 0x80);
	Input->AddReceiver(this, uiInputSelect, &uiWidget::ReceiveEvent);
#line 107
	items->Chat = NEW mcFeChatListMenu("NetLobbyChatBox", 20);
	formatf(name, sizeof(name), "%s-DescriptionsTable", Name->Get());
#line 111
	items->DescriptionsTable = NEW uiTable(name, 1, mcFeNetworkWaitForPlayersWidgets::NumDescriptions, 0, 0, 0);
	for (int i = 0; i < mcFeNetworkWaitForPlayersWidgets::NumDescriptions; i++) {
#line 115
		items->Descriptions[i] = NEW uiDynamicText(0, 0, mcFeNetworkWaitForPlayersWidgets::NumDescriptions - i, "", 60, 0);
		items->Descriptions[i]->SetFont("navigator_largest");
		items->Descriptions[i]->SetFileFromMaster(false);
		items->Descriptions[i]->SetShadow(true);
		items->DescriptionsTable->SetCell(items->Descriptions[i], 0, i, &uiWidget::ReceiveEvent);
	}
	formatf(name, sizeof(name), "%s-WaitingForDataText", Name->Get());
#line 124
	items->WaitingForDataText = NEW uiTranslatedText(name, "JOIN_NoHost", 0, 0, 0, 0);
	items->WaitingForDataText->SetShadow(true);
	formatf(name, sizeof(name), "%s-ClientRaceStartingText", Name->Get());
#line 128
	items->ClientRaceStartingText = NEW uiTranslatedText(name, "LOBBY_ClientStarting", 0, 0, 0, 0);
	items->ClientRaceStartingText->SetShadow(true);
	formatf(name, sizeof(name), "%s-RaceStartingText", Name->Get());
#line 132
	items->RaceStartingText = NEW uiTranslatedText(name, "LOBBY_Starting", 0, 0, 0, 0);
	items->RaceStartingText->SetShadow(true);
	formatf(name, sizeof(name), "%s-RaceStarting3Text", Name->Get());
#line 136
	items->RaceStarting3Text = NEW uiTranslatedText(name, "LOBBY_Starting3", 0, 0, 0, 0);
	items->RaceStarting3Text->SetShadow(true);
	formatf(name, sizeof(name), "%s-RaceStarting2Text", Name->Get());
#line 140
	items->RaceStarting2Text = NEW uiTranslatedText(name, "LOBBY_Starting2", 0, 0, 0, 0);
	items->RaceStarting2Text->SetShadow(true);
	formatf(name, sizeof(name), "%s-RaceStarting1Text", Name->Get());
#line 144
	items->RaceStarting1Text = NEW uiTranslatedText(name, "LOBBY_Starting1", 0, 0, 0, 0);
	items->RaceStarting1Text->SetShadow(true);
	formatf(name, sizeof(name), "%s-RaceStartingGoText", Name->Get());
#line 148
	items->RaceStartingGoText = NEW uiTranslatedText(name, "LOBBY_StartingGo", 0, 0, 0, 0);
	items->RaceStartingGoText->SetShadow(true);
	formatf(name, sizeof(name), "%s-RaceStartingNumPl", Name->Get());
#line 152
	items->RaceStartingNumPlayersText = NEW uiDynamicText(name, 50, 200, 0, "", 60, 0);
	items->RaceStartingNumPlayersText->SetFont("navigator_largest");
	items->RaceStartingNumPlayersText->SetShadow(true);
#line 158
	items->ChatKeyboard = NEW mcFeKeyboard("LobbyChatKeyboard", -10);
	items->ChatKeyboard->Hide(false);
	items->ChatKeyboard->Create(7, 10, 39, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS | mcUiKeyboard::KEYS_8 | mcUiKeyboard::KEYS_10 | mcUiKeyboard::KEYS_20);
#line 165
	items->ChatInput = NEW uiInput("LobbyChatKeyboardInput", 0);
	items->ChatInput->SetActive(false);
	items->ChatInput->AddReceiver(items->ChatKeyboard, uiInputAny, &uiWidget::ReceiveEvent);
	items->ChatInput->AddReceiver(this, uiInputSelect, &uiWidget::ReceiveEvent);
	items->ChatKeyboard->AddReceiver(this, mcUiKeyboardAccepted, &uiWidget::ReceiveEvent);
	items->ChatKeyboard->AddReceiver(this, mcUiKeyboardCancelled, &uiWidget::ReceiveEvent);
#line 179
	items->ChatHeading = NEW mcFeHeading("FE_Chat_Heading", "FEChat_Heading", -10);
	items->ChatHeading->SetIgnoresMessageMode(true);
	ConfirmingBoot = false;
	BootIP = 0;
#line 185
	items->ConfirmBox = NEW mcFeMsgBox("Boot_Confirmation", -100);
	items->ConfirmBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
#line 188
	items->ErrorBox = NEW mcFeMsgBox("WaitingForPlayersError", -100);
	items->ErrorBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
}

// 0x00426180
void mcFeNetworkWaitForPlayersScreen::Show()
{
	if (HUB->GetHostSelect()->GetState() == 14) {
		Warningf("Nevermind: Staring this state already in a bad state.");
		State = StateQuitting;
		HUB->Back();
		return;
	}
	if (NETMGR->GetMyIndex() == 0)
		HasRaceConfig = true;
	else if (!HasRaceConfig)
		HUB->SetupRace();
	UpdateRaceInfo();
	Displayf("Connected State: %d", NETMGR->IsActive());
	StateTime = datTimeManager::GetElapsedTime();
	CreateFailureShown = false;
	State = StateJoining;
	if (HasRaceConfig) {
		DescriptionTextFade.Show();
		WaitingForDataTextFade.Hide(true);
	} else {
		DescriptionTextFade.Hide(true);
		if (mcFEHub::NetworkType == mcFEHub::NETWORK_LAN) {
			WaitingForDataTextFade.Show();
			State = StateSearching;
		} else {
			WaitingForDataTextFade.Hide(true);
		}
	}
	ClientRaceStartingFade.Hide(true);
	RaceStartingFade.Hide(true);
	RaceStarting3Fade.Hide(true);
	RaceStarting2Fade.Hide(true);
	RaceStarting1Fade.Hide(true);
	RaceStartingGoFade.Hide(true);
	RaceStartingNumPlayersFade.Hide(true);
	CountdownStart = 0;
	HostLost = false;
	if (NETMGR->GetMyIndex() == 0)
		Items->Players->SetCanChangeCar(true);
	Items->Players->Reset();
	if (HasRaceConfig)
		Items->Players->Show();
	else
		Items->Players->SetVisible(false);
	Items->ChatHeading->Hide(true);
	Items->Chat->Clear(false);
	Items->Chat->Show();
	if (NETMGR->GetPhase() != 1 && State == StateJoining)
		NetworkingPostQuit(0, QuitReason, false);
}
