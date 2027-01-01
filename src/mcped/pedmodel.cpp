#include "mcped/pedmodel.h"

#include <string.h>
#include "core/new.h"
#include "cranimation/animation.h"
#include "cranimation/frame.h"
#include "cranimation/ragdollmgr.h"
#include "cranimation/ragdolltype.h"
#include "cranimation/skeldata.h"
#include "data/random.h"
#include "gfx/light.h"
#include "gfx/model.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mcgame/mcdata.h"
#include "mcgame/racestate.h"
#include "mclevel/level.h"
#include "mcped/ped.h"
#include "snd_control/control3d.h"
#include <math.h>
#include "core/output.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcbanger/archetype.h"
#include "ph/bound.h"


// #line gives an allocation its original line number, which the exe holds.

// From here on a person has the second and the third model.
extern const float Unknown0064E948 = 50.0f;
extern const float Unknown0064E94C = 90.0f;
float Unknown006C39A4 = Unknown0064E948;
float Unknown006C39A0 = Unknown0064E94C;

// 0x00541A70
mcPedModelManager::~mcPedModelManager()
{
	delete Unknown24;
}

// 0x00541A90
void mcPedModelManager::Begin(int pass)
{
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetLighting(true);
}

// 0x00541AB0
void mcPedModelManager::End(int pass)
{
	gfxRenderState::SetLighting(false);
}

// 0x00541AD0
void mcPedModel::Reset()
{
	Skeleton.Reset();
	Matrix.Identity();
	Changed = false;
	Unknown18 = -1;
}

// 0x00541B20
void mcPedModel::SetType(mcPedModelType *type)
{
	if (type == Type)
		return;
	if (Type)
		Type->Release();
	if (type)
		type->AddRef();
	Type = type;
	if (type) {
		Skeleton.Init(*type->Data->Skeleton, &Matrix);
		int count = GetType()->NumVariants;
		if (count)
			Variant = Random.irand() % count;
	}
}

// 0x00541B90
void mcPedModel::SetVariant(int variant)
{
	int last = GetType()->NumVariants - 1;
	Variant = variant < 0 ? 0 : variant > last ? last : variant;
}

// 0x00541BC0
const Vector3 &mcPedModel::GetCenter()
{
	static Vector3 center;
	center.Set(Matrix.d);
	center.y += GetRadius();
	return center;
}

// 0x00541C10
void mcPedModel::SwapBuffers()
{
	if (Changed) {
		Changed = false;
		crSkeleton &skeleton = Skeleton;
		if (skeleton.PreviousGlobals) {
			Matrix34 *previous = skeleton.PreviousGlobals;
			skeleton.PreviousGlobals = skeleton.Globals;
			skeleton.Globals = previous;
		}
	}
}

// 0x00541C30
bool mcPedModel::HasOwnMovement() const
{
	return Ped->Animator.OwnMovement != 0;
}

// 0x00541C40
int mcPedModel::GetAnimation() const
{
	return Ped->Animator.Animation;
}


// 0x00541C50
int mcPedModel::GetFrame() const
{
	return Ped->Animator.GetFrame();
}

// 0x00541C70
bool mcPedModel::IsRagdollActive() const
{
	return Ped->Inst.RagdollActive;
}


int FindPedAnimation(const char *name);                  // 0x00542920

// 0x00541C80
void mcPedModelType::Load(const char *folder, const char *name, const char *extension)
{
	if (CurrentRace.UseResources)
		Data = (mcPedModelData *)FUN_00614ef0(name, MAKE_MAGIC('P', 'E', 'D', '0'));
	else
		Data = 0;
	if (!Data) {
#line 500 "pedmodel.cpp"
		Data = NEW mcPedModelData;
		Stream *stream = ASSETP->Open(folder, name, extension, false, true);
		if (!stream) {
			Errorf("could not load ped: %s/%s.%s", folder, name, extension);
			return;
		}
		datTokenizer tokenizer(name, stream);
		char token[256];
		tokenizer.GetToken(token, sizeof(token));
		while (token[0]) {
			if (strcmp(token, "skel:") == 0) {
				tokenizer.GetToken(token, sizeof(token));
				Data->Skeleton = crSkeletonData::Create(token);
			} else if (strcmp(token, "lod") == 0) {
				int lod = tokenizer.GetInt();
				tokenizer.MatchToken("{");
				tokenizer.GetToken(token, sizeof(token));
				Data->Lods[lod] = gfxGetModel(token, 0, 0);
				tokenizer.MatchToken("}");
			} else if (strcmp(token, "anim") == 0) {
				tokenizer.MatchToken("{");
				tokenizer.GetToken(token, sizeof(token));
				while (strcmp(token, "}") != 0) {
					int animation = FindPedAnimation(token);
					tokenizer.GetToken(token, sizeof(token));
					if (animation != -1)
						Data->Animations[animation] = crAnimation::Create(token, false);
					tokenizer.GetToken(token, sizeof(token));
				}
			} else if (strcmp(token, "phys:") == 0) {
				tokenizer.GetToken(token, sizeof(token));
				Data->SetArchetype(mcArchetypeBreak::Get(token));
			}
			tokenizer.GetToken(token, sizeof(token));
		}
		stream->Close();
	}

	phArchetype *archetype = Data->Archetype;
	if (archetype) {
		archetype->SetTypeFlags(0x2000, true);
		archetype->SetTypeFlags(0x8000, true);
		archetype->IncludeFlags = 0x12;
		archetype->SetIncludeFlags(0x4000, true);
	}

	crRagdollMgr *manager = RAGDOLLMGR;
	crRagdollType *ragdoll = manager->GetType("ped", Data->Skeleton);
	if (ragdoll) {
		crAnimation *stand = Data->Animations[0];
		if (stand) {
			crSkeleton skeleton(100, false);
			skeleton.Init(*Data->Skeleton, 0);
			stand->Frames[0].Pose(skeleton, false);
			skeleton.Update();
			ragdoll->FUN_0057ee00(skeleton);
			if (ragdoll->Archetype->GetAngInertia().IsZero())
				((phArchetypePhys *)ragdoll->Archetype)->CalcAngInertia();
			ragdoll->Archetype->SetTypeFlags(0x2000, true);
			ragdoll->Archetype->SetTypeFlags(0x8000, true);
			ragdoll->Archetype->IncludeFlags = 0x1B;
			ragdoll->Archetype->SetIncludeFlags(0x4000, true);
			Data->Ragdoll = ragdoll;
		} else {
			Warningf("Couldn't find the stand animation file %s.ped", name);
		}
	}

#line 629 "pedmodel.cpp"
	ImpactSound = NEW snd3DControl("impacts:ped");
	ImpactSound->SetGroup(AUDIOMGR->ImpactGroup);
	Texture = Data->Lods[0]->Shaders[0]->Texture0;
}

// 0x005420E0
void mcPedModelType::AddVariant(const char *name)
{
	Variants[NumVariants] = gfxGetTexture(name, true, false);
	NumVariants++;
}

// 0x00542110
void mcPedModelType::ApplyVariant(int variant, gfxModel *model)
{
	if (NumVariants)
		model->Shaders[0]->Texture0 = Variants[variant];
}

// 0x00542130
mcPedModelManager::mcPedModelManager() : mcCullableManagerOf<mcPedModelManager>(8, 5, 100.0f)
{
	int count = LEVEL->NumCells;
#line 77 "pedmodel.cpp"
	Unknown24 = NEW mcCullable *[count];
	memset(Unknown24, 0, LEVEL->NumCells * sizeof(mcCullable *));
}

// 0x005421D0
mcPedModel::~mcPedModel()
{
	SetType(0);
	mcPedModelManager::Free();
}

// 0x00542230
void mcPedModel::Update()
{
	if (IsRagdollActive() || !Type)
		return;
	const crAnimation *animation = GetType()->Data->GetAnimation(GetAnimation());
	int number = GetFrame();
	const crAnimFrame &frame = animation->Frames[number];
	const crAnimFrame &last = animation->Frames[animation->FrameCount - 1];
	float part = (float)number / animation->FrameCount;
	Vector3 movement;
	movement.Subtract(last.GetVector(0), animation->Frames[0].GetVector(0));
	crSkeleton &skeleton = Skeleton;
	frame.Pose(skeleton, true);
	if (HasOwnMovement())
		skeleton.Bones[0].Local.d.SubtractScaled(movement, part);
	skeleton.Update();
	if (!GAMESTATE->SimulationPaused && RACESTATE->State != mcRaceState::STATE_BEFORE_COUNTDOWN)
		Changed = true;
}

// 0x00542340
mcPedModelType::mcPedModelType()
{
	Data = 0;
	Texture = 0;
	NumVariants = 0;
	Female = 0;
	ImpactSound = 0;
	for (int i = 0; i < MAX_VARIANTS; i++)
		Variants[i] = 0;
	Manager = mcPedModelManager::GetInstance();
}

// 0x00542380
mcPedModelType::~mcPedModelType()
{
	for (int i = 0; i < mcPedModelData::NUM_LODS; i++) {
		if (Data->Lods[i])
			Data->Lods[i]->Shaders[0]->Texture0 = Texture;
	}
	for (int j = 0; j < MAX_VARIANTS; j++)
		gfxReleaseTexture(Variants[j]);
	delete ImpactSound;
	if (!CurrentRace.UseResources) {
		delete Data;
		Data = 0;
	} else if (Data->Ragdoll) {
		RAGDOLLMGR->ReleaseType(Data->Ragdoll);
	}
}

// 0x00542430
void mcPedModelType::Draw(mcPedModel *model, int pass)
{
	if (pass != 8)
		return;
	int lod = model->Lod;
	for (int i = lod; i >= 0; i--) {
		if (Data->Lods[lod])
			break;
		lod--;
	}
	if (lod == -1 || !Data->Lods[lod])
		return;
	ApplyVariant((unsigned char)model->Variant, Data->Lods[lod]);
	if (lod != 2) {
		gfxRenderState::SetWorld(M44_IDENTITY);
		Data->Lods[lod]->Draw(model->Skeleton.Globals, Data->Lods[lod]->Shaders, 0);
	} else if (model->GetAnimation() == mcPedModelData::ANIM_HIT_GROUND) {
		gfxRenderState::SetWorld(model->Matrix);
		Data->Lods[2]->Draw(Data->Lods[2]->Shaders, 0);
	}
}

// 0x005424E0
mcPedModelType *mcPedModelManager::Get(const char *folder, const char *name, const char *extension)
{
	mcPedModelType *type = (mcPedModelType *)Find(name);
	if (!type) {
#line 104 "pedmodel.cpp"
		type = NEW mcPedModelType;
		Load(type, folder, name, extension);
	}
	return type;
}

// 0x00542530
mcPedModel::mcPedModel() : Skeleton(22, true)
{
	mcPedModelManager::Acquire();
	Ped = 0;
	Unknown1C = 0;
	Unknown18 = -1;
	Matrix.Identity();
	Variant = 0;
	Changed = false;
}

// 0x00542600
void mcPedModel::Draw(int pass)
{
	if (IsInView()) {
		float distance = Matrix.d.Dist((const Vector3 &)gfxRenderState::GetCamera().d);
		if (distance < Unknown006C39A4)
			Lod = 0;
		else if (distance < Unknown006C39A0)
			Lod = 1;
		else
			Lod = 2;
		Vector4 color;
		color = LEVEL->GetLight(Matrix.d, 1.4f, 3 - Lod);
		color.Scale(1.3f);
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;
		if (color.w > 1.0f)
			color.w = 1.0f;
		gfxLight light;
		light.Diffuse.Set(color);
		light.Direction.Set(0.0f, -0.99f, 0.0f);
		gfxRenderState::SetLight(0, &light);
		GetType()->Draw(this, pass);
	}
	SwapBuffers();
}
