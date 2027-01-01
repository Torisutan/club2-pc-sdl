#include "mcraceed/raceeditor.h"

#include <new>
#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/file.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/parser.h"
#include "data/stream.h"
#include "data/random.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "input/keyboard.h"
#include "input/mouse.h"
#include "input/pad.h"
#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "mcai/steersource.h"
#include "mcfe/vehicle3d.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/memcard.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racebase.h"
#include "mcgame/unlocking.h"
#include "mcgame/userdata.h"
#include "mclevel/cullable.h"
#include "mcui/asyncio.h"
#include "mcui/background.h"
#include "mcui/centralmenu.h"
#include "mcui/flowcontrol.h"
#include "mcui/heading.h"
#include "mcui/keyboard.h"
#include "mcui/mouse.h"
#include "mcui/navigator.h"
#include "mcui/perimeter.h"
#include "mcui/smoke.h"
#include "mcui/vehicle3d.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "text/language.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/input.h"
#include "vector/mathutil.h"


// The widgets of the race editor.
class mcRaceEditorMenu : public datRefCount {
public:
	mcRaceEditorMenu();                                  // the destructor at 0x00415730 is the one that the compiler makes

	datRef<mcUiMouse> Mouse;                             // +0x08
	datRef<mcUiAsyncIo> AsyncIo;                         // +0x0C
	uiRef<mcUiSmoke> Smoke;                              // +0x10
	uiRef<uiInput> Input;                                // +0x14
	uiRef<mcUiPerimeter> Perimeter;                      // +0x18
	uiRef<mcUiNavigator> Navigator;                      // +0x1C
	uiRef<mcUiCentralMenu> TextMenu;                     // +0x20
	datRef<mcUiFlowControl> FlowControl;                 // +0x24
	uiRef<uiInput> CarInput;                             // +0x28
	uiRef<mcUiNavigator> CarNavigator;                   // +0x2C
	uiRef<mcUiCentralMenu> CarMenu;                      // +0x30
	datRef<mcUiFlowControl> CarFlowControl;              // +0x34
	uiRef<mcUiVehicle3d> CarVehicles;                    // +0x38
	uiRef<mcUiHeading> CarHeading;                       // +0x3C
	uiRef<uiInput> RaceInput;                            // +0x40
	uiRef<mcUiNavigator> RaceNavigator;                  // +0x44
	uiRef<mcUiCentralMenu> RaceMenu;                     // +0x48
	datRef<mcUiFlowControl> RaceFlowControl;             // +0x4C
	uiRef<uiInput> MapInput;                             // +0x50
	uiRef<uiInput> KeyboardInput;                        // +0x54
	uiRef<mcUiKeyboard> Keyboard;                        // +0x58
	uiRef<mcUiBackground> Background;                    // +0x5C
	datRef<mcUiFlowControl::SelectionGroup> Pages;       // +0x60
	datRef<mcUiFlowControl::SelectionGroup> TestCar;     // +0x64
	datRef<mcUiFlowControl::SelectionGroup> Races;       // +0x68
	datRef<mcUiFlowControl::SelectionGroup> TimeOfDay;   // +0x6C
	datRef<mcUiFlowControl::SelectionGroup> Weather;     // +0x70
	datRef<mcUiFlowControl::SelectionGroup> OpponentCars[mcRaceEditor::MaxOpponents];	// +0x74
	datRef<mcUiFlowControl::SelectionGroup> Opponent;    // +0x8C
	datRef<mcUiFlowControl::SelectionGroup> AmbientDensity;	// +0x90
	datRef<mcUiFlowControl::SelectionGroup> PedestrianDensity;	// +0x94
	datRef<mcUiFlowControl::SelectionGroup> NumLaps;     // +0x98
	datRef<mcUiFlowControl::SelectionGroup> Timer;       // +0x9C
	datRef<mcUiFlowControl::SelectionGroup> RaceType;    // +0xA0
	datRef<mcUiFlowControl::SelectionGroup> NumOpponents;	// +0xA4
	datRef<mcUiFlowControl::SelectionGroup> PlayerOnly;  // +0xA8, says that there are no opponents if a checkpoint is not at an intersection
};

mcRaceEditor *mcRaceEditor::Instance;                    // 0x006956DC
int mcRacePoint::Count;                                  // 0x00692EE4

unsigned char EditorCity;                                // 0x00692EE0
mcEditorRace EditorRace;                                 // 0x00692EE8
mcEditorRaces EditorRaces;                               // 0x00692FC8
unsigned char EditorRaceIndex;                           // 0x006956DA
bool RaceEditorOpen;                                     // 0x00692ED4

// Whether this file made them. Our names.
static bool OwnsRailNetwork;                             // 0x006956E0
static bool OwnsNeonGlow;                           // 0x006956E1

float MapScaleX;                                  // 0x00692EDC, from the city to the texture of the map. Our names.
float MapScaleZ;                                  // 0x00692ED0
int MapSize;                                      // 0x00692ED8, on the screen
int WayTime;                                      // 0x006956D4, how long DrawPoints has shown the ways. Our names.
bool ShowPointIds;                                // 0x006956D8

// Our name.
// 0x0040BDD0
void GoToFrontEnd()
{
	GAMESTATE->Post(mcGameStateBase::REQUEST_FRONTEND);
}

// 0x0040BDE0
void mcRaceNode::Link::Set(int type, int index)
{
	Type = type;
	Index = index;
}

// 0x0040BDF0
void mcRaceNode::AddLink(int type, int index)
{
	for (int i = 0; i < NumLinks; i++) {
		if (Links[i].Index == index)
			return;
	}
	Links[NumLinks].Set(type, index);
	NumLinks++;
}

// 0x0040BE30
mcRacePoint::mcRacePoint()
{
	Selected = false;
	Checkpoint = -1;
	Time = 0;
	Scale = 0.7f;
	Intersection = 0;
	Count = 0;
	Placed = false;
	DifferentHeight = false;
	Unknown2C = 12.0f;
	Radius = 15.0f;
	ArrowHeight = 5.0f;
}

// 0x0040BE70
mcRacePoint::~mcRacePoint()
{
	Selected = false;
	Checkpoint = -1;
	Time = 0;
	Intersection = 0;
	Count = 0;
	Placed = false;
	DifferentHeight = false;
	Unknown2C = 12.0f;
	Radius = 15.0f;
	ArrowHeight = 5.0f;
}

// 0x0040BEB0
int mcRacePoint::GetCount()
{
	return Count;
}

// 0x0040BEC0
void mcRacePoint::SetCount(int count)
{
	Count = count;
}

// 0x0040BED0
void mcRacePoint::AddCount(int count)
{
	Count += count;
}

// 0x0040BEF0
void mcRacePoint::SetScreenPosition(const Vector2 &position)
{
	ScreenPosition = position;
}

// 0x0040BF10
void mcRacePoint::SetPosition(const Vector2 &position)
{
	Position.Set(position.x, 0.0f, position.y);
}

// 0x0040BF30
void mcRacePoint::SetPosition(const Vector3 &position)
{
	Position.Set(position);
}

// 0x0040BF50
void SelectEditorRace(unsigned char index)
{
	EditorRace = EditorRaces.Races[index];
	EditorRaceIndex = index;
}

// 0x0040BF80
void mcRaceEditor::LoadTextures()
{
	HasTextures = true;
	BorderTexture = gfxGetTexture("ui_re_border", false, false);
	CheckpointTexture = gfxGetTexture("ui_re_checkpoint", false, false);
	SelectTexture = gfxGetTexture("ui_re_select", false, false);
	ArrowUpTexture = gfxGetTexture("ui_arrowup", false, false);
	ArrowDownTexture = gfxGetTexture("ui_arrowdown", false, false);
	DotTexture = gfxGetTexture("ui_re_dot", false, false);
	CursorTexture = gfxGetTexture("ui_pc_cursor", false, false);
	if (EditorCity == mcRaceConfig::CITY_LA)
		MapTexture = gfxGetTexture("ui_re_mapla", false, false);
	else if (EditorCity == mcRaceConfig::CITY_PARIS)
		MapTexture = gfxGetTexture("ui_re_mapparis", false, false);
	else if (EditorCity == mcRaceConfig::CITY_TOKYO)
		MapTexture = gfxGetTexture("ui_re_maptokyo", false, false);
}

// 0x0040C080
void mcRaceEditor::FreeTextures()
{
	if (BorderTexture)
		gfxReleaseTexture(BorderTexture);
	if (CheckpointTexture)
		gfxReleaseTexture(CheckpointTexture);
	if (SelectTexture)
		gfxReleaseTexture(SelectTexture);
	if (MapTexture)
		gfxReleaseTexture(MapTexture);
	if (ArrowUpTexture)
		gfxReleaseTexture(ArrowUpTexture);
	if (ArrowDownTexture)
		gfxReleaseTexture(ArrowDownTexture);
	if (DotTexture)
		gfxReleaseTexture(DotTexture);
	if (CursorTexture)
		gfxReleaseTexture(CursorTexture);
	HasTextures = false;
}

// 0x0040C130
void mcRaceEditor::Delete()
{
	delete Instance;
	Instance = 0;
}

// 0x0040C150
void mcRaceEditor::Destroy()
{
	if (OwnsNeonGlow) {
		OwnsNeonGlow = false;
		DestroyNeonGlow();
	}
	delete Instance;
	Instance = 0;
}

// 0x0040C180
mcRaceEditor *mcRaceEditor::Get()
{
	return Instance;
}

// 0x0040C190
void mcRaceEditor::OpenDialog(unsigned char dialog)
{
	Dialog = dialog;
	DialogItem = 2;
	PreviousState = State;
	State = STATE_DIALOG;
}

// 0x0040C1C0
bool mcRaceEditor::IsInRect(int x, int y, int rect)
{
	if (x < Rects[rect].Size.x + Rects[rect].Position.x && x > Rects[rect].Position.x && y < Rects[rect].Size.y + Rects[rect].Position.y &&
		y > Rects[rect].Position.y)
		return true;
	return false;
}

// Any button does. The & 1 was meant for the left one, but comes after the !.
// 0x0040C220
bool mcRaceEditor::IsRectClicked(int x, int y, int rect)
{
	bool released = !ioMouse::GetPressedButtons();
	if (released & 1)
		return false;
	if (x < Rects[rect].Size.x + Rects[rect].Position.x && x > Rects[rect].Position.x && y < Rects[rect].Size.y + Rects[rect].Position.y &&
		y > Rects[rect].Position.y)
		return true;
	return false;
}

// 0x0040C2A0
void mcRaceEditor::OpenMenu()
{
	PreviousState = State;
	State = STATE_MENU;
	Page = 1;
}

// 0x0040C2C0
void mcRaceEditor::ClearRace()
{
	delete[] Ways;
	Ways = 0;
	for (int i = 0; i < mcRacePoint::GetCount(); i++) {
		mcRacePoint &point = Points[Checkpoints[i]];
		point.Checkpoint = -1;
		point.AddTime(0);
		Checkpoints[i] = -1;
	}
	mcRacePoint::SetCount(0);
	if (Sound) {
		Sound->SetSound("ui:left");
		Sound->Play();
	}
}

// 0x0040C390
void mcRaceEditor::AddTime(int seconds)
{
	mcRacePoint &point = Points[CurrentPoint];
	if (point.Checkpoint >= 0)
		point.AddTime(seconds);
}

// 0x0040C3E0
int mcRaceEditor::FindNearestPoint()
{
	float nearest = 100000.0f;
	int result = -1;
	for (int i = 0; i < NumPoints; i++) {
		if (!Points[i].Placed || NumOpponents <= 0) {
			float distance = Cursor.Dist(Points[i].ScreenPosition);
			if (distance < nearest) {
				nearest = distance;
				result = i;
			}
		}
	}
	return result;
}

// 0x0040C460
void mcRaceEditor::AddPoints(int count)
{
	if (!Points) {
		NumPoints = count;
#line 3013
		Points = NEW mcRacePoint[count];
	} else {
		mcRacePoint *points = Points;
#line 3017
		Points = NEW mcRacePoint[NumPoints + count];
		for (int i = 0; i < NumPoints; i++)
			Points[i] = points[i];
		delete[] points;
		NumPoints += count;
	}
}


// 0x0040C590
void mcRaceEditor::MovePoint(int direction, Vector2 position)
{
	int nearestPoint = CurrentPoint;
	Points[nearestPoint].ToggleSelected();
	float nearest = 100000.0f;
	for (int i = 0; i < NumPoints; i++) {
		if (Points[i].Placed && NumOpponents > 0)
			continue;
		float x = Points[i].ScreenPosition.x;
		float y = Points[i].ScreenPosition.y;
		float distance, angle;
		if (direction == MOVE_LEFT) {
			if ((int)x >= (int)position.x)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.y) * 57.295776f;
		} else if (direction == MOVE_RIGHT) {
			if ((int)x <= (int)position.x)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.y) * 57.295776f;
		} else if (direction == MOVE_UP) {
			if ((int)y >= (int)position.y)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.x) * 57.295776f;
		} else if (direction == MOVE_DOWN) {
			if ((int)y <= (int)position.y)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.x) * 57.295776f;
		} else {
			continue;
		}
		float cost = (fabsf(angle) * 0.1f + 1.0f) * distance;
		if (cost < nearest) {
			nearest = cost;
			nearestPoint = i;
		}
	}
	Sound->SetSound("ui:locked");
	Sound->Play();
	if (nearestPoint >= 0) {
		Points[nearestPoint].ToggleSelected();
		CurrentPoint = nearestPoint;
		const Vector2 &cursor = Points[nearestPoint].ScreenPosition;
		Cursor = cursor;
	}
}

// 0x0040C880
void mcRaceEditor::DrawHelp()
{
	if (State == STATE_HELP)
		HelpAlpha = HelpAlpha < 251 ? HelpAlpha + 5 : HelpAlpha;
	else
		HelpAlpha = HelpAlpha > 4 ? HelpAlpha - 5 : HelpAlpha;
	if (HelpAlpha < 5)
		return;

	const wchar_t *text = 0;
	int width, height;
	txtFormat format;
	txtFontTex *font = Font;
	format.Left = Width / 2 - 200;
	format.Right = Width / 2 + 200;
	format.Flags = txtFormat::WORD_WRAP;
	int y = HelpTop;
	format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), HelpAlpha);
	for (int i = 0; i < 6; i++) {
		format.SetPosition(0, 0);
		switch (i) {
		case 0:
			text = STRINGTABLE.Get("RE_L1_R1_HELP")->Text;
			break;
		case 1:
			text = STRINGTABLE.Get("RE_L2_R2_HELP")->Text;
			break;
		case 2:
			text = STRINGTABLE.Get("RE_RIGHT_ANALOG_HELP")->Text;
			break;
		case 3:
			text = STRINGTABLE.Get("RE_SAVE_HELP")->Text;
			break;
		case 4:
			text = STRINGTABLE.Get("RE_PlayerOnlyHelp")->Text;
			break;
		case 5:
			text = STRINGTABLE.Get("RE_PlayerOnlyHelp2")->Text;
			break;
		}
		font->Measure(width, height, text, 1.0f, 1.0f, &format);
		font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
		y += height + 10;
	}
}

static bool ShowIntersections;                           // 0x006956D8, our name: the map has their numbers
static int LastMouseX;                                   // 0x006956F4, our name
static int LastMouseY;                                   // 0x006956F0, our name
static int PageY;                                        // 0x006956EC, our name: where the title of the open page is on its way down

// 0x0040CA20
void mcRaceEditor::DrawMenu()
{
	txtFormat format;
	format.Flags = 0;
	txtFontTex *font = Font;
	int y = MenuTop + 10;
	if (State == STATE_MENU && Page == 1)
		MenuAlpha = MenuAlpha < 251 ? MenuAlpha + 5 : MenuAlpha;
	else
		MenuAlpha = MenuAlpha > 4 ? MenuAlpha - 5 : MenuAlpha;
	if (MenuAlpha < 5 && State != STATE_MENU)
		return;

	unsigned int color = PackColor((int)(CommandColor.x * 255.0f), (int)(CommandColor.y * 255.0f), (int)(CommandColor.z * 255.0f), MenuAlpha);
	int width = 0;
	int height = 0;
	const wchar_t *text;
	if (Page == 1) {
		int maxWidth = 0;
		for (int i = 0; i <= 5; i++) {
			int x = Width / 2;
			format.SetPosition(0, 0);
			switch (i) {
			case 0:
				text = STRINGTABLE.Get("RE_GEN_RANDOM")->Text;
				break;
			case 1:
				text = STRINGTABLE.Get("RE_CLEAR_RACE")->Text;
				break;
			case 2:
				text = STRINGTABLE.Get("RE_CHANGERACESLOT")->Text;
				break;
			case 3:
				text = STRINGTABLE.Get("RE_CHANGE_RACENAME")->Text;
				break;
			case 4:
				text = STRINGTABLE.Get("RE_TEST_RACE")->Text;
				break;
			default:
				text = STRINGTABLE.Get("GE_EXIT_TO_FE")->Text;
				break;
			}
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			if (MenuItem == i) {
				format.Color = color;
				PageY = y;
			} else {
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), MenuAlpha);
			}
			x -= width / 2;
			font->Draw(x, y, text, 1.0f, 1.0f, &format, false, 0);
			if (i == 0) {
				Rects[0].Position.Set((float)x, (float)y);
				Rects[0].Size.Set((float)width, (float)height);
			} else if (i == 1) {
				Rects[1].Position.Set((float)x, (float)y);
				Rects[1].Size.Set((float)width, (float)height);
			} else if (i == 2) {
				Rects[2].Position.Set((float)x, (float)y);
				Rects[2].Size.Set((float)width, (float)height);
			} else if (i == 3) {
				Rects[3].Position.Set((float)x, (float)y);
				Rects[3].Size.Set((float)width, (float)height);
			} else if (i == 4) {
				Rects[4].Position.Set((float)x, (float)y);
				Rects[4].Size.Set((float)width, (float)height);
			} else {
				Rects[5].Position.Set((float)x, (float)y);
				Rects[5].Size.Set((float)width, (float)height);
			}
			y += height;
			if (width + 20 > maxWidth)
				maxWidth = width + 36;
		}
		gfxRenderState::SetTexture(BorderTexture);
		gfxDrawRect(MenuLeft, MenuTop, MenuLeft + MenuWidth, MenuTop + MenuHeight, 0, 128, 128, 0, color, 0, 0, 0.0f);
	} else {
		format.SetPosition(0, 0);
		format.Color = PackColor(28, 112, 124, (int)(CommandColor.w * 255.0f));
		if (Page == 2)
			text = STRINGTABLE.Get("RE_GEN_RANDOM_WARN")->Text;
		else if (Page == 3)
			text = STRINGTABLE.Get("RE_CLEAR_RACE")->Text;
		else if (Page == 6)
			text = STRINGTABLE.Get("RE_CHANGERACESLOT")->Text;
		else if (Page == 7)
			text = STRINGTABLE.Get("RE_CHANGE_RACENAME")->Text;
		else if (Page == 4)
			text = STRINGTABLE.Get("RE_TEST_RACE")->Text;
		else
			return;
		font->Measure(width, height, text, 1.0f, 1.0f, &format);
		font->Draw(Width / 2 - width / 2, PageY, text, 1.0f, 1.0f, &format, false, 0);
		PageY += height / 2;
		if (PageY > Height - 70)
			PageY = Height - 70;
	}
}

// 0x0040CEB0
void mcRaceEditor::DrawMemcardWarning()
{
	txtFormat format;
	txtFontTex *font = Font;
	format.SetBox(0, Height, 100, Width - 100);
	format.SetAlign(txtFormat::CENTER);
	format.Flags |= txtFormat::WORD_WRAP;
	format.SetPosition(0, 0);
	txtStringData *string = STRINGTABLE.Get("IO_MemcardWriteWarning");
	font->Draw(0.0f, (float)MenuTop, string->Text, 1.0f, 1.0f, &format, false, 0);
}


// 0x0040CF50
void mcRaceEditor::DrawDialog()
{
	txtFontTex *font = Font;
	txtFormat format;
	if (State == STATE_DIALOG)
		DialogAlpha = DialogAlpha < 251 ? DialogAlpha + 5 : DialogAlpha;
	else
		DialogAlpha = DialogAlpha > 6 ? DialogAlpha - 6 : DialogAlpha;
	if (DialogAlpha < 5)
		return;

	int y = MenuTop;
	int maxWidth = 0;
	int top = y - 10;
	unsigned int selected = DialogAlpha << 24 | 0xffffff;
	int left = 0;
	int boxHeight;
	int width, height;
	int x;
	float textY;
	if (Dialog == DIALOG_EXIT) {
		for (int i = 0; i < 3; i++) {
			format.SetBox(0, 1000, 100, Width - 100);
			format.SetAlign(txtFormat::CENTER);
			format.Flags |= txtFormat::WORD_WRAP;
			format.SetPosition(0, 0);
			const wchar_t *text;
			if (i == 0)
				text = STRINGTABLE.Get("AreYouSure")->GetText();
			else if (i == 1)
				text = STRINGTABLE.Get("Yes")->GetText();
			else
				text = STRINGTABLE.Get("No")->GetText();
			if (DialogItem == i)
				format.Color = selected;
			else
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			textY = (float)y;
			x = Width / 2 - width / 2;
			font->Draw(0.0f, textY, text, 1.0f, 1.0f, &format, false, 0);
			if (i == 1) {
				Rects[14].Position.Set((float)x, textY);
				Rects[14].Size.Set((float)width, (float)height);
			} else if (i == 2) {
				Rects[15].Position.Set((float)x, textY);
				Rects[15].Size.Set((float)width, (float)height);
			}
			y += height;
			if (width > maxWidth) {
				maxWidth = width + 20;
				left = x - 10;
			}
			boxHeight = y - top + 10;
		}
	} else if (Dialog == DIALOG_RENAME) {
		for (int i = 1; i <= 2; i++) {
			format.SetBox(0, 1000, 0, Width);
			format.SetPosition(0, 0);
			const wchar_t *text;
			if (i == 1)
				text = STRINGTABLE.Get("RE_CHANGE_RACENAME")->GetText();
			else
				text = STRINGTABLE.Get("RE_KEEP_DEFAULT_NAME")->GetText();
			if (DialogItem == i)
				format.Color = selected;
			else
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			textY = (float)y;
			x = Width / 2 - width / 2;
			float textX = (float)x;
			font->Draw(textX, textY, text, 1.0f, 1.0f, &format, false, 0);
			if (i == 1) {
				Rects[12].Position.Set(textX, textY);
				Rects[12].Size.Set((float)width, (float)height);
			} else {
				Rects[13].Position.Set(textX, textY);
				Rects[13].Size.Set((float)width, (float)height);
			}
			y += height;
			if (width + 20 > maxWidth) {
				maxWidth = width + 36;
				left = x - 18;
			}
			boxHeight = y - top + 10;
		}
	} else {
		const wchar_t *text = Message;
		if (text) {
			format.SetBox(0, 200, 0, 200);
			format.SetAlign(txtFormat::CENTER);
			format.Flags |= txtFormat::WORD_WRAP;
			format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			x = Width / 2 - 100;
			font->Draw((float)x, (float)y, text, 1.0f, 1.0f, &format, false, 0);
			left = x - 18;
			boxHeight = height + 20;
			gfxRenderState::SetTexture(BorderTexture);
			gfxDrawRect(left, top, left + 236, top + boxHeight, 0, 128, 128, 0, selected, 0, 0, 0.0f);
		}
		return;
	}
	gfxRenderState::SetTexture(BorderTexture);
	gfxDrawRect(left, top, left + maxWidth, top + boxHeight, 0, 128, 128, 0, selected, 0, 0, 0.0f);
}

// Makes the width the one of the widest text.
// 0x0040D4E0
void mcRaceEditor::MeasureError(txtFormat &format, int &width)
{
	txtFontTex *font = Font;
	font->Draw(0.0f, 0.0f, Message, 1.0f, 1.0f, &format, true, 0);
	if (format.Width > width)
		width = format.Width;
	txtStringData *string = STRINGTABLE.Get("IO_Retry");
	font->Draw(0.0f, 0.0f, string->Text, 1.0f, 1.0f, &format, true, 0);
	if (format.Width > width)
		width = format.Width;
	string = STRINGTABLE.Get("IO_Cancel");
	font->Draw(0.0f, 0.0f, string->Text, 1.0f, 1.0f, &format, true, 0);
	if (format.Width > width)
		width = format.Width;
}

// 0x0040D590
void mcRaceEditor::DrawError()
{
	txtFontTex *font = Font;
	txtFormat format;
	if (!Message)
		return;
	int x = gfxPipeline::m_iWidth / 2;
	format.Flags |= txtFormat::WORD_WRAP;
	format.SetBox(0, Height, 0, 400);
	format.SetAlign(txtFormat::CENTER);
	format.SetPosition(0, 0);
	int width = 0;
	MeasureError(format, width);
	if (State == STATE_ERROR)
		ErrorAlpha = ErrorAlpha < 251 ? ErrorAlpha + 5 : ErrorAlpha;
	else
		ErrorAlpha = ErrorAlpha > 4 ? ErrorAlpha - 5 : ErrorAlpha;
	if (ErrorAlpha < 5)
		return;

	unsigned int selected = ErrorAlpha << 24 | 0xffffff;
	unsigned int color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), ErrorAlpha);
	format.Width = format.Height = 0;
	format.SetPosition(0, 0);
	format.Color = color;
	format.SetBox(HelpTop, Height, x - width / 2, x + width / 2);
	font->Draw(0.0f, (float)HelpTop, Message, 1.0f, 1.0f, &format, false, 0);
	const wchar_t *text = STRINGTABLE.Get("IO_Retry")->Text;
	format.Color = ErrorItem == 0 ? selected : color;
	font->Draw(0.0f, (float)HelpTop, text, 1.0f, 1.0f, &format, false, 0);
	text = STRINGTABLE.Get("RE_EXIT")->Text;
	format.Color = ErrorItem == 1 ? selected : color;
	font->Draw(0.0f, (float)HelpTop, text, 1.0f, 1.0f, &format, false, 0);
	text = STRINGTABLE.Get("IO_Cancel")->Text;
	format.Color = ErrorItem == 2 ? selected : color;
	font->Draw(0.0f, (float)HelpTop, text, 1.0f, 1.0f, &format, false, 0);
}

// 0x0040D7E0
void mcRaceEditor::DrawIcon(const Vector2 &position, int width, int height)
{
	float scale = MapSize / 512.0f;
	Vector2 map;
	map.Set(position);
	map.x = (map.x - CityMinX) * MapScaleX;
	map.y = (map.y - CityMinZ) * MapScaleZ;
	map.Scale(scale);
	Vector2 screen(map.x + MapOffset.x, map.y + MapOffset.y);
	int x = (int)screen.x - width / 2;
	int y = (int)screen.y - height / 2;
	gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, PackColor(255, 255, 255, PointAlpha), 0, 0, 0.0f);
}

// 0x0040D8B0
void mcRaceEditor::DrawMap()
{
	if (State == STATE_MAP || State == STATE_MENU && Page == 2 || State == STATE_MENU && Page == 3)
		MapAlpha = MapAlpha < 251 ? MapAlpha + 5 : MapAlpha;
	else
		MapAlpha = MapAlpha > 4 ? MapAlpha - 5 : MapAlpha;
	int alpha = MapAlpha * 2 / 3;
	if (alpha < 45)
		alpha = 45;
	gfxRenderState::SetTexture(MapTexture);
	gfxTexture *texture = MapTexture;
	int y = (int)MapOffset.y;
	int x = (int)MapOffset.x;
	gfxDrawRect(x, y, x + MapSize, y + MapSize, 0, texture->Height - 1, texture->Width - 1, 0, PackColor(255, 255, 255, alpha), 0, 0, 0.0f);
}

// The length of the shortest way over a road, from one of its neighbors to another.
// 0x0040D990
float mcRaceEditor::GetLength(int from, int middle, int to)
{
	aiRoad *first = RAILNETWORK->GetRoad(from);
	aiRoad *road = RAILNETWORK->GetRoad(middle);
	aiRoad *last = RAILNETWORK->GetRoad(to);
	unsigned short starts[12];
	unsigned short ends[12];
	int numNodes[12];
	unsigned short nodes[12][32];
	int numStarts = FindSharedNodes(first, road, starts, 12);
	int numEnds = FindSharedNodes(road, last, ends, 12);
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, true);
	float shortest = 100000.0f;
	int found = 0;
	for (int i = 0; i < numStarts; i++) {
		unsigned short *path = nodes[found];
		int *count = &numNodes[found];
		*count = FindNodePath(starts[i], ends, numEnds, path, 32);
		float length = 0.0f;
		if (*count > 0) {
			found++;
			for (int j = 0; j < *count; j++)
				length += RAILNETWORK->GetRail(RAILNETWORK->GetNode(path[j])->FirstRail)->Length * 0.1f;
			if (length < shortest)
				shortest = length;
		}
	}
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, false);
	return shortest;
}

// 0x0040DB00
void mcRaceEditor::FindNodeLength(int index)
{
	mcRaceNode &node = Nodes[index];
	int numLinks = node.NumLinks;
	if (numLinks <= 1)
		node.Length = 12345.0f;
	int first = -1;
	for (int i = 0; i < numLinks; i++) {
		if (node.Links[i].Type == mcRaceNode::LINK_INTERSECTION) {
			if (first == -1) {
				first = node.Links[i].Index;
			} else {
				int second = node.Links[i].Index;
				if (second != first) {
					float length = GetLength(first, index, second);
					if (length >= 100000.0f)
						length = GetLength(second, index, first);
					if (length < 0.0f)
						length = GetLength(second, index, first);
					if (length < 100000.0f && length > 0.0f) {
						node.Length = length;
						return;
					}
				}
			}
		}
	}
}

// Goes on from a node to the ones that it leads to, if this way to them is shorter than the one that is known.
// 0x0040DC00
void mcRaceEditor::StepFrom(int index, mcRaceStep *steps)
{
	int numRoads = RAILNETWORK->NumRoads;
	int numLinks = Nodes[index].NumLinks;
	bool found = false;
	for (int i = 0; i < numLinks; i++) {
		int next = Nodes[index].Links[i].Index;
		if (next == steps[index].Previous)
			continue;
		if (Nodes[index].Links[i].Type == mcRaceNode::LINK_SHORTCUT) {
			if (Race->GetPathFindingShortcut(next - numRoads)->SourceIntersection != index)
				continue;
		}
		float length = Nodes[index].Length;
		length += steps[index].Length;
		if (length < steps[next].Length && steps[next].Length != 1000000.0f) {
			steps[next].Length = length;
			steps[next].Active = true;
			steps[next].Previous = index;
			steps[next].Node = next;
			found = true;
		}
	}
	if (!found) {
		steps[index].Active = false;
		steps[index].Length = 1000000.0f;
	}
}

// 0x0040DF90
int mcRaceEditor::FindPoint(const Vector2 &position)
{
	for (int i = 0; i < NumPoints; i++) {
		const Vector3 &point = Points[i].Position;
		if (point.x == position.x && point.z == position.y)
			return i;
	}
	return -1;
}

// 0x0040DFE0
int mcRaceEditor::FUN_0040dfe0(int checkpoint)
{
	for (int i = 0; i < NumPoints; i++) {
		if (Points[i].Checkpoint == checkpoint)
			return i;
	}
	return -1;
}

// 0x0040E020
bool mcRaceEditor::HasDefaultName()
{
	int index = EditorRaceIndex;
	const char *name = EditorRaces.Races[index].Name;
	char defaultName[24];
	if (index < 15)
		formatf(defaultName, sizeof(defaultName), "LA %d", index + 1);
	else if (index < 30)
		formatf(defaultName, sizeof(defaultName), "P %d", index % 15 + 1);
	else
		formatf(defaultName, sizeof(defaultName), "T %d", index % 15 + 1);
	if (strncmp(name, defaultName, strlen(name)))
		return false;
	return true;
}

// 0x0040E120
void LoadEditorRaces()
{
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	char path[128];
	GetUserdataFolder(path, sizeof(path));
	for (int i = 0; i < mcEditorRaces::NumCities; i++) {
		for (int j = 0; j < mcEditorRaces::RacesPerCity; j++) {
			int index = i * mcEditorRaces::RacesPerCity + j;
			mcEditorRace &race = EditorRaces.Races[index];
			char name[256];
			if (i == mcRaceConfig::CITY_LA)
				formatf(name, sizeof(name), "%s/%sLA%d", path, Options.PlayerName, index);
			else if (i == mcRaceConfig::CITY_PARIS)
				formatf(name, sizeof(name), "%s/%sParis%d", path, Options.PlayerName, index);
			else if (i == mcRaceConfig::CITY_TOKYO)
				formatf(name, sizeof(name), "%s/%sTokyo%d", path, Options.PlayerName, index);
			Stream *stream = ASSETP->Open(name, "red", false, true);
			if (!stream) {
				race.NumCheckpoints = mcEditorRaces::NOT_SET;
				race.NumOpponents = mcEditorRaces::NOT_SET;
				race.Weather = 0;
				race.TimeOfDay = 1;
				race.PedestrianDensity = 0;
				race.AmbientDensity = 0;
				race.RaceType = 0;
			} else {
				stream->Read(&race, sizeof(race));
				stream->Close();
			}
		}
	}
	CurrentFileMethods = methods;
}

// 0x0040E270
bool FUN_0040e270()
{
	if (!EditorRaces.Initialized) {
		EditorRaces.RaceSize = sizeof(mcEditorRace);
		EditorRaces.Cities = mcEditorRaces::NumCities;
		EditorRaces.Initialized = true;
		for (int i = 0; i < mcEditorRaces::NumCities * mcEditorRaces::RacesPerCity; i++) {
			mcEditorRace &race = EditorRaces.Races[i];
			char name[24];
			if (i < 15) {
				race.City = mcRaceConfig::CITY_LA;
				formatf(name, sizeof(name), "LA %d", i + 1);
			} else if (i < 30) {
				race.City = mcRaceConfig::CITY_PARIS;
				formatf(name, sizeof(name), "P %d", i % 15 + 1);
			} else {
				race.City = mcRaceConfig::CITY_TOKYO;
				formatf(name, sizeof(name), "T %d", i % 15 + 1);
			}
			strcpy(race.Name, name);
			race.NumCheckpoints = mcEditorRaces::NOT_SET;
			race.NumOpponents = mcEditorRaces::NOT_SET;
			race.Weather = 0;
			race.TimeOfDay = 1;
			race.PedestrianDensity = 0;
			race.AmbientDensity = 0;
			race.RaceType = mcRaceConfig::TYPE_ORDERED;
			race.NumLaps = 1;
			race.OpponentCars[0] = 0;
			race.OpponentCars[1] = 0;
		}
	}
	return true;
}

// 0x0040E360
bool IsEditorRaceValid()
{
	if (EditorRace.NumOpponents == mcEditorRaces::NOT_SET && EditorRace.NumCheckpoints == mcEditorRaces::NOT_SET)
		return false;
	if (EditorRace.NumCheckpoints < 2)
		return false;
	return true;
}

// 0x0040E380
bool mcRaceEditor::HasPlacedPoint()
{
	for (int i = 0; i < mcRacePoint::GetCount(); i++) {
		if (Points[Checkpoints[i]].Placed)
			return true;
	}
	return false;
}


// 0x0040E3D0
void mcRaceEditor::FUN_0040e3d0(mcCheckpoint *checkpoint, int index)
{
	mcRacePoint &point = Points[FUN_0040dfe0(index)];
	if (point.Placed) {
		checkpoint->SetUnknown100(point.Unknown2C);
		checkpoint->SetRadius(point.Radius);
		checkpoint->SetHeight(point.Height);
		checkpoint->SetArrowHeight(point.ArrowHeight);
		checkpoint->SetPosition(point.Position);
	} else {
		aiRoad *road = RAILNETWORK->GetRoad(point.Intersection);
		Vector3 position;
		position.x = road->Center.x;
		position.z = road->Center.y;
		position.y = RAILNETWORK->GetNode(RAILNETWORK->GetRail(road->Rails[0])->StartNode)->Position.y;
		float radius = road->LeftRadius * 1.3f;
		if (radius > 30.0f)
			checkpoint->SetUnknown100(28.0f);
		else
			checkpoint->SetUnknown100(road->LeftRadius);
		checkpoint->SetRadius(radius);
		checkpoint->SetPosition(position);
	}
	checkpoint->DifferentHeight = point.DifferentHeight;
	checkpoint->SetHeight(300.0f);
	checkpoint->Time = (float)point.Time;
	checkpoint->Marker.Checkpoint = checkpoint;
}

// The name of the screen resolution, for the folder of the tuning file.
// 0x0040E4F0
const char *mcRaceEditor::GetResolutionName()
{
	return ::GetResolutionName();
}

// 0x0040E500
const char *mcRaceEditor::GetDirName()
{
	return Path;
}

// 0x0040E510
void mcRaceEditor::FileIO(datParser &parser)
{
	parser.AddValue("Zoom Wnd Left", &ZoomLeft);
	parser.AddValue("Zoom Wnd Top", &ZoomTop);
	parser.AddValue("Zoom Wnd Width/Height", &ZoomSize);
	parser.AddValue("Zoom Wnd Zoom", &Zoom);
	parser.AddValue("Zoom Sel Icon Scale", &SelectIconScale);
	parser.AddValue("Editor Menu Left", &MenuLeft);
	parser.AddValue("Editor Menu Top", &MenuTop);
	parser.AddValue("Editor Menu Width", &MenuWidth);
	parser.AddValue("Editor Menu Height", &MenuHeight);
	parser.AddValue("Editor Menu Scale", &MenuScale);
	parser.AddValue("Help Menu Left", &HelpLeft);
	parser.AddValue("Help Menu Top", &HelpTop);
	parser.AddValue("Command Text", &CommandColor);
	parser.AddValue("Second Text", &SecondColor);
	parser.AddValue("Checkpoint Color", &CheckpointColor);
	parser.AddValue("LA Map Offset", &MapOffsetLA);
	parser.AddValue("Paris Map Offset", &MapOffsetParis);
	parser.AddValue("Tokyo Map Offset", &MapOffsetTokyo);
}

// 0x0040E6C0
void mcRaceEditor::SetWindowPosition(int x, int y)
{
	WindowX = x;
	WindowY = y;
}

// 0x0040E6E0
void mcRaceEditor::SetWindowSize(int width, int height)
{
	WindowWidth = width;
	WindowHeight = height;
}

// 0x0040E700
void mcRaceEditor::SetResolution(int width, int height)
{
	Width = width;
	Height = height;
}

// Rounds up to a power of two.
// 0x0040E720
int mcRaceEditor::GetTextureSize(int size)
{
	if (size & (size - 1)) {
		int bits = 0;
		while (size > 0) {
			size >>= 1;
			bits++;
		}
		size = 1 << bits;
	}
	return size;
}

// Adds the points that are not at intersections, from their file.
// 0x0040E7C0
void mcRaceEditor::LoadPlacedPoints()
{
	char name[80];
	if (EditorCity == mcRaceConfig::CITY_LA)
		formatf(name, sizeof(name), "lashortcuts_RaceEditor_PlayerSpecific");
	else if (EditorCity == mcRaceConfig::CITY_PARIS)
		formatf(name, sizeof(name), "parisshortcuts_RaceEditor_PlayerSpecific");
	else if (EditorCity == mcRaceConfig::CITY_TOKYO)
		formatf(name, sizeof(name), "tokyoshortcuts_RaceEditor_PlayerSpecific");
	else
		return;

	char folder[256];
	formatf(folder, sizeof(folder), "tune/race/%s", CityNames[EditorCity]);
	Stream *stream = ASSETP->Open(folder, name, "rac", false, true);
	if (stream) {
		datAsciiTokenizer tokenizer;
		tokenizer.Init("tmpFreewayPath", stream);
		char token[80];
		tokenizer.GetToken(token, sizeof(token));
		while (strcmp(token, "numCheckpoints"))
			tokenizer.GetToken(token, sizeof(token));
		NumPlaced = tokenizer.GetInt();
		int first = NumIntersections;
		AddPoints(NumPlaced);
		int numRoads = RAILNETWORK->NumRoads;
		for (int i = 0; i < NumPlaced; i++) {
			tokenizer.MatchIToken("checkpoint");
			Vector3 position;
			tokenizer.GetVector(position);
			Points[first + i].SetPosition(position);
			Points[first + i].Placed = true;
			Points[first + i].Intersection = first + numRoads + i;
			Points[first + i].Unknown2C = tokenizer.GetFloat();
			Points[first + i].Radius = tokenizer.GetFloat();
			Points[first + i].Height = tokenizer.GetFloat();
			tokenizer.GetFloat();
			if (tokenizer.CheckIToken("Arrow")) {
				Points[first + i].ArrowHeight = tokenizer.GetFloat();
				tokenizer.GetInt();
			}
			if (tokenizer.CheckIToken("Type")) {
				if (tokenizer.CheckIToken("Normal"))
					Points[first + i].DifferentHeight = false;
				else if (tokenizer.CheckIToken("Different"))
					Points[first + i].DifferentHeight = true;
			}
		}
		stream->Close();
	}
}

// Makes the points and the ways between them from the roads of the city.
// 0x0040EA70
bool mcRaceEditor::CreatePoints()
{
	int i;
	EditorCity = NextRace.City;
	if (!RAILNETWORK) {
#line 413
		NEW aiRailNetwork;
		OwnsRailNetwork = true;
		RAILNETWORK->Load(CityNames[CurrentRace.City], true, false);
	}
	int numRoads = RAILNETWORK->NumRoads;
	int numIntersections = 0;
#line 426
	Race = NEW mcRaceBase(15);
	Race->LoadPathFindingShortcuts(CityNames[CurrentRace.City], CityNames[CurrentRace.City]);
	int numShortcuts = Race->NumPathFindingShortcuts;
#line 431
	Nodes = NEW mcRaceNode[numRoads + numShortcuts];
	for (i = 0; i < numRoads; i++) {
		aiRoad *road = RAILNETWORK->GetRoad(i);
		if (EditorCity == mcRaceConfig::CITY_PARIS && (i == 331 || i == 200 || i == 161 || i == 223 || i == 146 || i == 147)) {
			Nodes[i].NumLinks = 0;
			continue;
		}
		if (road->Type != aiRoad::TYPE_INTERSECTION && road->Type != aiRoad::TYPE_ROAD) {
			Nodes[i].NumLinks = 0;
			continue;
		}
		if (road->Type == aiRoad::TYPE_INTERSECTION)
			numIntersections++;
		for (int j = 0; j < road->NumNeighbors; j++) {
			int other = road->Neighbors[j];
			if (EditorCity == mcRaceConfig::CITY_PARIS &&
				(other == 331 || other == 200 || other == 161 || other == 223 || other == 146 || other == 147))
				continue;
			aiRoad *neighbor = RAILNETWORK->GetRoad(other);
			if (neighbor->Type != aiRoad::TYPE_INTERSECTION && neighbor->Type != aiRoad::TYPE_ROAD)
				continue;
			int index;
			if (RAILNETWORK->FindConnection(road, neighbor, &index)) {
				Nodes[i].AddLink(mcRaceNode::LINK_INTERSECTION, other);
				Nodes[other].AddLink(mcRaceNode::LINK_INTERSECTION, i);
			}
		}
	}

	for (i = 0; i < numShortcuts; i++) {
		aiShortcut *shortcut = Race->GetPathFindingShortcut(i);
		Nodes[shortcut->SourceIntersection].AddLink(mcRaceNode::LINK_SHORTCUT, numRoads + i);
		Nodes[numRoads + i].AddLink(mcRaceNode::LINK_INTERSECTION, shortcut->SourceIntersection);
		Nodes[shortcut->DestinationIntersection].AddLink(mcRaceNode::LINK_SHORTCUT, numRoads + i);
		Nodes[numRoads + i].AddLink(mcRaceNode::LINK_INTERSECTION, shortcut->DestinationIntersection);
		Nodes[numRoads + i].SetLength(shortcut->Length);
	}

	AddPoints(numIntersections);
	NumIntersections = numIntersections;
	int point = 0;
	for (i = 0; i < numRoads; i++) {
		aiRoad *road = RAILNETWORK->GetRoad(i);
		FindNodeLength(i);
		if (road->Type != aiRoad::TYPE_INTERSECTION)
			continue;
		if (EditorCity == mcRaceConfig::CITY_PARIS && (i == 161 || i == 200 || i == 331 || i == 223 || i == 146 || i == 147))
			continue;
		Vector2 center;
		center = road->Center;
		Points[point].Intersection = i;
		Points[point++].SetPosition(center);
		// Never true: these two are left out above.
		if (EditorCity == mcRaceConfig::CITY_PARIS && (i == 146 || i == 147))
			Points[point++].SetDifferentHeight(true);
	}
	LoadPlacedPoints();
	return true;
}


// 0x0040EEF0
bool mcRaceEditor::PlacePoints()
{
	const char *city = CityNames[NextRace.City];
	char name[256];
	formatf(name, sizeof(name), "%s_dim", city);
	Stream *stream = ASSETP->Open("tune/raceed", name, "dim", false, true);
	float width = 0.0f;
	float height = 0.0f;
	if (stream) {
		datAsciiTokenizer tokenizer;
		tokenizer.Init(city, stream);
		tokenizer.MatchToken("cityMinX:");
		CityMinX = tokenizer.GetFloat();
		tokenizer.MatchToken("cityMinZ:");
		CityMinZ = tokenizer.GetFloat();
		tokenizer.MatchToken("cityMaxX:");
		CityMaxX = tokenizer.GetFloat();
		tokenizer.MatchToken("cityMaxZ:");
		CityMaxZ = tokenizer.GetFloat();
		width = CityMaxX - CityMinX;
		height = CityMaxZ - CityMinZ;
		stream->Close();
	}
	float scale = 0.0f;
	if (EditorCity == mcRaceConfig::CITY_LA) {
		MapSize = 358;
		scale = 358.0f / 512.0f;
		MapOffset.Set(MapOffsetLA.x, MapOffsetLA.y);
	} else if (EditorCity == mcRaceConfig::CITY_PARIS) {
		MapSize = 333;
		scale = 333.0f / 512.0f;
		MapOffset.Set(MapOffsetParis.x, MapOffsetParis.y);
	} else if (EditorCity == mcRaceConfig::CITY_TOKYO) {
		MapSize = 333;
		scale = 333.0f / 512.0f;
		MapOffset.Set(MapOffsetTokyo.x, MapOffsetTokyo.y);
	}
	Displayf("Map offset is now: %d, %d", (int)MapOffset.x, (int)MapOffset.y);
	MapScaleX = 512.0f / width;
	MapScaleZ = 512.0f / height;
	int count = 0;
	for (int i = 0; i < NumPoints; i++) {
		Vector2 map;
		map.x = Points[i].Position.x;
		map.y = Points[i].Position.z;
		map.x = (map.x - CityMinX) * MapScaleX;
		map.y = (map.y - CityMinZ) * MapScaleZ;
		map.Scale(scale);
		Vector2 point(map.x + MapOffset.x, map.y + MapOffset.y);
		Points[count++].SetScreenPosition(Vector2(point.x, point.y));
		if (point.x < MapLeft)
			MapLeft = point.x;
		if (point.x > MapRight)
			MapRight = point.x;
		if (MapTop > point.y)
			MapTop = point.y;
		if (MapBottom < point.y)
			MapBottom = point.y;
		if (count == 1) {
			Points[0].ToggleSelected();
			CurrentPoint = 0;
			Cursor.Set(Points[0].ScreenPosition);
		}
	}
	return true;
}

// The menu after the one for the race type or the number of opponents: opponents cannot find the way to placed points.
// 0x0040F210
datRef<mcUiFlowControl::SelectionGroup> mcRaceEditor::GetOpponentsGroup(const datRef<mcUiFlowControl::SelectionGroup> &group, int)
{
	mcRaceEditorMenu *menu = Menu;
	if (group->Selected == 0)
		return menu->TimeOfDay;
	for (int i = 0; i < NumPoints; i++) {
		if (Points[i].Checkpoint >= 0 && Points[i].Placed)
			return menu->PlayerOnly;
	}
	return menu->NumOpponents;
}

// Shows the settings of the race in the menus.
// 0x0040F290
void mcRaceEditor::SetMenus()
{
	mcRaceEditorMenu *menu = Menu;
	menu->TimeOfDay->SelectValue(TimeOfDay);
	menu->Weather->SelectValue(Weather);
	menu->RaceType->SelectValue(RaceType - Timer);
	menu->NumLaps->SelectValue(NumLaps);
	menu->Timer->SelectValue(Timer);
	menu->PedestrianDensity->SelectValue(PedestrianDensity);
	menu->AmbientDensity->Select(AmbientDensity);
	int numOpponents = NumOpponents;
	if (numOpponents == mcEditorRaces::NOT_SET)
		numOpponents = 4;
	menu->NumOpponents->SelectValue(numOpponents);
	if (OpponentCars[0] >= 32)
		OpponentCars[0] = 0;
	menu->OpponentCars[0]->Select(OpponentCars[0]);
	if (OpponentCars[1] >= 32)
		OpponentCars[1] = 0;
	menu->OpponentCars[1]->Select(OpponentCars[1]);
	Displayf("TOD: %d, weather: %d, Race Type: %d", TimeOfDay, Weather, RaceType - Timer);
	Displayf("laps: %d, timer: %d, peds: %d", NumLaps, Timer, PedestrianDensity);
	Displayf("traffic: %d, num opponents: %d", AmbientDensity, NumOpponents);
	Displayf("car1: %d, car2: %d", OpponentCars[0], OpponentCars[1]);
	menu->FlowControl->Reset();
}

// The menu after the number of opponents: the cars of up to two of them.
// 0x0040F400
datRef<mcUiFlowControl::SelectionGroup> mcRaceEditor::GetCarsGroup(const datRef<mcUiFlowControl::SelectionGroup> &group, int)
{
	mcRaceEditorMenu *menu = Menu;
	datRef<mcUiFlowControl::SelectionGroup> current = menu->FlowControl->CurrentGroup;
	int count = menu->NumOpponents->GetSelectedItem().Option->Value;
	if (count == 0)
		return 0;
	if (count < 2)
		return menu->OpponentCars[0];
	return menu->OpponentCars[1];
}

// The menu after the race type. Only an ordered race can have more than one lap.
// 0x0040F470
datRef<mcUiFlowControl::SelectionGroup> mcRaceEditor::GetLapsGroup(const datRef<mcUiFlowControl::SelectionGroup> &group, int)
{
	mcRaceEditorMenu *menu = Menu;
	datRef<mcUiFlowControl::SelectionGroup> current = menu->FlowControl->CurrentGroup;
	if (menu->RaceType->GetSelectedItem().Option->Value == mcRaceConfig::TYPE_UNORDERED) {
		NumLaps = 1;
		menu->NumLaps->FindOption(2)->Disabled = true;
		menu->NumLaps->FindOption(3)->Disabled = true;
		menu->NumLaps->FindOption(4)->Disabled = true;
		return menu->Timer;
	}
	menu->NumLaps->FindOption(2)->Disabled = false;
	menu->NumLaps->FindOption(3)->Disabled = false;
	menu->NumLaps->FindOption(4)->Disabled = false;
	menu->NumLaps->SkipDisabled();
	return menu->NumLaps;
}

// 0x0040F5D0
void mcRaceEditor::SelectRace()
{
	int first = EditorCity * mcEditorRaces::RacesPerCity;
	SelectEditorRace(first + Menu->Races->GetSelectedItem().Option->Value);
}

// 0x0040F600
void mcRaceEditor::UpdateHelp()
{
	mcRaceEditorMenu *menu = Menu;
	if (ioPad::GetPad(0).GetPressed() & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) ||
		IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
		PreviousState = State;
		State = STATE_MAP;
		Sound->SetSound("ui:screen_dissolve");
		Sound->Play();
	}
}

// 0x0040F6A0
bool mcRaceEditor::IsMapClicked()
{
	mcRaceEditorMenu *menu = Menu;
	if (ioMouse::GetPressedButtons() & 1) {
		int x = menu->Mouse->GetX();
		int y = menu->Mouse->GetY();
		if (y > MapTop && y < MapBottom && x > MapLeft && x < MapRight)
			return true;
	}
	return false;
}

// 0x0040F730
int mcRaceEditor::FindClickedMenuItem(int x, int y)
{
	if (MenuItem != 0 && IsRectClicked(x, y, 0))
		return 0;
	if (MenuItem != 1 && IsRectClicked(x, y, 1))
		return 1;
	if (MenuItem != 2 && IsRectClicked(x, y, 2))
		return 2;
	if (MenuItem != 3 && IsRectClicked(x, y, 3))
		return 3;
	if (MenuItem != 4 && IsRectClicked(x, y, 4))
		return 4;
	if (MenuItem != 5 && IsRectClicked(x, y, 5))
		return 5;
	return -1;
}

// Takes the text of the keyboard as the name of the race. It has to be a new one.
// 0x0040F810
bool mcRaceEditor::RenameRace()
{
	USES_UNICODE;
	mcRaceEditorMenu *menu = Menu;
	int first = EditorCity * mcEditorRaces::RacesPerCity;
	const char *name = menu->Keyboard->GetText();
	for (int i = 0; i < mcEditorRaces::RacesPerCity; i++) {
		if (!strcmp(name, EditorRaces.Races[first + i].Name)) {
			menu->Keyboard->Accepted = false;
			menu->Keyboard->ShowDuplicateName();
			return false;
		}
	}
	strncpy(EditorRace.Name, name, strlen(name) + 1);
	strncpy(EditorRaces.Races[EditorRaceIndex].Name, EditorRace.Name, strlen(EditorRace.Name) + 1);
	wchar_t *text = UNICODE_COPY(EditorRace.Name);
	menu->Races->GetItem(EditorRaceIndex % mcEditorRaces::RacesPerCity).Option->SetText(text, true);
	menu->Keyboard->Accepted = false;
	return true;
}

// 0x0040F990
void mcRaceEditor::MovePoint(int direction)
{
	Vector2 position;
	position.Set(Points[CurrentPoint].ScreenPosition);
	MovePoint(direction, position);
}

// 0x0040F9D0
void mcRaceEditor::DrawItem(int rect, int x, int y, const wchar_t *text, txtFormat &format)
{
	mcRaceEditorMenu *menu = Menu;
	int mouseX = menu->Mouse->GetX();
	int mouseY = menu->Mouse->GetY();
	txtFontTex *font = Font;
	bool over = false;
	if (IsInRect(mouseX, mouseY, rect)) {
		over = true;
		format.Color = PackColor((int)(CommandColor.x * 255.0f), (int)(CommandColor.y * 255.0f), (int)(CommandColor.z * 255.0f),
			(int)(CommandColor.w * 255.0f));
	}
	font->Draw(x, y, text, 1.0f, 1.0f, &format, false, 0);
	if (over)
		format.Color = PackColor(28, 112, 124, (int)(CommandColor.w * 255.0f));
}

// Our name. The buttons that do something in the current state, at the bottom of the picture.
// 0x0040FAD0
void mcRaceEditor::DrawButtons()
{
	const wchar_t *settings = 0;
	const wchar_t *accept = 0;
	const wchar_t *back = 0;
	const wchar_t *menu = 0;
	int width, height;
	enum { SETTINGS, ACCEPT, BACK, MENU, NumButtons };
	int rects[NumButtons];
	txtFormat format;
	format.Flags = 0;
	format.Color = PackColor(28, 112, 124, (int)(CommandColor.w * 255.0f));
	txtFontTex *font = Font;
	if (State == STATE_MAP) {
		settings = STRINGTABLE.Get("RE_SQUARE_HELP")->GetText();
		rects[SETTINGS] = 9;
		accept = STRINGTABLE.Get("RE_CHECKPOINT_TOGGLE")->GetText();
		rects[ACCEPT] = 7;
		back = STRINGTABLE.Get("RE_HELP_MENU_BUTTON")->GetText();
		rects[BACK] = 6;
		menu = STRINGTABLE.Get("RE_CIRCLE_HELP")->GetText();
		rects[MENU] = 8;
	} else if (State == STATE_MENU) {
		accept = STRINGTABLE.Get("RE_EXECUTE_BUTTON")->GetText();
		rects[ACCEPT] = 10;
		if (Page == 7)
			back = STRINGTABLE.Get("RE_SQUARE_BACK_BUTTON")->GetText();
		else
			back = STRINGTABLE.Get("RE_CIRCLE_BACK_BUTTON")->GetText();
		rects[BACK] = 11;
	} else if (State == STATE_HELP) {
		settings = STRINGTABLE.Get("RE_GO_BACK_BUTTON")->GetText();
		rects[SETTINGS] = 11;
	} else if (State == STATE_SETTINGS) {
		settings = STRINGTABLE.Get("RE_CIRCLE_BACK_BUTTON")->GetText();
		rects[SETTINGS] = 11;
	} else if (State == STATE_DIALOG) {
		accept = STRINGTABLE.Get("RE_EXECUTE_BUTTON")->GetText();
		rects[ACCEPT] = 10;
		back = STRINGTABLE.Get("RE_GO_BACK_BUTTON")->GetText();
		rects[BACK] = 11;
	} else {
		return;
	}

	int y = Height;
	int right = Width;
	int center = right / 2;
	int x;
	if (settings && accept && back && menu) {
		format.SetPosition(0, 0);
		font->Measure(width, height, settings, 1.0f, 1.0f, &format);
		Rects[rects[SETTINGS]].Position.Set(15.0f, (float)(y - 70));
		Rects[rects[SETTINGS]].Size.Set((float)width, (float)height);
		DrawItem(rects[SETTINGS], 15, y - 70, settings, format);
		format.SetPosition(0, 0);
		font->Measure(width, height, accept, 1.0f, 1.0f, &format);
		Rects[rects[ACCEPT]].Position.Set(15.0f, y - 48.0f);
		Rects[rects[ACCEPT]].Size.Set((float)width, (float)height);
		DrawItem(rects[ACCEPT], 15, y - 48, accept, format);
		format.SetPosition(0, 0);
		font->Measure(width, height, menu, 1.0f, 1.0f, &format);
		x = right - width - 23;
		Rects[rects[MENU]].Position.Set((float)x, y - 70.0f);
		Rects[rects[MENU]].Size.Set((float)width, (float)height);
		DrawItem(rects[MENU], x, y - 70, menu, format);
		format.SetPosition(0, 0);
		font->Measure(width, height, back, 1.0f, 1.0f, &format);
		x = right - width - 23;
		Rects[rects[BACK]].Position.Set((float)x, y - 48.0f);
		Rects[rects[BACK]].Size.Set((float)width, (float)height);
		DrawItem(rects[BACK], x, y - 48, back, format);
		return;
	}
	if (menu) {
		format.SetPosition(0, 0);
		font->Measure(width, height, settings, 1.0f, 1.0f, &format);
		Rects[rects[SETTINGS]].Position.Set(15.0f, y - 70.0f);
		Rects[rects[SETTINGS]].Size.Set((float)width, (float)height);
		DrawItem(rects[SETTINGS], 15, y - 70, settings, format);
		format.SetPosition(0, 0);
		font->Measure(width, height, menu, 1.0f, 1.0f, &format);
		x = right - width - 23;
		Rects[rects[MENU]].Position.Set((float)x, y - 70.0f);
		Rects[rects[MENU]].Size.Set((float)width, (float)height);
		DrawItem(rects[MENU], x, y - 70, menu, format);
		format.SetPosition(0, 0);
		font->Measure(width, height, back, 1.0f, 1.0f, &format);
		x = center - width / 2;
		Rects[rects[BACK]].Position.Set((float)x, y - 50.0f);
		Rects[rects[BACK]].Size.Set((float)width, (float)height);
		DrawItem(rects[BACK], x, y - 50, back, format);
	} else if (settings) {
		format.SetPosition(0, 0);
		font->Measure(width, height, settings, 1.0f, 1.0f, &format);
		x = center - width / 2;
		Rects[rects[SETTINGS]].Position.Set((float)x, (float)(y - 70));
		Rects[rects[SETTINGS]].Size.Set((float)width, (float)height);
		DrawItem(rects[SETTINGS], x, y - 70, settings, format);
	}
	if (accept) {
		format.SetPosition(0, 0);
		font->Measure(width, height, accept, 1.0f, 1.0f, &format);
		Rects[rects[ACCEPT]].Position.Set(15.0f, (float)(y - 50));
		Rects[rects[ACCEPT]].Size.Set((float)width, (float)height);
		DrawItem(rects[ACCEPT], 15, y - 50, accept, format);
		format.SetPosition(0, 0);
		font->Measure(width, height, back, 1.0f, 1.0f, &format);
		x = right - width - 23;
		Rects[rects[BACK]].Position.Set((float)x, y - 50.0f);
		Rects[rects[BACK]].Size.Set((float)width, (float)height);
		DrawItem(rects[BACK], x, y - 50, back, format);
	}
}


// 0x00410250
void mcRaceEditor::DrawInfo()
{
	USES_UNICODE;
	txtFormat format;
	unsigned int color = PackColor((int)(CommandColor.x * 255.0f), (int)(CommandColor.y * 255.0f), (int)(CommandColor.z * 255.0f), PointAlpha);
	unsigned int titleColor = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), PointAlpha);
	int width = 0;
	int height;
	txtFontTex *font = SmallFont;
	format.Color = titleColor;
	mcRacePoint &point = Points[CurrentPoint];
	int border = Width - ZoomLeft - ZoomSize;
	format.SetPosition(0, 0);
	format.Flags = txtFormat::CENTER | txtFormat::WORD_WRAP;
	format.Left = ZoomLeft - border;
	format.Right = Width;
	const wchar_t *text = STRINGTABLE.Get("RE_RaceName")->GetText();
	int y = ZoomTop + ZoomSize + 25;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	format.Flags = 0;
	format.Color = color;
	format.Left = 0;
	format.SetPosition(0, 0);
	y += 17;
	char buffer[256];
	formatf(buffer, sizeof(buffer), "%s", EditorRace.Name);
	text = UNICODE_COPY(buffer);
	font->Measure(width, height, text, 1.0f, 1.0f, &format);
	if (width > ZoomSize) {
		int length = strlen(EditorRace.Name);
		do {
			format.SetPosition(0, 0);
			formatf(buffer, sizeof(buffer), "%s", EditorRace.Name);
			buffer[length] = 0;
			strcat(buffer, "...");
			text = UNICODE_COPY(buffer);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			length--;
		} while (width > ZoomSize);
	}
	format.SetPosition(0, 0);
	format.SetAlign(txtFormat::CENTER);
	format.Flags |= txtFormat::WORD_WRAP;
	format.Left = ZoomLeft - border;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 25;
	format.SetPosition(0, 0);
	format.Color = titleColor;
	text = STRINGTABLE.Get("HS_short_Checkpoint")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	format.Color = color;
	y += 17;
	format.SetPosition(0, 0);
	if (point.Checkpoint == 0) {
		text = STRINGTABLE.Get("RE_StartLine")->GetText();
	} else if (point.Checkpoint == mcRacePoint::GetCount() - 1 && mcRacePoint::GetCount() > 0) {
		text = STRINGTABLE.Get("RE_FinishLine")->GetText();
	} else if (point.Checkpoint > 0) {
		formatf(buffer, sizeof(buffer), "%d", point.Checkpoint);
		text = UNICODE_COPY(buffer);
	} else {
		formatf(buffer, sizeof(buffer), "--");
		text = UNICODE_COPY(buffer);
	}
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 17;
	format.SetPosition(0, 0);
	if (RaceType != 7 && RaceType != 4 && point.Checkpoint >= 0) {
		formatf(buffer, sizeof(buffer), "%d", point.Time);
		const wchar_t *seconds = UNICODE_COPY(buffer);
		const wchar_t *timeFormat = UNICODE_COPY("%s %s");
		wchar_t time[40];
		swprintf(time, timeFormat, STRINGTABLE.Get("RE_TimeColon")->GetText(), seconds);
		font->Draw(0.0f, (float)y, time, 1.0f, 1.0f, &format, false, 0);
	} else {
		formatf(buffer, sizeof(buffer), "--");
		font->Draw(0.0f, (float)y, UNICODE_COPY(buffer), 1.0f, 1.0f, &format, false, 0);
	}
	y += 25;
	format.SetPosition(0, 0);
	format.Color = titleColor;
	text = STRINGTABLE.Get("RE_Ai")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 17;
	format.Color = color;
	format.SetPosition(0, 0);
	if (HasPlacedPoint())
		text = STRINGTABLE.Get("RE_Disabled")->GetText();
	else
		text = STRINGTABLE.Get("RE_Enabled")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
}


// 0x00410900
void mcRaceEditor::DrawPoints()
{
	USES_UNICODE;
	txtFormat format;
	if (State == STATE_MENU && Page == 2 || State == STATE_MENU && Page == 3 || State == STATE_MAP)
		PointAlpha = PointAlpha < 251 ? PointAlpha + 5 : PointAlpha;
	else
		PointAlpha = PointAlpha > 4 ? PointAlpha - 5 : PointAlpha;
	unsigned int mapColor = PackColor(255, 255, 255, PointAlpha);
	int alpha = Min(PointAlpha, (int)(CheckpointColor.w * 255.0f));
	if (State == STATE_MAP)
		CursorAlpha = CursorAlpha < 251 ? CursorAlpha + 5 : CursorAlpha;
	else
		CursorAlpha = CursorAlpha > 4 ? CursorAlpha - 5 : CursorAlpha;
	unsigned int cursorColor = PackColor(255, 255, 255, CursorAlpha);

	Vector2 position;
	position.Set(Cursor);
	gfxRenderState::SetTexture(MapTexture);
	Vector2 zoom;
	zoom = position;
	zoom.Subtract(MapOffset);
	zoom.Scale(512.0f / MapSize);
	float size = ZoomSize / Zoom;
	float bottom = MapTexture->Height - zoom.y;
	zoom.x -= size * 0.5f;
	zoom.y -= size * 0.5f;
	bottom -= size * 0.5f;
	if (zoom.x < 0.0f)
		zoom.x = 0.0f;
	if (bottom < 0.0f)
		bottom = 0.0f;
	gfxDrawRect(ZoomLeft, ZoomTop, ZoomLeft + ZoomSize + 4, ZoomTop + ZoomSize + 4, (int)zoom.x, (int)(bottom + size), (int)(zoom.x + size),
		(int)bottom, mapColor, 0, 0, 0.0f);

	int i;
	int width, height;
	for (i = 0; i < NumPoints; i++) {
		mcRacePoint &point = Points[i];
		if (point.Placed && NumOpponents > 0 || point.Checkpoint >= 0)
			continue;
		gfxRenderState::SetTexture(DotTexture);
		width = DotTexture->Width;
		height = DotTexture->Height;
		int x = (int)point.ScreenPosition.x - width / 2;
		int y = (int)point.ScreenPosition.y - height / 2;
		unsigned int color;
		if (i == CurrentPoint) {
			if (point.DifferentHeight)
				gfxDrawRect(x - 4, y - 4, x + width + 4, y + height + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			color = PackColor(255, 252, 0, PointAlpha * 3 / 4);
			if (ShowPointIds) {
				char text[25];
				formatf(text, sizeof(text), "Id: %d", point.Intersection);
				gfxDrawFont(30, 30, text, -1);
				if (!point.Placed) {
					formatf(text, sizeof(text), "Rad: %d", (int)RAILNETWORK->GetRoad(point.GetIntersection())->LeftRadius);
					gfxDrawFont(100, 30, text, -1);
				}
			}
		} else if (point.Placed) {
			if (point.DifferentHeight)
				gfxDrawRect(x - 4, y - 4, x + width + 4, y + height + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			color = PackColor(145, 225, 165, PointAlpha * 3 / 4);
		} else {
			if (point.DifferentHeight)
				gfxDrawRect(x - 4, y - 4, x + width + 4, y + height + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			color = PackColor(140, 162, 220, PointAlpha * 3 / 4);
		}
		gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, color, 0, 0, 0.0f);

		gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
		Vector2 position;
		position = point.ScreenPosition;
		position.Subtract(MapOffset);
		position.Scale(512.0f / MapSize);
		position.Subtract(zoom);
		if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
			int half = (int)(width * (Zoom * (1.0f / 3.0f) + 1.0f)) / 2;
			int x = (int)(position.x * Zoom) + ZoomLeft;
			int y = (int)(position.y * Zoom) + ZoomTop;
			if (point.DifferentHeight)
				gfxDrawRect(x - half - 4, y - half - 4, x + half + 4, y + half + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			gfxDrawRect(x - half, y - half, x + half, y + half, 0, height, width, 0, color, 0, 0, 0.0f);
		}
		gfxRenderState::SetScissorRect(0, 0, Width, Height);
	}

	Vector2 cursor;
	cursor = Cursor;
	gfxRenderState::SetTexture(SelectTexture);
	width = SelectTexture->Width;
	height = SelectTexture->Height;
	int x = (int)cursor.x - width / 2;
	int y = (int)cursor.y - height / 2;
	gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, cursorColor, 0, 0, 0.0f);
	gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
	cursor.Set(Cursor);
	position = cursor;
	position.Subtract(MapOffset);
	position.Scale(512.0f / MapSize);
	position.Subtract(zoom);
	if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
		int half = (int)(SelectIconScale * 100.0f) * width / 100;
		int x = (int)(position.x * Zoom) + ZoomLeft;
		int y = (int)(position.y * Zoom) + ZoomTop;
		gfxDrawRect(x - half, y - half, x + half, y + half, 0, height, width, 0, cursorColor, 0, 0, 0.0f);
	}
	gfxRenderState::SetScissorRect(0, 0, Width, Height);

	for (i = 0; i < mcRacePoint::GetCount(); i++) {
		txtFontTex *font = SmallFont;
		mcRacePoint &point = Points[Checkpoints[i]];
		gfxRenderState::SetTexture(CheckpointTexture);
		unsigned int color;
		wchar_t text[10];
		if (point.Checkpoint == 0) {
			if (NumLaps > 1) {
				color = PackColor(226, 221, 40, alpha);
				swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY("L"));
			} else {
				color = PackColor(50, 250, 3, alpha);
				swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY("S"));
			}
		} else if (NumLaps == 1 && point.Checkpoint == mcRacePoint::GetCount() - 1 && mcRacePoint::GetCount() > 0) {
			color = PackColor(220, 0, 133, alpha);
			swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY("F"));
		} else {
			color = PackColor((int)(CheckpointColor.x * 255.0f), (int)(CheckpointColor.y * 255.0f), (int)(CheckpointColor.z * 255.0f), alpha);
			char number[25];
			formatf(number, sizeof(number), "%d", point.Checkpoint);
			swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY(number));
		}
		if (point.Selected) {
			color = PackColor(0, 0, 0, alpha);
			format.Color = PackColor(255, 252, 0, alpha);
			if (ShowPointIds) {
				char text[25];
				formatf(text, sizeof(text), "Id: %d", point.Intersection);
				gfxDrawFont(30, 30, text, -1);
				if (!point.Placed) {
					formatf(text, sizeof(text), "Rad: %d", (int)RAILNETWORK->GetRoad(point.GetIntersection())->LeftRadius);
					gfxDrawFont(100, 30, text, -1);
				}
			}
		} else {
			format.Color = PackColor(0, 0, 0, alpha);
		}

		int textureWidth = CheckpointTexture->Width;
		int textureHeight = CheckpointTexture->Height;
		height = textureHeight;
		width = textureWidth;
		float scale = point.Scale;
		if (scale >= 1.0f) {
			width = (int)(textureWidth * scale);
			height = (int)(textureHeight * scale);
		}
		int x = (int)point.ScreenPosition.x - width / 2;
		int y = (int)point.ScreenPosition.y - height / 2;
		gfxDrawRect(x, y, x + width, y + height, 0, textureHeight, textureWidth, 0, color, 0, 0, 0.0f);

		gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
		position = point.ScreenPosition;
		position.Subtract(MapOffset);
		position.Scale(512.0f / MapSize);
		position.Subtract(zoom);
		if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
			float textScale = Zoom * (1.0f / 3.0f) + 1.0f;
			float iconWidth = (float)textureWidth;
			int half = (int)(textScale * iconWidth) / 2;
			int x = (int)(position.x * Zoom) + ZoomLeft;
			int y = (int)(position.y * Zoom) + ZoomTop;
			gfxDrawRect(x - half, y - half, x + half, y + half, 0, textureHeight, textureWidth, 0, color, 0, 0, 0.0f);
			format.SetPosition(0, 0);
			int textWidth, textHeight;
			font->Measure(textWidth, textHeight, text, 1.0f, 1.0f, &format);
			textScale = (textScale * textureWidth - 4.0f) / textHeight;
			font->Measure(textWidth, textHeight, text, textScale, textScale, &format);
			if (textWidth >= half) {
				textScale = (half * 1.4f) * textScale / textWidth;
				font->Measure(textWidth, textHeight, text, textScale, textScale, &format);
			}
			font->Draw(x - textWidth / 2, y - textHeight / 2, text, textScale, textScale, &format, false, 0);
		}
		gfxRenderState::SetScissorRect(0, 0, Width, Height);

		format.SetPosition(0, 0);
		if (point.Selected)
			format.Color = PackColor(255, 252, 0, PointAlpha);
		else
			format.Color = PackColor(0, 0, 0, PointAlpha);
		if (point.Checkpoint >= 10 && (point.Checkpoint != mcRacePoint::GetCount() - 1 || NumLaps != 1))
			font->Draw(x + 1, y + 2, text, scale, scale, &format, false, 0);
		else
			font->Draw(x + 4, y + 2, text, scale, scale, &format, false, 0);
		if (scale > 0.7f)
			point.Scale = scale - 0.07f;
	}

	if (ShowWays && mcRacePoint::GetCount() > 1 && NumOpponents > 0) {
		int step;
		if (NumLaps > 1 && WayTime >= mcRacePoint::GetCount() * 60) {
			WayTime = 0;
			step = 0;
		} else if (NumLaps <= 1 && WayTime >= (mcRacePoint::GetCount() - 1) * 60) {
			WayTime = 0;
			step = 0;
		} else {
			step = WayTime / 60;
		}
		mcRaceWay &way = Ways[step];
		for (i = 0; i < way.NumSteps; i++) {
			gfxRenderState::SetTexture(DotTexture);
			int width = DotTexture->Width;
			int height = DotTexture->Height;
			int node = way.Steps[i].Node;
			if (node < RAILNETWORK->NumRoads) {
				const Vector2 &road = RAILNETWORK->GetRoad(node)->Center;
				position = road;
				int index = FindPoint(position);
				if (index >= 0) {
					const Vector2 &screen = Points[index].ScreenPosition;
					int x = (int)screen.x - width / 2;
					int y = (int)screen.y - height / 2;
					gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, PackColor(255, 253, 0, alpha), 0, 0, 0.0f);
				} else {
					DrawIcon(position, width, height);
				}
			} else {
				aiShortcut *shortcut = Race->GetPathFindingShortcut(node - RAILNETWORK->NumRoads);
				for (int l = 0; l < shortcut->NumPoints; l++)
					DrawIcon(shortcut->Points[l].Position, width, height);
			}
		}
		WayTime++;
	}

	gfxRenderState::SetTexture(BorderTexture);
	gfxDrawRect(ZoomLeft - 6, ZoomTop - 6, ZoomLeft + ZoomSize + 10, ZoomTop + ZoomSize + 10, 0, 128, 128, 0, mapColor, 0, 0, 0.0f);
}

// 0x00411A70
void mcRaceEditor::DrawCursor()
{
	mcRaceEditorMenu *menu = Menu;
	int x = menu->Mouse->GetX();
	int y = menu->Mouse->GetY();
	if (State == STATE_MAP && x > MapLeft && x < MapRight && y > MapTop && y < MapBottom)
		return;
	gfxTexture *texture = CursorTexture;
	if (texture) {
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZTestEnable(false);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetColorWrite(true, false);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
		gfxRenderState::SetTexture(texture);
		Vector4 color;
		color = SecondColor;
		int width = texture->Width;
		int height = texture->Height;
		gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, PackColor(color.x, color.y, color.z, 1.0f), 0, 0, 0.0f);
	}
}


// 0x00411B80
int mcRaceEditor::FindWay(int way, int numTargets, const int *targets, int from, const int *done)
{
	int result = 0;
	int count = RAILNETWORK->NumRoads + Race->NumPathFindingShortcuts;
#line 4597
	mcRaceStep *steps = NEW mcRaceStep[count];
	int start = Points[from].Intersection;
	steps[start].Node = start;
	steps[start].Active = true;
	steps[start].Previous = -1;
	steps[start].Length = -1.0f;
	Unknown2C8 = false;
	int current = start;
	do {
		StepFrom(current, steps);
		steps[current].Active = false;
		for (int i = 0; i < numTargets; i++) {
			if (done[i] == 0 && steps[Points[targets[i]].Intersection].Active) {
				result = i;
				Unknown2C8 = true;
			}
		}
		float nearest = -1.0f;
		for (int j = 0; j < count; j++) {
			if (steps[j].Active) {
				float length = steps[j].Length;
				if (length < nearest || nearest == -1.0f) {
					nearest = length;
					current = j;
				}
			}
		}
	} while (!Unknown2C8);

	int index = Points[targets[result]].Intersection;
	int last = steps[index].Previous;
	unsigned short numSteps = 1;
	while (last >= 0) {
		last = steps[last].Previous;
		numSteps++;
	}
	Ways[way].Create(numSteps);
	Ways[way].NumSteps = numSteps;
	index = Points[targets[result]].Intersection;
	for (int k = numSteps - 1; k >= 0; k--) {
		mcRaceStep &step = Ways[way].Steps[k];
		step.Node = steps[index].Node;
		step.Previous = steps[index].Previous;
		step.Length = steps[index].Length;
		step.Active = steps[index].Active;
		index = steps[index].Previous;
	}
	delete[] steps;
	return result;
}


// 0x00411EC0
void mcRaceEditor::SaveRace(const mcEditorRace &race)
{
	char path[128];
	GetUserdataFolder(path, sizeof(path));
	char name[256];
	switch (EditorCity) {
	case mcRaceConfig::CITY_LA:
		formatf(name, sizeof(name), "%s/%sLA%d", path, Options.PlayerName, EditorRaceIndex);
		break;
	case mcRaceConfig::CITY_PARIS:
		formatf(name, sizeof(name), "%s/%sParis%d", path, Options.PlayerName, EditorRaceIndex);
		break;
	case mcRaceConfig::CITY_TOKYO:
		formatf(name, sizeof(name), "%s/%sTokyo%d", path, Options.PlayerName, EditorRaceIndex);
		break;
	default:
		return;
	}
	Stream *stream = ASSETP->Create(name, "red", false);
	if (stream) {
		datBinTokenizer tokenizer;
		tokenizer.Init("myRace", stream);
		stream->Write(&race, sizeof(race));
		stream->Close();
	}
}

// Drives the race.
// 0x00411FB0
void mcRaceEditor::TestRace()
{
	mcRaceEditorMenu *menu = Menu;
	PROGRESSMGR->ResetState();
	NextRace.Unknown038 = EditorRaceIndex;
	NextRace.Unknown039 = true;
	NextRace.SetRaceName("");
	NextRace.Unknown158 = true;
	NextRace.City = EditorCity;
	NextRace.TimeOfDay = EditorRace.TimeOfDay;
	NextRace.Weather = EditorRace.Weather;
	NextRace.AmbientDensity = EditorRace.AmbientDensity;
	NextRace.PedestrianDensity = EditorRace.PedestrianDensity;
	if (mcRacePoint::GetCount() > 1)
		NextRace.RaceType = EditorRace.RaceType;
	else
		NextRace.RaceType = 0;
	GameMode = MODE_1;
	NextRace.NumPlayers = 1;
	NextRace.NumViews = 1;
	NextRace.Layout = 0;
	int car = menu->TestCar->GetSelectedItem().Option->Value;
	NextRace.Players[0].Car = car;
	NextRace.Players[0].PaintedCar = car;
	NextRace.WeaponMode = 0;
	NextRace.NumDrops = 0;
	NextRace.Unknown02C = false;
	NextRace.TimeLimit = 0;
	NextRace.Players[0].View = 0;
	NextRace.Players[0].Controller = 0;
	NextRace.Players[0].Unknown18 = 0;
	GAMESTATE->Post(mcGameStateBase::REQUEST_RESTART);
}

// The largest window with 4 to 3 that fits, or 80 % of it on a large screen.
// 0x004120C0
void mcRaceEditor::SetWindow()
{
	int screenWidth = gfxPipeline::m_iWidth;
	int screenHeight = gfxPipeline::m_iHeight;
	int width, height;
	int offset = 0;
	if (screenWidth * 3 < screenHeight * 4) {
		width = screenWidth;
		height = screenWidth * 3 / 4;
	} else {
		height = screenHeight;
		width = screenHeight * 4 / 3;
	}
	if (screenWidth >= 800 && screenHeight >= 600) {
		width = (int)(width * 0.8f);
		height = (int)(height * 0.8f);
		offset = 32;
	}
	SetResolution(640, 480);
	SetWindowSize(width, height);
	SetWindowPosition((screenWidth - width) / 2, (screenHeight - height) / 2 + offset);
	mcRaceEditorMenu *menu = Menu;
	menu->Mouse->SetOrigin(WindowX, WindowY);
	menu->Mouse->SetScale((float)Width / WindowWidth, (float)Height / WindowHeight);
}

// 0x004121E0
void mcRaceEditor::SetPath()
{
	formatf(Path, sizeof(Path), "tune/ui/%s/%s", GetResolutionName(), LanguageCodes[LanguageID]);
}

// 0x00412210
void mcRaceEditor::CreateRenderTarget()
{
	int width = GetTextureSize(Width);
	int height = GetTextureSize(Height);
	RenderTarget = gfxCreateRenderTarget(width, height, 5, 0);
	RenderTarget->SetTexEnv(RenderTarget->TexEnv | 0x40000);
	if (width > gfxPipeline::m_iWidth || height > gfxPipeline::m_iHeight)
		DepthTarget = gfxCreateRenderTarget(width, height, 20, 0);
}

// 0x004122B0
mcRaceEditor::mcRaceEditor()
{
	Unknown4CC = 0;
	RaceEditorOpen = true;
	NumPoints = 0;
	Points = 0;
	MapTexture = 0;
	Unknown49C = false;
	Ways = 0;
	ShowWays = false;
	Dialog = 1;
	State = STATE_MAP;
	Page = 1;
	TimeOfDay = 1;
	Weather = 0;
	RaceType = 7;
	Timer = 0;
	// There are only MaxOpponents. The last two are Unknown2BC and PedestrianDensity, which are set below.
	for (int i = 0; i < 8; i++)
		OpponentCars[i] = 0;
	Unknown2BC = 0;
	NumOpponents = 4;
	NumLaps = 1;
	CurrentOpponent = 1;
	PedestrianDensity = 0;
	AmbientDensity = 0;
	Unknown498 = 0;
	HasTextures = false;
	HasMenu = false;
	MenuItem = 0;
	ErrorItem = 0;
	DialogItem = 2;
	MapAlpha = 1;
	PointAlpha = 1;
	HelpAlpha = 0;
	MenuAlpha = 0;
	CursorAlpha = 0;
	DialogAlpha = 0;
	ErrorAlpha = 0;
	MapRight = 0.0f;
	MapBottom = 0.0f;
	MapLeft = (float)gfxPipeline::m_iWidth;
	MapTop = (float)gfxPipeline::m_iHeight;
	CheckpointTexture = 0;
	DotTexture = 0;
	CursorTexture = 0;
	SelectTexture = 0;
	BorderTexture = 0;
	ArrowUpTexture = 0;
	ArrowDownTexture = 0;
	CommandColor.Set(0.74f, 0.74f, 0.8f, 1.0f);
	SecondColor.Set(0.22f, 0.44f, 0.49f, 1.0f);
	CheckpointColor.Set(0.55f, 0.64f, 0.87f, 0.37f);
	MapOffsetLA.Set(0.0f, 20.0f);
	MapOffsetParis.Set(0.0f, 40.0f);
	MapOffsetTokyo.Set(20.0f, 36.0f);
	strcpy(RaceName, "Initial");
	Message = 0;
	ZoomLeft = 365;
	ZoomTop = 70;
	ZoomSize = 125;
	Zoom = 3.0f;
	MenuLeft = 355;
	MenuTop = 65;
	MenuWidth = 150;
	MenuHeight = 210;
	MenuScale = 0.9f;
	HelpLeft = 265;
	HelpTop = 115;
	SelectIconScale = 0.5f;
	SetPath();
	SetName("Parameters");
	Sound = 0;
	FloatSound = 0;
	MoveSound = 0;
	FlyInSound = 0;
	Race = 0;
	WindowX = 0;
	WindowY = 0;
	RenderTarget = 0;
	DepthTarget = 0;
	WindowWidth = 640;
	WindowHeight = 480;
	Width = 640;
	Height = 480;
}

// 0x00412570
const char *mcRaceEditor::GetClassName()
{
	return "mcRaceEditor";
}

// 0x00412580
mcRaceEditor *mcRaceEditor::Create()
{
#line 1084
	Instance = NEW mcRaceEditor;
	return Instance;
}


// 0x004125B0
void mcRaceEditor::FindWays()
{
	if (NumOpponents && mcRacePoint::GetCount() > 1) {
		delete[] Ways;
		if (NumLaps > 1) {
			int count = mcRacePoint::GetCount();
#line 2277
			Ways = NEW mcRaceWay[count];
		} else {
			int count = mcRacePoint::GetCount() - 1;
#line 2279
			Ways = NEW mcRaceWay[count];
		}
		int from = 0;
		if (RaceType != 7 && RaceType != 8 && RaceType != 9) {
			int targets[MaxCheckpoints];
			int done[MaxCheckpoints];
			int count = mcRacePoint::GetCount() - 2;
			for (int i = 0; i < mcRacePoint::GetCount() - 1; i++) {
				done[i] = 0;
				targets[i] = FUN_0040dfe0(i + 1);
			}
			int current = FUN_0040dfe0(0);
			int way;
			for (way = 0; way < count; way++) {
				int found = FindWay(way, count, targets, current, done);
				current = targets[found];
				done[found] = 1;
			}
			done[0] = 0;
			{
				int target = FUN_0040dfe0(mcRacePoint::GetCount() - 1);
				FindWay(way, 1, &target, current, done);
			}
		} else {
			int targets[MaxCheckpoints];
			int done[MaxCheckpoints];
			for (int i = 0; i < mcRacePoint::GetCount() - 1; i++) {
				done[i] = 0;
				targets[i] = FUN_0040dfe0(i + 1);
			}
			int checkpoint;
			for (checkpoint = 0; checkpoint < mcRacePoint::GetCount(); checkpoint++) {
				for (int index = 0; index < NumPoints; index++) {
					if (Points[index].Checkpoint == checkpoint) {
						if (checkpoint)
							FindWay(checkpoint - 1, 1, &index, from, done);
						from = index;
						break;
					}
				}
			}
			if (NumLaps > 1) {
				for (int index = 0; index < NumPoints; index++) {
					if (Points[index].Checkpoint == 0) {
						if (checkpoint)
							FindWay(checkpoint - 1, 1, &index, from, done);
						break;
					}
				}
			}
		}
	}
}


// 0x00412870
void mcRaceEditor::MoveCheckpoint(short step)
{
	mcRacePoint &point = Points[CurrentPoint];
	short checkpoint = point.Checkpoint;
	short next = checkpoint + step;
	if (checkpoint >= 0) {
		if (next >= 0 && step < 0) {
			for (int i = 0; i < NumPoints; i++) {
				mcRacePoint &other = Points[i];
				if (other.Checkpoint == next) {
					other.Checkpoint++;
					other.Scale = 4.0f;
					Checkpoints[other.Checkpoint] = i;
				}
			}
			point.Checkpoint = next;
			point.Scale = 4.0f;
			Checkpoints[next] = CurrentPoint;
		} else if (next < mcRacePoint::GetCount() && step > 0) {
			for (int i = 0; i < NumPoints; i++) {
				mcRacePoint &other = Points[i];
				if (other.Checkpoint == next) {
					other.Checkpoint--;
					other.Scale = 4.0f;
					Checkpoints[other.Checkpoint] = i;
				}
			}
			point.Checkpoint = next;
			point.Scale = 4.0f;
			Checkpoints[next] = CurrentPoint;
		}
	}
	if (ShowWays)
		FindWays();
}

// Makes the current point a checkpoint, the last one, or no longer one.
// 0x004129A0
void mcRaceEditor::ToggleCheckpoint()
{
	mcRacePoint &point = Points[CurrentPoint];
	if (point.Checkpoint >= 0) {
		int checkpoint = point.Checkpoint;
		point.Checkpoint = -1;
		Checkpoints[checkpoint] = -1;
		for (int i = checkpoint + 1; i < mcRacePoint::GetCount(); i++) {
			Checkpoints[i - 1] = Checkpoints[i];
			mcRacePoint &next = Points[Checkpoints[i - 1]];
			next.Checkpoint--;
		}
		mcRacePoint::AddCount(-1);
	} else {
		if (mcRacePoint::GetCount() == MaxCheckpoints) {
			Dialog = STATE_MESSAGE;
			PreviousState = State;
			State = STATE_DIALOG;
			Message = STRINGTABLE.Get("RE_MAX_CHECKPOINTS_ERROR")->Text;
			return;
		}
		point.Checkpoint = mcRacePoint::GetCount();
		Checkpoints[mcRacePoint::GetCount()] = CurrentPoint;
		mcRacePoint::AddCount(1);
		point.AddTime(15);
	}
	Sound->SetSound("ui:down");
	Sound->Play();
	if (ShowWays)
		FindWays();
}

// 0x00412AD0
void mcRaceEditor::DrawPicture()
{
	mcRaceEditorMenu *menu = Menu;
	menu->Smoke->DrawIfUpdated();
	DrawMap();
	DrawPoints();
	DrawInfo();
	DrawHelp();
	menu->Perimeter->DrawIfUpdated();
	DrawMenu();
	DrawButtons();
	menu->Keyboard->DrawIfUpdated();
	menu->TextMenu->DrawIfUpdated();
	menu->RaceMenu->DrawIfUpdated();
	menu->CarVehicles->DrawIfUpdated();
	menu->CarMenu->DrawIfUpdated();
	menu->CarHeading->DrawIfUpdated();
	DrawDialog();
	DrawError();
	if (State == STATE_SAVING)
		DrawMemcardWarning();
	DrawCursor();
}

// 0x00412B70
aiPathGraph *mcRaceEditor::FUN_00412b70(int &count)
{
	unsigned short i = 0;
	if (!NumOpponents)
		return 0;
	int roads[1028];
	int shortcuts[1028];
	memset(shortcuts, -1, sizeof(shortcuts));
	if (!Ways)
		FindWays();
	int numWays = NumLaps > 1 ? mcRacePoint::GetCount() : mcRacePoint::GetCount() - 1;
	for (; i < numWays; i++) {
		// A way begins where the one before it ends.
		for (unsigned short j = i != 0; j < Ways[i].NumSteps; j++) {
			int node = Ways[i].Steps[j].Node;
			if (node < RAILNETWORK->NumRoads) {
				if (RAILNETWORK->GetRoad(node)->Type == aiRoad::TYPE_INTERSECTION) {
					roads[count] = node;
					count++;
				}
			} else {
				shortcuts[count - 1] = node - RAILNETWORK->NumRoads;
			}
		}
	}
#line 4821
	aiPathGraph *graph = NEW aiPathGraph(count + 2);
	graph->Clear(count);
	aiPathPoint point;
	for (unsigned short k = 0; k < count; k++) {
		const aiRoad *road = RAILNETWORK->GetRoad(roads[k]);
		if (Points[FindPoint(road->Center)].Checkpoint >= 0)
			point.Unknown02 = true;
		else
			point.Unknown02 = false;
		point.Road = roads[k];
		point.Speed = -1.0f;
		point.Unknown08 = -1.0f;
		if (k != count - 1) {
			point.NumEdges = 1;
			point.Edges[0].Probability = 1.0f;
			int shortcut = shortcuts[k];
			point.Edges[0].Shortcut = shortcut;
			if (shortcut <= -1)
				point.Edges[0].Shortcut = 0xffff;
			point.Edges[0].Point = k + 1;
		} else if (NumLaps > 1) {
			point.NumEdges = 1;
			point.Edges[0].Probability = 1.0f;
			int shortcut = shortcuts[k];
			point.Edges[0].Shortcut = shortcut;
			if (shortcut <= -1)
				point.Edges[0].Shortcut = 0xffff;
			point.Edges[0].Point = 0;
		}
		graph->SetPoint(k, point);
	}
	return graph;
}


// 0x00412DD0
void mcRaceEditor::WriteRaceFiles()
{
	if (mcRacePoint::GetCount() <= 1)
		return;
	char text[256];
	formatf(text, sizeof(text), "T:/mc2/assets/tune/race/%s/myRaceFile", CityNames[EditorCity]);
	Stream *stream = ASSETP->Create(text, "rac", false);
	if (!stream)
		return;
	datTokenizer tokenizer("myRace", stream);
	int count = 0;
	aiPathGraph *graph;
	Vector2 direction;
	if (NumOpponents > 0) {
		graph = FUN_00412b70(count);
		const aiPathPoint *points = graph->Points;
		aiRoad *first = RAILNETWORK->GetRoad(points[0].Road);
		aiRoad *second = RAILNETWORK->GetRoad(points[1].Road);
		direction.Set(second->Center);
		direction.Subtract(first->Center);
		direction.Normalize();
		direction.Scale(10.0f);
	} else {
		graph = 0;
		direction.Set(0.0f, 0.0f);
	}

	tokenizer.Put("RaceType ", 0);
	tokenizer.Put(RaceTypeNames[RaceType], 0);
	tokenizer.Put("\n", 0);
	tokenizer.Put("RaceStartTime 0.000000\n", 0);
	tokenizer.Put("NumOfLaps ", 0);
	tokenizer.Put(NumLaps);
	tokenizer.Put("\n", 0);
	tokenizer.Put("RaceDensity ", 0);
	formatf(text, sizeof(text), "%d\t%d\n", AmbientDensity, PedestrianDensity);
	tokenizer.Put(text, 0);
	tokenizer.Put("RacePreAudio 0 0 0 0 0 0\n", 0);
	tokenizer.Put("CountDownLength 3.000000\n", 0);
	tokenizer.Put("NumShortcut ", 0);
	tokenizer.Put(Race->NumPathFindingShortcuts);
	for (int i = 0; i < Race->NumPathFindingShortcuts; i++) {
		tokenizer.Put("\nShortcut\n{", 0);
		tokenizer.Put("\n\tSourceIntersection ", 0);
		tokenizer.Put(Race->GetPathFindingShortcut(i)->SourceIntersection);
		tokenizer.Put("\n\tDestinationIntersection ", 0);
		tokenizer.Put(Race->GetPathFindingShortcut(i)->DestinationIntersection);
		tokenizer.Put("\n\tnumShortcutNodes ", 0);
		tokenizer.Put(Race->GetPathFindingShortcut(i)->NumPoints);
		for (int j = 0; j < Race->GetPathFindingShortcut(i)->NumPoints; j++) {
			const aiShortcutPoint &point = Race->GetPathFindingShortcut(i)->Points[j];
			char line[256];
			formatf(line, sizeof(line), "\n\t%.6f 0.000000 %.6f %.6f 0 -1.00000", point.Position.x, point.Position.y, point.Radius);
			tokenizer.Put(line, 0);
		}
		tokenizer.Put("\n}\n\n", 0);
	}

	tokenizer.Put("PlayerPosDir ", 0);
	const Vector3 &start = Points[FUN_0040dfe0(0)].Position;
	Vector2 position;
	position.Set(start.x, start.z);
	formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\t", position.x, position.y);
	tokenizer.Put(text, 0);
	formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\n", direction.x, direction.y);
	tokenizer.Put(text, 0);
	tokenizer.Put("numCheckpoints ", 0);
	formatf(text, sizeof(text), "%d", mcRacePoint::GetCount());
	tokenizer.Put(text, 0);
	tokenizer.Put("\n\n", 0);
	for (int k = 0; k < mcRacePoint::GetCount(); k++) {
		const mcRacePoint &point = Points[FUN_0040dfe0(k)];
		tokenizer.Put("Checkpoint ", 0);
		Vector3 checkpoint;
		checkpoint.Set(point.Position);
		float unknown2C, radius;
		if (point.Placed) {
			unknown2C = 8.0f;
			radius = 10.0f;
		} else {
			radius = RAILNETWORK->GetRoad(point.Intersection)->LeftRadius;
			unknown2C = radius * 1.3f;
		}
		tokenizer.Put(checkpoint);
		tokenizer.Put(" ", 0);
		tokenizer.Put(unknown2C);
		tokenizer.Put(" ", 0);
		tokenizer.Put(radius);
		tokenizer.Put(" ", 0);
		tokenizer.Put(300.0f);
		tokenizer.Put(" ", 0);
		tokenizer.Put(point.Time);
		tokenizer.Put("\n", 0);
	}

	// Beside each other. The opponents start next to the player.
	Vector2 side(direction.y, direction.x);
	tokenizer.Put("numOpponents ", 0);
	formatf(text, sizeof(text), "%d\n\n", NumOpponents);
	tokenizer.Put(text, 0);
	for (int opponent = 0; opponent < NumOpponents; opponent++) {
		position.x += side.x;
		position.y += side.y;
		tokenizer.Put("Opponent\n{\n", 0);
		tokenizer.Put("\tCarType ", 0);
		formatf(text, sizeof(text), "%s\n", CarNames[OpponentCars[opponent]]);
		tokenizer.Put(text, 0);
		tokenizer.Put("\tPosDir ", 0);
		formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\t", position.x, position.y);
		tokenizer.Put(text, 0);
		formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\n", direction.x, direction.y);
		tokenizer.Put(text, 0);
		tokenizer.Put("\tDisabledAtStart 0\n", 0);
		tokenizer.Put("\tRemoveAtEnd 0\n", 0);
		tokenizer.Put("\tRespawnCop 0\n", 0);
		tokenizer.Put("\tCopBehaveRam 1\n", 0);
		tokenizer.Put("\tCopBehaveNudge 1\n", 0);
		tokenizer.Put("\tCopBehaveBlock 1\n", 0);
		tokenizer.Put("\tCopBehaveAlongside 1\n", 0);
		tokenizer.Put("\tAttackPlayersOnly 0\n", 0);
		mcUnlocking &progress = PROGRESSMGR->Progress;
		bool slipstream = progress.IsSlipstreamUnlocked(true);
		bool burnout = progress.IsBurnoutUnlocked(true);
		int numPersonality = 0;
		if (slipstream)
			numPersonality++;
		if (burnout)
			numPersonality++;
		if (numPersonality) {
			tokenizer.Put("\tnumPersonality ", 0);
			tokenizer.Put(numPersonality);
			tokenizer.Put("\n", 0);
			tokenizer.Put("\tPersonality\n", 0);
			tokenizer.Put("\t{\n", 0);
			if (slipstream)
				tokenizer.Put("\t\tUseSST -5\n", 0);
			if (burnout)
				tokenizer.Put("\t\tUseBurnoutStart -1\n", 0);
			tokenizer.Put("\t}\n", 0);
		}
		tokenizer.Put("\tRoute\n", 0);
		tokenizer.Put("\t{\n", 0);
		tokenizer.Put("\t\tRedoStartCutOnLap 0\n", 0);
		tokenizer.Put("\t\tNumOfLaps ", 0);
		tokenizer.Put(NumLaps);
		tokenizer.Put("\n", 0);
		if (graph) {
			tokenizer.Put("\t\tnumWaypoints ", 0);
			tokenizer.Put(count);
			tokenizer.Put("\n", 0);
			for (int j = 0; j < count; j++) {
				tokenizer.Put("\t\tWaypoint ", 0);
				const aiPathPoint &point = graph->Points[j];
				tokenizer.Put(point.Road);
				tokenizer.Put(point.Unknown02);
				tokenizer.Put(point.Speed);
				tokenizer.Put(-1.0f);
				tokenizer.Put("\n", 0);
			}
			tokenizer.Put("\n", 0);
			tokenizer.Put("\t\tnumEdges ", 0);
			int numEdges = count - 1;
			tokenizer.Put(numEdges);
			tokenizer.Put("\n", 0);
			for (int edge = 0; edge < numEdges; edge++) {
				tokenizer.Put("\t\tedge ", 0);
				const aiPathPoint &point = graph->Points[edge];
				tokenizer.Put(edge);
				tokenizer.Put(point.Edges[0].Point);
				tokenizer.Put(point.Edges[0].Probability);
				unsigned short shortcut = point.Edges[0].Shortcut;
				tokenizer.Put(shortcut < 65000 ? shortcut : -1);
				tokenizer.Put("\n", 0);
			}
		}
		tokenizer.Put("\t}\n", 0);
		tokenizer.Put("}\n", 0);
	}
	tokenizer.Put("NumTriggers 0\n", 0);
	stream->Close();
	delete graph;

	formatf(text, sizeof(text), "T:/mc2/assets/tune/race/%s/myRaceFile", CityNames[EditorCity]);
	Stream *infoStream = ASSETP->Create(text, "rinf", false);
	if (!infoStream)
		return;
	datTokenizer info("myRace", infoStream);
	info.Put("City ", 0);
	info.Put(CityNames[EditorCity], 0);
	info.Put("\n", 0);
	info.Put("Time ", 0);
	info.Put(TimeOfDayNames[TimeOfDay], 0);
	info.Put("\n", 0);
	info.Put("Weather ", 0);
	info.Put(WeatherNames[Weather], 0);
	info.Put("\n", 0);
	info.Put("RaceType ", 0);
	info.Put(RaceTypeNames[RaceType], 0);
	info.Put("\n", 0);
	infoStream->Close();
}

// Makes the race the one that is edited.
// 0x00413A20
void mcRaceEditor::SetRace(const mcEditorRace &race)
{
	TimeOfDay = race.TimeOfDay;
	Weather = race.Weather;
	RaceType = race.RaceType;
	Timer = race.RaceType >= 7 ? race.RaceType - 7 : race.RaceType - 4;
	NumOpponents = race.NumOpponents == mcEditorRaces::NOT_SET ? 4 : race.NumOpponents;
	NumLaps = race.NumLaps;
	for (int i = 0; i < NumOpponents; i++)
		OpponentCars[i] = race.OpponentCars[i];
	PedestrianDensity = race.PedestrianDensity;
	AmbientDensity = race.AmbientDensity;
	if (race.NumCheckpoints && race.NumCheckpoints != mcEditorRaces::NOT_SET) {
		int numRoads = RAILNETWORK->NumRoads;
		mcRacePoint::SetCount(race.NumCheckpoints);
		for (int i = 0; i < mcRacePoint::GetCount(); i++) {
			int index = race.Checkpoints[i];
			if (index >= numRoads)
				index -= numRoads;
			else
				index = FindPoint(RAILNETWORK->GetRoad(index)->Center);
			mcRacePoint &point = Points[index];
			Checkpoints[i] = index;
			point.AddTime(race.Times[i]);
			point.Checkpoint = i;
			if (point.Selected)
				point.Selected = false;
			if (i == 0) {
				point.ToggleSelected();
				CurrentPoint = index;
			}
			Cursor.Set(Points[CurrentPoint].ScreenPosition);
		}
		FindWays();
	}
}

// Takes the race from the menus and the checkpoints and writes its files.
// 0x00413BC0
bool mcRaceEditor::StoreRace()
{
	mcRaceEditorMenu *menu = Menu;
	mcEditorRace &race = EditorRaces.Races[EditorRaceIndex];
	TimeOfDay = menu->TimeOfDay->GetSelectedItem().Option->Value;
	Weather = menu->Weather->GetSelectedItem().Option->Value;
	Timer = menu->Timer->GetSelectedItem().Option->Value;
	RaceType = menu->RaceType->GetSelectedItem().Option->Value + Timer;
	NumOpponents = menu->NumOpponents->GetSelectedItem().Option->Value;
	NumLaps = menu->NumLaps->GetSelectedItem().Option->Value;
	if (menu->RaceType->GetSelectedItem().Option->Value == 4)
		NumLaps = 1;
	// There is a menu for the cars of two opponents. The others have the same ones, in turn.
	int group = 0;
	for (int i = 0; i < NumOpponents; i++) {
		OpponentCars[i] = menu->OpponentCars[group]->GetSelectedItem().Option->Value;
		group = !group;
	}
	AmbientDensity = menu->AmbientDensity->Selected;
	PedestrianDensity = menu->PedestrianDensity->GetSelectedItem().Option->Value;

	EditorRaces.Cities = mcEditorRaces::NumCities;
	EditorRaces.RaceSize = sizeof(mcEditorRace);
	EditorRaces.Initialized = true;
	race.City = EditorCity;
	race.TimeOfDay = TimeOfDay;
	race.Weather = Weather;
	race.RaceType = RaceType;
	race.NumOpponents = NumOpponents;
	race.NumLaps = NumLaps;
	for (int j = 0; j < MaxOpponents; j++) {
		if (j < NumOpponents)
			race.OpponentCars[j] = OpponentCars[j];
		else
			race.OpponentCars[j] = 0xff;
	}
	race.AmbientDensity = AmbientDensity;
	race.PedestrianDensity = PedestrianDensity;
	race.NumCheckpoints = mcRacePoint::GetCount();
	int k;
	for (k = 0; k < mcRacePoint::GetCount(); k++) {
		mcRacePoint &point = Points[Checkpoints[k]];
		race.Checkpoints[k] = point.Intersection;
		race.Times[k] = point.Time;
	}
	for (; k < MaxCheckpoints; k++) {
		race.Checkpoints[k] = 0;
		race.Times[k] = 0xff;
	}
	EditorRace = race;
	WriteRaceFiles();
	SaveRace(race);
	return false;
}

// Draws the picture of the editor and shows it on the screen.
// 0x00413E20
void mcRaceEditor::DrawWindow()
{
	gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
	gfxPipeline::SetRenderTarget(RenderTarget, DepthTarget, 0);
	gfxPipeline::SetViewport(gfxPipeline::VP);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxPipeline::Clear(gfxPipeline::CLEAR_COLOR, 0xff000000, 1.0f, 0);
	DrawPicture();
	gfxPipeline::SetRenderTarget(0, 0, 0);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetTexture(RenderTarget);
	gfxDrawRect(WindowX, WindowY, WindowX + WindowWidth, WindowY + WindowHeight, 0, 0, Width, Height, 0xffffffff, 1, 0, 0.0f);
	gfxRenderState::SetBlendSet(blendSet, 0x80);
}

// 0x00413EF0
mcRaceEditor::~mcRaceEditor()
{
	RaceEditorOpen = false;
	delete[] Points;
	delete[] Ways;
	Ways = 0;
	FreeTextures();
	if (RAILNETWORK && OwnsRailNetwork) {
		delete RAILNETWORK;
		OwnsRailNetwork = false;
	}
	delete[] Nodes;
	Nodes = 0;
	if (HasMenu) {
		Menu = 0;
		Base = 0;
		HasMenu = false;
		txtFreeFontTex(Font);
		txtFreeFontTex(SmallFont);
	}
	delete Sound;
	delete FloatSound;
	delete MoveSound;
	delete FlyInSound;
	delete Race;
	if (RenderTarget)
		gfxReleaseTexture(RenderTarget);
	if (DepthTarget)
		gfxReleaseTexture(DepthTarget);
}

// 0x004140B0
void mcRaceEditor::LoadRace()
{
	SetRace(EditorRace);
}

// 0x004140C0
void mcRaceEditor::FUN_004140c0()
{
	CreatePoints();
	LoadRace();
}

// 5 to 15 checkpoints at any intersections.
// 0x004140D0
void mcRaceEditor::SetRandomRace()
{
	Random.SetSeed(datTimeManager::GetFrameCount());
	Points[CurrentPoint].ToggleSelected();
	ClearRace();
	int count = irand() % 11 + 5;
	for (int i = 0; i < count; i++) {
		int index = irand() % NumPoints;
		mcRacePoint *point = &Points[index];
		while (point->Checkpoint != -1 || point->Placed && NumOpponents > 0) {
			index = irand() % NumPoints;
			point = &Points[index];
		}
		if (i == 0) {
			point->ToggleSelected();
			CurrentPoint = index;
			Cursor.Set(point->ScreenPosition);
		}
		point->Checkpoint = mcRacePoint::GetCount();
		Checkpoints[mcRacePoint::GetCount()] = index;
		mcRacePoint::AddCount(1);
	}
	if (ShowWays)
		FindWays();
}

// Takes the value of the menu that is open.
// 0x00414210
void mcRaceEditor::ReadMenu()
{
	mcRaceEditorMenu *menu = Menu;
	datRef<Group> group = menu->FlowControl->CurrentGroup;
	if (group == menu->TimeOfDay) {
		TimeOfDay = menu->TimeOfDay->GetSelectedItem().Option->Value;
	} else if (group == menu->Weather) {
		Weather = menu->Weather->GetSelectedItem().Option->Value;
	} else if (group == menu->Timer) {
		Timer = menu->Timer->GetSelectedItem().Option->Value;
		RaceType = menu->RaceType->GetSelectedItem().Option->Value + Timer;
	} else if (group == menu->RaceType) {
		int type = menu->RaceType->GetSelectedItem().Option->Value + Timer;
		if (type != RaceType) {
			RaceType = type;
			if (ShowWays)
				FindWays();
		}
	} else if (group == menu->AmbientDensity) {
		AmbientDensity = menu->AmbientDensity->Selected;
	} else if (group == menu->PedestrianDensity) {
		PedestrianDensity = menu->PedestrianDensity->GetSelectedItem().Option->Value;
	} else if (group == menu->NumLaps) {
		NumLaps = menu->NumLaps->GetSelectedItem().Option->Value;
		if (ShowWays)
			FindWays();
	} else if (group == menu->NumOpponents) {
		NumOpponents = menu->NumOpponents->GetSelectedItem().Option->Value;
	} else if (group == menu->Opponent) {
		CurrentOpponent = menu->Opponent->Selected;
	} else if (group == menu->OpponentCars[CurrentOpponent]) {
		OpponentCars[CurrentOpponent] = menu->OpponentCars[CurrentOpponent]->GetSelectedItem().Option->Value;
	}
}

// Our name. The commands that DrawMenu shows, and the pages that some of them open.
// 0x004143B0
void mcRaceEditor::UpdateMenu()
{
	mcRaceEditorMenu *menu = Menu;
	int x = menu->Mouse->GetX();
	int y = menu->Mouse->GetY();
	int item = FindClickedMenuItem(x, y);
	if (item >= 0) {
		MenuItem = item;
		return;
	}
	unsigned int pressed = ioPad::GetPad(0).GetPressed();
	if (!menu->CarMenu->IsIdle() || !menu->RaceMenu->IsIdle())
		return;

	if (Page == 1) {
		if (pressed & ioPad::CIRCLE || pressed & ioPad::START || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(x, y, 11)) {
			PreviousState = State;
			State = STATE_MAP;
			menu->Input->SetActive(false);
			Sound->SetSound("ui:screen_dissolve");
			Sound->Play();
		} else if (menu->MapInput->IsKeyPressed(uiInput::Up) || ioMouse::GetWheel() > 0) {
			Sound->SetSound("ui:left");
			Sound->Play();
			MenuItem--;
			if (MenuItem < 0)
				MenuItem = 5;
		} else if (menu->MapInput->IsKeyPressed(uiInput::Down) || ioMouse::GetWheel() < 0) {
			Sound->SetSound("ui:left");
			Sound->Play();
			MenuItem++;
			if (MenuItem > 5)
				MenuItem = 0;
		} else if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(x, y, 10)) {
			Sound->SetSound("ui:accept");
			Sound->Play();
			switch (MenuItem) {
			case 0:
				Page = 2;
				break;
			case 1:
				Page = 3;
				break;
			case 2:
				if (HasDefaultName()) {
					Page = 6;
					OpenDialog(DIALOG_RENAME);
				} else if (!menu->RaceMenu->IsSliding()) {
					Page = 6;
					if (!menu->RaceInput->IsActive()) {
						menu->RaceInput->SetActive(true);
						menu->RaceInput->Reset();
					}
					FlyInSound->Play();
					menu->RaceMenu->Show();
				}
				break;
			case 3:
				if (!menu->Keyboard->IsActive()) {
					menu->KeyboardInput->SetActive(true);
					menu->Keyboard->Show(false);
					menu->KeyboardInput->Reset();
					menu->MapInput->SetActive(false);
					menu->MapInput->Reset();
					menu->Keyboard->SetText(EditorRace.Name);
				}
				Unknown4CC = 0;
				Page = 7;
				break;
			case 4:
				if (!menu->CarMenu->IsSliding()) {
					Page = 4;
					if (!menu->CarInput->IsActive()) {
						menu->CarInput->SetActive(true);
						menu->CarInput->Reset();
					}
					FlyInSound->Play();
					menu->CarMenu->Show();
					menu->CarHeading->Show(false);
					menu->CarVehicles->Show();
				}
				break;
			case 5:
				Page = 5;
				OpenDialog(DIALOG_EXIT);
				break;
			}
		}
	} else if (Page == 2) {
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(x, y, 11)) {
			Page = 1;
			PreviousState = State;
			State = STATE_MAP;
			menu->Input->SetActive(false);
			Sound->SetSound("ui:screen_dissolve");
			Sound->Play();
		} else if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(x, y, 10)) {
			SetRandomRace();
		}
	} else if (Page == 3) {
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(x, y, 11)) {
			Page = 1;
			Sound->SetSound("ui:screen_dissolve");
			Sound->Play();
		} else if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(x, y, 10)) {
			ClearRace();
			Page = 1;
			PreviousState = State;
			State = STATE_MAP;
			return;                                      // retail leaves the function here, and below for page 6, on its own
		}
	} else if (Page == 6) {
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(x, y, 11)) {
			menu->RaceMenu->Hide();
			menu->RaceInput->SetActive(false);
			Page = 1;
			Sound->SetSound("ui:screen_dissolve");
			Sound->Play();
		} else if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(x, y, 10)) {
			StoreRace();
			SelectRace();
			menu->RaceMenu->Hide();
			menu->RaceInput->SetActive(false);
			ClearRace();
			LoadRace();
			SetMenus();
			Page = 1;
			PreviousState = State;
			State = STATE_MAP;
			return;
		}
	} else if (Page == 7) {
		if (menu->Keyboard->Cancelled || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
			menu->KeyboardInput->SetActive(false);
			menu->Keyboard->Hide(false);
			menu->MapInput->SetActive(true);
			menu->MapInput->Reset();
			OpenMenu();
			menu->Keyboard->SetText("");
			menu->Keyboard->ResetCursor();
			menu->Keyboard->Cancelled = false;
		} else if (menu->Keyboard->Accepted || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 10)) {
			if (RenameRace()) {
				menu->KeyboardInput->SetActive(false);
				menu->Keyboard->Hide(false);
				menu->MapInput->SetActive(true);
				menu->MapInput->Reset();
				OpenMenu();
				menu->Keyboard->Cancelled = false;
				menu->Keyboard->Accepted = false;
				menu->Keyboard->ResetCursor();
				if (Unknown4CC == 2) {
					Page = 6;
					if (!menu->RaceInput->IsActive()) {
						menu->RaceInput->SetActive(true);
						menu->RaceInput->Reset();
					}
					FlyInSound->Play();
					menu->RaceMenu->Show();
				} else if (Unknown4CC == 1) {
					StoreRace();
					if (MEMCARD->HasName()) {
						PreviousState = STATE_DIALOG;
						State = STATE_SAVING;
					} else {
						ClearRace();
						GoToFrontEnd();
					}
				}
			}
		}
	} else if (Page == 4) {
		if (menu->CarNavigator->IsIdle(false) && PROGRESSMGR->Progress.IsCarUnlocked(menu->TestCar->GetSelectedItem().Option->Value)) {
			if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(x, y, 11)) {
				menu->CarMenu->Hide();
				menu->CarHeading->Hide(false);
				menu->CarVehicles->Hide();
				menu->CarInput->SetActive(false);
				Page = 1;
				Sound->SetSound("ui:screen_dissolve");
				Sound->Play();
			} else if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(x, y, 10)) {
				StoreRace();
				TestRace();
				ClearRace();
			}
		}
	}
}

// 0x00414BD0
void mcRaceEditor::UpdateTextMenu()
{
	ReadMenu();
	mcRaceEditorMenu *menu = Menu;
	unsigned int pressed = ioPad::GetPad(0).GetPressed();
	if (menu->TextMenu->IsIdle()) {
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) ||
			IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
			PreviousState = State;
			State = STATE_MAP;
			menu->TextMenu->Hide();
			menu->FlowControl->Reset();
			Sound->SetSound("ui:screen_dissolve");
			Sound->Play();
		}
	}
}

// 0x00414C90
void mcRaceEditor::UpdateDialog()
{
	unsigned int pressed = ioPad::GetPad(0).GetPressed();
	mcRaceEditorMenu *menu = Menu;
	switch (Dialog) {
	case DIALOG_RENAME:
		if (IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 12)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = 1;
		} else if (IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 13)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = 2;
		}
		if (menu->MapInput->IsKeyPressed(uiInput::Up)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = DialogItem == 1 ? 2 : 1;
		}
		if (menu->MapInput->IsKeyPressed(uiInput::Down)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = DialogItem == 1 ? 2 : 1;
		}
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
			PreviousState = State;
			State = STATE_MAP;
			DialogItem = 2;
			Page = 1;
		}
		if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 10)) {
			if (DialogItem == 1) {
				Unknown4CC = Page == 6 ? 2 : 1;
				if (!menu->Keyboard->IsActive()) {
					menu->KeyboardInput->SetActive(true);
					menu->Keyboard->Show(false);
					menu->KeyboardInput->Reset();
					menu->MapInput->SetActive(false);
					menu->MapInput->Reset();
					menu->Keyboard->SetText(EditorRace.Name);
				}
				Page = 7;
				PreviousState = State;
				State = STATE_MENU;
			} else if (Page == 6) {
				if (!menu->RaceMenu->IsSliding()) {
					if (!menu->RaceInput->IsActive()) {
						menu->RaceInput->SetActive(true);
						menu->RaceInput->Reset();
					}
					FlyInSound->Play();
					menu->RaceMenu->Show();
				}
				State = STATE_MENU;
			} else {
				StoreRace();
				if (MEMCARD->HasName()) {
					PreviousState = STATE_DIALOG;
					State = STATE_SAVING;
				} else {
					ClearRace();
					GoToFrontEnd();
				}
			}
		}
		break;
	case DIALOG_EXIT:
		if (IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 14)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = 1;
		} else if (IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 15)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = 2;
		}
		if (menu->MapInput->IsKeyPressed(uiInput::Up)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = DialogItem == 1 ? 2 : 1;
		}
		if (menu->MapInput->IsKeyPressed(uiInput::Down)) {
			Sound->SetSound("ui:left");
			Sound->Play();
			DialogItem = DialogItem == 1 ? 2 : 1;
		}
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
			State = PreviousState;
			DialogItem = 2;
			Page = 1;
		}
		if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 10)) {
			switch (DialogItem) {
			case 1:
				if (HasDefaultName()) {
					PreviousState = STATE_DIALOG;
					OpenDialog(DIALOG_RENAME);
				} else {
					StoreRace();
					if (MEMCARD->HasName()) {
						PreviousState = STATE_DIALOG;
						State = STATE_SAVING;
					} else {
						ClearRace();
						GoToFrontEnd();
					}
				}
				break;
			case 2:
				Page = 1;
				State = PreviousState;
				PreviousState = STATE_DIALOG;
				break;
			}
		}
		break;
	case STATE_MESSAGE:
		if (pressed & (ioPad::TRIANGLE | ioPad::CROSS) || ioKeyboard::KeyPressed(KEY_B) || ioKeyboard::KeyPressed(KEY_RETURN) ||
			IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 10) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
			State = PreviousState;
			PreviousState = STATE_DIALOG;
			Page = 1;
		}
		break;
	case DIALOG_CHANGE_RACE:
		if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_B) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 11)) {
			FlyInSound->Play();
			menu->RaceMenu->Show();
			menu->RaceInput->SetActive(true);
			PreviousState = STATE_DIALOG;
			Page = 6;
			State = STATE_MENU;
		} else if (pressed & ioPad::CROSS || ioKeyboard::KeyPressed(KEY_RETURN) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 10)) {
			StoreRace();
			SelectRace();
			menu->RaceMenu->Hide();
			menu->RaceInput->SetActive(false);
			ClearRace();
			LoadRace();
			SetMenus();
			Page = 1;
			PreviousState = State;
			State = STATE_MAP;
		}
		break;
	}
}

// 0x00415330
void mcRaceEditor::UpdateError()
{
	unsigned int pressed = ioPad::GetPad(0).GetPressed();
	mcRaceEditorMenu *menu = Menu;
	if (menu->MapInput->IsKeyPressed(uiInput::Up)) {
		Sound->SetSound("ui:left");
		Sound->Play();
		ErrorItem--;
		if (ErrorItem < 0)
			ErrorItem = 2;
	}
	if (menu->MapInput->IsKeyPressed(uiInput::Down)) {
		Sound->SetSound("ui:left");
		Sound->Play();
		ErrorItem++;
		if (ErrorItem > 2)
			ErrorItem = 0;
	}
	if (pressed & ioPad::CROSS) {
		switch (ErrorItem) {
		case 0:
			StoreRace();
			PreviousState = STATE_ERROR;
			State = STATE_SAVING;
			break;
		case 1:
			ClearRace();
			GoToFrontEnd();
			break;
		case 2:
			State = STATE_MENU;
			PreviousState = STATE_DIALOG;
			Page = 1;
			break;
		}
	}
}

// Waits for the memory card. The numbers are the errors of the PS2 version.
// 0x00415440
void mcRaceEditor::UpdateSaving()
{
	int result = 0;
	if (MEMCARD->GetResult(result)) {
		switch (result) {
		case 0:
			Displayf(" MEMORY CARD SAVED OK");
			Dialog = STATE_MESSAGE;
			State = PreviousState;
			ClearRace();
			GoToFrontEnd();
			break;
		case -19:
			Displayf("MEMORY CARD CHANGED");
			StoreRace();
			PreviousState = STATE_DIALOG;
			State = STATE_SAVING;
			break;
		case -20:
		case -18:
		case -14:
		case -13:
		case -10:
			Dialog = STATE_MESSAGE;
			State = STATE_ERROR;
			Message = STRINGTABLE.Get("IO_InsertCorrectCardError")->Text;
			break;
		case -17:
		case -16:
		case -15:
		case -12:
		case -11:
		case -9:
			Displayf("MEMORY 2nd Error");
			Dialog = STATE_MESSAGE;
			State = STATE_ERROR;
			Message = STRINGTABLE.Get("IO_GenericSaveError")->Text;
			break;
		default:
			Displayf("Nothing Found yet\n");
			break;
		}
	} else {
		strcpy(RaceName, "Searching for Memory Card(PS2)");
	}
	State = STATE_MAP;
	Dialog = 1;
	ClearRace();
	GoToFrontEnd();
}

// 0x004155D0
void mcRaceEditor::ToggleCheckpointAtCursor()
{
	Cursor.Set(Points[CurrentPoint].ScreenPosition);
	ToggleCheckpoint();
}

// 0x00415600
void mcRaceEditor::Draw()
{
	Base->DrawIfUpdated();
	DrawWindow();
}

// 0x00415640
mcRaceEditorMenu::mcRaceEditorMenu()
{
}

// 0x00415920
void mcRaceEditor::Update()
{
	mcRaceEditorMenu *menu = Menu;
	menu->AsyncIo->Update();
	switch (State) {
	case STATE_SETTINGS:
		if (!menu->Input->IsActive()) {
			menu->FlowControl->Reset();
			menu->Input->SetActive(true);
			menu->Input->Reset();
		}
		UpdateTextMenu();
		Base->Update();
		return;
	case STATE_MENU:
		UpdateMenu();
		menu->Input->SetActive(false);
		Base->Update();
		return;
	case STATE_HELP:
		UpdateHelp();
		menu->Input->SetActive(false);
		Base->Update();
		return;
	case STATE_DIALOG:
		menu->Input->SetActive(false);
		Base->Update();
		UpdateDialog();
		return;
	case STATE_ERROR:
		menu->Input->SetActive(false);
		Base->Update();
		UpdateError();
		return;
	case STATE_SAVING:
		menu->Input->SetActive(false);
		Base->Update();
		UpdateSaving();
		return;
	}
	menu->Input->SetActive(false);
	Base->Update();
	unsigned int pressed = ioPad::GetPad(0).GetPressed();
	bool zoomed = false;
	if (!ioKeyboard::KeyDown(KEY_L)) {
		if (ioKeyboard::KeyDown(KEY_K) && Zoom < 3.5f) {
			Zoom += 0.05f;
			zoomed = true;
		}
	} else if (Zoom > 1.5f) {
		Zoom -= 0.05f;
		zoomed = true;
	}
	if (zoomed) {
		FloatSound->SetFrequency((Zoom - 1.5f) * 0.5f + 1.0f);
		if (!FloatSound->IsPlaying())
			FloatSound->Play();
	} else if (FloatSound->IsPlaying()) {
		FloatSound->Stop();
	}

	bool moved = false;
	if (pressed & ioPad::SQUARE || ioKeyboard::KeyPressed(KEY_R) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 9)) {
		if (!menu->TextMenu->IsSliding()) {
			FlyInSound->Play();
			menu->TextMenu->Show();
			menu->FlowControl->Reset();
			PreviousState = State;
			State = STATE_SETTINGS;
			Sound->SetSound("ui:screen_dissolve");
			Sound->Play();
		}
	} else if (pressed & ioPad::CROSS || pressed & ioPad::L3 || ioKeyboard::KeyPressed(KEY_SPACE) || ioKeyboard::KeyPressed(KEY_RETURN) ||
		IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 7) || IsMapClicked()) {
		ToggleCheckpointAtCursor();
	} else if (pressed & ioPad::CIRCLE || pressed & ioPad::START || ioKeyboard::KeyPressed(KEY_E) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 8)) {
		PreviousState = State;
		State = STATE_MENU;
		Page = 1;
		Sound->SetSound("ui:screen_dissolve");
		Sound->Play();
	} else if (pressed & ioPad::TRIANGLE || ioKeyboard::KeyPressed(KEY_H) || IsRectClicked(menu->Mouse->GetX(), menu->Mouse->GetY(), 6)) {
		PreviousState = State;
		State = STATE_HELP;
		Sound->SetSound("ui:screen_dissolve");
		Sound->Play();
	} else {
		if (pressed & ioPad::R3 || ioKeyboard::KeyPressed(KEY_I))
			ShowIntersections = !ShowIntersections;
		if (pressed & ioPad::R1 || ioKeyboard::KeyPressed(KEY_P) || ioMouse::HasWheel() && ioMouse::GetWheel() > 0)
			MoveCheckpoint(1);
		else if (pressed & ioPad::L1 || ioKeyboard::KeyPressed(KEY_O) || ioMouse::HasWheel() && ioMouse::GetWheel() < 0)
			MoveCheckpoint(-1);
		if (menu->MapInput->IsKeyPressed(uiInput::Extra4) || ioKeyboard::KeyPressed(KEY_M))
			AddTime(1);
		if (menu->MapInput->IsKeyPressed(uiInput::Extra3) || ioKeyboard::KeyPressed(KEY_N))
			AddTime(-1);
		if (ioKeyboard::KeyPressed(KEY_UP)) {
			MovePoint(MOVE_UP);
		} else if (ioKeyboard::KeyPressed(KEY_DOWN)) {
			MovePoint(MOVE_DOWN);
		} else if (ioKeyboard::KeyPressed(KEY_LEFT)) {
			MovePoint(MOVE_LEFT);
		} else if (ioKeyboard::KeyPressed(KEY_RIGHT)) {
			MovePoint(MOVE_RIGHT);
		} else {
			int x = menu->Mouse->GetX();
			int y = menu->Mouse->GetY();
			if (LastMouseX != x || LastMouseY != y) {
				if (y > MapTop && y < MapBottom && x > MapLeft && x < MapRight) {
					Cursor.Set((float)x, (float)y);
					moved = true;
				}
				LastMouseX = x;
				LastMouseY = y;
			}
		}
		if (moved) {
			Points[CurrentPoint].ToggleSelected();
			CurrentPoint = FindNearestPoint();
			Points[CurrentPoint].ToggleSelected();
			if (!MoveSound->IsPlaying())
				MoveSound->Play();
		} else if (MoveSound->IsPlaying()) {
			MoveSound->Stop();
		}
	}
}

// Our name.
// 0x00415FB0
void mcRaceEditor::CreateMenu()
{
	USES_UNICODE;
	HasMenu = true;
#line 720
	Menu = NEW mcRaceEditorMenu;
	mcRaceEditorMenu *menu = Menu;
#line 722
	Base = NEW uiBase("reBase");
	Base->SetLanguage("", LanguageID, 0, true);
	uiInput::SetDefaultDevices(uiInput::Keyboard | uiInput::PadAll);
	uiInput::SetDefaultScanCode(uiInput::Cancel, 1);
#line 728
	menu->Mouse = NEW mcUiMouse;
#line 732
	menu->Background = NEW mcUiBackground("EditorBack", 10);
	SetWindow();
	menu->Background->SetWindow(WindowX, WindowY, WindowWidth, WindowHeight);
	int width = Width;
	int height = Height;
	char directory[100];
	formatf(directory, sizeof(directory), "tune/ui/%dx%d", width, height);
	Base->SetDirectory(directory);

#line 752
	menu->MapInput = NEW uiInput("mapInput", 0);
	menu->MapInput->SetActive(true);

#line 762
	menu->Keyboard = NEW mcUiKeyboard("reKeyboard", 0);
	menu->Keyboard->Hide(false);
	menu->Keyboard->Create(9, 10, sizeof(EditorRace.Name), EditorRace.Name,
		mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS | mcUiKeyboard::KEYS_8 | mcUiKeyboard::KEYS_10 | mcUiKeyboard::KEYS_20);
#line 766
	menu->KeyboardInput = NEW uiInput("reKeyboardInput", 0);
	menu->KeyboardInput->SetActive(false);
	menu->KeyboardInput->AddReceiver(menu->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);

#line 781
	menu->AsyncIo = NEW mcUiAsyncIo;
#line 782
	menu->Smoke = NEW mcUiSmoke("reSMOKE", 40);

#line 784
	menu->FlowControl = NEW mcUiFlowControl;
#line 785
	menu->TextMenu = NEW mcUiCentralMenu("reTextMenu", 10);
	menu->TextMenu->SetFlowControl(menu->FlowControl);
#line 787
	menu->Navigator = NEW mcUiNavigator("reNavigator", menu->FlowControl, menu->TextMenu);
#line 788
	menu->Perimeter = NEW mcUiPerimeter("rePerimeter", 20);
#line 790
	menu->Input = NEW uiInput("reInput", 0);
	menu->Input->SetActive(false);
	menu->Input->AddReceiver(menu->Navigator, uiInputAny, &uiWidget::ReceiveEvent);
	menu->Navigator->SetInput(menu->Input);

#line 800
	menu->CarFlowControl = NEW mcUiFlowControl;
#line 801
	menu->CarMenu = NEW mcUiCentralMenu("reCarMenu", 10);
	menu->CarMenu->SetFlowControl(menu->CarFlowControl);
#line 803
	menu->CarNavigator = NEW mcUiNavigator("reCarNavigator", menu->CarFlowControl, menu->CarMenu);
#line 804
	menu->CarHeading = NEW mcUiHeading("reCarMenuHeading", "CM_vehicles_single_player_Help", 10);
#line 806
	menu->CarInput = NEW uiInput("reCarInput", 0);
	menu->CarInput->SetActive(false);
	menu->CarInput->AddReceiver(menu->CarNavigator, uiInputAny, &uiWidget::ReceiveEvent);
	menu->CarNavigator->SetInput(menu->CarInput);

#line 815
	menu->CarVehicles = NEW mcFeVehicle3d("reCarVehicles", 20);
	menu->CarVehicles->SetFlowControl(menu->CarFlowControl);
	menu->CarVehicles->SmokeName = "reSMOKE";
	menu->CarNavigator->SetVehicles((const uiRef<mcUiIconBase> &)menu->CarVehicles);

#line 821
	menu->RaceFlowControl = NEW mcUiFlowControl;
#line 822
	menu->RaceMenu = NEW mcUiCentralMenu("reRaceMenu", 10);
	menu->RaceMenu->SetFlowControl(menu->RaceFlowControl);
#line 824
	menu->RaceNavigator = NEW mcUiNavigator("reRaceNavigator", menu->RaceFlowControl, menu->RaceMenu);
#line 826
	menu->RaceInput = NEW uiInput("reRaceInput", 0);
	menu->RaceInput->SetActive(false);
	menu->RaceInput->AddReceiver(menu->RaceNavigator, uiInputAny, &uiWidget::ReceiveEvent);
	menu->RaceNavigator->SetInput(menu->RaceInput);

#line 835
	menu->AmbientDensity = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_None", 0, -1, 0, -1, true);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_Low", 0, -1, 0, -1, true);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_Medium", 0, -1, 0, -1, true);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_High", 0, -1, 0, -1, true);
	menu->AmbientDensity->Select(AmbientDensity);

#line 842
	menu->PedestrianDensity = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->PedestrianDensity->SetNext(menu->AmbientDensity);
	menu->PedestrianDensity->AddOption("RO_Pedestrian_Density_None", 0, 0, 0, -1, true);
	menu->PedestrianDensity->AddOption("RO_Pedestrian_Density_On", 0, 3, 0, -1, true);
	menu->PedestrianDensity->SelectValue(PedestrianDensity);

	mcUnlocking &progress = PROGRESSMGR->Progress;
	char name[80];
	for (int i = 0; i < 2; i++) {
#line 853
		menu->OpponentCars[i] = NEW mcUiFlowControl::SelectionGroup(300, -1);
		for (int j = 0; j < 32; j++) {
			wchar_t text[80];
			const char *carName = CarNames[j];
			datRef<mcUiFlowControl::SelectionOption> option;
			formatf(name, sizeof(name), "CM_%s", carName);
			if (i == 0) {
				const wchar_t *format = UNICODE_COPY("%s %s");
				swprintf(text, format, STRINGTABLE.Get("RE_Vehicle_Select_A")->GetText(), STRINGTABLE.Get(name)->GetText());
			} else {
				const wchar_t *format = UNICODE_COPY("%s %s");
				swprintf(text, format, STRINGTABLE.Get("RE_Vehicle_Select_B")->GetText(), STRINGTABLE.Get(name)->GetText());
			}
			option = menu->OpponentCars[i]->AddOption(text, 0, -1, 0, -1, 0).Option;
			option->SetValue(j);
			option->Disabled = !progress.IsCarUnlocked(j);
			option->SetPicture(j);
		}
		menu->OpponentCars[i]->Select(OpponentCars[i]);
		if (i == 1)
			menu->OpponentCars[1]->SetNext(menu->OpponentCars[0]);
	}

#line 879
	menu->PlayerOnly = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->PlayerOnly->AddOption("RE_PlayerOnlyMessage", 0, 0, 0, -1, true);

#line 882
	menu->NumOpponents = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->NumOpponents->SetNext(menu->OpponentCars[0]);
	menu->NumOpponents->SetNextMethod((mcUiFlowControl::SelectionGroup::NextMethod)&mcRaceEditor::GetCarsGroup, this);
	menu->NumOpponents->AddOption("RO_AIPlayers_0", 0, 0, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_1", 0, 1, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_2", 0, 2, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_3", 0, 3, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_4", 0, 4, 0, -1, true);
	menu->NumOpponents->SelectValue(NumOpponents == mcEditorRaces::NOT_SET ? 4 : NumOpponents);

#line 894
	menu->Timer = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->Timer->SetNext(menu->PedestrianDensity);
	menu->Timer->AddOption("CM_time_global", 0, 2, 0, -1, true);
	menu->Timer->AddOption("CM_time_local", 0, 1, 0, -1, true);
	menu->Timer->AddOption("CM_no_time", 0, 0, 0, -1, true);
	menu->Timer->SelectValue(Timer);

#line 901
	menu->NumLaps = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->NumLaps->SetNext(menu->Timer);
	menu->NumLaps->AddOption("RE_ONE_LAP", 0, 1, 0, -1, true);
	menu->NumLaps->AddOption("RE_TWO_LAP", 0, 2, 0, -1, true);
	menu->NumLaps->AddOption("RE_THREE_LAP", 0, 3, 0, -1, true);
	menu->NumLaps->AddOption("RE_FOUR_LAP", 0, 4, 0, -1, true);
	menu->NumLaps->SelectValue(NumLaps);

#line 909
	menu->RaceType = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->RaceType->SetNextMethod((mcUiFlowControl::SelectionGroup::NextMethod)&mcRaceEditor::GetLapsGroup, this);
	menu->RaceType->AddOption("CM_cp_ordered", 0, mcRaceConfig::TYPE_ORDERED, 0, -1, true);
	menu->RaceType->AddOption("CM_cp_unordered", 0, mcRaceConfig::TYPE_UNORDERED, 0, -1, true);
	menu->RaceType->SelectValue(RaceType - Timer);

#line 915
	menu->Weather = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->Weather->SetNext(menu->RaceType);
	menu->Weather->AddOption("RO_Clear", 0, 0, 0, -1, true);
	menu->Weather->AddOption("RO_Rain", 0, 2, 0, -1, true);
	menu->Weather->AddOption("RO_Fog", 0, 1, 0, -1, true);
	menu->Weather->SelectValue(Weather);

#line 924
	menu->TimeOfDay = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->TimeOfDay->SetNext(menu->Weather);
	menu->TimeOfDay->AddOption("RO_Dusk", "ui_icon_time_dusk", 2, 0, -1, true);
	menu->TimeOfDay->AddOption("RO_Midnight", "ui_icon_time_midnight", 1, 0, -1, true);
	menu->TimeOfDay->AddOption("RO_Dawn", "ui_icon_time_dawn", 0, 0, -1, true);
	menu->TimeOfDay->SelectValue(TimeOfDay);

#line 934
	menu->Pages = NEW mcUiFlowControl::SelectionGroup(100, 0);
	menu->Pages->SetNextMethod((mcUiFlowControl::SelectionGroup::NextMethod)&mcRaceEditor::GetOpponentsGroup, this);
	menu->Pages->AddOption("RE_RACE_OPTIONS", 0, -1, menu->TimeOfDay, -1, true);
	menu->Pages->AddOption("RE_OPPONENT_OPTIONS", 0, -1, menu->NumOpponents, -1, true);
	menu->Pages->FastArrows = true;

#line 940
	menu->TestCar = NEW mcUiFlowControl::SelectionGroup(100, 0);
	for (int car = 0; car < 32; car++) {
		const char *carName = CarNames[car];
		formatf(name, sizeof(name), "CM_%s", carName);
		datRef<mcUiFlowControl::SelectionOption> option;
		option = menu->TestCar->AddOption(name, 0, -1, 0, -1, true).Option;
		option->SetValue(car);
		option->Disabled = !progress.IsCarUnlocked(car);
		option->SetPicture(car);
		menu->CarVehicles->AddVehicle(0, carName, 0, car);
	}
	menu->TestCar->SelectValue(CurrentRace.Players[0].Car);

#line 959
	menu->Races = NEW mcUiFlowControl::SelectionGroup(100, 0);
	menu->Races->AddOption("", 0, 0, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 0].Name), true);
	menu->Races->AddOption("", 0, 1, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 1].Name), true);
	menu->Races->AddOption("", 0, 2, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 2].Name), true);
	menu->Races->AddOption("", 0, 3, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 3].Name), true);
	menu->Races->AddOption("", 0, 4, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 4].Name), true);
	menu->Races->AddOption("", 0, 5, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 5].Name), true);
	menu->Races->AddOption("", 0, 6, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 6].Name), true);
	menu->Races->AddOption("", 0, 7, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 7].Name), true);
	menu->Races->AddOption("", 0, 8, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 8].Name), true);
	menu->Races->AddOption("", 0, 9, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 9].Name), true);
	menu->Races->AddOption("", 0, 10, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 10].Name), true);
	menu->Races->AddOption("", 0, 11, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 11].Name), true);
	menu->Races->AddOption("", 0, 12, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 12].Name), true);
	menu->Races->AddOption("", 0, 13, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 13].Name), true);
	menu->Races->AddOption("", 0, 14, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 14].Name), true);

	menu->RaceFlowControl->SetFirstGroup(menu->Races);
	menu->RaceFlowControl->Reset();
	menu->CarFlowControl->SetFirstGroup(menu->TestCar);
	menu->CarFlowControl->Reset();
	menu->FlowControl->SetFirstGroup(menu->Pages);
	menu->FlowControl->Reset();

	Base->Init();
	Base->Load();
	menu->TextMenu->Hide();
	menu->CarMenu->Hide();
	menu->CarHeading->Hide(false);
	menu->RaceMenu->Hide();
	menu->CarVehicles->PrepareForUsage();
	Font = txtGetFontTex("navigator_large", false);
	SmallFont = txtGetFontTex("arial12", false);
}

// 0x00417E80
void mcRaceEditor::Init()
{
	if (!NEONGLOW) {
		CreateNeonGlow();
		OwnsNeonGlow = true;
	}
	Load();
	CreateMenu();
	CreatePoints();
	PlacePoints();
	LoadRace();
	SetMenus();
	LoadTextures();
	CreateRenderTarget();
#line 1067
	Sound = NEW sndControl("ui:down");
	FloatSound = NEW sndControl("ui:float_nav");
	MoveSound = NEW sndControl("ui:float_nav");
	FlyInSound = NEW sndControl("ui:flyin");
	EditorRace = EditorRaces.Races[EditorRaceIndex];
}
