#include "car.h"
#include "audio.h"
#include "damage.h"
#include "feedback.h"
#include "input.h"
#include "model.h"
#include "sim.h"


// 0x00575A20
vehCar::vehCar()
{
	Input = 0;
	Sim = 0;
	Model = 0;
	Audio = 0;
	Damage = 0;
	Feedback = 0;
}

// 0x00575A40
vehCar::~vehCar()
{
	delete Input;
	delete Sim;
	delete Model;
	delete Audio;
	delete Damage;
	delete Feedback;
}
