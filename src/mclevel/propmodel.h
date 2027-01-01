// The file name is propmodel.cpp; the names are ours. Only what other files use is declared.
#ifndef MCLEVEL_PROPMODEL_H
#define MCLEVEL_PROPMODEL_H

#include "mclevel/cullable.h"

class Matrix34;
class mcLight;
class mcPropModelManager;
struct mcPropData;

// The model of an object that stands in the city.
class mcPropModel : public mcCullable {
public:
	enum { FLAG_FLASHING = 1, FLAG_FAR = 2, FLAG_ANIM_TEXTURE = 4 };

	mcPropModel();                                       // 0x00521F00
	virtual ~mcPropModel();                              // 0x00521C60
	virtual void Draw(int pass);                         // 0x00521D40
	virtual const Vector3 &GetPosition();                // 0x00521CD0
	virtual const Vector3 &GetCenter();                  // 0x005213B0

	void Init(const char *city, const char *name);       // 0x00521CE0
	void InitPart(const char *city, const char *name);   // 0x00521D10
	void SetMatrix(const Matrix34 *matrix, bool visibleFromFar);	// 0x00521D80, keeps the pointer
	void InitLights();                                   // 0x005212D0
	void FreeLights();                                   // 0x00521360

	void SetFlag(int flag, bool on)
	{
		if (on)
			Flags |= flag;
		else
			Flags &= ~flag;
	}

	unsigned char Flags;                                 // +0x14
	char NumLights;                                      // +0x15
	short Cell;                                          // +0x16, of the level, or -1
	mcLight **Lights;                                    // +0x18
	mcPropModel *NextInCell;                             // +0x1C, or in the list of those that are visible from far
	const Matrix34 *Matrix;                              // +0x20
};

// What all with the same model have in common.
class mcPropModelType : public mcCullableType {
public:
	mcPropModelType();                                   // 0x00521E20
	virtual ~mcPropModelType();                          // 0x00521E60
	virtual void Load(const char *folder, const char *name, const char *extension);	// 0x00521440
	virtual const Vector3 &GetCenter();                  // 0x00521E40
	virtual float GetRadius();                           // 0x00521E50

	void Draw(const mcPropModel *prop, int pass);        // 0x00521840

	mcPropData *Data;                                    // +0x2C
};

class mcPropModelManager : public mcCullableManagerOf<mcPropModelManager> {
public:
	mcPropModelManager();                                // 0x00521A30
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension);	// 0x00521EB0
	virtual ~mcPropModelManager();                       // 0x005210A0
	virtual void Begin(int pass);                        // 0x005210C0
	virtual void End(int pass);                          // 0x00521120
	virtual void Draw(int pass);                         // 0x00521AD0

	void RemoveFromCell(mcPropModel *prop);              // 0x00521150
	void AddToCell(mcPropModel *prop);                   // 0x005211A0
	void ChangeCell(mcPropModel *prop);                  // 0x005211E0, after it moved
	void RemoveFar(mcPropModel *prop);                   // 0x00521230
	void AddFar(mcPropModel *prop);                      // 0x00521270
	int GetCell(int x, int z) const;                     // 0x00521290, -1 for outside

	mcPropModel **Cells;                                 // +0x24, the first one of each cell of the level
	mcPropModel *FirstFar;                               // +0x28, those that are drawn from everywhere
};

#endif
