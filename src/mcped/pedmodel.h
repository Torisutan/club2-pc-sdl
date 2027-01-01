// The file name is pedmodel.cpp. All names are ours. Only what other files use is declared, but for the sizes.
#ifndef MCPED_PEDMODEL_H
#define MCPED_PEDMODEL_H

#include "cranimation/skeleton.h"
#include "mclevel/cullable.h"
#include "vector/matrix34.h"

class crAnimation;
class crRagdollType;
class crSkeletonData;
class gfxTexture;
class mcPed;
class mcPedModel;
class gfxModel;
class phArchetype;
class snd3DControl;

// The files of a person.
struct mcPedModelData {
	enum { NUM_LODS = 3, NUM_ANIMATIONS = 32 };

	// See FindPedAnimation for the names of all of them.
	enum {
		ANIM_WALK = 3,
		ANIM_RUN = 4,
		ANIM_ALERT = 5,
		ANIM_JUMP_LEFT = 6,
		ANIM_JUMP_RIGHT = 7,
		ANIM_HIT_GROUND = 20,
		ANIM_READY = 21,
		ANIM_START = 22,
		ANIM_GO = 23,
		ANIM_STAND = 24,
		ANIM_WAVE_OFF = 25,
		ANIM_DRAW_GUN = 26
	};

	mcPedModelData();                                    // 0x00546DD0
	~mcPedModelData();                                   // 0x00546E40

	void SetArchetype(phArchetype *archetype);           // 0x00546E00

	crAnimation *GetAnimation(int index) const
	{
		if (!Animations[index])
			return Animations[0];
		return Animations[index];
	}

	crSkeletonData *Skeleton;                            // +0x00
	gfxModel *Lods[NUM_LODS];                                    // +0x04
	crAnimation *Animations[NUM_ANIMATIONS];                        // +0x10
	phArchetype *Archetype;                         // +0x90
	crRagdollType *Ragdoll;                              // +0x94
};

// What all people with the same model have in common.
class mcPedModelType : public mcCullableType {
public:
	enum { MAX_VARIANTS = 5 };

	mcPedModelType();                                    // 0x00542340
	virtual ~mcPedModelType();                           // 0x00542380
	virtual void Load(const char *folder, const char *name, const char *extension);	// 0x00541C80

	void AddVariant(const char *name);                   // 0x005420E0

	void ApplyVariant(int variant, gfxModel *model);
	void Draw(mcPedModel *model, int pass);

	mcPedModelData *Data;                                // +0x2C
	gfxTexture *Texture;                                 // +0x30, that of the model
	int NumVariants;                                     // +0x34, with other textures
	gfxTexture *Variants[MAX_VARIANTS];                  // +0x38
	int Female;                                          // +0x4C
	snd3DControl *ImpactSound;                           // +0x50
};

// Has all types.
class mcPedModelManager : public mcCullableManagerOf<mcPedModelManager> {
public:
	mcPedModelManager();                                 // 0x00542130
	virtual mcPedModelType *Get(const char *folder, const char *name, const char *extension);	// 0x005424E0
	virtual ~mcPedModelManager();
	virtual void Begin(int pass);
	virtual void End(int pass);
	virtual void Draw(int pass) { mcCullableManager::Draw(pass); }	// 0x00541AC0

	mcCullable **Unknown24;                              // +0x24, one for each part of the city, a guess
};

class mcPedModel : public mcCullable {
public:
	mcPedModel();                                        // 0x00542530
	virtual ~mcPedModel();                               // 0x005421D0
	virtual void Draw(int pass);                         // 0x00542600
	virtual const Vector3 &GetCenter();
	virtual float GetRadius() { return 1.0f; }           // 0x00542220

	void Reset();
	void SetType(mcPedModelType *type);
	void SetVariant(int variant);
	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }	// not inlined at 0x00542C40
	void Update();                                       // 0x00542230

	// Of the animation that the person plays.
	bool HasOwnMovement() const;                         // the mover does what the root does in the animation
	int GetAnimation() const;
	int GetFrame() const;
	bool IsRagdollActive() const;

	mcPedModelType *GetType() const { return (mcPedModelType *)Type; }
	const Vector3 &GetPosition() const { return Matrix.d; }

	mcPed *Ped;                                          // +0x14
	int Unknown18;                                       // +0x18, -1
	int Unknown1C;
	crSkeleton Skeleton;                                 // +0x20
	Matrix34 Matrix;                                     // +0x40
	char Variant;                                        // +0x70
	bool Changed;                                        // +0x71, since it was last drawn

private:
	void SwapBuffers();
};

#endif
