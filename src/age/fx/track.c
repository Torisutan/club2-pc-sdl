#include "fx/track.h"
#include "core/new.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "vector/matrix44.h"


int MaxDrawnVertices = 1024;
static const char *TextureNames[lvlTrackTypeCount] = { "None", "tire_track" };
static gfxTexture *Textures[lvlTrackTypeCount];

lvlTrackManagerList *lvlTrackManagerList::Instance;

// 0x005786A0
void lvlLoadTrackTextures()
{
	Textures[lvlTrackTire] = gfxGetTexture(TextureNames[lvlTrackTire], true, false);
	Textures[lvlTrackNone] = 0;
}

// 0x005786D0
void lvlFreeTrackTextures()
{
	gfxReleaseTexture(Textures[lvlTrackTire]);
}

// 0x005786E0
void lvlTrackManager::SetWheelWidth(float width)
{
	HalfWheelWidth = width * 1.2f;
	OneDivWheelWidth = 1.0f / width;
}

// 0x00578700
void lvlTrackManager::Reset()
{
	Tail = 0;
	Head = 0;
	Type = lvlTrackNone;
	Starting = false;
}

// 0x00578710
void lvlTrackManager::AddVertex(lvlTrackType type, float texCoord, const Vector3 &left, const Vector3 &right)
{
	int next = (Head + 1) & Mask;
	if (next == Tail) {
		Tail = (Tail + 1) & Mask;
		// Do not leave a single vertex of a track.
		int after = (Tail + 1) & Mask;
		if (Vertices[after].TexCoord == 0.0f)
			Tail = after;
	}

	lvlTrackVertex *vertex = &Vertices[Head];
	Head = next;
	vertex->Texture = Textures[type];
	vertex->TexCoord = texCoord;
	vertex->Left = left;
	vertex->Right = right;
}


// 0x005787A0
void lvlTrackManager::Update(const Vector3 &position, const Vector3 &normal, lvlTrackType type)
{
	if (type == lvlTrackNone) {
		Starting = false;
		Continued = false;
		Type = lvlTrackNone;
		return;
	}

	if (Type == lvlTrackNone && !Starting) {
		Starting = true;
		Continued = false;
		LastPosition = position;
		SegmentCount = 0;
		return;
	}

	Vector3 direction;
	direction.Subtract(position, LastPosition);
	float distance = sqrtf(direction.x * direction.x + direction.z * direction.z + direction.y * direction.y);
	if (distance < 0.33f)
		return;

	direction.InvScale(distance);
	Vector3 side;
	side.Cross(direction, normal);
	Vector3 left, right;
	left.AddScaled(position, side, -HalfWheelWidth);
	right.AddScaled(position, side, HalfWheelWidth);

	if (Starting) {
		Direction = direction;
		if (!Continued) {
			StartLeft.AddScaled(LastPosition, side, -HalfWheelWidth);
			StartRight.AddScaled(LastPosition, side, HalfWheelWidth);
		}
		AddVertex(type, 0.0f, StartLeft, StartRight);
		Starting = false;
		Type = type;
		AddVertex(type, distance * OneDivWheelWidth, left, right);
		SegmentCount = 2;
		LastPosition = position;
		return;
	}

	float texCoord = distance * OneDivWheelWidth;
	if (!(Direction.Dot(direction) < 0.99f) && !(distance > 2.0f) && Type == type) {
		// Still straight: move the last vertex.
		lvlTrackVertex *vertex = &Vertices[(Head - 1) & Mask];
		vertex->TexCoord = texCoord;
		vertex->Left = left;
		vertex->Right = right;
		return;
	}

	AddVertex(type, texCoord, left, right);
	LastPosition = position;
	if (++SegmentCount >= MaxSegments - 1) {
		Starting = true;
		Continued = true;
		StartLeft = left;
		StartRight = right;
		SegmentCount = 0;
	}
}

// 0x00578AD0
float lvlTrackManager::DrawStrip(int index, int count, float fade, float step)
{
	vglBegin(gfxTriangleStrip, count * 2);
	int mask = Mask;
	int last = index + count - 1;
	for (int i = 0; i < count; i++) {
		unsigned int color = (int)((1.0f - fade * fade) * 255.0f) << 24 | 0xFFFFFF;
		fade += step;
		if (fade > 1.0f)
			fade = 1.0f;
		const lvlTrackVertex &vertex = Vertices[(last - i) & mask];
		vglBufferVertex *left = vglCurrentVertex;
		left->x = vertex.Left.x;
		left->y = vertex.Left.y;
		left->z = vertex.Left.z;
		left->Color = color;
		left->s = 0.0f;
		left->t = vertex.TexCoord;
		vglCurrentVertex++;
		vglBufferVertex *right = vglCurrentVertex;
		right->x = vertex.Right.x;
		right->y = vertex.Right.y;
		right->z = vertex.Right.z;
		right->Color = color;
		right->s = 1.0f;
		right->t = vertex.TexCoord;
		vglCurrentVertex++;
	}
	vglEnd();
	return fade;
}

// 0x00578EF0
void lvlTrackManager::Draw()
{
	if (Head == Tail)
		return;

	int size = Mask + 1;
	int count = MaxDrawnVertices;
	int used = (Head - Tail + size) & Mask;
	if (used < count)
		count = used;
	if (count) {
		vglBindTexture(Vertices[Tail].Texture);
		float fade = 0.0f;
		float step = 1.0f / (count - 1);
		int run = 0;
		int last = Head + size - 1;
		int index;
		for (int i = 0; i < count; i++) {
			run++;
			index = (last - i) & Mask;
			if (Vertices[index].TexCoord == 0.0f && run > 1) {
				fade = DrawStrip(index, run, fade, step);
				run = 0;
			}
		}
		if (run > 1)
			DrawStrip(index, run, fade, step);
	}
}

// 0x00578FE0
lvlTrackManagerList::lvlTrackManagerList(int size)
{
#line 429
	List = NEW lvlTrackManager *[size];
	Size = size;
	Count = 0;
	Instance = this;
	MaxDrawnVertices = 1024;
}

// 0x00579030
lvlTrackManagerList::~lvlTrackManagerList()
{
	delete[] List;
	Instance = 0;
}

// 0x00579050
void lvlTrackManagerList::Add(lvlTrackManager *track)
{
	List[Count++] = track;
}

// 0x00577F90
void lvlTrackManagerList::Remove(lvlTrackManager *track)
{
	bool found = false;
	for (int i = 0; i < Count; i++) {
		if (found)
			List[i - 1] = List[i];
		if (List[i] == track)
			found = true;
	}
	if (found && Count > 0)
		Count--;
}

// 0x00579070
void lvlTrackManagerList::Draw()
{
	// The first two are mixed up below, in the original too.
	bool zWrite = gfxRenderState::GetZTestEnable();
	bool zTest = gfxRenderState::GetZWriteEnable();
	gfxCullMode cull = gfxRenderState::GetCull();
	bool lighting = gfxRenderState::GetLighting();
	unsigned char alphaRef = gfxRenderState::GetAlphaRef();

	gfxRenderState::SetAlphaRef(1);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetZTestEnable(true);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetWorld(gfxIdentity);
	gfxRenderState::SetCull(gfxCullNone);

	for (int i = 0; i < Count; i++)
		List[i]->Draw();

	gfxRenderState::SetCull(cull);
	gfxRenderState::SetZWriteEnable(zWrite);
	gfxRenderState::SetZTestEnable(zTest);
	gfxRenderState::SetAlphaRef(alphaRef);
	gfxRenderState::SetLighting(lighting);
}

// 0x00579150
lvlTrackManager::lvlTrackManager()
{
	Mask = 0;
	Vertices = 0;
	if (lvlTrackManagerList::Instance)
		lvlTrackManagerList::Instance->Add(this);
}

// 0x00579180
lvlTrackManager::~lvlTrackManager()
{
	delete[] Vertices;
	if (lvlTrackManagerList::Instance)
		lvlTrackManagerList::Instance->Remove(this);
}

// 0x005791B0
void lvlTrackManager::Init(const Matrix34 &, float wheelWidth, int maxVertices)
{
	HalfWheelWidth = wheelWidth * 1.2f;
	OneDivWheelWidth = 1.0f / wheelWidth;
	if (Vertices)
		delete[] Vertices;
#line 102
	Vertices = NEW lvlTrackVertex[maxVertices];
	for (int i = 0; i < maxVertices; i++) {
		Vertices[i].Left.Set(-1.0f, 0.0f, 0.0f);
		Vertices[i].Right.Set(1.0f, 0.0f, 0.0f);
		Vertices[i].Texture = 0;
		Vertices[i].TexCoord = 0.0f;
	}
	Mask = maxVertices - 1;
	Unknown58 = false;
	Reset();
}
