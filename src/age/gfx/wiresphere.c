// The file name is ours, see wiresphere.h.
#include "gfx/wiresphere.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"



// 0x005FBD90
void DrawWireEllipsoid(const Vector3 &radius, const Matrix34 &matrix, int segments, bool bothWays)
{
	if (segments < 4)
		segments = 4;
	gfxRenderState::SetWorld(matrix);
	float sine;
	int i, j;
	for (i = 1; i < segments >> 1; i++) {
		float angle = i * PI / (segments >> 1);
		float y = (float)cos(angle) * radius.y;
		sine = (float)sin(angle);
		vglBegin(gfxLineStrip, segments + 1);
		for (j = 0; j <= segments; j++) {
			float turn = j * (2.0f * PI) / segments;
			vgl_VERTEX_VCT1((float)cos(turn) * radius.x * sine, y, ((float)sin(turn) * radius.z) * sine);
		}
		vglEnd();
	}
	if (bothWays) {
		for (i = 0; i < segments >> 1; i++) {
			float angle = i * PI / (segments >> 1);
			float x = (float)cos(angle) * radius.x;
			float z = (float)sin(angle) * radius.x;
			vglBegin(gfxLineStrip, segments + 1);
			for (j = 0; j <= segments; j++) {
				float turn = j * (2.0f * PI) / segments;
				sine = (float)sin(turn);
				vgl_VERTEX_VCT1(x * sine, (float)cos(turn) * radius.y, z * sine);
			}
			vglEnd();
		}
	}
}

// 0x005FBF90
void DrawWireSphere(float radius, const Matrix34 &matrix, int segments, bool bothWays)
{
	DrawWireEllipsoid(Vector3(radius, radius, radius), matrix, segments, bothWays);
}

// 0x005FBFD0
void DrawWireSphere(float radius, const Vector3 &center, int segments, bool bothWays)
{
	Matrix34 matrix(M34_IDENTITY);
	matrix.d.Set(center);
	DrawWireSphere(radius, matrix, segments, bothWays);
}
