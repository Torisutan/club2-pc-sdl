#ifndef VEHICLE_WHEELPTX_H
#define VEHICLE_WHEELPTX_H

#include "data/base.h"
#include "fx/ptx.h"

class asBirthRule;
class vehSim;
class vehWheel;

// The dust, smoke and spray of the wheels. Names: vehWheelPtx in OpenMM2, code/midtown2/veh/vehwheelptx.h (GPL-3.0), and messages of
// the exe. Particles is from there too, SpewCount and the constants are our names.
class vehWheelPtx : public datBase {
public:
	enum { RuleCount = 8, MaxParticles = 128 };
	enum { RULE_SPLASH = 6 }; // the index in PtxName
	enum { SLIDING, ROLLING, EffectCount };

	vehWheelPtx();
	~vehWheelPtx();

	virtual void Init(vehSim *carSim, const char *texName);
	virtual void Update();
	virtual void Reset();

	static void ConstructClass(const char *name);
	static void DestroyClass();

	void Blast(vehWheel *wheel, int rule, int effect);
	void UpdateWheel(vehWheel *wheel);

	vehSim *CarSim;
	fxParticles Particles;
	float SpewCount[EffectCount]; // the part of the next particle

	static const char *TexName;
	static const char *PtxName[RuleCount];
	static asBirthRule *Rule[RuleCount];
};

#endif
