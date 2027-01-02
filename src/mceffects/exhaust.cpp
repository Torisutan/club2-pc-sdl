// The flames from the exhaust pipes of a car. mcExhaust and the names of the settings are in the exe; the other names and the file
// name are ours.
#include "mceffects/exhaust.h"

#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcgame/carsim.h"
#include "vector/mathutil.h"

#include <math.h>


// 0x00513410
void mcExhaust::Init(vehCarSim *carSim, const char *name)
{
	RotRate = 10.0f;
	AlwaysOn = false;
	GlowSpacing = 1.15f;
	NumGlowDots = MaxGlowDots;
	GlowStartSize = 0.21f;
	GlowEndSize = 0.19f;
	GlowColorStart.Set(0.5f, 0.52f, 0.88f, 1.0f);
	GlowColorEnd.Set(0.0f, 0.0f, 0.0f, 0.0f);
	DotOffset = 0.0f;
	Color.Set(1.0f);
	SetName(name);
	CarSim = carSim;
	Load();
}

// 0x005134D0
void mcExhaust::AddPipe(const Matrix34 &matrix, gfxModel *model)
{
	Pipes[NumPipes].Set(matrix);
	Models[NumPipes] = model;
	NumPipes++;
}

// 0x00513550
void mcExhaust::Start(float time, float size)
{
	Time = time;
	TargetSize = size;
}


// 0x00513570
void mcExhaust::Update()
{
	if (Time > 0.0f) {
		TargetSize = TargetSize > 1.0f ? TargetSize - datTimeManager::GetSeconds() * 5.0f : CarSim->Throttle;
		float noise = LocalRandom.frand(2.0f);
		TargetSize += noise * 0.1f;
		Time -= datTimeManager::GetSeconds();
		if (Time < 0.0f) {
			Size.Set(0.0f, 0.0f, 0.0f);
			Time = 0.0f;
		}
	} else {
		TargetSize = 0.0f;
	}
	if (AlwaysOn) {
		TargetSize = 1.0f;
		float noise = LocalRandom.frand(2.0f);
		TargetSize += noise * 0.1f;
	}

	Vector3 target(TargetSize, TargetSize, TargetSize);
	Size = Size + (target - Size) * 0.4f;
	if (Size.Length2() < 0.005f)
		Size.Set(0.0f, 0.0f, 0.0f);

	for (int i = 0; i < NumGlowDots; i++) {
		float t = (float)i / NumGlowDots;
		float fade = 1.0f - t;
		const Vector4 &color = Color;
		Colors[i] = PackColor(color.x * GlowColorStart.x * fade, (GlowColorStart.y * fade) * color.y, (GlowColorStart.z * fade) * color.z,
			color.w * GlowColorStart.w * fade);
		float z = -t * GlowSpacing;
		Dots[i].Position.Set(0.0f, 0.0f, z + DotOffset);
		Dots[i].Size = Lerp(t, GlowStartSize, GlowEndSize) * Size.x;
		Dots[i].Color = PackColor(color.x * GlowColorStart.x * fade, (GlowColorStart.y * fade) * color.y, (GlowColorStart.z * fade) * color.z,
			(color.w * GlowColorStart.w) * fade);
		DotFrames[i].Angle = 0;
		DotFrames[i].Frame = 0;
	}
}

// 0x00513910
void mcExhaust::Draw()
{
	gfxRenderState::SetBlendSet(gfxBlendAddAll, 128);
	bool fog = gfxRenderState::GetFog();
	gfxRenderState::SetFog(false);
	if (Size.Length2() > 0.0f) {
		bool zWrite = gfxRenderState::GetZWriteEnable();
		gfxRenderState::SetZWriteEnable(false);
		for (int i = 0; i < NumPipes; i++) {
			if (!Models[i])
				continue;
			gfxRenderState::SetTexTransform(0, 2, false, gfxTexCoord0);
			float angle = fmodf(datTimeManager::GetElapsedTime() * RotRate, 1.0f);
			Matrix44 rotation;
			rotation.Identity();
			rotation.c.x = angle;
			gfxRenderState::SetTexMatrix(0, rotation);
			Matrix34 matrix;
			matrix.Identity();
			if (Size.Length2() != 1.0f)
				matrix.Scale(Size.x, Size.y, Size.z);
			gfxRenderState::SetColor(PackColor((const Vector3 &)Color));
			matrix.Dot(Pipes[i]);
			matrix.Dot(CarSim->GetMatrix());
			gfxRenderState::SetWorld(matrix);
			Models[i]->Draw(Models[i]->Shaders, 1);
			rotation.Identity();
			rotation.c.x = -angle;
			gfxRenderState::SetTexMatrix(0, rotation);
			gfxRenderState::SetWorld(matrix);
			Models[i]->Draw(Models[i]->Shaders, 1);
			gfxRenderState::SetTexMatrix(0, M44_IDENTITY);
			gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);
			gfxRenderState::SetWorld(M34_IDENTITY);
		}

		gfxBeginSprites();
		for (int i = 0; i < NumPipes; i++) {
			Matrix34 matrix;
			matrix.Identity();
			if (Size.Length2() != 1.0f)
				matrix.Scale(Size.x, Size.y, Size.z);
			matrix.Dot(Pipes[i]);
			matrix.Dot(CarSim->GetMatrix());
			gfxRenderState::SetColor(0xffffffff);
			gfxRenderState::SetTexture(Texture);
			gfxRenderState::SetWorld(matrix);
			gfxDrawSprites(1, Dots, DotFrames, NumGlowDots);
		}
		gfxEndSprites();
		gfxRenderState::SetWorld(M34_IDENTITY);
		gfxRenderState::SetZWriteEnable(zWrite);
	}
	gfxRenderState::SetFog(fog);
}

// 0x00513D40
void mcExhaust::FileIO(datParser &parser)
{
	parser.AddValue("sm_rotRate", &RotRate);
	parser.AddValue("sm_glowSpacing", &GlowSpacing);
	parser.AddValue("sm_numGlowDots", &NumGlowDots);
	parser.AddValue("sm_glowStartSize", &GlowStartSize);
	parser.AddValue("sm_glowEndSize", &GlowEndSize);
	parser.AddValue("sm_glowColorStart", &GlowColorStart);
	parser.AddValue("sm_dotOffset", &DotOffset);
}

// 0x00513E00
mcExhaust::~mcExhaust()
{
	gfxReleaseTexture(Texture);
}

// 0x00513E20
const char *mcExhaust::GetClassName()
{
	return "mcExhaust";
}

// 0x00513E30
mcExhaust::mcExhaust()
{
	CarSim = 0;
	Time = 0.0f;
	TargetSize = 1.0f;
	NumPipes = 0;
	for (int i = 0; i < MaxPipes; i++) {
		Models[i] = 0;
		Pipes[i].Identity();
	}
	Size.Set(0.0f, 0.0f, 0.0f);
	Unknown2B4 = 0;
	Texture = gfxGetTexture("fx_hlight_glow", true, 0);
	SetName("allCars");
	Load();
	Unknown33C = 0;
}
