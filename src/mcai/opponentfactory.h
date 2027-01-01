// The names are ours. The code is at 0x004BF2C0 to 0x004BF9AF.
#ifndef MCAI_OPPONENTFACTORY_H
#define MCAI_OPPONENTFACTORY_H

#include "mcgame/car.h"
#include "vehicle/factory.h"

class aiOpponent;

// Makes the car of an opponent.
class aiOpponentFactory : public vehFactory {
public:
	aiOpponentFactory(const char *name, int index, aiOpponent *opponent);	// 0x004BF2C0

	virtual void MakeCar();
	virtual void MakeInput();
	virtual void MakeSim();
	virtual void MakeModel();
	virtual void MakeDamage();
	virtual void MakeAudio();
	virtual void MakeFeedback() {}

	mcCar *Make();                                       // 0x004BF940

private:
	mcCar *GetCar() { return (mcCar *)Car; }
	void MakeDriver();
	void MakeGyro();
	void MakePickups();
	void MakeTracks();

	int Index;                                           // +0x48
	aiOpponent *Opponent;                                // +0x4C
};

#endif
