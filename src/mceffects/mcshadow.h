// The file name is mcshadow.cpp. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_MCSHADOW_H
#define MCEFFECTS_MCSHADOW_H

#include "vector/matrix34.h"

class crSkeleton;

// The shadow of a car and of who rides on it.
class mcCarShadow {
public:
	enum { KIND_CAR, KIND_BIKE };

	mcCarShadow();                                       // 0x0050B960
	~mcCarShadow();                                      // 0x0050B970

	void Init(const Vector3 &size);                      // 0x0050C030
	// Length: that of the shadow volume. Stencil: only for bikes, with their riders.
	void Draw(int, int, int, const Matrix34 &matrix, const Matrix34 &, Vector3 light, float alpha, float length, bool stencil);	// 0x0050C780

	unsigned char Kind;                                  // +0x00
	const crSkeleton *Rider;                             // +0x04
	Vector3 Size;                                        // +0x08, not used

private:
	void DrawVolume(const Matrix34 &matrix, Vector3 light, float, float length, float alpha, bool stencil);	// 0x0050C0D0
};

// The shape of a model without its textures: finds the edges that form its outline from where the camera is.
class mcShadowModel {
public:
	mcShadowModel();                                     // 0x0050B9C0
	~mcShadowModel();                                    // 0x0050C370, calls Free

	// neighbors: also finds which vertices are joined.
	void Load(const char *name, bool neighbors);         // 0x0050C380
	void Free();                                         // 0x0050B9E0
	void FindOutline(const Vector3 &position);           // 0x0050BB30, as seen from there
	void DrawOutline();                                  // 0x0050BA50, with the current color
	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }	// not inlined at 0x00491E60

	struct Triangle {
		int Vertices[3];
		Vector3 Normal;                                  // +0x0C
		int FacesCamera;                                 // +0x18, 0 or 1
	};
	struct Edge {
		int Triangles[2];
		int Vertices[2];                                 // +0x08
		int Sides[2];                                    // +0x10, 0 to 2: which side of each triangle
		bool IsOutline;                                  // +0x18, one of the triangles faces the camera, the other one does not
	};

	struct VertexNeighbors {
		int Vertices[24];
		int Count;                                       // +0x60
	};

	void FindEdges();                                    // 0x0050BD60
	void ComputeNormals();                               // 0x0050BFB0

	int NumVertices;                                     // +0x00
	Vector3 *Vertices;                                   // +0x04
	VertexNeighbors *Neighbors;                          // +0x08, for each vertex, or 0
	int NumTriangles;                                    // +0x0C
	Triangle *Triangles;                                 // +0x10
	int NumEdges;                                        // +0x14
	Edge *Edges;                                         // +0x18
	int NumOutlineEdges;                                 // +0x1C
	int NumFrontTriangles;                               // +0x20
	Matrix34 Matrix;                                     // +0x24
};

#endif
