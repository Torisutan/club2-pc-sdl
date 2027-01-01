// The file name is in the exe, next to the allocation. The other names are ours.
#include "mcraceed/carviewer.h"

#include "cam/basecs.h"
#include "cam/viewcs.h"
#include "core/new.h"
#include "data/args.h"
#include "data/timemgr.h"
#include "input/keyboard.h"
#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "ph/level.h"
#include "vehicle/input.h"
#include "vehicle/manager.h"
#include "vehicle/wheel.h"


// #line gives an allocation its original line number, which the exe holds.

mcCarViewer *mcCarViewer::Instance;

#define DEG_TO_RAD 0.01745f                              // as in the exe

// With the argument "quick" the viewer is closed after five seconds.
static bool FirstFrame = true;                           // 0x006622E8

// 0x004198E0
mcCarViewer::~mcCarViewer()
{
	mcPlayerManager::Destroy();
}

// 0x00419900
void mcCarViewer::Destroy()
{
	delete Instance;
	Instance = 0;
}

// 0x00419920
mcCarViewer *mcCarViewer::Get()
{
	return Instance;
}

// 0x00419930
void mcCarViewer::Init()
{
	CarPosition.Set(0.0f, -1.0f, -5.0f);
	CameraPosition.Set(0.0f, 0.0f, 0.0f);
	PHLEVEL = 0;
	vehCar *car = GetPlayer(0)->GetCar();
	car->Input->Device = -1;
	vehCarSim *sim = GetPlayer(0)->GetCar()->GetSim();
	for (int i = 0; i < sim->WheelCount; i++)
		sim->Wheels[i].SuspensionExtent = 0.001f;
}

// 0x004199B0
void mcCarViewer::Update()
{
	mcCar *car = GetPlayer(0)->GetCar();
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;
	if (ioKeyboard::KeyPressed(KEY_ESCAPE))
		GAMESTATE->Post(mcGameStateBase::REQUEST_QUIT);

	if (ioKeyboard::KeyDown(KEY_UP))
		y = 0.1f;
	else if (ioKeyboard::KeyDown(KEY_DOWN))
		y = -0.1f;
	if (ioKeyboard::KeyDown(KEY_LEFT))
		x = -0.1f;
	else if (ioKeyboard::KeyDown(KEY_RIGHT))
		x = 0.1f;
	if (ioKeyboard::KeyDown(KEY_PAGEUP))
		z = 0.2f;
	else if (ioKeyboard::KeyDown(KEY_PAGEDOWN))
		z = -0.2f;
	if (ioKeyboard::KeyDown(KEY_HOME))
		pitch = -1.0f;
	else if (ioKeyboard::KeyDown(KEY_END))
		pitch = 1.0f;
	if (ioKeyboard::KeyDown(KEY_INSERT))
		yaw = -1.0f;
	else if (ioKeyboard::KeyDown(KEY_DELETE))
		yaw = 1.0f;
	if (ioKeyboard::KeyDown(KEY_R))
		Turning = true;
	else if (ioKeyboard::KeyDown(KEY_S))
		Turning = false;

	Angles.z += roll;
	if (Angles.z > 360.0f)
		Angles.z -= 360.0f;
	if (Angles.z < 0.0f)
		Angles.z += 360.0f;
	Angles.y += yaw;
	if (Angles.y > 360.0f)
		Angles.y -= 360.0f;
	if (Angles.y < 0.0f)
		Angles.y += 360.0f;
	Angles.x += pitch;
	if (Angles.x > 360.0f)
		Angles.x -= 360.0f;
	if (Angles.x < 0.0f)
		Angles.x += 360.0f;

	if (ioKeyboard::KeyDown(KEY_LSHIFT) | ioKeyboard::KeyDown(KEY_RSHIFT)) {
		CameraPosition.x += x;
		CameraPosition.y += y;
		CameraPosition.z += z;
	} else {
		CarPosition.x += x;
		CarPosition.y += y;
		CarPosition.z += z;
	}
	if (Turning == true)
		Angles.y += 1.0f;

	Vector3 radians(Angles.x * DEG_TO_RAD, Angles.y * DEG_TO_RAD, Angles.z * DEG_TO_RAD);
	Matrix34 matrix;
	matrix.FromEulersZYX(radians);
	matrix.d.Set(CarPosition);
	car->GetSim()->SetInstMatrix(matrix);
	vehManager::GetInstance()->Update();

	if (datArgParser::Get("quick")) {
		if (FirstFrame) {
			datTimeManager::Reset();
			FirstFrame = false;
		}
		if (datTimeManager::GetElapsedTime() > 5.0f)
			GAMESTATE->Post(mcGameStateBase::REQUEST_QUIT);
	}
}

// 0x00419CD0
void mcCarViewer::Draw()
{
	mcPlayer *player = GetPlayer(0);
	mcCarModel *model = player->GetCar()->GetModel();
	Matrix34 matrix;
	matrix.Identity();
	matrix.d.Set(CameraPosition);
	player->GetCamera()->View->Current->Camera.Set(matrix);
	model->Draw(0x20);
	model->Draw(0x40);
}

// 0x00419D50
mcCarViewer::mcCarViewer()
{
	mcPlayerManager::Create();
	CarPosition.Set(0.0f, -1.0f, -5.0f);
	CameraPosition.Set(0.0f, 0.0f, 0.0f);
	Angles.x = Angles.y = Angles.z = 0.0f;
	Turning = true;
}

// 0x00419DB0
mcCarViewer *mcCarViewer::Create()
{
#line 52
	Instance = NEW mcCarViewer;
	return Instance;
}
