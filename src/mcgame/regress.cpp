#include "mcgame/regress.h"
#include "core/output.h"
#include "data/random.h"
#include "data/regress.h"
#include "data/timemgr.h"
#include "mcai/ambienttraffic.h"
#include "mcfe/hub.h"
#include "mcgame/car.h"
#include "mcgame/layerfrontend.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcdata.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "mcgame/racer.h"
#include "mcgame/racestate.h"
#include "ph/level.h"


template <class T> static void Add(const T &value)
{
	datRegress::Add(&value, sizeof(value));
}

static void AddICS(const phInertialCS *ics)
{
	Add(ics->Matrix);
	Add(ics->Momentum);
	Add(ics->AngMomentum);
	Add(ics->Velocity);
	Add(ics->AngVelocity);
}

void RegressEndFrame()
{
	datRegress::Note("state=%d.%d.%d", GAMESTATE->State, GAMESTATE->SimulationPaused, GAMESTATE->PausedLocally);
	if (GAMESTATE->State == mcGameStateBase::STATE_FRONTEND) {
		mcLayerFrontEnd *layer = (mcLayerFrontEnd *)mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_FRONTEND);
		if (layer && layer->GetHub())
			datRegress::Note("screen=%d", layer->GetHub()->GetCurrentScreen());
	}

	datRegress::Begin("time");
	Add(datTimeManager::GetSeconds());
	Add(datTimeManager::GetElapsedTime());
	Add(datTimeManager::GetFrameCount());
	datRegress::End();

	datRegress::Begin("random");
	Add(Random);
	Add(LocalRandom);
	datRegress::End();

	if (GAMESTATE->State == mcGameStateBase::STATE_GAME || GAMESTATE->State == mcGameStateBase::STATE_REPLAY) {
		datRegress::Begin("race");
		Add(RACESTATE->State);
		Add(RACESTATE->StateTime);
		Add(RACESTATE->Time);
		datRegress::End();
		datRegress::Note("phase=%d", RACESTATE->State);

		if (RACERS) {
			datRegress::Begin("cars");
			for (int i = 0; i < RACERS->Count; i++) {
				if (RACERS->Racers[i] && RACERS->Racers[i]->GetCar())
					AddICS(RACERS->Racers[i]->GetCar()->GetSim()->GetICS());
			}
			datRegress::End();
		}

		if (PLAYERMGR && PLAYERMGR->IsValid(0)) {
			mcPlayer *player = PLAYERMGR->GetPlayer(0);
			if (player->GetCamera()) {
				datRegress::Begin("camera");
				Add(player->GetCamera()->GetMatrix());
				datRegress::End();
			}
			if (player->GetCar()) {
				const Vector3 &position = player->GetCar()->GetPosition();
				datRegress::Note("player=%.2f,%.2f,%.2f", HalfAwayFromZero(position.x), HalfAwayFromZero(position.y), HalfAwayFromZero(position.z));
			}
		}

		if (PHLEVEL) {
			// By level index: the lists themselves have gaps.
			int i;
			datRegress::Begin("active");
			for (i = 0; i < PHLEVEL->MaxObjects; i++) {
				if (PHLEVEL->States[i] == phLevel::STATE_ACTIVE) {
					const phCollider *collider = PHLEVEL->Active[PHLEVEL->Indices[i]].Collider;
					Add(i);
					if (collider->InertialCS)
						AddICS(collider->InertialCS);
				}
			}
			datRegress::End();

			datRegress::Begin("inactive");
			for (i = 0; i < PHLEVEL->MaxObjects; i++) {
				if (PHLEVEL->States[i] == phLevel::STATE_INACTIVE) {
					Add(i);
					Add(PHLEVEL->Inactive[PHLEVEL->Indices[i]].Inst->GetMatrix());
				}
			}
			datRegress::End();
			datRegress::Note("objects=%d.%d.%d.%d", PHLEVEL->NumActive, PHLEVEL->NumInactive, PHLEVEL->NumFixed, PHLEVEL->NumStatic);
		}
		if (TRAFFIC)
			datRegress::Note("traffic=%d", TRAFFIC->NumActive);
	}
	datRegress::EndFrame();
}
