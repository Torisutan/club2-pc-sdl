#include "ph/material.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "ph/materialmgr.h"
#include <string.h>


static const char *BaseType = "BASE";
static const char *SoundType = "SOUND";

// 0x005CE560
phMaterial::phMaterial(datResource &)
{
}

// 0x005CE590
phMaterial::phMaterial()
{
	Type = BASE;
	SetElasticity(0.1f);
	SetFriction(0.5f);
	SetName("default");
}

// 0x005CE120
phMaterial::~phMaterial()
{
}

// 0x005CE640
void phMaterial::Copy(const phMaterial &material)
{
	SetElasticity(material.GetElasticity());
	SetFriction(material.GetFriction());
}

// 0x005CE130
int phMaterial::LoadType(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckToken("version:") && tokenizer.GetInt() == 100) {
		tokenizer.GetDelimiter("type:");
		if (!tokenizer.CheckIToken(BaseType))
			return tokenizer.CheckIToken(SoundType) ? SOUND : -1;
	}
	return BASE;
}

// 0x005CE190
void phMaterial::SetName(const char *name)
{
	strncpy(Name, name, sizeof(Name) - 1);
	Name[sizeof(Name) - 1] = 0;
}

// 0x005CE1B0
void phMaterial::Load(datBaseTokenizer &tokenizer)
{
	char header[32];
	if (tokenizer.CheckToken("version:"))
		tokenizer.GetToken(header, sizeof(header));
	if (tokenizer.CheckToken("type:"))
		tokenizer.GetToken(header, sizeof(header));

	tokenizer.MatchToken("mtl");
	tokenizer.GetToken(Name, sizeof(Name));
	Name[sizeof(Name) - 1] = 0;

	if (!tokenizer.CheckToken("{", false)) {
		phMaterial *material = phMaterialMgr::GetInstance()->Find(Name);
		if (material)
			Copy(*material);
	} else {
		tokenizer.MatchToken("{");
		LoadData(tokenizer);
		// A material of a type with more data than this one.
		while (!tokenizer.CheckIToken("}")) {
			char skipped[256];
			tokenizer.GetToken(skipped, sizeof(skipped));
		}
	}
}

// 0x005CE5F0
void phMaterial::LoadData(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("elasticity:");
	SetElasticity(tokenizer.GetFloat());
	tokenizer.MatchToken("friction:");
	SetFriction(tokenizer.GetFloat());
}

// 0x005CE2C0
void phMaterial::Save(datBaseTokenizer &tokenizer)
{
	tokenizer.Put("type: ", 0);
	SaveType(tokenizer);
	tokenizer.Put("\n", 0);
	tokenizer.PutDelimiter("mtl ");
	tokenizer.PutDelimiter(Name);
	tokenizer.PutDelimiter(" {\n");
	SaveData(tokenizer);
	tokenizer.PutDelimiter("}\n");
}

// 0x005CE340
void phMaterial::SaveType(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(BaseType, 0);
}

// 0x005CE360
void phMaterial::SaveData(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\telasticity: ");
	tokenizer.Put(GetElasticity());
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\tfriction: ");
	tokenizer.Put(GetFriction());
	tokenizer.PutDelimiter("\n");
}

// 0x005CE670
void phMaterial::LoadBinary(Stream *stream)
{
	float elasticity, friction;
	stream->Read(Name, sizeof(Name) - 1);
	Name[sizeof(Name) - 1] = 0;
	stream->Read(&elasticity, sizeof(elasticity));
	stream->Read(&friction, sizeof(friction));
	SetFriction(friction);
	SetElasticity(elasticity);
}

// 0x005CE3D0
void phMaterial::SaveBinary(Stream *stream)
{
	stream->Write(Name, sizeof(Name));
	float elasticity = Elasticity;
	float friction = Friction;
	stream->Write(&elasticity, sizeof(elasticity));
	stream->Write(&friction, sizeof(friction));
}

// Takes the values of the material with this name.
// 0x005CE420
void phMaterial::CopyFromMgr()
{
	phMaterial *material = phMaterialMgr::GetInstance()->Find(Name);
	if (material)
		Copy(*material);
}

// 0x005CE460
void phMaterial::SetElasticity(float elasticity)
{
	Elasticity = (int)((elasticity + 0.005f) * 100.0f) * 0.01f;
}

// 0x005CE490
void phMaterial::SetFriction(float friction)
{
	Friction = (int)((friction + 0.005f) * 100.0f) * 0.01f;
}

// 0x005CE570
phMaterialSound::phMaterialSound(datResource &resource) : phMaterial(resource)
{
}

// 0x005CE6D0
phMaterialSound::phMaterialSound()
{
	Type = SOUND;
	Effect = -1;
	Sound = -1;
}

// 0x005CE450
phMaterialSound::~phMaterialSound()
{
}

// 0x005CE7A0
void phMaterialSound::Copy(const phMaterial &material)
{
	phMaterial::Copy(material);
	if (material.Type >= SOUND) {
		const phMaterialSound &sound = (const phMaterialSound &)material;
		Effect = sound.Effect;
		Sound = sound.Sound;
	}
}

// 0x005CE720
void phMaterialSound::LoadData(datBaseTokenizer &tokenizer)
{
	phMaterial::LoadData(tokenizer);
	if (tokenizer.CheckToken("}", false))
		return;
	tokenizer.MatchToken("effect:");
	if (!tokenizer.CheckToken("none"))
		Effect = tokenizer.GetShort();
	tokenizer.MatchToken("sound:");
	if (!tokenizer.CheckToken("none"))
		Sound = tokenizer.GetShort();
}

// 0x005CE4C0
void phMaterialSound::SaveData(datBaseTokenizer &tokenizer)
{
	phMaterial::SaveData(tokenizer);
	tokenizer.PutDelimiter("\teffect: ");
	tokenizer.PutShort(Effect);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\tsound: ");
	tokenizer.PutShort(Sound);
	tokenizer.PutDelimiter("\n");
}

// 0x005CE7D0
void phMaterialSound::LoadBinary(Stream *stream)
{
	phMaterial::LoadBinary(stream);
	stream->Read(&Effect, sizeof(Effect));
	stream->Read(&Sound, sizeof(Sound));
}

// 0x005CE530
void phMaterialSound::SaveBinary(Stream *stream)
{
	phMaterial::SaveBinary(stream);
	stream->Write(&Effect, sizeof(Effect));
	stream->Write(&Sound, sizeof(Sound));
}
