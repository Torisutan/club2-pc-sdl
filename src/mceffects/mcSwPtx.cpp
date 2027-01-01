// The file name is from the exe (allocations). For the names see the header. #line gives an allocation its original line number.
#include "mceffects/swptx.h"

#include "core/new.h"
#include "data/timemgr.h"
#include "gfx/texture.h"
#include "swptx/birth.h"


mcSwPtx *SWPTX;                                          // 0x0069C858
static int BirthPhase;                                   // 0x0069C85C
static int BirthFrame;                                   // 0x0069C860

// 0x00503140
mcSwPtx::mcSwPtx()
{
	Count = 0;
	Birth = true;
}

// 0x00503150
mcSwPtx *mcSwPtx::Create()
{
#line 48
	return SWPTX = NEW mcSwPtx;
}

// 0x00503180
void mcSwPtx::Draw()
{
	for (int i = 0; i < Count; i++)
		Systems[i]->Draw(3);
}

// 0x005031B0
void mcSwPtx::Remove(swPtxSystemBase *system)
{
	int i;
	for (i = 0; i < Count; i++)
		if (Systems[i] == system)
			break;
	delete Systems[i];
	for (; i < Count - 1; i++)
		Systems[i] = Systems[i + 1];
	Count--;
}

// 0x00503220
void mcSwPtx::Update()
{
	int phase = ++BirthFrame % (int)((datTimeManager::GetInvSeconds() > 45.0f ? 60.0f : 30.0f) * (1.0f / 30.0f));
	Birth = phase == 0;
	BirthPhase = phase;
	for (int i = 0; i < Count; i++)
		Systems[i]->Update();
}

// 0x005032A0
swPtxSystemBase *mcSwPtx::Add(swPtxSystemBase *system)
{
	Systems[Count] = system;
	Count++;
	return system;
}

// 0x005032C0
swPtxSystem *mcSwPtx::Add(const char *rule, int count)
{
#line 176
	Systems[Count] = NEW swPtxSystem;
	((swPtxSystem *)Systems[Count])->Init(rule, count);
	return (swPtxSystem *)Systems[Count++];
}

// 0x00503320
mcWaterTrailTune::mcWaterTrailTune()
{
	Size = 1.0f;
	SizeRate.Set(3.0f, 3.0f);
	Color.Set(1.0f);
	ColorRate.Set(0.0f, 0.0f, 0.0f, -1.0f);
}

// 0x00503370
mcWaterTrail::~mcWaterTrail()
{
	gfxReleaseTexture(Texture);
	System->Rule->Release();
	SWPTX->Remove(System);
}


// 0x005033C0
void mcWaterTrail::Update(Matrix34 matrix, bool active, float amount)
{
	Positions[Next] = matrix.d;
	Positions[Next].y += 0.4f;
	Matrices[Next] = matrix;
	if (active)
		Colors[Next] = Tune.Color;
	else
		Colors[Next].Set(Tune.Color.x, Tune.Color.y, Tune.Color.z, 0.0f);
	Sizes[Next].x = 0.0f;
	Sizes[Next].y = 0.0f;
	Next++;
	if (Next >= Num)
		Next = 0;

	for (int i = 0; i < Num; i++) {
		Sizes[i].x += datTimeManager::GetSeconds() * Tune.SizeRate.x;
		Sizes[i].y += datTimeManager::GetSeconds() * Tune.SizeRate.y;
		Colors[i].x += datTimeManager::GetSeconds() * Tune.ColorRate.x;
		Colors[i].y += datTimeManager::GetSeconds() * Tune.ColorRate.y;
		Colors[i].z += datTimeManager::GetSeconds() * Tune.ColorRate.z;
		Colors[i].w += datTimeManager::GetSeconds() * Tune.ColorRate.w;
		if (Colors[i].x < 0.0f)
			Colors[i].x = 0.0f;
		if (Colors[i].y < 0.0f)
			Colors[i].y = 0.0f;
		if (Colors[i].z < 0.0f)
			Colors[i].z = 0.0f;
		if (Colors[i].w < 0.0f)
			Colors[i].w = 0.0f;
	}

	Vector3 velocity = System->Rule->Velocity;
	Vector3 velocityVar = System->Rule->VelocityVar;
	System->Rule->Velocity = velocity * amount;
	System->Rule->VelocityVar = velocityVar * amount;
	if (active) {
		float births = amount * 2.0f;
		int count = (int)births;
		BirthCount += births - count;
		if (BirthCount > 1.0f) {
			count += (int)BirthCount;
			BirthCount -= (int)BirthCount;
		}
		int index = Next - 1;
		for (int i = 0; i < Num; i++) {
			if (index < 0)
				index = Num - 1;
			for (int j = 0; j < count; j++) {
				System->Position = Positions[index];
				System->BirthRotated(1, Matrices[index]);
			}
			index--;
		}
	}
	System->Rule->Velocity = velocity;
	System->Rule->VelocityVar = velocityVar;
}

// 0x005037B0
mcRipples::mcRipples()
{
	Texture = gfxGetTexture("fx_ripple", true, false);
	Next = 0;
	for (int i = 0; i < Num; i++) {
		Directions[i].Set(0.0f, 0.0f, 0.0f, 0.0f);
		Colors[i].Zero();
		Positions[i].Zero();
	}
}

// 0x00503820
mcRipples::~mcRipples()
{
	gfxReleaseTexture(Texture);
}

// 0x00503840
void mcRipples::Update(const Matrix34 &matrix, bool active, float amount)
{
	int last = Next - 1;
	if (last < 0)
		last = Num - 1;
	if (matrix.d.Dist2(Positions[last]) > 0.25f) {
		Positions[Next] = matrix.d;
		Positions[Next].y += 0.4f;
		if (active) {
			Colors[Next] = Tune.Color;
			Colors[Next].w *= amount;
		} else {
			Colors[Next].Set(Tune.Color.x, Tune.Color.y, Tune.Color.z, 0.0f);
		}
		Directions[Next].x = matrix.a.x;
		Directions[Next].y = 0.0f;
		Directions[Next].z = matrix.a.z;
		Directions[Next].w = 0.0f;
		Directions[Next].Normalize3();
		Directions[Next].w = Tune.Size;
		Next++;
		if (Next >= Num)
			Next = 0;
	}

	float seconds = datTimeManager::GetSeconds();
	for (int i = 0; i < Num; i++) {
		Directions[i].w += seconds * Tune.SizeRate.x;
		if (Directions[i].w > 3.0f)
			Directions[i].w = 3.0f;
		Colors[i].x += seconds * Tune.ColorRate.x;
		Colors[i].y += seconds * Tune.ColorRate.y;
		Colors[i].z += seconds * Tune.ColorRate.z;
		Colors[i].w += seconds * Tune.ColorRate.w;
		if (Colors[i].x < 0.0f)
			Colors[i].x = 0.0f;
		if (Colors[i].y < 0.0f)
			Colors[i].y = 0.0f;
		if (Colors[i].z < 0.0f)
			Colors[i].z = 0.0f;
		if (Colors[i].w < 0.0f)
			Colors[i].w = 0.0f;
	}
}

// 0x00503A90
void mcSwPtx::Destroy()
{
	for (int i = 0; i < SWPTX->Count; i++)
		delete SWPTX->Systems[i];
	delete SWPTX;
	SWPTX = 0;
}

// 0x00503AE0
mcWaterTrail::mcWaterTrail()
{
	Texture = 0;
	Next = 0;
	System = SWPTX->Add("tune/vehicle/waterTrail", 240);
	Texture = gfxGetTexture("fx_trailparticle", true, false);
	System->Rule->SetTexture(Texture, 1, 1);
	BirthCount = 0.0f;
}
