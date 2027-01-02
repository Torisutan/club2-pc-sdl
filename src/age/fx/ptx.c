#include "fx/ptx.h"
#include "fx/birth.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "vector/matrix34.h"
#include "vector/sumorder.h"


const fxMeshCardVertex fxMeshCard::Quad[MaxVertices] = {
	{ -0.5f, -0.5f, 0.0f, 0.0f },
	{ 0.5f, -0.5f, 1.0f, 0.0f },
	{ 0.5f, 0.5f, 1.0f, 1.0f },
	{ -0.5f, 0.5f, 0.0f, 1.0f },
};
Vector2 fxMeshCard::QuadPositions[QuadRotations * MaxVertices];

float fxParticles::FarDistance;
float fxParticles::FarDetail;
float fxParticles::NearDistance;
int fxParticles::CameraCount;
float fxParticles::NearDetail;
Vector3 fxParticles::Cameras[MaxCameras];

fxParticlesMgr *fxParticlesMgr::Instance;

// 0x005776B0
void fxParticles::Reset()
{
	SparkCount = 0;
	Matrix = 0;
	Time = 0.0f;
	VisibleFrames = 30;
}

// 0x005776D0
float fxParticles::GetDetail(const Vector3 &position)
{
	if (FarDetail == NearDetail)
		return NearDetail;

	float nearest = 1e13f;
	for (int i = 0; i < CameraCount; i++) {
		float distance = position.Dist2(Cameras[i]);
		if (distance < nearest)
			nearest = distance;
	}

	float t = (sqrtf(nearest) - NearDistance) / (FarDistance - NearDistance);
	if (t < 0.0f)
		t = 0.0f;
	else if (t > 1.0f)
		t = 1.0f;
	return t * (FarDetail - NearDetail) + NearDetail;
}


// 0x005778C0
void fxParticles::Blast(int count, asBirthRule *rule)
{
	if (!rule) {
		if (!BirthRule) {
			Errorf("fxParticles::Blast()- No BirthRule");
			return;
		}
		rule = BirthRule;
	}

	if (SparkCount + count > MaxSparks)
		count = MaxSparks - SparkCount;
	if (count < 0)
		return;

	while (count--) {
		rule->InitSpark(&Sparks[SparkCount], *this, SparkCount);
		asSparkInfo &spark = Sparks[SparkCount];
		spark.Color[0] = (unsigned char)(spark.Color[0] * Intensity);
		spark.Color[1] = (unsigned char)(spark.Color[1] * Intensity);
		spark.Color[2] = (unsigned char)(spark.Color[2] * Intensity);
		if (Matrix)
			TransformInOrder<231, 123, 123>(Positions[SparkCount].Position, Positions[SparkCount].Position, *Matrix);
		SparkCount++;
	}
}

// 0x00577A00
void fxMeshCard::Init(int vertexCount, const fxMeshCardVertex *vertices, int rotations, int columns, int rows)
{
	VertexCount = vertexCount;
	Rotations = rotations;
	if (!vertices)
		vertices = Quad;
	if (vertices == Quad && rotations == QuadRotations)
		Positions = QuadPositions;
	else
		Positions = NEW Vector2[rotations * MaxVertices];

	float angle = 0.0f;
	float step = 2.0f * PI / rotations;
	Vector2 *position = Positions;
	for (; rotations; rotations--) {
		float c = (float)cos(angle);
		float s = (float)sin(angle);
		for (int i = 0; i < vertexCount; i++) {
			position[i].x = c * vertices[i].x - s * vertices[i].y;
			position[i].y = s * vertices[i].x + c * vertices[i].y;
		}
		angle += step;
		position += MaxVertices;
	}

	TexCoords = NEW Vector2[columns * rows * MaxVertices];
	Vector2 *texCoord = TexCoords;
	float width = 1.0f / columns;
	float height = 1.0f / rows;
	for (int row = 0; row < rows; row++) {
		for (int column = 0; column < columns; column++, texCoord += MaxVertices) {
			for (int i = 0; i < vertexCount; i++) {
				texCoord[i].x = (column + vertices[i].s) * width;
				texCoord[i].y = (row + vertices[i].t) * height;
			}
		}
	}
}

// 0x00577C80
fxMeshCard::fxMeshCard()
{
	TexCoords = 0;
}

// 0x00577C90
fxMeshCard::~fxMeshCard()
{
	if (TexCoords)
		delete TexCoords;
}

// 0x00577CA0
void fxMeshCard::Draw(const asSparkPos *sparks, int count)
{
	while (count--) {
		int frame = sparks->TexFrame;
		int rotation = sparks->Rotation;
		float radius = sparks->Radius;
		const Vector2 *position = &Positions[(rotation & (Rotations - 1)) * MaxVertices];
		const Vector2 *texCoord = &TexCoords[frame * MaxVertices];
		const Matrix44 &camera = gfxRenderState::GetCamera();
		vglColor(sparks->Color);
		vglBegin(gfxTriangleFan, VertexCount);
		for (int i = 0; i < VertexCount; i++) {
			vglTexCoord2f(texCoord->x, texCoord->y);
			float x = radius * position->x;
			float y = radius * position->y;
			vglVertex3f(x * camera.a.x + y * camera.b.x + sparks->Position.x,
				x * camera.a.y + y * camera.b.y + sparks->Position.y,
				x * camera.a.z + y * camera.b.z + sparks->Position.z);
			texCoord++;
			position++;
		}
		vglEnd();
		sparks++;
	}
}

// 0x00577DD0
void fxMeshCard::DrawShadows(const asSparkPos *sparks, int count)
{
	while (count--) {
		if (sparks->Flags & asBirthRule::FLAG_SHADOW && sparks->Position.y - sparks->Height > 0.01f) {
			int frame = sparks->TexFrame;
			int rotation = sparks->Rotation;
			float radius = sparks->Radius;
			const Vector2 *position = &Positions[(rotation & (Rotations - 1)) * MaxVertices];
			const Vector2 *texCoord = &TexCoords[frame * MaxVertices];
			// Byte 0 is passed as red. By the comment in the header it is blue: one of the two is wrong.
			vglColor(PackColor((sparks->Color & 0xff) >> 1, sparks->Colors[1] >> 1, sparks->Colors[2] >> 1, sparks->Colors[3]));
			vglBegin(gfxTriangleFan, VertexCount);
			for (int i = 0; i < VertexCount; i++) {
				vglTexCoord2f(texCoord->x, texCoord->y);
				float x = radius * position->x;
				float y = radius * position->y;
				vglVertex3f(x + y * 0.0f + sparks->Position.x, x * 0.0f + y * 0.0f + sparks->Height, sparks->Position.z + (x * 0.0f + y));
				texCoord++;
				position++;
			}
			vglEnd();
		}
		sparks++;
	}
}

// 0x00577F30
fxParticlesMgr::fxParticlesMgr(int size)
{
	List = NEW fxParticles *[size];
	Size = (unsigned short)size;
	Count = 0;
	Instance = this;
}

// 0x00577F70
fxParticlesMgr::~fxParticlesMgr()
{
	delete List;
	Instance = 0;
}

void fxParticlesMgr::Add(fxParticles *particles)
{
	List[Count++] = particles;
}

// 0x00577F90
void fxParticlesMgr::Remove(fxParticles *particles)
{
	bool found = false;
	for (int i = 0; i < Count; i++) {
		if (found)
			List[i - 1] = List[i];
		if (List[i] == particles)
			found = true;
	}
	if (found && Count > 0)
		Count--;
}

// 0x00577FE0
void fxParticlesMgr::Cull(int drawMask)
{
	gfxRenderState::SetZWriteEnable(false);
	for (int i = 0; i < Count; i++)
		if (List[i]->DrawMask & drawMask)
			List[i]->Cull();
	gfxRenderState::SetZWriteEnable(true);
}

// 0x00578030
void fxParticlesMgr::Update()
{
	for (int i = 0; i < Count; i++)
		List[i]->Update();
}

// 0x00578060
fxParticles::fxParticles()
{
	MaxSparks = 0;
	Sparks = 0;
	Positions = 0;
	Texture = 0;
	Unknown54 = 0;
	SpewCount = 0.0f;
	BirthRule = 0;
	Wind.Zero();
	Unknown6C = 0;
	Unknown70 = -9.8f;
	Intensity = 1.0f;
	Lighting = true;
	DrawMask = -1;
	CullCenter.Zero();
	CullRadius = 0.0f;
	BlendSet = 0;
	Reset();
	if (fxParticlesMgr::GetInstance())
		fxParticlesMgr::GetInstance()->Add(this);
	NearDistance = 50.0f;
	FarDistance = 1000.0f;
	NearDetail = 1.0f;
	FarDetail = 1.0f;
	CameraCount = 0;
}

// 0x00578110
fxParticles::~fxParticles()
{
	if (Sparks)
		delete Sparks;
	if (Positions)
		delete Positions;
	if (Texture)
		Texture->Release();
	if (fxParticlesMgr::GetInstance())
		fxParticlesMgr::GetInstance()->Remove(this);
}

// 0x00578180
void fxParticles::Init(int count, int columns, int rows, int vertexCount, const fxMeshCardVertex *vertices)
{
	Sparks = NEW asSparkInfo[count];
	Positions = NEW asSparkPos[count];
	MaxSparks = count;
	MeshCard.Init(vertexCount, vertices, 256, columns, rows);
}

// 0x005781F0
void fxParticles::SetTexture(gfxTexture *texture, bool addRef)
{
	if (Texture)
		Texture->Release();
	Texture = texture;
	if (texture && addRef)
		texture->AddRef();
}


// 0x00578230
void fxParticles::Update()
{
	float seconds = datTimeManager::GetSeconds();
	float frames = seconds * 60.0f;
	Time += seconds;

	asBirthRule *rule = BirthRule;
	if (rule && (Time < rule->SpewTimeLimit || rule->SpewTimeLimit == 0.0f)) {
		float spew = (GetDetail(rule->Position) * rule->SpewRate) * seconds + SpewCount;
		int count = (int)spew;
		SpewCount = spew - count;
		if (spew >= 1.0f)
			Blast(count, 0);
	}

	int i = 0;
	while (i < SparkCount) {
		asSparkInfo *info = &Sparks[i];
		asSparkPos *pos = &Positions[i];
		info->Life -= seconds;
		if (info->Life <= 0.0f || Positions[i].Position.y < -50.0f || !pos->Colors[3]) {
			SparkCount--;
			Sparks[i] = Sparks[SparkCount];
			Positions[i] = Positions[SparkCount];
			continue;
		}

		Vector3 velocity;
		velocity.Add(info->Velocity, Wind);
		Vector3 force;
		force.Scale(velocity, -(sqrtf((velocity.x * velocity.x + velocity.z * velocity.z) + velocity.y * velocity.y) * info->Drag));
		force.y += info->Gravity;
		info->Velocity.AddScaled(force, seconds);
		Positions[i].Position.AddScaled(info->Velocity, seconds);

		short alpha = info->Color[3];
		if (info->DAlpha && alpha > 0) {
			int change = (int)(info->DAlpha * frames);
			if (alpha + change < 0)
				info->Color[3] = 0;
			else
				info->Color[3] += change;
		}
		Positions[i].Color = PackColor(info->Color[0], info->Color[1], info->Color[2], info->Color[3]);
		Positions[i].Rotation += (int)(info->DRotation * frames);
		Positions[i].Radius += info->DRadius * frames;

		if (pos->Flags & asBirthRule::FLAG_STICK && Positions[i].Position.y < pos->Height) {
			Positions[i].Position.y = pos->Height;
			info->Gravity = 0.0f;
			info->Velocity.Zero();
			info->Life = 0.0f;
		} else if (pos->Flags & asBirthRule::FLAG_BOUNCE && pos->Radius + pos->Height > Positions[i].Position.y) {
			Positions[i].Position.y = pos->Height;
			if (info->Velocity.y < 0.0f) {
				float damp = info->Damp;
				info->Velocity.x *= damp;
				info->Velocity.y = -(info->Velocity.y * damp);
				info->Velocity.z *= damp;
			}
		}

		if (pos->Flags & asBirthRule::FLAG_ANIMATE) {
			int first = info->TexFrameStart;
			int last = info->TexFrameEnd;
			if (first < last)
				Positions[i].TexFrame = (char)(first + (Positions[i].TexFrame - first + 1) % (last - first));
		}
		i++;
	}

	if (CullRadius > 0.0001f && VisibleFrames > 0)
		VisibleFrames--;
}

// 0x00578580
void fxParticles::Cull()
{
	bool lighting = false;
	if (!Lighting) {
		lighting = gfxRenderState::GetLighting();
		gfxRenderState::SetLighting(false);
	}

	if (CullRadius > 0.0001f && !gfxPipeline::m_Viewport->IsSphereVisible(CullCenter.x, CullCenter.y, CullCenter.z, CullRadius, 0))
		return;

	VisibleFrames = 30;
	if (SparkCount > 0) {
		if (!Texture) {
			Errorf("fxParticles::Cull: Null texture");
			return;
		}
		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		gfxRenderState::SetBlendSet((gfxBlendSet)BlendSet, 128);
		vglBindTexture(Texture);
		MeshCard.DrawShadows(Positions, SparkCount);
		MeshCard.Draw(Positions, SparkCount);
		vglColor(0xFFFFFFFF);
		gfxRenderState::SetBlendSet(blendSet, 128);
		if (!Lighting)
			gfxRenderState::SetLighting(lighting);
	}
}
