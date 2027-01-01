// Things that are drawn only where they can be seen, sorted by their models. The names are ours, except those of the glow.
#include "mclevel/cullable.h"

#include <string.h>
#include "core/output.h"
#include "data/parser.h"
#include "data/string.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "gfx/wiresphere.h"
#include "mcgame/mcdata.h"
#include "mcgame/pcoptions.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "mclevel/glows.h"
#include "mclevel/neonglow.h"
#include "mclevel/occluder.h"
#include "vector/matrix34.h"


mcNeonGlow *NEONGLOW;                                    // 0x006C261C
bool Unknown006C2618;                                    // the best model for everything

mcCullableManager *mcCullableManager::Managers;
int mcCullableManager::NumManagers;
gfxTexture *mcCullableManager::GlowTarget;
gfxTexture *mcCullableManager::BlurTarget;

// 0x00516D70
mcNeonGlow::mcNeonGlow()
{
	BlurAmount = 0.17f;
	MinBlurColor.Set(0.64f, 0.64f, 0.64f, 0.25f);
	JitterAmt = 3;
	BlurOn = true;
	BlurOutputLevels.Set(1.0f, 1.0f, 1.0f, 1.0f);
	Enabled = true;
}

// 0x00516DE0
mcNeonGlow::~mcNeonGlow()
{
}

// 0x00516DF0
void mcNeonGlow::FileIO(datParser &parser)
{
	parser.AddValue("m_blurAmount", &BlurAmount);
	parser.AddValue("m_minBlurColor", &MinBlurColor);
	parser.AddValue("m_blurOutputLevels", &BlurOutputLevels);
	parser.AddValue("m_jitterAmt", &JitterAmt);
	parser.AddValue("m_blurOn", &BlurOn);
}

// 0x00516E70
void CreateNeonGlow()
{
#line 115 "cullable.cpp"
	NEONGLOW = NEW mcNeonGlow;
}

// 0x00516EA0
void DestroyNeonGlow()
{
	delete NEONGLOW;
	NEONGLOW = 0;
}

// 0x00516EC0
void LoadNeonGlow()
{
	char name[64];
	formatf(name, sizeof(name), "%s_%s_%s", CurrentRace.GetCityName(), CurrentRace.GetTimeOfDayName(), CurrentRace.GetWeatherName());
	NEONGLOW->SetName(name);
	NEONGLOW->Load();
}

// 0x00516F20
void FreeNeonGlow()
{
	NEONGLOW->SetName(0);
}

// 0x00516F30
mcCullableManager::mcCullableManager()
{
	Types = 0;
	Enabled = true;
	FirstActive = 0;
	Unknown14 = false;
	Unknown15 = false;
	// The PC version turns the glow off again.
	NEONGLOW->Enabled = true;
	NEONGLOW->Enabled = false;
	if (NEONGLOW->Enabled) {
		if (!GlowTarget)
			GlowTarget = gfxCreateRenderTarget(gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0x84000000 | gfxTarget32, 0);
		if (!BlurTarget)
			BlurTarget = gfxCreateRenderTarget(gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0xc000000 | gfxTarget32, 0);
	}
	NumManagers++;
}

// 0x00516FD0
mcCullableType *mcCullableManager::Find(const char *name)
{
	mcCullableType *type = Types;
	while (type) {
		if (strcmp(type->Name, name) == 0) {
			type->AddRef();
			return type;
		}
		type = type->Next;
	}
	return type;
}

// 0x00517040
void mcCullableManager::AddType(mcCullableType *type)
{
	type->Next = Types;
	Types = type;
}

// 0x00517050
void mcCullableManager::RemoveType(mcCullableType *type)
{
	if (Types == type) {
		Types = type->Next;
		type->Next = 0;
		return;
	}
	mcCullableType *previous = Types;
	while (previous && previous->Next) {
		if (previous->Next == type) {
			previous->Next = type->Next;
			type->Next = 0;
			return;
		}
		previous = previous->Next;
	}
	Warningf("Failed to Remove Type %s @ %p", type->Name, type);
}

// 0x005170B0
void mcCullableManager::Draw(int pass)
{
	for (mcCullableType *type = FirstActive; type; type = type->NextActive)
		type->Draw(pass);
}

// 0x005170E0
void mcCullableManager::Add(mcCullableManager *manager)
{
	if (!Managers) {
		Managers = manager;
		manager->Next = 0;
		return;
	}
	mcCullableManager *previous = 0;
	mcCullableManager *next = Managers;
	while (next && manager->Priority >= next->Priority) {
		previous = next;
		next = next->Next;
	}
	if (!next) {
		previous->Next = manager;
		manager->Next = 0;
	} else {
		manager->Next = next;
		if (previous)
			previous->Next = manager;
		else
			Managers = manager;
	}
}

// 0x00517140
void mcCullableManager::Remove(mcCullableManager *manager)
{
	if (Managers == manager) {
		Managers = manager->Next;
		return;
	}
	mcCullableManager *previous = Managers;
	while (previous) {
		if (previous->Next == manager) {
			previous->Next = manager->Next;
			return;
		}
		previous = previous->Next;
	}
}

// 0x00517180
void mcCullableManager::SetDefaultState()
{
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetAlphaRef(110);
	gfxRenderState::SetAlphaCompare(gfxCompareGreater);
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetColorWrite(true, false);
}

// 0x005171D0
mcCullable::mcCullable()
{
	InViews.Reset();
	Type = 0;
	Lod = 0;
	Previous = 0;
	Next = 0;
}

// 0x005171F0
mcCullable::~mcCullable()
{
}

// 0x004BA580, merged by LINK with aiScanner::Reset
void mcCullable::Unlink()
{
	Next = 0;
	Previous = 0;
}

// 0x00517200
const Vector3 &mcCullable::GetPosition()
{
	return Type->GetCenter();
}

// 0x00517200
const Vector3 &mcCullable::GetCenter()
{
	return Type->GetCenter();
}

// 0x00517210
float mcCullable::GetRadius()
{
	float radius = Type->GetRadius();
	return radius;
}


// 0x00517220
void mcCullable::UpdateLod()
{
	if (Unknown006C2618) {
		Lod = 0;
		return;
	}
	float distance = Type->Manager->LodDistance;
	const Vector3 &center = GetCenter();
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	float dx = center.x - camera.x;
	float dy = center.y - camera.y;
	float dz = center.z - camera.z;
	float range = GetRadius() + distance;
	Lod = dx * dx + dy * dy + dz * dz < range * range ? false : true;
}

// 0x005172C0
bool mcCullable::IsInView()
{
	Vector3 center = GetCenter();
	float radius = GetRadius();
	Vector4 sphere;
	sphere.Set(center, radius);
	if (gfxPipeline::m_Viewport->IsSphereVisible(sphere))
		return OCCLUDERS->IsHidden(center, radius) ? false : true;
	return false;
}

// 0x00517340
int mcCullable::GetVisibility(float distance)
{
	const Vector3 &center = GetCenter();
	float radius = GetRadius();
	float centerDistance;
	Vector4 sphere(center.x, center.y, center.z, radius);
	int visible = gfxPipeline::m_Viewport->IsSphereVisible(sphere, centerDistance) != gfxCulled;
	if (OCCLUDERS->IsHidden(center, radius))
		return 0;
	if (centerDistance - radius > distance)
		return visible;
	return visible | NEAR_CAMERA;
}

// 0x005173D0
mcCullableType::mcCullableType()
{
	RefCount = 1;
	PreviousActive = 0;
	NextActive = 0;
	First = 0;
	Name = 0;
	Next = 0;
	Manager = 0;
}

// 0x00517400
int mcCullableType::Release()
{
	if (--RefCount)
		return RefCount;
	delete this;
	return 0;
}

// 0x00517420
void mcCullableType::SetName(const char *name)
{
	Name = StringDuplicate(name, "cullable.cpp", 1196);
}

// 0x00517450
bool mcCullableType::IsShown(const mcCullable *cullable) const
{
	if (cullable->Previous || cullable->Next || First == cullable)
		return true;
	return false;
}

// 0x00517480
void mcCullableType::Load(const char *folder, const char *name, const char *extension)
{
	Quitf("If we get here then something needs fixing!!!!");
}

// 0x00517490
void mcCullableType::Draw(int pass)
{
	mcCullable *cullable = First;
	while (cullable) {
		if (!LEVEL->Pvs) {
			const Vector3 &center = cullable->GetCenter();
			const Vector4 &camera = gfxRenderState::GetCamera().d;
			float dx = center.x - camera.x;
			float dy = center.y - camera.y;
			float dz = center.z - camera.z;
			float distance = cullable->GetRadius() + LEVEL->DrawDistance;
			if (dx * dx + dy * dy + dz * dz > distance * distance) {
				cullable = cullable->Next;
				continue;
			}
		}
		cullable->Draw(pass);
		cullable = cullable->Next;
	}
}

// 0x00517550
void mcCullableType::Activate()
{
	if (!PreviousActive && !NextActive && Manager->FirstActive != this) {
		PreviousActive = 0;
		NextActive = Manager->FirstActive;
		if (Manager->FirstActive)
			Manager->FirstActive->PreviousActive = this;
		Manager->FirstActive = this;
	}
}

// 0x00517590
void mcCullableType::Deactivate()
{
	if (PreviousActive || NextActive || Manager->FirstActive == this) {
		if (PreviousActive)
			PreviousActive->NextActive = NextActive;
		else
			Manager->FirstActive = NextActive;
		if (NextActive)
			NextActive->PreviousActive = PreviousActive;
		NextActive = 0;
		PreviousActive = 0;
	}
}

// 0x00517600
mcCullableManager::~mcCullableManager()
{
	if (--NumManagers == 0) {
		if (BlurTarget) {
			gfxReleaseTexture(BlurTarget);
			BlurTarget = 0;
		}
		if (GlowTarget) {
			gfxReleaseTexture(GlowTarget);
			GlowTarget = 0;
		}
	}
	Remove(this);
}


// 0x00517660
void mcCullableManager::DrawAll()
{
	int pass = PASS_REFLECTION;
	if (LEVEL->EnvMap)
		LEVEL->EnvMap->Update();
	SetDefaultState();
	for (; pass != PASS_END; pass <<= 1) {
		if (pass == PASS_REFLECTION) {
			if (!PCOptions.GetReflections())
				pass = 2;
		} else if (pass == PASS_SHADOW) {
			if (!PCOptions.GetShadows())
				pass = 0x20;
		}
		gfxRenderState::SetAlphaRef(0);
		gfxRenderState::SetAlphaCompare(gfxCompareGreater);

		mcCullableManager *manager = Managers;
		if (pass == PASS_REFLECTION)
			LEVEL->Skyhat.DrawSky(*LEVEL->Camera);
		if (pass != PASS_REFLECTION || CurrentRace.NumViews == 1) {
			while (manager) {
				if (manager->Enabled && (manager->Passes & pass)) {
					manager->Begin(pass);
					manager->Draw(pass);
					manager->End(pass);
				}
				manager = manager->Next;
			}
		}
		if (pass == PASS_REFLECTION && GLOWS)
			GLOWS->DrawRoadLights();

		if (pass == PASS_REFLECTION) {
			LEVEL->Skyhat.DrawClouds(*LEVEL->Camera);
			// What is drawn after this is in front of the reflections.
			gfxRenderState::SetZWriteEnable(true);
			gfxRenderState::SetColorWrite(false, false);
			gfxPipeline::Clear(gfxPipeline::CLEAR_Z, 0xffff0000, 1.0f, 0);
			gfxRenderState::SetColorWrite(true, false);
		} else if (pass == PASS_ENVMAP && LEVEL->EnvMap) {
			LEVEL->EnvMap->DrawLights();
			LEVEL->EnvMap->FUN_005c3560();
			LEVEL->EnvMap->RestoreFog();
		}
	}
}

// 0x005177F0
bool mcCullable::IsShown() const
{
	if (!Type)
		return false;
	return Type->IsShown(this);
}

// 0x00517810
mcCullableType::~mcCullableType()
{
	Deactivate();
	Manager->RemoveType(this);
	if (Name)
		delete Name;
}

// 0x00517840
void mcCullableType::Show(mcCullable *cullable)
{
	cullable->Previous = 0;
	cullable->Next = First;
	if (First)
		First->Previous = cullable;
	else
		Activate();
	First = cullable;
}

// 0x00517870
void mcCullableType::Hide(mcCullable *cullable)
{
	if (cullable->Previous)
		cullable->Previous->Next = cullable->Next;
	else
		First = cullable->Next;
	if (cullable->Next)
		cullable->Next->Previous = cullable->Previous;
	if (!cullable->Next && !cullable->Previous) {
		if (!First)
			Deactivate();
	} else {
		cullable->Previous = 0;
		cullable->Next = 0;
	}
}

// 0x005178D0
void mcCullable::Show()
{
	if (Type)
		Type->Show(this);
}

// 0x005178E0
void mcCullable::Hide()
{
	if (Type)
		Type->Hide(this);
}

// 0x005178F0
void mcCullable::DrawSphere()
{
	if (IsShown() && Type->IsShown(this)) {
		Matrix34 matrix;
		matrix.Identity3x3();
		matrix.d = GetCenter();
		Matrix44 world;
		memcpy(&world, &gfxRenderState::GetWorld(), sizeof(world));
		gfxRenderState::SetWorld(matrix);
		vglColor3f(1.0f, 1.0f, 1.0f);
		DrawWireSphere(GetRadius(), matrix, 10, true);
		gfxRenderState::SetWorld(world);
	}
}

// 0x00517A00
void mcCullableType::HideAll()
{
	mcCullable *cullable = First;
	First = 0;
	while (cullable) {
		cullable->Hide();
		cullable = cullable->Next;
	}
	PreviousActive = 0;
	NextActive = 0;
}

// 0x00517A30
void mcCullableManager::Load(mcCullableType *type, const char *folder, const char *name, const char *extension)
{
	type->SetName(name);
	AddType(type);
	type->Load(folder, name, extension);
	type->HideAll();
}

// 0x00517A70
void mcCullable::SetVisible(bool visible)
{
	if (visible) {
		if (!IsShown())
			Show();
	} else {
		if (IsShown())
			Hide();
	}
}
