#ifndef GFX_MODEL_H
#define GFX_MODEL_H

#include "gfx/rstate.h"
#include "vector/vector3.h"

class gfxCPVChannel;
class gfxGeometry;
class gfxShader;
class gfxShaderLoader;
class datBaseTokenizer;
struct IDirect3DIndexBuffer9;
struct IDirect3DVertexBuffer9;
struct IDirect3DVertexDeclaration9;
struct IDirect3DVertexShader9;

// The names of the class, its constructor and Load are from fireboyd78, the other names are ours.
class gfxModel {
public:
	// flags: how to load a model.
	enum {
		NoShaders = 1,
		Instanced = 2,
		Unknown10 = 0x10,
		Unlit = 0x20,
		Binary = 0x40,
		NoTextures = 0x80,
	};

	gfxModel();
	~gfxModel();

	bool Load(const char *dir, const char *name, unsigned int flags, unsigned int fvf, gfxShaderLoader *loader);
	int Release();										// returns how many users are left

	// Draws each part with its shader. Without shaders, with what is set already.
	void Draw(gfxShader **shaders, int pass);
	void Draw(const gfxCPVChannel *cpv, gfxShader **shaders, int pass);
	void Draw(const Matrix44 *bones, gfxShader **shaders, int pass);
	void Draw(const Matrix34 *bones, gfxShader **shaders, int pass);
	void Draw(const Matrix34 &world)                     // not inlined at 0x004AD7E0
	{
		gfxRenderState::SetWorld(world);
		Draw(Shaders, 0);
	}

	void Draw(const gfxCPVChannel *cpv) { Draw(cpv, Shaders, 0); }	// not inlined at 0x00521FC0

	int GetVertexCount() const;
	Vector3 &GetVertex(Vector3 &position, int vertex) const;

	unsigned char ShaderCount;                           // +0x00
	unsigned char BoneCount;                             // +0x01, 0 if not skinned
	unsigned short RefCount;                             // +0x02
	gfxShader **Shaders;                                 // +0x04
	gfxGeometry **Geometries;                            // +0x08, one for each shader
	IDirect3DVertexBuffer9 *VertexBuffer;                // +0x0C
	IDirect3DVertexShader9 *VertexShader;                // +0x10
	union {                                              // +0x14
		IDirect3DVertexDeclaration9 *Declaration;
		unsigned int DeclarationFvf;                     // the same as Fvf if there is no declaration
	};
	unsigned short Fvf;                                  // +0x18
	unsigned short Stride;                               // +0x1A
	IDirect3DIndexBuffer9 *IndexBuffer;                  // +0x1C
	Vector4 Sphere;                                      // +0x20, around the vertices: the centre, and in w the radius

private:
	// Makes the buffers the current ones, and with set those of the device.
	void Bind(bool set) const;
	void ReadVertex(void *buffer, int size, int vertex, unsigned int part) const;
	bool Read(datBaseTokenizer &t, unsigned int flags, unsigned int fvf, bool binary, int version, gfxShaderLoader *loader);	// 0x005F2C80
};

// If it is set, it sets the vertex declaration and shader of a model in place of Bind.
extern void (*gfxModelBindHook)(int fvf);				// 0x0085AE5C

// Loads a model of a folder, or returns the one that is loaded already. fvf: what a vertex has, as in Direct3D. Our names.
gfxModel *gfxGetModel(const char *folder, const char *name, int, unsigned int fvf);	// 0x005F3D30
gfxModel *gfxGetModel(const char *name, int, unsigned int fvf);	// 0x005F3E50, from the folder model
extern int gfxModelHeap;                                // 0x0067552C, for the models that are read, our name

void gfxReleaseModel(gfxModel *model);                   // 0x005F3DB0

// Removes the models that are gone from the table of names. Our name.
void gfxPruneModels();

// Empties that table. Our name.
void gfxResetModelHash();

#endif
