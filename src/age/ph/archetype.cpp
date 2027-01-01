#include "ph/archetype.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "ph/mathinertia.h"
#include <string.h>


const char *phArchetype::TypeNames[3] = { "BASE", "PHYS", "DAMP" };
char phArchetype::DefaultFolder[64] = "bound";
int phArchetype::DefaultTypeFlags = 0x90;
int phArchetype::DefaultIncludeFlags = 0x1F;
float phArchetype::DefaultDensity = 0.3f;
float phArchetype::DefaultGravityFactor = 1.0f;

// 0x0058F3C0
phArchetype::phArchetype()
{
	Type = ARCHETYPE;
	RefCount = 0;
	Bound = 0;
	Filename = 0;
	Reset();
}

// 0x0058ECE0
phArchetype::~phArchetype()
{
	SetBound(0);
}

// 0x0058ECC0
void phArchetype::Reset()
{
	SetBound(0);
	TypeFlags = DefaultTypeFlags;
	IncludeFlags = DefaultIncludeFlags;
}

// 0x0058E800
void phArchetype::SetBound(phBound *bound)
{
	if (bound)
		bound->AddRef();
	if (Bound)
		Bound->Release();
	Bound = bound;
}

// 0x0058E830
void phArchetype::SetTypeFlags(int flags, bool on)
{
	if (on)
		TypeFlags |= flags;
	else
		TypeFlags &= ~flags;
}

// 0x0058E860
void phArchetype::SetIncludeFlags(int flags, bool on)
{
	if (on)
		IncludeFlags |= flags;
	else
		IncludeFlags &= ~flags;
}

// 0x0058EEC0
int phArchetype::Release(bool deleteThis)
{
	if (!phConfig::IsRefCountingEnabled())
		return 1;
	if (--RefCount == 0) {
		if (deleteThis)
			delete this;
		else
			Reset();
		return 0;
	}
	return RefCount;
}

// 0x0058ED00
const char *phArchetype::GetTypeName() const
{
	return TypeNames[ARCHETYPE];
}

// 0x0058ED20
void phArchetype::Load(datBaseTokenizer &tokenizer, phBound *bound)
{
	if (!bound) {
		phBound *loaded = 0;
		if (tokenizer.CheckToken("boundsource:")) {
			char source[128];
			tokenizer.GetToken(source, sizeof(source));
			if (!stricmp(source, "file")) {
				tokenizer.GetToken(source, sizeof(source));
				loaded = LoadBound(source);
			} else if (!stricmp(source, "local")) {
				tokenizer.GetDelimiter("{");
				loaded = phBound::LoadASCII(tokenizer);
				tokenizer.GetDelimiter("}");
			} else {
				Quitf("phArchetype:Load - boundsource unknown, '%s'", source);
			}
		} else {
			loaded = LoadBound(tokenizer.Name);
		}
		SetBound(loaded);
	} else {
		SetBound(bound);
	}

	if (tokenizer.CheckIToken("TypeFlags:"))
		TypeFlags = tokenizer.GetInt();
	if (tokenizer.CheckIToken("IncludeFlags:"))
		IncludeFlags = tokenizer.GetInt();
}

// 0x0058E7A0
void phArchetype::Save(datBaseTokenizer &tokenizer) const
{
	if (TypeFlags != DefaultTypeFlags) {
		tokenizer.PutDelimiter("\nTypeFlags: ");
		tokenizer.Put(TypeFlags);
	}
	if (IncludeFlags != DefaultIncludeFlags) {
		tokenizer.PutDelimiter("\nIncludeFlags: ");
		tokenizer.Put(IncludeFlags);
	}
}

// 0x0058EE60
void phArchetype::Copy(const phArchetype *archetype)
{
	TypeFlags = archetype->TypeFlags;
	IncludeFlags = archetype->IncludeFlags;
	RefCount = 0;
	Filename = archetype->Filename;
	if (Bound)
		Bound->Copy(archetype->Bound);
	else if (archetype->Bound)
		SetBound(archetype->Bound->Clone());
	RefCount = 0;
}

// 0x0058F410
phArchetypePhys::phArchetypePhys()
{
	Type = ARCHETYPE_PHYS;
	Mass = 1.0f;
	InvMass = 1.0f;
	AngInertia.Set(1.0f, 1.0f, 1.0f);
	InvAngInertia.Set(1.0f, 1.0f, 1.0f);
	GravityFactor = DefaultGravityFactor;
}

// 0x0058F450
const char *phArchetypePhys::GetTypeName() const
{
	return TypeNames[ARCHETYPE_PHYS];
}

// 0x0058F0A0
void phArchetypePhys::Copy(const phArchetype *archetype)
{
	phArchetype::Copy(archetype);
	Mass = archetype->GetMass();
	InvMass = archetype->GetInvMass();
	AngInertia.Set(archetype->GetAngInertia());
	InvAngInertia.Set(archetype->GetInvAngInertia());
	GravityFactor = archetype->GetGravityScale();
}

// 0x0058EF10
void phArchetypePhys::Load(datBaseTokenizer &tokenizer, phBound *bound)
{
	phArchetype::Load(tokenizer, bound);

	if (tokenizer.CheckIToken("mass:")) {
		Mass = tokenizer.GetFloat();
	} else if (tokenizer.CheckIToken("density:")) {
		float density = tokenizer.GetFloat();
		if (Bound)
			Mass = Bound->GetVolume() * density * 1000.0f;
	} else if (Bound) {
		Mass = Bound->GetVolume() * DefaultDensity * 1000.0f;
	}
	SetMass(Mass);

	if (tokenizer.CheckIToken("angInertia:")) {
		tokenizer.GetVector(AngInertia);
	} else if (tokenizer.CheckIToken("inertiaBox:")) {
		Vector3 size;
		tokenizer.GetVector(size);
		float scale = Mass * (1.0f / 12.0f);
		AngInertia.x = (size.y * size.y + size.z * size.z) * scale;
		AngInertia.y = (size.x * size.x + size.z * size.z) * scale;
		AngInertia.z = (size.x * size.x + size.y * size.y) * scale;
	} else {
		if (Bound)
			AngInertia.Set(Bound->ComputeAngInertia(Mass));
		if (tokenizer.CheckIToken("inertiaScale:"))
			AngInertia.Scale(tokenizer.GetFloat());
	}
	SetAngInertia(AngInertia);

	if (tokenizer.CheckIToken("gravityFactor:"))
		GravityFactor = tokenizer.GetFloat();
}

// 0x0058E890
void phArchetypePhys::Save(datBaseTokenizer &tokenizer) const
{
	phArchetype::Save(tokenizer);

	if (Bound) {
		float density = Mass / Bound->GetVolume();
		float defaultDensity = DefaultDensity;
		if (density < 0.99f * defaultDensity || density > 1.01f * defaultDensity) {
			tokenizer.PutDelimiter("\nmass: ");
			tokenizer.Put(Mass);
		}
		Vector3 angInertia = Bound->ComputeAngInertia(Mass);
		if (angInertia.x * 0.99f > AngInertia.x || angInertia.x * 1.01f < AngInertia.x
			|| angInertia.y * 0.99f > AngInertia.y || angInertia.y * 1.01f < AngInertia.y
			|| angInertia.z * 0.99f > AngInertia.z || angInertia.z * 1.01f < AngInertia.z) {
			tokenizer.PutDelimiter("\nangInertia: ");
			tokenizer.Put(AngInertia);
		}
	} else {
		tokenizer.PutDelimiter("\nmass: ");
		tokenizer.Put(Mass);
		tokenizer.PutDelimiter("\nangInertia: ");
		tokenizer.Put(AngInertia);
	}

	float defaultFactor = DefaultGravityFactor;
	if (GravityFactor < 0.99f * defaultFactor || GravityFactor > 1.01f * defaultFactor) {
		tokenizer.PutDelimiter("\ngravityFactor: ");
		tokenizer.Put(GravityFactor);
	}
}

// 0x0058F460
phArchetypeDamp::phArchetypeDamp()
{
	Type = ARCHETYPE_DAMP;
	for (int i = 0; i < NUM_DAMPING; i++) {
		Damping[i].Zero();
		DampingOn[i] = false;
	}
}

// 0x0058F4A0
const char *phArchetypeDamp::GetTypeName() const
{
	return TypeNames[ARCHETYPE_DAMP];
}

// 0x0058EA40
void phArchetypePhys::SetAngInertia(const Vector3 &angInertia)
{
	AngInertia.Set(angInertia);
	LimitAngInertia(AngInertia);
	InvAngInertia.Invert(AngInertia);
}

// 0x0058F110
void phArchetypeDamp::Load(datBaseTokenizer &tokenizer, phBound *bound)
{
	phArchetypePhys::Load(tokenizer, bound);

	if (tokenizer.CheckToken("damping")) {
		Vector3 damping;
		tokenizer.GetDelimiter("{");
		if (tokenizer.CheckToken("linearC:")) {
			tokenizer.GetVector(damping);
			ActivateDamping(LINEAR_C, damping);
		}
		if (tokenizer.CheckToken("linearV:")) {
			tokenizer.GetVector(damping);
			ActivateDamping(LINEAR_V, damping);
		}
		if (tokenizer.CheckToken("linearV2:")) {
			tokenizer.GetVector(damping);
			ActivateDamping(LINEAR_V2, damping);
		}
		if (tokenizer.CheckToken("angularC:")) {
			tokenizer.GetVector(damping);
			ActivateDamping(ANGULAR_C, damping);
		}
		if (tokenizer.CheckToken("angularV:")) {
			tokenizer.GetVector(damping);
			ActivateDamping(ANGULAR_V, damping);
		}
		if (tokenizer.CheckToken("angularV2:")) {
			tokenizer.GetVector(damping);
			ActivateDamping(ANGULAR_V2, damping);
		}
		tokenizer.GetDelimiter("}");
	}
}

// 0x0058EA80
void phArchetypeDamp::Save(datBaseTokenizer &tokenizer) const
{
	phArchetypePhys::Save(tokenizer);

	tokenizer.PutDelimiter("\ndamping {");
	if (DampingOn[LINEAR_C] && Damping[LINEAR_C].IsNonZero()) {
		tokenizer.PutDelimiter("\n\tlinearC: ");
		tokenizer.Put(Damping[LINEAR_C]);
	}
	if (DampingOn[LINEAR_V] && Damping[LINEAR_V].IsNonZero()) {
		tokenizer.PutDelimiter("\n\tlinearV: ");
		tokenizer.Put(Damping[LINEAR_V]);
	}
	if (DampingOn[LINEAR_V2] && Damping[LINEAR_V2].IsNonZero()) {
		tokenizer.PutDelimiter("\n\tlinearV2: ");
		tokenizer.Put(Damping[LINEAR_V2]);
	}
	if (DampingOn[ANGULAR_C] && Damping[ANGULAR_C].IsNonZero()) {
		tokenizer.PutDelimiter("\n\tangularC: ");
		tokenizer.Put(Damping[ANGULAR_C]);
	}
	if (DampingOn[ANGULAR_V] && Damping[ANGULAR_V].IsNonZero()) {
		tokenizer.PutDelimiter("\n\tangularV: ");
		tokenizer.Put(Damping[ANGULAR_V]);
	}
	if (DampingOn[ANGULAR_V2] && Damping[ANGULAR_V2].IsNonZero()) {
		tokenizer.PutDelimiter("\n\tangularV2: ");
		tokenizer.Put(Damping[ANGULAR_V2]);
	}
	tokenizer.PutDelimiter("\n}\n");
}

// 0x0058F2C0
void phArchetypeDamp::Copy(const phArchetype *archetype)
{
	phArchetypePhys::Copy(archetype);
	const phArchetypeDamp *damp = (const phArchetypeDamp *)archetype;
	Damping[LINEAR_C].Set(damp->Damping[LINEAR_C]);
	DampingOn[LINEAR_C] = damp->IsDampingOn(LINEAR_C);
	Damping[LINEAR_V].Set(damp->Damping[LINEAR_V]);
	DampingOn[LINEAR_V] = damp->IsDampingOn(LINEAR_V);
	Damping[LINEAR_V2].Set(damp->Damping[LINEAR_V2]);
	DampingOn[LINEAR_V2] = damp->IsDampingOn(LINEAR_V2);
	Damping[ANGULAR_C].Set(damp->Damping[ANGULAR_C]);
	DampingOn[ANGULAR_C] = damp->IsDampingOn(ANGULAR_C);
	Damping[ANGULAR_V].Set(damp->Damping[ANGULAR_V]);
	DampingOn[ANGULAR_V] = damp->IsDampingOn(ANGULAR_V);
	Damping[ANGULAR_V2].Set(damp->Damping[ANGULAR_V2]);
	DampingOn[ANGULAR_V2] = damp->IsDampingOn(ANGULAR_V2);
}

// 0x0058F4B0
phArchetype *phArchetype::Create(int type)
{
	switch (type) {
	case ARCHETYPE:
#line 97
		return NEW phArchetype;
	case ARCHETYPE_PHYS:
#line 101
		return NEW phArchetypePhys;
	case ARCHETYPE_DAMP:
#line 105
		return NEW phArchetypeDamp;
	}
	return 0;
}

// 0x0058F520
phArchetype *phArchetype::CreateOfType(datBaseTokenizer &tokenizer)
{
	tokenizer.GetDelimiter("version:");
	int version = tokenizer.GetInt();
	if (version != 100) {
		Errorf("phArchetype:CreateOfType - unknown version number, %d", version);
		return 0;
	}
	tokenizer.GetDelimiter("type:");
	if (tokenizer.CheckIToken(TypeNames[ARCHETYPE]))
#line 132
		return NEW phArchetype;
	if (tokenizer.CheckIToken(TypeNames[ARCHETYPE_PHYS]))
#line 136
		return NEW phArchetypePhys;
	if (tokenizer.CheckIToken(TypeNames[ARCHETYPE_DAMP]))
#line 140
		return NEW phArchetypeDamp;
	return 0;
}

// 0x0058F610
phArchetype *phArchetype::Clone() const
{
	phArchetype *archetype = Create(GetType());
	archetype->Copy(this);
	return archetype;
}

// 0x0058F640
phArchetype *phArchetype::CreateAndLoad(datBaseTokenizer &tokenizer, phBound *bound)
{
	phArchetype *archetype = CreateOfType(tokenizer);
	archetype->Load(tokenizer, bound);
	return archetype;
}

// 0x0058F670
phArchetype *phArchetype::LoadFile(const char *name, phBound *bound, const char *folder)
{
	if (ASSETP->Exists(folder, name, "phys")) {
		Stream *stream = ASSETP->Open(folder, name, "phys", false, true);
		if (stream) {
			datAsciiTokenizer tokenizer;
			tokenizer.Init(name, stream);
			phArchetype *archetype = CreateAndLoad(tokenizer, bound);
			stream->Close();
			return archetype;
		}
	}
	return 0;
}

// LINK merged what follows with functions of other files.
// 0x0058ED10
const Vector3 &phArchetype::GetAngInertia() const
{
	return Vector3::One;
}

// 0x0058ED10
const Vector3 &phArchetype::GetInvAngInertia() const
{
	return Vector3::One;
}
