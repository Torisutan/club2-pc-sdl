// Names: see factory.h. #line gives an allocation its original line number, which the exe holds.
#include "mcgame/factory.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "fx/track.h"
#include "input/pad.h"
#include "mcaudio/mcaudiomgr.h"
#include "mceffects/carreflection.h"
#include "mceffects/mcshadow.h"
#include "mceffects/mcspotlight.h"
#include "mcgame/car.h"
#include "mcgame/caraudio.h"
#include "mcgame/cardamage.h"
#include "mcgame/cardriver.h"
#include "mcgame/carfeedback.h"
#include "mcgame/cargyro.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/carstuck.h"
#include "mcgame/input.h"
#include "mcgame/mcdata.h"
#include "ph/archetype.h"
#include "vehicle/manager.h"
#include "vehicle/wheel.h"
#include "vehicle/wheelptx.h"
#include <string.h>


// 0x0046BDF0
mcPlayerFactory::mcPlayerFactory(const char *name, int unknown, int player, int controller)
	: vehFactory(name)
{
	Unknown48 = unknown;
	Controller = controller;
	Player = player;
}

// 0x0046BE20
mcPlayerFactory::~mcPlayerFactory()
{
}

// 0x0046BE30
mcCar *mcPlayerFactory::GetCar()
{
	return (mcCar *)Car;
}

// 0x0046BE40
mcCar *mcPlayerFactory::Make()
{
	MakeCar();
	MakeSim();
	MakeInput();
	MakeModel();
	MakeDamage();
	MakeStuck();
	MakeGyro();
	MakeDriver();
	MakeFeedback();
	MakeTracks();
	MakeWheelPtx();
	Virtual34();
	MakePickups();
	MakeAudio();
	if (GetCar()->GetSim()->IsBike())
		GetCar()->GetSim()->GetAero()->SetInput(GetCar()->Sim, GetCar()->Input);
	if (vehManager::GetInstance())
		vehManager::GetInstance()->Add(GetCar());
	return GetCar();
}

// 0x0046BF10
void mcPlayerFactory::MakeCar()
{
#line 186
	Car = NEW mcCar;
}

// 0x0046BF50
void mcPlayerFactory::MakeInput()
{
	mcCar *car = GetCar();
	if (Controller == -1) {
		car->Input = 0;
		return;
	}
#line 200
	mcInput *input = NEW mcInput(0, 1, 0);
	input->Init(car, Name);
	input->SetPlayer(Controller);
	input->Virtual2C(Controller);
	car->Input = input;
}

// 0x0046BFD0
void mcPlayerFactory::MakeSim()
{
	mcCar *car = GetCar();
#line 222
	vehCarSim *sim = NEW vehCarSim;
	sim->MakeCollider(Name, car);
	sim->MakeAero(Name);
	sim->MakeFluid(Name);
	sim->MakeTransmission(Name);
	sim->MakeEngine(Name);
	sim->MakeWheels(Name);
	sim->MakeDrivetrains(Name);
	sim->MakeAxles(Name);
	sim->MakeSuspensions(Name);

#line 243
	carNitro *nitro = NEW carNitro;
	car->Sim = sim;
	nitro->Init(Player, car, Name);
	sim->Nitro = nitro;

#line 249
	carSSTurbo *turbo = NEW carSSTurbo;
	car->Sim = sim;
	turbo->Init(Player, car, Name);
	sim->SSTurbo = turbo;

#line 255
	sim->AIInfo = NEW carAIInfo;

	sim->Init(Name);
	sim->SetResetPosition(ORIGIN);
	sim->ProbeFlags = 0x15;
	sim->Reset();
	car->Sim = sim;
	phArchetype *archetype = car->Archetype;
	if (archetype) {
		archetype->SetTypeFlags(0x40, true);
		archetype->SetTypeFlags(0x800, true);
	}
	car->Flags |= (unsigned short)((Player + 1) << 4);
	car->Player = Player;
	car->IsOpponent = false;
}

// 0x0046C180
void mcPlayerFactory::MakeModel()
{
	mcCar *car = GetCar();
#line 294
	mcCarModel *model = NEW mcCarModel;
	model->Unknown20 = true;

	bool damage = true;
	bool highLods = true;
	if (datArgParser::Get("nodamage"))
		damage = false;
	if (datArgParser::Get("nohighlods"))
		highLods = false;
	if (!CurrentRace.Unknown159 && CurrentRace.NumViews >= 3) {
		damage = false;
		highLods = false;
	}
	bool bike = false;
	if (GetCar()->GetSim()->IsBike())
		bike = true;
	model->Init(Name, car->Sim->GetMatrix(), car->GetSim(), damage, highLods, bike);
	model->Headlights[0]->ResetLayers();
	model->Headlights[1]->ResetLayers();
	mcCarReflection::CarTextures[Player] = model->GetType()->HeadlightTexture;
	model->Show();
	if (CurrentRace.Players[Player].Car == CurrentRace.Players[Player].PaintedCar)
		model->Paint = CurrentRace.Players[Player].Paint;
	car->Model = model;
}

// 0x0046C2B0
void mcPlayerFactory::MakeDamage()
{
	mcCar *car = GetCar();
#line 397
	mcCarDamage *damage = NEW mcCarDamage;
	damage->Init(car, Name);
	car->Damage = damage;
	car->GetSim()->Damage = damage;
}

// 0x0046C300
void mcPlayerFactory::MakeStuck()
{
	mcCar *car = GetCar();
#line 411
	mcCarStuck *stuck = NEW mcCarStuck;
	stuck->Init(car->GetSim(), car->Input, Name);
	car->Stuck = stuck;
}

// 0x0046C350
void mcPlayerFactory::MakeGyro()
{
	mcCar *car = GetCar();
	if (car->GetSim()->IsBike()) {
#line 425
		mcBikeGyro *gyro = NEW mcBikeGyro;
		gyro->Init(car->GetSim(), Name);
		gyro->Input = car->Input;
		gyro->Flags |= GYRO_FLAG_TWO_WHEELS | GYRO_FLAG_WHEELIE;
		car->Gyro = gyro;
	} else {
#line 436
		mcCarGyro *gyro = NEW mcCarGyro;
		gyro->Init(car->GetSim(), Name);
		gyro->Input = car->Input;
		gyro->Flags |= GYRO_FLAG_TWO_WHEELS | GYRO_FLAG_WHEELIE;
		car->Gyro = gyro;
	}
}

// 0x0046C400
void mcPlayerFactory::MakeDriver()
{
	mcCar *car = GetCar();
	if (car->GetSim()->IsBike()) {
#line 457
		mcRider *rider = NEW mcRider;
		rider->Init(car->GetSim(), car->Input, Name, "rider", 0, true);
		int paint = car->GetModel()->Paint;
		rider->Paint = paint;
		rider->SetPaint(paint);
		car->GetModel()->Driver = rider;
		car->Driver = rider;
		car->GetModel()->Shadow->Rider = rider->Skeleton;
	} else {
#line 473
		mcCarDriver *driver = NEW mcCarDriver;
		driver->Init(car->GetSim(), Name);
		car->GetModel()->Driver = driver;
		car->Driver = driver;
	}
}

// 0x0046C4D0
void mcPlayerFactory::MakeFeedback()
{
	if (CurrentRace.Players[Player].Unknown20 < 0)
		return;
	mcCar *car = GetCar();
#line 492
	mcCarFeedback *feedback = NEW mcCarFeedback;
	feedback->SetDevice(&ioPad::GetPad(CurrentRace.Unknown159 ? 0 : Controller));
	switch (CurrentRace.Players[Player].GetFeedbackType()) {
	case 0:
		feedback->Enable(false);
		break;
	case 1:
		feedback->Enable(true);
		feedback->Unknown004069C0(true);
		break;
	default:
		Quitf("mcPlayerFactory::MakeFeedback(): unhandled force feedback type: %d", CurrentRace.Players[Player].GetFeedbackType());
		break;
	}
	feedback->Init(car);
	car->Feedback = feedback;
}

// 0x0046C5D0
void mcPlayerFactory::MakeAudio()
{
	mcCar *car = GetCar();
	bool simple = false;
	bool remote;
	if (CurrentRace.Unknown159 && CurrentRace.Unknown15C != Player)
		remote = true;
	else {
		remote = false;
		if (CurrentRace.Unknown159) {
			if (CurrentRace.NumPlayers >= 4)
				simple = true;
		} else if (CurrentRace.NumPlayers >= 2)
			simple = true;
	}
#line 585
	mcCarAudio *audio = NEW mcCarAudio(remote || simple);
	audio->Init(car, Name, remote ? AUDIOMGR->OpponentCarGroup : AUDIOMGR->PlayerCarGroup);
	audio->Player = Player;
	car->Audio = audio;
}

// 0x0046C6A0
void mcPlayerFactory::MakeWheelPtx()
{
	mcCar *car = GetCar();
#line 602
	vehWheelPtx *ptx = NEW vehWheelPtx;
	const char *city = CurrentRace.GetCityName();
	char texture[64];
	if (!strcmp("losangeles", city))
		formatf(texture, sizeof(texture), "l_props_particle");
	else if (!strcmp("paris", city))
		formatf(texture, sizeof(texture), "p_props_particle");
	else if (!strcmp("tokyo", city))
		formatf(texture, sizeof(texture), "t_shared_particle");
	else
		formatf(texture, sizeof(texture), "l_props_particle");
	ptx->Init(car->Sim, texture);
	car->WheelPtx = ptx;
}

// 0x0046C780
void mcPlayerFactory::MakePickups()
{
	mcCar *car = GetCar();
#line 639
	mcCarPickups *pickups = NEW mcCarPickups;
	pickups->Init(Player, car, Name);
	car->Pickups = pickups;
}

// 0x0046C7F0
void mcPlayerFactory::MakeTracks()
{
	mcCar *car = GetCar();
	vehSim *sim = car->Sim;
#line 536
	car->Tracks = NEW lvlTrackManager[sim->WheelCount];
	car->TrackCount = sim->WheelCount;
	for (int i = 0; i < sim->WheelCount; i++) {
		const vehWheel &wheel = sim->Wheels[i];
		car->Tracks[i].Init(wheel.WheelMatrix, wheel.Width, 32);
	}
}
