// The file names are bangertype.h and bangertype.cpp. The keywords of the files name many members; the other names are ours, but for
// GetTypeName they follow dgBangerData in OpenMM2, code/midtown2/dg/dgbanger.h (GPL-3.0), where it has the same thing.
#ifndef MCBANGER_BANGERTYPE_H
#define MCBANGER_BANGERTYPE_H

#include "data/base.h"
#include "data/string.h"
#include "vector/matrix34.h"
#include "vector/vector3.h"

class crAnimation;
class crSkeletonData;
class datBaseTokenizer;
class gfxModel;
class gfxTexture;
class mcBangerBirthRule;
class mcImpactSoundFx;
class mcTimedSoundFx;

// One of the pieces that a type breaks into.
class mcBangerPartType {
public:
	mcBangerPartType();
	~mcBangerPartType();

	void SetName(const char *name);
	const char *GetName() const { return Name; }
	Vector3 GetOffset() const { return Offset; }
	void SetOffset(Vector3 offset) { Offset = offset; }

	char *Name;                                          // +0x00
	Vector3 Offset;                                      // +0x04
};

// The pane of glass that a type has.
struct mcBangerGlass {
	gfxTexture *Texture;                                 // +0x00
	Matrix34 Matrix;                                     // +0x04
	float Width;                                         // +0x34
	float Height;                                        // +0x38
	int Columns;                                         // +0x3C, a guess
	int Rows;                                            // +0x40
	float Unknown44;
	float Unknown48;
};

// What all bangers with the same model have in common.
class mcBangerType : public datBase {
public:
	enum { SPARK, EXPLOSION, GLASS };                    // for HasEffect
	enum { MaxParticles = 8 };
	enum { LOCK_BREAK_PITCH = 1, LOCK_IMPACT_PITCH = 2, LOCK_BUMP_PITCH = 4 };

	mcBangerType();
	virtual ~mcBangerType();

	void Init(const char *name);                         // for a race: the name is that of the model and of the animation
	void Load(datBaseTokenizer &tokenizer);
	void LoadTune(const char *folder, const char *subFolder);
	const char *GetName() const { return Name; }

	char *Name;                                          // +0x04
	unsigned short RefCount;                             // +0x08
	char Animated;                                       // +0x0A
	char NumParts;                                       // +0x0B
	crSkeletonData *Skeleton;                            // +0x0C
	crAnimation *Animation;                              // +0x10
	float AnimSpeed;                                     // +0x14
	mcBangerPartType **Parts;                            // +0x18
	gfxModel *ParticleModels[MaxParticles];              // +0x1C
	gfxTexture *ParticleTextures[MaxParticles];          // +0x3C
	Vector3 ParticleOffsets[MaxParticles];               // +0x5C
	mcBangerBirthRule *BirthRules[MaxParticles];         // +0xBC
	int NumParticles;                                    // +0xDC
	bool Constrained;                                    // +0xE0
	int TranslationDOF;                                  // +0xE4
	Vector3 TranslationDir;                              // +0xE8
	int RotationDOF;                                     // +0xF4
	Vector3 RotationDir;                                 // +0xF8
	float RotationLim;                                   // +0x104
	Vector3 UnknownAxis108;                              // +0x108, at a right angle to RotationDir
	Vector3 UnknownAxis114;                              // +0x114, the third axis: where the other end of the thing is
	float RotationRestore;                               // +0x120
	mcTimedSoundFx *BreakSound;                          // +0x124
	mcImpactSoundFx *ImpactSound;                        // +0x128
	mcImpactSoundFx *BumpSound;                          // +0x12C
	mcTimedSoundFx *ParticleSound;                       // +0x130, or SparkSound
	unsigned char LockPitch;                             // +0x134
	mcBangerBirthRule *Spark;                            // +0x138
	unsigned int Effects;                                // +0x13C, a bit for each
	mcBangerGlass *Glass;                                // +0x140
	unsigned char FixedObject;                          // +0x144
	unsigned char Obstacle;                             // +0x145
	unsigned char GfxOnly;                              // +0x146
	unsigned char Drivable;                             // +0x147
	unsigned char Far;                                  // +0x148

	float GetRotationLim() const { return RotationLim; }
	bool HasEffect(int effect) const { return (Effects >> effect & 1) != 0; }

private:
	void SetName(const char *name)
	{
#line 150 "..\\mcbanger/bangertype.h"
		Name = StringDuplicate(name, __FILE__, __LINE__);
	}
	static void FixAngles(crAnimation *animation);
};

#endif
