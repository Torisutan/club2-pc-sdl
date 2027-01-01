#ifndef VEHICLE_FACTORY_H
#define VEHICLE_FACTORY_H

class vehCar;

// Makes a vehicle part by part. The game has one class for the player and one for opponents (mcPlayerFactory::MakeFeedback is in the
// messages of the exe). The names of this base class and of the other methods are ours.
class vehFactory {
public:
	vehFactory(const char *name);
	virtual ~vehFactory();

	virtual void MakeCar();
	virtual void MakeInput();
	virtual void MakeSim();
	virtual void MakeModel();
	virtual void MakeDamage();
	virtual void MakeAudio();
	virtual void MakeFeedback();

	vehCar *Make();

protected:
	char Name[64];                                       // +0x04
	vehCar *Car;                                         // +0x44
};

#endif
