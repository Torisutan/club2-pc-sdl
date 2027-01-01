// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/credits.h"
#include "mcfe/hub.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/parser.h"
#include "data/stream.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "text/csv.h"
#include "text/fonttex.h"
#include "ui/base.h"
#include "ui/timer.h"
#include "ui/windowedrendering.h"
#include <stdlib.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

class mcFeGameCreditsWidgets : public datRefCount {
public:
	uiRef<uiTimer> Timer;                // +0x08
};

// 0x00442E60
mcFeGameCredits::Entry::Entry()
{
	Name[0] = Title[0] = Text1[0] = Text2[0] = 0;
	NumLines = 0;
	Next = 0;
}

// Reads a table with a line for each entry: title of the page, name, number of texts, two texts.
// 0x00442E90
void mcFeGameCredits::Load(const char *name)
{
	char fileName[128];
	strcpy(fileName, name);
	if (strstr(name, ".txt"))
		fileName[strlen(name) - 4] = 0;
	Stream *stream = ASSETP->Open("tune", fileName, "csv", false, true);
	if (stream) {
		unsigned char row = 1;
		unsigned char page = 0;
		char line[320];
		char lastTitle[MaxText];
		while (fgets(line, sizeof(line), stream)) {
#line 113
			Entry *entry = NEW Entry;
			char title[MaxText];
			char personName[MaxText];
			char numLines[16];                           // smaller than MaxText, an error of the original
			char text1[MaxText];
			char text2[MaxText];
			title[0] = personName[0] = numLines[0] = text1[0] = text2[0] = 0;
			SplitCsvLine(line, 5, MaxText, title, personName, numLines, text1, text2);
			strcpy(entry->Title, title);
			if (row > LastRow || strncmp(title, lastTitle, strlen(title))) {
				page++;
				row = 1;
				formatf(lastTitle, sizeof(lastTitle), "%s", title);
			}
			strcpy(entry->Name, personName);
			entry->NumLines = atoi(numLines);
			strcpy(entry->Text1, text1);
			strcpy(entry->Text2, text2);
			entry->Row = row;
			entry->Page = page;
			entry->Unknown001 = 1;
			row++;
			if (entry->NumLines)
				row++;
			NumPages = page;
			if (FirstEntry)
				LastEntry->Next = entry;
			else
				FirstEntry = entry;
			LastEntry = entry;
		}
		stream->Close();
	}
}

// 0x00443110
void mcFeGameCredits::ResetColors()
{
	Colors[LayerNext].Set(FullFadedText);
	Colors[LayerCurrent].Set(BackgroundText);
	Colors[LayerPrevious].Set(ForegroundText);
	Colors[LayerNext].Scale(255.0f);
	Colors[LayerCurrent].Scale(255.0f);
	Colors[LayerPrevious].Scale(255.0f);
	TextColors[LayerNext].Set(FullFadedText);
	TextColors[LayerCurrent].Set(BackgroundText);
	TextColors[LayerPrevious].Set(TitleText);
	TextColors[LayerNext].Scale(255.0f);
	TextColors[LayerCurrent].Scale(255.0f);
	TextColors[LayerPrevious].Scale(255.0f);
	Scales[LayerNext] = 0.4f;
	Scales[LayerCurrent] = 0.6f;
	Scales[LayerPrevious] = 0.8f;
}

// 0x00443400
void mcFeGameCredits::UpdateColors()
{
	float fadeOut = Time * 2.0f;                         // the exe has both products
	fadeOut *= 0.5f;
	if (Progress > 1.0f)
		Progress = 1.0f;
	if (fadeOut > 1.0f)
		fadeOut = 1.0f;
	if (!Visible) {
		Colors[LayerNext].Lerp(fadeOut, BackgroundText, FullFadedText);
		Colors[LayerCurrent].Lerp(fadeOut, ForegroundText, FullFadedText);
		Colors[LayerPrevious].Lerp(fadeOut, LastText, FullFadedText);
		TextColors[LayerNext].Lerp(fadeOut, BackgroundText, FullFadedText);
		TextColors[LayerCurrent].Lerp(fadeOut, ForegroundText, FullFadedText);
		TextColors[LayerPrevious].Lerp(fadeOut, LastText, FullFadedText);
	} else {
		Colors[LayerNext].Lerp(Progress, FullFadedText, BackgroundText);
		Colors[LayerCurrent].Lerp(Progress, BackgroundText, ForegroundText);
		Colors[LayerPrevious].Lerp(fadeOut, ForegroundText, FullFadedText);
		TextColors[LayerNext].Lerp(Progress, FullFadedText, BackgroundText);
		TextColors[LayerCurrent].Lerp(Progress, BackgroundText, TitleText);
		TextColors[LayerPrevious].Lerp(fadeOut, TitleText, FullFadedText);
	}
	Colors[LayerNext].Scale(255.0f);
	Colors[LayerCurrent].Scale(255.0f);
	Colors[LayerPrevious].Scale(255.0f);
	TextColors[LayerNext].Scale(255.0f);
	TextColors[LayerCurrent].Scale(255.0f);
	TextColors[LayerPrevious].Scale(255.0f);
}

// 0x00443B00
void mcFeGameCredits::UpdateScales()
{
	float currentStep = ScaleStep * 0.001f;
	float previousStep = ScaleStep * 0.001f;             // the same again, as in the exe
	Scales[LayerNext] += BGScaleStep * 0.001f;
	if (Scales[LayerNext] > 0.6f)
		Scales[LayerNext] = 0.6f;
	Scales[LayerCurrent] += currentStep;
	if (Scales[LayerCurrent] > 0.8f)
		Scales[LayerCurrent] = 0.8f;
	Scales[LayerPrevious] += previousStep;
	if (Scales[LayerPrevious] > 1.8f)
		Scales[LayerPrevious] = 1.8f;
}

// 0x00443B90
void mcFeGameCredits::GoToFirstPage()
{
	Entry *entry = FirstEntry;
	CurrentPage = entry;
	NextPage = 0;
	unsigned char page = entry->Page;
	do {
		if (entry->Page != page) {
			if (!NextPage)
				NextPage = entry;
			PreviousPage = entry;
			page = entry->Page;
		}
		entry = entry->Next;
	} while (entry);
	ResetColors();
}

// 0x00443BD0
void mcFeGameCredits::GoToNextPage()
{
	Entry *entry = FirstEntry;
	unsigned char current = NextPage->Page;
	unsigned char previous = CurrentPage->Page;
	unsigned char next = current + 1;
	if (next > NumPages)
		next = 1;
	PreviousPage = 0;
	CurrentPage = 0;
	NextPage = 0;
	while (entry) {
		if (!NextPage && entry->Page == next)
			NextPage = entry;
		else if (!CurrentPage && entry->Page == current)
			CurrentPage = entry;
		else if (!PreviousPage && entry->Page == previous)
			PreviousPage = entry;
		entry = entry->Next;
	}
	ResetColors();
}

// 0x00443C60
void mcFeGameCredits::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	parser.AddValue("Time step", &TimeStep);
	parser.AddValue("Color step", &ColorStep);
	parser.AddValue("Scale step", &ScaleStep);
	parser.AddValue("BG Scale step", &BGScaleStep);
	parser.AddValue("Column Width", &ColumnWidth);
	parser.AddValue("Row Height", &RowHeight);
	parser.AddValue("Top Left", &TopLeft);
	parser.AddValue("Foreground Text", &ForegroundText);
	parser.AddValue("Background Text", &BackgroundText);
	parser.AddValue("Full Faded Text", &FullFadedText);
	parser.AddValue("Title Text", &TitleText);
	parser.AddValue("Title Top", &TitleTop);
	parser.AddValue("Column Left", &ColumnLeft);
}

// 0x00443DC0
mcFeGameCredits::mcFeGameCredits(const char *name, int priority) : mcUiGroup(name, priority, 0)
{
	UnknownC4 = 0;
	UnknownC8 = 1;
	NextPage = 0;
	PreviousPage = 0;
	CurrentPage = 0;
	FirstEntry = 0;
	Format.Flags = 0;
	Load("credits");
	ColorStep = 5;
	TitleTop = 60.0f;
	ColumnLeft = 0.0f;
	ColumnWidth = 115;
	RowHeight = 25;
	BGScaleStep = 1.0f;
	ScaleStep = 4.0f;
	TimeStep = 4.0f;
	TopLeft.Set(30.0f, 110.0f);
	FullFadedText.Set(0.08f, 0.33f, 0.5f, 0.2f);
	BackgroundText.Set(0.1f, 0.4f, 0.6f, 0.5f);
	ForegroundText.Set(1.0f, 1.0f, 1.0f, 1.0f);
	LastText.Set(0.1f, 0.4f, 0.6f, 0.5f);
	TitleText.Set(0.4f, 0.38f, 0.6f, 1.0f);
	Progress = 0.0f;
	Font = txtGetFontTex("navigator_largest", false);
	Font->SetHalfPixel(true);
	Visible = 0x80;
	GoToFirstPage();
	ResetColors();
}

// 0x00443FD0
void mcFeGameCredits::Show()
{
	Visible = true;
	Phase = PhaseWaiting;
	Time = 0.0f;
	Progress = 0.0f;
	GoToFirstPage();
	Items->Timer->Start();
}

// 0x00444000
void mcFeGameCredits::Hide()
{
	Visible = false;
	Items->Timer->Stop();
}

// 0x00444020
void mcFeGameCredits::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcFEHub *hub = HUB;
	mcUiGroup::HandleEvent(sender, event, data);
	if (event == uiInputCancel) {
		Time = 0.0f;
		Progress = 0.0f;
		hub->Back();
		Hide();
	} else if (event == uiInputAccept) {
		Time = 0.0f;
		Progress = 0.0f;
		Items->Timer->Stop();
		GoToNextPage();
		Items->Timer->Start();
	} else if (event == uiTimerExpired) {
		Time = 0.0f;
		Progress = 0.0f;
		Phase = Phase == PhaseWaiting ? PhaseFirst : PhaseRunning;
		GoToNextPage();
		Items->Timer->SetDuration(TimeStep, 0);
	}
}

// 0x00444100, Draw, is in docs/wip/mcfe_credits.c.

// 0x00444100
void mcFeGameCredits::Draw()
{
	USES_UNICODE;
	for (int layer = 0; layer < LayerCount; layer++) {
		if (!Visible && layer != LayerCurrent)
			continue;
		if (Phase == PhaseWaiting)
			continue;
		if (Phase == PhaseFirst && layer != LayerCurrent)
			continue;

		Entry *entry;
		float scale;
		if (layer == LayerNext) {
			entry = NextPage;
			scale = Scales[LayerNext];
			Format.Color = PackColor255(Colors[LayerNext]);
		} else if (layer == LayerCurrent) {
			entry = CurrentPage;
			scale = Scales[LayerCurrent];
			Format.Color = PackColor255(Colors[LayerCurrent]);
		} else {
			entry = PreviousPage;
			scale = Scales[LayerPrevious];
			Format.Color = PackColor255(Colors[LayerPrevious]);
		}
		int width = HUB->GetWindowMaster()->GetTextureWidth();
		width -= 25;
		int height = HUB->GetWindowMaster()->GetTextureHeight();
		Format.SetBox(0, height, 0, width);
		TitleTop = 100.0f;
		TopLeft.y = 115.0f;
		Format.SetAlign(txtFormat::CENTER);
		Format.SetPosition(0, 0);
		Font->Draw(0.0f, TitleTop, UNICODE_COPY(entry->Title), scale, scale, &Format, false, 0);

		unsigned char page = entry->Page;
		do {
			if (entry->Page != page)
				break;
			float y = entry->Row * RowHeight + TopLeft.y;
			if (layer == LayerNext) {
				scale = Scales[LayerNext];
				Format.Color = PackColor255(Colors[LayerNext]);
			} else if (layer == LayerCurrent) {
				scale = Scales[LayerCurrent];
				Format.Color = PackColor255(Colors[LayerCurrent]);
			} else {
				scale = Scales[LayerPrevious];
				Format.Color = PackColor255(Colors[LayerPrevious]);
			}
			Format.SetPosition(0, 0);
			const char *name = entry->Name;
			Font->Draw(0.0f, y, UNICODE_COPY(name), scale, scale, &Format, false, 0);
			if (entry->NumLines > 0) {
				y += 17.0f;
				if (layer == LayerNext)
					Format.Color = PackColor255(TextColors[LayerNext]);
				else if (layer == LayerCurrent)
					Format.Color = PackColor255(TextColors[LayerCurrent]);
				else
					Format.Color = PackColor255(TextColors[LayerPrevious]);
				Format.SetPosition(0, 0);
				const char *text1 = entry->Text1;
				Font->Draw(0.0f, y, UNICODE_COPY(text1), scale - 0.1f, scale, &Format, false, 0);
			}
			if (entry->NumLines == 2) {
				y += 15.0f;
				Format.SetPosition(0, 0);
				const char *text2 = entry->Text2;
				Font->Draw(0.0f, y, UNICODE_COPY(text2), scale - 0.1f, scale, &Format, false, 0);
			}
			entry = entry->Next;
		} while (entry);
	}
	mcUiGroup::Draw();
}

// 0x004446B0
void mcFeGameCredits::UpdatePerimeter()
{
	if (HUB->GetCurrentScreen() == mcFEHub::ScreenGameCredits && !HUB->IsChanging()) {
		mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
		const char *cancel = "";
		if (!IsMoving())
			cancel = "BT_back_to_previous_screen";
		perimeter->SetButton(mcUiPerimeter::ButtonAccept, "", true, 0, 0, &uiWidget::ReceiveEvent);
		perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancel, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
	}
}

// 0x00444770
mcFeGameCredits::~mcFeGameCredits()
{
	while (FirstEntry) {
		Entry *next = FirstEntry->Next;
		delete FirstEntry;
		FirstEntry = next;
	}
	DeleteWidgets();
	txtFreeFontTex(Font);
}

// 0x004447D0
void mcFeGameCredits::CreateWidgets()
{
#line 424
	mcFeGameCreditsWidgets *items = Items = NEW mcFeGameCreditsWidgets;
	mcUiGroup::CreateWidgets();
#line 427
	items->Timer = NEW uiTimer("creditTimer", TimeStep, true, true, 0);
	items->Timer->AddReceiver(this, uiTimerExpired, &uiWidget::ReceiveEvent);
}

// 0x0043D680, the same code as in mcFeNetErrorMessage
void mcFeGameCredits::DeleteWidgets()
{
	Items.Release();
	mcUiGroup::DeleteWidgets();
}

// 0x004448F0
void mcFeGameCredits::Update()
{
	if (IsActive()) {
		Time += datTimeManager::GetSeconds();
		Progress = Time / (TimeStep - 1.0f);
		if (Time > 0.7f && Phase < PhaseFirst)
			Phase = PhaseFirst;
		UpdateColors();
		UpdateScales();
		UpdatePerimeter();
		mcUiGroup::Update();
	}
}
