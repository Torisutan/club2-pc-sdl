#include "factory.h"
#include "car.h"
#include "feedback.h"
#include "core/new.h"
#include <string.h>


// 0x005753C0
vehFactory::vehFactory(const char *name)
{
	strcpy(Name, name);
}

// 0x005753F0
vehFactory::~vehFactory()
{
}

// 0x00575400
vehCar *vehFactory::Make()
{
	MakeCar();
	MakeSim();
	MakeInput();
	MakeModel();
	MakeDamage();
	MakeAudio();
	MakeFeedback();
	return Car;
}

// 0x00575440
void vehFactory::MakeCar()
{
	Car = 0;
}

// 0x00575450
void vehFactory::MakeInput()
{
	Car->Input = 0;
}

// 0x00575460
void vehFactory::MakeSim()
{
	Car->Sim = 0;
}

// 0x00575470
void vehFactory::MakeModel()
{
	Car->SetModel(0);
}

// 0x00575480
void vehFactory::MakeDamage()
{
	Car->Damage = 0;
}

// 0x00575490
void vehFactory::MakeAudio()
{
	Car->Audio = 0;
}

// 0x005754A0
void vehFactory::MakeFeedback()
{
#line 123
	vehFeedback *feedback = NEW vehFeedback;
	feedback->Enable(false);
	Car->Feedback = feedback;
}
