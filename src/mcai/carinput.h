// The names are ours. The code is at 0x004BBA10 to 0x004BCEFF.
#ifndef MCAI_CARINPUT_H
#define MCAI_CARINPUT_H

#include "mcai/drivegoal.h"
#include "vehicle/input.h"

class carAIInfo;
class mcCar;
class phImpact;
class phInst;
class vehCarSim;

// The input of a car that the computer drives.
class aiCarInput : public vehInput {
public:
	enum { NumPoints = 12 };

	aiCarInput(mcCar *car);                              // 0x004BC220

	virtual void Reset();
	virtual void Update();
	virtual void Impact(const phImpact *impact, const phInst *other);
	virtual void SetPlayer(int player) { Player = (short)player; }	// 0x004BC260

	void SetRaceLine(int raceLine);                      // 0x004BBC40
	void SetGoal(const aiDriveGoal &goal);               // 0x004BBC50

	mcCar *Car;                                          // +0x2C
	vehCarSim *CarSim;                                   // +0x30
	short RaceLine;                                      // +0x034, the number of aiBrain
	aiDriveGoal Goal;                                    // +0x038
	Vector3 Points[NumPoints];                           // +0x070, the way to the goal
	float GearTime;                                      // +0x100, since the last change of direction
	float ReverseTime;                                   // +0x104
	float HitAmount;                                     // +0x108, 0 to 1, how much the car was pushed from the side
	float ThrottleLimit;                                 // +0x10C
	bool HandbrakeAllowed;                               // +0x110, a guess
	bool UseSST;                                         // +0x111
	bool UseNitro;                                       // +0x112
	signed char UsePowerup;                              // +0x113, 1 forwards, -1 backwards
	bool Burnout;                                        // +0x114
	bool Unknown115;                                     // +0x115
	bool Unknown116;                                     // +0x116
	bool Unknown117;                                     // +0x117
	float TurnRadiusScale;                               // +0x118

private:
	bool CanReach(const Vector3 &position);
	void UpdateDriving();
};

// The first part of a smooth way to a place, and up to 12 points and directions of it. The names of the parameters are a guess.
void FUN_004bbd10(const Vector3 &from, const Vector3 &to, const Vector3 &direction, Vector3 &firstDirection, Vector3 *left, Vector3 *right);

#endif
