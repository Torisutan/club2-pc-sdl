// The file is edgemodel.c; the names of the class and Create are in the exe. The other names are ours.
#ifndef GFX_EDGEMODEL_H
#define GFX_EDGEMODEL_H

#include "vector/matrix34.h"
#include "vector/vector3.h"

class datBaseTokenizer;
class gfxModel;
class Stream;

// A model without shaders for what uses only its shape.
class gfxPlainModel {
public:
	gfxPlainModel();                                     // 0x005E26A0, the linker merged it with others
	~gfxPlainModel();

	bool Load(const char *name);

	gfxModel *Model;
};

// Where the light of a shadow comes from.
struct gfxShadowLight {
	Vector3 Position;                                    // +0x00, the direction if Directional
	Vector3 Unknown0c;
	float Unknown18;
	int Directional;                                     // +0x1C
};

// A part of a model for shadow volumes. No more than MaxVertices vertices or triangles.
class gfxEdgePacket {
public:
	enum { MaxVertices = 1000 };

	struct Vertex {
		Vertex() { Position.Zero(); Bone = 0; }

		Vector3 Position;
		int Bone;                                        // +0x0C
	};
	struct Triangle {
		Triangle() { Vertex0 = Vertex1 = Vertex2 = -1; Unique = 1; }

		short Vertex0, Vertex1, Vertex2;
		short Unique;                                    // +0x06, 0 if another packet has it too
	};
	struct Edge {
		Edge() { Vertex0 = Vertex1 = -1; Triangle0 = Triangle1 = -1; }

		short Vertex0, Vertex1;
		short Triangle0, Triangle1;                      // +0x04, Triangle1 is -1 if there is only one
	};

	gfxEdgePacket();
	~gfxEdgePacket();
	gfxEdgePacket &operator=(const gfxEdgePacket &packet);

	void GetNormals(const Vector3 *vertices, Vector3 *normals) const;
	void GetVertices(const Matrix34 *bones, Vector3 *vertices) const;

	// Draws what is between the model and its shadow at that distance. The colors are those of the sides that face the camera
	// and of the others.
	void DrawVolume(const gfxShadowLight *light, float distance, const Matrix34 *bones, unsigned int frontColor, unsigned int backColor,
		unsigned int frontCapColor, unsigned int backCapColor, bool drawNearCap, const Vector3 *vertices, const Vector3 *normals,
		bool drawCaps, bool drawFront, bool drawBack);

	int VertexCount;                                     // +0x00
	int TriangleCount;                                   // +0x04
	int EdgeCount;                                       // +0x08
	int Unknown0c;                                       // +0x0C
	Vertex *Vertices;                                    // +0x10
	Triangle *Triangles;                                 // +0x14
	Edge *Edges;                                         // +0x18
	int Unknown1c;                                       // +0x1C
};

class gfxEdgeModel {
public:
	gfxEdgeModel() { Packets = 0; PacketCount = 0; }
	~gfxEdgeModel() { delete[] Packets; }

	static gfxEdgeModel *Create(const char *name);
	static gfxEdgeModel *Create(Stream *stream, const char *name);

	// The shadow volumes of all models go into the stencil buffer, then DrawShadows darkens the screen where they are.
	void ClearShadows();
	void DrawShadows(unsigned int color, bool blend);

	// Without stencil the volumes are subtracted from the picture and added.
	void DrawVolume(const gfxShadowLight *light, float distance, int boneCount, const Matrix34 *bones, unsigned int frontColor,
		unsigned int backColor, unsigned int frontCapColor, unsigned int backCapColor, bool drawCaps, bool stencil);

private:
	void Read(datBaseTokenizer &t);

	bool Optimized;                                      // +0x00
	gfxEdgePacket *Packets;                              // +0x04
	int PacketCount;                                     // +0x08
	char Name[40];                                       // +0x0C
};

#endif
