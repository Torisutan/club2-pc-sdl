#ifndef PH_SURFACE_H
#define PH_SURFACE_H

#include "core/new.h"
#include "ph/materialmgr.h"

// The materials of the level are all lvlMaterials.
class lvlMaterialMgr : public phMaterialMgr {
public:
	lvlMaterialMgr(int maxMaterials);
	virtual ~lvlMaterialMgr();
	virtual phMaterial *Load(datBaseTokenizer &tokenizer);
	virtual phMaterial *Load(Stream *stream);
	virtual void Place(datResource &resource);

	lvlMaterial *Find(const char *name) const;

	static phMaterialMgr *CreateInstance(int maxMaterials);
	static phMaterialMgr *GetInstance()	// not inlined at 0x005A0EC0
	{
#line 80 "..\\phcore/surface.h"
		if (!Instance)
			Instance = NEW lvlMaterialMgr(100);
		return Instance;
	}
	static void DeleteInstance();

	static lvlMaterial *Default;         // our name
};

#endif
