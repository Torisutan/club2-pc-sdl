// The file name is from the exe (allocation). For the names see the header.
#include "mceffects/mcparticlefog.h"

#include "core/new.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mclevel/level.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "mceffects/halton.h"
#include "vector/vector2.h"


static mcParticleFog *Fogs[mcParticleFog::MaxFogs];      // 0x006B08F8
float Alpha;                                      // 0x006B0978
float Unknown006B097C;
static int NumFogs;                                      // 0x006B0980
float Unknown006B0984;
float Unknown006B0988;
float Unknown006B098C;

// 0x005099D0
float mcParticleFog::GetRadius()
{
	return Size.x > Size.z ? Size.x : Size.z;
}

// 0x00509A00
void mcParticleFog::Init(int, const Vector3 &center, const Vector3 &size, float angle)
{
	Unlink();
	Texture = gfxGetTexture("fx_smoke_particle", 0, 0);
	Angle = angle + PI * 0.5f;
	Center = center;
	Size = size;
	Size.y = 10.0f;
	Count = (int)(Abs(size.x) * Abs(size.z) * 0.025f);
#line 176
	Particles = NEW Particle[Count];
	SetVisible(true);
}

// 0x00509B00
void mcParticleFog::Update()
{
	for (int i = 0; i < Count; i++) {
		mcLight *light;
		LEVEL->FindLights(Particles[i].Position, &light, 1);
		if (light) {
			float distance = Particles[i].Position.Dist(light->Position);
			float intensity = distance < 30.0f ? 1.0f - distance * (1.0f / 30.0f) : 0.0f;
			Particles[i].Color.x = light->Type->Color.x * intensity;
			Particles[i].Color.y = light->Type->Color.y * intensity;
			Particles[i].Color.z = light->Type->Color.z * intensity;
			Particles[i].Color.x += 0.25f;
			Particles[i].Color.y += 0.25f;
			Particles[i].Color.z += 0.25f;
			Particles[i].Color.x = Clamp(Particles[i].Color.x, 0.0f, 1.0f);
			Particles[i].Color.y = Clamp(Particles[i].Color.y, 0.0f, 1.0f);
			Particles[i].Color.z = Clamp(Particles[i].Color.z, 0.0f, 1.0f);
			Sprites[i].Color = PackColor(Particles[i].Color.x, Particles[i].Color.y, Particles[i].Color.z, Alpha);
		} else {
			Particles[i].Color.x = 0.25f;
			Particles[i].Color.y = 0.25f;
			Particles[i].Color.z = 0.25f;
			Sprites[i].Color = PackColor(63, 63, 63, (unsigned char)(Alpha * 255.0f));
		}
	}
}

// 0x00509DA0
void mcParticleFog::Draw()
{
	gfxPipeline::m_Viewport->IsSphereVisible(Center.x, Center.y, Center.z, Size.z, 0);
	Matrix34 camera;
	gfxRenderState::GetCamera().ToMatrix34(camera);
	gfxRenderState::SetTexture(Texture);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetColor(0xffffffff);
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxBeginSprites();
	gfxDrawSprites(1, Sprites, Frames, 50);
	gfxEndSprites();
}

// 0x00509E60
bool mcParticleFog::IsInside(const Vector3 &position)
{
	Vector3 point = position;
	Vector3 offset;
	offset.Subtract(point, Center);
	offset.RotateY(-Angle);
	offset.Divide(Size);
	if (offset.Mag2() <= 1.0f)
		return true;
	return false;
}

// 0x00509F10
void mcParticleFog::DestroyAll()
{
	for (int i = 0; i < NumFogs; i++)
		delete Fogs[i];
	NumFogs = 0;
}

// 0x00509F50
bool mcParticleFog::IsInsideAny(const Vector3 &position)
{
	for (int i = 0; i < NumFogs; i++)
		if (Fogs[i]->IsInside(position))
			return true;
	return false;
}

// 0x00509F90
void mcParticleFog::UpdateAll()
{
	for (int i = 0; i < NumFogs; i++)
		Fogs[i]->Update();
}

// 0x00509FC0
mcParticleFog::~mcParticleFog()
{
	if (Particles)
		delete[] Particles;
	gfxReleaseTexture(Texture);
	mcParticleFogManager::Free();
}

// 0x0050A020
const Vector3 &mcParticleFog::GetCenter()
{
	return Center;
}

// 0x0050A020
const Vector3 &mcParticleFog::GetPosition()
{
	return Center;
}

// 0x0050A030
void mcParticleFog::Draw(int)
{
	Draw();
}


// 0x0050A040
void mcParticleFog::Place()
{
	rtHalton halton[3];
	halton[0].Init(1, 2);
	halton[1].Init(1, 3);
	halton[2].Init(1, 5);
	for (int i = 0; i < Count; i++) {
		float u = halton[0].GetNum();
		float v = halton[1].GetNum();
		float height = halton[2].GetNum();
		Vector2 point;
		SampleDisk(u, v, point);
		Vector3 position;
		position.x = point.x * Size.x;
		position.y = height * Size.y;
		position.z = point.y * Size.z;
		position.RotateY(Angle);
		position.Add(Center);
		Particles[i].Init(position);
		Sprites[i].Position = position;
		Sprites[i].Size = 7.5f;
		Frames[i].Angle = 0;
		Frames[i].Frame = 0;
	}
}

// 0x0050A270
mcParticleFog::mcParticleFog()
{
	mcParticleFogManager::Acquire();
	Size.Set(10.0f);
	Unknown006B0984 = 10.0f;
	Alpha = 0.2f;
	Unknown006B097C = 1.0f;
	Unknown006B0988 = 5.0f;
	Unknown006B098C = 0.0f;
	Particles = 0;
	Count = 0;
	Fogs[NumFogs] = this;
	NumFogs++;
}
