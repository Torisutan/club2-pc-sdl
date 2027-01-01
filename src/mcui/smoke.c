// The file name is in the exe, next to the allocations. Cell::Move (0x0045CB40) and DrawVelocities (0x0045D9F0) are in
// docs/wip/mcui_smoke.c. The names of the functions are ours.
#include "mcui/smoke.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"


// #line gives an allocation its original line number, which the exe holds.

// 0x0045CB20
void mcUiSmoke::Cell::Reset()
{
	Temperature = 0.0f;
	Velocity.Zero();
	Pressure = LastPressure = 0.0f;
	Divergence = 0.0f;
	TexCoord.Zero();
}


// 0x0045CB40
void mcUiSmoke::Cell::Move(const mcUiSmoke *smoke, const Cell *old)
{
	const Cell *left = old - 1;
	const Cell *right = old + 1;
	const Cell *below = old - smoke->Columns;
	const Cell *above = old + smoke->Columns;

	float a = old->Velocity.x + left->Velocity.x;
	float b = right->Velocity.x + old->Velocity.x;
	float cross = (above->Velocity.x + old->Velocity.x) * (right->Velocity.y + old->Velocity.y);
	float lastCross = (below[1].Velocity.y + below->Velocity.y) * (below->Velocity.x + old->Velocity.x);
	Vector2 force;
	force.x = a * a - b * b + lastCross - cross;
	a = old->Velocity.y + below->Velocity.y;
	b = above->Velocity.y + old->Velocity.y;
	lastCross = (above[-1].Velocity.x + left->Velocity.x) * (left->Velocity.y + old->Velocity.y);
	force.y = a * a - b * b + lastCross - cross;
	force.Scale(smoke->InvCellSize * 0.25f);

	Vector2 spread;
	spread.Add(right->Velocity, left->Velocity);
	spread.Add(above->Velocity);
	spread.Add(below->Velocity);
	spread.x -= old->Velocity.x * 4.0f;
	spread.y -= old->Velocity.y * 4.0f;
	float viscosity = smoke->Viscosity * smoke->InvCellSize * smoke->InvCellSize * 0.01f;
	force.x += viscosity * spread.x;
	force.y += viscosity * spread.y;

	float flowHeat = ((left->Temperature + old->Temperature) * left->Velocity.x - (right->Temperature + old->Temperature) * old->Velocity.x +
		(below->Temperature + old->Temperature) * below->Velocity.y - (above->Temperature + old->Temperature) * old->Velocity.y) *
		smoke->InvCellSize * 0.5f;
	float spreadHeat = (above->Temperature + below->Temperature + right->Temperature + left->Temperature - old->Temperature * 4.0f) *
		smoke->ThermalDiffusion * smoke->InvCellSize * smoke->InvCellSize;
	Temperature = (flowHeat + spreadHeat) * datTimeManager::GetSeconds() + old->Temperature;
	force.y += ((above->Temperature + old->Temperature) * 0.5f - smoke->TemperatureAmbient) * smoke->ThermalBuoyancy;

	Vector2 flow, sum;
	flow.Add(left->TexCoord, old->TexCoord);
	flow.Scale(left->Velocity.x);
	sum.Add(right->TexCoord, old->TexCoord);
	flow.AddScaled(sum, -old->Velocity.x);
	sum.Add(below->TexCoord, old->TexCoord);
	flow.AddScaled(sum, below->Velocity.y);
	sum.Add(above->TexCoord, old->TexCoord);
	flow.AddScaled(sum, -old->Velocity.y);
	TexCoord.AddScaled(old->TexCoord, flow, datTimeManager::GetSeconds() * smoke->InvCellSize * 0.5f);
	Velocity.AddScaled(old->Velocity, force, datTimeManager::GetSeconds());
	if (sqrtf(Velocity.Mag2()) > smoke->CellSize * smoke->MaxVelocity) {
		Velocity.Normalize();
		Velocity.Scale(smoke->CellSize * smoke->MaxVelocity);
	}
}

// 0x0045CE30
void mcUiSmoke::Cell::ComputeDivergence(const mcUiSmoke *smoke)
{
	const Cell *left = this - 1;
	const Cell *below = this - smoke->Columns;
	Divergence = ((Velocity.x - left->Velocity.x) + (Velocity.y - below->Velocity.y)) * smoke->InvCellSize;
	LastPressure = 0.0f;
}

// 0x0045CE70
void mcUiSmoke::Cell::RelaxPressure(const mcUiSmoke *smoke)
{
	const Cell *left = this - 1;
	const Cell *right = this + 1;
	const Cell *below = this - smoke->Columns;
	const Cell *above = this + smoke->Columns;
	float size = smoke->CellSize;
	float source = -(Divergence * size * size);
	float sum = below->LastPressure + above->LastPressure + right->LastPressure + left->LastPressure;
	Pressure = (smoke->Relaxation + 1.0f) * (sum + source) * 0.25f - LastPressure * smoke->Relaxation;
}

// 0x0045CED0
void mcUiSmoke::Cell::ApplyPressure(const mcUiSmoke *smoke)
{
	const Cell *right = this + 1;
	const Cell *above = this + smoke->Columns;
	Vector2 change;
	change.x = right->Pressure - Pressure;
	change.y = above->Pressure - Pressure;
	change.Scale(smoke->InvCellSize);
	Velocity.Subtract(change);
}

// 0x0045CF20
gfxTexture *mcUiSmoke::Render(const Vector4 &color)
{
	gfxTexture *source = Picture;
	gfxTexture *target = TargetA;
	if (source == target)
		target = TargetB;
	gfxBlendSet lastBlendSet = gfxRenderState::GetBlendSet();
	bool lastZTest = gfxRenderState::GetZTestEnable();
	gfxCompare lastAlphaCompare = gfxRenderState::GetAlphaCompare();
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	Vector4 blendColor;
	blendColor.Set(BlendColor);
	const gfxTexture *lastTarget = gfxPipeline::GetRenderTarget();
	const gfxTexture *lastDepth = gfxPipeline::GetDepthTarget();
	gfxRenderState::SetBlendSet((gfxBlendSet)3, 0x80);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	blendColor.x *= color.x;
	blendColor.y *= color.y;
	blendColor.z *= color.z;
	blendColor.w = color.w;
	gfxPipeline::SetViewport(TargetViewport);
	gfxPipeline::SetRenderTarget(target, 0, 0);
	gfxRenderState::SetTexture(source);
	gfxDrawRect(0, 0, target->Width, target->Height, SourceZoneX, SourceZoneY, source->Width - SourceZoneX, source->Height - SourceZoneY,
		PackColor(blendColor), 0, 0, 0.0f);
	gfxPipeline::SetRenderTarget(lastTarget, lastDepth, 0);
	gfxRenderState::SetZTestEnable(lastZTest);
	gfxRenderState::SetBlendSet(lastBlendSet, 0x80);
	gfxRenderState::SetAlphaCompare(lastAlphaCompare);
	gfxPipeline::SetViewport(lastViewport);
	return target;
}

// 0x0045D100
void mcUiSmoke::SetBlendColor(const Vector4 &color)
{
	BlendColor.Set(color);
}

// 0x0045D130
void mcUiSmoke::SetBackgroundBlendColor(const Vector3 &color)
{
	BackgroundBlendColor.Set(color);
}

// 0x0045D160
void mcUiSmoke::Reset()
{
	int i;
	for (i = 0; i < CellCount; i++)
		Cells[i].Reset();
	for (i = 0; i < CellCount; i++)
		LastCells[i].Reset();
	for (int y = 0; y < Rows; y++) {
		float t = (float)y / (Rows - 1);
		for (int x = 0; x < Columns; x++) {
			float s = (float)x / (Columns - 1);
			Cells[y * Columns + x].TexCoord.Set(s, t);
			LastCells[y * Columns + x].TexCoord.Set(s, t);
		}
	}
}

// 0x0045D280
void mcUiSmoke::ClearTargets()
{
	const gfxTexture *lastTarget = gfxPipeline::GetRenderTarget();
	const gfxTexture *lastDepth = gfxPipeline::GetDepthTarget();
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(TargetViewport);
	gfxPipeline::SetRenderTarget(TargetA, 0, 0);
	if (StartsWithPicture) {
		gfxRenderState::SetTexture(FirstPicture);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZTestEnable(false);
		gfxRenderState::SetCull(gfxCullNone);
		vglBegin(gfxTriangleFan, 4);
		vglColor(0xffffffff);
		vglTexCoord2f(0.0f, 1.0f);
		vgl_VERTEX_VCT1(0.0f, 1.0f, 0.0f);
		vglTexCoord2f(1.0f, 1.0f);
		vgl_VERTEX_VCT1(1.0f, 1.0f, 0.0f);
		vglTexCoord2f(1.0f, 0.0f);
		vgl_VERTEX_VCT1(1.0f, 0.0f, 0.0f);
		vglTexCoord2f(0.0f, 0.0f);
		vgl_VERTEX_VCT1(0.0f, 0.0f, 0.0f);
		vglEnd();
	} else
		gfxPipeline::Clear(gfxPipeline::CLEAR_COLOR, 0xff000000, 1.0f, 0);
	gfxPipeline::SetRenderTarget(TargetB, 0, 0);
	gfxPipeline::Clear(gfxPipeline::CLEAR_COLOR, 0xff000000, 1.0f, 0);
	gfxPipeline::SetRenderTarget(lastTarget, lastDepth, 0);
	gfxPipeline::SetViewport(lastViewport);
	Picture = TargetA;
	OddFrame = true;
}

// 0x0045D470
void mcUiSmoke::DrawSource(int index)
{
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	SourceViewport->SetWindow(X, Y, DisplayWidth, DisplayHeight, -1.0f, 1.0f);
	gfxPipeline::SetViewport(SourceViewport);
	gfxRenderState::SetTexture(0);
	vglBegin(gfxLineStrip, 5);
	vglColor(0xffff00ff);
	vgl_VERTEX_VCT1(Sources[index].PosX - Sources[index].Width * 0.5f, Sources[index].PosY - Sources[index].Height * 0.5f, 0.0f);
	vgl_VERTEX_VCT1(Sources[index].PosX + Sources[index].Width * 0.5f, Sources[index].PosY - Sources[index].Height * 0.5f, 0.0f);
	vgl_VERTEX_VCT1(Sources[index].PosX + Sources[index].Width * 0.5f, Sources[index].PosY + Sources[index].Height * 0.5f, 0.0f);
	vgl_VERTEX_VCT1(Sources[index].PosX - Sources[index].Width * 0.5f, Sources[index].PosY + Sources[index].Height * 0.5f, 0.0f);
	vgl_VERTEX_VCT1(Sources[index].PosX - Sources[index].Width * 0.5f, Sources[index].PosY - Sources[index].Height * 0.5f, 0.0f);
	vglEnd();
	gfxPipeline::SetViewport(lastViewport);
}

// 0x0045D670
void mcUiSmoke::DrawTemperatures()
{
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(GridViewport);
	GridViewport->SetWindow(X, Y, DisplayWidth, DisplayHeight, -1.0f, 1.0f);
	float y = (Rows - 1) * CellSize * -0.5f;
	for (int row = 0; row < Rows - 1; row++) {
		float x = (Columns - 1) * CellSize * -0.5f;
		vglBegin(gfxTriangleStrip, Columns * 2);
		vglColor(0xffffffff);
		for (int column = 0; column < Columns; column++) {
			float gray = Clamp(Cells[(row + 1) * Columns + column].Temperature, 0.0f, 1.0f);
			vglColor3f(gray, gray, gray);
			vgl_VERTEX_VCT1(x, y + CellSize, 0.0f);
			gray = Clamp(Cells[row * Columns + column].Temperature, 0.0f, 1.0f);
			vglColor3f(gray, gray, gray);
			vgl_VERTEX_VCT1(x, y, 0.0f);
			x += CellSize;
		}
		vglEnd();
		y += CellSize;
	}
	gfxPipeline::SetViewport(lastViewport);
}

// 0x0045D8D0
void mcUiSmoke::DrawSmoke()
{
	gfxRenderState::SetTexture(Picture);
	gfxDrawRect(X, Y, X + DisplayWidth, Y + DisplayHeight, 0, Picture->Height, Picture->Width, 0, PackColor(BlendColor), 0, 0, 0.0f);
}

// 0x0045D940
void mcUiSmoke::DrawBackground()
{
	gfxRenderState::SetTexture(Background);
	gfxDrawRect(X, Y, X + DisplayWidth, Y + DisplayHeight, 0, Picture->Height, Picture->Width, 0, PackColor(BackgroundBlendColor), 0, 0, 0.0f);
}


// 0x0045D9F0
void mcUiSmoke::DrawVelocities()
{
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(GridViewport);
	GridViewport->SetWindow(X, Y, DisplayWidth, DisplayHeight, -1.0f, 1.0f);
	gfxRenderState::SetTexture(0);
	Vector3 center;
	center.Set((float)(Columns - 1), (float)(Rows - 1), 0.0f);
	center.Scale(CellSize * 0.5f);
	for (int x = 1; x < Columns - 1; x++) {
		for (int y = 1; y < Rows - 1; y++) {
			const Cell &cell = Cells[y * Columns + x];
			Vector3 start;
			start.x = x;
			start.y = y;
			start.z = 0.0f;
			start.Scale(CellSize);
			start.Subtract(center);
			Vector3 end;
			end.x = start.x + cell.Velocity.x;
			end.y = start.y + cell.Velocity.y;
			end.z = 0.0f;
			vglBegin(gfxLines, 2);
			vglColor(0xffffffff);
			vgl_VERTEX_VCT1(start.x, start.y, start.z);
			vgl_VERTEX_VCT1(end.x, end.y, end.z);
			vglEnd();
		}
	}
	gfxPipeline::SetViewport(lastViewport);
}

// 0x0045DC20
void mcUiSmoke::MoveSmoke()
{
	const gfxTexture *lastTarget = gfxPipeline::GetRenderTarget();
	const gfxTexture *lastDepth = gfxPipeline::GetDepthTarget();
	gfxBlendSet lastBlendSet = gfxRenderState::GetBlendSet();
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(TargetViewport);
	if (Picture == TargetA)
		gfxPipeline::SetRenderTarget(TargetB, 0, 0);
	else
		gfxPipeline::SetRenderTarget(TargetA, 0, 0);
	gfxRenderState::SetCull(gfxCullNone);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetTexture(Picture);
	if (Picture == TargetA)
		vglColor3f(NonPSXColorOffset2, NonPSXColorOffset2, NonPSXColorOffset2);
	else
		vglColor3f(NonPSXColorOffset1, NonPSXColorOffset1, NonPSXColorOffset1);
	float s, t;
	for (int y = 0; y < Rows - 1; y++) {
		t = (float)y / (Rows - 1);
		vglBegin(gfxTriangleStrip, Columns * 2);
		for (int x = 0; x < Columns; x++) {
			s = (float)x / (Columns - 1);
			vglTexCoord2f(Cells[(y + 1) * Columns + x].TexCoord);
			vgl_VERTEX_VCT1(s, t + 1.0f / (Rows - 1), 0.0f);
			vglTexCoord2f(Cells[y * Columns + x].TexCoord);
			vgl_VERTEX_VCT1(s, t, 0.0f);
		}
		vglEnd();
	}
	if (SourcesHaveColors) {
		gfxRenderState::SetTexture(0);
		for (int i = 0; i < SourceCount; i++) {
			if (Sources[i].EnableColor) {
				Vector3 color;
				color = Sources[i].Color;
				float scale = mColorMultiplier;
				color.x *= scale;
				color.y *= scale;
				color.z *= scale;
				vglBegin(gfxTriangleFan, 4);
				vglColor3f(color.x, color.y, color.z);
				vgl_VERTEX_VCT1(Sources[i].PosX - Sources[i].Width * 0.5f, Sources[i].PosY - Sources[i].Height * 0.5f, 0.0f);
				vgl_VERTEX_VCT1(Sources[i].PosX + Sources[i].Width * 0.5f, Sources[i].PosY - Sources[i].Height * 0.5f, 0.0f);
				vgl_VERTEX_VCT1(Sources[i].PosX + Sources[i].Width * 0.5f, Sources[i].PosY + Sources[i].Height * 0.5f, 0.0f);
				vgl_VERTEX_VCT1(Sources[i].PosX - Sources[i].Width * 0.5f, Sources[i].PosY + Sources[i].Height * 0.5f, 0.0f);
				vglEnd();
			}
		}
	}
	if (Picture == TargetA)
		Picture = TargetB;
	else
		Picture = TargetA;
	gfxPipeline::SetRenderTarget(lastTarget, lastDepth, 0);
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetBlendSet(lastBlendSet, 0x80);
	gfxPipeline::SetViewport(lastViewport);
	for (int row = 0; row < Rows; row++) {
		t = (float)row / (Rows - 1);
		for (int column = 0; column < Columns; column++) {
			s = (float)column / (Columns - 1);
			Cells[row * Columns + column].TexCoord.Set(s, t);
			LastCells[row * Columns + column].TexCoord.Set(s, t);
		}
	}
}

// 0x0045E190
void mcUiSmoke::ApplySource(const Source &source)
{
	int top = (int)((source.PosY - source.Height * 0.5f) * Rows);
	int right = (int)((source.PosX + source.Width * 0.5f) * Columns);
	int bottom = (int)((source.PosY + source.Height * 0.5f) * Rows);
	int left = (int)((source.PosX - source.Width * 0.5f) * Columns);
	for (int x = left; x <= right; x++) {
		for (int y = top; y <= bottom; y++) {
			if (x >= 1 && x < Columns - 1 && y >= 1 && y < Rows - 1) {
				if (source.EnableTemperature)
					Cells[y * Columns + x].Temperature = source.Temperature;
				if (source.EnableVelocityX)
					Cells[y * Columns + x].Velocity.x = source.Velocity.x;
				if (source.EnableVelocityY)
					Cells[y * Columns + x].Velocity.y = source.Velocity.y;
			}
		}
	}
}

// 0x0045E530
void mcUiSmoke::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	char key[160];
	formatf(key, sizeof(key), "%s.DisplayWidth", Name->Get());
	parser.AddValue(key, &DisplayWidth);
	formatf(key, sizeof(key), "%s.DisplayHeight", Name->Get());
	parser.AddValue(key, &DisplayHeight);
	formatf(key, sizeof(key), "%s.BlendColor", Name->Get());
	parser.AddValue(key, &BlendColor);
	formatf(key, sizeof(key), "%s.BackgroundBlendColor", Name->Get());
	parser.AddValue(key, &BackgroundBlendColor);
	formatf(key, sizeof(key), "%s.SourceZoneX", Name->Get());
	parser.AddValue(key, &SourceZoneX);
	formatf(key, sizeof(key), "%s.SourceZoneY", Name->Get());
	parser.AddValue(key, &SourceZoneY);
	formatf(key, sizeof(key), "%s.NumSamples", Name->Get());
	parser.AddValue(key, &NumSamples);
	formatf(key, sizeof(key), "%s.Relaxation", Name->Get());
	parser.AddValue(key, &Relaxation);
	formatf(key, sizeof(key), "%s.Viscosity", Name->Get());
	parser.AddValue(key, &Viscosity);
	formatf(key, sizeof(key), "%s.ThermalDiffusion", Name->Get());
	parser.AddValue(key, &ThermalDiffusion);
	formatf(key, sizeof(key), "%s.ThermalBuoyancy", Name->Get());
	parser.AddValue(key, &ThermalBuoyancy);
	formatf(key, sizeof(key), "%s.NumberOfSimulationIterationsPerFrame", Name->Get());
	parser.AddValue(key, &NumberOfSimulationIterationsPerFrame);
	formatf(key, sizeof(key), "%s.MaxVelocity", Name->Get());
	parser.AddValue(key, &MaxVelocity);
	formatf(key, sizeof(key), "%s.TemperatureAmbient", Name->Get());
	parser.AddValue(key, &TemperatureAmbient);
	formatf(key, sizeof(key), "%s.TemperatureBottom", Name->Get());
	parser.AddValue(key, &TemperatureBottom);
	formatf(key, sizeof(key), "%s.TemperatureTop", Name->Get());
	parser.AddValue(key, &TemperatureTop);
	formatf(key, sizeof(key), "%s.TemperatureLeft", Name->Get());
	parser.AddValue(key, &TemperatureLeft);
	formatf(key, sizeof(key), "%s.TemperatureRight", Name->Get());
	parser.AddValue(key, &TemperatureRight);
	formatf(key, sizeof(key), "%s.mColorMultiplier", Name->Get());
	parser.AddValue(key, &mColorMultiplier);
	formatf(key, sizeof(key), "%s.PSXColorOffset1", Name->Get());
	parser.AddValue(key, &PSXColorOffset1);
	formatf(key, sizeof(key), "%s.PSXColorOffset2", Name->Get());
	parser.AddValue(key, &PSXColorOffset2);
	formatf(key, sizeof(key), "%s.PSXColorOffsetDisableTime", Name->Get());
	parser.AddValue(key, &PSXColorOffsetDisableTime);
	formatf(key, sizeof(key), "%s.PSXColorOffsetPauseTime", Name->Get());
	parser.AddValue(key, &PSXColorOffsetPauseTime);
	formatf(key, sizeof(key), "%s.PSXColorOffsetTime", Name->Get());
	parser.AddValue(key, &PSXColorOffsetTime);
	formatf(key, sizeof(key), "%s.NonPSXColorOffset1", Name->Get());
	parser.AddValue(key, &NonPSXColorOffset1);
	formatf(key, sizeof(key), "%s.NonPSXColorOffset2", Name->Get());
	parser.AddValue(key, &NonPSXColorOffset2);
	for (int i = 0; i < SourceCount; i++) {
		formatf(key, sizeof(key), "%s.Source.%d.PosX", Name->Get(), i);
		parser.AddValue(key, &Sources[i].PosX);
		formatf(key, sizeof(key), "%s.Source.%d.PosY", Name->Get(), i);
		parser.AddValue(key, &Sources[i].PosY);
		formatf(key, sizeof(key), "%s.Source.%d.Widht", Name->Get(), i);
		parser.AddValue(key, &Sources[i].Width);
		formatf(key, sizeof(key), "%s.Source.%d.Height", Name->Get(), i);
		parser.AddValue(key, &Sources[i].Height);
		formatf(key, sizeof(key), "%s.Source.%d.EnableTemperature", Name->Get(), i);
		parser.AddValue(key, &Sources[i].EnableTemperature);
		formatf(key, sizeof(key), "%s.Source.%d.Temperature", Name->Get(), i);
		parser.AddValue(key, &Sources[i].Temperature);
		formatf(key, sizeof(key), "%s.Source.%d.EnableVelocityX", Name->Get(), i);
		parser.AddValue(key, &Sources[i].EnableVelocityX);
		formatf(key, sizeof(key), "%s.Source.%d.EnableVelocityY", Name->Get(), i);
		parser.AddValue(key, &Sources[i].EnableVelocityY);
		formatf(key, sizeof(key), "%s.Source.%d.Velocity", Name->Get(), i);
		parser.AddValue(key, &Sources[i].Velocity);
		formatf(key, sizeof(key), "%s.Source.%d.EnableColor", Name->Get(), i);
		parser.AddValue(key, &Sources[i].EnableColor);
		formatf(key, sizeof(key), "%s.Source.%d.Color", Name->Get(), i);
		parser.AddValue(key, &Sources[i].Color);
	}
}

// 0x0045ED50
mcUiSmoke::Source::Source() : PosX(0), PosY(0), Width(0.05f), Height(0.05f), Velocity(0, 0), Temperature(0), Color(1.0f, 1.0f, 1.0f),
	EnableVelocityX(false), EnableVelocityY(false), EnableTemperature(false), EnableColor(false)
{
}

// 0x0045ED90
mcUiSmoke::Cell::Cell()
{
	Reset();
}

// 0x0045EDA0
mcUiSmoke::~mcUiSmoke()
{
	delete CellsA;                                       // new[], but the exe calls the delete of a single object
	delete CellsB;
	if (TargetB)
		gfxReleaseTexture(TargetB);
	if (TargetA)
		gfxReleaseTexture(TargetA);
	if (FirstPicture)
		gfxReleaseTexture(FirstPicture);
	if (Background)
		gfxReleaseTexture(Background);
	if (TargetViewport)
		TargetViewport->Release();
	if (GridViewport)
		GridViewport->Release();
	if (SourceViewport)
		SourceViewport->Release();
}

// 0x0045EE90
void mcUiSmoke::Init()
{
	Columns = 18;
	Rows = 14;
	CellCount = Columns * Rows;
#line 270
	CellsA = NEW Cell[CellCount];
	CellsB = NEW Cell[CellCount];
	Cells = CellsA;
	LastCells = CellsB;
	CellSize = 3.0f / (18 - 2);
	InvCellSize = 1.0f / CellSize;
	float height = (float)Rows / Columns * 3.0f;
	GridViewport = gfxPipeline::CreateViewport();
	GridViewport->Ortho(-1.5f, 1.5f, height * -0.5f, height * 0.5f, -1.0f, 1.0f);
	SourceViewport = gfxPipeline::CreateViewport();
	SourceViewport->Ortho(0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 1.0f);
	Reset();
}

// 0x0045EFF0
void mcUiSmoke::Draw()
{
	if (Visible) {
		gfxBlendSet lastBlendSet = gfxRenderState::GetBlendSet();
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		if (ClearPending) {
			ClearTargets();
			ClearPending = false;
		}
		if (!EveryOtherFrame || OddFrame)
			MoveSmoke();
		if (ShowBackground)
			DrawBackground();
		if (ShowTemperatures)
			DrawTemperatures();
		else
			DrawSmoke();
		if (ShowVelocities)
			DrawVelocities();
		if (ShowSources) {
			for (int i = 0; i < SourceCount; i++)
				DrawSource(i);
		} else if (ShowSelectedSource)
			DrawSource(SelectedSource);
		gfxRenderState::SetBlendSet(lastBlendSet, 0x80);
		OddFrame ^= true;
	}
}

// 0x0045F0E0
void mcUiSmoke::ApplySources()
{
	for (int i = 0; i < SourceCount; i++)
		ApplySource(Sources[i]);
}

// 0x0045F110
void mcUiSmoke::ApplyMoreSources()
{
	for (int i = 0; i < MoreSourceCount; i++)
		ApplySource(MoreSources[i]);
}

// 0x0045F150
mcUiSmoke::mcUiSmoke(const char *name, int priority) : uiVisual(name, 0, 0, 0), CellsA(0), CellsB(0), Cells(0), LastCells(0), MoreSourceCount(0), TemperatureAmbient(0),
	TemperatureBottom(0), TemperatureTop(0), TemperatureLeft(0), TemperatureRight(0), Picture(0), TargetA(0), TargetB(0), FirstPicture(0), Background(0),
	TargetViewport(0), GridViewport(0), SourceViewport(0), NumberOfSimulationIterationsPerFrame(7), ClearPending(true), DisplayWidth(400),
	DisplayHeight(200), BlendColor(1.0f, 1.0f, 1.0f, 1.0f), BackgroundBlendColor(1.0f, 1.0f, 1.0f), OddFrame(true), SourceZoneX(0),
	SourceZoneY(0), mColorMultiplier(1.0f), Unknown638(true), SelectedSource(0), PSXColorOffset1(0), PSXColorOffset2(0),
	PSXColorOffsetDisableTime(20.0f), PSXColorOffsetTime(1.6f), PSXColorOffsetPauseTime(0.3f), NonPSXColorOffset1(1.0f),
	NonPSXColorOffset2(1.0f), Time(0), ShowSources(false), ShowSelectedSource(false)
{
	SetTuned(true);
	SetFileFromMaster(true);
	AddToMaster(priority);
	CellCount = 0;
	Columns = Rows = 0;
	CellSize = 1.0f;
	InvCellSize = 1.0f;
	NumSamples = 1;
	Viscosity = 0.01f;
	ThermalDiffusion = 0.001f;
	ThermalBuoyancy = 0.05f;
	Relaxation = 0.0f;
	MaxVelocity = 1.0f;
	TargetA = gfxCreateRenderTarget(256, 128, 5, 0);
	TargetB = gfxCreateRenderTarget(256, 128, 5, 0);
	Picture = TargetA;
	TargetViewport = gfxPipeline::CreateViewport();
	TargetViewport->Ortho(0.5f / 256, 1.0f + 0.5f / 256, 1.0f + 0.5f / 128, 0.5f / 128, -1.0f, 1.0f);
	Unknown5F4 = false;
	SourcesHaveColors = true;
	StartsWithPicture = false;
	ShowTemperatures = false;
	ShowVelocities = false;
	ShowBackground = true;
	EveryOtherFrame = true;
	FirstPicture = gfxGetTexture("ui_bkg_smoke", true, false);
	Background = gfxGetTexture("ui_bkg_smoke", true, false);
}

// 0x0045F440
void mcUiSmoke::Simulate()
{
	ApplySources();
	ApplyMoreSources();
	int x, y;
	for (x = 0; x < Columns; x++) {
		Cells[(Rows - 2) * Columns + x].Velocity.y = 0.0f;
		Cells[(Rows - 1) * Columns + x].Temperature = TemperatureTop;
		Cells[(Rows - 1) * Columns + x].Velocity.Set(0.0f, 0.0f);
		Cells[x].Temperature = TemperatureBottom;
		Cells[x].Velocity.Set(0.0f, 0.0f);
	}
	for (y = 0; y < Rows; y++) {
		Cells[y * Columns + Columns - 2].Velocity.x = 0.0f;
		Cells[y * Columns + Columns - 1].Temperature = TemperatureRight;
		Cells[y * Columns + Columns - 1].Velocity.Set(0.0f, 0.0f);
		Cells[y * Columns].Temperature = TemperatureLeft;
		Cells[y * Columns].Velocity.Set(0.0f, 0.0f);
	}
	LastCells = Cells;
	Cells = Cells == CellsA ? CellsB : CellsA;
	for (y = 1; y < Rows - 1; y++) {
		Cell *cell = &Cells[y * Columns + 1];
		Cell *old = &LastCells[y * Columns + 1];
		for (x = 1; x < Columns - 1; x++)
			(cell++)->Move(this, old++);
	}
	for (y = 1; y < Rows - 1; y++) {
		Cell *cell = &Cells[y * Columns + 1];
		for (x = 1; x < Columns - 1; x++)
			(cell++)->ComputeDivergence(this);
	}
	for (int i = 0; i < NumSamples; i++) {
		for (y = 1; y < Rows - 1; y++) {
			Cell *cell = &Cells[y * Columns + 1];
			for (x = 1; x < Columns - 1; x++)
				(cell++)->RelaxPressure(this);
		}
		for (y = 1; y < Rows - 1; y++) {
			Cells[y * Columns].Pressure = Cells[y * Columns + 1].Pressure;
			Cells[y * Columns + Columns - 1].Pressure = Cells[y * Columns + Columns - 2].Pressure;
		}
		for (x = 1; x < Rows - 1; x++) {     // Columns is meant
			Cells[x].Pressure = Cells[Columns + x].Pressure;
			Cells[(Rows - 1) * Columns + x].Pressure = Cells[(Rows - 2) * Columns + x].Pressure;
		}
		for (y = 0; y < Rows; y++) {
			Cell *cell = &Cells[y * Columns];
			for (x = 0; x < Columns; x++) {
				cell->LastPressure = cell->Pressure;
				cell++;
			}
		}
	}
	for (y = 1; y < Rows - 1; y++) {
		Cell *cell = &Cells[y * Columns + 1];
		for (x = 1; x < Columns - 1; x++)
			(cell++)->ApplyPressure(this);
	}
}

// 0x0045F8C0
void mcUiSmoke::Update()
{
	uiVisual::Update();
	Time += datTimeManager::GetSeconds();
	for (int i = 0; i < NumberOfSimulationIterationsPerFrame; i++)
		Simulate();
}
