#ifndef VEHICLE_FEEDBACK_H
#define VEHICLE_FEEDBACK_H

#include "data/base.h"
#include "data/timer.h"

class ioPad;

// The motors in a controller. An effect is a list of forces, one for each update, and a priority for each force; the force with the
// highest priority is the one that is felt. The word Feedback is from a message in the exe, all names here are ours.
class vehFeedback : public datBase {
public:
	enum { MaxMotors = 2, MaxEffects = 8 };

	vehFeedback();
	~vehFeedback();

	virtual int Enable(bool enable);
	virtual bool IsEnabled() { return Enabled; }
	virtual int SetInterval(float interval);
	virtual int GetMotorCount() { return 0; }
	virtual int SetForce(int motor, float force);
	virtual int AddEffect(int motor, int length, const float *forces, const int *priorities);
	virtual int Play(int effect);
	virtual float NextForce(int motor);
	virtual int Update();
	virtual int Reset(bool stopMotors);

	void SetDevice(const ioPad *device);                 // 0x004E5470, merged by LINK with vehAero::Init

protected:
	struct Motor {
		const float *Forces[MaxEffects];
		const int *Priorities[MaxEffects];
		int Lengths[MaxEffects];
		int Positions[MaxEffects];
		int EffectCount;
	};

	bool Enabled;                                        // +0x04
	int Unknown08;                                       // +0x08
	const ioPad *Device;                                    // +0x0C
	float MaxInterval;                                   // +0x10
	Timer Timers[MaxMotors];                             // +0x14, since the last change of the force
	float Forces[MaxMotors];                             // +0x1C
	float Interval;                                      // +0x24, seconds between two forces of an effect
	Motor Motors[MaxMotors];                             // +0x28
};

#endif
