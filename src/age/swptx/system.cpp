// The file name is in the exe, next to its allocations.
#include "swptx/system.h"
#include "swptx/birth.h"
#include "core/new.h"
#include "data/timemgr.h"
#include "fx/billboard.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"
#include "vector/sumorder.h"
#include "data/random.h"
#include "gfx/draw.h"
#include <stdlib.h>



enum { BatchSize = 32 };                                 // billboards at once, our name

// The names of the two below and of WrapKey are ours.
inline int ClampColor(float value)
{
	return value >= 255.0f ? 255 : value <= 0.0f ? 0 : fxRoundToShort(value);
}

// 0x00559770
static unsigned int LerpColor(unsigned int a, unsigned int b, float t, float opacity)
{
	float alphaA = (float)(a >> 24);
	float redA = (float)(a >> 16 & 0xFF);
	float greenA = (float)(a >> 8 & 0xFF);
	float blueA = (float)(a & 0xFF);
	float redB = (float)(b >> 16 & 0xFF);
	float greenB = (float)(b >> 8 & 0xFF);
	float blueB = (float)(b & 0xFF);
	float alphaB = (float)(b >> 24);
	float red = (redB - redA) * t + redA;
	float green = (greenB - greenA) * t + greenA;
	float blue = (blueB - blueA) * t + blueA;
	float alpha = ((alphaB - alphaA) * t + alphaA) * opacity;
	int redInt = ClampColor(red);
	int greenInt = ClampColor(green);
	int blueInt = ClampColor(blue);
	int alphaInt = ClampColor(alpha);
	return PackColor(redInt, greenInt, blueInt, alphaInt);
}

// 0x00559990
swPtxSystemBase::~swPtxSystemBase()
{
}

// 0x005599A0
swPtxPoolParticle::swPtxPoolParticle()
{
	Position.Set(0.0f, 0.0f, 0.0f);
	Velocity.Set(0.0f, 0.0f, 0.0f);
	AgeRate = 1.0f;
	Age = 1.5f;
	RotateSpeed = 0.0f;
	Rule = 0;
	ColorBirth = 0xFFFFFFFF;
	ColorDeath = 0xFFFFFFFF;
	Tile = 0;
}

// 0x005599E0
swPtxPool::~swPtxPool()
{
	delete[] Particles;
	delete[] VisibleBlend2;
	delete[] Visible;
}

inline float GetDistance(const Vector4 &plane, const Vector3 &point)
{
	return plane.y * point.y + plane.z * point.z + plane.x * point.x - plane.w;
}

// Turns an index that is a little outside the table around.
// The original reads behind the last key at the very end of a life.
inline int GetKey(float age)
{
	return Min(fxRoundToShort(age * swPtxBirthRule::KeyCount), swPtxBirthRule::KeyCount - 1);
}

inline int WrapKey(int key)
{
	if (key >= swPtxBirthRule::KeyCount)
		key -= swPtxBirthRule::KeyCount;
	if (key < 0)
		key += swPtxBirthRule::KeyCount;
	return key;
}

// 0x00559A10
void swPtxPool::Draw(int)
{
	if (!ActiveCount)
		return;

	gfxCompare zCompare = gfxRenderState::GetZCompare();
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxRenderState::SetZWriteEnable(false);
	float unknown = gfxRenderState::GetUnknown008583E4();
	gfxRenderState::FUN_005ee8f0(0.0f);
	bool lighting = gfxRenderState::GetLighting();
	gfxRenderState::SetLighting(false);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull(gfxCullNone);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxRenderState::SetAlphaBlend(true);
	gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();
	gfxRenderState::SetAlphaRef(0);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetFog(true);
	gfxRenderState::SetWorld(gfxIdentity);

	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	int drawn = 0;
	gfxRenderState::SetTexture(Texture);
	fxSetBillboardColumns(Columns);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	int inBatch = 0;
	int count = VisibleCount;
	if (count >= BatchSize)
		count = BatchSize;
	if (VisibleCount) {
		fxBeginBillboards(count);
		for (int i = 0; i < VisibleCount; i++) {
			swPtxPoolParticle *particle = Visible[i];
			if (particle->Age <= 1.0f) {
				if (inBatch >= count) {
					count = VisibleCount - drawn;
					if (count >= BatchSize)
						count = BatchSize;
					if (!count)
						break;
					fxEndBillboards();
					fxBeginBillboards(count);
					inBatch = 0;
				}
				int key = GetKey(particle->Age);
				float turn = particle->RotateSpeed * particle->Age * swPtxBirthRule::KeyCount;
				turn *= -1.0f;
				int angle = WrapKey(fxRoundToShort(turn));
				int tile;
				if (particle->Rule->CycleFrames) {
					short end = particle->Rule->EndTextureTile;
					short start = particle->Rule->StartTextureTile;
					if (start != end) {
						tile = (int)(datTimeManager::GetElapsedTime() * 10.0f + particle->Tile);
						if (tile > end)
							tile = (tile - start) % (end - start) + start;
					} else
						tile = particle->Tile;
				} else
					tile = particle->Tile;
				unsigned int color = LerpColor(particle->ColorBirth, particle->ColorDeath, particle->Age, 1.0f);
				fxDrawBillboard(tile, particle->Rule->Keys[angle].Angle, particle->Position.x, particle->Position.y, particle->Position.z,
					particle->Rule->Keys[key].Radius.x, particle->Rule->Keys[key].Radius.y, color);
				drawn++;
				inBatch++;
			}
		}
		fxEndBillboards();
	}

	drawn = 0;
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	inBatch = 0;
	if (VisibleBlend2Count) {
		count = VisibleBlend2Count;
		if (count >= BatchSize)
			count = BatchSize;
		fxBeginBillboards(count);
		for (int i = 0; i < VisibleBlend2Count; i++) {
			swPtxPoolParticle *particle = VisibleBlend2[i];
			if (particle->Age <= 1.0f) {
				if (inBatch >= count) {
					count = VisibleBlend2Count - drawn;
					if (count >= BatchSize)
						count = BatchSize;
					if (!count)
						break;
					fxEndBillboards();
					fxBeginBillboards(count);
					inBatch = 0;
				}
				int key = (int)(particle->Age * swPtxBirthRule::KeyCount);
				float turn = particle->RotateSpeed * particle->Age * swPtxBirthRule::KeyCount;
				int angle = WrapKey((int)(turn * -1.0f));
				int tile;
				if (particle->Rule->CycleFrames) {
					short end = particle->Rule->EndTextureTile;
					short start = particle->Rule->StartTextureTile;
					if (start != end) {
						tile = (int)(datTimeManager::GetElapsedTime() * 10.0f + particle->Tile);
						if (tile > end)
							tile = (tile - start) % (end - start) + start;
					} else
						tile = particle->Tile;
				} else
					tile = particle->Tile;
				unsigned int color = LerpColor(particle->ColorBirth, particle->ColorDeath, particle->Age, 1.0f);
				fxDrawBillboard(tile, particle->Rule->Keys[angle].Angle, particle->Position.x, particle->Position.y, particle->Position.z,
					particle->Rule->Keys[key].Radius.x, particle->Rule->Keys[key].Radius.y, color);
				drawn++;
				inBatch++;
			}
		}
		fxEndBillboards();
	}

	gfxRenderState::SetZCompare(zCompare);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::FUN_005ee8f0(unknown);
	gfxRenderState::SetLighting(lighting);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetAlphaBlend(alphaBlend);
	gfxRenderState::SetAlphaCompare(alphaCompare);
	gfxRenderState::SetAlphaRef(alphaRef);
}

// 0x00559F10
void swPtxPool::Update()
{
	float seconds = datTimeManager::GetSeconds();
	VisibleCount = 0;
	VisibleBlend2Count = 0;
	Vector4 plane;
	plane.ComputePlane((const Vector3 &)gfxRenderState::GetCamera().d, (const Vector3 &)gfxRenderState::GetCamera().c);
	ActiveCount = 0;
	for (int i = 0; i < Count; i++) {
		Particles[i].Age += seconds * Particles[i].AgeRate;
		if (Particles[i].Age <= 1.0f) {
			Particles[i].Velocity.y += seconds * Particles[i].Rule->Keys[0].Acceleration.y;
			Particles[i].Velocity.x *= 1.0f - seconds * Particles[i].Rule->Keys[0].Damping.x;
			Particles[i].Velocity.y *= 1.0f - seconds * Particles[i].Rule->Keys[0].Damping.y;
			Particles[i].Velocity.z *= 1.0f - seconds * Particles[i].Rule->Keys[0].Damping.z;
			Particles[i].Position.x += seconds * Particles[i].Velocity.x;
			Particles[i].Position.y += seconds * Particles[i].Velocity.y;
			Particles[i].Position.z += seconds * Particles[i].Velocity.z;
			Particles[i].Depth = -GetDistance(plane, Particles[i].Position);
			if (Particles[i].Depth > 1.0f) {
				if (Particles[i].Rule->BlendSet == 2)
					VisibleBlend2[VisibleBlend2Count++] = &Particles[i];
				else
					Visible[VisibleCount++] = &Particles[i];
			}
			ActiveCount++;
		}
	}
}


inline int RandomInt(int min, int max)
{
	return LocalRandom.irand() % (max - min + 1) + min;
}

// 0x0055A0A0
void swPtxPool::Birth(const Vector3 &position, int count, swPtxBirthRule *rule)
{
	while (count) {
		swPtxPoolParticle &particle = Particles[Next];
		particle.Rule = rule;
		Vector4 birth;
		birth.Set(rule->ColorBirth);
		particle.ColorBirth = PackColor(birth);
		Vector4 death;
		death.Set(rule->ColorDeath);
		particle.ColorDeath = PackColor(death);
		particle.Age = 0.0f;

		float life = LocalRandom.frand(-rule->LifeVar, rule->LifeVar);
		life += rule->Life;
		if (life < 0.0f)
			life *= -1.0f;
		else if (life == 0.0f)
			life += rule->LifeVar * 0.5f;
		particle.AgeRate = 1.0f / life;

			float offsetX = LocalRandom.frand(-rule->PositionVar.x, rule->PositionVar.x);
		float offsetY = LocalRandom.frand(-rule->PositionVar.y, rule->PositionVar.y);
		float offsetZ = LocalRandom.frand(-rule->PositionVar.z, rule->PositionVar.z);
		float velocityX = LocalRandom.frand(-rule->VelocityVar.x, rule->VelocityVar.x);
		float velocityY = LocalRandom.frand(-rule->VelocityVar.y, rule->VelocityVar.y);
		float velocityZ = LocalRandom.frand(-rule->VelocityVar.z, rule->VelocityVar.z);
		particle.Position.Set(offsetX + position.x, offsetY + position.y, offsetZ + position.z);
		particle.Velocity.Set(velocityX + rule->Velocity.x, velocityY + rule->Velocity.y, velocityZ + rule->Velocity.z);
		particle.RotateSpeed = LocalRandom.frand(-rule->RotateVar, rule->RotateVar);
		particle.Tile = (unsigned char)RandomInt(rule->StartTextureTile, rule->EndTextureTile);

		if (++Next >= Count)
			Next = 0;
		count--;
	}
}

// 0x0055A4C0
void swPtxPool::Birth(const Vector3 &position, int count, const Matrix34 &matrix, swPtxBirthRule *rule)
{
	Vector3 velocity;
	velocity.Set(rule->Velocity);
	Vector3 velocityVar;
	velocityVar.Set(rule->VelocityVar);
	Vector3 positionVar;
	positionVar.Set(rule->PositionVar);
	Vector3 newVelocity, newVelocityVar, newPositionVar;
	Transform3x3InOrder<132, 132, 231>(newVelocity, rule->Velocity, matrix);
	Transform3x3InOrder<123, 132, 132>(newVelocityVar, rule->VelocityVar, matrix);
	Transform3x3InOrder<132, 231, 231>(newPositionVar, rule->PositionVar, matrix);
	rule->Velocity = newVelocity;
	rule->VelocityVar = newVelocityVar;
	rule->PositionVar = newPositionVar;
	Birth(position, count, rule);
	rule->Velocity = velocity;
	rule->VelocityVar = velocityVar;
	rule->PositionVar = positionVar;
}

// 0x0055A6B0
void swPtxPool::Reset()
{
	for (int i = 0; i < Count; i++)
		Particles[i].Age = 1000.0f;
}


// 0x0055A6E0
void swPtxSystem::InitParticle(swPtxParticle *particle)
{
	particle->Age = 0.0f;

	float life = LocalRandom.frand(-Rule->LifeVar, Rule->LifeVar);
	life += Rule->Life;
	if (life < 0.0f)
		life *= -1.0f;
	else if (life == 0.0f)
		life += Rule->LifeVar * 0.5f;
	particle->AgeRate = 1.0f / life;

	float offsetX = LocalRandom.frand(-Rule->PositionVar.x, Rule->PositionVar.x);
	float offsetY = LocalRandom.frand(-Rule->PositionVar.y, Rule->PositionVar.y);
	float offsetZ = LocalRandom.frand(-Rule->PositionVar.z, Rule->PositionVar.z);
	float velocityX = LocalRandom.frand(-Rule->VelocityVar.x, Rule->VelocityVar.x);
	float velocityY = LocalRandom.frand(-Rule->VelocityVar.y, Rule->VelocityVar.y);
	float velocityZ = LocalRandom.frand(-Rule->VelocityVar.z, Rule->VelocityVar.z);
	particle->Position.Set(offsetX + Position.x, offsetY + Position.y, offsetZ + Position.z);
	particle->Velocity.Set(velocityX + Rule->Velocity.x, velocityY + Rule->Velocity.y, velocityZ + Rule->Velocity.z);
	particle->Velocity.Add(Velocity);
	particle->RotateSpeed = LocalRandom.frand(-Rule->RotateVar, Rule->RotateVar);
	particle->Tile = (unsigned char)RandomInt(Rule->StartTextureTile, Rule->EndTextureTile);
}

// 0x0055AA10
void swPtxSystem::BirthRotated(int count, const Matrix34 &matrix)
{
	Vector3 velocity;
	velocity.Set(Rule->Velocity);
	Vector3 velocityVar;
	velocityVar.Set(Rule->VelocityVar);
	Vector3 positionVar;
	positionVar.Set(Rule->PositionVar);
	Vector3 newVelocity, newVelocityVar, newPositionVar;
	Transform3x3InOrder<132, 231, 123>(newVelocity, Rule->Velocity, matrix);
	Transform3x3InOrder<123, 132, 231>(newVelocityVar, Rule->VelocityVar, matrix);
	Transform3x3InOrder<231, 231, 132>(newPositionVar, Rule->PositionVar, matrix);
	Rule->Velocity = newVelocity;
	Rule->VelocityVar = newVelocityVar;
	Rule->PositionVar = newPositionVar;
	Birth(count);
	Rule->Velocity = velocity;
	Rule->VelocityVar = velocityVar;
	Rule->PositionVar = positionVar;
}

// 0x0055AC50
swPtxParticle *swPtxSystem::GetParticle(int index)
{
	return &Group->Particles[index];
}

// 0x0055AC60
void swPtxSystem::SetRule(const char *name)
{
	Rule = swPtxBirthRule::Get(name, false);
}

// 0x0055AC80
void swPtxSystem::SetCount(int count)
{
	if (!Group)
		Group = NEW swPtxGroup;
	if (Rule) {
		if (!count)
			count = Rule->NumInitialParticles;
		Rule->NumInitialParticles = count;
	}
	Group->Init(count);
	SpewCount = 1.0f;
	Active = Group->Active;
}

// 0x0055ACF0
void swPtxParticle::Insert(swPtxParticle *particle, swPtxParticle *particles)
{
	particle->Next = Next;
	particle->Previous = (unsigned short)(this - particles);
	if (Next != None)
		particles[Next].Previous = (unsigned short)(particle - particles);
	Next = (unsigned short)(particle - particles);
}

// 0x0055AD60
swPtxSystem::swPtxSystem()
{
	Group = 0;
	Rule = 0;
	Count = 0;
	MaxCount = 0xFFFF;
	SpewCount = 1.0f;
	Position.Zero();
	Velocity.Zero();
	Oldest = 0;
	Unknown34 = 0;
}

// 0x0055ADC0
swPtxSystem::~swPtxSystem()
{
	delete Group;
}

// 0x0055ADF0
swPtxPool::swPtxPool(int count)
{
	Particles = NEW swPtxPoolParticle[count];
	VisibleBlend2 = NEW swPtxPoolParticle *[count];
	Visible = NEW swPtxPoolParticle *[count];
	Next = 0;
	Count = count;
	ActiveCount = 0;
	Texture = 0;
	VisibleBlend2Count = 0;
	VisibleCount = 0;
	Unknown20 = 0;
	Unknown24 = 0;
	Columns = 1;
}

// 0x0055AED0
void swPtxSystem::Birth(int count)
{
	if (!Rule)
		return;

	int i = 0;
	bool space = Count < Rule->NumInitialParticles && Count < MaxCount;
	swPtxParticle *particle = Group->Free->GetNext(Group->Particles);
	while (space && i < count && particle) {
		particle->Remove(Group->Particles);
		Active->Insert(particle, Group->Particles);
		if (!Oldest || Oldest == Active)
			Oldest = particle;
		i++;
		Count++;
		InitParticle(particle);
		particle = Group->Free->GetNext(Group->Particles);
		space = Count + i < Rule->NumInitialParticles && Count + i < MaxCount;
	}

	while (Rule->Recycle && i < count && (particle = Oldest) != 0) {
		Oldest = particle->GetPrevious(Group->Particles);
		particle->Remove(Group->Particles);
		Active->Insert(particle, Group->Particles);
		InitParticle(particle);
		if (Oldest == Active)
			Oldest = particle;
		i++;
	}
}

// Moves every particle to the free list, and up by 1000.
// 0x0055B0A0
void swPtxSystem::Reset()
{
	swPtxParticle *next;
	for (swPtxParticle *particle = Active->GetNext(Group->Particles); particle; particle = next) {
		next = particle->GetNext(Group->Particles);
		particle->Remove(Group->Particles);
		// The same as list->Insert(particle, particles), written out.
		swPtxParticle *list = Group->Free;
		swPtxParticle *particles = Group->Particles;
		particle->Next = list->Next;
		particle->Previous = (unsigned short)(list - particles);
		if (list->Next != swPtxParticle::None)
			particles[list->Next].Previous = (unsigned short)(particle - particles);
		list->Next = (unsigned short)(particle - particles);
		particle->Position.y += 1000.0f;
	}
	Count = 0;
	Oldest = 0;
}

// 0x0055B1C0
void swPtxSystem::Update()
{
	if (!Rule)
		return;

	if (Rule->Rate != 0.0f) {
		float spew = datTimeManager::GetSeconds() * Rule->Rate + SpewCount;
		int count = (int)spew;
		SpewCount = spew - count;
		if (count)
			Birth(count);
	}

	swPtxParticle *next;
	swPtxParticle *particle = Active->GetNext(Group->Particles);
	Count = 0;
	float seconds = datTimeManager::GetSeconds();
	while (particle) {
		next = particle->GetNext(Group->Particles);
		particle->Age += seconds * particle->AgeRate;
		if (particle->Age <= 1.0f) {
			int key = GetKey(particle->Age);
			particle->Velocity.x += seconds * Rule->Keys[key].Acceleration.x;
			particle->Velocity.y += seconds * Rule->Keys[key].Acceleration.y;
			particle->Velocity.z += seconds * Rule->Keys[key].Acceleration.z;
			particle->Velocity.x *= 1.0f - seconds * Rule->Keys[key].Damping.x;
			particle->Velocity.y *= 1.0f - seconds * Rule->Keys[key].Damping.y;
			particle->Velocity.z *= 1.0f - seconds * Rule->Keys[key].Damping.z;
			particle->Position.x += seconds * particle->Velocity.x;
			particle->Position.y += seconds * particle->Velocity.y;
			particle->Position.z += seconds * particle->Velocity.z;
			Count++;
		} else {
			if (Oldest == particle)
				Oldest = particle->GetPrevious(Group->Particles);
			particle->Remove(Group->Particles);
			Group->Free->Insert(particle, Group->Particles);
		}
		particle = next;
	}
}

// 0x0055B3D0
void swPtxSystem::Init(const char *rule, int count)
{
	delete Group;
	delete Rule;
	SetRule(rule);
	SetCount(count);
}


// 0x0055B420
void swPtxSystem::DrawParticles()
{
	int drawn = 0;
	fxSetBillboardColumns(Rule->Columns);
	swPtxParticle *particle = Active->GetNext(Group->Particles);
	while (drawn < Count) {
		int count = Count - drawn < BatchSize ? Count - drawn : BatchSize;
		fxBeginBillboards(count);
		for (int i = count - 1; i >= 0; i--) {
			int key = GetKey(particle->Age);
			float turn = particle->RotateSpeed * particle->Age * swPtxBirthRule::KeyCount;
			int angle = WrapKey((int)(turn * -1.0f));
			swPtxBirthRule *rule = Rule;
			int tile;
			short end = rule->EndTextureTile;
			if (rule->CycleFrames && rule->StartTextureTile != end) {
				tile = (int)(datTimeManager::GetElapsedTime() * 10.0f + particle->Tile);
				if (tile > rule->EndTextureTile)
					tile = (tile - rule->StartTextureTile) % (rule->EndTextureTile - rule->StartTextureTile) + rule->StartTextureTile;
			} else {
				tile = particle->Tile;
			}
			fxDrawBillboard(tile, rule->Keys[angle].Angle, particle->Position.x, particle->Position.y, particle->Position.z,
				rule->Keys[key].Radius.x, rule->Keys[key].Radius.y, rule->Keys[key].Color);
			particle = particle->GetNext(Group->Particles);
		}
		drawn += count;
		fxEndBillboards();
	}
}

// 0x0055B610
void swPtxSystem::Draw(int)
{
	if (!Rule || !Count)
		return;

	gfxCompare zCompare = gfxRenderState::GetZCompare();
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	bool zWrite = gfxRenderState::GetZWriteEnable();
	gfxRenderState::SetZWriteEnable(false);
	float unknown = gfxRenderState::GetUnknown008583E4();
	gfxRenderState::FUN_005ee8f0(0.0f);
	bool lighting = gfxRenderState::GetLighting();
	gfxRenderState::SetLighting(false);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull(gfxCullNone);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxRenderState::SetAlphaBlend(true);
	bool fog = gfxRenderState::GetFog();
	gfxRenderState::SetFog(Rule->Fog);
	gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
	gfxRenderState::SetBlendSet((gfxBlendSet)Rule->BlendSet, 128);
	gfxCompare alphaCompare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();
	gfxRenderState::SetAlphaRef(0);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	vglBindTexture(Rule->Texture);
	gfxRenderState::SetWorld(gfxIdentity);

	DrawParticles();

	gfxRenderState::SetZCompare(zCompare);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::FUN_005ee8f0(unknown);
	gfxRenderState::SetLighting(lighting);
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetAlphaBlend(alphaBlend);
	gfxRenderState::SetFog(fog);
	gfxRenderState::SetBlendSet(blendSet, 128);
	gfxRenderState::SetAlphaCompare(alphaCompare);
	gfxRenderState::SetAlphaRef(alphaRef);
}
