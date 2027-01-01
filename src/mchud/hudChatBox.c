#include "mchud/hudChatBox.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/racestate.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "vector/mathutil.h"
#include "vector/vector4.h"


static float LineAlpha = 0.8f;

hudChatBoxShared *hudChatBox::Shared;

// 0x0049E340
hudChatBox::Line::Line()
{
	Text = 0;
	Color.Set(1.0f, 1.0f, 1.0f);
	Height = 0;
	State = OFF;
	Age = 0.0f;
}

// 0x0049E370
hudChatBox::Line::~Line()
{
	delete Text;
}

// 0x0049E380
void hudChatBox::Line::Init(int maxLength)
{
#line 47
	Text = NEW char[maxLength + 1];
	Text[0] = 0;
	Height = 0;
}

// 0x0049E3B0
int hudChatBox::Line::Measure(txtFormat *format)
{
	USES_UNICODE;
	Shared->Font->Draw(0.0f, 0.0f, UNICODE_COPY(Text), 1.0f, 1.0f, format, true, 0);
	Height = format->Height;
	return Height;
}

// 0x0049E430
void hudChatBox::Line::Show()
{
	State = FADE_IN;
	Age = 0.0f;
}

// 0x0049E440
bool hudChatBox::Line::Update()
{
	if (State == OFF)
		return false;
	Age += RACESTATE->Seconds;
	switch (State) {
	case FADE_IN:
		if (Age >= Shared->FadeInLength) {
			State = ON;
			Age = 0.0f;
		}
		break;
	case ON:
		if (Age >= Shared->OnLength) {
			State = FADE_OUT;
			Age = 0.0f;
		}
		break;
	case FADE_OUT:
		if (Age >= Shared->FadeOutLength) {
			State = OFF;
			Age = 0.0f;
			Height = 0;
			return false;
		}
		break;
	}
	return true;
}

// 0x0049E4D0
void hudChatBox::Line::Draw(txtFormat *format, bool measureOnly)
{
	USES_UNICODE;
	Vector4 color;
	switch (State) {
	case OFF:
		return;
	case FADE_IN:
		color.Set(Color, Age / Shared->FadeInLength * LineAlpha);
		break;
	case ON:
		color.Set(Color, 1.0f);
		break;
	case FADE_OUT:
		color.Set(Color, (1.0f - Age / Shared->FadeOutLength) * LineAlpha);
		break;
	}
	const wchar_t *text = UNICODE_COPY(Text);
	format->Color = PackColor(color);
	Shared->Font->Draw(0.0f, 0.0f, text, 1.0f, 1.0f, format, measureOnly, 0);
}

// 0x0049E620
void hudChatBox::KillShared()
{
	delete Shared;
	Shared = 0;
}

// 0x0049E640
void hudChatBox::AddLine(const char *text, const Vector3 &color)
{
	Displayf("Inside hudChatBox::AddLine - %s", text);
	int length = 0;
	const hudChatBoxShared *shared = Shared;
	char *dest = Lines[Next].Text;
	const char *src = text;
	Lines[Next].Color = color;
	while (*src && length != MaxLength) {
		*dest++ = *src++;
		length++;
	}
	*dest = 0;
	Lines[Next].Show();
	txtFormat format;
	format.SetBox(shared->Top, shared->Bottom + 20, shared->Left, shared->Right);
	format.Flags |= txtFormat::WORD_WRAP;
	Scroll += Lines[Next].Measure(&format);
	Next = (Next + 1) % NumLines;
}

// 0x0049E740
void hudChatBox::Update()
{
	const hudChatBoxShared *shared = Shared;
	Height = 0;
	for (int i = 0; i < NumLines; i++) {
		Line &line = Lines[(Next - i + NumLines) % NumLines];
		line.Update();
		Height += line.Height;
	}
	Scroll = Max(Scroll - RACESTATE->Seconds * shared->ScrollRate, 0.0f);
}

// 0x0049E7C0
void hudChatBox::Draw()
{
	const hudChatBoxShared *shared = Shared;
	txtFormat format;
	format.SetBox(shared->Top, shared->Bottom + 20, shared->Left, shared->Right);
	int scroll = (int)Scroll;
	format.SetPosition(shared->Left, shared->Bottom - Height + scroll);
	format.Flags |= txtFormat::WORD_WRAP | txtFormat::NEW_LINE;
	int y = shared->Bottom + scroll;
	for (int i = 0; i < NumLines; i++) {
		Line &line = Lines[(NumLines - i + Next) % NumLines];
		y -= line.Height;
		format.SetPosition(shared->Left, y);
		line.Draw(&format, false);
	}
}

// 0x0049E880
hudChatBoxShared::hudChatBoxShared()
{
	LoadOnce("chatbox");
	Font = txtGetFontTex("chat", false);
	Top = 20;
	Bottom = 160;
	Left = 60;
	Right = 452;
	FadeInLength = 1.0f;
	OnLength = 10.0f;
	FadeOutLength = 1.0f;
	ScrollRate = 1.0f;
}

// 0x0049E910
hudChatBoxShared::~hudChatBoxShared()
{
	txtFreeFontTex(Font);
}

// 0x0049E930
void hudChatBoxShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Left", &Left);
	parser.AddValue("Right", &Right);
	parser.AddValue("Top", &Top);
	parser.AddValue("Bottom", &Bottom);
	parser.AddValue("FadeInLength", &FadeInLength);
	parser.AddValue("OnLength", &OnLength);
	parser.AddValue("FadeOutLength", &FadeOutLength);
	parser.AddValue("ScrollRate", &ScrollRate);
}

// 0x0049EA00
hudChatBox::hudChatBox(int maxLength, int numLines)
{
#line 194
	Lines = NEW Line[numLines];
	for (int i = 0; i < numLines; i++)
		Lines[i].Init(maxLength);
	Next = 0;
	Scroll = 0.0f;
	Height = 0;
	NumLines = numLines;
	MaxLength = maxLength;
}

// 0x0049EAA0
hudChatBox::~hudChatBox()
{
	delete[] Lines;
}

// 0x0049EB00
void hudChatBox::InitShared()
{
#line 221
	Shared = NEW hudChatBoxShared;
	Shared->Load();
}
