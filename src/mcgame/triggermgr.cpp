// The triggers of a race. All names are ours, and so is the file name.
#include "mcgame/triggermgr.h"

#include "core/output.h"
#include "data/tokenizer.h"
#include "gfx/rstate.h"
#include "mcai/manager.h"
#include "mcai/opponent.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mcgame/trigger.h"
#include "mcgame/triggerarrayfactory.h"


// 0x005152E0
bool mcTriggerMgr::Load(datBaseTokenizer &tokenizer)
{
	mcTriggerArrayFactory factory;
	int count = tokenizer.GetInt();
	factory.Load(tokenizer, count, Triggers);
	return true;
}

// 0x00515310
bool mcTriggerMgr::LoadTimers(datBaseTokenizer &tokenizer)
{
	mcTriggerArrayFactory factory;
	int count = tokenizer.GetInt();
	factory.Load(tokenizer, count, Timers);
	return true;
}

// 0x005153B0
void mcTriggerMgr::DeleteAll(atArray<mcTrigger *> &triggers)
{
	int count = triggers.GetCount();
	for (int i = 0; i < count; i++) {
		delete triggers[i];
		triggers[i] = 0;
	}
	triggers.Clear();
}

// 0x00515400
void mcTriggerMgr::ResetAll(atArray<mcTrigger *> &triggers)
{
	int count = triggers.GetCount();
	for (int i = 0; i < count; i++)
		triggers[i]->Reset();
}

// 0x00515430
void mcTriggerMgr::FUN_00515430()
{
	Active.Reallocate(Timers.GetCount() + Triggers.GetCount());
}

// 0x00515450
bool mcTriggerMgr::UpdateActive()
{
	SomeDone = false;
	if (Active.GetCount() == 0)
		return true;
	int count = Active.GetCount();
	int i = 0;
	while (i < count) {
		Active[i]->Update();
		if (Active[i]->State == mcTrigger::STATE_DONE)
			SomeDone = true;
		if (Active[i]->State != mcTrigger::STATE_ACTIVE) {
			Active[i] = Active[count - 1];
			Active.RemoveLast();
			count--;
		} else {
			i++;
		}
	}
	return true;
}

// 0x005154B0
void mcTriggerMgr::Draw()
{
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull((gfxCullMode)1);
	int count = Triggers.GetCount();
	for (int i = 0; i < count; i++) {
		if (Triggers[i]->State == mcTrigger::STATE_WAITING)
			Triggers[i]->Draw();
	}
	gfxRenderState::SetCull(cull);
}

// 0x00515530
void mcTriggerMgr::SetAllNumAmbients(atArray<mcTrigger *> &triggers, int count)
{
	int numTriggers = triggers.GetCount();
	for (int i = 0; i < numTriggers; i++)
		triggers[i]->SetNumAmbients(count);
}

// 0x00515560
bool mcTriggerMgr::IsActive(const mcTrigger *trigger)
{
	int count = Active.GetCount();
	for (int i = 0; i < count; i++) {
		if (trigger == Active[i])
			return true;
	}
	return false;
}

// 0x00515590
void mcTriggerMgr::AllOpponentLapDone(int opponent, int lapsLeft, atArray<mcTrigger *> &triggers)
{
	int count = triggers.GetCount();
	for (int i = 0; i < count; i++)
		triggers[i]->OpponentLapDone(opponent, lapsLeft);
}

// 0x005155C0
void mcTriggerMgr::FUN_005155c0(int player)
{
	int count = Triggers.GetCount();
	for (int i = 0; i < count; i++)
		Triggers[i]->Restart(player);
}

// 0x005155F0
mcTriggerMgr::mcTriggerMgr()
{
	Init();
}

// 0x004F7000
void mcTriggerMgr::Init()
{
	Shutdown();
}

// 0x00515630
void mcTriggerMgr::Shutdown()
{
	SomeDone = true;
	Enabled = true;
	DeleteAll(Triggers);
	DeleteAll(Timers);
	Active.Clear();
}

// 0x00515670
bool mcTriggerMgr::AddActive(mcTrigger *trigger)
{
	Active.Append(trigger);
	return true;
}

// 0x005156B0
bool mcTriggerMgr::StartTimers()
{
	int count = Timers.GetCount();
	for (int i = 0; i < count; i++) {
		mcTrigger *timer = Timers[i];
		if (!IsActive(timer)) {
			timer->Start(0);
			AddActive(Timers[i]);
		}
	}
	return true;
}

// 0x00515700
void mcTriggerMgr::SetNumAmbients(int count)
{
	SetAllNumAmbients(Triggers, count);
	SetAllNumAmbients(Timers, count);
}

// 0x00515730
void mcTriggerMgr::OpponentLapDone(int opponent, int lapsLeft)
{
	AllOpponentLapDone(opponent, lapsLeft, Triggers);
}

// 0x00515750
mcTriggerMgr::~mcTriggerMgr()
{
	Shutdown();
}

// 0x00515790
void mcTriggerMgr::Reset()
{
	ResetAll(Triggers);
	ResetAll(Timers);
	Active.SetCount(0);
	StartTimers();
}

// 0x005157D0
void mcTriggerMgr::TestOpponent(int opponent)
{
	int count = Triggers.GetCount();
	for (int i = 0; i < count; i++) {
		mcTrigger *trigger = Triggers[i];
		if (trigger->State == mcTrigger::STATE_WAITING && (trigger->OpponentTriggered == -1 || trigger->OpponentTriggered == opponent)) {
			if (trigger->Test(OPPONENTMGR->GetOpponent(opponent))) {
				AddActive(trigger);
				Displayf("Trigger %d is Activated by Opponent %d ", i, opponent);
			}
		}
	}
}


// 0x00515860
void mcTriggerMgr::TestPlayer(int player)
{
	int count = Triggers.GetCount();
	for (int i = 0; i < count; i++) {
		mcTrigger *trigger = Triggers[i];
		if (trigger->PlayerTriggered && trigger->State == mcTrigger::STATE_WAITING && PLAYERMGR->IsValid(player)) {
			if (trigger->Test(GetPlayer(player))) {
				AddActive(trigger);
				Displayf("Trigger %d is Activated by Player %d ", i, player);
			}
		}
	}
}

// 0x00515910
void mcTriggerMgr::Update()
{
	if (!Enabled)
		return;
	for (int i = 0; i < CurrentRace.NumPlayers; i++)
		TestPlayer(i);
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++)
		TestOpponent(i);
	UpdateActive();
}
