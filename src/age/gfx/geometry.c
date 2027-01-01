// For the names see geometry.h. The exe can still make the display lists of the PlayStation 2: they go to a file.
#include "gfx/geometry.h"
#include "gfx/cpv.h"
#include "gfx/dx9pipe.h"
#include "gfx/fvf.h"
#include "gfx/rstate.h"
#include "core/new.h"
#include "data/stream.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include <string.h>
#include "data/tokenizer.h"
#include "vector/vector2.h"
#include "vector/vector3.h"
#include "vector/vector4.h"


// A copy of the vertices and indices of a packet, until the buffers are made.
struct PacketData {
	PacketData(const void *vertices, int size, const unsigned short *indices, int indexCount, PacketData *next);
	~PacketData() { delete[] Indices; delete[] Vertices; }

	char *Vertices;
	int Size;                                            // bytes
	unsigned short *Indices;
	int IndexCount;
	PacketData *Next;
};

// How AddPs2Packet stores the vertices. Our names.
int Ps2TexCoordBits = 16;                                // 0x006754C8
int gfxGeometryHeap = 8;                                 // 0x006754CC
int Ps2NormalBits = 8;
int Ps2PositionBits = 32;                                // 0x006754D4
int Ps2PositionFraction = 10;
int Ps2BoneCount;                                        // 0x0085B1CC

IDirect3DVertexBuffer9 *gfxModelVertexBuffer;
int Ps2Size;                                             // not static: AddPs2Packet does not move its loads over calls
static int *Ps2Write;
static int TotalVertices;
static int TotalIndices;
static Stream *Ps2File;
int gfxModelBufferCount;
IDirect3DIndexBuffer9 *gfxModelIndexBuffer;
static unsigned int CurrentFvf;
static PacketData *FirstData;
static int *Ps2Start;
static bool WritePs2;
static int *Ps2Sphere;
IDirect3DVertexBuffer9 *gfxCpvBuffer;
static int CpvBufferSize;
int gfxCpvBufferUsed;

inline int gfxPacket::GetPrimitiveCount() const
{
	return Type == D3DPT_TRIANGLESTRIP ? IndexCount - 2 : IndexCount / 3;
}

// 0x005F7720
void gfxGeometry::Draw() const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
}

// 0x005F77A0
const gfxCPVChannel *gfxGeometry::Draw(const gfxCPVChannel *cpv) const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
	return cpv;
}

// 0x005F7820
void gfxGeometry::DrawSkinned(const Matrix34 *matrices) const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		int count = packet.Matrices[0];
		lpD3DDevice->SetVertexShaderConstantF(4, &gfxRenderState::GetCompositeTranspose().a.x, 4);
		for (int j = 0; j < count; j++) {
			Matrix44 matrix;
			matrix.FromMatrix34(matrices[packet.Matrices[j + 1]]);
			matrix.Transpose();
			lpD3DDevice->SetVertexShaderConstantF(16 + j * 3, &matrix.a.x, 3);
		}
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
}


// 0x005F7950
static unsigned short PackColor5551(unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	return (((alpha & ~0x7f) << 1 | blue & ~7) << 5 | green & ~7) << 2 | red >> 3;
}

// 0x005F7980
void gfxGeometry::BeginPs2(int size, const Vector4 *sphere)
{
	EnterStringHeap();
	Ps2Size = size * 2048;
#line 515
	Ps2Write = Ps2Start = NEW int[Ps2Size];
	LeaveStringHeap();
	*Ps2Write++ = 0;
	*Ps2Write++ = 0;
	if (sphere) {
		*Ps2Write++ = 0x6C010029;
		*(float *)Ps2Write++ = sphere->x;
		*(float *)Ps2Write++ = sphere->y;
		*(float *)Ps2Write++ = sphere->z;
		*(float *)Ps2Write++ = sphere->w;
		*Ps2Write++ = 0x14000002;
		Ps2Sphere = Ps2Start + 3;
	}
	else {
		*Ps2Write++ = 0;
		*Ps2Write++ = 0x14000002;
		Ps2Sphere = 0;
	}
}

// 0x005F7A50
PacketData::PacketData(const void *vertices, int size, const unsigned short *indices, int indexCount, PacketData *next)
#line 573
	: Vertices(NEW char[size]), Size(size), Indices(NEW unsigned short[indexCount]), IndexCount(indexCount), Next(next)
{
	memcpy(Vertices, vertices, size);
	memcpy(Indices, indices, indexCount * sizeof(unsigned short));
}

// 0x005F7AD0
void gfxGeometry::AddPacket(int packet, unsigned int fvf, const void *vertices, unsigned short vertexCount, const unsigned short *indices,
	unsigned short indexCount, int matrixCount, const unsigned char *matrices, bool strip)
{
	int stride = gfxGetVertexSize(fvf);
	VertexCount += vertexCount;
	gfxPacket &p = Packets[packet];
	p.IndexCount = indexCount;
	p.VertexCount = vertexCount;
	p.Type = strip ? D3DPT_TRIANGLESTRIP : D3DPT_TRIANGLELIST;
	p.Fvf = fvf;
	p.Stride = stride;
	p.Flags = 0;
	if (matrixCount) {
#line 737
		p.Matrices = NEW unsigned char[matrixCount + 1];
		p.Matrices[0] = matrixCount;
		for (int i = 0; i < matrixCount; i++)
			p.Matrices[i + 1] = matrices[i];
	}
	else
		p.Matrices = 0;
#line 745
	FirstData = NEW PacketData(vertices, vertexCount * stride, indices, indexCount, FirstData);
	p.FirstVertex = TotalVertices;
	p.FirstIndex = TotalIndices;
	TotalVertices += vertexCount;
	CurrentFvf = fvf;
	TotalIndices += indexCount;
}


extern int Ps2TexCoordBits;

extern int gfxGeometryHeap;

extern int Ps2NormalBits;

extern int Ps2BoneCount;

extern int Ps2PositionBits;

extern int Ps2PositionFraction;

enum {
	VifBaseCycle = 0x01000101,                           // write every quadword
	VifCycle3 = 0x01000103,                              // write one of three
	VifOffsetOff = 0x05000000,
	VifOffsetOn = 0x05000001,
	VifFlush = 0x11000000,
	VifCall = 0x14000000,
	VifContinue = 0x04000000,
	VifMask = 0x20000000,
	VifRow = 0x30000000
};

#define VIF_UNPACK(type, address, count) ((count & 0xff) << 16 | (address) & 0x3ff | (type))

unsigned char &GetRed(unsigned int &color) { return ((unsigned char *)&color)[2]; }

unsigned char &GetGreen(unsigned int &color) { return ((unsigned char *)&color)[1]; }

unsigned char &GetBlue(unsigned int &color) { return ((unsigned char *)&color)[0]; }

unsigned char &GetAlpha(unsigned int &color) { return ((unsigned char *)&color)[3]; }

struct Ps2Blend {
	Vector3 Offset;
	float Weight;
	int Position;                                        // in the memory of the vector unit
	int Matrix;                                          // the same
	int Unknown18[2];                                    // never set
};

inline const void *GetVertexPart(const void *vertices, int index, int stride, int offset)
{
	return (const char *)vertices + (index & 0x7fff) * stride + offset;
}

// 0x005F7C00
void gfxGeometry::AddPs2Packet(int packet, unsigned int fvf, const void *vertices, const unsigned short *indices, unsigned short indexCount,
	int matrixCount, const unsigned char *matrices, bool strip, bool sphere, int weightCount, const gfxBoneWeight *weights)
{
	int stride = gfxGetVertexSize(fvf);
	VertexCount += indexCount;
	packet %= 3;
	Ps2Start[1]++;

	// Where the packet goes in the memory of the vector unit, which has three buffers.
	int addresses[3];
	if (sphere)
		addresses[0] = addresses[1] = addresses[2] = 0xcd;
	else if (!matrixCount) {
		addresses[0] = 0xd2;
		addresses[1] = 0x1e2;
		addresses[2] = 0x2f3;
	}
	else {
		int first = Ps2BoneCount * 4 + 0xd2;
		int size = (0x400 - first) / 3;
		addresses[0] = first;
		addresses[1] = first + size;
		addresses[2] = first + size * 2;
	}
	int address = addresses[packet];

	int *p = Ps2Write;
	*p++ = VifMask;
	*p++ = 0x40404040;
	*p++ = VifOffsetOff;
	*p++ = VifCycle3;
	*p++ = 0x6c010000 | address & 0x3ff;
	*p++ = (fvf & D3DFVF_NORMAL ? 2 : 0) | (matrixCount ? 4 : 0);
	int *blendTotal = p++;
	*p++ = (unsigned short)fvf;
	*p++ = 0;
	*p++ = 0x6c010000 | (address + 1) & 0x3ff;
	*p++ = indexCount | 0x8000;
	int primitive = strip ? 4 : 3;
	*p++ = primitive << 15 | primitive | 0x30004000;
	*p++ = 0x512;
	*p++ = indexCount;
	Ps2Size += 52;
	*blendTotal = 0;

	if (fvf & D3DFVF_TEX1) {
		int destination = address + 2;
		int offset = gfxGetVertexOffset(fvf, D3DFVF_TEX1);
		*p++ = VifMask;
		*p++ = 0x50505050;
		Ps2Size += 8;
		*p++ = VifRow;
		if (Ps2TexCoordBits == 16) {
			*p++ = 0x45000000;
			*p++ = 0x45000000;
			*p++ = 0x45009000;
			*p++ = 0x45008000;
			*p++ = VifOffsetOn;
			*p++ = VIF_UNPACK(0x75004000, destination, indexCount);
			unsigned short *dest = (unsigned short *)p;
			for (unsigned int i = 0; i < indexCount; i++) {
				const Vector2 &tex = *(const Vector2 *)GetVertexPart(vertices, indices[i], stride, offset);
				dest[i * 2] = (tex.x + 8.0f) * 4096.0f;
				dest[i * 2 + 1] = (tex.y + 8.0f) * 4096.0f;
			}
			p += indexCount;
			*p++ = VifOffsetOff;
			Ps2Size += 32;
		}
		else {
			*p++ = 0;
			*p++ = 0;
			*(float *)p++ = 1.0f;
			*p++ = 0;
			*p++ = VIF_UNPACK(0x74000000, destination, indexCount);
			Vector2 *dest = (Vector2 *)p;
			for (unsigned int i = 0; i < indexCount; i++)
				{
				const Vector2 &tex = *(const Vector2 *)GetVertexPart(vertices, indices[i], stride, offset);
				dest[i] = tex;
			}
			p += indexCount * 2;
			Ps2Size += 24;
		}
		*p++ = VifMask;
		*p++ = 0x40404040;
		Ps2Size += 8;
	}

	Ps2Write[7] |= (p - Ps2Write) << 16;
	if (fvf & D3DFVF_DIFFUSE) {
		int destination = address + 3;
		int offset = gfxGetVertexOffset(fvf, D3DFVF_DIFFUSE);
		if (gfxGeometryHeap == 8) {
			*p++ = VIF_UNPACK(0x6e004000, destination, indexCount);
			for (unsigned int i = 0; i < indexCount; i++)
				*p++ = *(const int *)GetVertexPart(vertices, indices[i], stride, offset);
		}
		else if (gfxGeometryHeap == 5) {
			*p++ = VIF_UNPACK(0x6f004000, destination, indexCount);
			unsigned short *dest = (unsigned short *)p;
			for (unsigned int i = 0; i < indexCount; i++) {
				unsigned int color = *(const unsigned int *)GetVertexPart(vertices, indices[i], stride, offset);
				dest[i] = PackColor5551(GetRed(color), GetGreen(color), GetBlue(color), GetAlpha(color));
			}
			p += indexCount + 1 >> 1;
		}
		Ps2Size += 4;
	}
	if (fvf & D3DFVF_NORMAL && !(fvf & D3DFVF_DIFFUSE)) {
		int offset = gfxGetVertexOffset(fvf, D3DFVF_NORMAL);
		int destination = address + 3;
		*p++ = VifMask;
		*p++ = 0x40404040;
		*p++ = VifRow;
		if (Ps2NormalBits == 8) {
			*p++ = 0x47800000;
			*p++ = 0x47800000;
			*p++ = 0x47800000;
			*p++ = 0x47800080;
			*p++ = VifOffsetOn;
			*p++ = VIF_UNPACK(0x7a004000, destination, indexCount);
			unsigned char *dest = (unsigned char *)p;
			for (unsigned int i = 0; i < indexCount; i++) {
				const Vector3 &normal = *(const Vector3 *)GetVertexPart(vertices, indices[i], stride, offset);
				dest[i * 3] = (normal.x * (127.0f / 128.0f) + 1.0f) * 128.0f;
				dest[i * 3 + 1] = (normal.y * (127.0f / 128.0f) + 1.0f) * 128.0f;
				dest[i * 3 + 2] = (normal.z * (127.0f / 128.0f) + 1.0f) * 128.0f;
			}
			p += indexCount * 3 + 3 >> 2;
			*p++ = VifOffsetOff;
			Ps2Size += 40;
		}
		else if (Ps2NormalBits == 16) {
			*p++ = 0x43800000;
			*p++ = 0x43800000;
			*p++ = 0x43800000;
			*p++ = 0x43808000;
			*p++ = VifOffsetOn;
			*p++ = VIF_UNPACK(0x79004000, destination, indexCount);
			unsigned short *dest = (unsigned short *)p;
			for (unsigned int i = 0; i < indexCount; i++) {
				const Vector3 &normal = *(const Vector3 *)GetVertexPart(vertices, indices[i], stride, offset);
				dest[i * 3] = (normal.x * (32767.0f / 32768.0f) + 1.0f) * 32768.0f;
				dest[i * 3 + 1] = (normal.y * (32767.0f / 32768.0f) + 1.0f) * 32768.0f;
				dest[i * 3 + 2] = (normal.z * (32767.0f / 32768.0f) + 1.0f) * 32768.0f;
			}
			p += indexCount * 3 + 1 >> 1;
			*p++ = VifOffsetOff;
			Ps2Size += 40;
		}
		else {
			*p++ = 0;
			*p++ = 0;
			*p++ = 0;
			*p++ = 0;
			*p++ = VIF_UNPACK(0x78000000, destination, indexCount);
			Vector3 *dest = (Vector3 *)p;
			for (unsigned int i = 0; i < indexCount; i++)
				{
				const Vector3 &normal = *(const Vector3 *)GetVertexPart(vertices, indices[i], stride, offset);
				dest[i] = normal;
			}
			p += indexCount * 3;
			Ps2Size += 32;
		}
	}

	Ps2Write[8] |= (p - Ps2Write) << 16;
	if (fvf & 0xf) {
		int destination = address + 4;
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		if (Ps2Sphere) {
			x = ((float *)Ps2Sphere)[0];
			y = ((float *)Ps2Sphere)[1];
			z = ((float *)Ps2Sphere)[2];
		}
		if (Ps2PositionBits == 16) {
			int fraction = Ps2PositionFraction;
			int whole = 15 - fraction;
			*p++ = VifRow;
			*p++ = 150 - fraction << 23;
			*p++ = 150 - fraction << 23;
			*p++ = 150 - fraction << 23;
			*p++ = 0;
			*p++ = VifOffsetOn;
			*p++ = VIF_UNPACK(0x6d004000, destination, indexCount);
			unsigned short *dest = (unsigned short *)p;
			for (unsigned int i = 0; i < indexCount; i++) {
				const Vector3 &position = *(const Vector3 *)GetVertexPart(vertices, indices[i], stride, 0);
				dest[i * 4] = (position.x - x + (1 << whole)) * (1 << fraction);
				dest[i * 4 + 1] = (position.y - y + (1 << whole)) * (1 << fraction);
				dest[i * 4 + 2] = (position.z - z + (1 << whole)) * (1 << fraction);
				dest[i * 4 + 3] = indices[i] & 0x8000;
				if (matrixCount)
					dest[i * 4 + 3] |= *(const int *)GetVertexPart(vertices, indices[i], stride, sizeof(Vector3));
			}
			p += indexCount * 2;
			*p++ = VifOffsetOff;
			float offset = (1 << 23 - fraction) + (1 << whole);
			*p++ = 0x68010028;
			*(float *)p++ = offset - x;
			*(float *)p++ = offset - y;
			*(float *)p++ = offset - z;
			Ps2Size += 48;
		}
		else {
			*p++ = VIF_UNPACK(0x6c000000, destination, indexCount);
			for (unsigned int i = 0; i < indexCount; i++) {
				const Vector3 &position = *(const Vector3 *)GetVertexPart(vertices, indices[i], stride, 0);
				*(Vector3 *)&p[i * 4] = position;
				p[i * 4 + 3] = indices[i] & 0x8000;
				if (matrixCount)
					p[i * 4 + 3] |= *(const int *)GetVertexPart(vertices, indices[i], stride, sizeof(Vector3));
			}
			p += indexCount * 4;
			*p++ = 0x68010028;
			*p++ = 0;
			*p++ = 0;
			*p++ = 0;
			Ps2Size += 20;
		}
	}

	if (weightCount && weights) {
		*p++ = VifBaseCycle;
		int *header = p++;
		Ps2Blend *dest = (Ps2Blend *)p;
		int count = 0;
		for (int i = 0; i < weightCount; i++) {
			for (int j = 0; j < indexCount; j++) {
				if ((indices[j] & 0x7fff) == weights[i].Vertex) {
					Ps2Blend &blend = dest[count++];
					blend.Offset = weights[i].Offset;
					blend.Weight = weights[i].Weight;
					blend.Position = address + 4 + j * 3;
					blend.Matrix = matrices[weights[i].Matrix] * 4 + 0xd2;
				}
			}
		}
		p += count * 8;
		*header = VIF_UNPACK(0x6c000000, address + (0x58 - count) * 2, count * 2);
		*blendTotal = count;
	}
	if (fvf & 0xf) {
		*p++ = VifContinue | address & 0x3ff;
		*p++ = VifCall | (sphere ? 14 : 0);
		Ps2Size += 2;
		if (sphere)
			*p++ = VifFlush;
	}
	while ((int)p & 15) {
		Ps2Size += 4;
		*p++ = 0;
	}
	Ps2Write[8] |= p - Ps2Write;
	Ps2Write = p;
}

// 0x005F88A0
void gfxGeometry::Add(int packet, unsigned int fvf, const void *vertices, unsigned short vertexCount, const unsigned short *indices,
	unsigned short indexCount, int matrixCount, const unsigned char *matrices, bool strip, bool sphere, int weightCount,
	const gfxBoneWeight *weights)
{
	if (WritePs2)
		AddPs2Packet(packet, fvf, vertices, indices, indexCount, matrixCount, matrices, strip, sphere, weightCount, weights);
	if (!WritePs2)
		AddPacket(packet, fvf, vertices, vertexCount, indices, indexCount, matrixCount, matrices, strip);
}

// 0x005F8930
static void EndPs2()
{
	*Ps2Write++ = 0x1000101;
	*Ps2Write++ = 0x11000000;
	while ((int)Ps2Write & 15)
		*Ps2Write++ = 0;
	int size = Ps2Write - Ps2Start;
	Ps2File->WriteInt(&size, 1);
	Ps2File->WriteInt(Ps2Start, size);
	EnterStringHeap();
	delete[] Ps2Start;
	LeaveStringHeap();
	Ps2Write = 0;
	Ps2Start = 0;
}

// 0x005F89E0
gfxPacket *gfxGeometry::EndPackets()
{
	gfxPacket *packet = &Packets[PacketCount - 1];
	packet->Flags |= gfxPacket::Last;
	return packet;
}

// 0x005F8A00
void gfxGeometry::End()
{
	if (WritePs2)
		EndPs2();
	if (!WritePs2)
		EndPackets();
}

// 0x005F8A30
void *gfxPacket::Lock(const gfxModel *) const
{
	void *data = 0;
	gfxModelVertexBuffer->Lock(FirstVertex * Stride, VertexCount * Stride, &data, 0);
	return data;
}

// 0x005F8A70
void gfxPacket::Unlock() const
{
	gfxModelVertexBuffer->Unlock();
}

// 0x00482D30, merged by LINK with others
gfxPacket::gfxPacket()
{
	Matrices = 0;
}

// 0x005F8A80
gfxPacket::~gfxPacket()
{
	delete[] Matrices;
}

// 0x005F8A90
void gfxPacket::Access(void *data, int vertex, unsigned int part, void *buffer, int size, bool write) const
{
	char *address = (char *)data + gfxGetVertexOffset(Fvf, part) + vertex * Stride;
	if (write)
		memcpy(address, buffer, size);
	else
		memcpy(buffer, address, size);
}

// 0x005F8B00
void gfxPacket::Read(void *data, void *buffer, int size, int vertex, unsigned int part) const
{
	Access(data, vertex, part, buffer, size, false);
}

// 0x005F8B30
const gfxPacket *gfxPacket::GetNext() const
{
	return Flags & Last ? 0 : this + 1;
}

// 0x005F8B40
void gfxCreateCpvBuffer(int size)
{
	gfxCreateVertexBuffer(size, D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED, &gfxCpvBuffer);
	CpvBufferSize = size;
	gfxCpvBufferUsed = 0;
}

// 0x005F8B70
void gfxFreeCpvBuffer()
{
	gfxCpvBuffer->Release();
	gfxCpvBuffer = 0;
}

// 0x005F8B90
gfxCPVChannel::gfxCPVChannel()
{
	Offset = gfxCpvBufferUsed;
}

// 0x005F8BA0
void gfxGeometry::DrawSkinned(const Matrix44 *matrices) const
{
	for (int i = 0; i < PacketCount; i++) {
		const gfxPacket &packet = Packets[i];
		int count = packet.Matrices[0];
		lpD3DDevice->SetVertexShaderConstantF(4, &gfxRenderState::GetCompositeTranspose().a.x, 4);
		for (int j = 0; j < count; j++) {
			Matrix44 matrix;
			matrix = matrices[packet.Matrices[j + 1]];
			matrix.Transpose();
			lpD3DDevice->SetVertexShaderConstantF(16 + j * 3, &matrix.a.x, 3);
		}
		lpD3DDevice->DrawIndexedPrimitive((D3DPRIMITIVETYPE)packet.Type, 0, packet.FirstVertex, packet.VertexCount, packet.FirstIndex,
			packet.GetPrimitiveCount());
	}
}

// 0x005F8D40
void gfxGeometry::AllocatePackets(int count)
{
#line 546
	Packets = NEW gfxPacket[count];
	PacketCount = count;
}

// 0x005F8DB0
void gfxGeometry::Begin(int packetCount, const Vector4 *sphere)
{
	if (!WritePs2)
		AllocatePackets(packetCount);
	if (WritePs2)
		BeginPs2(packetCount, sphere);
	VertexCount = 0;
}

// 0x005F8DF0
void gfxGeometry::CreateBuffers(bool software, bool dynamic, IDirect3DVertexBuffer9 **vertexBuffer, IDirect3DIndexBuffer9 **indexBuffer,
	unsigned short *fvf, unsigned short *stride)
{
	DWORD usage = software && !gfxHardwareOnly ? D3DUSAGE_SOFTWAREPROCESSING : 0;
	D3DPOOL pool = dynamic ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
	if (dynamic)
		usage |= D3DUSAGE_DYNAMIC;
	*fvf = CurrentFvf;
	*stride = gfxGetVertexSize(CurrentFvf);

	unsigned short *indices;
	gfxCreateIndexBuffer(TotalIndices * sizeof(unsigned short), usage, D3DFMT_INDEX16, pool, indexBuffer);
	(*indexBuffer)->Lock(0, 0, (void **)&indices, 0);
	char *vertices;
	gfxCreateVertexBuffer(TotalVertices * *stride, usage, software ? 0 : CurrentFvf, pool, vertexBuffer);
	gfxModelBufferCount++;
	(*vertexBuffer)->Lock(0, 0, (void **)&vertices, 0);

	while (FirstData) {
		PacketData *next = FirstData->Next;
		TotalVertices -= FirstData->Size / *stride;
		TotalIndices -= FirstData->IndexCount;
		memcpy(vertices + TotalVertices * *stride, FirstData->Vertices, FirstData->Size);
		unsigned short *dest = indices + TotalIndices;
		const unsigned short *source = FirstData->Indices;
		for (int i = FirstData->IndexCount; i; i--)
			*dest++ = *source++ + TotalVertices;
		delete FirstData;
		FirstData = next;
	}

	(*vertexBuffer)->Unlock();
	(*indexBuffer)->Unlock();
}


extern int CurrentHeap;

extern int gfxModelHeap;                                 // 0x0067552C

static unsigned int BlendFvfs[] = {
	D3DFVF_XYZ,
	D3DFVF_XYZB1 | D3DFVF_LASTBETA_UBYTE4,
	D3DFVF_XYZB2 | D3DFVF_LASTBETA_UBYTE4,
	D3DFVF_XYZB3 | D3DFVF_LASTBETA_UBYTE4
};

struct BlendVertex {
	Vector3 Position;
	unsigned int Matrices;                               // a byte for each bone
	float Weights[2];
};

enum { Triangles, StripOdd, StripEven };

inline int GetCount(datBaseTokenizer &t, int version)
{
	return version <= 10 ? t.GetInt() : t.GetShort();
}

inline int GetIndex(datBaseTokenizer &t, int version)
{
	return version <= 10 ? t.GetInt() : version == 11 ? t.GetShort() : t.GetByte();
}

// 0x005F8F90
gfxGeometry *gfxGeometry::Create(datBaseTokenizer &t, int version, bool noColors, bool sphere, int packetCount, const Vector3 *positions,
	const Vector3 *normals, const unsigned int *colors, const Vector2 *tex1s, const Vector2 *tex2s, int blendCount, const Vector4 *bounds, int)
{
	int heap = CurrentHeap;
	CurrentHeap = gfxModelHeap;
#line 1351
	gfxGeometry *geometry = NEW gfxGeometry;
	geometry->Begin(packetCount, bounds);

	unsigned int fvf = BlendFvfs[blendCount];
	int tex1Offset = 0;
	int tex2Offset = 0;
	int normalOffset = 0;
	int colorOffset = 0;
	if (normals && !colors) {
		fvf |= D3DFVF_NORMAL;
		normalOffset = gfxGetVertexOffset(fvf, D3DFVF_NORMAL);
	}
	else if (colors) {
		fvf |= D3DFVF_DIFFUSE;
		colorOffset = gfxGetVertexOffset(fvf, D3DFVF_DIFFUSE);
	}
	if (noColors)
		colorOffset = 0;
	if (tex1s) {
		tex1Offset = gfxGetVertexOffset(fvf, D3DFVF_TEX1);
		if (tex2s) {
			fvf |= D3DFVF_TEX2;
			tex2Offset = gfxGetVertexOffset(fvf, D3DFVF_TEX2);
		}
		else
			fvf |= D3DFVF_TEX1;
	}
	int stride = gfxGetVertexSize(fvf);

	for (int packet = 0; packet < packetCount; packet++) {
		t.GetDelimiter("packet");
		int vertexCount = GetCount(t, version);
		int primitiveCount = GetCount(t, version);
		int matrixCount = GetCount(t, version);
		int reskinCount = 0;
		if (version == 0) {
			if (!t.CheckToken("{", false))
				reskinCount = t.GetInt();
		}
		else
			reskinCount = GetCount(t, version);
		t.GetDelimiter("{");

		EnterStringHeap();
#line 1413
		char *vertices = NEW char[vertexCount * stride];
		LeaveStringHeap();
		char *vertex = vertices;
		int i;
		for (i = 0; i < vertexCount; i++) {
			t.GetDelimiter("adj");
			int position = GetCount(t, version);
			int normal = GetCount(t, version);
			int color = GetCount(t, version);
			int tex1 = GetCount(t, version);
			int tex2 = GetCount(t, version);
			int matrix = (unsigned char)GetCount(t, version);
			if (positions)
				*(Vector3 *)vertex = positions[position];
			if (normalOffset)
				*(Vector3 *)(vertex + normalOffset) = normals[normal];
			if (colorOffset)
				*(unsigned int *)(vertex + colorOffset) = colors[color];
			if (tex1Offset)
				*(Vector2 *)(vertex + tex1Offset) = tex1s[tex1];
			if (tex2Offset)
				*(Vector2 *)(vertex + tex2Offset) = tex2s[tex2];
			if (blendCount)
				((BlendVertex *)vertex)->Matrices = (matrix << 8 | matrix) << 8 | matrix;
			if (blendCount == 3) {
				((BlendVertex *)vertex)->Weights[0] = 1.0f;
				((BlendVertex *)vertex)->Weights[1] = 0.0f;
			}
			vertex += stride;
		}

		for (i = 0; i < reskinCount; i++) {
			t.GetDelimiter("reskin");
			int index = GetCount(t, version);
			int matrix = GetCount(t, version);
			float weight = t.GetFloat();
			if (blendCount == 3) {
				BlendVertex &v = *(BlendVertex *)(vertices + index * stride);
				if (v.Weights[0] == 1.0f) {
					v.Matrices = (matrix << 8 | matrix) << 8 | v.Matrices & 0xff;
					v.Weights[0] = 1.0f - weight;
				}
				else {
					v.Matrices &= 0xffff;
					v.Matrices |= matrix << 16;
					v.Weights[0] *= 1.0f - weight;
					v.Weights[1] = 1.0f - weight - v.Weights[0];
				}
			}
			t.GetFloat();
			t.GetFloat();
			t.GetFloat();
		}
		if (blendCount == 3) {
			for (i = 0; i < vertexCount; i++) {
				BlendVertex &v = *(BlendVertex *)(vertices + i * stride);
				if (v.Weights[0] != 1.0f && v.Weights[1] == 0.0f)
					v.Weights[1] = 1.0f - v.Weights[0];
			}
		}

		EnterStringHeap();
#line 1529
		unsigned short *indices = NEW unsigned short[0x4000];
		LeaveStringHeap();
		int indexCount = 0;
		int winding = StripOdd;
		bool strip = true;
		for (i = 0; i < primitiveCount; i++) {
			int type;
			if (version)
				type = GetIndex(t, version);
			else {
				char token[4];
				t.GetToken(token, sizeof(token));
				type = strcmp(token, "tri") == 0 ? Triangles : strcmp(token, "str") == 0 ? StripOdd : strcmp(token, "stp") == 0 ? StripEven : Triangles;
			}
			strip = type != Triangles;
			int count;
			if (type == Triangles)
				count = 1;
			else
				count = GetIndex(t, version) - 2;

			unsigned short index = GetIndex(t, version);
			if (i == 0 && type == StripEven || type != Triangles && i) {
				indices[indexCount++] = index;
				winding ^= StripOdd | StripEven;
			}
			if (type != Triangles && type != winding) {
				indices[indexCount++] = index;
				winding ^= StripOdd | StripEven;
			}
			indices[indexCount++] = index;
			indices[indexCount++] = GetIndex(t, version);
			do {
				indices[indexCount++] = GetIndex(t, version);
				winding ^= StripOdd | StripEven;
			} while (--count);
			if (type != Triangles && i + 1 != primitiveCount) {
				indices[indexCount] = indices[indexCount - 1];
				indexCount++;
				winding ^= StripOdd | StripEven;
			}
		}

		unsigned char matrices[64];
		if (blendCount) {
			t.GetDelimiter("mtx");
			for (i = 0; i < matrixCount; i++)
				matrices[i] = GetIndex(t, version);
			// From the number of the bone to that of the first shader register.
			for (i = 0; i < vertexCount; i++) {
				BlendVertex &v = *(BlendVertex *)(vertices + i * stride);
				v.Matrices = v.Matrices * 3 + 0x10101010;
			}
		}
		else {
			t.GetDelimiter("mtx");
			GetIndex(t, version);
		}
		geometry->Add(packet, fvf, vertices, vertexCount, indices, indexCount, blendCount ? matrixCount : 0, blendCount ? matrices : 0, strip,
			sphere, reskinCount, 0);

		EnterStringHeap();
		delete[] vertices;
		LeaveStringHeap();
		EnterStringHeap();
		delete[] indices;
		LeaveStringHeap();
		t.GetDelimiter("}");
	}
	geometry->End();
	CurrentHeap = heap;
	return geometry;
}

// 0x005F9A30
void gfxGeometry::ReadVertex(void *buffer, int size, int vertex, unsigned int part, const gfxModel *model) const
{
	const gfxPacket *packet = GetFirstPacket();
	while (vertex >= packet->VertexCount) {
		vertex -= packet->VertexCount;
		packet = packet->GetNext();
	}
	void *data = packet->Lock(model);
	packet->Read(data, buffer, size, vertex, part);
	packet->Unlock();
}

// 0x005F9A90
void gfxCPVChannel::Release()
{
	delete this;
}

// 0x005F9AA0
gfxGeometry::~gfxGeometry()
{
	delete[] Packets;
}

// 0x005D82A0
const gfxPacket *gfxGeometry::GetFirstPacket() const
{
	return Packets;
}
