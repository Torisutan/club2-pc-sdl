// The file name is from the exe (allocations), all other names are ours. #line gives an allocation its original line number.
#include "mceffects/mceffects.h"

#include "core/new.h"
#include "data/stream.h"
#include "data/asset.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/sprites.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcsoundfx.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcbanger/forcefield.h"
#include "mceffects/chunks.h"
#include "mceffects/explosion.h"
#include "mceffects/halton.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector2.h"
#include "vector/vector4.h"


static unsigned char Palette[256 * 4];                    // 0x006B04C8, tune/effects/expl.raw
static mcExplosion *Explosions[mcExplosion::MaxActive];  // 0x006B08C8
static bool KeepSphereSides;                             // 0x006B08EC
static mcSoundFx3D *Sound;                               // 0x006B08F4

static float StartRate = 6.0f;                           // 0x00662DDC
static float EndRate = 1.0f;                             // 0x00662DE0

// 0x00508610
mcExplosionSphere::mcExplosionSphere()
{
	Model = 0;
}

// 0x00508620
void mcExplosionSphere::Load()
{
	Model = gfxGetModel("sphere", 0, 0x112);
}

// 0x00508640
void mcExplosionSphere::Free()
{
	if (Model) {
		gfxReleaseModel(Model);
		Model = 0;
	}
}

// 0x00508660
mcExplosionGlow::mcExplosionGlow()
{
	Offset.Set(0.0f, 0.0f, 0.0f);
	Texture = 0;
	Alpha = 0.0f;
}

// 0x00508680
void mcExplosionGlow::Load()
{
	Texture = gfxGetTexture("fx_hlight_glow", 0, 0);
}

// 0x005086A0
void mcExplosionGlow::Free()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	Texture = 0;
}

// 0x005086C0
void mcExplosionGlow::Update()
{
	Offset.y = Owner->Time * 6.0f;
	Offset.Scale(Owner->Size);
	if (Owner->GetAge() < 0.15f)
		Alpha = Owner->GetAge() * (1.0f / 0.15f);
	else if (Owner->GetAge() < 1.2f)
		Alpha = 1.0f - (Owner->GetAge() - 0.15f) * (1.0f / (1.2f - 0.15f));
	else
		Alpha = 0.0f;
	Size = Owner->Size * Alpha * 50.0f;
}

// 0x004016E0, the linker merged it with others
mcExplosionDebris::mcExplosionDebris()
{
}

// 0x00508770
void mcExplosionDebris::Update()
{
	Vector3 velocity(0.0f, 20.0f, 0.0f);
	Vector3 velocityVar(30.0f, 20.0f, 30.0f);
	Vector3 position = Owner->Matrix.d;
	position.y += Owner->Time * 3.0f;
	if (Owner->Time < 0.5f) {
		FUN_005052b0((int)(datTimeManager::GetSeconds() * 1500.0f), position, velocity, velocityVar, Vector4(1.0f, 1.0f, 1.0f, 1.0f),
			Vector4(1.0f, 1.0f, 1.0f, 0.0f), LocalRandom.frand(2.0f, 3.0f), -1000.0f, Owner->GetSize());
		CHUNKMGR->Add(64, 3.0f, position, velocity, velocityVar, 0.0f, 0.0f, 7);
	}
	velocity.Scale(Owner->Size);
	velocityVar.Scale(Owner->Size);
	if (Owner->Time < 0.5f) {
		FUN_005052b0((int)(datTimeManager::GetSeconds() * 1500.0f), position, velocity, velocityVar, Vector4(1.0f, 1.0f, 1.0f, 1.0f),
			Vector4(1.0f, 1.0f, 1.0f, 0.0f), LocalRandom.frand(2.0f, 3.0f), -1000.0f, Owner->GetSize());
		CHUNKMGR->Add(64, 3.0f, position, velocity, velocityVar, 0.0f, 0.0f, 7);
	}
}

// 0x00508A10
void mcExplosionParticles::Free()
{
	if (Texture)
		gfxReleaseTexture(Texture);
}


// 0x00508A30
void mcExplosionParticles::Update()
{
	float t = Owner->GetAge();
	if (t <= 1.0f) {
		float t2 = t * t;
		float t3 = t2 * t;
		Radius = (t3 - 2.0f * t2 + t) * StartRate + (t2 * 3.0f - t3 * 2.0f) * 2.0f + (t3 - t2) * EndRate;
	} else {
		Radius = (t - 1.0f) * EndRate + 2.0f;
	}
	Radius *= 5.0f;

	Vector3 position = ORIGIN;
	for (int i = 0; i < Count; i++) {
		float heat = 1.0f - (Owner->Time * 2.0f + LifeOffsets[i]) / Owner->Life + (position.y + 1.0f) * 0.5f;
		if (heat > 1.0f)
			heat = 1.0f;
		else if (heat < 0.0f)
			heat = 0.0f;
		int index = (int)(heat * 255.0f) * 4;
		unsigned char red = Palette[index];
		unsigned char green = Palette[index + 1];
		unsigned char blue = Palette[index + 2];
		unsigned char alpha;
		if (Owner->GetAge() < 1.0f) {
			alpha = 127;
		} else {
			float fade = Owner->GetAge() - 1.0f;
			if (fade > 1.0f)
				fade = 1.0f;
			alpha = (unsigned char)((1.0f - fade) * 127.0f);
		}

		position = Positions[i];
		position.z = 0.0f;
		position.RotateZ(Owner->Time * -0.75f);
		position.x += 1.0f;
		position.RotateY(Positions[i].z);
		Sprites[i].Position = position;
		Sprites[i].Size = Owner->GetSize() * Radius;
		Sprites[i].Color = ((alpha << 8 | red) << 8 | green) << 8 | blue;
	}
}

// 0x00508CB0
void mcExplosionParticles::Draw()
{
	gfxBeginSprites();
	gfxRenderState::SetTexture(Texture);
	Matrix34 matrix;
	matrix = Matrix;
	matrix.Scale(Radius);
	matrix.d.y = Owner->Time * RiseSpeed * 3.0f;
	matrix.ScaleFull(Owner->GetSize());
	matrix.Dot(Owner->Matrix);
	gfxRenderState::SetWorld(matrix);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxDrawSprites(1, Sprites, Frames, Count);
	gfxEndSprites();
}

// 0x00508DD0
mcExplosion *FUN_00508dd0(const Matrix34 &matrix, float size, float speed, float force, int flags)
{
	int i;
	for (i = 0; i < mcExplosion::MaxActive; i++) {
		if (Explosions[i] && !Explosions[i]->Active) {
			if (force > 0.0f) {
				Vector3 position = matrix.d;
				position.y -= 5.0f;
				mcForceFieldManager::Get()->GetActiveForceField(position, true, force, -1.0f, -1.0f, -1.0f);
			}
			Explosions[i]->Flags = flags;
			Explosions[i]->Active = true;
			Explosions[i]->Time = 0.0f;
			Explosions[i]->Matrix = matrix;
			Explosions[i]->Size = size;
			Explosions[i]->Speed = speed;
			Sound->StartAt(matrix.d, AUDIOMGR->ImpactGroup);
			break;
		}
	}
	return i < mcExplosion::MaxActive ? Explosions[i] : 0;
}

// 0x00508F20
void mcExplosion::Update()
{
	Time += datTimeManager::GetSeconds() * Speed;
	if (Time > Life * 4.0f) {
		Active = false;
		return;
	}
	if (Flags & PARTICLES)
		Particles->Update();
	if (Flags & GLOW)
		Glow->Update();
	if (Flags & DEBRIS)
		Debris->Update();
}

// 0x00508F80
void mcExplosion::Free()
{
	Particles->Free();
	Glow->Free();
	Sphere->Free();
}

// 0x00508FA0
mcExplosion::~mcExplosion()
{
	delete Unknown4C;
	delete Particles;
	delete Glow;
	delete Debris;
	delete Sphere;
}

// 0x00508FE0
void ResetExplosions()
{
	for (int i = 0; i < mcExplosion::MaxActive; i++)
		Explosions[i]->Active = false;
}

// 0x00509030
void UpdateExplosions()
{
	for (int i = 0; i < mcExplosion::MaxActive; i++)
		if (Explosions[i] && Explosions[i]->Active)
			Explosions[i]->Update();
}

// 0x00509060
void mcExplosionSphere::Draw()
{
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull(gfxCullNone);
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	Matrix34 matrix;
	camera.ToMatrix34(matrix);
	matrix.d = Owner->Matrix.d;
	if (!KeepSphereSides)
		matrix.c.Scale(-1.0f);
	matrix.Scale(Owner->Time * 25.0f);
	if (Owner->GetAge() < 1.0f) {
		float alpha = (1.0f - Owner->GetAge()) * 0.25f;
		gfxRenderState::SetColor((unsigned char)(alpha * 255.0f) << 24 | 0xffffff);
		gfxRenderState::SetWorld(matrix);
		if (Model)
			Model->Draw(Model->Shaders, 1);
		gfxRenderState::SetWorld(M34_IDENTITY);
	}
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetColor(0xffffffff);
	gfxRenderState::SetWorld(M34_IDENTITY);
}

// 0x005091A0
void mcExplosionGlow::Draw()
{
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	Matrix34 matrix;
	matrix.Identity3x3();
	matrix.d = Offset;
	matrix.Dot(Owner->Matrix);
	Vector3 right, up, position;
	Matrix44 camera;
	camera.a.Set(gfxRenderState::GetCamera().a);
	camera.b.Set(gfxRenderState::GetCamera().b);
	right.Set(camera.a.x, camera.a.y, camera.a.z);
	up.Set(camera.b.x, camera.b.y, camera.b.z);
	position = matrix.d;
	right.Scale(Size);
	up.Scale(Size);
	gfxRenderState::SetTexture(Texture);
	gfxRenderState::SetWorld(M34_IDENTITY);
	vglColor((unsigned char)(Alpha * 255.0f) << 24 | 0xffff7f);
	vglBegin(gfxTriangleStrip, 4);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(position + right - up);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(position + right + up);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(position - right - up);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(position - right + up);
	vglEnd();
}

// 0x00509500
void mcExplosionParticles::Load()
{
	Count = Max;
	Matrix.Identity();
	RiseSpeed = 2.0f;
	Texture = gfxGetTexture("fx_explosion_particle", 0, 0);
	rtHalton halton[3];
	halton[0].Init(1, 2);
	halton[1].Init(1, 3);
	halton[2].Init(1, 5);
	for (int i = 0; i < Count; i++) {
		float u = halton[0].GetNum();
		float v = halton[1].GetNum();
		float angle = halton[2].GetNum();
		LifeOffsets[i] = LocalRandom.frand() * 0.25f;
		Vector2 point;
		SampleDisk(u, v, point);
		Positions[i].Set(point.x, point.y, angle * (PI * 2.0f));
		Sprites[i].Size = 1.0f;
		Frames[i].Angle = 0;
		Frames[i].Frame = 0;
		Sprites[i].Color = 0x0fffffff;
	}
}

// 0x005096D0
void mcExplosion::Draw()
{
	gfxRenderState::SetFog(true);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	if (Flags & PARTICLES)
		Particles->Draw();
	if (Flags & GLOW)
		Glow->Draw();
	if (Flags & SPHERE)
		Sphere->Draw();
}

// 0x00509740
void mcExplosion::Init()
{
	Unknown4C->Owner = this;
	Particles->Owner = this;
	Glow->Owner = this;
	Debris->Owner = this;
	Sphere->Owner = this;
	Particles->Load();
	Glow->Load();
	Sphere->Load();
	Active = false;
	Time = 0.0f;
	Life = 5.0f;
	Matrix.Identity();
	Matrix.d.Set(0.0f, 0.0f, 0.0f);
	Size = 0.125f;
	Speed = 4.0f;
}

// 0x005097D0
void FreeExplosions()
{
	for (int i = 0; i < mcExplosion::MaxActive; i++) {
		Explosions[i]->Free();
		delete Explosions[i];
	}
	delete Sound;
	Sound = 0;
}

// 0x00509820
void DrawExplosions()
{
	for (int i = 0; i < mcExplosion::MaxActive; i++)
		if (Explosions[i] && Explosions[i]->Active)
			Explosions[i]->Draw();
}

// 0x00509850
mcExplosion::mcExplosion()
{
#line 1013
	Unknown4C = NEW mcExplosionUnknown4C;
	Particles = NEW mcExplosionParticles;
	Glow = NEW mcExplosionGlow;
	Debris = NEW mcExplosionDebris;
	Sphere = NEW mcExplosionSphere;
	Active = false;
}

// 0x00509900
void LoadExplosions()
{
	Stream *file = ASSETP->Open("tune/effects/expl", "raw", false, true);
	file->Read(Palette, sizeof(Palette));
	file->Close();
#line 1049
	Sound = NEW mcSoundFx3D;
	Sound->Init(1, 0);
	Sound->AddSound("impacts:explosion");
	Sound->SetRadius(50.0f, 250.0f);
	for (int i = 0; i < mcExplosion::MaxActive; i++) {
#line 1056
		Explosions[i] = NEW mcExplosion;
		Explosions[i]->Init();
	}
}
