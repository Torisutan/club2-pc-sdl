// The file name is in the exe, next to its allocations.
#include "swptx/birth.h"
#include "core/new.h"
#include "core/output.h"
#include "data/callback.h"
#include "data/hash.h"
#include "data/parser.h"
#include "gfx/color.h"
#include "gfx/texture.h"
#include <math.h>
#include <string.h>


// #line gives an allocation its original line number, which the exe holds.

HashTable swPtxBirthRule::Table(101);

// 0x00557D80
swPtxBirthRule::~swPtxBirthRule()
{
	delete[] Tiles;
	delete RadiusCallback;
	delete ColorCallback;
	delete GravityCallback;
	delete DampingCallback;
	delete RotationCallback;
}

// 0x00557DE0
const char *swPtxBirthRule::GetDirName()
{
	return Dir;
}

// 0x00557DF0
void swPtxBirthRule::Release()
{
	if (--RefCount <= 0) {
		Table.FUN_00612470(this);
		delete this;
	}
}

// 0x00557E20
void swPtxBirthRule::ComputeTiles()
{
	delete[] Tiles;
#line 204
	Tiles = NEW Vector2[Columns * Rows * 2];

	float width = 1.0f / Columns;
	float height = 1.0f / Rows;
	for (int row = 0; row < Rows; row++) {
		for (int column = 0; column < Columns; column++) {
			int tile = row * Columns + column;
			Tiles[tile * 2].x = column * width;
			Tiles[tile * 2].y = row * height;
			Tiles[tile * 2 + 1].x = (column + 1) * width;
			Tiles[tile * 2 + 1].y = (row + 1) * height;
		}
	}
}

// 0x00557F60
void swPtxBirthRule::CheckTiles()
{
	int last = Rows * Columns - 1;
	if (last > 255)
		Warningf("swPTX: Too many frames for one texture");
	if (StartTextureTile > last)
		StartTextureTile = (unsigned char)last;
	if (EndTextureTile > last)
		EndTextureTile = (unsigned char)last;
	Recycle = false;
	Fog = false;
}

// 0x00557FD0
void swPtxBirthRule::ComputeKeys()
{
	Vector2 radiusDeath;
	radiusDeath.x = RadiusBirth.x * RadiusDeathPercent;
	radiusDeath.y = RadiusBirth.y * RadiusDeathPercent;
	for (int i = 0; i < KeyCount; i++) {
		float t = i * (1.0f / KeyCount);
		Vector4 color;
		if (ColorRamp) {
			if (i < KeyCount / 2)
				color.Lerp(t * 2.0f, ColorBirth, ColorDeath);
			else
				color.Lerp(t * 2.0f - 1.0f, ColorDeath, ColorBirth);
		} else {
			color.Lerp(t, ColorBirth, ColorDeath);
		}
		Keys[i].Radius.Lerp(t, RadiusBirth, radiusDeath);
		Keys[i].Color = PackColor(color);
		Keys[i].Damping.Set(VelocityDamping);
		Keys[i].Acceleration.Set(0.0f, Gravity, 0.0f);
		Keys[i].Angle = (1.0f - t) * RotateSpeed * Life;
		Keys[i].Sin = sinf(Keys[i].Angle);
		Keys[i].Cos = cosf(Keys[i].Angle);
	}
}

// 0x00558230
void swPtxBirthRule::ComputeRadius()
{
	Vector2 radiusDeath;
	radiusDeath.x = RadiusBirth.x * RadiusDeathPercent;
	radiusDeath.y = RadiusBirth.y * RadiusDeathPercent;
	for (int i = 0; i < KeyCount; i++) {
		float t = i * (1.0f / KeyCount);
		Keys[i].Radius.Lerp(t, RadiusBirth, radiusDeath);
	}
}

// 0x00558460
void swPtxBirthRule::ComputeColor()
{
	for (int i = 0; i < KeyCount; i++) {
		float t = i * (1.0f / KeyCount);
		Vector4 color;
		if (ColorRamp) {
			if (i < KeyCount / 2)
				color.Lerp(t * 2.0f, ColorBirth, ColorDeath);
			else
				color.Lerp(t * 2.0f - 1.0f, ColorDeath, ColorBirth);
		} else {
			color.Lerp(t, ColorBirth, ColorDeath);
		}
		Keys[i].Color = PackColor(color);
	}
}

// 0x00558F10
void swPtxBirthRule::ComputeGravity()
{
	for (int i = 0; i < KeyCount; i++)
		Keys[i].Acceleration.Set(0.0f, Gravity, 0.0f);
}

// 0x00558FE0
void swPtxBirthRule::ComputeDamping()
{
	for (int i = 0; i < KeyCount; i++)
		Keys[i].Damping.Set(VelocityDamping);
}

// 0x00559020
void swPtxBirthRule::ComputeRotation()
{
	for (int i = 0; i < KeyCount; i++) {
		float t = i * (1.0f / KeyCount);
		Keys[i].Angle = (1.0f - t) * RotateSpeed * Life;
		Keys[i].Sin = sinf(Keys[i].Angle);
		Keys[i].Cos = cosf(Keys[i].Angle);
	}
}

// 0x00559070
void swPtxBirthRule::FileIO(datParser &parser)
{
	parser.AddString("TextureName", TextureName, sizeof(TextureName));
	parser.AddValue("PositionVar", &PositionVar);
	parser.AddValue("RadiusVar", &RadiusVar);
	parser.AddValue("RadiusBirth", &RadiusBirth, 1, RadiusCallback);
	parser.AddValue("RadiusDeathPercent", &RadiusDeathPercent, 1, RadiusCallback);
	parser.AddValue("Life", &Life);
	parser.AddValue("LifeVar", &LifeVar);
	parser.AddValue("Velocity", &Velocity);
	parser.AddValue("VelocityVar", &VelocityVar);
	parser.AddValue("VelocityDamping", &VelocityDamping, 1, DampingCallback);
	parser.AddValue("Gravity", &Gravity, 1, GravityCallback);
	parser.AddValue("StartTextureTile", &StartTextureTile);
	parser.AddValue("EndTextureTile", &EndTextureTile);
	parser.AddValue("cycleFrames", &CycleFrames);
	parser.AddValue("ColorBirth", &ColorBirth, 1, ColorCallback);
	parser.AddValue("ColorDeath", &ColorDeath, 1, ColorCallback);
	parser.AddValue("NumInitialParticles", &NumInitialParticles);
	parser.AddValue("Rate", &Rate);
	parser.AddValue("Type", &Type);
	parser.AddValue("FrameRate", &FrameRate);
	parser.AddValue("Freq", &Freq);
	parser.AddValue("FreqVar", &FreqVar);
	parser.AddValue("BlendSet", &BlendSet);
	parser.AddValue("ColorRamp", &ColorRamp);
	parser.AddValue("RotatePtx", &RotatePtx);
	parser.AddValue("RotateSpeed", &RotateSpeed, 1, RotationCallback);
	parser.AddValue("RotateVar", &RotateVar);
	parser.AddValue("ColorMod", &ColorMod);
	parser.AddValue("MinShadowClamp", &MinShadowClamp);
}

// 0x00559380
HashTable &swPtxBirthRule::GetTable()
{
	return Table;
}

// 0x00559390
swPtxBirthRule::swPtxBirthRule()
{
	RotatePtx = false;
	Recycle = false;
	LifeVar = 0.0f;
	Life = 1.0f;
	PositionVar.Set(0.0f, 0.0f, 0.0f);
	Velocity.Set(0.0f, 0.0f, 0.0f);
	VelocityVar.Set(0.0f, 0.0f, 0.0f);
	VelocityDamping.Set(0.0f, 0.0f, 0.0f);
	StartTextureTile = 0;
	EndTextureTile = 0;
	Columns = 1;
	Rows = 1;
	NumInitialParticles = 0;
	TextureName[0] = 0;
	BlendSet = 0;
	ColorMod = false;
	Fog = false;
	CycleFrames = false;
	RadiusBirth.Set(1.0f, 1.0f);
	RadiusDeathPercent = 1.0f;
	Gravity = -9.8f;
	ColorBirth.Set(1.0f);
	ColorDeath.Set(1.0f);
	RotateSpeed = 0.0f;
	Type = 0;
	FrameRate = 30.0f;
	Freq.Zero();
	FreqVar.Zero();
	RadiusVar = 0.0f;
	RotateVar = 0.0f;
	strncpy(Dir, "", sizeof(Dir));

	RefCount = 0;
	MinShadowClamp = 0.0f;
	RotateSpeed = 0.0f;
	ColorRamp = RampLinear;
	Rate = 0.0f;
	BlendSet = 1;
	Texture = 0;
	Tiles = 0;
	ComputeKeys();

#line 113
	RadiusCallback = NEW datCallback((void (datBase::*)())&swPtxBirthRule::ComputeRadius, this);
	ColorCallback = NEW datCallback((void (datBase::*)())&swPtxBirthRule::ComputeColor, this);
	GravityCallback = NEW datCallback((void (datBase::*)())&swPtxBirthRule::ComputeGravity, this);
	DampingCallback = NEW datCallback((void (datBase::*)())&swPtxBirthRule::ComputeDamping, this);
	RotationCallback = NEW datCallback((void (datBase::*)())&swPtxBirthRule::ComputeRotation, this);
}

// 0x00559640
void swPtxBirthRule::SetTexture(const char *name, unsigned short columns, unsigned short rows)
{
	if (*name)
		Texture = gfxGetTexture(name, true, false);
	else
		Texture = 0;
	Columns = (unsigned char)columns;
	Rows = (unsigned char)rows;
	ComputeTiles();
}

// 0x00559690
void swPtxBirthRule::SetTexture(gfxTexture *texture, unsigned short columns, unsigned short rows)
{
	Texture = texture;
	Columns = (unsigned char)columns;
	Rows = (unsigned char)rows;
	ComputeTiles();
}

// 0x005596C0
swPtxBirthRule *swPtxBirthRule::Get(const char *name, bool)
{
	swPtxBirthRule *rule = (swPtxBirthRule *)Table.Access(name);
	if (rule == (swPtxBirthRule *)-1)
		return 0;
	if (rule) {
		rule->RefCount++;
		return rule;
	}
#line 282
	rule = NEW swPtxBirthRule;
	rule->Load(name);
	rule->SetTexture(rule->TextureName, rule->Columns, rule->Rows);
	rule->ComputeKeys();
	rule->CheckTiles();
	Table.Insert(name, rule);
	rule->RefCount++;
	return rule;
}
