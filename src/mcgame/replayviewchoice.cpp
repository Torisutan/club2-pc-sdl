// The original name of this file is not known. The code lies behind the one that forms the cameras and has its own data in the exe.
#define ATL_ARRAY_FILE "../../../age/src\\atl/Array.h"

#include "mcgame/moviedirector.h"

#include "core/output.h"
#include "data/random.h"


// 0x00473AB0
int mcReplayViewChoice::GetNext()
{
	Current++;
	if (Current >= Choices.GetCount())
		Current = 0;
	return Choices[Current].View;
}

// 0x00473AD0
void mcReplayViewChoice::Accept()
{
	Choices[Current].Count++;
	// Go on behind the last good one, not behind the ones that were tried
	int next = Last + 1;
	if (next != Current) {
		Current = next;
		if (Current >= Choices.GetCount())
			Current = 0;
	}
	Last = Current;
}

// 0x00473B10
void mcReplayViewChoice::RandomizeCamChoiceTable()
{
	Warningf("  mcReplayViewChoice::RandomizeCamChoiceTable() is being called ");
	int count = Choices.GetCount();
	for (int i = 0; i < count; i++) {
		int j = LocalRandom.irand() % count;
		Choice choice = Choices[i];
		Choices[i] = Choices[j];
		Choices[j] = choice;
	}
}

// 0x00473C20
void mcReplayViewChoice::Reset()
{
	Warningf("  mcReplayViewChoice::Reset() is being called ");
	for (int i = 0; i < Choices.GetCount(); i++)
		Choices[i].Count = 0;
	RandomizeCamChoiceTable();
	Current = LocalRandom.irand(0, Choices.GetCount() - 1);
	Last = Current;
}

// 0x00473C90
void mcReplayViewChoice::Init()
{
	Choices.SetCount(11);
	Choices[0].Set(VIEW_DOLLY);
	Choices[1].Set(VIEW_DOLLY1);
	Choices[2].Set(VIEW_DOLLY2);
	Choices[3].Set(VIEW_POINT);
	Choices[4].Set(VIEW_ELLIPSOID);
	Choices[5].Set(VIEW_POV);
	Choices[6].Set(VIEW_FOLLOW);
	for (int i = 7; i < 10; i++)
		Choices[i].Set(VIEW_FOLLOW);
}

// 0x00473D40
mcReplayViewChoice::mcReplayViewChoice()
{
	Init();
	Reset();
}
