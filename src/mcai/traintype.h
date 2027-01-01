// All names are ours, and so is the name of the file.
#ifndef MCAI_TRAINTYPE_H
#define MCAI_TRAINTYPE_H

#include "mclevel/cullable.h"
#include "vector/matrix34.h"

class gfxModel;
class phArchetype;

// Sets the state that the trains are drawn with.
class mcTrainTypeManager : public mcCullableManagerOf<mcTrainTypeManager> {
public:
	mcTrainTypeManager();                                // 0x004F6F50
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension) { return 0; }
	virtual void Begin(int pass);                        // 0x004F6E10
	virtual void End(int pass);                          // 0x004F6E90
	virtual void Draw(int pass) { mcCullableManager::Draw(pass); }
};

// The models of a carriage.
class mcTrainType : public mcCullableType {
public:
	enum { MODEL_BODY, MODEL_HEADLIGHTS, NumModels };
	enum { MaxName = 32 };

	mcTrainType();                                       // 0x004F6ED0
	virtual ~mcTrainType();                              // 0x004F6F30

	void LoadModels(const char *name);                   // 0x004F6BE0
	void Unload();                                       // 0x004F6BA0
	float GetHalfLength() const { return HalfLength; }

	phArchetype *Archetype;                              // +0x2C
	gfxModel *Models[NumModels];                         // +0x30
	Matrix34 Glow;                                       // +0x38, where the headlights are
	bool HasGlow;                                        // +0x68
	char ModelName[MaxName];                             // +0x69
	float HalfLength;                                    // +0x8C
	float HalfWidth;                                     // +0x90
};

#endif
