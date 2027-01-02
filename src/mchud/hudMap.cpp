// The file name is in the exe.
#include "mchud/hudMap.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcai/manager.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/carsim.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mclevel/level.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector2.h"
#include "mcai/brain.h"
#include "mcai/hookman.h"
#include "mcgame/const.h"
#include "mcgame/racectf.h"
#include "mcgame/racedetonate.h"
#include "mcgame/racehookmen.h"


// Turns the matrix around the y axis, so that its z axis points at x, z. Their length is 1.
inline void SetHeading(Matrix34 &matrix, float x, float z)
{
	matrix.a.Set(z, 0.0f, -x);
	matrix.b.Set(0.0f, 1.0f, 0.0f);
	matrix.c.Set(x, 0.0f, z);
}

// The corners of the texture with the map.
// 0x004A6080
void GetMapBounds(int city, Vector3 &min, Vector3 &max)
{
	switch (city) {
	case mcRaceConfig::CITY_LA:
		min.Set(-1900.0f, 0.0f, -1900.0f);
		max.Set(1550.0f, 0.0f, 1500.0f);
		break;
	case mcRaceConfig::CITY_PARIS:
		min.Set(-1600.0f, 0.0f, -1600.0f);
		max.Set(1500.0f, 0.0f, 1500.0f);
		break;
	case mcRaceConfig::CITY_TOKYO:
		min.Set(-1900.0f, 0.0f, -1900.0f);
		max.Set(1470.0f, 0.0f, 1470.0f);
		break;
	default:
		min = LEVEL->Min;
		max = LEVEL->Max;
		break;
	}
}

// 0x004A6150
void hudMap::Init(int player, hudHud *hud, int anchor)
{
	hudElement::Init(player, hud, anchor, "map");
	Vector3 min, max;
	GetMapBounds(CurrentRace.City, max, min);
	Left = max.x;
	Bottom = max.z;
	Right = min.x;
	Top = min.z;
	Width = min.x - max.x;
	Height = min.z - max.z;
	const char *name;
	switch (CurrentRace.City) {
	case mcRaceConfig::CITY_LA:
		name = "hud_map_la";
		break;
	case mcRaceConfig::CITY_PARIS:
		name = "hud_map_paris";
		break;
	default:
		Warningf("hudMap: no hud map defined for city %s.", CityNames[CurrentRace.City]);
		[[fallthrough]];
	case mcRaceConfig::CITY_TOKYO:
		name = "hud_map_tokyo";
		break;
	}
	CityTexture = gfxGetTexture(name, false, false);
	if (!CityTexture)
		return;
	IconTexture = gfxGetTexture("hud_map_damage", false, false);
	Viewport = gfxPipeline::CreateViewport();
	UpdateViewport();
	SetReady(true);
}

// 0x004A6240
void hudMap::Draw()
{
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetLighting(false);
}

// 0x004A6260
void hudMap::DrawCity(const Matrix44 &view, float opacity)
{
	gfxRenderState::SetCamera(view);
	vglBindTexture(CityTexture);
	vglBegin(gfxTriangleStrip, 4);
	vglColor((unsigned char)(opacity * 255.0f) << 24 | 0xFFFFFF);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(Right, 0.0f, Bottom);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(Right, 0.0f, Top);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(Left, 0.0f, Bottom);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(Left, 0.0f, Top);
	vglEnd();
}

// 0x004A63D0
void hudMap::DrawIcon(const Vector4 &color, const Matrix34 &matrix, float zoom, int left, int bottom, int width, int height)
{
	Vector3 heading(matrix.c.x, 0.0f, matrix.c.z);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
	float s0 = left * (1.0f / 256.0f);
	float s1 = (left + width) * (1.0f / 256.0f);
	float t0 = bottom * (1.0f / 256.0f);
	float t1 = (bottom + height) * (1.0f / 256.0f);
	heading.Normalize();
	Matrix34 world;
	SetHeading(world, heading.x, heading.z);
	world.d.Set(matrix.d);
	float scale = zoom * 1.5f / (MapScreenSize * Zoom);
	world.Scale(scale * Width, 0.0f, scale * Height);
	gfxRenderState::SetWorld(world);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglTexCoord2f(s1, t1);
	vgl_VERTEX_VCT1(1.0f, 0.0f, -1.0f);
	vglTexCoord2f(s1, t0);
	vgl_VERTEX_VCT1(1.0f, 0.0f, 1.0f);
	vglTexCoord2f(s0, t1);
	vgl_VERTEX_VCT1(-1.0f, 0.0f, -1.0f);
	vglTexCoord2f(s0, t0);
	vgl_VERTEX_VCT1(-1.0f, 0.0f, 1.0f);
	vglEnd();
	gfxRenderState::SetAlphaBlend(alphaBlend);
	gfxRenderState::SetBlendSet(blendSet, 0x80);
}

// 0x004A6660
bool hudMap::IsChasedByCops()
{
	return aiCopMgr::IsPursued(GetPlayer(Player));
}

// 0x004A6680
void hudMap::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
	parser.AddValue("MapScreenSize", &MapScreenSize);
}

// 0x004A66B0
void hudMap::PositionChanged()
{
	UpdateViewport();
}

// 0x004A66C0
hudMapSharedAllTypes::hudMapSharedAllTypes()
	: CheckpointIconBkgZoomMultiplier(1.5f), ActiveCheckpointBlinkSpeedModifier(5.0f), FlagBlinkSpeedModifier(5.0f), RacerIconBkgZoomMultiplier(1.5f),
	PlayerColor(0.8f, 0.2f, 0.2f, 1.0f), OtherHumansColor(0.8f, 0.2f, 0.8f, 1.0f), HookmanColor(0.8f, 0.2f, 0.2f, 1.0f),
	OpponentColor(0.2f, 0.8f, 0.8f, 1.0f), CopColor1(1.0f, 0.2f, 0.2f, 1.0f), CopColor2(0.2f, 0.2f, 1.0f, 1.0f),
	TeamRedIconColor(0.8f, 0.1f, 0.1f, 1.0f), TeamBlueIconColor(0.1f, 0.1f, 0.8f, 1.0f), RacerOutlineColor(0.0f, 0.0f, 0.0f, 1.0f),
	FlagColor(0.8f, 0.0f, 0.8f, 1.0f), UnknownC0(0.8f, 0.2f, 0.8f, 1.0f), UnknownD0(0.2f, 0.6f, 0.7f, 0.3f),
	ActiveCheckointColor(1.0f, 1.0f, 0.0f, 1.0f), InactiveCheckointColor(0.0f, 1.0f, 1.0f, 1.0f), LastCheckpointColor(0.8f, 0.1f, 0.0f, 1.0f),
	SecondNextCheckointColor(1.0f, 0.5f, 0.0f, 1.0f), RegularHeightBkgColor(0.0f, 0.0f, 0.0f, 1.0f), DifferentHeightBkgColor(0.8f, 0.8f, 0.8f, 1.0f)
{
	LoadOnce("map");
}

// 0x004A6910
void hudMapSharedAllTypes::TexDef::FileIO(datParser &parser, const char *name)
{
	char value[100];
	formatf(value, sizeof(value), "%s.Left", name);
	parser.AddValue(value, &Left);
	formatf(value, sizeof(value), "%s.Bottom", name);
	parser.AddValue(value, &Bottom);
	formatf(value, sizeof(value), "%s.Width", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Height", name);
	parser.AddValue(value, &Height);
}

// 0x004A69E0
void hudMapLocal::Init(int player, hudHud *hud, int anchor)
{
	hudMap::Init(player, hud, anchor);
	MaskTexture = gfxGetTexture("hud_map_damage", false, false);
	if (!MaskTexture)
		return;
	BorderTexture = gfxGetTexture("hud_map_damage", false, false);
	if (!BorderTexture)
		return;
	Sim = GetPlayer(player)->GetCar()->GetSim();
}

// 0x004A6A50
void hudMapLocal::UpdateViewport()
{
	if (Viewport) {
		Viewport->Ortho(-MapScreenSize * 0.5f, MapScreenSize * 0.5f, MapScreenSize * 0.5f, -MapScreenSize * 0.5f, -1.0f, 1.0f);
		Viewport->SetWindow(X, Y, MapScreenSize, MapScreenSize, 0.0f, 1.0f);
	}
}

// 0x004A6AD0
void hudMapLocal::Reset()
{
	int zoom = GetPlayer(Player)->GetCar()->GetInput()->Unknown40;
	const hudMapLocalShared *shared = Shared.operator->();
	switch (zoom) {
	case ZOOM_CLOSE:
		Zoom = shared->MapZoomClose;
		break;
	case ZOOM_MEDIUM:
		Zoom = shared->MapMedium;
		break;
	case ZOOM_FAR:
		Zoom = shared->MapZoomFar;
		break;
	case ZOOM_AUTO:
		Zoom = shared->MapZoomAutoClose;
		break;
	}
}


// 0x004A6B30
void hudMapLocal::ClampPosition(const Vector3 &position, const Vector3 &center, Vector3 &out)
{
	Vector3 delta(position.x - center.x, 0.0f, position.z - center.z);
	float aspect = Width / Height;
	float size = MapScreenSize;
	float radius = size / Shared->Tex.Width;
	radius *= Shared->BorderRadius;
	radius /= Zoom;
	radius = radius * (Width / size);
	out = position;
	float z = delta.z * aspect;
	float dist2 = z * z;
	dist2 += delta.x * delta.x;
	if (dist2 >= radius * radius) {
		delta.Normalize();
		float inverse = 1.0f / radius;
		float x = delta.x * inverse;
		z = delta.z * inverse * aspect;
		delta.Scale(sqrtf(1.0f / (x * x + z * z)));
		out = delta + center;
	}
	out.y = 0.0f;
}

// 0x004A6C60
void hudMapLocal::DrawBorder(const Vector2 &direction)
{
	const hudMapLocalShared *shared = Shared.operator->();
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	Matrix34 matrix;
	matrix.Identity();
	matrix.a.x = direction.y;
	matrix.a.y = -direction.x;
	matrix.b.x = direction.x;
	matrix.b.y = direction.y;
	Vector4 color;
	if (IsChasedByCops()) {
		Unrounded t = fabs(sin(datTimeManager::GetElapsedTime() * shared->CopWarningBlinkSpeedModifier));
		color.Lerp(t, shared->CopWarningBorderColor1, shared->CopWarningBorderColor2);
	} else {
		int type = CurrentRace.RaceType;
		int teams = CurrentRace.Teams;
		if ((type == mcRaceConfig::TYPE_CTF || type == mcRaceConfig::TYPE_DETONATE) && teams) {
			if (GetPlayer(Player)->Team == 1)
				color = shared->TeamRedBorderColor;
			else
				color = shared->TeamBlueBorderColor;
		} else
			color = shared->RegularBorderColor;
	}
	gfxRenderState::SetCamera(matrix);
	gfxRenderState::SetWorld(M34_IDENTITY);

	float s0 = (float)shared->Tex.BorderX / BorderTexture->Width;
	float s1 = ((float)shared->Tex.Width + shared->Tex.BorderX) / BorderTexture->Width;
	float t0 = (float)shared->Tex.BorderY / BorderTexture->Height;
	float t1 = ((float)shared->Tex.Height + shared->Tex.BorderY) / BorderTexture->Height;
	float size = MapScreenSize * shared->BorderScale * 0.5f;
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	vglBindTexture(BorderTexture);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglTexCoord2f(s1, t1);
	vgl_VERTEX_VCT1(size, -size, 0.0f);
	vglTexCoord2f(s1, t0);
	vgl_VERTEX_VCT1(size, size, 0.0f);
	vglTexCoord2f(s0, t1);
	vgl_VERTEX_VCT1(-size, -size, 0.0f);
	vglTexCoord2f(s0, t0);
	vgl_VERTEX_VCT1(-size, size, 0.0f);
	vglEnd();

	// The alpha of the mask keeps the map inside the border.
	s0 = (float)shared->Tex.MaskX / MaskTexture->Width;
	s1 = ((float)shared->Tex.Width + shared->Tex.MaskX) / MaskTexture->Width;
	t0 = (float)shared->Tex.MaskY / MaskTexture->Height;
	t1 = ((float)shared->Tex.Height + shared->Tex.MaskY) / MaskTexture->Height;
	size = MapScreenSize * 0.5f;
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetColorWrite(false, true);
	vglBindTexture(MaskTexture);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglTexCoord2f(s1, t1);
	vgl_VERTEX_VCT1(size, -size, 0.0f);
	vglTexCoord2f(s1, t0);
	vgl_VERTEX_VCT1(size, size, 0.0f);
	vglTexCoord2f(s0, t1);
	vgl_VERTEX_VCT1(-size, -size, 0.0f);
	vglTexCoord2f(s0, t0);
	vgl_VERTEX_VCT1(-size, size, 0.0f);
	vglEnd();
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetCamera(camera);
}

// 0x004A7170
hudMapLocalShared::TexData::TexData()
{
	Width = 128;
	Height = 128;
	BorderX = 0;
	BorderY = 0;
	MaskX = 0;
	MaskY = 0;
}

// 0x004A7190
void hudMapLocalShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Witdth", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_Border_X", name);
	parser.AddValue(value, &BorderX);
	formatf(value, sizeof(value), "%s.Segment_Border_Y", name);
	parser.AddValue(value, &BorderY);
	formatf(value, sizeof(value), "%s.Segment_Mask_X", name);
	parser.AddValue(value, &MaskX);
	formatf(value, sizeof(value), "%s.Segment_Mask_Y", name);
	parser.AddValue(value, &MaskY);
}

// 0x004A72D0
void hudMapGlobal::UpdateViewport()
{
	if (Viewport) {
		Viewport->Ortho(0.0f, MapScreenSize, MapScreenSize, 0.0f, -1.0f, 1.0f);
		Viewport->SetWindow(X, Y, MapScreenSize, MapScreenSize, 0.0f, 1.0f);
	}
}

// The name of a hookman, next to his car and at the border of the map.
// 0x004A7320
void hudMapGlobal::DrawName(mcRacer *racer, const Vector4 &color, const Vector2 &direction, const Matrix34 &player, const char *name, bool, bool)
{
	USES_UNICODE;
	if (CurrentRace.RaceType != mcRaceConfig::TYPE_HOOKMEN)
		return;
	Format->Color = 0xDCDCDCDC;
	Matrix34 matrix;
	matrix = racer->GetMatrix();
	matrix.d.z -= 250.0f;
	matrix.d.x -= 400.0f;
	Vector2 origin(X, Y);
	Vector2 place(matrix.d.x, matrix.d.z);
	place.x = (place.x - Left) * (MapScreenSize / (Right - Left));
	place.y = (place.y - Bottom) * (MapScreenSize / (Top - Bottom));
	place.x += origin.x;
	place.y += origin.y;
	Format->SetPosition(0, 0);
	if (place.x < X)
		place.x = X;
	if (place.y < Y)
		place.y = Y;
	Font->Draw(place.x, place.y, UNICODE_COPY(name), 1.0f, 1.0f, Format, false, 0);
	Vector3 heading(matrix.c.x, 0.0f, matrix.c.z);
	heading.Normalize();
	Matrix34 world;
	SetHeading(world, heading.x, heading.z);
	world.d.Set(matrix.d);
	float scale = GetTriangleZoom() / (MapScreenSize * Zoom);
	world.Scale(scale * Width, 0.0f, scale * Height);
	gfxRenderState::SetWorld(world);
	Font->Draw3D(matrix.d, UNICODE_COPY(name), false, 1.0f, 1.0f, Format, false, 0);
}

// 0x004A7580
hudMapGlobalShared::hudMapGlobalShared()
	: StandardOpacity(0.5f), TriangleZoom(5.0f), PlayerTriangleZoom(4.5f), CircleZoom(5.0f), FlagZoom(5.0f), BackgoundColor(0.0f, 0.0f, 0.0f, 0.5f)
{
	LoadOnce("map");
}

// 0x004A75F0
void hudMapGlobalShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("StandardOpacity", &StandardOpacity);
	parser.AddValue("TriangleZoom", &TriangleZoom);
	parser.AddValue("PlayerTriangleZoom", &PlayerTriangleZoom);
	parser.AddValue("CircleZoom", &CircleZoom);
	parser.AddValue("FlagZoom", &FlagZoom);
	parser.AddValue("BackgoundColor", &BackgoundColor);
}

// 0x004A76E0
hudMap::hudMap()
	: CityTexture(0), IconTexture(0), Viewport(0), MapScreenSize(128), Zoom(1.0f), Left(0.0f), Width(0.0f), Bottom(0.0f), Height(0.0f)
{
}

// 0x004A7760
hudMap::~hudMap()
{
	if (Viewport)
		Viewport->Release();
	if (IconTexture)
		gfxReleaseTexture(IconTexture);
	if (CityTexture)
		gfxReleaseTexture(CityTexture);
}

// 0x004A77D0
void hudMap::DrawCheckpoint(const Vector4 &color, const Matrix34 &matrix, const Matrix34 &player, const Vector4 &background)
{
	const hudMapSharedAllTypes *shared = SharedAllTypes.operator->();
	float zoom = GetCircleZoom();
	Matrix34 icon;
	icon.Identity();
	ClampPosition(matrix.d, player.d, icon.d);
	DrawIcon(background, icon, zoom * shared->CheckpointIconBkgZoomMultiplier,
		shared->CheckpointTexDef.Left, shared->CheckpointTexDef.Bottom, shared->CheckpointTexDef.Width, shared->CheckpointTexDef.Height);
	DrawIcon(color, icon, zoom,
		shared->CheckpointTexDef.Left, shared->CheckpointTexDef.Bottom, shared->CheckpointTexDef.Width, shared->CheckpointTexDef.Height);
}

// 0x004A78E0
void hudMap::DrawTriangle(const Vector4 &color, const Matrix34 &matrix, float zoom)
{
	Vector3 heading(matrix.c.x, 0.0f, matrix.c.z);
	heading.Normalize();
	Matrix34 world;
	SetHeading(world, heading.x, heading.z);
	world.d.Set(matrix.d);
	float scale = zoom / (MapScreenSize * Zoom);
	world.Scale(scale * Width, 0.0f, scale * Height);
	gfxRenderState::SetWorld(world);
	vglBindTexture(0);
	vglBegin(gfxTriangles, 3);
	vglColor(color);
	vgl_VERTEX_VCT1(0.0f, 0.0f, -1.1f);
	vgl_VERTEX_VCT1(-0.7f, 0.0f, 1.1f);
	vgl_VERTEX_VCT1(0.7f, 0.0f, 1.1f);
	vglEnd();
}

// 0x004A7A60
void hudMapSharedAllTypes::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("CheckpointIconBkgZoomMultiplier", &CheckpointIconBkgZoomMultiplier);
	parser.AddValue("ActiveCheckpointBlinkSpeedModifier", &ActiveCheckpointBlinkSpeedModifier);
	parser.AddValue("FlagBlinkSpeedModifier", &FlagBlinkSpeedModifier);
	parser.AddValue("RacerIconBkgZoomMultiplier", &RacerIconBkgZoomMultiplier);
	parser.AddValue("PlayerColor", &PlayerColor);
	parser.AddValue("OtherHumansColor", &OtherHumansColor);
	parser.AddValue("HookmanColor", &HookmanColor);
	parser.AddValue("OpponentColor", &OpponentColor);
	parser.AddValue("CopColor1", &CopColor1);
	parser.AddValue("CopColor2", &CopColor2);
	parser.AddValue("TeamRedIconColor", &TeamRedIconColor);
	parser.AddValue("TeamBlueIconColor", &TeamBlueIconColor);
	parser.AddValue("RacerOutlineColor", &RacerOutlineColor);
	parser.AddValue("FlagColor", &FlagColor);
	parser.AddValue("ActiveCheckointColor", &ActiveCheckointColor);
	parser.AddValue("InactiveCheckointColor", &InactiveCheckointColor);
	parser.AddValue("LastCheckpointColor", &LastCheckpointColor);
	parser.AddValue("SecondNextCheckointColor", &SecondNextCheckointColor);
	parser.AddValue("RegularHeightBkgColor", &RegularHeightBkgColor);
	parser.AddValue("DifferentHeightBkgColor", &DifferentHeightBkgColor);
	BombTexDef.FileIO(parser, "BombTexDef");
	FlagTexDef.FileIO(parser, "FlagTexDef");
	CheckpointTexDef.FileIO(parser, "CheckpointTexDef");
	RacerTexDef.FileIO(parser, "RacerTexDef");
}

// 0x004A7C90
hudMapLocal::~hudMapLocal()
{
	if (MaskTexture)
		gfxReleaseTexture(MaskTexture);
	if (BorderTexture)
		gfxReleaseTexture(BorderTexture);
}

// 0x004A7D40
hudMapLocalShared::hudMapLocalShared()
	: MapZoomClose(3.0f), MapMedium(2.0f), MapZoomFar(1.0f), MapZoomAutoClose(3.0f), MapZoomAutoFar(1.0f), TriangleZoom(5.0f), PlayerTriangleZoom(4.5f),
	CircleZoom(5.0f), FlagZoom(5.0f), BorderRadius(50.0f), BorderScale(1.0f), LowerZoomThreshold(30.0f), UpperZoomThreshold(100.0f),
	AutoZoomSmoothing(0.5f), BackgoundColor(0.0f, 0.0f, 0.0f), RegularBorderColor(1.0f, 1.0f, 1.0f, 1.0f),
	CopWarningBorderColor1(1.0f, 0.3f, 0.3f, 1.0f), CopWarningBorderColor2(0.3f, 0.3f, 1.0f, 1.0f), CopWarningBlinkSpeedModifier(1.0f),
	TeamRedBorderColor(0.8f, 0.1f, 0.1f, 1.0f), TeamBlueBorderColor(0.1f, 0.1f, 0.8f, 1.0f)
{
	LoadOnce("map");
}

// 0x004A7E60
void hudMapLocalShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("MapZoomClose", &MapZoomClose);
	parser.AddValue("MapMedium", &MapMedium);
	parser.AddValue("MapZoomFar", &MapZoomFar);
	parser.AddValue("MapZoomAutoClose", &MapZoomAutoClose);
	parser.AddValue("MapZoomAutoFar", &MapZoomAutoFar);
	parser.AddValue("TriangleZoom", &TriangleZoom);
	parser.AddValue("PlayerTriangleZoom", &PlayerTriangleZoom);
	parser.AddValue("CircleZoom", &CircleZoom);
	parser.AddValue("FlagZoom", &FlagZoom);
	parser.AddValue("BorderRadius", &BorderRadius);
	parser.AddValue("BorderScale", &BorderScale);
	parser.AddValue("LowerZoomThreshold", &LowerZoomThreshold);
	parser.AddValue("UpperZoomThreshold", &UpperZoomThreshold);
	parser.AddValue("AutoZoomSmoothing", &AutoZoomSmoothing);
	parser.AddValue("BackgoundColor", &BackgoundColor);
	parser.AddValue("RegularBorderColor", &RegularBorderColor);
	parser.AddValue("CopWarningBorderColor1", &CopWarningBorderColor1);
	parser.AddValue("CopWarningBorderColor2", &CopWarningBorderColor2);
	parser.AddValue("CopWarningBlinkSpeedModifier", &CopWarningBlinkSpeedModifier);
	parser.AddValue("TeamRedBorderColor", &TeamRedBorderColor);
	parser.AddValue("TeamBlueBorderColor", &TeamBlueBorderColor);
	Tex.FileIO(parser, "TexData");
}

// 0x004A8060
hudMapGlobal::hudMapGlobal()
{
	Font = txtGetFontTex("chat", false);
	Format = NEW txtFormat;
}

// 0x004A8100
void hudMapGlobal::Reset()
{
	SetVisible(false);
}

// 0x004A8150
hudMapGlobal::~hudMapGlobal()
{
	txtFreeFontTex(Font);
	delete Format;
}

// 0x004A8210
void hudMap::DrawRacer(mcRacer *racer, const Vector4 &color, const Vector2 &direction, const Matrix34 &player, bool isPlayer, bool clamp, bool always)
{
	const hudMapSharedAllTypes *shared = SharedAllTypes.operator->();
	mcCar *car = racer->GetCar();
	if (!always && !car->GetModel()->Unknown965C)
		return;
	if (car->Pickups->HasFlag) {
		Vector4 iconColor(color);
		Vector4 flagColor(shared->FlagColor);
		float blink = Abs((float)sin(datTimeManager::GetElapsedTime() * shared->FlagBlinkSpeedModifier));
		if (gfxRenderState::GetTexture() != IconTexture)
			gfxRenderState::SetTexture(IconTexture);
		Matrix34 matrix;
		matrix.Identity();
		matrix.d = racer->GetMatrix().d;
		ClampPosition(matrix.d, player.d, matrix.d);
		matrix.c.x = direction.x;
		matrix.c.z = direction.y;
		iconColor.Scale(blink);
		flagColor.Scale(1.0f - blink);
		iconColor.Add(flagColor);
		if (RACEMGR->Race->Type == mcRaceConfig::TYPE_CTF)
			DrawIcon(iconColor, matrix, GetFlagZoom(), shared->FlagTexDef.Left, shared->FlagTexDef.Bottom, shared->FlagTexDef.Width, shared->FlagTexDef.Height);
		else
			DrawIcon(iconColor, matrix, GetFlagZoom(), shared->BombTexDef.Left, shared->BombTexDef.Bottom, shared->BombTexDef.Width, shared->BombTexDef.Height);
	} else if (clamp) {
		Matrix34 matrix;
		matrix = racer->GetMatrix();
		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		Vector3 position;
		ClampPosition(racer->GetMatrix().d, player.d, position);
		matrix.d = position;
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		DrawTriangle(shared->RacerOutlineColor, matrix, (isPlayer ? GetPlayerTriangleZoom() : GetTriangleZoom()) * shared->RacerIconBkgZoomMultiplier);
		DrawTriangle(color, matrix, isPlayer ? GetPlayerTriangleZoom() : GetTriangleZoom());
		gfxRenderState::SetBlendSet(blendSet, 0x80);
	} else {
		DrawTriangle(shared->RacerOutlineColor, racer->GetMatrix(),
			(isPlayer ? GetPlayerTriangleZoom() : GetTriangleZoom()) * shared->RacerIconBkgZoomMultiplier);
		DrawTriangle(color, racer->GetMatrix(), isPlayer ? GetPlayerTriangleZoom() : GetTriangleZoom());
	}
}


// 0x004A85E0
void hudMap::DrawCheckpoints(const Matrix44 &view, const Matrix34 &player, bool all)
{
	mcRaceBase *race = RACEMGR->Race;
	const hudMapSharedAllTypes *shared = SharedAllTypes.operator->();
	if (!race)
		return;
	int numCheckpoints = race->NumCheckpoints;
	if (!numCheckpoints)
		return;
	const mcPlayerProgress *progress = &race->Players[Player];
	gfxRenderState::SetCamera(view);
	gfxRenderState::SetTexture(IconTexture);
	if (IsOrderedRace(race->GetType())) {
		if (progress->Finished)
			return;
		const mcCheckpoint *next = 0;
		Matrix34 matrix;
		matrix.Identity();
		const mcCheckpoint *current = &race->Checkpoints[progress->Checkpoint % numCheckpoints];
		if (progress->LapsLeft >= 2)
			next = &race->Checkpoints[(progress->Checkpoint + 1) % numCheckpoints];
		else if (progress->Checkpoint + 1 < numCheckpoints)
			next = &race->Checkpoints[progress->Checkpoint + 1];
		if (all) {
			for (int i = 0; i < numCheckpoints; i++) {
				const mcCheckpoint *checkpoint = &race->Checkpoints[i];
				if (checkpoint != current && checkpoint != next) {
					matrix.d = checkpoint->Position;
					if (!progress->IsPassed(i)) {
						const Vector4 &color = progress->LapsLeft < 2 && i == numCheckpoints - 1 ? shared->LastCheckpointColor : shared->InactiveCheckointColor;
						const Vector4 &background = !checkpoint->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor;
						DrawCheckpoint(color, matrix, player, background);
					}
				}
			}
		}
		if (next) {
			const Vector4 &color = progress->LapsLeft < 2 && next == &race->Checkpoints[numCheckpoints - 1] ?
				shared->LastCheckpointColor : shared->SecondNextCheckointColor;
			matrix.d = next->Position;
			DrawCheckpoint(color, matrix, player, !next->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
		}
		Vector4 color(progress->LapsLeft < 2 && current == &race->Checkpoints[numCheckpoints - 1] ?
			shared->LastCheckpointColor : shared->ActiveCheckointColor);
		Vector4 background(!current->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
		float blink = (float)(fabs(sin(datTimeManager::GetElapsedTime() * shared->ActiveCheckpointBlinkSpeedModifier)) + 1.0f) * 0.5f;
		matrix.d = current->Position;
		color.w *= blink;
		background.w *= blink;
		DrawCheckpoint(color, matrix, player, background);
	} else if (IsUnorderedRace(race->GetType()) || race->GetType() == 12) {
		if (progress->Finished)
			return;
		Matrix34 matrix;
		matrix.Identity();
		int i;
		for (i = 0; i < numCheckpoints - 1; i++) {
			const mcCheckpoint *checkpoint = &race->Checkpoints[i];
			matrix.d = checkpoint->Position;
			if (!progress->IsPassed(i))
				DrawCheckpoint(shared->ActiveCheckointColor, matrix, player,
					!checkpoint->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
		}
		const mcCheckpoint *last = &race->Checkpoints[numCheckpoints - 1];
		matrix.d = last->Position;
		DrawCheckpoint(shared->LastCheckpointColor, matrix, player, !last->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
	}
}


// 0x004A8A40
void hudMap::DrawFlags(const Matrix44 &view, const Vector2 &direction, const Matrix34 &player)
{
	const hudMapSharedAllTypes *shared = SharedAllTypes.operator->();
	mcRaceBase *race = RACEMGR->Race;
	if (!race)
		return;
	int type = race->Type;
	if (type != mcRaceConfig::TYPE_CTF && type != mcRaceConfig::TYPE_DETONATE)
		return;
	bool flag = false;
	bool visible = false;
	float blink = Abs((float)sin(datTimeManager::GetElapsedTime() * shared->FlagBlinkSpeedModifier));
	Vector4 goalColor(shared->LastCheckpointColor);
	float opacity = blink * 0.4f + 0.6f;
	Matrix34 goal, matrix;
	goal.Identity();
	matrix.Identity();
	if (type == mcRaceConfig::TYPE_CTF) {
		mcRaceCTF *ctf = (mcRaceCTF *)race;
		goal.d = ctf->GoalPosition;
		if (ctf->FlagVisible) {
			matrix.d = ctf->FlagPosition;
			visible = true;
			flag = true;
		}
	} else if (type == mcRaceConfig::TYPE_DETONATE) {
		mcRaceDetonate *detonate = (mcRaceDetonate *)race;
		goal.d = detonate->GoalPosition;
		if (detonate->BombVisible) {
			matrix.d = detonate->BombPosition;
			visible = true;
			flag = false;
		}
	} else
		Quitf("hudMap::DrawFlags: Unsupported race type: %d", type);
	gfxRenderState::SetCamera(view);
	gfxRenderState::SetTexture(IconTexture);
	goalColor.w *= opacity;
	DrawCheckpoint(goalColor, goal, player, shared->RegularHeightBkgColor);
	if (visible) {
		Vector4 iconColor(shared->ActiveCheckointColor);
		Vector4 flagColor(shared->FlagColor);
		iconColor.Scale(blink);
		flagColor.Scale(1.0f - blink);
		iconColor.Add(flagColor);
		matrix.c.x = direction.x;
		matrix.c.z = direction.y;
		ClampPosition(matrix.d, player.d, matrix.d);
		if (flag)
			DrawIcon(iconColor, matrix, GetFlagZoom(), shared->FlagTexDef.Left, shared->FlagTexDef.Bottom, shared->FlagTexDef.Width, shared->FlagTexDef.Height);
		else
			DrawIcon(iconColor, matrix, GetFlagZoom(), shared->BombTexDef.Left, shared->BombTexDef.Bottom, shared->BombTexDef.Width, shared->BombTexDef.Height);
	}
}

// 0x004A8E40
hudMapLocal::hudMapLocal()
	: MaskTexture(0), BorderTexture(0)
{
}

// 0x004A8EB0
void hudMap::DrawOtherPlayers(const Matrix44 &view, const Vector2 &direction)
{
	int numPlayers = CurrentRace.NumPlayers;
	const Matrix34 &player = GetPlayer(Player)->GetMatrix();
	bool flagRace = CurrentRace.RaceType == mcRaceConfig::TYPE_CTF || CurrentRace.RaceType == mcRaceConfig::TYPE_DETONATE;
	int teams = CurrentRace.Teams;
	int carrier = -1;
	gfxRenderState::SetCamera(view);
	for (int i = 0; i < numPlayers; i++) {
		if (i != Player && PLAYERMGR->IsValid(i)) {
			mcPlayer *other = GetPlayer(i);
			if (flagRace && other->GetCar()->Pickups->HasFlag)
				carrier = i;
			else if (flagRace && teams) {
				if (other->Team == 1)
					DrawRacer(other, SharedAllTypes->TeamRedIconColor, direction, player, false, false, false);
				else
					DrawRacer(other, SharedAllTypes->TeamBlueIconColor, direction, player, false, false, false);
			} else
				DrawRacer(other, SharedAllTypes->OtherHumansColor, direction, player, false, false, false);
		}
	}
	if (carrier >= 0 && carrier != Player) {
		mcPlayer *other = GetPlayer(carrier);
		if (teams) {
			if (other->Team == 1)
				DrawRacer(other, SharedAllTypes->TeamRedIconColor, direction, player, false, false, false);
			else
				DrawRacer(other, SharedAllTypes->TeamBlueIconColor, direction, player, false, false, false);
		} else
			DrawRacer(other, SharedAllTypes->OtherHumansColor, direction, player, false, false, false);
	}
}

// 0x004A9050
void hudMap::DrawPlayer(const Matrix44 &view, const Vector2 &direction)
{
	const Matrix34 &player = GetPlayer(Player)->GetMatrix();
	gfxRenderState::SetCamera(view);
	if (Player != -1)
		DrawRacer(GetPlayer(Player), SharedAllTypes->PlayerColor, direction, player, true, false, true);
}


// 0x004A90B0
void hudMap::DrawOpponents(const Matrix44 &view, const Vector2 &direction)
{
	int numOpponents = OPPONENTMGR->GetNumOpponents();
	mcRaceBase *race = RACEMGR->Race;
	const Matrix34 &player = GetPlayer(Player)->GetMatrix();
	int type = CurrentRace.RaceType;
	bool flagRace = type == mcRaceConfig::TYPE_CTF || type == mcRaceConfig::TYPE_DETONATE;
	int teams = CurrentRace.Teams;
	int carrier = -1;
	gfxRenderState::SetCamera(view);
	int i;
	for (i = 0; i < numOpponents; i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		if (opponent->Kind == aiOpponent::KIND_COP) {
			if (opponent->Brain->GetTarget()) {
				const mcCar *car = opponent->Car;
				DrawTriangle(car->GetModel()->UnknownA164 && car->GetModel()->IsLightOn(10) ? SharedAllTypes->CopColor1 : SharedAllTypes->CopColor2,
					car->Matrix, GetTriangleZoom());
			}
		} else {
			const aiBrain *driver = opponent->Brain;
			if (flagRace && opponent->Car->Pickups->HasFlag)
				carrier = i;
			else if (driver->Hookman < 0) {
				if (flagRace && teams) {
					if (opponent->Team == 1)
						DrawRacer(opponent, SharedAllTypes->TeamRedIconColor, direction, player, false, false, false);
					else
						DrawRacer(opponent, SharedAllTypes->TeamBlueIconColor, direction, player, false, false, false);
				} else
					DrawRacer(opponent, SharedAllTypes->OpponentColor, direction, player, false, false, false);
			}
		}
	}
	bool clamp = type == mcRaceConfig::TYPE_HOOKMEN || type == 3;
	for (i = 0; i < numOpponents; i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		int hookman = opponent->Brain->Hookman;
		if (hookman < 0)
			continue;
		if (opponent->Brain->Type == aiBrain::TYPE_HOOKMAN && race->Type == mcRaceConfig::TYPE_HOOKMEN && ((mcRaceHookmen *)race)->IsFollowShown() &&
			((aiHookman *)opponent->Brain)->FUN_004afa50())
			continue;
		const char *name = CityData[CurrentRace.City].HookmanNames[hookman];
		DrawRacer(opponent, SharedAllTypes->HookmanColor, direction, player, false, clamp, false);
		DrawName(opponent, SharedAllTypes->HookmanColor, direction, player, name, false, true);
	}
	if (carrier >= 0) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(carrier);
		if (teams) {
			if (opponent->Team == 1)
				DrawRacer(opponent, SharedAllTypes->TeamRedIconColor, direction, player, false, false, false);
			else
				DrawRacer(opponent, SharedAllTypes->TeamBlueIconColor, direction, player, false, false, false);
		} else
			DrawRacer(opponent, SharedAllTypes->OpponentColor, direction, player, false, false, false);
	}
}

// 0x004A93F0
void hudMapLocal::Draw()
{
	if (!Visible)
		return;
	hudMap::Draw();
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	const Matrix34 &matrix = GetPlayer(Player)->GetMatrix();
	Vector3 heading(matrix.c.x, 0.0f, matrix.c.z);
	int zoom = GetPlayer(Player)->GetCar()->GetInput()->Unknown40;
	int mode = CurrentRace.Players[Player].GetMapRotation();
	const hudMapLocalShared *shared = Shared.operator->();
	gfxPipeline::SetViewport(Viewport);
	switch (zoom) {
	case ZOOM_CLOSE:
		Zoom = shared->MapZoomClose;
		break;
	case ZOOM_MEDIUM:
		Zoom = shared->MapMedium;
		break;
	case ZOOM_FAR:
		Zoom = shared->MapZoomFar;
		break;
	case ZOOM_AUTO:
		{
			float t = Max(0.0f, Min(1.0f, (Sim->GetSpeed() * 2.237f - shared->LowerZoomThreshold) / (shared->UpperZoomThreshold - shared->LowerZoomThreshold)));
			float target = ((1.0f - t) * shared->MapZoomAutoClose) + (t * shared->MapZoomAutoFar);
			Zoom = target * (1.0f - shared->AutoZoomSmoothing) + Zoom * shared->AutoZoomSmoothing;
		}
		break;
	}

	Matrix44 view;
	view.Identity();
	Matrix44 part;
	part.MakeScale(Zoom, Zoom, 0.0f);
	view.Dot(part);
	Vector2 direction;
	if (mode == 0) {
		heading.Normalize();
		direction.Set(heading.x, heading.z);
		part.Identity();
		part.a.x = heading.z;
		part.a.y = -heading.x;
		part.b.x = heading.x;
		part.b.y = heading.z;
		view.Dot(part);
	} else
		direction.Set(0.0f, 1.0f);
	part.MakeRotX(PI / 2.0f);
	view.Dot(part);
	part.Identity();
	part.MakeScale(MapScreenSize / Width, 1.0f, MapScreenSize / Height);
	view.Dot(part);
	part.Identity();
	part.d.x = matrix.d.x;
	part.d.z = matrix.d.z;
	view.Dot(part);

	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetColorWrite(false, true);
	gfxDrawRect(X, Y, X + MapScreenSize, Y + MapScreenSize, 0, 0, 1, 1, 0, 0, 0, 0.0f);
	gfxRenderState::SetColorWrite(true, true);
	DrawBorder(direction);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetColorWrite(true, false);
	gfxRenderState::SetBlendSet((gfxBlendSet)9, 0x80);
	vglSetScreenMode(true);
	gfxRenderState::SetTexture(0, 0);
	vglBegin(gfxTriangleStrip, 4);
	vglColor3f(shared->BackgoundColor.x, shared->BackgoundColor.y, shared->BackgoundColor.z);
	vglVertex2i(X + MapScreenSize, Y);
	vglVertex2i(X + MapScreenSize, Y + MapScreenSize);
	vglVertex2i(X, Y);
	vglVertex2i(X, Y + MapScreenSize);
	vglEnd();
	vglSetScreenMode(false);
	DrawCity(view, 1.0f);
	DrawOpponents(view, direction);
	DrawOtherPlayers(view, direction);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	DrawCheckpoints(view, matrix, false);
	DrawFlags(view, direction, matrix);
	gfxRenderState::SetBlendSet((gfxBlendSet)9, 0x80);
	DrawPlayer(view, direction);
	gfxRenderState::SetColorWrite(true, true);
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetCamera(camera);
}

// 0x004A99F0
void hudMapGlobal::Draw()
{
	if (!Visible || RACEMGR->Race->Players[Player].Finished)
		return;
	hudMap::Draw();
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	const Matrix34 &matrix = GetPlayer(Player)->GetMatrix();
	gfxViewport::Window window = viewport->CurrentWindow;
	gfxRenderState::SetColorWrite(true, false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxPipeline::SetViewport(gfxPipeline::VP);
	vglBindTexture(0);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(Shared->BackgoundColor);
	vgl_VERTEX_VCT1(window.X, window.Y, 0.0f);
	vgl_VERTEX_VCT1(window.X, window.Height, 0.0f);
	vgl_VERTEX_VCT1(window.Width, window.Y, 0.0f);
	vgl_VERTEX_VCT1(window.Width, window.Height, 0.0f);
	vglEnd();
	gfxPipeline::SetViewport(Viewport);

	Matrix44 view;
	view.Identity();
	Vector2 direction;
	direction.Set(view.c.x, view.c.z);
	Matrix44 part;
	part.MakeScale(Zoom, Zoom, 0.0f);
	view.Dot(part);
	part.MakeRotX(PI / 2.0f);
	view.Dot(part);
	part.Identity();
	part.MakeScale(MapScreenSize / Width, 1.0f, MapScreenSize / Height);
	view.Dot(part);
	part.Identity();
	part.d.x = Left;
	part.d.z = Bottom;
	view.Dot(part);

	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	DrawCity(view, Shared->StandardOpacity);
	DrawOpponents(view, direction);
	DrawOtherPlayers(view, direction);
	DrawCheckpoints(view, matrix, true);
	DrawFlags(view, direction, matrix);
	DrawPlayer(view, direction);
	gfxRenderState::SetColorWrite(true, true);
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetCamera(camera);
}
