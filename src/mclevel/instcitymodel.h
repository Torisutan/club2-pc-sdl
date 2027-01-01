// The file name is instcitymodel.cpp. All other names are ours.
#ifndef MCLEVEL_INSTCITYMODEL_H
#define MCLEVEL_INSTCITYMODEL_H

#include "mclevel/citymodel.h"
#include "vector/matrix34.h"

// A part of the city that has its models in common with others.
class mcInstCityModel : public mcCityModel {
public:
	mcInstCityModel();                                   // 0x00527AB0
	virtual ~mcInstCityModel();                          // 0x00527850
	virtual void Draw(int pass);                         // 0x00527130
	virtual const Vector3 &GetPosition();                // 0x005278B0
	virtual const Vector3 &GetCenter();                  // 0x005278C0
	virtual void LoadCpvs(const char *path, int *unknown);	// 0x00526F80
	virtual void AddToEnvMap();                          // 0x005270E0
	virtual bool Init(const char *city, const char *name, const char *owner, const char *extension);	// 0x005278D0

	void SetMatrix(const Matrix34 &matrix);              // 0x00527220

	bool IsAlpha;                                        // +0x2C, trees and others that have to be drawn after the rest
	char *CpvName;                                       // +0x30
	Vector3 WorldCenter;                                 // +0x34
	Matrix34 Matrix;                                     // +0x40
};

class mcInstCityModelType : public mcCityModelType {
public:
	mcInstCityModelType();                               // 0x00527A20
	virtual ~mcInstCityModelType();                      // 0x00527390
	virtual void Load(const char *folder, const char *name, const char *extension);	// 0x005273A0
};

class mcInstCityModelManager : public mcCullableManagerOf<mcInstCityModelManager> {
public:
	mcInstCityModelManager();                            // 0x00527810
	virtual mcCullableType *Get(const char *folder, const char *name, const char *extension);	// 0x00527A60
	virtual void Begin(int pass);                        // 0x00526D00
	virtual void End(int pass);                          // 0x00526DE0
	virtual void Draw(int pass);                         // 0x00526E30

	unsigned char AlphaRef;                              // +0x24
};

#endif
