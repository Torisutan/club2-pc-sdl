// The file name is from the exe (allocation). For the names see the header.
#include "mceffects/chunks.h"

#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/edgemodel.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "mclevel/glows.h"
#include "vector/matrix34.h"


mcChunkMgr *CHUNKMGR;                                    // 0x0069C868

// 0x00503E20
void mcChunkRotation::Multiply(const mcChunkRotation &a, const mcChunkRotation &b)
{
	float tx = b.w * a.x + b.z * a.y + a.w * b.x - b.y * a.z;
	float ty = a.z * b.x + b.w * a.y + a.w * b.y - a.x * b.z;
	float tz = b.w * a.z + b.y * a.x + a.w * b.z - b.x * a.y;
	w = b.w * a.w - a.x * b.x - b.y * a.y - a.z * b.z;
	x = tx;
	y = ty;
	z = tz;
}

// 0x00503EB0
void mcChunkRotation::SetAxisAngle(const mcChunkVector &axis, float cosine, float sine)
{
	*this = mcChunkRotation(axis.GetX() * sine, axis.GetY() * sine, axis.GetZ() * sine, cosine);
}

// 0x00503F60
void mcChunkMgr::Update()
{
	for (int i = 0; i < NumKinds; i++)
		Chunks[i].Update(datTimeManager::GetSeconds());
	Tracers.Update(datTimeManager::GetSeconds());
}

// 0x00503FA0
void mcChunkMgr::Draw()
{
	gfxRenderState::SetFog(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 128);
	gfxRenderState::SetColor(0xff404040);
	for (int i = 0; i < NumKinds; i++)
		Chunks[i].Draw();
	Tracers.Draw();
}

// 0x00504010
void mcChunks::Reset()
{
	for (int i = 0; i < Num; i++)
		States[i].Life = 0.0f;
}

// 0x00504030
void mcChunks::Add(int count, float life, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, float groundY, float size)
{
	for (int i = 0; i < count; i++) {
		mcChunkVector direction, axis;
		direction.Set(LocalRandom.frand(), LocalRandom.frand(), LocalRandom.frand());
		axis.Normalize(direction);
		States[Next].Spin.SetAxisAngle(axis, 0.99f, 0.14f);
		States[Next].Life = life;
		States[Next].GroundY = groundY + size;
		Transforms[Next].Rotation = States[Next].Spin;
		Transforms[Next].Position.Set(position.x, position.y, position.z);
		States[Next].Velocity = velocity;
		States[Next].Velocity.x += (LocalRandom.frand() - 0.5f) * velocityVar.x * 2.0f;
		States[Next].Velocity.y += (LocalRandom.frand() - 0.5f) * velocityVar.y * 2.0f;
		States[Next].Velocity.z += (LocalRandom.frand() - 0.5f) * velocityVar.z * 2.0f;
		Next++;
		if (Next >= Num)
			Next = 0;
	}
}

// 0x005042E0
void mcChunks::Update(float seconds)
{
	ActiveCount = 0;
	State *state = States;
	for (int i = 0; i < Num; i++, state++) {
		state->Life -= seconds;
		if (state->Life <= 0.0f) {
			Transforms[i].Position.Set(0.0f, -1000.0f, 0.0f);
		} else {
			state->Velocity.y -= seconds * 9.8f;
			mcChunkVector step;
			step.Set(state->Velocity.x * seconds, state->Velocity.y * seconds, state->Velocity.z * seconds);
			Transforms[i].Position.Add(step);
			Transforms[i].Rotation.Multiply(Transforms[i].Rotation, state->Spin);
			ActiveCount++;
		}
	}
}

// 0x005043A0
void mcChunks::Draw()
{
	if (ActiveCount > 0 && Model) {
		const Transform *transform = Transforms;
		for (int i = 0; i < Num; i++, transform++) {
			Matrix34 matrix;
			matrix.FromQuaternion(transform->Rotation);
			matrix.d.Set(transform->Position.GetX(), transform->Position.GetY(), transform->Position.GetZ());
			Model->Model->Draw(matrix);
		}
		rglWorldIdentity();
	}
}

// 0x00504490
void mcTracers::Load()
{
	Texture = gfxGetTexture("fx_tracer", true, false);
}

// 0x005044B0
void mcTracers::Free()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	Texture = 0;
}


// 0x005044E0
void mcTracers::Update(float seconds)
{
	ActiveCount = 0;
	for (int i = 0; i < Num; i++) {
		States[i].Life -= seconds;
		if (States[i].Life <= 0.0f) {
			Transforms[i].Position.Set(0.0f, -1000.0f, 0.0f);
		} else {
			States[i].Velocity.y -= seconds * 9.8f;
			mcChunkVector step;
			step.Set(States[i].Velocity.x * seconds, States[i].Velocity.y * seconds, States[i].Velocity.z * seconds);
			Transforms[i].Position.Add(step);

			Vector3 from, to;
			from.Set(Transforms[i].Position.GetX(), Transforms[i].Position.GetY(), Transforms[i].Position.GetZ());
			to.Set(Transforms[i].Position.GetX() + States[i].Velocity.x, Transforms[i].Position.GetY() + States[i].Velocity.y,
				Transforms[i].Position.GetZ() + States[i].Velocity.z);
			Matrix34 matrix;
			matrix.LookAt(from, to);
			Quaternion rotation;
			rotation.FromMatrix34(matrix);
			Transforms[i].Rotation = mcChunkRotation(rotation);
			ActiveCount++;
		}
	}
}


// 0x00504730
void mcTracers::DrawLines()
{
	gfxRenderState::SetTexture(Texture);
	vglColor(0xff7f7f7f);
	for (int i = 0; i < Num; i++) {
		if (States[i].Life > 0.0f) {
			Vector3 from, to;
			from.Set(Transforms[i].Position.GetX(), Transforms[i].Position.GetY(), Transforms[i].Position.GetZ());
			to.Set(Transforms[i].Position.GetX() + States[i].Velocity.x, Transforms[i].Position.GetY() + States[i].Velocity.y,
				Transforms[i].Position.GetZ() + States[i].Velocity.z);
			Matrix34 matrix;
			matrix.LookAt(from, to);
			matrix.a.Scale(3.0f);
			matrix.b.Scale(3.0f);
			matrix.c.Scale(3.0f);
			gfxRenderState::SetWorld(matrix);
			vglBegin(gfxLines, 2);
			vglTexCoord2f(0.0f, 0.5f);
			vgl_VERTEX_VCT1(0.0f, 0.0f, -1.0f);
			vglTexCoord2f(1.0f, 0.5f);
			vgl_VERTEX_VCT1(0.0f, 0.0f, 1.0f);
			vglEnd();
			GLOWS->AddGlow(matrix, Vector4(0.75f, 0.75f, 0.2f, 0.125f), 1.0f, false, 2, 0, 0, 0);
		}
	}
}

// 0x00504A50
void mcTracers::Add(int count, float life, const Vector3 &position, const Vector3 &velocity)
{
	Vector3 zero(0.0f, 0.0f, 0.0f);
	mcChunks::Add(count, life, position, velocity, zero, 0.0f, 0.0f);
}

// 0x00504AA0
void mcChunkMgr::Load()
{
	for (int i = 0; i < NumKinds; i++) {
		char name[32];
		formatf(name, sizeof(name), "chunk%d", i);
#line 66
		Models[i] = NEW gfxPlainModel;
		if (Models[i]->Load(name))
			Chunks[i].Model = Models[i];
		else
			Chunks[i].Model = 0;
	}
	Tracers.Load();
	Tracers.Model = 0;
}

// 0x00504B30
void mcChunkMgr::Reset()
{
	for (int i = 0; i < NumKinds; i++)
		Chunks[i].Reset();
}

// 0x00504B60
void mcChunkMgr::Add(int count, float life, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, float groundY, float size,
	int kinds)
{
	int num = 0;
	if (kinds & 1)
		num++;
	if (kinds & 2)
		num++;
	if (kinds & 4)
		num++;
	if (kinds & 8)
		num++;
	if (kinds & 16)
		num++;
	if (num) {
		for (int i = 0; i < NumKinds; i++)
			if (kinds & (1 << i))
				Chunks[i].Add(count / num, life, position, velocity, velocityVar, groundY, size);
	}
}

// 0x00504BF0
mcChunks::mcChunks()
{
	ActiveCount = 0;
	Next = 0;
	for (int i = 0; i < Num; i++) {
		Transforms[i].Rotation = mcChunkRotation(1.0f, 0.0f, 0.0f, 0.0f);
		Transforms[i].Position.Set(0.0f, 0.0f, 0.0f);
		States[i].Spin = mcChunkRotation(1.0f, 0.0f, 0.0f, 0.0f);
		States[i].Life = 0.0f;
		States[i].GroundY = 0.0f;
		States[i].Velocity.Zero();
	}
}

// 0x00504CB0
mcTracers::mcTracers()
{
	Texture = 0;
}

// 0x00504CD0
mcTracers::~mcTracers()
{
	Free();
}

// 0x00504CE0
void mcTracers::Draw()
{
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetColor(0xff404040);
	gfxRenderState::SetZWriteEnable(false);
	DrawLines();
}

// 0x00504D10
mcChunkMgr::mcChunkMgr()
{
	CHUNKMGR = this;
}

// 0x00504D70
void mcChunkMgr::Destroy()
{
	for (int i = 0; i < NumKinds; i++)
		delete Models[i];
	Tracers.Free();
	delete CHUNKMGR;
	CHUNKMGR = 0;
}
