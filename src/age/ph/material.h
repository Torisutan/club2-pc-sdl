#ifndef PH_MATERIAL_H
#define PH_MATERIAL_H

class Stream;
class datBaseTokenizer;
struct datResource;

// Names of phMaterial, phMaterialMgr and their methods: OpenMM2, code/midtown2/ph/phmaterial.h and phmaterialmgr.h (GPL-3.0).
// lvlMaterial is from code/midtown2/lvl/lvlmaterial.h, whose members are in the same order. Elasticity, Friction and the type
// names are in the exe. Midtown Madness 2 has nothing between phMaterial and lvlMaterial: phMaterialSound is our name.

// Our name. All that is left of it is its virtual destructor.
class phMaterialBase {
public:
	virtual ~phMaterialBase() {}
};

// How a surface behaves in a collision.
class phMaterial : public phMaterialBase {
public:
	enum { BASE, SOUND, SURFACE };

	phMaterial();
	phMaterial(datResource &resource);
	virtual ~phMaterial();

	virtual void Copy(const phMaterial &material);
	virtual void Load(datBaseTokenizer &tokenizer);
	virtual void LoadData(datBaseTokenizer &tokenizer);	// our name
	virtual void Save(datBaseTokenizer &tokenizer);
	virtual void SaveType(datBaseTokenizer &tokenizer);	// our name
	virtual void SaveData(datBaseTokenizer &tokenizer);	// our name
	virtual void LoadBinary(Stream *stream);
	virtual void SaveBinary(Stream *stream);

	static int LoadType(datBaseTokenizer &tokenizer);	// our name

	void SetName(const char *name);
	void CopyFromMgr();	// our name

	float GetFriction() const { return Friction; }
	float GetElasticity() const { return Elasticity; }
	void SetFriction(float friction);
	void SetElasticity(float elasticity);

	int Type;                            // +0x04, BASE and so on
	char Name[32];                       // +0x08
	float Elasticity;                    // +0x28
	float Friction;                      // +0x2C
};

// A material with an effect and a sound.
class phMaterialSound : public phMaterial {
public:
	phMaterialSound();
	phMaterialSound(datResource &resource);
	virtual ~phMaterialSound();

	virtual void Copy(const phMaterial &material);
	virtual void LoadData(datBaseTokenizer &tokenizer);
	virtual void SaveData(datBaseTokenizer &tokenizer);
	virtual void LoadBinary(Stream *stream);
	virtual void SaveBinary(Stream *stream);

	short Effect;                        // +0x30, -1 is none
	short Sound;                         // +0x32, -1 is none
};

// A material to drive on.
class lvlMaterial : public phMaterialSound {
public:
	enum { TYPE = SURFACE };

	lvlMaterial();
	lvlMaterial(datResource &resource);
	virtual ~lvlMaterial();

	virtual void Copy(const phMaterial &material);
	virtual void LoadData(datBaseTokenizer &tokenizer);
	virtual void SaveData(datBaseTokenizer &tokenizer);

	float GetDrag() const { return Drag; }
	float GetWidth() const { return Width; }
	float GetHeight() const { return Height; }
	float GetDepth() const { return Depth; }
	int GetPtxIndex(int effect) const { return PtxIndex[effect]; }
	float GetPtxThreshold(int effect) const { return PtxThreshold[effect]; }

	float Drag;                          // +0x34
	float Width;                         // +0x38, of the bumps
	float Height;                        // +0x3C
	float Depth;                         // +0x40
	short PtxIndex[2];                   // +0x44, -1 is none
	float PtxThreshold[2];               // +0x48
	short SndFx;                         // +0x50
	short Unknown52;                     // +0x52
};

#endif
