#include "mceffects/mcspotlight.h"

#include "core/new.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mceffects/mceffects.h"
#include "mceffects/mcparticlefog.h"
#include "mcgame/mcdata.h"


float FogGlow = 0.01f;                                    // 0x00662DF4, the color of a beam in fog. Our name.
bool DrawBeams;                                           // 0x006B0CE8. Our name.
char *Unknown006B0CEC;                             // 0x006B0CEC
mcSpotlightBeam *FirstBeam;                               // 0x006B0CFC. Our name.
gfxTexture *Textures[8];                           // 0x006B0D04. Our name; nothing loads them.

// 0x0050AEC0
mcSpotlight::mcSpotlight()
{
	Unknown28 = false;
	Color.Zero();
	YScale = 1.0f;
	HighBeamYScale = 1.0f;
	Sharpness = 0.95f;
	Falloff = 1.0f;
	AimTweak.Zero();
	HighBeamTweak.Zero();
}

// 0x0050AF10
const char *mcSpotlight::GetClassName()
{
	return "mcSpotlight";
}

// 0x0050AF50
void mcSpotlight::FileIO(datParser &parser)
{
	parser.AddValue("falloff", &Falloff);
	parser.AddValue("sharpness", &Sharpness);
	parser.AddValue("yscale", &YScale);
	parser.AddValue("m_hiBeamYScale", &HighBeamYScale);
	parser.AddValue("m_aimTweak", &AimTweak.x);
	parser.AddValue("m_hiBeamTweak", &HighBeamTweak.x);
	parser.AddValue("brightness", &Color.w);
	parser.AddValue("colorr", &Color.x);
	parser.AddValue("colorg", &Color.y);
	parser.AddValue("colorb", &Color.z);
}

// 0x0050B040
mcSpotlightBeam::mcSpotlightBeam()
{
	Offset.Identity();
	DrawBeams = true;
	HighBeam = false;
	Unknown004 = 8;
	Material = gfxMaterial::FlatWhite;
	Material2 = gfxMaterial::FlatWhite;
	Model = 0;
	Unknown008 = true;
#line 157 "mcspotlight.cpp"
	Settings = NEW mcSpotlight;
}

// 0x0050B120
mcSpotlightBeam::~mcSpotlightBeam()
{
	if (Model)
		gfxReleaseModel(Model);
	delete Settings;
}

// 0x0050B150
void mcSpotlightBeam::Init(float, float, int, int, const char *name)
{
	Length = Width = 1.0f;
	Settings->SetName(name);
	Settings->SetUnknown08(1);
	Settings->Load();
	Layers = 0;
}

// 0x0050B190
void mcSpotlightBeam::ResetLayers()
{
	Layers = 4;
}

// 0x0050B1A0
void mcSpotlightBeam::Add(const Matrix34 &matrix, int order)
{
	Matrix = matrix;
	Order = order;
	Next = 0;
	mcSpotlightBeam *beam = FirstBeam;
	if (!beam) {
		FirstBeam = this;
	} else if (order <= beam->Order) {
		Next = beam;
		FirstBeam = this;
	} else {
		while (beam) {
			if (!beam->Next) {
				beam->Next = this;
				return;
			}
			if (order <= beam->Next->Order) {
				Next = beam->Next;
				beam->Next = this;
				return;
			}
			beam = beam->Next;
		}
	}
}

// 0x0050B250
void mcSpotlightBeam::GetAim(Matrix34 &matrix)
{
	matrix.Set(Offset);
	if (HighBeam)
		matrix.RotateX(Settings->AimTweak.x + Settings->HighBeamTweak.x);
	else
		matrix.RotateX(Settings->AimTweak.x);
}

// 0x0050B2F0
void mcSpotlightBeam::Draw()
{
	if (!DrawBeams || Order == 3)
		return;
	int layers = Layers;
	float scale = 0.0f;
	if (Order == 2)
		scale = 0.33f;
	else if (Order == 1)
		scale = 0.66f;
	else if (Order == 0)
		scale = 1.0f;
	Layers = (int)(Layers * scale);
	if (!Layers) {
		Layers = layers;
		return;
	}
	Matrix34 matrix;
	matrix.Identity();
	matrix = Offset;
	matrix.Dot(Matrix);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetZTestEnable(true);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetTexture(0);
	gfxCompare compare = gfxRenderState::GetZCompare();
	gfxRenderState::SetZCompare(gfxCompareGreaterEqual);
	Matrix34 world, shape;
	world.Identity();
	shape.Identity();
	Vector4 color;
	color = Settings->Color;
	color.y *= 0.3f;
	if (HighBeam) {
		shape.RotateX(Settings->AimTweak.x + Settings->HighBeamTweak.x);
		shape.Scale(2.0f, Settings->YScale + Settings->HighBeamYScale, 2.0f);
	} else {
		shape.RotateX(Settings->AimTweak.x);
		shape.Scale(1.0f, Settings->GetYScale(), 1.0f);
	}
	float glow = mcParticleFog::IsInsideAny(matrix.d) ? FogGlow : 0.0f;
	Matrix34 oldShape = shape;
	float weight = 1.0f / Layers;
	color.y *= weight;
	gfxRenderState::SetBlendSet(gfxBlendAddAll, 0x80);
	glow += color.y;
	gfxRenderState::SetColor(PackColor(glow, glow, glow, color.y));
	gfxRenderState::SetCull(gfxCullClockwise);
	for (int i = 0; i < Layers; i++) {
		shape.Scale(Settings->Sharpness, Settings->Sharpness, Settings->GetFalloff());
		world.Dot(shape, matrix);
		gfxRenderState::SetWorld(world);
		gfxRenderState::SetCull(gfxCullCounterClockwise);
		gfxRenderState::SetBlendOp(gfxBlendOpAdd);
		Model->Draw(Model->Shaders, 1);
		gfxRenderState::SetCull(gfxCullClockwise);
		gfxRenderState::SetBlendOp(gfxBlendOpReverseSubtract);
		Model->Draw(Model->Shaders, 1);
	}
	shape.Set(oldShape);
	gfxRenderState::SetColor(0xffffffff);
	Layers = layers;
	gfxRenderState::SetBlendOp(gfxBlendOpAdd);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetZCompare(compare);
}

#define RELEASE_TEXTURE(texture) if (texture) { texture->Release(); texture = 0; }	// ours

// 0x0050B780
void FreeSpotlights()
{
	if (Unknown006B0CEC) {
		delete[] Unknown006B0CEC;
		Unknown006B0CEC = 0;
	}
	RELEASE_TEXTURE(Textures[7]);
	RELEASE_TEXTURE(Textures[5]);
	RELEASE_TEXTURE(Textures[6]);
	RELEASE_TEXTURE(Textures[4]);
	RELEASE_TEXTURE(Textures[1]);
	RELEASE_TEXTURE(Textures[3]);
	RELEASE_TEXTURE(Textures[0]);
	RELEASE_TEXTURE(Textures[2]);
}

// 0x0050B920
void DrawHeadlights()
{
	if (CurrentRace.GetNumPlayers() > 1) {
		FirstBeam = 0;
		return;
	}
	for (mcSpotlightBeam *beam = FirstBeam; beam; beam = beam->Next)
		beam->Draw();
	FirstBeam = 0;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcSpotlightBeam::Unknown5C3560()
{
}
