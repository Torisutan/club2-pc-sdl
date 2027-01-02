// The file name, the class name and CalculateIsectRoadIndex are from texts in the exe; the other names are ours.
#include "mcai/trafficcontrol.h"

#include <math.h>
#include <string.h>

#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "mcai/railnetwork.h"
#include "mcai/trafficlight.h"
#include "vector/geometry.h"


#define YELLOW_PERIOD 2.50001f

// 0x00501980
aiTrafficControl::aiTrafficControl()
{
	Count = 0;
	Indices = 0;
	Current = 0;
	Timer = -1000.0f;
	IsYellow = true;
	GreenPeriod = 10.0f;
	ForceGreenTimer = -1.0f;
	Intersection = 0xffff;
	CrossTraffic = 0;
	for (int i = 0; i < MaxCrossTraffic; i++)
		CrossLights[i] = -1;
	ForcedGreenLight = 0xffff;
}

// 0x005019D0
aiTrafficControl::~aiTrafficControl()
{
	if (Indices)
		delete[] Indices;
}

// 0x005019E0
void aiTrafficControl::ForceGreenLight(int light)
{
	ForcedGreenLight = Indices[light];
}

// 0x00501A00
bool aiTrafficControl::Load(datTagFile &file, int version)
{
	file.GetFile()->Read(&Count, sizeof(Count));
	Indices = NEW unsigned short[Count];
	file.GetFile()->Read(Indices, Count * sizeof(unsigned short));
	return true;
}

// 0x00501A40
void aiTrafficControl::SetPairBefore(unsigned short light)
{
	int i;
	for (i = 0; i < Count; i++) {
		if (CrossLights[i] == light)
			break;
	}
	if (i < 2)
		CrossTraffic = 1;
	else
		CrossTraffic = 2;
}

// 0x00501A80
void aiTrafficControl::SetCurrentBefore(unsigned short light)
{
	int i;
	for (i = 0; i < Count; i++) {
		if (Indices[i] == light)
			break;
	}
	if (i == 0)
		Current = Count - 1;
	else
		Current = (short)(i - 1);
}

// 0x00501AC0
void aiTrafficControl::Synchronize()
{
	if (ForceGreenTimer == -1.0f)
		return;
	if (CrossTraffic > 0)
		SetPairBefore(ForcedGreenLight);
	else
		SetCurrentBefore(ForcedGreenLight);
	if (GreenPeriod != -1.0f && GreenPeriod != -2.0f) {
		float period = GreenPeriod + YELLOW_PERIOD;
		float rate = 1.0f / period;
		float periods = floorf(ForceGreenTimer * rate);
		if (CrossTraffic > 0) {
			int i;
			for (i = 0; i < Count; i++) {
				if (CrossLights[i] == ForcedGreenLight)
					break;
			}
			if (i >= 2)
				periods -= 1.0f;
			if (periods < 0.0f)
				periods = 0.0f;
		} else {
			float round = Count * period;
			float rounds = ForceGreenTimer / round;
			float steps = ceilf((rounds - floorf(rounds)) * round * rate);
			int i;
			for (i = 0; i < Count; i++) {
				int index = i + (int)steps;
				if (index >= Count)
					index -= Count;
				if (Indices[index] == ForcedGreenLight)
					break;
			}
			Current = (short)i;
		}
		Timer = ForceGreenTimer - periods * period;
	} else if (GreenPeriod == -2.0f) {
		GreenPeriod = -1.0f;
	}
}

// 0x00501C60
void aiTrafficControl::StopCrossTraffic()
{
	if (CrossTraffic != -1)
		CrossTraffic = 0;
}

// 0x00501C70
void aiTrafficControl::FindPairs()
{
	if (Count >= 2 && Count <= 4)
		CrossTraffic = 1;
	else
		CrossTraffic = -1;
	if (Count == 2) {
		CrossLights[0] = Indices[0];
		CrossLights[1] = Indices[1];
	} else if (Count == 3) {
		if (ForceGreenTimer == -1.0f)
			CrossTraffic = 1;
		Vector3 a = RAILNETWORK->GetTrafficLight(Indices[0])->Matrix.d;
		Vector3 b = RAILNETWORK->GetTrafficLight(Indices[1])->Matrix.d;
		Vector3 c = RAILNETWORK->GetTrafficLight(Indices[2])->Matrix.d;
		float ab = a.Dist2(b);
		float ac = a.Dist2(c);
		float bc = b.Dist2(c);
		if (ab > ac && ab > bc) {
			CrossLights[0] = Indices[0];
			CrossLights[1] = Indices[1];
			CrossLights[2] = Indices[2];
		} else if (ac > ab && ac > bc) {
			CrossLights[0] = Indices[0];
			CrossLights[1] = Indices[2];
			CrossLights[2] = Indices[1];
		} else if (bc > ab && bc > ac) {
			CrossLights[0] = Indices[1];
			CrossLights[1] = Indices[2];
			CrossLights[2] = Indices[0];
		}
	} else if (Count == 4) {
		if (ForceGreenTimer == -1.0f)
			CrossTraffic = 1;
		Vector3 first = RAILNETWORK->GetTrafficLight(Indices[0])->Matrix.d;
		CrossLights[0] = Indices[0];
		float largest = 0.0f;
		short i;
		for (i = 0; i < Count - 1; i++) {
			float distance2 = first.Dist2(RAILNETWORK->GetTrafficLight(Indices[i + 1])->Matrix.d);
			if (distance2 > largest) {
				largest = distance2;
				CrossLights[1] = Indices[i + 1];
			}
		}
		int next = 2;
		for (i = 0; i < Count - 1; i++) {
			if (CrossLights[1] != Indices[i + 1])
				CrossLights[next++] = Indices[i + 1];
		}
	}
}


// 0x00501FB0
void aiTrafficControl::CalculateIsectRoadIndex()
{
	float z = 0.0f;
	float x = 0.0f;
	for (short i = 0; i < Count; i++) {
		x += RAILNETWORK->GetTrafficLight(Indices[i])->Matrix.d.x;
		z += RAILNETWORK->GetTrafficLight(Indices[i])->Matrix.d.z;
	}
	float scale = 1.0f / Count;
	x *= scale;
	z *= scale;
	int road = RAILNETWORK->FindNearestRoad(Vector3(x, 0.0f, z));
	if (road == -1)
		Errorf("aiTrafficControl::CalculateIsectRoadIndex() could not find a road for the TLC< Road %d, Avg Center (%f , %f)", Intersection, x, z);
	Intersection = (unsigned short)road;
}

// 0x005020A0
aiWaitNode::aiWaitNode()
{
	Node = 0xffff;
	Timer = 0.0f;
}

// 0x005020B0
void aiWaitNode::Init(unsigned short node)
{
	Node = node;
}

// 0x005020C0
void aiWaitNode::Reset()
{
	RAILNETWORK->SetWait(Node, true);
	Timer = 7.5f;
}

// 0x005020E0
void aiTrafficControl::ShowPair(unsigned short pair)
{
	short i;
	if (pair == 1) {
		for (i = 0; i < Count; i++) {
			if (i < 2)
				RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_GREEN);
			else
				RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_RED);
		}
	} else {
		for (i = 0; i < Count; i++) {
			if (i < 2)
				RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_RED);
			else
				RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_GREEN);
		}
	}
}

// 0x00502170
void aiTrafficControl::ShowLight(unsigned short light)
{
	for (short i = 0; i < Count; i++) {
		if (light == Indices[i])
			RAILNETWORK->GetTrafficLight(Indices[i])->SetState(aiTrafficLight::STATE_GREEN);
		else
			RAILNETWORK->GetTrafficLight(Indices[i])->SetState(aiTrafficLight::STATE_RED);
	}
}

// 0x005021C0
bool aiTrafficControl::DoRailsCross(const aiRail *a, const aiRail *b)
{
	Vector3 startA = RAILNETWORK->GetNode(a->StartNode)->Position;
	Vector3 endA = RAILNETWORK->GetNode(a->EndNode)->Position;
	Vector3 startB = RAILNETWORK->GetNode(b->StartNode)->Position;
	Vector3 endB = RAILNETWORK->GetNode(b->EndNode)->Position;
	if (a->EndNode == b->EndNode)
		return true;
	float partA, partB;
	return FUN_00610040(startA.x, startA.z, endA.x, endA.z, &partA, startB.x, startB.z, endB.x, endB.z, &partB, false) ? true : false;
}

// 0x00502290
bool aiTrafficControl::FindRails(const aiTrafficLight *light, const aiRail **rails, int &count) const
{
	count = 0;
	int road = Intersection;
	for (int i = 0; i < light->NumNodes; i++) {
		unsigned short numRails = 0;
		unsigned short node = light->Nodes[i];
		const aiRail *first = RAILNETWORK->GetRails(node, numRails);
		for (int j = 0; j < numRails; j++) {
			if (!(first[j].Flags & aiRail::FLAG_SIDEWALK)) {
				const aiRail *rail = &first[j];
				while (rail && road == rail->Road) {
					rails[count++] = rail;
					unsigned short numNext = 0;
					rail = RAILNETWORK->GetRails(rail->EndNode, numNext);
				}
			}
		}
	}
	return true;
}

// 0x00502370
void aiTrafficControl::StartRoundRobin(float greenPeriod, int light, float forceGreenTimer)
{
	Current = 0;
	Timer = -1000.0f;
	IsYellow = true;
	GreenPeriod = greenPeriod;
	ForceGreenLight(light);
	ForceGreenTimer = forceGreenTimer;
	StopCrossTraffic();
	for (short i = 0; i < Count; i++)
		RAILNETWORK->GetTrafficLight(Indices[i])->Reset();
	Synchronize();
	ShowLight(Indices[Current]);
	Timer = greenPeriod;
}

// 0x00502400
void aiTrafficControl::StartCrossTraffic(float greenPeriod, int light, float forceGreenTimer)
{
	if (CrossTraffic == -1)
		Warningf("This Traffic Light Control in Intersection %d  Cannot have Cross Traffic", Intersection);
	Current = 0;
	Timer = -1000.0f;
	IsYellow = true;
	GreenPeriod = greenPeriod;
	ForceGreenLight(light);
	ForceGreenTimer = forceGreenTimer;
	SetPairBefore(CrossLights[light]);
	for (short i = 0; i < Count; i++)
		RAILNETWORK->GetTrafficLight(Indices[i])->Reset();
	Synchronize();
	ShowPair(CrossTraffic);
	Timer = greenPeriod;
}

// 0x005024B0
void aiTrafficControl::Update(float seconds)
{
	Timer -= seconds;
	if (Timer > 0.0f || GreenPeriod == -2.0f)
		return;
	if (GreenPeriod == -1.0f)
		GreenPeriod = -2.0f;
	short i;
	if (IsYellow) {
		IsYellow = false;
		if (CrossTraffic > 0) {
			if (CrossTraffic == 1)
				CrossTraffic = 2;
			else
				CrossTraffic = 1;
			ShowPair(CrossTraffic);
		} else {
			Current++;
			if (Current >= Count)
				Current = 0;
			for (i = 0; i < Count; i++) {
				if (i == Current)
					RAILNETWORK->GetTrafficLight(Indices[i])->SetState(aiTrafficLight::STATE_GREEN);
				else
					RAILNETWORK->GetTrafficLight(Indices[i])->SetState(aiTrafficLight::STATE_RED);
			}
		}
		Timer = GreenPeriod;
	} else {
		IsYellow = true;
		if (CrossTraffic > 0) {
			if (CrossTraffic == 1) {
				for (i = 0; i < Count; i++) {
					if (i < 2)
						RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_YELLOW);
					else
						RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_RED);
				}
			} else {
				for (i = 0; i < Count; i++) {
					if (i < 2)
						RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_RED);
					else
						RAILNETWORK->GetTrafficLight(CrossLights[i])->SetState(aiTrafficLight::STATE_YELLOW);
				}
			}
		} else {
			for (i = 0; i < Count; i++) {
				if (i == Current)
					RAILNETWORK->GetTrafficLight(Indices[i])->SetState(aiTrafficLight::STATE_YELLOW);
				else
					RAILNETWORK->GetTrafficLight(Indices[i])->SetState(aiTrafficLight::STATE_RED);
			}
		}
		Timer = YELLOW_PERIOD;
	}
}


// 0x00502670
bool aiTrafficControl::CheckPair(short pair)
{
	short first = (pair - 1) * 2;
	if (first == Count - 1)
		return true;
	const aiRail *railsA[MaxRails];
	const aiRail *railsB[MaxRails];
	const aiTrafficLight *light = RAILNETWORK->GetTrafficLight(CrossLights[first]);
	int countA = 0;
	FindRails(light, railsA, countA);
	light = RAILNETWORK->GetTrafficLight(CrossLights[first + 1]);
	int countB = 0;
	FindRails(light, railsB, countB);
	for (int i = 0; i < countA; i++) {
		const aiRail *rail = railsA[i];
		for (int j = 0; j < countB; j++) {
			if (DoRailsCross(rail, railsB[j]))
				return false;
		}
	}
	return true;
}

// 0x00502760
bool aiTrafficControl::CheckPairs()
{
	if (Count > 4 || Count < 2) {
		CrossTraffic = -1;
		return false;
	}
	short numPairs = Count / 2;
	for (short i = 1; i <= numPairs; i++) {
		if (!CheckPair(i)) {
			CrossTraffic = -1;
			return false;
		}
	}
	return true;
}

// 0x005027B0
void aiTrafficControl::Init()
{
	Current = 0;
	Timer = -1000.0f;
	IsYellow = true;
	GreenPeriod = 10.0f;
	ForceGreenTimer = -1.0f;
	CrossTraffic = 0;
	ForcedGreenLight = 0xffff;
	for (int i = 0; i < MaxCrossTraffic; i++)
		CrossLights[i] = -1;
	FindPairs();
	CheckPairs();
	if (Intersection == 0xffff)
		CalculateIsectRoadIndex();
	for (short j = 0; j < Count; j++)
		RAILNETWORK->GetTrafficLight(Indices[j])->Reset();
	Synchronize();
	for (short k = 0; k < Count; k++) {
		if (RAILNETWORK->GetTrafficLight(Indices[k])->State & aiTrafficLight::FLAG_STOP_SIGN)
			GreenPeriod = 1.75f;
	}
}

