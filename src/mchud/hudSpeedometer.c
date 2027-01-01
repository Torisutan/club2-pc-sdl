// The file name is ours.
#include "mchud/hudSpeedometer.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "text/fonttex.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"
#include "vehicle/sim.h"
#include "vehicle/transmission.h"


// 0x004A4E50
void hudSpeedometer::SetFormat()
{
	Format.Bottom = 50;
	Format.Right = 100;
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A4E80
void hudSpeedometer::SetMetric(bool metric)
{
	Metric = metric;
}

// 0x004A4E90
void hudSpeedometer::PositionChanged()
{
	SetFormat();
}

// 0x004A4EA0
hudSpeedometerShared::hudSpeedometerShared()
	: RegularColor(0.5f, 0.5f, 0.5f, 0.2f), HighlightColor(0.8f, 0.8f, 0.8f, 1.0f), LowerHighlightThreshold(0.0f), UpperHighlightThreshold(1.0f)
{
	LoadOnce("speedometer");
}

// 0x004A4F20
void hudSpeedometerShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("LowerHighlightThresholdFactor", &LowerHighlightThreshold);
	parser.AddValue("UpperHighlightThresholdFactor", &UpperHighlightThreshold);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("HighlightColor", &HighlightColor);
}

// 0x004A4F90
hudSpeedometerSharedNumViewports::hudSpeedometerSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A4FC0
hudSpeedometer::hudSpeedometer() : Font(0), Sim(0)
{
	Metric = false;
	SetFormat();
}

// 0x004A5080
hudSpeedometer::~hudSpeedometer()
{
	txtFreeFontTex(Font);
}

// 0x004A50F0
void hudSpeedometer::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "speedometer");
	char file[100];
	formatf(file, sizeof(file), "speedometer_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	Sim = GetPlayer(player)->GetCar()->Sim;
	SetMetric(CurrentRace.Players[player].GetSpeedometer() != 0);
	SetReady(true);
}

// 0x004A5660
void hudSpeedometerSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

// 0x004A4C90
void hudSpeedometer::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	float speed = Sim->GetSpeed();
	float highSpeed = Sim->Transmission->High * 1.609344f;	// km/h
	highSpeed = highSpeed * 0.2778f;                     // m/s
	float amount;
	if (speed <= Shared->LowerHighlightThreshold * highSpeed)
		amount = 0.0f;
	else
		amount = Min(1.0f, (speed / highSpeed - Shared->LowerHighlightThreshold) /
			(Shared->UpperHighlightThreshold - Shared->LowerHighlightThreshold));
	Vector4 color, highlight;
	color.Scale(Shared->RegularColor, 1.0f - amount);
	highlight.Scale(Shared->HighlightColor, amount);
	color.Add(highlight);
	Format.Color = PackColor(color);
	char text[16];
	if (Metric)
		formatf(text, sizeof(text), "%03i", (int)(Sim->GetSpeed() * 3.6f));
	else
		formatf(text, sizeof(text), "%03i", (int)(Sim->GetSpeed() * 2.237f));
	Format.SetScale(SharedNumViewports->Scaling, SharedNumViewports->Scaling);
	Format.SetPosition(0, 0);
	Font->Draw(X - 100, Y, UNICODE_COPY(text), 1.0f, 1.0f, &Format, false, 0);
}
