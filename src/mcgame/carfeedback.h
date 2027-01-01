// The names are ours, and those of the files. The code is at 0x004DEFB0 to 0x004DF54F.
#ifndef MCGAME_CARFEEDBACK_H
#define MCGAME_CARFEEDBACK_H

#include "vehicle/feedback.h"

class mcCar;

// Shakes the controller of a player for what happens to the car.
class mcCarFeedback : public vehFeedback {
public:
	enum { EFFECT_SLIDE, EFFECT_1, EFFECT_2, EFFECT_3, EFFECT_4, EFFECT_RUMBLE, EFFECT_6, EFFECT_7, EFFECT_GROUND0, EFFECT_GROUND1,
		EFFECT_GROUND2, NUM_EFFECTS };	// guesses

	mcCarFeedback();
	~mcCarFeedback();

	virtual int Play(int effect);
	virtual int Update();
	virtual int Reset(bool stopMotors);
	virtual void UpdateGear();

	void Unknown004069C0(bool);                          // empty, merged by LINK with many others
	void Init(mcCar *car);                               // 0x004DF430

private:
	struct Effect {
		int Length;
		const float *Forces;
		const int *Priorities;
	};

	bool GetEffect(int effect, Effect &motor0, Effect &motor1);

	mcCar *Car;                                          // +0x130
	int Playing[MaxEffects];                             // +0x134, the effects of motor 0, or -1
	int Gear;                                            // +0x154
	int Unknown158;                                      // +0x158, not used
};

#endif
