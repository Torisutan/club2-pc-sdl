// The file name is in the exe, next to its allocations.
#include "text/subtitles.h"
#include "text/csv.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/parser.h"
#include "data/stream.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

// 0x005E1BC0
int SplitCsvLine(const char *line, int count, int size, ...)
{
	va_list args;
	va_start(args, size);
	int columns = 0;
	while (columns < count) {
		int length = 0;
		char *column = va_arg(args, char *);
		bool quoted = false;
		while (*line && *line != '\n' && *line != '\r' && (quoted || *line != ',')) {
			if (*line == '"')
				quoted = !quoted;
			else if (length < size - 1)
				column[length++] = *line;
			line++;
		}
		column[length] = 0;
		columns++;
		if (*line != ',')
			break;
		line++;
	}
	return columns;
}

// 0x005E1C50
txtSubtitles::~txtSubtitles()
{
	for (int i = 0; i < MaxLines; i++)
		if (Lines[i].Start != 100000.0f)
			for (int j = 0; j < NumLanguages; j++)
				delete[] Lines[i].Text[j];
	delete Format;
	txtFreeFontTex(Font);
}

// 0x005E1CC0
void txtSubtitles::SetBox(int top, int bottom, int left, int right, bool wordWrap, bool center)
{
	Format->Flags = 0;
	if (wordWrap)
		Format->Flags |= txtFormat::WORD_WRAP;
	if (center)
		Format->Flags = Format->Flags & ~(txtFormat::LEFT | txtFormat::RIGHT) | txtFormat::CENTER;
	Format->SetBox(top, bottom, left, right);
	Format->SetPosition(0, 0);
}

// The name is not used.
// 0x005E1D30
void txtSubtitles::SetFont(const char *name)
{
	Font = txtGetFontTex("navigator_large", false);
}

// Reads a table with the columns: start, English, Spanish, French, German, Italian, whether it is a thought, end. A time is in seconds or
// hours:minutes:seconds:hundredths. The line "time correction" moves the ones after it.
// 0x005E1D50
bool txtSubtitles::LoadLines(const char *movie)
{
	char name[128];
	strcpy(name, movie);
	if (strstr(movie, ".txt") || strstr(movie, ".pss"))
		name[strlen(movie) - 4] = 0;

	Stream *stream = ASSETP->Open("tune/subtitle", name, "csv", false, true);
	if (stream) {
		char buffer[1536];
		fgets(buffer, sizeof(buffer), stream);
		float correction = 0.0f;
		int count = 0;
		while (fgets(buffer, sizeof(buffer), stream)) {
			char start[256], english[256], spanish[256], french[256], german[256], italian[256], thought[256], end[256];
			start[0] = end[0] = thought[0] = english[0] = spanish[0] = french[0] = german[0] = italian[0] = 0;
			SplitCsvLine(buffer, 8, 256, start, english, spanish, french, german, italian, thought, end);

			float startTime, endTime;
			char *startColon = strchr(start, ':');
			char *endColon = strchr(end, ':');
			if (!startColon) {
				startTime = atof(start);
				endTime = atof(end);
			} else {
				if (strlen(start) != 11) {
					Errorf("Badly formed time stamp in %s.sub (%s)", name, start);
					stream->Close();
					return true;
				}
				startColon[3] = 0;
				startTime = (float)atof(startColon + 1) * 60.0f;
				startColon[6] = '.';
				startTime += atof(startColon + 4);

				if (strlen(end) != 11) {
					Errorf("Badly formed time stamp in %s.sub (%s)", name, end);
					break;
				}
				// This was meant to read the end, but it reads the start again.
				endColon[3] = 0;
				endTime = (float)atof(startColon + 1) * 60.0f;
				endColon[6] = '.';
				endTime += atof(startColon + 4);
			}

			if (!stricmp(english, "time correction")) {
				correction += startTime;
			} else {
				startTime += correction;
				endTime += correction;
				Lines[count].Start = startTime;
				Lines[count].End = endTime;
#line 201
				Lines[count].Text[txtLanguage::ENGLISH] = StringDuplicate(english, __FILE__, __LINE__);
				Lines[count].Text[txtLanguage::SPANISH] = StringDuplicate(spanish, __FILE__, __LINE__);
				Lines[count].Text[txtLanguage::FRENCH] = StringDuplicate(french, __FILE__, __LINE__);
				Lines[count].Text[txtLanguage::GERMAN] = StringDuplicate(german, __FILE__, __LINE__);
				Lines[count].Text[txtLanguage::ITALIAN] = StringDuplicate(italian, __FILE__, __LINE__);
				Lines[count].Thought = !stricmp("TRUE", thought);
				count++;
			}
		}
		stream->Close();
		return true;
	}
	return false;
}

#define PACK_COLOR(color) \
	((((int)((color).w * 255.0f) << 8 | (int)((color).x * 255.0f)) << 8 | (int)((color).y * 255.0f)) << 8 | (int)((color).z * 255.0f))

// 0x005E2120
void txtSubtitles::Draw()
{
	if (Current < 0 || Time > Lines[Current].End)
		return;

	if (Lines[Current].Thought)
		Format->Color = PACK_COLOR(ThoughtColor);
	else
		Format->Color = PACK_COLOR(TalkColor);

	char buffer[256];
	formatf(buffer, sizeof(buffer), "%s", Lines[Current].Text[Language]);
	USES_UNICODE;
	wchar_t *text = UNICODE_COPY(buffer);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetColorWrite(true, true);
	Format->SetPosition(0, 0);
	Font->Draw(gfxPipeline::m_iWidth * Position.x, gfxPipeline::m_iHeight * Position.y, text, 1.0f, 1.0f, Format, false, 0);
}

// 0x005E2300
void txtSubtitles::Update()
{
	float seconds = datTimeManager::GetSeconds();
	Displayf("-----------------------------------------*****Seconds = %f", seconds);
	Time += seconds;
	if (Time >= Lines[Current + 1].Start) {
		Current++;
		Displayf("Advancing to %i at %f", Current, Time);
	}
}

// 0x005E2380
void txtSubtitles::FileIO(datParser &parser)
{
	parser.AddValue("Position", &Position);
	parser.AddValue("Talk Color", &TalkColor);
	parser.AddValue("Thought Color", &ThoughtColor);
}

// 0x005E23E0
txtSubtitles::txtSubtitles()
{
	for (int i = 0; i < MaxLines; i++) {
		Lines[i].Start = 100000.0f;
		Lines[i].Thought = false;
	}
	Current = -1;
	Unknown2B4 = 10;
	Position.x = 0.0f;
	Position.y = 0.88f;
	Time = 0.0f;
	Font = 0;
#line 79
	Format = NEW txtFormat;
	SetBox(0, gfxPipeline::m_iHeight, 0, gfxPipeline::m_iWidth, true, true);
	ThoughtColor.x = 0.75f;
	ThoughtColor.y = 0.9f;
	ThoughtColor.z = 0.95f;
	ThoughtColor.w = 1.0f;
	TalkColor.x = 1.0f;
	TalkColor.y = 1.0f;
	TalkColor.z = 1.0f;
	TalkColor.w = 1.0f;
}
