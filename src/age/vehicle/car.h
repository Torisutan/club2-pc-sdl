#ifndef VEHICLE_CAR_H
#define VEHICLE_CAR_H

class vehAudio;
class vehDamage;
class vehFeedback;
class vehInput;
class vehModel;
class vehSim;

// The parts of a vehicle. mcCar comes from it, with a class of its own in between. vehCar is the name in Midtown Madness 2.
class vehCar {
public:
	vehCar();
	virtual ~vehCar();

	virtual void Reset() = 0;
	virtual void Update() = 0;
	virtual void SetModel(vehModel *model) { Model = model; }

	vehInput *Input;                                     // +0x04
	vehSim *Sim;                                         // +0x08
	vehModel *Model;                                     // +0x0C
	vehAudio *Audio;                                     // +0x10
	vehDamage *Damage;                                   // +0x14
	vehFeedback *Feedback;                               // +0x18
};

#endif
