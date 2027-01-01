#include "mcgame/cinematiccs.h"

#include "data/parser.h"
#include "ph/collider.h"


// 0x0046DE90
mcCinematicShot::mcCinematicShot()
{
	Unknown04 = -1;
	TrackTo.Set(0.0f, 1.0f, 0.5f);
	Offset.Set(0.0f, 0.0f, 2.0f);
	DistMin = 2.0f;
	DistMax = 5.0f;
}

// 0x0046DED0
mcCinematicShot::~mcCinematicShot()
{
}

// 0x0046DEE0
void mcCinematicShot::FileIO(datParser &parser)
{
	parser.AddValue("TrackTo", &TrackTo);
	parser.AddValue("Offset", &Offset);
	parser.AddValue("DistMin", &DistMin);
	parser.AddValue("DistMax", &DistMax);
}

// 0x0046DF50
mcCinematicCS::~mcCinematicCS()
{
}

// 0x0046DFB0
void mcCinematicCS::SetShot(int shot, float distance)
{
	if (shot == Shot)
		return;
	if (shot > SHOT_NONE) {
		const mcCinematicShot &settings = Shots[shot];
		Vector3 trackTo(settings.TrackTo);
		Vector3 offset(settings.Offset);
		float distMin = settings.DistMin;
		float distMax = settings.DistMax;
		float side = Sim->GetICS()->AngVelocity.Dot(YAXIS);
		switch (shot) {
		case SHOT_BURNOUT:
			side = Sim->GetSteering();
			break;
		case SHOT_SIDE:
			side = -Sim->GetSteering();
			break;
		case SHOT_WHEELIE:
		case SHOT_TURN:
			offset.Scale(distance);
			distMin *= distance;
			distMax *= distance;
			break;
		}
		if (side > 0.0f) {
			trackTo.x = -trackTo.x;
			offset.x = -offset.x;
		}
		TrackTo = trackTo;
		SetOffset(offset);
		SSDistMin = distMin;
		SSDistMax = distMax;
		Resetting = 1;
	}
	Shot = shot;
}

// 0x0046E140
void mcCinematicCS::FileIO(datParser &parser)
{
	mcTrackCS::FileIO(parser);
	Shots[SHOT_WHEELIE].FileIO(*parser.AddParser("Wheelie"));
	Shots[SHOT_NOSIE].FileIO(*parser.AddParser("Nosie"));
	Shots[SHOT_SIDE].FileIO(*parser.AddParser("Side"));
	Shots[SHOT_BURNOUT].FileIO(*parser.AddParser("Burnout"));
	Shots[SHOT_AIR].FileIO(*parser.AddParser("Air"));
	Shots[SHOT_TURN].FileIO(*parser.AddParser("Turn"));
	Shots[SHOT_REVERSE].FileIO(*parser.AddParser("Reverse"));
}

// 0x0046E230
mcCinematicCS::mcCinematicCS()
{
	BlendTime = 0.8f;
	SSDistMin = 2.0f;
	SSDistMax = 5.0f;
	MinAppXZPos = 3.5f;
	MaxAppXZPos = 9.5f;
	MinSpeed = 10.0f;
	MaxSpeed = 50.0f;
	Shot = SHOT_NONE;

	Shots[SHOT_WHEELIE].Set(1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.9f, 0.8f, 1.0f);
	Shots[SHOT_NOSIE].Set(0.0f, 1.0f, 0.0f, 2.0f, 1.0f, -3.0f, 3.0f, 5.0f);
	Shots[SHOT_SIDE].Set(0.0f, 1.0f, 0.0f, 0.0f, 3.0f, 7.3f, 4.0f, 9.0f);
	Shots[SHOT_BURNOUT].Set(0.0f, 1.0f, 0.0f, 2.5f, 0.5f, 4.0f, 4.0f, 5.0f);
	Shots[SHOT_AIR].Set(0.0f, 1.0f, 0.0f, 3.0f, 5.0f, 5.0f, 6.0f, 8.0f);
	Shots[SHOT_TURN].Set(-0.5f, 1.0f, 0.0f, -0.27f, 0.23f, 0.9f, 0.8f, 1.0f);
	Shots[SHOT_REVERSE].Set(0.0f, 1.0f, 0.0f, 0.0f, 1.0f, -3.0f, 2.0f, 3.0f);
}
