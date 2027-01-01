#include "mcgame/racepeds.h"

#include "core/new.h"
#include "data/tokenizer.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "vector/mathutil.h"

#include <string.h>


// 0x00498000
mcControlledPed::mcControlledPed()
{
	Model[0] = 0;
	NumVariants = 1;
	for (int i = 0; i < MaxVariants; i++)
		Variants[i] = RandomVariant;
	TriggerControlled = false;
	Loop = false;
	Recover = false;
	NumNodes = 0;
	Nodes = 0;
}

// 0x00498030
mcControlledPed::~mcControlledPed()
{
	delete[] Nodes;
}

// 0x00498040
int mcControlledPed::GetState(const char *name)
{
	if (stricmp(name, "Walking") == 0)
		return STATE_WALKING;
	if (stricmp(name, "Standing") == 0)
		return STATE_STANDING;
	if (stricmp(name, "Start") == 0)
		return STATE_START;
	if (stricmp(name, "Ready") == 0)
		return STATE_START;
	if (stricmp(name, "Set") == 0)
		return STATE_WALKING;
	if (stricmp(name, "Go") == 0)
		return STATE_WALKING;
	if (stricmp(name, "DrawGun") == 0)
		return STATE_DRAW_GUN;
	if (stricmp(name, "WaveOff") == 0)
		return STATE_WAVE_OFF;
	if (stricmp(name, "Celebrate") == 0)
		return STATE_CELEBRATE;
	if (stricmp(name, "Look") == 0)
		return STATE_LOOK;
	if (stricmp(name, "Wow") == 0)
		return STATE_WOW;
	if (stricmp(name, "Default") == 0)
		return STATE_WALKING;
	return 0;
}

// 0x00498170
void mcControlledPed::Load(datBaseTokenizer &tokenizer)
{
	Vector3 position, direction;
	char state[0x40];
	tokenizer.MatchIToken("ControlledPed");
	tokenizer.MatchToken("{");
	tokenizer.MatchIToken("PosDir");
	tokenizer.GetVector(position);
	tokenizer.GetVector(direction);
	tokenizer.MatchIToken("Properties");
	tokenizer.MatchToken("{");
	tokenizer.MatchIToken("Model");
	tokenizer.GetToken(Model, sizeof(Model));
	tokenizer.MatchIToken("State");
	tokenizer.GetToken(state, sizeof(state));
	int idleAnim = GetState(state);
	tokenizer.MatchIToken("TriggerControlled");
	TriggerControlled = tokenizer.GetInt() != 0;
	tokenizer.MatchIToken("Loop");
	Loop = tokenizer.GetInt() != 0;
	tokenizer.MatchIToken("Recover");
	Recover = tokenizer.GetInt() != 0;
	tokenizer.MatchIToken("Time");
	float idleTime = tokenizer.GetFloat();
	if (tokenizer.CheckIToken("NumOfVariants")) {
		int count = tokenizer.GetInt();
		for (int i = 0; i < count; i++) {
			int variant;
			if (tokenizer.CheckIToken("Random"))
				variant = RandomVariant;
			else
				variant = tokenizer.GetInt();
			if (i < MaxVariants)
				Variants[i] = variant;
		}
		NumVariants = Clamp(count, 1, MaxVariants);
	}
	tokenizer.MatchToken("}");
	tokenizer.MatchIToken("NumPedPathNode");
	NumNodes = tokenizer.GetInt() + 1;
#line 102
	Nodes = NEW Node[NumNodes];
	Nodes[0].Position = position;
	Nodes[0].Direction = direction;
	Nodes[0].IdleTime = idleTime;
	Nodes[0].IdleAnim = idleAnim;
	for (int i = 1; i < NumNodes; i++) {
		tokenizer.MatchIToken("PosDir");
		tokenizer.GetVector(Nodes[i].Position);
		tokenizer.GetVector(Nodes[i].Direction);
		tokenizer.MatchIToken("IdleTime");
		Nodes[i].IdleTime = tokenizer.GetFloat();
		tokenizer.MatchIToken("IdleAnim");
		tokenizer.GetToken(state, sizeof(state));
		Nodes[i].IdleAnim = GetState(state);
		Nodes[i].Position.y = Nodes[0].Position.y;
	}
	tokenizer.MatchToken("}");
	// Put the nodes on the ground.
	for (int j = 0; j < NumNodes; j++) {
		static Vector3 up(0.0f, 1.0f, 0.0f);
		static Vector3 down(0.0f, 5.0f, 0.0f);
		phSegment segment;
		phIntersection intersection;
		segment.Set(Nodes[j].Position + up, Nodes[j].Position - down);
		if (PHLEVEL->TestSegment(&segment, &intersection, 0, 0x11))
			Nodes[j].Position = intersection.Position;
	}
}
