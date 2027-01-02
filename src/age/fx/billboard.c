#include "fx/billboard.h"
#include "gfx/vgl.h"
#include "gfx/rstate.h"
#include "vector/matrix34.h"


// A part of a texture. Our name.
struct fxTile {
	float Left, Top, Right, Bottom;
};

static const float TileInset = 1.0f / 128.0f;            // so that no texels of the next tile are seen
#define TILE(x, y, count) { (x + TileInset) * (1.0f / count), (y + TileInset) * (1.0f / count), \
	(x + 1 - TileInset) * (1.0f / count), (y + 1 - TileInset) * (1.0f / count) }

static fxTile Tiles1[1] = { { 0.0f, 0.0f, 1.0f, 1.0f } };
static fxTile Tiles2[2 * 2] = {
	TILE(0, 0, 2), TILE(1, 0, 2),
	TILE(0, 1, 2), TILE(1, 1, 2),
};
static fxTile Tiles3[3 * 3] = {
	TILE(0, 0, 3), TILE(1, 0, 3), TILE(2, 0, 3),
	TILE(0, 1, 3), TILE(1, 1, 3), TILE(2, 1, 3),
	TILE(0, 2, 3), TILE(1, 2, 3), TILE(2, 2, 3),
};
static fxTile Tiles4[4 * 4] = {
	TILE(0, 0, 4), TILE(1, 0, 4), TILE(2, 0, 4), TILE(3, 0, 4),
	TILE(0, 1, 4), TILE(1, 1, 4), TILE(2, 1, 4), TILE(3, 1, 4),
	TILE(0, 2, 4), TILE(1, 2, 4), TILE(2, 2, 4), TILE(3, 2, 4),
	TILE(0, 3, 4), TILE(1, 3, 4), TILE(2, 3, 4), TILE(3, 3, 4),
};
static fxTile Tiles5[5 * 5] = {
	TILE(0, 0, 5), TILE(1, 0, 5), TILE(2, 0, 5), TILE(3, 0, 5), TILE(4, 0, 5),
	TILE(0, 1, 5), TILE(1, 1, 5), TILE(2, 1, 5), TILE(3, 1, 5), TILE(4, 1, 5),
	TILE(0, 2, 5), TILE(1, 2, 5), TILE(2, 2, 5), TILE(3, 2, 5), TILE(4, 2, 5),
	TILE(0, 3, 5), TILE(1, 3, 5), TILE(2, 3, 5), TILE(3, 3, 5), TILE(4, 3, 5),
	TILE(0, 4, 5), TILE(1, 4, 5), TILE(2, 4, 5), TILE(3, 4, 5), TILE(4, 4, 5),
};
static fxTile Tiles6[6 * 6] = {
	TILE(0, 0, 6), TILE(1, 0, 6), TILE(2, 0, 6), TILE(3, 0, 6), TILE(4, 0, 6), TILE(5, 0, 6),
	TILE(0, 1, 6), TILE(1, 1, 6), TILE(2, 1, 6), TILE(3, 1, 6), TILE(4, 1, 6), TILE(5, 1, 6),
	TILE(0, 2, 6), TILE(1, 2, 6), TILE(2, 2, 6), TILE(3, 2, 6), TILE(4, 2, 6), TILE(5, 2, 6),
	TILE(0, 3, 6), TILE(1, 3, 6), TILE(2, 3, 6), TILE(3, 3, 6), TILE(4, 3, 6), TILE(5, 3, 6),
	TILE(0, 4, 6), TILE(1, 4, 6), TILE(2, 4, 6), TILE(3, 4, 6), TILE(4, 4, 6), TILE(5, 4, 6),
	TILE(0, 5, 6), TILE(1, 5, 6), TILE(2, 5, 6), TILE(3, 5, 6), TILE(4, 5, 6), TILE(5, 5, 6),
};
static fxTile Tiles7[7 * 7] = {
	TILE(0, 0, 7), TILE(1, 0, 7), TILE(2, 0, 7), TILE(3, 0, 7), TILE(4, 0, 7), TILE(5, 0, 7), TILE(6, 0, 7),
	TILE(0, 1, 7), TILE(1, 1, 7), TILE(2, 1, 7), TILE(3, 1, 7), TILE(4, 1, 7), TILE(5, 1, 7), TILE(6, 1, 7),
	TILE(0, 2, 7), TILE(1, 2, 7), TILE(2, 2, 7), TILE(3, 2, 7), TILE(4, 2, 7), TILE(5, 2, 7), TILE(6, 2, 7),
	TILE(0, 3, 7), TILE(1, 3, 7), TILE(2, 3, 7), TILE(3, 3, 7), TILE(4, 3, 7), TILE(5, 3, 7), TILE(6, 3, 7),
	TILE(0, 4, 7), TILE(1, 4, 7), TILE(2, 4, 7), TILE(3, 4, 7), TILE(4, 4, 7), TILE(5, 4, 7), TILE(6, 4, 7),
	TILE(0, 5, 7), TILE(1, 5, 7), TILE(2, 5, 7), TILE(3, 5, 7), TILE(4, 5, 7), TILE(5, 5, 7), TILE(6, 5, 7),
	TILE(0, 6, 7), TILE(1, 6, 7), TILE(2, 6, 7), TILE(3, 6, 7), TILE(4, 6, 7), TILE(5, 6, 7), TILE(6, 6, 7),
};
static fxTile Tiles8[8 * 8] = {
	TILE(0, 0, 8), TILE(1, 0, 8), TILE(2, 0, 8), TILE(3, 0, 8), TILE(4, 0, 8), TILE(5, 0, 8), TILE(6, 0, 8), TILE(7, 0, 8),
	TILE(0, 1, 8), TILE(1, 1, 8), TILE(2, 1, 8), TILE(3, 1, 8), TILE(4, 1, 8), TILE(5, 1, 8), TILE(6, 1, 8), TILE(7, 1, 8),
	TILE(0, 2, 8), TILE(1, 2, 8), TILE(2, 2, 8), TILE(3, 2, 8), TILE(4, 2, 8), TILE(5, 2, 8), TILE(6, 2, 8), TILE(7, 2, 8),
	TILE(0, 3, 8), TILE(1, 3, 8), TILE(2, 3, 8), TILE(3, 3, 8), TILE(4, 3, 8), TILE(5, 3, 8), TILE(6, 3, 8), TILE(7, 3, 8),
	TILE(0, 4, 8), TILE(1, 4, 8), TILE(2, 4, 8), TILE(3, 4, 8), TILE(4, 4, 8), TILE(5, 4, 8), TILE(6, 4, 8), TILE(7, 4, 8),
	TILE(0, 5, 8), TILE(1, 5, 8), TILE(2, 5, 8), TILE(3, 5, 8), TILE(4, 5, 8), TILE(5, 5, 8), TILE(6, 5, 8), TILE(7, 5, 8),
	TILE(0, 6, 8), TILE(1, 6, 8), TILE(2, 6, 8), TILE(3, 6, 8), TILE(4, 6, 8), TILE(5, 6, 8), TILE(6, 6, 8), TILE(7, 6, 8),
	TILE(0, 7, 8), TILE(1, 7, 8), TILE(2, 7, 8), TILE(3, 7, 8), TILE(4, 7, 8), TILE(5, 7, 8), TILE(6, 7, 8), TILE(7, 7, 8),
};
#undef TILE

static fxTile *TileTables[] = { 0, Tiles1, Tiles2, Tiles3, Tiles4, Tiles5, Tiles6, Tiles7, Tiles8 };
static fxTile *CurrentTiles = Tiles1;


static Vector4 CameraForward;

static Vector3 CameraUp;

struct fxTurnedAxes {
	Vector3 Right;
	Vector3 Up;
};

enum { TurnCount = 128 };

static fxTurnedAxes TurnedAxes[TurnCount];

static Vector3 CameraRight;

// 0x0057BCA0
void fxUpdateBillboardAxes()
{
	const Matrix44 &camera = gfxRenderState::GetCamera();
	CameraRight.Set(camera.a.x, camera.a.y, camera.a.z);
	CameraUp.Set(camera.b.x, camera.b.y, camera.b.z);
	CameraForward.Set(camera.c);

	for (int i = 0; i < TurnCount; i++) {
		float angle = i / (float)TurnCount;
		angle *= 2.0f * PI;
		Unrounded c = cos(angle);
		float s = (float)sin(angle);
		float t = OneMinusCos(angle);
		Matrix34 turn;
		turn.a.x = (float)(CameraForward.x * CameraForward.x * t + c);
		turn.b.y = (float)(CameraForward.y * CameraForward.y * t + c);
		turn.c.z = (float)(CameraForward.z * CameraForward.z * t + c);
		turn.a.y = CameraForward.x * CameraForward.y * t + CameraForward.z * s;
		turn.b.x = CameraForward.x * CameraForward.y * t - CameraForward.z * s;
		turn.a.z = CameraForward.x * CameraForward.z * t - CameraForward.y * s;
		turn.c.x = CameraForward.x * CameraForward.z * t + CameraForward.y * s;
		turn.b.z = CameraForward.y * CameraForward.z * t + CameraForward.x * s;
		turn.c.y = CameraForward.y * CameraForward.z * t - CameraForward.x * s;
		TurnedAxes[i].Right.Set((CameraRight.y * turn.b.x + CameraRight.z * turn.c.x) + CameraRight.x * turn.a.x,
			(CameraRight.x * turn.a.y + CameraRight.z * turn.c.y) + CameraRight.y * turn.b.y,
			(CameraRight.x * turn.a.z + CameraRight.y * turn.b.z) + CameraRight.z * turn.c.z);
		TurnedAxes[i].Up.Set((CameraUp.y * turn.b.x + CameraUp.z * turn.c.x) + CameraUp.x * turn.a.x,
			(CameraUp.y * turn.b.y + CameraUp.z * turn.c.y) + CameraUp.x * turn.a.y,
			(CameraUp.y * turn.b.z + CameraUp.z * turn.c.z) + CameraUp.x * turn.a.z);
	}
}

// 0x0057BF20
void fxBeginBillboards(int count)
{
	vglBegin(gfxTriangles, count * 6);
}

// Rounds a value that is not too large for a short: after the addition the last bits of the float are the whole number.
// 0x0057BF40
int fxRoundToShort(float value)
{
	value += 12582912.0f;
	return *(short *)&value;
}


static inline void Vertex(float x, float y, float z, unsigned int color, const float &s, const float &t)
{
	vglBufferVertex *vertex = vglCurrentVertex;
	vertex->x = x;
	vertex->y = y;
	vertex->z = z;
	vertex->Color = color;
	vertex->s = s;
	vertex->t = t;
	vglCurrentVertex++;
}

// 0x0057BF60
void fxDrawBillboard(int tile, float angle, float x, float y, float z, float width, float height, unsigned int color)
{
	const fxTile &part = CurrentTiles[tile];
	float rightX, rightY, rightZ, upX, upY, upZ;
	if (angle != 0.0f) {
		angle *= 1.0f / (2.0f * PI);
		angle = angle * TurnCount + 12582912.0f;
		int turn = *(int *)&angle & (TurnCount - 1);
		while (turn < 0)
			turn = TurnCount - turn;
		rightX = TurnedAxes[turn].Right.x * width;
		rightY = TurnedAxes[turn].Right.y * width;
		rightZ = TurnedAxes[turn].Right.z * width;
		upX = TurnedAxes[turn].Up.x * height;
		upY = TurnedAxes[turn].Up.y * height;
		upZ = TurnedAxes[turn].Up.z * height;
	} else {
		rightX = CameraRight.x * width;
		rightY = CameraRight.y * width;
		rightZ = CameraRight.z * width;
		upX = CameraUp.x * height;
		upY = CameraUp.y * height;
		upZ = CameraUp.z * height;
	}

	float x0 = x - rightX - upX;
	float y0 = y - rightY - upY;
	float z0 = z - rightZ - upZ;
	float x1 = x + rightX + upX;
	float y1 = y + rightY + upY;
	float z1 = z + rightZ + upZ;
	Vertex(x0, y0, z0, color, part.Left, part.Top);
	Vertex(x + rightX - upX, y + rightY - upY, z + rightZ - upZ, color, part.Right, part.Top);
	Vertex(x1, y1, z1, color, part.Right, part.Bottom);
	Vertex(x0, y0, z0, color, part.Left, part.Top);
	Vertex(x1, y1, z1, color, part.Right, part.Bottom);
	Vertex(x - rightX + upX, y - rightY + upY, z - rightZ + upZ, color, part.Left, part.Bottom);
}

// 0x0057C1F0
void fxEndBillboards()
{
	vglEnd();
}

// 0x0057C200
void fxSetBillboardColumns(int columns)
{
	CurrentTiles = TileTables[columns];
}
