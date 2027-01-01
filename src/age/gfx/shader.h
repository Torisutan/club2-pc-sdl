// The file name is shader.c; the names are ours.
#ifndef GFX_SHADER_H
#define GFX_SHADER_H

class gfxMaterial;
class gfxTexture;

// How to draw a part of a model.
class gfxShader {
public:
	gfxShader(const char *name);
	~gfxShader();

	// Before and after a part of a model is drawn. The parameter is not used.
	bool Begin(int pass);
	void End();

	// While a model loads these are the names of the textures.
	union {
		gfxTexture *Texture0;                            // +0x00
		const char *Name0;
	};
	union {
		gfxTexture *Texture1;                            // +0x04
		const char *Name1;
	};
	gfxMaterial *Material;                               // +0x08
};

// Makes the shaders of a model while it loads. A game can have its own kind.
class gfxShaderLoader {
public:
	virtual gfxShader *Create(const char *name);
	virtual void SetAttribute(gfxShader *shader, const char *name, const char *value);
	virtual void SetVariable(const char *name, const char *value);
	virtual void ClearVariable(const char *name);
	virtual void LoadTextures(gfxShader *shader);
	virtual int GetDrawOrder(gfxShader *shader);
	virtual void SetMaterial(gfxShader *shader, gfxMaterial *material);
};

// These are in shaderpass.c. The two functions take the place of what Begin and End do; 0 for none.
extern void (*gfxBeginShader)(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1);	// 0x0085B34C
extern void (*gfxEndShader)(gfxMaterial *material, gfxTexture *texture0, gfxTexture *texture1);	// 0x0085B350
extern bool gfxDisableNextStage;						// 0x00675534

#endif
