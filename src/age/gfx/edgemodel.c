// The file name is in the exe.
#include "gfx/edgemodel.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "gfx/dx9pipe.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include <string.h>
#include "atl/array.h"
#include "vector/sumorder.h"
#include "vector/vector4.h"
#include <malloc.h>


enum { MaxBatch = 1023 };

static int VertexCount;									// 0x00858314, of the current batch

// 0x005EA200
gfxPlainModel::~gfxPlainModel()
{
	gfxReleaseModel(Model);
}

// 0x005EA210
bool gfxPlainModel::Load(const char *name)
{
	Model = gfxGetModel(name, 0, D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	return Model != 0;
}

// 0x005EA290
gfxEdgePacket::gfxEdgePacket()
{
	VertexCount = 0;
	TriangleCount = 0;
	EdgeCount = 0;
	Unknown0c = 0;
	Vertices = 0;
	Triangles = 0;
	Edges = 0;
	Unknown1c = 0;
}

// 0x005EA2B0
gfxEdgePacket::~gfxEdgePacket()
{
	delete[] Vertices;
	delete[] Triangles;
	delete[] Edges;
}

// 0x005EA2E0
void gfxEdgePacket::GetNormals(const Vector3 *vertices, Vector3 *normals) const
{
	for (int i = 0; i < TriangleCount; i++) {
		const Triangle &triangle = Triangles[i];
		Vector3 side1, side2;
		side1.Subtract(vertices[triangle.Vertex1], vertices[triangle.Vertex0]);
		side2.Subtract(vertices[triangle.Vertex2], vertices[triangle.Vertex0]);
		normals[i].Cross(side1, side2);
	}
}

// 0x005EA3A0
bool IsFrontFace(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2)
{
	Vector3 side1, side2, normal, direction;
	side1.Subtract(vertex1, vertex0);
	side2.Subtract(vertex2, vertex0);
	normal.Cross(side1, side2);
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	direction.Set(camera.x, camera.y, camera.z);
	direction.Subtract(vertex0);
	if (direction.DotProduct(normal) < 0.0f)
		return true;
	return false;
}

// 0x005EA460
void gfxEdgePacket::GetVertices(const Matrix34 *bones, Vector3 *vertices) const
{
	for (int i = 0; i < VertexCount; i++) {
		const Matrix34 &bone = bones[Vertices[i].Bone];
		Transform3x3InOrder<231, 132, 132>(*vertices, Vertices[i].Position, bone);
		vertices->Add(bone.d);
		vertices++;
	}
}

// 0x005EA4F0
void AddTriangle(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2, unsigned int color)
{
	if (!VertexCount)
		vglBegin(gfxTriangles, MaxBatch);
	vglColor(color);
	vgl_VERTEX_VCT1(vertex0);
	vgl_VERTEX_VCT1(vertex1);
	vgl_VERTEX_VCT1(vertex2);
	VertexCount += 3;
	if (VertexCount == MaxBatch) {
		vglEnd();
		VertexCount = 0;
	}
}

// Draws the triangles that are left.
// 0x005EA5F0
void Flush()
{
	if (VertexCount) {
		vglEnd(VertexCount);
		VertexCount = 0;
	}
}

// 0x005EA610
void gfxEdgeModel::ClearShadows()
{
	lpD3DDevice->Clear(0, 0, D3DCLEAR_STENCIL, 0, 1.0f, 0);
}

// 0x005EA630
void gfxEdgeModel::DrawShadows(unsigned int color, bool blend)
{
	gfxSetRenderState(D3DRS_COLORWRITEENABLE, 15);
	gfxSetRenderState(D3DRS_STENCILFUNC, gfxCompareLessEqual);
	gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_KEEP);
	gfxSetRenderState(D3DRS_STENCILREF, 1);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetCull(gfxCullNone);
	gfxRenderState::SetAlphaBlend(true);
	if (blend)
		gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
	else {
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		gfxRenderState::SetBlendOp(gfxBlendOpReverseSubtract);
	}

	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	int left = window.X;
	int right = left + window.Width;
	int top = window.Y;
	int bottom = top + window.Height;
	gfxRenderState::SetColor(0);
	vglSetScreenMode(true);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglVertex2i(right, bottom);
	vglVertex2i(right, top);
	vglVertex2i(left, bottom);
	vglVertex2i(left, top);
	vglEnd();
	vglSetScreenMode(false);

	gfxSetRenderState(D3DRS_COLORWRITEENABLE, 15);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetBlendOp(gfxBlendOpAdd);
	gfxSetRenderState(D3DRS_STENCILENABLE, TRUE);
	gfxSetRenderState(D3DRS_STENCILFUNC, gfxCompareAlways);
	gfxSetRenderState(D3DRS_STENCILWRITEMASK, 255);
	gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_ZERO);
}

// 0x005EAB70
gfxEdgePacket &gfxEdgePacket::operator=(const gfxEdgePacket &packet)
{
	int i;
	delete[] Vertices;
	Vertices = NEW Vertex[VertexCount = packet.VertexCount];
	for (i = 0; i < VertexCount; i++)
		Vertices[i] = packet.Vertices[i];

	delete[] Triangles;
	Triangles = NEW Triangle[TriangleCount = packet.TriangleCount];
	for (i = 0; i < TriangleCount; i++)
		Triangles[i] = packet.Triangles[i];

	delete[] Edges;
	Edges = NEW Edge[EdgeCount = packet.EdgeCount];
	for (i = 0; i < EdgeCount; i++)
		Edges[i] = packet.Edges[i];
	return *this;
}


static Vector4 NearPlane;								// 0x00858318, only written

template <class T> inline T &Grow(atArray<T> &array, int step)
{
	if (array.GetCount() == array.GetSize())
		array.Resize(array.GetSize() + step);
	return array.Append();
}

#define FINISH_PACKET() { \
	gfxEdgePacket &packet = packets[PacketCount++]; \
	int k; \
	packet.Vertices = NEW gfxEdgePacket::Vertex[packetVertices.GetCount()]; \
	packet.VertexCount = packetVertices.GetCount(); \
	for (k = 0; k < packetVertices.GetCount(); k++) \
		packet.Vertices[k] = vertices[packetVertices[k]]; \
	packet.Triangles = NEW gfxEdgePacket::Triangle[packetTriangles.GetCount()]; \
	packet.TriangleCount = packetTriangles.GetCount(); \
	for (k = 0; k < packetTriangles.GetCount(); k++) { \
		packet.Triangles[k].Vertex0 = vertexMap[triangles[packetTriangles[k]].Vertex0]; \
		packet.Triangles[k].Vertex1 = vertexMap[triangles[packetTriangles[k]].Vertex1]; \
		packet.Triangles[k].Vertex2 = vertexMap[triangles[packetTriangles[k]].Vertex2]; \
		packet.Triangles[k].Unique = triangles[packetTriangles[k]].Unique; \
		triangles[packetTriangles[k]].Unique = 0; \
	} \
	packet.Edges = NEW gfxEdgePacket::Edge[packetEdges.GetCount()]; \
	packet.EdgeCount = packetEdges.GetCount(); \
	for (k = 0; k < packetEdges.GetCount(); k++) { \
		packet.Edges[k].Vertex0 = vertexMap[edges[packetEdges[k]].Vertex0]; \
		packet.Edges[k].Vertex1 = vertexMap[edges[packetEdges[k]].Vertex1]; \
		packet.Edges[k].Triangle0 = triangleMap[edges[packetEdges[k]].Triangle0]; \
		if (edges[packetEdges[k]].Triangle1 < 0) \
			packet.Edges[k].Triangle1 = -1; \
		else \
			packet.Edges[k].Triangle1 = triangleMap[edges[packetEdges[k]].Triangle1]; \
	} \
	packetVertices.Clear(); \
	packetTriangles.Clear(); \
	packetEdges.Clear(); \
}

// 0x005EAD10
void gfxEdgeModel::Read(datBaseTokenizer &t)
{
	int vertexCount = t.MatchInt("verts:");
	int triangleCount = t.MatchInt("tris:");
	int edgeCount = t.MatchInt("edges:");
	Optimized = t.MatchInt("optimized:") != 0;

	int i;
	atArray<gfxEdgePacket::Vertex> vertices;
	for (i = 0; i < vertexCount; i++) {
		vertices.Append();
		gfxEdgePacket::Vertex &vertex = vertices[i];
		t.MatchVector("v", vertex.Position);
		vertex.Bone = t.GetInt();
	}
	atArray<gfxEdgePacket::Triangle> triangles;
	for (i = 0; i < triangleCount; i++) {
		triangles.Append();
		triangles[i].Vertex0 = t.MatchInt("tri");
		triangles[i].Vertex1 = t.GetInt();
		triangles[i].Vertex2 = t.GetInt();
		triangles[i].Unique = 1;
	}
	atArray<gfxEdgePacket::Edge> edges;
	for (i = 0; i < edgeCount; i++) {
		edges.Append();
		t.GetDelimiter("e");
		edges[i].Vertex0 = t.GetInt();
		edges[i].Vertex1 = t.GetInt();
		edges[i].Triangle0 = t.GetInt();
		edges[i].Triangle1 = t.GetInt();
	}

	// Each packet gets as many edges as fit, with the triangles at both sides and their vertices.
	gfxEdgePacket packets[256];
	PacketCount = 0;
	atArray<int> packetVertices, packetTriangles, packetEdges;
	atArray<short> vertexMap, triangleMap;	// where a vertex or triangle of the model is in the packet
	int j;
	vertexMap.Clear();
	for (j = 0; j < vertexCount; j++)
		Grow(vertexMap, 256) = -1;
	triangleMap.Clear();
	for (j = 0; j < triangleCount; j++)
		Grow(triangleMap, 256) = -1;
	for (i = 0; i < edgeCount; i++) {
		bool newTriangle0 = true;
		bool newTriangle1 = true;
		for (j = 0; j < packetTriangles.GetCount(); j++) {
			if (packetTriangles[j] == edges[i].Triangle0) {
				newTriangle0 = false;
				if (!newTriangle1)
					break;
			}
			if (edges[i].Triangle1 < 0 || packetTriangles[j] == edges[i].Triangle1) {
				newTriangle1 = false;
				if (!newTriangle0)
					break;
			}
		}
		bool newVertex00 = false, newVertex01 = false, newVertex02 = false;
		bool newVertex10 = false, newVertex11 = false, newVertex12 = false;
		if (newTriangle0) {
			newVertex00 = newVertex01 = newVertex02 = true;
			for (j = 0; j < packetVertices.GetCount(); j++) {
				if (packetVertices[j] == triangles[edges[i].Triangle0].Vertex0)
					newVertex00 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle0].Vertex1)
					newVertex01 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle0].Vertex2)
					newVertex02 = false;
			}
		}
		if (newTriangle1) {
			newVertex10 = newVertex11 = newVertex12 = true;
			for (j = 0; j < packetVertices.GetCount(); j++) {
				if (packetVertices[j] == triangles[edges[i].Triangle1].Vertex0)
					newVertex10 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle1].Vertex1)
					newVertex11 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle1].Vertex2)
					newVertex12 = false;
			}
		}

		if (packetEdges.GetCount() == gfxEdgePacket::MaxVertices - 4
			|| packetTriangles.GetCount() + newTriangle0 + newTriangle1 > gfxEdgePacket::MaxVertices - 4
			|| packetVertices.GetCount() + newVertex00 + newVertex01 + newVertex02 + newVertex10 + newVertex11 + newVertex12
				> gfxEdgePacket::MaxVertices - 4) {
			FINISH_PACKET()
			vertexMap.Clear();
			for (j = 0; j < vertexCount; j++)
				Grow(vertexMap, 256) = -1;
			triangleMap.Clear();
			for (j = 0; j < triangleCount; j++)
				Grow(triangleMap, 256) = -1;
			newVertex00 = newVertex01 = newVertex02 = newVertex10 = newVertex11 = newVertex12 = newTriangle0 = newTriangle1 = true;
		}

		packetEdges.Append() = i;
		if (newTriangle0) {
			triangleMap[edges[i].Triangle0] = packetTriangles.GetCount();
			packetTriangles.Append() = edges[i].Triangle0;
		}
		if (newTriangle1) {
			triangleMap[edges[i].Triangle1] = packetTriangles.GetCount();
			packetTriangles.Append() = edges[i].Triangle1;
		}
		if (newVertex00) {
			vertexMap[triangles[edges[i].Triangle0].Vertex0] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle0].Vertex0;
		}
		if (newVertex01) {
			vertexMap[triangles[edges[i].Triangle0].Vertex1] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle0].Vertex1;
		}
		if (newVertex02) {
			vertexMap[triangles[edges[i].Triangle0].Vertex2] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle0].Vertex2;
		}
		if (newVertex10) {
			vertexMap[triangles[edges[i].Triangle1].Vertex0] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle1].Vertex0;
		}
		if (newVertex11) {
			vertexMap[triangles[edges[i].Triangle1].Vertex1] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle1].Vertex1;
		}
		if (newVertex12) {
			vertexMap[triangles[edges[i].Triangle1].Vertex2] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle1].Vertex2;
		}
	}
	if (packetEdges.GetCount()) {
		FINISH_PACKET()
	}
	Packets = NEW gfxEdgePacket[PacketCount];
	for (i = 0; i < PacketCount; i++)
		Packets[i] = packets[i];
	if (PacketCount > 1)
		Warningf("Edgemodel packet count > 1, can cause shadow volume artifacts!  May need to increase packet size");
}

// Only calls AddTriangle, but the exe has it, and DrawVolume uses it.
// 0x005EC020
void AddSide(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2, unsigned int color)
{
	AddTriangle(vertex0, vertex1, vertex2, color);
}

// 0x005EC030
gfxEdgeModel *gfxEdgeModel::Create(Stream *stream, const char *name)
{
	gfxEdgeModel *model = 0;
	if (stream) {
		// "version: 1" or "version: 2"
		char version[20];
		stream->Read(version, 12);

		if (version[9] == '1') {
			model = NEW gfxEdgeModel;
			datAsciiTokenizer t;
			t.Init(name, stream);
			model->Read(t);
		}
		else if (version[9] == '2') {
			model = NEW gfxEdgeModel;
			datBinTokenizer t;
			t.Init(name, stream);
			model->Read(t);
		}
		else
			Errorf("gfxEdgeModel::Create - '%s' is not an em file", name);
		if (model)
			strcpy(model->Name, name);
	}
	return model;
}


// 0x005EC140
void gfxEdgePacket::DrawVolume(const gfxShadowLight *light, float distance, const Matrix34 *bones, unsigned int frontColor, unsigned int backColor,
	unsigned int frontCapColor, unsigned int backCapColor, bool drawNearCap, const Vector3 *vertices, const Vector3 *normals,
	bool drawCaps, bool drawFront, bool drawBack)
{
	gfxRenderState::SetWorld(gfxIdentity);
	const Matrix44 &camera = gfxRenderState::GetCamera();
	NearPlane.Set(camera.c.x, camera.c.y, camera.c.z,
		camera.d.x * camera.c.x + camera.d.y * camera.c.y + camera.d.z * camera.c.z - gfxPipeline::m_Viewport->GetNearClip() * 1.01f);

	Vector3 direction = light->Position;
	Vector3 *offsets = 0;
	Vector3 offset(0.0f, 0.0f, 0.0f);
	if (!light->Directional) {
		direction.Subtract(bones->d, light->Position);
		direction.Normalize();
		offsets = (Vector3 *)alloca(VertexCount * sizeof(Vector3));
		for (int i = 0; i < VertexCount; i++) {
			offsets[i].Subtract(vertices[i], light->Position);
			offsets[i].Normalize();
			offsets[i].Scale(distance);
		}
	}
	else
		offset = direction * distance;

	for (int i = 0; i < EdgeCount; i++) {
		const Edge &edge = Edges[i];
		const Vector3 *normal0 = &normals[edge.Triangle0];
		const Vector3 *normal1 = edge.Triangle1 >= 0 ? &normals[edge.Triangle1] : 0;
		const Vector3 *offset0, *offset1;
		if (!light->Directional) {
			offset0 = &offsets[edge.Vertex0];
			offset1 = &offsets[edge.Vertex1];
		}
		else {
			offset0 = &offset;
			offset1 = &offset;
		}
		float side = direction.Dot(*normal0);
		if (side > 0.0f && (!normal1 || direction.Dot(*normal1) <= 0.0f)) {
			Vector3 near0 = vertices[edge.Vertex0];
			Vector3 far0;
			far0.Set(vertices[edge.Vertex0] + *offset0);
			Vector3 near1 = vertices[edge.Vertex1];
			Vector3 far1;
			far1.Set(*offset1 + vertices[edge.Vertex1]);
			if (IsFrontFace(near0, far0, near1)) {
				if (drawFront) {
					AddSide(near0, far0, near1, frontColor);
					AddSide(near1, far0, far1, frontColor);
				}
			}
			else if (drawBack) {
				AddSide(near0, far0, near1, backColor);
				AddSide(near1, far0, far1, backColor);
			}
		}
		else if ((!normal1 || direction.Dot(*normal1) > 0.0f) && side <= 0.0f) {
			Vector3 near1 = vertices[edge.Vertex1];
			Vector3 far1;
			far1.Set(*offset1 + vertices[edge.Vertex1]);
			Vector3 near0 = vertices[edge.Vertex0];
			Vector3 far0;
			far0.Set(*offset0 + vertices[edge.Vertex0]);
			if (IsFrontFace(near1, far1, near0)) {
				if (drawFront) {
					AddSide(near1, far1, near0, frontColor);
					AddSide(near0, far1, far0, frontColor);
				}
			}
			else if (drawBack) {
				AddSide(near1, far1, near0, backColor);
				AddSide(near0, far1, far0, backColor);
			}
		}
	}

	if (drawCaps) {
		for (int i = 0; i < TriangleCount; i++) {
			const Triangle &triangle = Triangles[i];
			if (triangle.Unique && direction.Dot(normals[i]) > 0.0f) {
				Vector3 far0, far1, far2;
				if (!light->Directional) {
					far0.Set(vertices[triangle.Vertex0] + offsets[triangle.Vertex0]);
					far1.Set(offsets[triangle.Vertex1] + vertices[triangle.Vertex1]);
					far2.Set(vertices[triangle.Vertex2] + offsets[triangle.Vertex2]);
				}
				else {
					far0.Set(vertices[triangle.Vertex0] + offset);
					far1.Set(vertices[triangle.Vertex1] + offset);
					far2.Set(vertices[triangle.Vertex2] + offset);
				}
				if (IsFrontFace(far2, far1, far0)) {
					if (drawFront)
						AddSide(far2, far1, far0, frontCapColor);
				}
				else if (drawBack)
					AddSide(far2, far1, far0, backCapColor);
				if (drawNearCap) {
					if (IsFrontFace(vertices[triangle.Vertex0], vertices[triangle.Vertex1], vertices[triangle.Vertex2])) {
						if (drawFront)
							AddSide(vertices[triangle.Vertex0], vertices[triangle.Vertex1], vertices[triangle.Vertex2], frontCapColor);
					}
					else if (drawBack)
						AddSide(vertices[triangle.Vertex0], vertices[triangle.Vertex1], vertices[triangle.Vertex2], backCapColor);
				}
			}
		}
	}
	Flush();
	gfxRenderState::SetClipping(true);
}

// 0x005EC860
void gfxEdgeModel::DrawVolume(const gfxShadowLight *light, float distance, int boneCount, const Matrix34 *bones, unsigned int frontColor,
	unsigned int backColor, unsigned int frontCapColor, unsigned int backCapColor, bool drawCaps, bool stencil)
{
	if (distance == 0.0f)
		return;

	gfxRenderState::Default();
	if (stencil) {
		gfxSetRenderState(D3DRS_STENCILENABLE, TRUE);
		gfxSetRenderState(D3DRS_STENCILFUNC, gfxCompareAlways);
		gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_INCR);
		gfxSetRenderState(D3DRS_STENCILREF, 1);
	}
	gfxRenderState::SetZWriteEnable(false);
	if (stencil)
		gfxSetRenderState(D3DRS_COLORWRITEENABLE, 0);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::FUN_005ee8f0(0.0f);
	gfxRenderState::SetCull(gfxCullCounterClockwise);
	if (!stencil) {
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		gfxRenderState::SetBlendOp(gfxBlendOpReverseSubtract);
	}

	Vector3 vertices[gfxEdgePacket::MaxVertices];
	Vector3 normals[gfxEdgePacket::MaxVertices];
	int i;
	for (i = 0; i < PacketCount; i++) {
		Packets[i].GetVertices(bones, vertices);
		Packets[i].GetNormals(vertices, normals);
		Packets[i].DrawVolume(light, distance, bones, frontColor, backColor, frontCapColor, backCapColor, drawCaps, vertices,
			normals, drawCaps, true, false);
	}

	gfxRenderState::SetCull(gfxCullClockwise);
	if (stencil)
		gfxSetRenderState(D3DRS_STENCILPASS, D3DSTENCILOP_DECR);
	else
		gfxRenderState::SetBlendOp(gfxBlendOpAdd);
	// The vertices and normals are those of the last packet: right only if there is one.
	for (i = 0; i < PacketCount; i++)
		Packets[i].DrawVolume(light, distance, bones, frontColor, backColor, frontCapColor, backCapColor, drawCaps, vertices,
			normals, drawCaps, false, true);
}

// 0x005ECAA0
gfxEdgeModel *gfxEdgeModel::Create(const char *name)
{
	Stream *stream = ASSETP->Open(name, "em", false, true);
	gfxEdgeModel *model = Create(stream, name);
	if (stream)
		stream->Close();
	return model;
}

// LINK merged what follows with functions of other files.
// 0x005E26A0
gfxPlainModel::gfxPlainModel()
{
	Model = 0;
}
