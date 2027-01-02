// For the names see model.h. The file name is in the exe.
#include "gfx/model.h"
#include "gfx/cpv.h"
#include "gfx/fvf.h"
#include "gfx/geometry.h"
#include "gfx/shader.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/hash.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include <SDL3/SDL_stdinc.h>
#include <string.h>
#include "gfx/color.h"
#include "gfx/material.h"
#include "gfx/matlib.h"
#include "data/string.h"
#include "vector/vector2.h"


void (*gfxModelBindHook)();
static HashTable ModelHash(0);
int gfxModelHeap = 2;									// 0x0067552C
const char *ModelFolder = "mod";							// also the extension of the files

// 0x005F2520
gfxModel::gfxModel()
{
	ShaderCount = 0;
	Geometries = 0;
	Shaders = 0;
	VertexBuffer = 0;
	IndexBuffer = 0;
	Positions = 0;
	Vertices.Array = 0;
	RefCount = 1;
}

// 0x005F2540
void gfxModel::Bind() const
{
	if (gfxModelBindHook)
		gfxModelBindHook();
	else
		gfxRenderState::SetVertexProgram(Program);
	gfxSetVertexArray(Vertices);
}

// 0x005F25F0
void gfxModel::Draw(gfxShader **shaders, int pass)
{
	Bind();
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			Geometries[i]->Draw();
			if (shaders)
				shaders[i]->End();
		}
	}
}

// 0x005F2650
void gfxModel::Draw(const gfxCPVChannel *cpv, gfxShader **shaders, int pass)
{
	gfxSetColors(gfxCpvBuffer, cpv->Offset);
	Bind();
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			cpv = Geometries[i]->Draw(cpv);
			if (shaders)
				shaders[i]->End();
		}
	}
}

// 0x005F26D0
void gfxModel::Draw(const Matrix44 *bones, gfxShader **shaders, int pass)
{
	Bind();
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			Geometries[i]->DrawSkinned(bones);
			if (shaders)
				shaders[i]->End();
		}
	}
}

// 0x005F2760
void gfxModel::Draw(const Matrix34 *bones, gfxShader **shaders, int pass)
{
	Bind();
	for (int i = 0; i < ShaderCount; i++) {
		if (!shaders || shaders[i]->Begin(pass)) {
			Geometries[i]->DrawSkinned(bones);
			if (shaders)
				shaders[i]->End();
		}
	}
}


// 0x005F27F0
static void Quantize(float &value)
{
	value = (int)(value * 16.0f) / 16.0f;
}


// 0x005F2810
static void ComputeSphere(const Vector3 *vertices, int count, Vector4 &sphere)
{
	Vector3 sum;
	sum.Zero();
	Vector3 largest(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	for (int i = 0; i < count; i++) {
		sum.Add(vertices[i]);
		Vector3 size;
		size = vertices[i];
		size.Abs(size);
		largest.TakeMax(size);
	}
	Vector3 center(sum);
	center.InvScale((float)count);
	Quantize(center.x);
	Quantize(center.y);
	Quantize(center.z);
	largest.Subtract(center);
	sphere.x = center.x;
	sphere.y = center.y;
	sphere.z = center.z;
	sphere.w = largest.x > largest.y ? (largest.x > largest.z ? largest.x : largest.z) : (largest.y > largest.z ? largest.y : largest.z);
}

// 0x005F29A0
int gfxModel::GetVertexCount() const
{
	int count = 0;
	for (int i = 0; i < ShaderCount; i++)
		count += Geometries[i]->VertexCount;
	return count;
}

// 0x005F2A20, with 0x005F29C0
Vector3 &gfxModel::GetVertex(Vector3 &position, int vertex) const
{
	for (int i = 0; i < ShaderCount; i++) {
		if (vertex < Geometries[i]->VertexCount) {
			position = Positions[Geometries[i]->FindVertex(vertex)];
			break;
		}
		vertex -= Geometries[i]->VertexCount;
	}
	return position;
}

// 0x005F2A40
void gfxResetModelHash()
{
	ModelHash.Init(101);
}

// 0x005F2A60
void gfxPruneModels()
{
	int count = ModelHash.DeleteAllData(0);
	if (count)
		Displayf("Pruned %d null entries from gfxModel hashtable", count);
}

// The colours in the file are in blocks, those of the last one come first in the buffer.
struct CpvBlock {
	int Count;
	CpvBlock *Next;
	unsigned int Colors[1];
};

// 0x005F2A80
gfxCPVChannel *gfxCPVChannel::Load(const char *dir, const char *name, const gfxModel *)
{
	Stream *file = ASSETP->Open(dir, name, "xbcpv", false, true);
	if (!file)
		return 0;
	unsigned int value;
	file->ReadInt(&value, 1);
	if (value != MAKE_MAGIC('C', 'P', 'V', '1')) {
		Errorf("gfxCPVChannel::Load(%s/%s) - bad version", dir, name);
		file->Close();
		return 0;
	}
	file->ReadInt(&value, 1);
	int total = 0;
	CpvBlock *first = 0;
	for (unsigned int i = 0; i < value; i++) {
		int count;
		file->ReadInt(&count, 1);
		total += count;
		CpvBlock *block = (CpvBlock *)alloca(count * sizeof(unsigned int) + 8);
		block->Count = count;
		block->Next = first;
		first = block;
		file->ReadInt(block->Colors, count);
	}
	gfxCPVChannel *channel = NEW gfxCPVChannel;
	glBindBuffer(GL_ARRAY_BUFFER, gfxCpvBuffer);
	while (first) {
		CpvBlock *next = first->Next;
		total -= first->Count;
		glBufferSubData(GL_ARRAY_BUFFER, channel->Offset + total * sizeof(unsigned int), first->Count * sizeof(unsigned int), first->Colors);
		gfxCpvBufferUsed += first->Count * sizeof(unsigned int);
		first = next;
	}
	file->Close();
	return channel;
}

// 0x005F2BF0
gfxModel::~gfxModel()
{
	for (int i = 0; i < ShaderCount; i++) {
		delete Shaders[i];
		delete Geometries[i];
	}
	delete[] Geometries;
	delete[] Shaders;
	gfxDeleteVertexArray(Vertices);
	gfxDeleteBuffer(VertexBuffer);
	gfxDeleteBuffer(IndexBuffer);
	EnterStringHeap();
	delete[] Positions;
	LeaveStringHeap();
}


const char *DAT_0085ae58;

extern int CurrentHeap;

extern int Ps2BoneCount;

enum { IllumEmit, IllumDiffuse };

enum { AttributeBool, AttributeInt, AttributeFloat, AttributeVector, AttributeString };

static inline unsigned int GetTexSetCount(unsigned int fvf) { return fvf >> 8 & 0xf; }

// 0x005F2C80
bool gfxModel::Read(datBaseTokenizer &t, unsigned int flags, unsigned int fvf, bool binary, int version, gfxShaderLoader *loader)
{
	int heap = CurrentHeap;
	CurrentHeap = gfxModelHeap;

	int vertexCount = (unsigned short)t.MatchInt("verts:");
	int normalCount = (unsigned short)t.MatchInt("normals:");
	int colorCount = t.MatchInt("colors:");
	int tex1Count = t.MatchInt("tex1s:");
	int tex2Count = t.MatchInt("tex2s:");
	if (!fvf) {
		fvf = gfxFvfPosition;
		if (normalCount > 1)
			fvf |= gfxFvfNormal;
		if (colorCount > 1)
			fvf |= gfxFvfColor;
		if (tex1Count > 1) {
			if (tex2Count > 1)
				fvf |= gfxFvfTex2;
			else
				fvf |= gfxFvfTex1;
		}
	}
	if (fvf & gfxFvfTex1 && tex2Count > 1) {
		fvf &= ~gfxFvfTex1;
		fvf |= gfxFvfTex2;
	}
	t.MatchInt("tangents:");
	ShaderCount = (unsigned char)t.MatchInt("materials:");
	t.MatchInt("adjuncts:");
	t.MatchInt("primitives:");
	BoneCount = (unsigned char)t.MatchInt("matrices:");
	if (BoneCount == 1)
		BoneCount = 0;
	if (version >= 10) {
		if (t.MatchInt("reskins:") <= 1)
			flags |= Unlit;
	}
	Ps2BoneCount = BoneCount;

	EnterStringHeap();
	Vector3 *vertices = NEW Vector3[vertexCount];
	Vector4 color;
	for (int i = 0; i < vertexCount; i++)
		t.MatchVector("v", vertices[i]);
	Vector3 *normals = NEW Vector3[normalCount];
	for (int i = 0; i < normalCount; i++)
		t.MatchVector("n", normals[i]);
	unsigned int *colors = NEW unsigned int[colorCount];
	for (int i = 0; i < colorCount; i++) {
		t.MatchVector("c", color);
		colors[i] = PackColor(color);
	}
	Vector2 *tex1s = NEW Vector2[tex1Count ? tex1Count : 1];	// the vertices ask for the first one even if there is none
	tex1s[0].Zero();
	for (int i = 0; i < tex1Count; i++)
		t.MatchVector("t1", tex1s[i]);
	Vector2 *tex2s = NEW Vector2[tex2Count ? tex2Count : 1];
	tex2s[0].Zero();
	for (int i = 0; i < tex2Count; i++)
		t.MatchVector("t2", tex2s[i]);
	LeaveStringHeap();

	Shaders = flags & NoShaders ? 0 : NEW gfxShader *[ShaderCount];
	EnterStringHeap();
	int *packetCounts = NEW int[ShaderCount];
	int *drawOrders = NEW int[ShaderCount];
	LeaveStringHeap();

	for (int i = 0; i < ShaderCount; i++) {
		t.GetDelimiter("mtl");
		char name[128];
		t.GetToken(name, sizeof(name));
		if (Shaders) {
			Shaders[i] = loader->Create(name);
			loader->SetAttribute(Shaders[i], "$name", name);
		}
		t.GetDelimiter("{");
		packetCounts[i] = t.MatchInt("packets:");
		drawOrders[i] = 64;
		if (DAT_0085ae58 && strcmp(name + strlen(name) - strlen(DAT_0085ae58), DAT_0085ae58) == 0)
			drawOrders[i] = 0xffff;
		t.MatchInt("primitives:");
		int textureCount = t.MatchInt("textures:");

		t.GetDelimiter("illum:");
		int illum;
		if (binary)
			illum = t.GetInt();
		else {
			char token[16];
			t.GetToken(token, sizeof(token));
			if (strcmp(token, "emit") == 0)
				illum = IllumEmit;
			else
				illum = strcmp(token, "diffuse") == 0 ? IllumDiffuse : IllumEmit;
		}

		gfxMaterial material;
		if (binary) {
			t.MatchVector("ambient:", material.Ambient);
			t.MatchVector("diffuse:", material.Diffuse);
			t.MatchVector("specular:", material.Specular);
		}
		else {
			t.MatchVector("ambient:", (Vector3 &)material.Ambient);
			t.MatchVector("diffuse:", (Vector3 &)material.Diffuse);
			t.MatchVector("specular:", (Vector3 &)material.Specular);
		}
		material.Diffuse.w = 1.0f;
		if (illum == IllumEmit) {
			material.Emissive = material.Diffuse;
			material.Diffuse.Zero();
		}
		material.Ambient.Zero();

		if (Shaders) {
			loader->SetAttribute(Shaders[i], "$tex0", "none");
			loader->SetAttribute(Shaders[i], "$tex1", "none");
		}
		for (int j = 0; j < textureCount; j++) {
			t.GetDelimiter("texture:");
			if (!binary)
				t.GetInt();
			char texture[64];
			t.GetToken(texture, sizeof(texture));
			if (Shaders)
				loader->SetAttribute(Shaders[i], j ? "$tex1" : "$tex0", texture);
		}

		if (version >= 10) {
			int attributeCount = t.MatchInt("attributes:");
			for (int k = 0; k < attributeCount; k++) {
				int type;
				if (binary)
					type = t.GetInt();
				else {
					char token[32];
					t.GetToken(token, sizeof(token));
					if (strcmp(token, "bool") == 0)
						type = AttributeBool;
					else if (strcmp(token, "int") == 0)
						type = AttributeInt;
					else if (strcmp(token, "float") == 0)
						type = AttributeFloat;
					else
						type = strcmp(token, "vector") == 0 ? AttributeVector : AttributeString;
				}
				char attribute[32];
				t.GetToken(attribute, sizeof(attribute));
				int length = strlen(attribute);
				if (length && attribute[length - 1] == ':')
					attribute[length - 1] = 0;
				if (type == AttributeBool)
					t.GetInt();
				else if (type == AttributeInt) {
					int value = t.GetInt();
					if (stricmp(attribute, "draworder") == 0)
						drawOrders[i] = value;
				}
				else if (type == AttributeFloat) {
					float value = t.GetFloat();
					if (stricmp(attribute, "shininess") == 0)
						material.Power = value;
				}
				else if (type == AttributeVector) {
					Vector4 value;
					t.GetVector(value);
				}
				else if (type == AttributeString) {
					char value[128];
					t.GetToken(value, sizeof(value));
				}
			}
		}
		if (Shaders)
			loader->SetMaterial(Shaders[i], gfxCopyMaterial(material));
		t.GetDelimiter("}");
	}

	Geometries = NEW gfxGeometry *[ShaderCount];
	if (fvf & gfxFvfPositionMask)
		ComputeSphere(vertices, vertexCount, Sphere);
	for (int i = 0; i < ShaderCount; i++)
		Geometries[i] = gfxGeometry::Create(t, binary ? version : 0, (flags >> 1 & 1) != 0, (flags >> 4 & 1) != 0, packetCounts[i],
			fvf & gfxFvfPositionMask ? vertices : 0, fvf & gfxFvfNormal ? normals : 0, fvf & gfxFvfColor ? colors : 0,
			GetTexSetCount(fvf) ? tex1s : 0, GetTexSetCount(fvf) > 1 ? tex2s : 0,
			BoneCount ? (flags & Unlit ? 1 : 3) : 0, 0, 0);

	EnterStringHeap();
	delete[] vertices;
	delete[] normals;
	delete[] colors;
	delete[] tex2s;
	delete[] tex1s;
	delete[] packetCounts;
	LeaveStringHeap();
	t.GetStream()->Close();

	char path[128];
	strcpy(path, t.Name);
	char *model = path + strlen(path);
	while (model > path) {
		if (model[-1] == '.')
			model[-1] = 0;
		else if (model[-1] == '/' || model[-1] == '\\')
			break;
		model--;
	}
	if (Shaders) {
		loader->SetVariable("$model", model);
		loader->SetVariable("$normals", fvf & gfxFvfNormal ? "1" : "0");
		loader->SetVariable("$cpvs", fvf & gfxFvfColor ? "1" : "0");
		int texSets = GetTexSetCount(fvf);
		loader->SetVariable("$texsets", texSets == 2 ? "2" : texSets == 1 ? "1" : "0");
		loader->SetVariable("$skinned", BoneCount ? "1" : "0");
		for (int i = 0; i < ShaderCount; i++) {
			if (flags & NoTextures) {
				FUN_00614ab0(Shaders[i]->Name0);
				Shaders[i]->Name0 = 0;
				FUN_00614ab0(Shaders[i]->Name1);
				Shaders[i]->Name1 = 0;
			}
			else
				loader->LoadTextures(Shaders[i]);
			int order = loader->GetDrawOrder(Shaders[i]);
			if (order)
				drawOrders[i] = order;
		}
		if (!(flags & Instanced)) {
			for (int i = 0; i < ShaderCount; i++) {
				for (int j = i + 1; j < ShaderCount; j++) {
					if (drawOrders[j - 1] > drawOrders[j]) {
						gfxShader *shader = Shaders[j - 1];
						Shaders[j - 1] = Shaders[j];
						Shaders[j] = shader;
						gfxGeometry *geometry = Geometries[j - 1];
						Geometries[j - 1] = Geometries[j];
						Geometries[j] = geometry;
						int order = drawOrders[j - 1];
						drawOrders[j - 1] = drawOrders[j];
						drawOrders[j] = order;
					}
				}
			}
		}
		loader->ClearVariable("$skinned");
		loader->ClearVariable("$texsets");
		loader->ClearVariable("$cpvs");
		loader->ClearVariable("$normals");
		loader->ClearVariable("$model");
	}
	EnterStringHeap();
	delete[] drawOrders;
	LeaveStringHeap();

	unsigned int actual = gfxGeometry::CreateBuffers(VertexBuffer, IndexBuffer, Positions);
	if (fvf != actual) {
		Warningf("Requested FVF and actual FVF from model do not match - correcting!!!!");
		fvf = actual;
	}
	static const gfxVertexLayout InstanceLayout = { false, true, 0, { 0, -1, 12, -1, -1, -1 } };
	static const gfxVertexLayout InstanceLayout2 = { false, true, 0, { 0, -1, 12, 20, -1, -1 } };
	static const gfxVertexLayout SkinnedLayout = { false, false, 0, { 0, 12, 28, -1, 16, -1 } };
	static const gfxVertexLayout Skinned3Layout = { false, false, 0, { 0, 12, 36, -1, 24, 16 } };
	gfxVertexLayout layout;
	Program = gfxVertexModel;
	if (flags & Instanced)
		layout = fvf & gfxFvfTex2 ? InstanceLayout2 : InstanceLayout;
	else if (BoneCount) {
		layout = flags & Unlit ? SkinnedLayout : Skinned3Layout;
		Program = flags & Unlit ? gfxVertexSkinned : gfxVertexSkinned3;
	}
	else
		layout = gfxMakeLayout(fvf);
	layout.Stride = (unsigned char)gfxGetVertexSize(fvf);
	gfxCreateVertexArray(Vertices, VertexBuffer, IndexBuffer, layout);
	CurrentHeap = heap;
	return true;
}

// 0x005F3AC0
bool gfxModel::Load(const char *dir, const char *name, unsigned int flags, unsigned int fvf, gfxShaderLoader *loader)
{
	Stream *file = ASSETP->Open(dir, name, ModelFolder, (flags & Binary) != 0, true);
	if (!file)
		return false;
	char header[14];
	file->Read(header, sizeof(header));
	header[13] = 0;
	if (memcmp(header, "version: 2.1", 12) == 0) {
		datBinTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, true, 10 + header[12] - '0', loader);
	}
	else if (strcmp(header, "version: 2.00") == 0) {
		datBinTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, true, 1, loader);
	}
	else if (strcmp(header, "version: 1.10") == 0) {
		datAsciiTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, false, 10, loader);
	}
	else {
		datAsciiTokenizer t;
		t.Init(name, file);
		return Read(t, flags, fvf, false, 0, loader);
	}
}

// 0x005F3C80
int gfxModel::Release()
{
	if (--RefCount == 0) {
		delete this;
		return 0;
	}
	return RefCount;
}

gfxModel *CreateModel(const char *dir, const char *name, unsigned int flags, unsigned int fvf);	// 0x005F3CB0, our name


// 0x005F3CB0
gfxModel *CreateModel(const char *dir, const char *name, unsigned int flags, unsigned int fvf)
{
	gfxModel *model = NEW gfxModel;
	gfxShaderLoader loader;
	if (model->Load(dir, name, flags, fvf, &loader))
		return model;
	delete model;
	return 0;
}

// 0x005F3D30
gfxModel *gfxGetModel(const char *folder, const char *name, int flags, unsigned int fvf)
{
	gfxModel *model = 0;
	if (!ModelHash.Access(name, (const void **)&model)) {
		model = CreateModel(folder, name, flags, fvf);
		ModelHash.Insert(name, model);
	}
	else if (model)
		model->RefCount++;
	return model;
}

// 0x005F3DB0
void gfxReleaseModel(gfxModel *model)
{
	if (!model)
		return;
	HashPosition position;
	if (ModelHash.GetFirstEntry(position)) {
		do {
			if (position.Data == model) {
				if (model->Release() == 0)
					ModelHash.Delete(position.Name);
				return;
			}
		} while (ModelHash.GetNextEntry(position));
	}
	Warningf("Failed to find model %p", model);
	if (--model->RefCount == 0)
		delete model;
}

// 0x005F3E50
gfxModel *gfxGetModel(const char *name, int flags, unsigned int fvf)
{
	return gfxGetModel("model", name, flags, fvf);
}
