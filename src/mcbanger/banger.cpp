// The file name is in the exe, next to its allocations.
#include "mcbanger/banger.h"
#include "core/new.h"
#include "core/output.h"
#include "cranimation/animation.h"
#include "cranimation/blender.h"
#include "cranimation/skeldata.h"
#include "cranimation/skeleton.h"
#include "data/hash.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcai/trafficlight.h"
#include "mcaudio/impactsound.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcbanger/archetype.h"
#include "mcbanger/hingecollider.h"
#include "mceffects/glass.h"
#include "mceffects/mceffects.h"
#include "mcgame/car.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mclevel/level.h"
#include "ph/bound.h"
#include "ph/boundsphere.h"
#include "ph/impact.h"
#include "ph/level.h"
#include "ph/sleep.h"
#include "swptx/system.h"
#include "vector/mathutil.h"
#include "vector/pack.h"
#include "vector/transformpoint.h"
#include <float.h>
#include <math.h>
#include <string.h>
#include "mcbanger/bangermgr.h"
#include "mcbanger/forcefield.h"
#include "vector/sumorder.h"


// The largest distance at which a banger that is put back would be seen.
float Unknown00662800 = 150.0f;

HashTable mcBangerBirthRule::Table(101);

// The angle for a part of a turn, from 0 to 1.
static inline float GetAngle(float turn)
{
	turn *= 2.0f * PI;
	return -(turn - PI);
}

// The opposite of FUN_0060d500.
// 0x00473EA0
void FUN_00473ea0(Vector3 &angles, unsigned int packed)
{
	angles.x = GetAngle((packed & 0x7ff) / 2048.0f);
	angles.y = GetAngle((packed >> 11 & 0x7ff) / 2048.0f);
	angles.z = GetAngle((packed >> 22) / 1024.0f);
}


// 0x00473F40
static int ScaleParticleCount(int count)
{
	if (count > 2) {
		int divisor = 0;
		if (CurrentRace.Unknown159)
			divisor = 1;
		if (LEVEL->FUN_00518000())
			divisor += 2;
		int scaled = count / (CurrentRace.NumViews + divisor);
		if (scaled < 1)
			scaled = 1;
		return scaled;
	}
	return count;
}

// 0x00473F90
mcBangerModel::mcBangerModel()
{
	Type = 0;
}

// 0x00473FB0
mcBangerModel::~mcBangerModel()
{
	if (Type)
		Type->RefCount--;
}

// 0x00473FC0
void mcBangerModel::Init(const char *city, mcBangerType *type, const char *name)
{
	Type = type;
	Type->RefCount++;
	Prop.Init(city, Type->Name);

	const char *farNames[] = {
		"l_prop_flashing_light_red_x",
		"l_prop_light_red_x",
		"p_prop_flashing_light_red_x",
		"p_prop_light_red_x",
		"t_prop_flashing_light_red_x",
		"t_prop_light_red_x",
	};
	for (int i = 0; i < 6; i++) {
		if (strcmp(name, farNames[i]) == 0) {
			Prop.Flags |= mcPropModel::FLAG_FAR;
			break;
		}
	}
	Prop.SetFlag(mcPropModel::FLAG_ANIM_TEXTURE, strncmp(name + 7, "animtextureu", 12) == 0);
	Prop.SetFlag(mcPropModel::FLAG_FLASHING, strncmp(name + 7, "flashing", 8) == 0);
}

// 0x004740C0
mcBangerGfx::mcBangerGfx()
{
}

// 0x004740D0
mcBangerGfx::~mcBangerGfx()
{
	Model.Prop.SetVisible(false);
}

// 0x004740F0
void mcBangerGfx::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
}

// 0x00474110
void mcBangerGfx::Reset()
{
	Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	Model.Prop.SetVisible(true);
}

// 0x00474140
void mcBangerGfx::InitLights()
{
	Model.Prop.InitLights();
}

// 0x00474150
mcBangerFixed::mcBangerFixed()
{
	Size = 1.0f;
}


// 0x00474190
void mcBangerFixed::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
	SetArchetype(mcArchetypeBreak::Get(Model.GetType()->Name));
	if (!Archetype) {
		Errorf("mcBangerFixed:Init(): Archetype %s not found!", Model.GetType()->Name);
		return;
	}
	if (!Archetype->Bound) {
		Errorf("mcBangerFixed:Init(): Archetype %s bound is not found!", Model.GetType()->Name);
		return;
	}

	Vector3 size;
	Archetype->Bound->GetSize(size);
	Archetype->SetTypeFlags(0x1000, true);
	if (sqrtf(size.x * size.x + size.z * size.z) > 1.0f)
		Archetype->SetTypeFlags(0x10000, true);
	else
		Archetype->SetTypeFlags(0x10000, false);
	PHLEVEL->AddFixedObject(this);

	if (Model.GetType()->Obstacle) {
		const phBound *bound = Archetype->Bound;
		float minRadius = sqrtf(bound->Min.x * bound->Min.x + bound->Min.z * bound->Min.z);
		float maxRadius = sqrtf(bound->Max.x * bound->Max.x + bound->Max.z * bound->Max.z);
		Size = Max(minRadius, maxRadius) + 0.5f;
		Size = Clamp(Size, 1.0f, 3.0f);
		RAILNETWORK->Obstacles->Update(this);
	}
}


// 0x00474940
void mcBangerFixed::AddParticles(int index, float strength)
{
	const mcBangerType *type = Model.Type;
	const Matrix34 &matrix = Matrix;
	float rate = type->BirthRules[index]->EmitRate;
	if (type->BirthRules[index]->ImpactStrengthAffectsSpawnRate)
		rate *= strength;
	int count = ScaleParticleCount((int)rate);
	Vector3 position;
	position = type->BirthRules[index]->GetPosition();
	position.Dot(matrix);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);

	Vector4 oldBirth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 oldDeath(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 birth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 death(0.0f, 0.0f, 0.0f, 0.0f);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcLight *lights[2];
		lights[0] = 0;
		Vector4 ambient;
		ambient.Set(LEVEL->Conditions.AmbientLight);
		LEVEL->FindLights(position, lights, 2);
		float radius = LEVEL->Conditions.AmbientTweakRadius;
		float falloff = 1.0f / (radius * radius);
		float intensity = LEVEL->Conditions.AmbientTweakConstant * 1.4f;
		intensity *= 0.02f;
		if (lights[0]) {
			float amount = 1.0f - lights[0]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[0]->Type->Color;
				lightColor.Scale(amount * lights[0]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		if (lights[1]) {
			float amount = 1.0f - lights[1]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[1]->Type->Color;
				lightColor.Scale(amount * lights[1]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		Vector4 color;
		color = ambient;
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;

		float emissive = type->BirthRules[index]->Emissive;
		color.x += (1.0f - color.x) * emissive;
		color.y += (1.0f - color.y) * emissive;
		color.z += (1.0f - color.z) * emissive;
		oldBirth = type->BirthRules[index]->GetColorBirth();
		oldDeath = type->BirthRules[index]->GetColorDeath();
		birth.Set(oldBirth.x * color.x, oldBirth.y * color.y, oldBirth.z * color.z, oldBirth.w);
		death.Set(oldDeath.x * color.x, oldDeath.y * color.y, oldDeath.z * color.z, oldDeath.w);
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(birth);
		rule->SetColorDeath(death);
		rule->ComputeColor();
	}
	BANGERPTX->Birth(position, count, matrix, Model.Type->BirthRules[index]);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(oldBirth);
		rule->SetColorDeath(oldDeath);
		rule->ComputeColor();
	}
}


// 0x00474FC0
bool mcBangerFixed::Virtual18(phImpact *impact, phInst *other)
{
	float force = impact->GetTotalImpulse(this).Length2();
	float strength = force * 0.00001f;
	if (force > 0.0f)
		force = sqrtf(force);
	if (strength > 1.0f)
		strength = 1.0f;

	if (Model.Type->HasEffect(mcBangerType::SPARK)) {
		Vector4 colorBirth;
		colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
		Vector4 colorDeath;
		colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);
		Vector3 position;
		position = Model.Type->Spark->GetPosition();
		TransformInOrder<231, 123, 123>(position, position, Matrix);
		int count = Model.Type->Spark->GetCount(strength);
		Vector3 velocity;
		GetLocalVelocity(position, velocity);
		velocity.Scale(datTimeManager::GetSeconds());
		if (Model.Type->Spark->MinForceToSpawn < force) {
			count = ScaleParticleCount(count);
			const mcBangerBirthRule *rule = Model.Type->Spark;
			float life = rule->Life;
			Vector3 end;
			end.Add(position, velocity);
			FUN_005073f0(count, position, end, rule->Velocity, rule->VelocityVar, colorBirth, colorDeath,
				life, Matrix.d.y, rule->Keys[0].Radius.x);
		}
		if (Model.Type->ParticleSound && !Model.Type->ParticleSound->IsPlaying())
			Model.Type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
	}

	if (force > 500.0f)
		PlayBumpSound(force);
	for (int i = 0; i < Model.Type->NumParticles; i++) {
		if (Model.Type->BirthRules[i]->MinForceToSpawn < force)
			AddParticles(i, strength);
	}
	return true;
}


// 0x00475350
void mcBanger::AddParticles(int index, float strength)
{
	const mcBangerType *type = Model.Type;
	Matrix34 start;
	const Matrix34 *matrix;
	if (type->BirthRules[index]->InheritMatrix) {
		matrix = &Matrix;
	} else {
		// where it stood, without its rotation
		start.d.Set(Unknown44, Unknown42 * 0.01f - 200.0f, Unknown48);
		start.a.Set(1.0f, 0.0f, 0.0f);
		start.b.Set(0.0f, 1.0f, 0.0f);
		start.c.Set(0.0f, 0.0f, 1.0f);
		matrix = &start;
	}
	float rate = type->BirthRules[index]->EmitRate;
	if (type->BirthRules[index]->ImpactStrengthAffectsSpawnRate)
		rate *= strength;
	int count = ScaleParticleCount((int)rate);
	Vector3 position;
	position = type->BirthRules[index]->GetPosition();
	position.Dot(*matrix);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);

	Vector4 oldBirth(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 oldDeath(0.0f, 0.0f, 0.0f, 0.0f);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcLight *lights[2];
		lights[0] = 0;
		Vector4 ambient;
		ambient.Set(LEVEL->Conditions.AmbientLight);
		LEVEL->FindLights(position, lights, 2);
		float radius = LEVEL->Conditions.AmbientTweakRadius;
		float falloff = 1.0f / (radius * radius);
		float intensity = LEVEL->Conditions.AmbientTweakConstant * 0.02f;
		bool lit = false;
		if (lights[0]) {
			float amount = 1.0f - lights[0]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				lit = true;
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[0]->Type->Color;
				lightColor.Scale(amount * lights[0]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		if (lights[1]) {
			float amount = 1.0f - lights[1]->Position.Dist2(position) * falloff;
			if (amount > 0.0f) {
				lit = true;
				if (amount > 1.0f)
					amount = 1.0f;
				Vector4 lightColor;
				lightColor = lights[1]->Type->Color;
				lightColor.Scale(amount * lights[1]->Type->Intensity * intensity);
				ambient.Add(lightColor, ambient);
			}
		}
		Vector4 color;
		color = lit ? ambient : LEVEL->Conditions.AmbientLight;
		color.x *= 1.5f;
		color.y *= 1.5f;
		color.z *= 1.5f;
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;

		float emissive = type->BirthRules[index]->Emissive;
		color.x += (1.0f - color.x) * emissive;
		color.y += (1.0f - color.y) * emissive;
		color.z += (1.0f - color.z) * emissive;
		color.w += (1.0f - color.w) * emissive;
		oldBirth = type->BirthRules[index]->GetColorBirth();
		oldDeath = type->BirthRules[index]->GetColorDeath();
		Vector4 birth;
		birth = color;
		birth.w = oldBirth.w;
		Vector4 death;
		death = color;
		death.w = oldDeath.w;
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(birth);
		rule->SetColorDeath(death);
		rule->ComputeColor();
	}
	BANGERPTX->Birth(position, count, *matrix, Model.Type->BirthRules[index]);
	if (type->BirthRules[index]->RecieveAmbientLighting) {
		mcBangerBirthRule *rule = type->BirthRules[index];
		rule->SetColorBirth(oldBirth);
		rule->SetColorDeath(oldDeath);
		rule->ComputeColor();
	}
}


// 0x00475A50
void mcBanger::AddSparks(float strength)
{
	const mcBangerType *type = Model.Type;
	Vector3 position = type->Spark->Position;
	char numParts = type->NumParts;
	Vector4 colorBirth;
	colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Vector4 colorDeath;
	colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);

	Matrix34 matrix;
	if (numParts)
		matrix.Set(Parts[0].Matrix);
	else
		matrix.Set(Matrix);
	position.Dot(matrix);
	Vector3 velocity(0.0f, 0.0f, 0.0f);

	if (Unknown0F) {
		phCollider *collider;
		if (numParts)
			collider = PHLEVEL->GetCollider(Parts[0].LevelIndex);
		else
			collider = PHLEVEL->GetCollider(LevelIndex);
		if (collider) {
			phInertialCS *inertialCS = collider->InertialCS;
			if (inertialCS)
				inertialCS->GetLocalVelocity(position, velocity, 0);
			else
				velocity.Zero();
		}
	} else {
		GetLocalVelocity(position, velocity);
	}
	velocity.Scale(datTimeManager::GetSeconds());

	float rate = type->Spark->EmitRate;
	int count = ScaleParticleCount((int)(rate * strength));
	const mcBangerBirthRule *rule = type->Spark;
	float life = rule->Life;
	Vector3 start;
	start.Subtract(position, velocity);
	FUN_005073f0(count, position, start, rule->Velocity, rule->VelocityVar, colorBirth, colorDeath, life,
		Matrix.d.y, rule->Keys[0].Radius.x);
	if (type->ParticleSound && !type->ParticleSound->IsPlaying())
		type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
}

// 0x00476240
mcBangerFixed::~mcBangerFixed()
{
	Remove();
}

// 0x00474320
void mcBangerFixed::Reset()
{
	Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	Model.Prop.SetVisible(true);
	if (Model.Type->Obstacle) {
		RAILNETWORK->Obstacles->Remove(this);
		RAILNETWORK->Obstacles->Update(this);
	}
}

// 0x00474380
void mcBangerFixed::Remove()
{
	Model.Prop.SetVisible(false);
	if (LevelIndex != NoLevelIndex)
		PHLEVEL->DeleteObject(LevelIndex);
	if (Model.Type->Obstacle)
		RAILNETWORK->Obstacles->Remove(this);
}

// 0x004743D0
void mcBangerFixed::InitLights()
{
	Model.Prop.InitLights();
}

// 0x004743E0
const Matrix34 &mcBangerFixed::GetObstacleMatrix()
{
	return Matrix;
}

// 0x004743F0
const Vector3 &mcBangerFixed::GetVelocity()
{
	return ORIGIN;
}

// 0x00474400
float mcBangerFixed::GetSize(Vector2 &size)
{
	size.Set(Size, Size);
	return Size;
}

// 0x00474420
void mcBanger::InitLights()
{
	Model.Prop.InitLights();
	for (int i = 0; i < Unknown0E; i++)
		Parts[i].Prop.InitLights();
}

// 0x00474460
bool mcBanger::IsPlayerNear(float distance2) const
{
	bool isNear = false;
	int count = CurrentRace.NumPlayers;
	for (int i = 0; i < count; i++) {
		if (CurrentRace.Players[i].View != -1 && PLAYERMGR->IsValid(i)) {
			const Vector3 &position = PLAYERMGR->GetPlayer(i)->GetCar()->GetPosition();
			float x = position.x - Matrix.d.x;
			float z = position.z - Matrix.d.z;
			if (x * x + z * z < distance2) {
				isNear = true;
				break;
			}
		}
	}
	return isNear;
}

// 0x00474500
bool mcBanger::CanPutBack() const
{
	float distance2 = Unknown00662800 * Unknown00662800;
	if (Unknown0F & FLAG_BROKEN) {
		if (IsPlayerNear(distance2))
			return false;
		return true;
	}
	return false;
}

// 0x00474530
void mcBanger::Remove(bool delete_)
{
	Model.Prop.SetVisible(false);
	if (delete_)
		PHLEVEL->DeleteInst(this);
	else if (LevelIndex != NoLevelIndex && LevelIndex != StartLevelIndex)
		PHLEVEL->DisableObject(LevelIndex);
	for (int i = 0; i < Unknown0E; i++) {
		Parts[i].Prop.SetVisible(false);
		if (Parts[i].LevelIndex != NoLevelIndex)
			PHLEVEL->DeleteObject(Parts[i].LevelIndex);
	}
	Unknown0F = FLAG_GONE;
}

// 0x004745D0
void mcBanger::GetStartMatrix(Matrix34 &matrix) const
{
	matrix.d.Set(Unknown44, Unknown42 * 0.01f - 200.0f, Unknown48);
	Vector3 angles;
	FUN_00473ea0(angles, Unknown4C);
	matrix.FromEulersZXY(angles);
}

// 0x00474630
float mcBanger::GetTimeSinceBreak() const
{
	return fmodf(datTimeManager::GetElapsedTime() - Unknown0C * (1.0f / 30.0f), 2180.0f);
}

// 0x00474660
void mcBanger::PlayImpactSound(phImpact *impact, phInst *inst)
{
	if (Model.Type->ImpactSound && !Model.Type->ImpactSound->IsPlaying()) {
		float force = impact->GetTotalImpulse(inst).Length() - 1000.0f;
		if (force > 0.0f) {
			force *= 0.001f;
			if (force > 1.0f)
				force = 1.0f;
			if (!(Model.Type->LockPitch & mcBangerType::LOCK_IMPACT_PITCH))
				Model.Type->ImpactSound->SetFrequency(1.5f - force * 0.5f);
			if (Model.Type->NumParts)
				Model.Type->ImpactSound->StartImpact(Parts[0].Matrix.d, AUDIOMGR->ImpactGroup, false);
			else
				Model.Type->ImpactSound->StartImpact(Matrix.d, AUDIOMGR->ImpactGroup, false);
		}
	}
}

// 0x00474770
void mcBanger::PlayBreakSound(float time)
{
	mcTimedSoundFx *sound = Model.Type->BreakSound;
	if (sound) {
		sound->StartImpact(Matrix.d, AUDIOMGR->ImpactGroup, false);
		sound->SetTimeLeft(time);
	}
}

// 0x004747B0
void mcBangerFixed::PlayBumpSound(float force)
{
	mcImpactSoundFx *sound = Model.Type->BumpSound;
	if (sound && !sound->IsPlaying()) {
		force -= 3000.0f;
		if (force > 0.0f) {
			force *= 0.00025f;
			if (force > 1.0f)
				force = 1.0f;
			if (!(Model.Type->LockPitch & mcBangerType::LOCK_BUMP_PITCH))
				sound->SetFrequency(1.5f - force * 0.5f);
			sound->PlayAt(Matrix.d, AUDIOMGR->ImpactGroup);
		}
	}
}

// 0x00474850
const Matrix34 &mcBanger::GetMatrix() const
{
	static Matrix34 matrix;
	if (Model.Type->Animated) {
		matrix.Set(Matrix);
		return matrix;
	}
	return Matrix;
}

bool Unknown00696858;

// 0x004748E0
bool mcBanger::Virtual14(phImpact *impact, phInst *other)
{
	if (Unknown00696858 && other && other->GetType() != BANGER) {
		if (impact->GetInstA(-1) == other)
			impact->ColliderA = 0;
		else if (impact->InstB == other)
			impact->ColliderB = 0;
	}
	return false;
}

// 0x00475260
float mcBanger::Virtual20() const
{
	if (!Model.Type->Constrained) {
		if (Model.Type->FixedObject)
			return FLT_MAX;
		int type = Archetype->GetType();
		phArchetype *archetype = Archetype;
		if (type == mcArchetypeBreak::ARCHETYPE_BREAK) {
			float speed = ((mcArchetypeBreak *)archetype)->ImpactThreshold;
			return archetype->GetMass() * speed * speed;
		}
		float speed = mcArchetypeBreak::DefaultImpactThreshold;
		return archetype->GetMass() * speed * speed;
	}
	return 0.0f;
}

// 0x004752F0
bool FUN_004752f0(const phBound *bound)
{
	Vector3 size;
	bound->GetSize(size);
	if (size.x > 0.8f && size.y > 0.8f && size.z > 0.8f)
		return true;
	return false;
}

// 0x00475D30
void mcRaceBanger::LoadAnimation(int index, const char *name)
{
	Animations[index] = crAnimation::Create(name, false);
}

// 0x00475D60
mcBangerAnimation::mcBangerAnimation()
{
	Matrices = 0;
	Skeleton = 0;
	Blender = 0;
	Index = 0;
}

// 0x00475D80
void mcBangerAnimation::Init(mcBanger *banger, int index)
{
	Skeleton = NEW crSkeleton(100, false);
	Skeleton->Init(*banger->Model.Type->Skeleton, 0);
	Matrices = NEW Matrix34[banger->Model.Type->Skeleton->BoneCount];
	Blender = NEW crBlender(Skeleton, 1, 0, true);
	Root.Set(banger->Matrix);
	Skeleton->Root = &Root;
	Skeleton->Update();
	Blender->Update();
	Skeleton->Attach(Matrices);
	Index = index;
}

// 0x00475E90
void mcBangerAnimation::Update(mcBanger *banger)
{
	Blender->Update();
	Skeleton->Update();
	Skeleton->Attach(Matrices);
}

// 0x00475EC0
void mcBangerAnimation::Play(crAnimation *animation)
{
	if (animation) {
		if (!Blender->Slots->IsActive()) {
			Blender->Slots->Play(animation);
			Blender->Slots->Loop = false;
		}
	} else {
		Blender->Slots->Stop();
		Blender->Slots->Loop = false;
	}
}

// 0x00475F00
mcBangerPartType::mcBangerPartType()
{
	Name = 0;
	Offset.Zero();
}

// 0x00475F10
void mcBangerPartType::SetName(const char *name)
{
	Name = StringDuplicate(name, __FILE__, __LINE__);
}

// 0x00475F30
mcBangerPart::mcBangerPart()
{
	Offset.Zero();
	Parent = 0;
}

// 0x00475F60
mcBangerPart::~mcBangerPart()
{
}

// 0x00475F80
void mcBangerPart::Activated(phLevel *level)
{
	phCollider *collider = level->GetCollider(LevelIndex);
	phSleep *sleep = collider->Sleep;
	if (sleep && FUN_004752f0(collider->Bound))
		sleep->SetUnknown10(true);
}

// 0x00475FB0
bool mcBangerBirthRule::Release()
{
	if (--RefCount <= 0) {
		Table.Delete(Name);
		delete this;
		return true;
	}
	return false;
}

// 0x00475FF0
mcBangerBirthRule::mcBangerBirthRule()
{
	RefCount = 0;
	SprayAfterBroken = false;
	InheritCollisionVelocity = false;
	ImpactStrengthAffectsSpawnRate = false;
	MinForceToSpawn = 0.0f;
	AlwaysOn = false;
	Emissive = 0.0f;
	InheritMatrix = true;
	RecieveAmbientLighting = true;
	Position.Set(0.0f, 0.0f, 0.0f);
	SpewTimeLimit = 0.0f;
	EmitRate = 1.0f;
}

// 0x00476060
const char *mcBangerBirthRule::GetClassName()
{
	return "ptx";
}

// 0x00476070
mcBangerBirthRule::~mcBangerBirthRule()
{
}

// 0x00476080
mcBangerBirthRule *mcBangerBirthRule::Get(const char *name)
{
	mcBangerBirthRule *rule = (mcBangerBirthRule *)Table.Access(name);
	if (rule == (mcBangerBirthRule *)-1)
		return 0;
	if (rule) {
		rule->RefCount++;
		return rule;
	}
	rule = NEW mcBangerBirthRule;
	rule->SetName(name);
	rule->parFileIO::Load();
	Table.Insert(name, rule);
	rule->RefCount = 1;
	return rule;
}

// 0x00476100
void mcBangerBirthRule::FileIO(datParser &parser)
{
	swPtxBirthRule::FileIO(parser);
	parser.AddValue("m_inheritMatrix", &InheritMatrix);
	parser.AddValue("m_sprayAfterBroken", &SprayAfterBroken);
	parser.AddValue("m_inheritCollisionVelocity", &InheritCollisionVelocity);
	parser.AddValue("m_bRecieveAmbientLighting", &RecieveAmbientLighting);
	parser.AddValue("m_bImpactStrengthAffectsSpawnRate", &ImpactStrengthAffectsSpawnRate);
	parser.AddValue("m_minForceToSpawn", &MinForceToSpawn);
	parser.AddValue("m_alwaysOn", &AlwaysOn);
	parser.AddValue("m_emissive", &Emissive);
	parser.AddValue("m_position", &Position);
	parser.AddValue("m_spewTimeLimit", &SpewTimeLimit);
	parser.AddValue("m_emitRate", &EmitRate);
}

// 0x00476270
mcBanger::mcBanger()
{
	Parts = 0;
	Unknown0E = 0;
	Unknown0F = 0;
	Unknown0C = 0;
	Unknown44 = 0.0f;
	Unknown48 = 0.0f;
	Unknown4C = 0;
	Animation = 0;
	Unknown42 = 20000;
}

// 0x004762B0
void mcBanger::Init(const char *name, mcBangerType *type)
{
	Model.Init(LEVEL->PropFolder, type, name);
	if (!Model.Type->Animated) {
		Unknown0E = type->NumParts;
		if (Unknown0E) {
			Parts = NEW mcBangerPart[Unknown0E];
			for (int i = 0; i < Unknown0E; i++) {
				Parts[i].Prop.InitPart(LEVEL->PropFolder, type->Parts[i]->GetName());
				Parts[i].Offset = type->Parts[i]->GetOffset();
				Parts[i].Matrix.Set(Matrix);
				Vector3 position;
				TransformInOrder<231, 123, 123>(position, Parts[i].Offset, Parts[i].Matrix);
				Parts[i].Matrix.d.Set(position);
				Parts[i].Prop.SetMatrix(&Parts[i].Matrix, false);
				phArchetype *archetype = mcArchetypeBreak::Get(type->Parts[i]->GetName());
				if (!archetype) {
					archetype = NEW phArchetypePhys;
					archetype->SetBound(NEW phBoundSphere(1.0f));
					archetype->SetMass(10.0f);
					archetype->SetAngInertia(Vector3(10.0f, 10.0f, 10.0f));
					Errorf("Can't find bound file: %s", type->Parts[i]->GetName());
				}
				archetype->SetTypeFlags(0x200, true);
				archetype->SetTypeFlags(0x8000, true);
				archetype->SetIncludeFlags(4, false);
				archetype->SetIncludeFlags(0x4000, true);
				Parts[i].SetArchetype(archetype);
			}
		}
	} else {
		Animation = NEW mcBangerAnimation;
		Animation->Init(this, Model.Type->RefCount);
		Matrix.Set(*Animation->Matrices);
	}

	if (Model.GetType()->HasEffect(mcBangerType::GLASS))
		GLASSMGR->Add(this);

	Matrix34 matrix;
	matrix.Set(Matrix);
	Unknown44 = matrix.d.x;
	Unknown42 = (unsigned short)((matrix.d.y + 200.0f) * 100.0f);
	Unknown48 = matrix.d.z;
	Vector3 angles;
	angles = matrix.GetEulers("zxy");
	Unknown4C = FUN_0060d500(angles);

	SetArchetype(mcArchetypeBreak::Get(Model.GetName()));
	if (!Archetype) {
		Errorf("mcBanger::Init(): Archetype %s not found", Model.GetName());
		return;
	}
	if (!Archetype->Bound) {
		Errorf("mcBanger::Init(): Archetype %s bound is null", Model.GetName());
		return;
	}
	Archetype->SetTypeFlags(0x200, true);
	if (!Model.GetType()->HasEffect(mcBangerType::EXPLOSION))
		Archetype->SetTypeFlags(0x8000, true);
	Archetype->SetIncludeFlags(4, false);
	Archetype->SetIncludeFlags(0x4000, true);
	PHLEVEL->AddStaticObject(this, false);

	char trafficLight[] = "_prop_trafficlight";
	char stopSign[] = "_prop_sign_stop";
	if (!strncmp(Model.GetName() + 1, trafficLight, strlen(trafficLight))
		|| !strncmp(Model.GetName() + 1, stopSign, strlen(stopSign)))
	{
		aiTrafficLight *light = aiTrafficLightMgr::GetInstance()->FindNearest(Matrix.d);
		light->SetAssociatedBanger(this);
	}
}


// 0x004768F0
void mcBanger::Update(bool addParticles)
{
	if (addParticles) {
		for (int i = 0; i < Model.Type->NumParticles; i++) {
			mcBangerBirthRule *rule = Model.Type->BirthRules[i];
			if (rule->AlwaysOn) {
				AddParticles(i, 1.0f);
			} else if (rule->SprayAfterBroken && Unknown0F) {
				if (rule->SpewTimeLimit == 0.0f || GetTimeSinceBreak() < rule->SpewTimeLimit)
					AddParticles(i, 1.0f);
			}
		}
		if (Model.Type->HasEffect(mcBangerType::SPARK)) {
			const mcBangerBirthRule *rule = Model.Type->Spark;
			if (rule->AlwaysOn)
				AddSparks(1.0f);
			else if (rule->SprayAfterBroken && Unknown0F && (rule->SpewTimeLimit == 0.0f || !(GetTimeSinceBreak() > rule->SpewTimeLimit)))
				AddSparks(0.5f);
		}
	}

	if (Unknown0F & FLAG_BROKEN) {
		Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
		if (Unknown0F & FLAG_BROKEN && Archetype->GetType() == mcArchetypeBreak::ARCHETYPE_BREAK) {
			int seconds = ((mcArchetypeBreak *)Archetype)->DisappearsAfterBreak;
			if (seconds > 0) {
				float time = seconds;
				if ((time > 1.0f || !Unknown0E) && GetTimeSinceBreak() >= time)
					Remove(false);
			}
		}
	}

	if (Animation) {
		Animation->Update(this);
		Matrix.Set(*Animation->Matrices);
		PHLEVEL->UpdateObject(LevelIndex);
	}

	if (Model.Type->Constrained) {
		mcHingeCollider *collider = (mcHingeCollider *)PHLEVEL->GetCollider(LevelIndex);
		if (collider) {
			Vector3 axis;
			{
				axis.x = (Model.Type->UnknownAxis114.y * collider->Matrix->b.x + Model.Type->UnknownAxis114.z * collider->Matrix->c.x) + Model.Type->UnknownAxis114.x * collider->Matrix->a.x;
				axis.y = (Model.Type->UnknownAxis114.x * collider->Matrix->a.y + Model.Type->UnknownAxis114.y * collider->Matrix->b.y) + Model.Type->UnknownAxis114.z * collider->Matrix->c.y;
				axis.z = (Model.Type->UnknownAxis114.x * collider->Matrix->a.z + Model.Type->UnknownAxis114.y * collider->Matrix->b.z) + Model.Type->UnknownAxis114.z * collider->Matrix->c.z;
			}
			float angle = collider->RestoreAxis.Dot(axis);
			if (collider->Sleep->IsAsleep() && fabsf(angle) > 0.02f)
				collider->Sleep->Reset();
			if (collider->Sleep->IsAwake()) {
				phInertialCS *inertialCS = collider->InertialCS;
				float force = Model.Type->RotationDir.Dot(inertialCS->AngInertia) * Model.Type->RotationRestore * angle;
				Vector3 torque;
				torque.Set(Model.Type->RotationDir);
				torque.Scale(force);
				if (inertialCS)
					inertialCS->AddTorque(torque);
			}
		}
	}
}


static int ScaleParticleCount(int count);

int Unknown00696854;									// how many bangers were too far away to break, only counted

extern phInst *BreakInsts[];							// 0x006C9038, what an instance breaks into, for the level

extern phCollider *BreakColliders[];					// 0x006C9060

// 0x00476C30
bool mcBanger::Break(phImpact *impact, phLevel *level, phBreakResult &result)
{
	if (!Model.Type->HasEffect(mcBangerType::GLASS) && !Model.Type->Constrained) {
		float distance2 = mcBangerManager::Get()->BreakDistance2;
		if (!IsPlayerNear(distance2)) {
			result.Type = phBreakResult::GONE;
			Model.Prop.SetVisible(false);
			Unknown00696854++;
			Unknown0F = FLAG_GONE;
			return true;
		}
	}

	Unknown0F = FLAG_BROKEN;
	Unknown0C = (unsigned short)(datTimeManager::GetElapsedTime() * 30.0f);
	if (Model.Type->HasEffect(mcBangerType::EXPLOSION))
		FUN_00508dd0(Matrix, 0.2f, 4.0f, 24000.0f, 7);

	if (Model.Type->HasEffect(mcBangerType::SPARK)) {
		Vector3 position;
		position = Model.Type->Spark->GetPosition();
		TransformInOrder<231, 123, 123>(position, position, Matrix);
		float life = Model.Type->Spark->Life;
		Vector4 colorDeath;
		colorDeath.Set(1.0f, 1.0f, 1.0f, 0.0f);
		Vector4 colorBirth;
		colorBirth.Set(1.0f, 1.0f, 1.0f, 1.0f);
		FUN_005052b0((int)Model.Type->Spark->EmitRate, position, Model.Type->Spark->Velocity, Model.Type->Spark->VelocityVar,
			colorBirth, colorDeath, life, Matrix.d.y, Model.Type->Spark->Keys[0].Radius.x);
		if (Model.Type->ParticleSound && !Model.Type->ParticleSound->IsPlaying())
			Model.Type->ParticleSound->StartImpact(position, AUDIOMGR->ImpactGroup, false);
		if (Model.Type->Spark->Life > 3.0f)
			PlayBreakSound(Model.Type->Spark->Life);
		else
			PlayBreakSound(20.0f);
	} else {
		PlayBreakSound(20.0f);
	}

	// the thing that hit it
	Vector3 velocity(ORIGIN);
	phInst *other = 0;
	phCollider *collider;
	if (impact) {
		if (impact->GetCollider(this)) {
			if (impact->GetCollider(this) == impact->ColliderA) {
				collider = impact->ColliderB;
				other = impact->InstB;
			} else {
				collider = impact->ColliderA;
				other = impact->GetInstA(-1);
			}
		} else {
			if (this == impact->GetInstA(-1)) {
				collider = impact->ColliderB;
				other = impact->InstB;
			} else {
				collider = impact->ColliderA;
				other = impact->GetInstA(-1);
			}
		}
		if (collider)
			velocity.Set(collider->InertialCS->Velocity);
	}

	if (Model.Type->HasEffect(mcBangerType::GLASS)) {
		Vector3 glassVelocity(0.0f, 0.0f, 0.0f);
		if (impact && impact->ColliderA)
			glassVelocity = impact->ColliderA->InertialCS->Velocity * 0.6f;
		mcGlass *glass = GLASSMGR->Find(this);
		Vector3 position(0.0f, 0.0f, 0.0f);
		Matrix34 matrix, inverse;
		matrix.Dot(Matrix, Model.Type->Glass->Matrix);
		inverse.Inverse(matrix);
		if (impact)
			position = impact->Contacts[0].PositionB;
		{
			Vector3 before(position);
			position.x = ((before.x * inverse.a.x + before.y * inverse.b.x) + before.z * inverse.c.x) + inverse.d.x;
			position.y = ((before.x * inverse.a.y + before.y * inverse.b.y) + before.z * inverse.c.y) + inverse.d.y;
			position.z = ((before.x * inverse.a.z + before.y * inverse.b.z) + before.z * inverse.c.z) + inverse.d.z;
		}
		glassVelocity.Dot3x3(inverse);
		if (!impact) {
			glass->ImpactVelocity = Vector3(0.0f, 0.0f, 0.0f);
			glass->Impact = Vector3(0.0f, 0.0f, 0.0f);
			glass->ImpactRadius = 0.5f;
		} else if (other && other->Archetype->Bound->Type == phBound::FORCESPHERE) {
			glassVelocity.Set(0.0f, 0.0f, 0.0f);
			if (other->GetType() == mcForceField::FORCE_FIELD) {
				glassVelocity = Matrix.d - other->Matrix.d;
				float distance = glassVelocity.Length();
				glassVelocity.Scale(1.0f / distance);
				glassVelocity.Scale(Clamp(1.0f - distance * 0.05f, 0.0f, 1.0f) * 17.0f);
				Transform3x3InOrder<231, 123, 123>(glassVelocity, glassVelocity, inverse);
			}
			glass->ImpactVelocity = glassVelocity;
			glass->Impact = Vector3(0.0f, 0.0f, 0.0f);
			glass->ImpactRadius = 5.0f;
		} else {
			glass->ImpactVelocity = glassVelocity;
			glass->Impact = position;
			glass->ImpactRadius = 1.5f;
		}
		glass->Shatter();
	}

	// The particles fly with that thing.
	Vector3 localVelocity;
	Matrix.UnTransform3x3(velocity, localVelocity);
	Vector3 ruleVelocity(ORIGIN);
	int i;
	for (i = 0; i < Model.Type->NumParticles; i++) {
		mcBangerBirthRule *rule = Model.Type->BirthRules[i];
		bool inherit = rule->InheritCollisionVelocity;
		if (inherit) {
			ruleVelocity.Set(rule->Velocity);
			rule->Velocity = ruleVelocity + localVelocity;
		}
		AddParticles(i, 1.0f);
		if (inherit)
			Model.Type->BirthRules[i]->Velocity = ruleVelocity;
	}

	if (Unknown0E) {
		result.Type = phBreakResult::PARTS;
		result.Count = Unknown0E;
		Model.Prop.SetVisible(false);
		for (i = 0; i < Unknown0E; i++) {
			mcBangerPart *part = &Parts[i];
			part->Matrix.Set(Matrix);
			Vector3 position;
			position.Dot(part->Offset, part->Matrix);
			part->Matrix.d.Set(position);
			part->Prop.SetMatrix(&part->Matrix, false);
			part->Prop.SetVisible(true);
			part->SetFlags(0x10, true);
			part->Parent = this;
			BreakInsts[i] = part;
		}
		return true;
	}

	if (Model.Type->Animated) {
		result.Type = phBreakResult::ANIMATED;
		return false;
	}

	if (Model.Type->Constrained) {
		mcHingeCollider *hinge = HINGECOLLIDERMGR.Get();
		if (!hinge)
			return false;
		hinge->SetInst(this);
		hinge->InitInertia();
		hinge->Sleep->Restart();
		phConstrainedICS *inertialCS = (phConstrainedICS *)hinge->InertialCS;
		inertialCS->SetRotationDOF(1, Model.Type->RotationDir);
		Matrix34 start;
		GetStartMatrix(start);
		inertialCS->SetRotationLimit(Model.Type->GetRotationLim(), &start);
		inertialCS->SetTranslationDOF(0, Vector3(0.0f, 1.0f, 0.0f));
		hinge->Reset();
		hinge->StartTime = datTimeManager::GetElapsedTime();
		Transform3x3InOrder<231, 123, 123>(hinge->RestoreAxis, Model.Type->UnknownAxis108, Matrix);
		level->AddActiveObject(hinge, false);
		result.Count = 1;
		BreakColliders[0] = hinge;
		result.Type = phBreakResult::COLLIDER;
		return true;
	}

	SetFlags(8, true);
	if (Archetype->GetType() == mcArchetypeBreak::ARCHETYPE_BREAK) {
		short seconds = ((mcArchetypeBreak *)Archetype)->DisappearsAfterBreak;
		if (seconds > 0 && seconds <= 1) {
			result.Type = phBreakResult::GONE;
			Model.Prop.SetVisible(false);
			return true;
		}
	}
	result.Type = phBreakResult::SELF;
	return true;
}

// 0x00477610
void mcRaceBanger::PlayAnimation(int index)
{
	if (Animation) {
		if (index < 0)
			Animation->Play(0);
		else if (index == 0)
			Animation->Play(Model.Type->Animation);
		else if (Animations[index - 1])
			Animation->Play(Animations[index]);
		else
			Animation->Play(0);
	}
}

// 0x00477660
mcBangerAnimation::~mcBangerAnimation()
{
	delete[] Matrices;
	delete Skeleton;
	delete Blender;
}

// 0x004776A0
void mcBangerAnimation::Reset(mcBanger *banger)
{
	Blender->Reset();
	if (banger->Model.Type->Animation) {
		Blender->Slots->Play(banger->Model.Type->Animation);
		Blender->Slots->Loop = true;
		Blender->Slots->SetSpeed(banger->Model.Type->AnimSpeed);
		int count = banger->Model.Type->RefCount;
		Blender->Slots->SetPhase((float)(Index % count) / count);
		Update(banger);
	}
}

// 0x00477740
bool mcBanger::UpdatePart(const mcBangerPart *part)
{
	if (Parts == part) {
		Update(true);
		return true;
	}
	return false;
}


// 0x00477760
void mcBanger::Reset()
{
	Matrix34 matrix;
	GetStartMatrix(matrix);
	Matrix.Set(matrix);
	if (Animation) {
		Animation->Reset(this);
		Model.Prop.SetMatrix(Animation->Matrices, Model.Type->Far);
	} else {
		Model.Prop.SetMatrix(&Matrix, Model.Type->Far);
	}
	Model.Prop.SetVisible(true);

	if (LevelIndex != NoLevelIndex) {
		if (LevelIndex != StartLevelIndex)
			PHLEVEL->DeleteObject(LevelIndex);
		PHLEVEL->EnableObject(StartLevelIndex, 0);
	}
	for (int i = 0; i < Unknown0E; i++) {
		Parts[i].Prop.SetVisible(false);
		if (Parts[i].LevelIndex != NoLevelIndex)
			PHLEVEL->DeleteObject(Parts[i].LevelIndex);
	}
	for (int i = 0; i < Model.Type->NumParticles; i++)
		BANGERPTX->Reset();
	Unknown0F = 0;
}

// 0x004778D0
mcBanger::~mcBanger()
{
	Remove(true);
	delete[] Parts;
	delete Animation;
}

// 0x00477930
mcRaceBanger::mcRaceBanger()
{
	memset(Animations, 0, sizeof(Animations));
}

// 0x00477960
mcRaceBanger::~mcRaceBanger()
{
}

// LINK merged what follows with functions of other files.
// 0x0055B790
mcBangerPartType::~mcBangerPartType()
{
	delete[] Name;
}

// 0x00475F80
void mcBanger::Activated(phLevel *level)
{
	phCollider *collider = level->GetCollider(LevelIndex);
	phSleep *sleep = collider->Sleep;
	if (sleep && FUN_004752f0(collider->Bound))
		sleep->SetUnknown10(true);
}
