// The class name mcCar is in the exe; its bases are known from its constructor and destructor (0x004D1DD0). The member names are ours.
// Only what other files use is declared.
#ifndef MCGAME_CAR_H
#define MCGAME_CAR_H

#include "mcgame/carsim.h"
#include "ph/inst.h"
#include "vehicle/autocar.h"
#include "vehicle/feedback.h"

class lvlTrackManager;
class mcCarAudio;
class mcCarPickups;
class mcCarTimer;
class mcCarModel;
class mcInput;
class vehWheelPtx;

// Measures how long the car takes to reach two speeds, a guess.
class mcCarTimer {
public:
	virtual ~mcCarTimer();

	void Reset();                                        // 0x004E5340
	void Update();                                       // 0x004E5360

	vehSim *CarSim;                                      // +0x04
	int Flags;                                           // +0x08, a bit for each time that is known
	float Times[3];                                      // +0x0C
	float TopSpeed;                                      // +0x18, in miles per hour
	float Speeds[2];                                     // +0x1C
};

class mcCar : public phInst, public vehAutoCar {
public:
	mcCar();
	virtual ~mcCar();

	const Vector3 &GetBackward() const { return Matrix.c; }	// our name
	vehFeedback *GetFeedback() { return Feedback; }
	vehCarSim *GetSim() const { return (vehCarSim *)Sim; }
	mcInput *GetInput() const { return (mcInput *)Input; }
	mcCarAudio *GetAudio() const { return (mcCarAudio *)Audio; }
	mcCarModel *GetModel() const { return (mcCarModel *)Model; }
	mcCarDamage *GetDamage() const { return (mcCarDamage *)Damage; }

	virtual void GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const;	// 0x004D1D40
	virtual bool Virtual18(phImpact *impact, phInst *other);	// 0x004D1C70

	virtual void Reset();                                // 0x004D1600
	virtual void Update();                               // 0x004D1740

	void UpdateTracks(lvlTrackManager &tracks, const vehWheel &wheel);	// 0x004D1680

	// Takes the car out of the level.
	void Remove();                                       // 0x004D1D80

	int TrackCount;                                      // +0x68, one for each wheel
	lvlTrackManager *Tracks;                             // +0x6C
	vehWheelPtx *WheelPtx;                               // +0x70
	mcCarTimer *Timer;                                   // +0x74
	mcCarPickups *Pickups;                               // +0x78
	unsigned char Player;                                // +0x7C
	bool IsOpponent;                                     // +0x7D, driven by the computer
	bool Unknown7E;                                      // +0x7E
	bool Removed;                                        // +0x7F
};

#endif
