// "Race" is what GetName returns. aiStateRace and UpdateRecoveryTeleport are in the messages of the exe; the file name and the other
// names are ours.
#include "mcai/state.h"
#include "core/output.h"
#include "mcai/brain.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/racestate.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"


static float TimePerMeter = 0.09f;                       // 0x006629D0
static float MinPlayerDistance2 = 150.0f * 150.0f;       // 0x006629DC

// 0x004C2650
aiStateRace::aiStateRace(aiBrain *brain) : aiStateDrive(brain)
{
	Unknown0A8 = true;
}

// 0x004C2670
const char *aiStateRace::GetName()
{
	return "Race";
}

// 0x004C2680
void aiStateRace::Restart()
{
	aiStateDrive::Restart();
	RecoveryTime = -1.0f;
	Teleports = 0;
}

// 0x004C26A0
bool aiStateRace::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	return aiStateDrive::GetGoal(position, direction, speed);
}

// 0x004C26B0
bool aiStateRace::Update()
{
	bool passed = aiStateDrive::Update();
	if (RecoveryTime < 0.0f || passed) {
		if (NumSpheres > 0) {
			aiSteerPlace place = Spheres[0].GetPlace();
			const Vector3 &position = Brain->GetPosition();
			float x = place.Center.x - position.x;
			float z = place.Center.y - position.z;
			RecoveryTime = sqrtf(x * x + z * z) * TimePerMeter;
			RecoveryTime = Clamp(RecoveryTime, 8.0f, 35.0f);
		} else {
			RecoveryTime = 99999.0f;
		}
	}
	return passed;
}

// Puts the car back on its route if it needs too long and no player sees it.
// 0x004C27A0
bool aiStateRace::UpdateRecoveryTeleport()
{
	if (!Unknown0A8)
		return false;
	if (LastTime < 0.0f)
		return false;
	if (RACESTATE->GetTime() - LastTime > RecoveryTime && NumSpheres > 1) {
		aiSteerPlace place = Spheres[1].GetPlace();
		bool seen = false;
		for (int i = 0; i < CurrentRace.NumPlayers && !seen; i++) {
			if (PLAYERMGR->IsValid(i)) {
				mcPlayer *player = GetPlayer(i);
				if (Brain->GetPosition().FlatDist2(player->GetPosition()) < MinPlayerDistance2) {
					seen = true;
				} else {
					const Vector3 &position = player->GetPosition();
					float x = place.Center.x - position.x;
					float z = place.Center.y - position.z;
					if (x * x + z * z < MinPlayerDistance2)
						seen = true;
				}
			}
		}
		if (!seen) {
			Matrix34 matrix;
			matrix.Set(Brain->LastMatrix);
			matrix.LookAt(Brain->LastPosition);
			Vector3 velocity;
			velocity.Subtract(Brain->LastPosition, matrix.d);
			velocity.y = 0.0f;
			velocity.Normalize();
			velocity.Scale(20.0f);
			matrix.d.y += 1.0f;
			RecoveryTime += 30.0f;
			Teleports++;
			Displayf("aiStateRace:UpdateRecoveryTeleport - teleporting myself, %d", Teleports);
			Brain->Teleport(matrix, velocity);
			return true;
		}
	}
	return false;
}

// 0x004C29D0
bool aiStateRace::GetSpheres(aiSteerSpheres &spheres, float &speed)
{
	bool result = aiStateDrive::GetSpheres(spheres, speed);
	UpdateRecoveryTeleport();
	return result;
}
