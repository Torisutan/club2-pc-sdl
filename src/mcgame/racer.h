// The file name is racer.c. The names are ours.
#ifndef MCGAME_RACER_H
#define MCGAME_RACER_H

#include "mcai/railnetwork.h"
#include "vector/matrix34.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

class datResourceHeader;
class datResourceNames;
class mcCar;

// Someone who drives a car in the race: a player or an opponent.
class mcRacer : public aiObstacle {
public:
	mcRacer();
	virtual ~mcRacer();

	virtual const Matrix34 &GetObstacleMatrix() { return GetMatrix(); }	// 0x00468B50
	virtual const Vector3 &GetVelocity();
	virtual float GetSize(Vector2 &size);
	virtual void Reset();

	void SetStartPosition(const Vector4 &position);
	int GetMode();
	void SetMode(int mode);

	const Matrix34 &GetMatrix();
	mcCar *GetCar() const { return Car; }
	int GetTeam() const { return Team; }                 // our name
	const Vector3 &GetPosition() { return GetObstacleMatrix().d; }	// our name

	mcCar *Car;                                          // +0x10
	Vector4 StartPosition;                               // +0x14, w is the heading
	int Team;                                            // +0x24, 1 or 2
	int Unknown28;                                       // +0x28
	datResourceHeader *Resources;                        // +0x2C, a resource file with the car
	datResourceNames *ResourceNames;                     // +0x30
};

// Everyone who drives in the race: the players and the opponents.
class mcRacerList {
public:
	enum { MaxRacers = 19 };

	static mcRacerList *Create();
	static void Destroy();

	mcRacerList();
	~mcRacerList() {}

	void Init();
	void Remove(mcRacer *racer);
	mcRacer *&Append() { return Racers[Count++]; }
	void Append(mcRacer *racer) { Append() = racer; }
	int Find(const mcRacer *racer) const
	{
		for (int i = 0; i < Count; i++)
			if (Racers[i] == racer)
				return i;
		return -1;
	}

	mcRacer *Racers[MaxRacers];                          // +0x00
	int Count;                                           // +0x4C
};

extern mcRacerList *RACERS;

#endif
