// The file name is in the exe, next to the allocation. The names in the tuning file are there too. All other names are ours.
#include "mcfe/perimeter.h"
#include "mcfe/colors.h"
#include "mcfe/flare.h"
#include "mcfe/hub.h"
#include "mcfe/names.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "ui/base.h"
#include "vector/mathutil.h"



static const char *LayoutNames[] = {
	"TitleScreen", "SavegameSelect", "MainMenu", "ControllerSetup", "WaitForPlayers", "HostSelect", "Login", "Credits", "LanguageSelect",
	"CheatCodes"
};

static const char *TransitionNames[] = {
	"Title_To_SavegameSel", "SavegameSel_To_Title", "SavegameSel_To_Main", "Main_To_SavegameSel", "Main_To_Controller", "Controller_To_Main",
	"Main_to_WaitForPlayers", "WaitForPlayers_to_Main", "Main_to_HostSelect", "HostSelect_to_Main", "HostSelect_To_WaitForPl",
	"WaitForPl_To_HostSelect", "Main_to_Login", "Login_to_Main", "Main_to_Credits", "Credits_to_Main", "Main_to_Language",
	"Language_to_Main", "Main_to_CheatCodes", "CheatCodes_to_Main"
};

// 0x00438380
mcFePerimeter::~mcFePerimeter()
{
	delete StopSound;
}

// 0x00438410
void mcFePerimeter::ClearButtons()
{
	ButtonsCleared = true;
	mcUiPerimeter::ClearButtons();
}

// 0x00438420
void mcFePerimeter::FileIO(datParser &parser)
{
	mcUiPerimeter::FileIO(parser);
	char key[160];
	int i;
	for (i = 0; i < LayoutCount; i++) {
		formatf(key, sizeof(key), "%s.Layout.%s.TopPosX", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].TopPosX);
		formatf(key, sizeof(key), "%s.Layout.%s.TopPosY", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].TopPosY);
		formatf(key, sizeof(key), "%s.Layout.%s.BottomPosX", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].BottomPosX);
		formatf(key, sizeof(key), "%s.Layout.%s.BottomPosY", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].BottomPosY);
		formatf(key, sizeof(key), "%s.Layout.%s.TopBarAlpha", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].TopBarAlpha);
		formatf(key, sizeof(key), "%s.Layout.%s.BottomBarAlpha", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].BottomBarAlpha);
		formatf(key, sizeof(key), "%s.Layout.%s.HasFlare", Name->Get(), LayoutNames[i]);
		parser.AddValue(key, &Layouts[i].HasFlare);
		for (int button = 0; button < ButtonCount; button++) {
			formatf(key, sizeof(key), "%s.Layout.%s.Text.%s", Name->Get(), LayoutNames[i], ButtonNames[button]);
			Layouts[i].Text[button].FileIO(parser, key);
		}
	}
	for (i = 0; i < TransitionCount; i++) {
		formatf(key, sizeof(key), "%s.Timing.%s.PositionTimingX", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].PositionTimingX);
		formatf(key, sizeof(key), "%s.Timing.%s.PositionTimingY", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].PositionTimingY);
		formatf(key, sizeof(key), "%s.Timing.%s.PositionDelay", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].PositionDelay);
		formatf(key, sizeof(key), "%s.Timing.%s.PositionXBeforeY", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].PositionXBeforeY);
		formatf(key, sizeof(key), "%s.Timing.%s.TopBarAlphaTiming", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].TopBarAlphaTiming);
		formatf(key, sizeof(key), "%s.Timing.%s.TopBarAlphaDelay", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].TopBarAlphaDelay);
		formatf(key, sizeof(key), "%s.Timing.%s.BottomBarAlphaTiming", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].BottomBarAlphaTiming);
		formatf(key, sizeof(key), "%s.Timing.%s.BottomBarAlphaDelay", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].BottomBarAlphaDelay);
		formatf(key, sizeof(key), "%s.Timing.%s.ButtonPosSwitchDelay", Name->Get(), TransitionNames[i]);
		parser.AddValue(key, &Timings[i].ButtonPosSwitchDelay);
	}
}

// 0x004388B0
mcFePerimeter::mcFePerimeter(const char *name, int priority) : mcUiPerimeter(name, priority), CurrentLayout(LayoutMainMenu),
	CurrentTransition(ToWaitForPlayers), PositionXEnd(0.0f), PositionYEnd(0.0f), TopBarAlphaEnd(0.0f), BottomBarAlphaEnd(0.0f),
	ButtonPosSwitchTime(0.0f), ButtonsCleared(false), StopSound(0), StopSoundPlayed(true), Silent(true)
{
	// The memory manager fills new memory, so what nobody sets was true in the original.
	ButtonsSwitched = true;
	FileHasPositions = false;
	FileHasColors = false;
	int i;
	for (i = 0; i < LayoutCount; i++) {
		Layouts[i].TopPosX = -256.0f;
		Layouts[i].TopPosY = -40.0f;
		Layouts[i].BottomPosX = 0.0f;
		Layouts[i].BottomPosY = 207.0f;
		Layouts[i].TopBarAlpha = 1.0f;
		Layouts[i].BottomBarAlpha = 1.0f;
		Layouts[i].HasFlare = false;
	}
	for (i = 0; i < TransitionCount; i++) {
		Timings[i].PositionTimingX = 0.24f;
		Timings[i].PositionTimingY = 0.24f;
		Timings[i].PositionDelay = 0.7f;
		Timings[i].PositionXBeforeY = true;
		Timings[i].TopBarAlphaTiming = 0.24f;
		Timings[i].BottomBarAlphaTiming = 0.24f;
		Timings[i].TopBarAlphaDelay = 1.0f;
		Timings[i].BottomBarAlphaDelay = 0.0f;
		Timings[i].ButtonPosSwitchDelay = 1.5f;
	}
	Current = Layouts[LayoutMainMenu];
	Last = Current;
	StopSound = NEW sndControl("ui:visor");
	StopSound->SetGroup(AUDIOMGR->PauseGroup);
}

// 0x00438A90
void mcFePerimeter::SetTranslatedButton(int button, const char *identifier, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	Buttons[button]->SetTranslatedText(identifier, !ButtonsCleared, receiver, event, method);
}

// 0x00438AF0
void mcFePerimeter::SetButton(int button, const wchar_t *text, bool fade, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method)
{
	Buttons[button]->SetText(text, fade ? true : !ButtonsCleared, receiver, event, method);
}

// 0x00438B60
void mcFePerimeter::Update()
{
	if (IsActive()) {
		float time = datTimeManager::GetElapsedTime();
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::Perimeter, false));
			SetBarColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::PerimeterBars, false));
			SetGlowColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::PerimeterGlow, false));
			SetButtonColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::PerimeterButtonTexts, false));
		}

		float startX = PositionXEnd - Timings[CurrentTransition].PositionTimingX;
		float progress = Max(0.0f, Min(1.0f, (time - startX) / (PositionXEnd - startX)));
		progress = EaseInOut(progress);
		float topPosX = Lerp(progress, Last.TopPosX, Layouts[CurrentLayout].TopPosX * RenderScale);
		Current.TopPosX = topPosX;
		float bottomPosX = Lerp(progress, Last.BottomPosX, Layouts[CurrentLayout].BottomPosX * RenderScale);
		Current.BottomPosX = bottomPosX;
		float startY = PositionYEnd - Timings[CurrentTransition].PositionTimingY;
		progress = Max(0.0f, Min(1.0f, (time - startY) / (PositionYEnd - startY)));
		progress = EaseInOut(progress);
		float topPosY = Lerp(progress, Last.TopPosY, Layouts[CurrentLayout].TopPosY);
		Current.TopPosY = topPosY;
		float bottomPosY = Lerp(progress, Last.BottomPosY, Layouts[CurrentLayout].BottomPosY);
		Current.BottomPosY = bottomPosY;
		SetTopPosition(Current.TopPosX, Current.TopPosY);
		SetBottomPosition(Current.BottomPosX, Current.BottomPosY);

		if (!StopSoundPlayed && (time > startX || time > startY)) {
			StopSound->Stop();
			StopSound->Play();
			StopSoundPlayed = true;
		}

		int i;
		if (time > ButtonPosSwitchTime && !ButtonsSwitched) {
			for (i = 0; i < ButtonCount; i++)
				Buttons[i]->UseNewText();
			ShowButtons();
			ButtonsCleared = false;
			ButtonsSwitched = true;
		}
		for (i = 0; i < ButtonCount; i++) {
			if (time > ButtonPosSwitchTime)
				Current.Text[i] = Layouts[CurrentLayout].Text[i];
			else
				Current.Text[i] = Last.Text[i];
			SetButtonPosition(i, Current.Text[i].XPos, Current.Text[i].YPos, Current.Text[i].RightAligned);
		}

		if (Timings[CurrentTransition].TopBarAlphaTiming > 0.0f) {
			float start = TopBarAlphaEnd - Timings[CurrentTransition].TopBarAlphaTiming;
			progress = Max(0.0f, Min(1.0f, (time - start) / (TopBarAlphaEnd - start)));
			progress = EaseInOut(progress);
		} else {
			progress = 1.0f;
		}
		Current.TopBarAlpha = Lerp(progress, Last.TopBarAlpha, Layouts[CurrentLayout].TopBarAlpha);
		SetTopBarOpacity(Current.TopBarAlpha);
		if (Timings[CurrentTransition].BottomBarAlphaTiming > 0.0f) {
			float start = BottomBarAlphaEnd - Timings[CurrentTransition].BottomBarAlphaTiming;
			progress = Max(0.0f, Min(1.0f, (time - start) / (BottomBarAlphaEnd - start)));
			progress = EaseInOut(progress);
		} else {
			progress = 1.0f;
		}
		Current.BottomBarAlpha = Lerp(progress, Last.BottomBarAlpha, Layouts[CurrentLayout].BottomBarAlpha);
		SetBottomBarOpacity(Current.BottomBarAlpha);
	}
	mcUiPerimeter::Update();
}

// 0x004390B0
void mcFePerimeter::SetLayout(int layout, int transition, bool animate)
{
	if (CurrentLayout != layout) {
		mcFEHub *hub = HUB;
		float time = datTimeManager::GetElapsedTime();
		ClearButtons();
		Last = Current;
		CurrentLayout = layout;
		CurrentTransition = transition;
		ButtonsSwitched = false;
		if (animate) {
			PositionXEnd = Timings[transition].PositionTimingX + (time + Timings[transition].PositionDelay);
			PositionYEnd = time + (Timings[transition].PositionDelay + Timings[transition].PositionTimingY);
			if (Timings[transition].PositionXBeforeY)
				PositionYEnd += Timings[transition].PositionTimingX;
			else
				PositionXEnd += Timings[transition].PositionTimingY;
			TopBarAlphaEnd = time + Timings[transition].TopBarAlphaDelay + Timings[transition].TopBarAlphaTiming;
			BottomBarAlphaEnd = time + Timings[transition].BottomBarAlphaDelay + Timings[transition].BottomBarAlphaTiming;
			ButtonPosSwitchTime = time + Timings[transition].ButtonPosSwitchDelay;
			HideButtons();
			StopSoundPlayed = Silent;
		} else {
			PositionXEnd = time;
			PositionYEnd = time;
			TopBarAlphaEnd = time;
			BottomBarAlphaEnd = time;
			ButtonPosSwitchTime = time;
			StopSoundPlayed = true;
		}
		// The exe has the flag for the temporaries of a conditional expression, which if and else do not give.
		Layouts[CurrentLayout].HasFlare ? hub->GetFlare()->Show(!animate) : hub->GetFlare()->Hide(!animate);
		Silent = false;
	}
}
