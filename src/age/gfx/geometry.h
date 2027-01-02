// The file name is geometry.c in the exe. gfxPacket is the class with this place in the Midtown Madness 2 linker map; the other names are ours.
#ifndef GFX_GEOMETRY_H
#define GFX_GEOMETRY_H

#include "vector/vector3.h"

class gfxCPVChannel;

extern int gfxGeometryHeap;                             // 0x006754CC, our name
class datBaseTokenizer;
class gfxModel;
class Matrix34;
class Matrix44;
class Vector2;
class Vector4;
struct IDirect3DIndexBuffer9;
struct IDirect3DVertexBuffer9;

// Triangles that are drawn with one call.
class gfxPacket {
public:
	enum { Last = 1 };

	gfxPacket();
	~gfxPacket();

	int GetPrimitiveCount() const;

	const gfxPacket *GetNext() const;

	// The vertices, from the vertex buffer of gfxModel::Bind.
	void *Lock(const gfxModel *model) const;
	void Unlock() const;
	// Copies a part of a vertex, see gfxGetVertexOffset, to or from data, which comes from Lock.
	void Access(void *data, int vertex, unsigned int part, void *buffer, int size, bool write) const;
	void Read(void *data, void *buffer, int size, int vertex, unsigned int part) const;

	unsigned short Flags;                                // +0x00
	unsigned short Fvf;                                  // +0x02
	unsigned short Stride;                               // +0x04
	unsigned short Type;                                 // +0x06, D3DPRIMITIVETYPE
	unsigned short VertexCount;                          // +0x08
	unsigned short IndexCount;                           // +0x0A
	unsigned short FirstVertex;                          // +0x0C
	unsigned short FirstIndex;                           // +0x0E
	unsigned char *Matrices;                             // +0x10, a count and the numbers of the bones. May be 0
};

// For the PlayStation 2: a vertex and one of the bones that move it. Our names.
struct gfxBoneWeight {
	Vector3 Offset;                                      // +0x00
	float Weight;                                        // +0x0C
	int Vertex;                                          // +0x10
	int Matrix;                                          // +0x14, in the matrices of the packet
};

// The part of a model that has one shader.
class gfxGeometry {
public:
	~gfxGeometry();

	// Reads the packets of a part of a model. version: of a binary file, 0 for text. Each of the lists may be 0. blendCount: how many bones a
	// vertex can have, 0 if it has none.
	static gfxGeometry *Create(datBaseTokenizer &t, int version, bool noColors, bool, int packetCount, const Vector3 *positions, const Vector3 *normals,
		const unsigned int *colors, const Vector2 *tex1s, const Vector2 *tex2s, int blendCount, const Vector4 *sphere, int);	// 0x005F8F90, our name

	// Between these two come packetCount calls of Add. sphere and the weights are only for the PlayStation 2 and may be 0.
	void Begin(int packetCount, const Vector4 *sphere);
	void Add(int packet, unsigned int fvf, const void *vertices, unsigned short vertexCount, const unsigned short *indices, unsigned short indexCount,
		int matrixCount, const unsigned char *matrices, bool strip, bool sphere, int weightCount, const gfxBoneWeight *weights);
	void End();

	// Makes the buffers for all that was added since the last call.
	static void CreateBuffers(bool programmed, bool dynamic, IDirect3DVertexBuffer9 **vertexBuffer, IDirect3DIndexBuffer9 **indexBuffer,
		unsigned short *fvf, unsigned short *stride);

	void Draw() const;
	const gfxCPVChannel *Draw(const gfxCPVChannel *cpv) const;
	void DrawSkinned(const Matrix34 *matrices) const;
	void DrawSkinned(const Matrix44 *matrices) const;

	const gfxPacket *GetFirstPacket() const;             // 0x005D82A0, merged by LINK with others

	void ReadVertex(void *buffer, int size, int vertex, unsigned int part, const gfxModel *model) const;

	unsigned short PacketCount;                          // +0x00
	unsigned short VertexCount;                          // +0x02
	int Unknown04;
	gfxPacket *Packets;                                  // +0x08

private:
	void AddPacket(int packet, unsigned int fvf, const void *vertices, unsigned short vertexCount, const unsigned short *indices, unsigned short indexCount,
		int matrixCount, const unsigned char *matrices, bool strip);
	void AddPs2Packet(int packet, unsigned int fvf, const void *vertices, const unsigned short *indices, unsigned short indexCount,
		int matrixCount, const unsigned char *matrices, bool strip, bool sphere, int weightCount, const gfxBoneWeight *weights);
	void AllocatePackets(int count);
	void BeginPs2(int size, const Vector4 *sphere);
	gfxPacket *EndPackets();
};

// The buffers of the current model.
extern IDirect3DVertexBuffer9 *gfxModelVertexBuffer;		// 0x0085B1AC
extern IDirect3DIndexBuffer9 *gfxModelIndexBuffer;		// 0x0085B1C8
extern int gfxModelBufferCount;							// 0x0085B1C4

#endif
