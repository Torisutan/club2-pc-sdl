// The file name is ours, and so are the names. The code is between chunks.cpp and explosion.cpp in the exe.
#include "mceffects/mceffects.h"

#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "vector/mathutil.h"
#include "vector/matrix44.h"
#include "fx/billboard.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "ph/impact.h"
#include "vector/vector2.h"


struct mcSpark {
	enum { FLAG_NEW = 1, FLAG_VISIBLE = 2 };	// new: it was not seen in the last frame

	int Flags;                           // +0x00
	float Time;                          // +0x04
	float Life;                          // +0x08
	float GroundY;                       // +0x0C, where it bounces
	Vector3 Position;                    // +0x10
	Vector3 Velocity;                    // +0x1C
	Vector3 Screen;                      // +0x28, the position in the last frame, z is 0
	float Size;                          // +0x34
	unsigned int ColorBirth;             // +0x38, packed with red as the lowest byte
	unsigned int ColorDeath;             // +0x3C
};

enum { MaxSparks = 1024, MaxBatch = 32 };

static mcSpark *VisibleSparks[MaxSparks];                // 0x0069E4B0
static mcSpark *ActiveSparks[MaxSparks];                 // 0x0069F4B0
static gfxTexture *SparkTexture;                         // 0x006A04B0
static bool AreSparksUpdated;                            // 0x006A04B4
static int NumSparkUpdates;                              // 0x006A04B8
static int NumActiveSparks;                              // 0x006A04BC
static int NextSpark;                                    // 0x006A04C0
static mcSpark Sparks[MaxSparks];                        // 0x006A04C8

static float SparkSpeed = 1.0f;                          // 0x00662DBC
static Vector3 SparkGravity(0.0f, -9.8f, 0.0f);          // 0x00662DC0


static inline int ToByte(float value)
{
	return value >= 255.0f ? 255 : value <= 0.0f ? 0 : (int)value;
}

// 0x00504E60
static unsigned int LerpColor(unsigned int from, unsigned int to, float t, float alpha)
{
	float fromW = (float)(from >> 24);
	float fromZ = (float)((from >> 16) & 0xff);
	float fromY = (float)((from >> 8) & 0xff);
	float fromX = (float)(from & 0xff);
	float toW = (float)(to >> 24);
	float toZ = (float)((to >> 16) & 0xff);
	float toY = (float)((to >> 8) & 0xff);
	float toX = (float)(to & 0xff);
	float x = (toX - fromX) * t + fromX;
	float y = (toY - fromY) * t + fromY;
	float z = (toZ - fromZ) * t + fromZ;
	float w = ((toW - fromW) * t + fromW) * alpha;
	int red = ToByte(x);
	int green = ToByte(y);
	int blue = ToByte(z);
	int a = ToByte(w);
	return PackColor(red, green, blue, a);
}


// 0x00505070
static unsigned int LerpColor(unsigned int from, unsigned int to, float t)
{
	float fromW = (float)(from >> 24);
	float fromZ = (float)((from >> 16) & 0xff);
	float fromY = (float)((from >> 8) & 0xff);
	float fromX = (float)(from & 0xff);
	float toW = (float)(to >> 24);
	float toZ = (float)((to >> 16) & 0xff);
	float toY = (float)((to >> 8) & 0xff);
	float toX = (float)(to & 0xff);
	float x = (toX - fromX) * t + fromX;
	float y = (toY - fromY) * t + fromY;
	float z = (toZ - fromZ) * t + fromZ;
	float w = (toW - fromW) * t + fromW;
	int red = ToByte(x);
	int green = ToByte(y);
	int blue = ToByte(z);
	int a = ToByte(w);
	return PackColor(red, green, blue, a);
}

// 0x00505280
void ResetSparks()
{
	NumActiveSparks = 0;
	for (int i = 0; i < MaxSparks; i++) {
		Sparks[i].Life = 1.0f;
		Sparks[i].Time = 1.0f;
	}
}

static inline unsigned int PackColorReverse(const Vector4 &color)
{
	return (((unsigned char)(color.w * 255.0f) << 8 | (unsigned char)(color.z * 255.0f)) << 8 | (unsigned char)(color.y * 255.0f)) << 8 |
		(unsigned char)(color.x * 255.0f);
}

// 0x005052B0
void FUN_005052b0(int count, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, const Vector4 &colorBirth,
	const Vector4 &colorDeath, float life, float groundY, float size)
{
	float seconds = datTimeManager::GetSeconds() * SparkSpeed;
	for (int i = 0; i < count; i++) {
		float t = (float)i / count;
		Vector3 v;
		v = velocity;
		float randomX = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.x += randomX * velocityVar.x;
		float randomY = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.y += randomY * velocityVar.y;
		float randomZ = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.z += randomZ * velocityVar.z;
		Sparks[NextSpark].Position = position + velocity * t * seconds;
		Sparks[NextSpark].Velocity = v;
		Sparks[NextSpark].ColorBirth = PackColorReverse(colorBirth);
		Sparks[NextSpark].ColorDeath = PackColorReverse(colorDeath);
		Sparks[NextSpark].Life = life;
		Sparks[NextSpark].Time = 0.0f;
		Sparks[NextSpark].Size = size * 0.2f;
		Sparks[NextSpark].GroundY = groundY;
		Sparks[NextSpark].Flags = mcSpark::FLAG_NEW;
		NextSpark++;
		if (NextSpark >= MaxSparks)
			NextSpark = 0;
	}
}

// 0x00505F20
void UpdateSparks()
{
	float scale = datTimeManager::GetSeconds() * 30.0f;
	float invTimeWarp = 1.0f / datTimeManager::GetTimeWarp();
	float seconds = invTimeWarp * datTimeManager::GetSeconds() * SparkSpeed;
	Vector3 gravity = SparkGravity * seconds;
	NumActiveSparks = 0;
	for (int i = 0; i < MaxSparks; i++) {
		Sparks[i].Time += seconds;
		if (Sparks[i].Time >= Sparks[i].Life)
			continue;
		ActiveSparks[NumActiveSparks++] = &Sparks[i];
		Sparks[i].Velocity += gravity;
		Sparks[i].Velocity.Subtract(Sparks[i].Velocity * 0.03f);
		Vector3 step;
		step = Sparks[i].Velocity;
		step.Scale(seconds);
		Sparks[i].Position += step;
		if (Sparks[i].Position.y < Sparks[i].GroundY) {
			Sparks[i].Position.y = Sparks[i].GroundY + 0.001f;
			if (Sparks[i].Velocity.y < 0.0f) {
				float bounce = LocalRandom.frand() * 0.4f + 0.4f;
				Vector3 factor(bounce, -bounce, bounce);
				factor.Scale(scale);
				Sparks[i].Velocity.Multiply(factor);
			}
		}
	}
	NumSparkUpdates++;
	AreSparksUpdated = true;
}


// 0x00506BE0
static float GetAngle(float y, float x)
{
	if (x == 0.0f && y == 0.0f)
		return 0.0f;
	if (x == 0.0f) {
		if (y > 0.0f)
			return PI / 2.0f;
		else
			return -PI / 2.0f;
	}
	float ratio = y / x;
	float t = fabsf(ratio) <= 1.0f ? ratio : 1.0f / ratio;
	float sum = 0.0f;
	int i = 5;
	for (int n = 11; n >= 3; n -= 2, i--)
		sum = i * i * t * t / (n + sum);
	float angle = t / (sum + 1.0f);
	if (ratio > 1.0f)
		angle = PI / 2.0f - angle;
	if (ratio < -1.0f)
		angle = -PI / 2.0f - angle;
	if (x > 0.0f)
		return angle;
	if (y > 0.0f)
		return angle + PI;
	return angle - PI;
}

// 0x00506D20
void StopSparks()
{
	NumActiveSparks = 0;
	AreSparksUpdated = false;
}

// 0x00506D30
void LoadSparks()
{
	SparkTexture = gfxGetTexture("fx_spark_x", true, false);
	NextSpark = 0;
	SparkGravity.Set(0.0f, -9.8f, 0.0f);
	NumActiveSparks = 0;
}

// 0x00506D80
void FreeSparks()
{
	NumActiveSparks = 0;
	gfxReleaseTexture(SparkTexture);
}


// 0x00506DA0
void FUN_00506da0(const phImpact &impact, const phInst *inst, const Vector3 &velocity, const Matrix34 &matrix, float groundY,
	const phCollider *collider)
{
	Vector3 position;
	phCollider *own, *other;
	int ownPart, otherPart;
	if (impact.ColliderA == collider || impact.GetInstA(-1) == inst) {
		position.Set(impact.Contacts[0].PositionA);
		own = impact.ColliderA;
		other = impact.ColliderB;
		ownPart = impact.Contacts[0].PartA;
		otherPart = impact.Contacts[0].PartB;
	} else {
		position.Set(impact.Contacts[0].PositionB);
		own = impact.ColliderB;
		other = impact.ColliderA;
		ownPart = impact.Contacts[0].PartB;
		otherPart = impact.Contacts[0].PartA;
	}
	Vector3 camera(gfxRenderState::GetCamera().d.x, gfxRenderState::GetCamera().d.y, gfxRenderState::GetCamera().d.z);
	if (camera.Dist(position) > 300.0f)
		return;

	Vector3 relative;
	if (other)
		relative = velocity - other->InertialCS->Velocity;
	else
		relative = velocity;
	Vector3 normal = impact.Contacts[0].Normal;
	float speed = relative.Mag();
	int i;
	for (i = 1; i < impact.NumContacts; i++)
		normal += impact.Contacts[i].Normal;
	if (i > 1) {
		float mag = normal.Mag();
		if (mag > 0.001f)
			normal.Scale(1.0f / mag);
		else
			normal = impact.Contacts[0].Normal;
	}

	Vector3 ownVelocity(0.0f, 0.0f, 0.0f);
	Vector3 otherVelocity(0.0f, 0.0f, 0.0f);
	Matrix34 body = matrix;
	if (own && own->InertialCS)
		own->InertialCS->GetLocalVelocity(position, ownVelocity, ownPart);
	if (other && other->InertialCS)
		other->InertialCS->GetLocalVelocity(position, otherVelocity, otherPart);

	if (body.b.y < 0.3f) {
		int count = (int)ownVelocity.Mag();
		if (count > 25)
			count = 25;
		int num = impact.NumContacts;
		for (int i = 0; i < num; i++) {
			position = impact.Contacts[i].PositionA;
			Vector4 colorDeath(0.8f, 0.7f, 0.5f, 0.0f);
			Vector4 colorBirth(0.8f, 0.7f, 0.5f, 1.0f);
			Vector3 velocityVar(2.0f, 2.0f, 2.0f);
			Vector3 sparkVelocity = ownVelocity + Vector3(0.0f, 3.0f, 0.0f);
			FUN_005052b0(count / num, position, sparkVelocity, velocityVar, colorBirth, colorDeath, 1.0f,
				position.y - ownVelocity.y * datTimeManager::GetSeconds() * 2.0f, 0.2f);
		}
	}
	if (speed > 5.0f) {
		float dot = relative.Dot(normal) / speed;
		float limit = normal.y > 0.5f ? 0.7f : 0.6f;
		if (dot < limit && dot > -limit) {
			float energy = (float)fabs(ownVelocity.Mag2() - otherVelocity.Mag2()) * 6.0f;
			ownVelocity.Scale(0.8f);
			int count = (int)(energy * 0.01f);
			if (count > 50)
				count = 50;
			Vector3 velocityVar(1.0f, 6.0f, 1.0f);
			if (LocalRandom.irand(10) == 0)
				velocityVar.Set(2.0f, 12.0f, 2.0f);
			int num = impact.NumContacts;
			for (int i = 0; i < num; i++) {
				position = impact.Contacts[i].PositionA;
				Vector4 colorDeath(0.8f, 0.7f, 0.5f, 0.0f);
				Vector4 colorBirth(0.8f, 0.7f, 0.5f, 1.0f);
				FUN_005052b0(count / num, position - ownVelocity * datTimeManager::GetSeconds() * 2.0f, ownVelocity, velocityVar, colorBirth,
					colorDeath, 1.0f, groundY, 0.2f);
			}
		}
	}
}

// 0x005073F0
void FUN_005073f0(int count, const Vector3 &start, const Vector3 &end, const Vector3 &velocity, const Vector3 &velocityVar,
	const Vector4 &colorBirth, const Vector4 &colorDeath, float life, float groundY, float size)
{
	float seconds = datTimeManager::GetSeconds() * SparkSpeed;
	Vector3 way = end - start;
	for (int i = 0; i < count; i++) {
		float t = (float)i / count;
		Vector3 position = start + way * t;
		Vector3 v;
		v = velocity;
		float randomX = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.x += randomX * velocityVar.x;
		float randomY = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.y += randomY * velocityVar.y;
		float randomZ = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.z += randomZ * velocityVar.z;
		Sparks[NextSpark].Position = position + velocity * t * seconds;
		Sparks[NextSpark].Velocity = v;
		Sparks[NextSpark].ColorBirth = PackColorReverse(colorBirth);
		Sparks[NextSpark].ColorDeath = PackColorReverse(colorDeath);
		Sparks[NextSpark].Life = life;
		Sparks[NextSpark].Time = 0.0f;
		Sparks[NextSpark].Size = size * 0.2f;
		Sparks[NextSpark].GroundY = groundY;
		Sparks[NextSpark].Flags = mcSpark::FLAG_NEW;
		NextSpark++;
		if (NextSpark >= MaxSparks)
			NextSpark = 0;
	}
}

// 0x00508250
void DrawSparks()
{
	gfxRenderState::SetWorld(M34_IDENTITY);
	Matrix44 composite = gfxRenderState::GetComposite();
	int numDrawn = 0;
	bool isMultiplayer = CurrentRace.NumViews > 1;
	AreSparksUpdated = false;
	if (!NumActiveSparks)
		return;

	gfxRenderState::SetFog(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetTexture(SparkTexture);
	gfxRenderState::SetWorld(M34_IDENTITY);

	int numVisible = 0;
	int i;
	for (i = 0; i < NumActiveSparks; i++) {
		mcSpark *spark = ActiveSparks[i];
		Vector4 position(spark->Position.x, spark->Position.y, spark->Position.z, 1.0f);
		Vector4 screen;
		composite.Transform(position, screen);
		if (screen.w <= 0.5f) {
			spark->Flags = mcSpark::FLAG_NEW;
		} else {
			spark->Flags |= mcSpark::FLAG_VISIBLE;
			VisibleSparks[numVisible++] = ActiveSparks[i];
		}
	}
	if (!numVisible)
		return;

	int batch = numVisible;
	if (batch > MaxBatch)
		batch = MaxBatch;
	FUN_0057c200(1);
	fxBeginBillboards(batch);
	for (i = 0; i < numVisible; i++) {
		if (numDrawn >= batch) {
			batch = numVisible - i;
			if (batch > MaxBatch)
				batch = MaxBatch;
			fxEndBillboards();
			fxBeginBillboards(batch);
			numDrawn = 0;
		}
		mcSpark *spark = VisibleSparks[i];
		float t = spark->Time / spark->Life;
		if (!isMultiplayer) {
			Vector4 position, screen;
			position.Set(spark->Position, 1.0f);
			composite.Transform(position, screen);
			float invW = 1.0f / screen.w;
			screen.x *= invW;
			screen.y *= invW;
			Vector3 move;
			float length;
			if (spark->Flags & mcSpark::FLAG_NEW) {
				spark->Screen.x = screen.x;
				spark->Screen.y = screen.y;
				spark->Flags &= ~mcSpark::FLAG_NEW;
				move.x = 0.0f;
				length = 0.0f;
			} else {
				move.x = screen.x - spark->Screen.x;
				length = screen.y - spark->Screen.y;
			}
			move.y = length;
			length = sqrtf(move.x * move.x + length * length) * screen.w * 10.0f;
			if (length < -200.0f)
				length = -200.0f;
			else if (length > 200.0f)
				length = 200.0f;
			spark->Screen.Set(screen.x, screen.y, 0.0f);
			float angle = GetAngle(move.y, move.x);
			if (angle < 0.0f)
				angle += PI;
			float alpha = 1.0f - length * 0.1f;
			if (alpha < 0.0f)
				alpha = 0.0f;
			alpha = (alpha + 0.15f) * 0.85f;
			if (screen.w <= 1.0f)
				alpha = (screen.w - 0.5f) * alpha * 2.0f;
			float size = spark->Size * 0.5f;
			unsigned int color = LerpColor(spark->ColorBirth, spark->ColorDeath, t, alpha);
			length *= spark->Size;
			FUN_0057bf60(0, angle, spark->Position.x, spark->Position.y, spark->Position.z, length + size, size, color);
		} else {
			unsigned int color = LerpColor(spark->ColorBirth, spark->ColorDeath, t);
			FUN_0057bf60(0, 0.0f, spark->Position.x, spark->Position.y, spark->Position.z, spark->Size, spark->Size, color);
		}
		numDrawn++;
	}
	fxEndBillboards();
}

