// The class name and MakeFeedback are in a message of the exe, the file name is factory.c. The other names are ours.
#ifndef MCGAME_FACTORY_H
#define MCGAME_FACTORY_H

#include "vehicle/factory.h"

class mcCar;

// Makes the car of a player.
class mcPlayerFactory : public vehFactory {
public:
	mcPlayerFactory(const char *name, int unknown, int player, int controller);
	~mcPlayerFactory();

	virtual void MakeCar();
	virtual void MakeInput();
	virtual void MakeSim();
	virtual void MakeModel();
	virtual void MakeDamage();
	virtual void MakeAudio();
	virtual void MakeFeedback();
	virtual void MakeStuck();
	virtual void MakeGyro();
	virtual void MakeDriver();
	virtual void MakeTracks();
	virtual void MakeWheelPtx();
	virtual void Virtual34() {}
	virtual void MakePickups();

	mcCar *Make();

private:
	mcCar *GetCar();

	int Unknown48;                                       // +0x48
	int Player;                                          // +0x4C
	int Controller;                                      // +0x50, -1 without one
};

#endif
