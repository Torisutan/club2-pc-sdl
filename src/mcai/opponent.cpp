// aiOpponent, Init and the names of the settings are in the exe. The other names are ours.
#include "mcai/opponent.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "mcai/brain.h"
#include "mcai/carinput.h"
#include "mcai/carstuck.h"
#include "mcai/cop.h"
#include "mcai/hookman.h"
#include "mcai/opponentfactory.h"
#include "mcai/racebrains.h"
#include "mcgame/car.h"
#include "mcgame/cardriver.h"
#include "mcgame/carmodel.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "ph/bound.h"
#include "vector/mathutil.h"
#include "vehicle/transmission.h"
#include "vehicle/wheel.h"


// Solves x * x + b * x + c = 0. Returns the number of solutions, the smaller one is first. The name is not known.
int FUN_005cec40(float b, float c, float *first, float *second, float tolerance);

#define TOP_SPEED (250.0f * MPH)	// nobody has to drive faster

float aiOpponent::MinTurnSpeed = 40.0f;
float aiOpponent::MaxTurnSpeed = 110.0f;
float aiOpponent::MaxLinearSpeed = 175.0f;
float aiOpponent::PassingMargin = 0.3f;
float aiOpponent::ObstructionMargin = 0.4f;
int aiOpponent::MaxRecursion = 3;

inline float FlatDot(const Vector3 &a, const Vector3 &b)
{
	return a.x * b.x + a.z * b.z;
}

// The exe has copies of functions that were not inlined: Vector3::Scale (0x004AFAD0) and the virtual functions of
// aiOpponentObstacle (0x004AFB00 to 0x004AFB3F). The other virtual functions of the header are at 0x004AFBA0, 0x004AFF90 and 0x004AFFA0,
// and 0x004B0050 is a thunk of the compiler that corrects `this`.

// 0x004AFB40
aiOpponent::~aiOpponent()
{
	delete Brain;
	delete Stuck;
}

// 0x004AFBB0
void aiOpponent::ApplyFriction()
{
	vehCarSim *sim = Car->GetSim();
	sim->SetFrictionHandling(sim->AIInfo->CarFrictionHandling);

	carAIInfo *info = Car->GetSim()->AIInfo;
	float multiplier = info->FrictionMultiplier;
	float slidingFactor = info->SlidingFrictionFactor;
	for (int i = 0; i < sim->WheelCount; i++) {
		vehWheel &wheel = sim->Wheels[i];
		wheel.StaticFric *= multiplier;
		wheel.SlidingFric = Lerp(slidingFactor, wheel.StaticFric, wheel.SlidingFric * multiplier);
	}
}

// 0x004AFC40
void aiOpponent::Reset()
{
	mcRacer::Reset();
	Stuck->Reset();
	Teleports = 0;
	NewTeleports = 0;
	InWay.Count = 0;
	Nearby.Count = 0;
	Velocity.Set(0.0f, 0.0f, 0.0f);
	Speed = 0.0f;
	Direction = Car->GetBackward();
	Direction.Scale(-1.0f);
	Goal.Clear();
	for (int i = 0; i < NumPathPoints; i++) {
		Path[i].Zero();
		PathDirections[i].Zero();
	}
	Brain->Reset();
	if (!Enabled)
		Brain->SetState(aiBrain::STATE_IDLE, 0);
}

// 0x004AFD20
void aiOpponent::UpdateInput()
{
	aiCarInput *input = (aiCarInput *)Car->Input;
	input->SetGoal(Goal);
	if (Brain->TakeUseSST())
		input->UseSST = true;
	if (Brain->TakeUseNitro())
		input->UseNitro = true;
	input->UsePowerup = Brain->TakeUsePowerup();
	input->Unknown116 = Brain->Unknown377;
	input->Unknown117 = Brain->Unknown376;
	input->Burnout = Brain->WantsBurnout;
	input->Unknown115 = Brain->Unknown375;
	float throttle = Brain->Throttle;
	if (throttle >= 0.0f)
		input->ThrottleLimit = throttle;
}

// 0x004AFDE0
void aiOpponent::CountTeleports()
{
	if (Brain->State == Brain->Race && Brain->Race->Teleports != Teleports) {
		Teleports = Brain->Race->Teleports;
		NewTeleports++;
	}
}

// 0x004AFE20
void aiOpponent::UpdateBrain()
{
	Brain->UpdateState();
	Brain->UpdateGoal();
	Brain->Virtual30();
	Goal.Copy(Brain->Goal);
}

// 0x004AFE50
void aiOpponent::TurnInPlace()
{
	vehCarSim *sim = Car->GetSim();
	float turn = fabsf(sim->Steering) * sim->Steering * 1.5f;
	if (sim->Transmission->CurrentGear == vehTransmission::GEAR_REVERSE)
		turn = -turn;
	else if (sim->Transmission->CurrentGear >= vehTransmission::GEAR_FIRST)
		sim->Transmission->SetCurrentGear(vehTransmission::GEAR_FIRST);

	Matrix34 matrix;
	matrix.Set(sim->GetICS()->GetMatrix());
	matrix.Rotate(YAXIS, -datTimeManager::GetSeconds() * turn);
	sim->GetICS()->SetMatrix(matrix);
}

// 0x004AFF70
float aiOpponent::GetTurnSpeed(float radius)
{
	return sqrtf(radius) * Car->GetSim()->AIInfo->TurnConst * MPH;
}

// 0x004AFFB0
void aiOpponent::FileIO(datParser &parser)
{
	parser.AddValue("PassingMargin", &PassingMargin);
	parser.AddValue("ObstructionMargin", &ObstructionMargin);
	parser.AddValue("MaxRecursion", &MaxRecursion);
	parser.AddValue("MinTurnSpeed", &MinTurnSpeed);
	parser.AddValue("MaxTurnSpeed", &MaxTurnSpeed);
	parser.AddValue("MaxLinearSpeed", &MaxLinearSpeed);
}

// 0x004B0060
aiOpponent::aiOpponent()
{
	Kind = KIND_RACE;
	Stuck = 0;
	Brain = 0;
	Enabled = true;
	Unknown60 = true;
	Nearby.Count = 0;
	InWay.Count = 0;
	UseEarlyStart = 0.0f;
	Goal.Clear();
}

// 0x004B0140
bool aiOpponent::Init(int index, const char *name, const mcRaceOpponent *data, int paint, bool useResources)
{
	Displayf("aiOpponent:Init, %d %s", index, name);

	char boundName[128];
	formatf(boundName, sizeof(boundName), "%s_bound", name);
	if (CurrentRace.UseResources && !datArgParser::Get("noraceresources") && !(useResources && FUN_00614ef0(boundName, '0NBV'))) {
		char path[256];
		formatf(path, sizeof(path), "%s/vehicle/%s_ai", "resource_x", name);
		Resources = GetResourceLoader()->FUN_00614fc0(path, RESOURCE_RACE);
		ResourceNames = FUN_006150a0(path, Resources);
	}

	aiOpponentFactory factory(name, index, this);
	Car = factory.Make();
	if (paint == 0 && Car->GetModel()->GetType()->NumPaints) {
		Car->GetModel()->Paint = 0;
		if (Car->GetSim()->IsBike())
			((mcRider *)Car->Driver)->ChangePaint(Car->GetModel()->Paint);
	} else if (CurrentRace.RaceType == mcRaceConfig::TYPE_CRUISE || CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN) {
		Car->GetModel()->Paint = 0;
	}
	ApplyFriction();
	SetStartPosition(data->StartPosition);
	Index = index;
#line 225
	Stuck = NEW aiCarStuck(Car->GetSim());
	InitialSpeed = data->InitialSpeed;

	switch (RACEMGR->Race->Type) {
	case mcRaceConfig::TYPE_CTF:
#line 234
		Brain = NEW aiCTFBrain(this);
		Kind = KIND_CTF;
		break;
	case mcRaceConfig::TYPE_DETONATE:
#line 241
		Brain = NEW aiDetonateBrain(this);
		Kind = KIND_DETONATE;
		break;
	default:
		switch (data->Kind) {
		case mcRaceOpponent::KIND_CAR: {
#line 252
			aiRaceBrain *brain = NEW aiRaceBrain(this, data->Route, data->PreRacePath, paint);
			brain->SetPersonality(data->Personality);
			Brain = brain;
			Kind = KIND_OPPONENT;
			UseEarlyStart = data->UseEarlyStart;
			int hookman, race;
			if (index == 0 && mcConfig::LookupRace(CurrentRace.City, CurrentRace.RaceName, race) &&
				mcConfig::FindHookman(CurrentRace.City, race, hookman))
				brain->Hookman = hookman;
			break;
		}
		case mcRaceOpponent::KIND_HOOKMAN: {
#line 270
			aiHookman *brain = NEW aiHookman(this, data->Route, data->Unknown44);
			brain->Hookman = CurrentRace.Hookmen[data->Unknown09];
			Brain = brain;
			Kind = KIND_OPPONENT;
			break;
		}
		case mcRaceOpponent::KIND_COP:
#line 277
			Brain = NEW aiCop(this, data->Route, data->PreRacePath, data->RespawnCop, data->AttackPlayersOnly,
				data->CopBehaveAlongside, data->CopBehaveBlock, data->CopBehaveNudge, data->CopBehaveRam);
			Kind = KIND_COP;
			break;
		default:
#line 281
			Brain = NEW aiBrain(this, data->Route, data->PreRacePath);
			Kind = KIND_RACE;
			break;
		}
		break;
	}

	if (Brain->Type == aiBrain::TYPE_COP)
		Car->GetSim()->Locked |= vehCarSim::LOCKED_SLIPSTREAM;
	else
		Car->GetSim()->UpdateSlipstreamLock();

	float throttle = data->ThrottleLimit;
	datArgParser::Get("maxThrottle", 0, throttle);
	Brain->SetThrottleLimit(throttle);
	Brain->SetRubberBandMaxDist(data->RubberBandMaxDist);
	Brain->SetRubberBandMinDist(data->RubberBandMinDist);
	Brain->SetRubberBandMinThrottle(data->RubberBandMinThrottle);
	Brain->SetRubberBandBehindMinDist(data->RubberBandBehindMinDist);
	Brain->SetRubberBandBehindMaxDist(data->RubberBandBehindMaxDist);
	Brain->SetRubberBandBehindMaxThrottle(data->RubberBandBehindMaxThrottle);
	Brain->SetRubberBandMinSpeed(data->RubberBandMinSpeed);
	if (datArgParser::Get("norubberbanding"))
		Brain->ResetRubberBand();
	Brain->Init();
	((aiCarInput *)Car->Input)->SetRaceLine(Brain->RaceLine);
	Car->GetModel()->Unknown965C = data->Competitor;

	carAIInfo *info = Car->GetSim()->AIInfo;
	if (data->TurnConst >= 0.0f)
		info->TurnConst = data->TurnConst;
	if (data->HandbrakeEarlyTime >= 0.0f)
		info->HandbrakeEarlyTime = data->HandbrakeEarlyTime;
	if (data->MaxBrakeDeceleration >= 0.0f)
		info->MaxBrakeDeceleration = data->MaxBrakeDeceleration;
	if (data->HandbrakeSteerMultiplier >= 0.0f)
		info->HandbrakeSteerMultiplier = data->HandbrakeSteerMultiplier;
	if (data->SteerScalar >= 0.0f)
		info->SteerScalar = data->SteerScalar;
	if (data->CarFrictionHandling >= 0.0f)
		info->CarFrictionHandling = data->CarFrictionHandling;
	if (data->FrictionMultiplier >= 0.0f)
		info->FrictionMultiplier = data->FrictionMultiplier;
	if (data->SlidingFrictionFactor >= 0.0f)
		info->SlidingFrictionFactor = data->SlidingFrictionFactor;

	Enabled = data->Enabled;
	const phBound *bound = Car->GetSim()->GetBound();
	Radius = bound->GetRadius();
	Radius2 = Radius * Radius;
	Vector3 min, max;
	min.Set(bound->Min);
	max.Set(bound->Max);
	HalfWidth = (max.x - min.x) * 0.5f;
	HalfLength = (max.z - min.z) * 0.5f;
	Velocity.Set(0.0f, 0.0f, 0.0f);
	Speed = 0.0f;
	Direction = Car->GetSim()->Collider->GetMatrix().c;
	Direction.Scale(-1.0f);
	parFileIO::Load();
	return true;
}

// 0x004B0810
void aiOpponent::Respawn()
{
	Car->GetSim()->vehChassis::Reset();
	RACEMGR->Race->Triggers.FUN_005155c0(Car->Player);
	if (Car->GetSim()->Nitro)
		Car->GetSim()->Nitro->Refill();
	Brain->ResetGoal();
}

// 0x004B0860
void aiOpponent::UpdateBeforeStart()
{
	Brain->UpdateBeforeStart();
	Goal.Copy(Brain->Goal);
	UpdateInput();
}

// 0x004B0890
void aiOpponent::BackToLine()
{
	mcCar *car = Car;
	vehCarSim *sim = car->GetSim();
	bool found = false;
	if (Brain->Line.IsValid()) {
		Vector3 position;
		Brain->Line.FUN_004b53b0(position, car->Matrix.d);
		found = true;
		position.AddScaled(Goal.Unknown28, 4.0f);
		Goal.Position.Set(position);
		Goal.Direction.Scale(Goal.Unknown28, 0.45f);
	}
	if (fabsf(sim->Steering) < 0.05f) {
		if (!found)
			Goal.Position += car->GetBackward() * 5.0f;
	} else {
		TurnInPlace();
	}
}

// 0x004B09B0
float aiOpponent::FUN_004b09b0(float radius, float distance)
{
	float deceleration = Car->GetSim()->AIInfo->MaxBrakeDeceleration;
	float speed = GetTurnSpeed(radius);
	float scale = 1.0f / (deceleration * 0.5f);
	float constant = -distance;
	float times[2];                                      // the one in the past is the second
	FUN_005cec40(speed * scale, constant * scale, &times[1], &times[0], 0.001f);
	return times[0] * deceleration + speed;
}


// 0x004B0A20
float aiOpponent::GetCornerSpeed(const Vector3 &direction)
{
	if (Brain->RaceLine < aiBrain::DefaultRaceLine) {
		// How straight it goes on: 1 if both turns are less than 15 degrees, a guess.
		float straight = (1.0f - FlatDot(Car->GetBackward(), direction)) * 0.508666f * ((1.0f + FlatDot(Goal.Direction, direction)) * 0.508666f);
		straight = Clamp(straight, 0.0f, 1.0f);
		if (straight > 0.999f)
			return MaxLinearSpeed * MPH;
		return ((MaxTurnSpeed - MinTurnSpeed) * straight + MinTurnSpeed) * MPH;
	}

	Vector3 flat = Car->GetBackward();
	flat.y = 0.0f;
	flat.Normalize();
	float cosine = Clamp(fabsf(FlatDot(flat, direction)), -0.99999f, 0.99999f);
	float speed = GetTurnSpeed(fabsf(18.0f / acosf(cosine)) * 0.18726592f);
	speed = Min(speed, TOP_SPEED);

	float turnSpeed;
	if (Goal.Unknown1C > 0.0f) {
		float distance = Goal.Unknown1C;
		float radius = Goal.Unknown20;
		turnSpeed = FUN_004b09b0(radius, distance);
		turnSpeed = Min(turnSpeed, TOP_SPEED);
	} else {
		turnSpeed = TOP_SPEED;
	}
	return Min(speed, turnSpeed);
}

// 0x004B0BF0
void aiOpponent::UpdateStuck()
{
	const Matrix34 &matrix = Car->Matrix;
	vehCarSim *sim = Car->GetSim();
	Goal.Position.Set(matrix.d);
	Goal.Direction.Set(ORIGIN);
	Goal.Speed = 0.0f;
	switch (Stuck->Mode) {
	case aiCarStuck::MODE_1:
		BackToLine();
		break;
	case aiCarStuck::MODE_REVERSE:
		Goal.Position.Subtract(matrix.c * 5.0f);
		break;
	case aiCarStuck::MODE_ON_SIDE:
	case aiCarStuck::MODE_ON_SIDE_RIGHT: {
		// Puts the car on its wheels.
		Matrix34 upright(matrix);
		upright.b.Set(0.0f, 1.0f, 0.0f);
		upright.a.Cross(upright.b, matrix.c);
		upright.a.Normalize();
		upright.c.Cross(upright.a, upright.b);
		upright.d.y += 0.3f;
		sim->GetICS()->SetMatrix(upright);
		break;
	}
	}
}

// 0x004B0D80
void aiOpponent::Update()
{
	mcCar *car = Car;
	vehCarSim *sim = car->GetSim();
	if (sim->Mode != vehCarSim::MODE_DRIVE)
		return;

	if (RAILNETWORK->Router->Min.y - 10.0f > car->Matrix.d.y) {
		Displayf("aiOpponent fallen through world - resetting");
		Reset();
		return;
	}

	Velocity = sim->Collider->GetMatrix().d;
	Velocity.Subtract(sim->Collider->LastMatrix.d);
	Velocity.Scale(datTimeManager::GetInvSeconds());
	Speed = Velocity.Mag();
	Direction = sim->Collider->GetMatrix().c;
	Direction.Scale(-1.0f);
	Direction.y = 0.0f;
	Direction.RotateY(sim->Steering * (-PI / 4));
	Direction.Lerp(0.01f, Direction, Velocity);
	Direction.y = 0.0f;

	Stuck->Update();
	CountTeleports();
	RAILNETWORK->Obstacles->Update(this);

	if ((Brain->Type == aiBrain::TYPE_RACE || Brain->Type == aiBrain::TYPE_HOOKMAN) && Stuck->TakeTeleport()) {
		Respawn();
		return;
	}

	if (Stuck->Mode != aiCarStuck::MODE_NONE) {
		UpdateStuck();
	} else {
		UpdateBrain();
		Vector3 direction;
		if (Unknown60) {
			const Vector3 &position = car->Matrix.d;
			unsigned short roadIndex;
			if (RAILNETWORK->Router->FindRoads(position, &roadIndex, 1)) {
				Vector3 from, to;
				float distance;
				aiRoad *road = RAILNETWORK->GetRoad(roadIndex);
				int count = road->FindCurb(position, from, to, distance);
				if (count > 0 && count <= 2 && RAILNETWORK->Router->RunningOnRail(position, 5.0f) == 0xffff) {
					// Drives on, 2 meters beside the middle of the road.
					Goal.Direction.Set(to);
					Goal.Direction.Subtract(from);
					Goal.Direction.Normalize();
					bool behind = FlatDot(Goal.Position - position, Goal.Direction) < 0.0f ? true : false;
					Vector3 relative;
					relative.Subtract(position, from);
					float side = 2.0f - Goal.Direction.CrossY(relative);
					Vector3 target;
					target.Set(side * Goal.Direction.z, 0.0f, -(side * Goal.Direction.x));
					target.Add(position);
					Goal.Position.Set(target);
					if (behind)
						Goal.Direction.Scale(-1.0f);
					Goal.Position += Goal.Direction * (sim->Speed * 0.1f + 5.0f);
				}
			}
		}
		FindObstacles();

		const Vector3 &position = car->Matrix.d;
		FUN_004bbd10(position, Goal.Position, Goal.Direction, direction, Path, PathDirections);
		for (int i = 0; i < NumPathPoints; i++)
			Path[i].Add(position);
		float speed = GetCornerSpeed(direction);
		if (!Brain->IgnoresObstacles()) {
			Vector3 old;
			old.x = Goal.Position.x;
			old.z = Goal.Position.z;
			AvoidObstacles();
			float distance = Goal.Position.FlatDist(old);
			speed = sqrtf(distance * (4.0f * MPH) + speed * speed);
			FUN_004bbd10(position, Goal.Position, Goal.Direction, direction, 0, 0);
			speed = Min(speed, GetCornerSpeed(direction));
		}
		if (Goal.Speed < 133.112f)
			Goal.Speed = Min(speed, Goal.Speed);
	}
	UpdateInput();
	Brain->UpdateCar();
}

