// The file name, mcRaceEditor and the names in the tuning file (FileIO) are in the exe. The other names are ours.
#ifndef MCRACEED_RACEEDITOR_H
#define MCRACEED_RACEEDITOR_H

#include "core/new.h"
#include "data/fileio.h"
#include "data/refcount.h"
#include "mcui/flowcontrol.h"
#include "text/format.h"
#include "ui/widget.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"

class aiPathGraph;
class gfxTexture;
class mcRaceBase;
class mcRaceEditorMenu;
class sndControl;
class txtFontTex;
class uiBase;
struct mcCheckpoint;
struct mcEditorRace;

// A place where a checkpoint can be: an intersection, or one from a file.
struct mcRacePoint {
	enum { MaxTime = 60 };

	mcRacePoint();
	~mcRacePoint();

	void SetScreenPosition(const Vector2 &position);
	void SetPosition(const Vector2 &position);
	void SetPosition(const Vector3 &position);

	void SetDifferentHeight(bool different) { DifferentHeight = different; }
	void ToggleSelected() { Selected = !Selected; }
	int GetIntersection() const { return Intersection; }
	// Goes from one end to the other.
	void AddTime(int seconds)
	{
		Time += seconds;
		if (Time > MaxTime)
			Time = 0;
		if (Time < 0)
			Time = MaxTime;
	}

	// The number of points that are checkpoints.
	static int GetCount();
	static void SetCount(int count);
	static void AddCount(int count);

	bool DifferentHeight;                                // +0x00, for mcCheckpoint
	bool Placed;                                         // +0x01, has its own position, not the one of an intersection
	Vector2 ScreenPosition;                              // +0x04
	Vector3 Position;                                    // +0x0C
	bool Selected;                                       // +0x18
	short Checkpoint;                                    // +0x1A, the number of the checkpoint that is here, or -1
	int Time;                                            // +0x1C, for mcCheckpoint
	int Intersection;                                    // +0x20
	float Scale;                                         // +0x24, how large it is drawn, more after a change
	float Height;                                        // +0x28, these are for mcCheckpoint too
	float Unknown2C;                                     // +0x2C, Unknown100 there
	float Radius;                                        // +0x30
	float ArrowHeight;                                   // +0x34

	static int Count;
};

// How the roads and the shortcuts are connected, to find the way between two checkpoints.
struct mcRaceNode {
	enum { MaxLinks = 32 };
	enum { LINK_INTERSECTION, LINK_SHORTCUT };

	struct Link {
		Link() { Type = 2; Index = -1; }

		void Set(int type, int index);

		int Type;
		int Index;
	};

	mcRaceNode() { NumLinks = 0; Length = 0.0f; }

	void SetLength(float length) { Length = length; }
	void AddLink(int type, int index);

	unsigned char NumLinks;                              // +0x000
	Link Links[MaxLinks];                                // +0x004
	float Length;                                        // +0x104
};

// A step of the search for the way, and of the way that it finds.
struct mcRaceStep {
	mcRaceStep() { Node = -1; Previous = -1; Active = false; Length = 100000.0f; }

	int Node;                                            // +0x00
	int Previous;                                        // +0x04
	bool Active;                                         // +0x08
	float Length;                                        // +0x0C, from the start
};

// The way from one checkpoint to the next.
struct mcRaceWay {
	mcRaceWay() { NumSteps = 0; Steps = 0; }
	~mcRaceWay() { NumSteps = 0; delete[] Steps; }

#line 195 "e:\\source\\mc2\\mc2\\src\\mcraceed\\raceeditor.h"
	void Create(int count) { Steps = NEW mcRaceStep[count]; }

	unsigned short NumSteps;                             // +0x00
	mcRaceStep *Steps;                                   // +0x04
};

class mcRaceEditor : public parFileIO {
public:
	mcRaceEditor();
	virtual ~mcRaceEditor();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName();
	virtual const char *GetClassName();

	static mcRaceEditor *Create();
	static void Destroy();
	static void Delete();                                // without the cull distances
	static mcRaceEditor *Get();

	void Init();
	void Update();
	void Draw();

	void FUN_004140c0();                                 // makes the points
	int FUN_0040dfe0(int checkpoint);                    // the index of its point, or -1
	void FUN_0040e3d0(mcCheckpoint *checkpoint, int index);	// fills it in
	aiPathGraph *FUN_00412b70(int &count);               // the way through all checkpoints, for an opponent. count: of the points, 0 before

	enum { MaxCheckpoints = 64 };
	enum { MaxOpponents = 6 };

	// What the player does. Only the ones whose purpose is known.
	enum {
		STATE_MAP = 1,
		STATE_ERROR = 3,
		STATE_SETTINGS = 8,                              // the menus of the race
		STATE_SAVING = 9,
		STATE_DIALOG = 16,
		STATE_MESSAGE = 17,                              // only as Dialog
		STATE_MENU = 18,
		STATE_HELP = 19
	};

	// What Dialog is besides STATE_MESSAGE. Our names.
	enum {
		DIALOG_EXIT = 6,                                 // whether to go to the front end
		DIALOG_CHANGE_RACE = 20,
		DIALOG_RENAME = 23                               // the race still has its first name
	};

	// The areas that take clicks.
	enum { RECT_MENU = 0, NumRects = 16 };
	struct Rect {
		Vector2 Position;
		Vector2 Size;
	};

	bool IsInRect(int x, int y, int rect);
	bool IsRectClicked(int x, int y, int rect);
	bool IsMapClicked();
	int FindClickedMenuItem(int x, int y);

	void LoadTextures();
	void FreeTextures();
	void SetPath();
	void SetWindow();
	void CreateRenderTarget();
	void SetWindowPosition(int x, int y);
	void SetWindowSize(int width, int height);
	void SetResolution(int width, int height);
	void OpenDialog(unsigned char dialog);
	void OpenMenu();

	enum { MOVE_LEFT = 1, MOVE_RIGHT, MOVE_UP, MOVE_DOWN };
	void MovePoint(int direction, Vector2 position);

	void DrawHelp();
	void DrawMenu();
	void DrawMemcardWarning();
	void DrawDialog();
	void DrawError();
	void DrawMap();
	void DrawIcon(const Vector2 &position, int width, int height);	// of the current texture
	void MeasureError(txtFormat &format, int &width);
	bool HasDefaultName();                               // of the race
	float GetLength(int from, int middle, int to);
	void FindNodeLength(int index);
	void StepFrom(int index, mcRaceStep *steps);
	int FindWay(int way, int numTargets, const int *targets, int from, const int *done);
	void AddPoints(int count);
	void LoadPlacedPoints();
	void MovePoint(int direction);                       // from the current point

	typedef mcUiFlowControl::SelectionGroup Group;
	datRef<Group> GetOpponentsGroup(const datRef<Group> &group, int);
	datRef<Group> GetCarsGroup(const datRef<Group> &group, int);
	datRef<Group> GetLapsGroup(const datRef<Group> &group, int);
	void SetMenus();
	void SelectRace();
	void UpdateHelp();
	void DrawItem(int rect, int x, int y, const wchar_t *text, txtFormat &format);
	void DrawCursor();
	void SaveRace(const mcEditorRace &race);
	void TestRace();
	void ClearRace();
	bool RenameRace();                                   // false if there is one with the name of the keyboard
	void MoveCheckpoint(short step);
	void ToggleCheckpoint();
	void ToggleCheckpointAtCursor();
	bool StoreRace();
	void SetRandomRace();
	void FindWays();
	void DrawPicture();
	void DrawButtons();
	void DrawInfo();
	void DrawPoints();
	void WriteRaceFiles();                               // like the ones of the races of the game
	void UpdateMenu();                                   // the commands of the menu
	void CreateMenu();                                   // makes all widgets
	void ReadMenu();
	void UpdateTextMenu();
	void UpdateDialog();
	void UpdateError();
	void UpdateSaving();
	void AddTime(int seconds);
	int FindNearestPoint();
	int FindPoint(const Vector2 &position);
	bool HasPlacedPoint();
	bool CreatePoints();
	bool PlacePoints();
	void LoadRace();
	void SetRace(const mcEditorRace &race);
	void DrawWindow();
	const char *GetResolutionName();
	int GetTextureSize(int size);

	int Page;                                            // +0x00C, of the menu
	int ZoomLeft;                                        // +0x010
	int ZoomTop;                                         // +0x014
	int ZoomSize;                                        // +0x018
	float Zoom;                                          // +0x01C
	float SelectIconScale;                               // +0x020
	int MenuLeft;                                        // +0x024
	int MenuTop;                                         // +0x028
	int MenuWidth;                                       // +0x02C
	int MenuHeight;                                      // +0x030
	float MenuScale;                                     // +0x034
	int HelpLeft;                                        // +0x038
	int HelpTop;                                         // +0x03C
	Vector4 CommandColor;                                // +0x040
	Vector4 SecondColor;                                 // +0x050
	Vector4 CheckpointColor;                             // +0x060
	Rect Rects[NumRects];                                // +0x070
	datRef<mcRaceEditorMenu> Menu;                       // +0x170
	uiRef<uiBase> Base;                                  // +0x174
	int TimeOfDay;                                       // +0x178
	int Weather;                                         // +0x17C
	int Timer;                                           // +0x180, 0 to 2, what RaceType has more than the type without a time
	int RaceType;                                        // +0x184
	int NumPoints;                                       // +0x188
	int NumIntersections;                                // +0x18C, of the points
	int NumPlaced;                                       // +0x190, the points after them
	int CurrentPoint;                                    // +0x194
	int Checkpoints[MaxCheckpoints];                     // +0x198, their points
	int NumOpponents;                                    // +0x298
	int NumLaps;                                         // +0x29C
	int CurrentOpponent;                                 // +0x2A0
	int OpponentCars[MaxOpponents];                      // +0x2A4
	int Unknown2BC;
	int PedestrianDensity;                               // +0x2C0
	int AmbientDensity;                                  // +0x2C4
	bool Unknown2C8;
	float CityMinX;                                      // +0x2CC
	float CityMaxX;                                      // +0x2D0
	float CityMinZ;                                      // +0x2D4
	float CityMaxZ;                                      // +0x2D8
	float MapLeft;                                       // +0x2DC, where the points are on the screen
	float MapRight;                                      // +0x2E0
	float MapTop;                                        // +0x2E4
	float MapBottom;                                     // +0x2E8
	bool HasMenu;                                        // +0x2EC
	Vector2 MapOffset;                                   // +0x2F0
	mcRaceWay *Ways;                                     // +0x2F8
	mcRacePoint *Points;                                 // +0x2FC
	mcRaceNode *Nodes;                                   // +0x300
	char RaceName[0x100];                                // +0x304
	wchar_t *Message;                                    // +0x404
	gfxTexture *MapTexture;                              // +0x408
	gfxTexture *BorderTexture;                           // +0x40C
	gfxTexture *CheckpointTexture;                       // +0x410
	gfxTexture *SelectTexture;                           // +0x414
	gfxTexture *ArrowUpTexture;                          // +0x418
	gfxTexture *ArrowDownTexture;                        // +0x41C
	gfxTexture *DotTexture;                              // +0x420
	gfxTexture *CursorTexture;                           // +0x424
	bool ShowWays;                                       // +0x428
	short MenuItem;                                      // +0x42A
	short ErrorItem;                                     // +0x42C
	int DialogItem;                                      // +0x430
	Vector2 Cursor;                                      // +0x434
	int MapAlpha;                                        // +0x43C
	int PointAlpha;                                      // +0x440
	int HelpAlpha;                                       // +0x444
	int MenuAlpha;                                       // +0x448
	int CursorAlpha;                                     // +0x44C
	int DialogAlpha;                                     // +0x450
	int ErrorAlpha;                                      // +0x454
	char Path[30];                                       // +0x458
	Vector2 MapOffsetLA;                                 // +0x478
	Vector2 MapOffsetParis;                              // +0x480
	Vector2 MapOffsetTokyo;                              // +0x488
	mcRaceBase *Race;                                    // +0x490, for its shortcuts
	int Unknown494;
	int Unknown498;
	bool Unknown49C;
	bool HasTextures;                                    // +0x49D
	int State;                                           // +0x4A0
	int PreviousState;                                   // +0x4A4
	int Dialog;                                          // +0x4A8
	int Unknown4AC[2];
	txtFontTex *Font;                                    // +0x4B4
	txtFontTex *SmallFont;                               // +0x4B8
	sndControl *Sound;                                   // +0x4BC, of the last action
	sndControl *MoveSound;                               // +0x4C0
	sndControl *FloatSound;                              // +0x4C4
	sndControl *FlyInSound;                              // +0x4C8
	short Unknown4CC;
	int WindowX;                                         // +0x4D0, where the picture of the editor is on the screen
	int WindowY;                                         // +0x4D4
	int WindowWidth;                                     // +0x4D8
	int WindowHeight;                                    // +0x4DC
	int Width;                                           // +0x4E0, of the picture that the editor draws
	int Height;                                          // +0x4E4
	gfxTexture *RenderTarget;                            // +0x4E8
	gfxTexture *DepthTarget;                             // +0x4EC

	static mcRaceEditor *Instance;
};

bool FUN_0040e270();

inline int FUN_0040beb0() { return mcRacePoint::GetCount(); }	// the number of checkpoints in the race of the editor

extern unsigned char EditorCity;                         // 0x00692EE0

struct mcEditorRace {
	char Name[13];
	unsigned char City;                                  // +0x0D
	unsigned char TimeOfDay;                             // +0x0E
	unsigned char Weather;                               // +0x0F
	unsigned char RaceType;                              // +0x10
	unsigned char NumOpponents;                          // +0x11
	unsigned char OpponentCars[mcRaceEditor::MaxOpponents];	// +0x12
	unsigned char AmbientDensity;                        // +0x18
	unsigned char PedestrianDensity;                     // +0x19
	unsigned char NumCheckpoints;                        // +0x1A
	short Checkpoints[mcRaceEditor::MaxCheckpoints];     // +0x1C, their intersections
	unsigned char Times[mcRaceEditor::MaxCheckpoints];   // +0x9C
	unsigned char NumLaps;                               // +0xDC
};

extern mcEditorRace EditorRace;                          // 0x00692EE8, the one that is open
extern unsigned char EditorRaceIndex;                    // 0x006956DA, its place in EditorRaces, or 255

void SelectEditorRace(unsigned char index);              // 0x0040BF50, copies it from EditorRaces
bool IsEditorRaceValid();                                // 0x0040E360, whether the open one can be driven, a guess

// The races of the player, as a save game holds them.
struct mcEditorRaces {
	enum { NumCities = 3, RacesPerCity = 15 };
	enum { NOT_SET = 234 };                              // the number of opponents or checkpoints of a race that nobody has made

	unsigned char Cities;                                // NumCities
	unsigned char RaceSize;                              // sizeof(mcEditorRace)
	bool Initialized;
	mcEditorRace Races[NumCities * RacesPerCity];
};

extern mcEditorRaces EditorRaces;

// While there is a race editor.
extern bool RaceEditorOpen;

// Reads the races of the player from their files.
void LoadEditorRaces();

#endif
