// The file name is in the exe, next to its allocations. #line gives an allocation its original line number.
#include "mcbanger/bangermgr.h"
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "mcai/trafficlight.h"
#include "mcbanger/bangertype.h"
#include "mcbanger/hingecollider.h"
#include "mceffects/glass.h"
#include "mceffects/swptx.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "ph/level.h"
#include "vector/mathutil.h"
#include <math.h>
#include <string.h>


int Unknown00662804 = 500;                               // how many bangers are checked in a frame
bool Unknown00662808 = true;                             // 0x00662808
bool Unknown006968B4;                                    // 0x006968B4, updates all of them, a guess
mcBangerManager *mcBangerManager::Instance;

// 0x00477F70
void LoadCounts(datBaseTokenizer &tokenizer, int &count, int &fixed, int &gfx)
{
	tokenizer.MatchToken("prop_count:");
	count = tokenizer.GetInt();
	tokenizer.MatchToken("fixed_prop_count:");
	fixed = tokenizer.GetInt();
	tokenizer.MatchToken("gfx_prop_count:");
	gfx = tokenizer.GetInt();
}

// 0x00477FD0
void mcBangerManager::SetNumRaceBangers(int count)
{
	NumRaceBangers = count;
	if (count > 0)
#line 373
		RaceBangers = NEW mcRaceBanger[count];
	else
		RaceBangers = 0;
}

// 0x004780A0
void mcBangerManager::RemoveRaceBangers()
{
	for (int i = 0; i < NumRaceBangers; i++)
		RaceBangers[i].Model.Type->RefCount--;
	delete[] RaceBangers;
	RaceBangers = 0;
	NumRaceBangers = 0;
}

// 0x00478100
void mcBangerManager::InitLights()
{
	int i;
	for (i = 0; i < NumBangers; i++)
		Bangers[i].InitLights();
	for (i = 0; i < NumFixed; i++)
		Fixed[i].InitLights();
	for (i = 0; i < NumGfx; i++)
		Gfx[i].InitLights();
}

// 0x00478170
void mcBangerManager::Reset()
{
	float distances[] = { 160.0f, 150.0f, 130.0f, 120.0f };
	int views = CurrentRace.NumViews < 4 ? CurrentRace.NumViews : 4;
	float distance = distances[views - 1];
	UpdateDistance2 = distance * distance;
	BreakDistance2 = 150.0f * 150.0f;
	int i;
	for (i = NumRaceBangers - 1; i >= 0; i--) {
		RaceBangers[i].Reset();
		RaceBangers[i].PlayAnimation(-1);
	}
	for (i = NumBangers - 1; i >= 0; i--)
		Bangers[i].Reset();
	for (i = NumFixed - 1; i >= 0; i--)
		Fixed[i].Reset();
	for (i = NumGfx - 1; i >= 0; i--)
		Gfx[i].Reset();
	HINGECOLLIDERMGR.Reset();
	NextToCheck = 0;
}

// 0x00478270
void mcBangerManager::FUN_00478270()
{
	if (HINGECOLLIDERMGR.GetNumUsed() > 0)
		HINGECOLLIDERMGR.Update();
	int i = NextToCheck;
	int end = Min(i + Unknown00662804, NumBangers);
	for (; i < end; i++) {
		if (!Bangers[i].Model.Type->Constrained && Bangers[i].CanPutBack())
			Bangers[i].Remove(false);
	}
	NextToCheck = end;
	if (NextToCheck == NumBangers)
		NextToCheck = 0;
}


// 0x00478300
void mcBangerManager::Update()
{
	int player = 0;
	bool found = false;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers() && !found; i++) {
		if (!CurrentRace.Unknown159 || CurrentRace.Players[i].Controller != -1) {
			player = i;
			found = true;
		}
	}
	if (!found) {
		Errorf("mcBangerManager:Update - no player found to update");
		return;
	}
	Vector3 position = PLAYERMGR->GetPlayer(player)->GetMatrix().d;
	float distance2 = UpdateDistance2;
	bool addParticles = SWPTX->Birth;
	if (Unknown00662808) {
		PHLEVEL->SetCullSphere(position, sqrtf(distance2), 1 << phLevel::STATE_INACTIVE | 1 << phLevel::STATE_STATIC);
		for (phInst *inst = PHLEVEL->GetFirstCulled(); inst; inst = PHLEVEL->GetNextCulled()) {
			bool isBanger = inst->GetType() == mcBanger::BANGER;
			bool isPart = inst->GetType() == mcBangerPart::PART;
			mcBanger *banger = 0;
			if (isBanger)
				banger = (mcBanger *)inst;
			else if (!isPart)
				continue;
			if (position.FlatDist2(inst->Matrix.d) <= distance2 || banger && banger->Model.Type->Far) {
				if (isBanger) {
					banger->Update(addParticles);
				} else {
					mcBangerPart *part = (mcBangerPart *)inst;
					part->Prop.SetMatrix(&part->Matrix, false);
					if (part->Parent)
						part->Parent->UpdatePart(part);
				}
			}
		}
		for (int i = 0; i < NumRaceBangers; i++) {
			if (position.FlatDist2(RaceBangers[i].Matrix.d) > distance2 && !RaceBangers[i].Model.Type->Far)
				RaceBangers[i].Update(true);
		}
	}
	if (Unknown006968B4) {
		for (int i = 0; i < NumBangers; i++) {
			if (position.Dist2(Bangers[i].Matrix.d) <= distance2)
				Bangers[i].Update(true);
		}
		for (i = 0; i < NumRaceBangers; i++)
			RaceBangers[i].Update(true);
	}
}

// 0x004785A0
void mcBangerManager::Destroy()
{
	delete Instance;
	Instance = 0;
}

// 0x004785C0
mcBangerManager *mcBangerManager::Get()
{
	return Instance;
}

// 0x004785D0
void FUN_004785d0(const char *city, int &count, int &fixed, int &gfx)
{
	char path[256];
	formatf(path, sizeof(path), "%s/%s", "city", CurrentRace.GetCityName());
	Stream *stream = ASSETP->Open(path, CurrentRace.GetCityName(), "prop", false, true);
	if (!stream) {
		Errorf("could not open prop file: %s/%s.prop", "city", city);
		return;
	}
	datTokenizer tokenizer(city, stream);
	LoadCounts(tokenizer, count, fixed, gfx);
	stream->Close();
}

// 0x00478780
void mcBangerManager::Unload()
{
	for (int i = 0; i < NumTypes; i++)
		Types[i]->RefCount--;
	delete[] Bangers;
	Bangers = 0;
	NumBangers = 0;
	delete[] Fixed;
	Fixed = 0;
	NumFixed = 0;
	delete[] Gfx;
	Gfx = 0;
	NumGfx = 0;
	for (i = 0; i < Types.GetCount(); i++)
		delete Types[i];
	Types.Clear();
	NumTypes = 0;
	if (aiTrafficLightMgr::GetInstance())
		aiTrafficLightMgr::GetInstance()->Destroy();
}

// 0x00478880
mcBangerType *mcBangerManager::FindBangerType(const char *name)
{
	for (int i = 0; i < Types.GetCount(); i++) {
		if (!strcmp(Types[i]->Name, name))
			return Types[i];
	}
	return 0;
}

// 0x00478900
mcBangerManager::mcBangerManager()
{
	NumTypes = 0;
	Bangers = 0;
	NumBangers = 0;
	NumFixed = 0;
	Fixed = 0;
	NumGfx = 0;
	Gfx = 0;
	NumRaceBangers = 0;
	RaceBangers = 0;
	NextToCheck = 0;
}

// 0x00478940
mcBangerManager::~mcBangerManager()
{
}

// 0x00478960
void mcBangerManager::Load()
{
	char path[256];
	formatf(path, sizeof(path), "%s/%s", "city", CurrentRace.GetCityName());
	Stream *stream = ASSETP->Open(path, CurrentRace.GetCityName(), "prop", false, true);
	if (!stream) {
		Errorf("could not open prop file: %s/%s.prop", "city", CurrentRace.GetCityName());
		return;
	}
	datTokenizer tokenizer(CurrentRace.GetCityName(), stream);
	LoadCounts(tokenizer, NumBangers, NumFixed, NumGfx);

	tokenizer.MatchToken("num_prop_types:");
	NumTypes = tokenizer.GetInt();
	Types.Resize(NumTypes);
	int i;
	for (i = 0; i < NumTypes; i++) {
		mcBangerType *&type = Types.Append();
#line 152
		type = NEW mcBangerType;
		type->RefCount++;
		type->Load(tokenizer);
		type->LoadTune("tune", "banger");
	}

	char name[256];
	Matrix34 matrix;
	mcBangerType *type;
#line 169
	Bangers = NEW mcBanger[NumBangers];
	for (i = 0; i < NumBangers; i++) {
		tokenizer.MatchToken("prop");
		tokenizer.GetInt();
		tokenizer.MatchToken("{");
		tokenizer.MatchToken("matrix");
		tokenizer.MatchToken("{");
		tokenizer.GetVector(matrix.a);
		tokenizer.GetVector(matrix.b);
		tokenizer.GetVector(matrix.c);
		tokenizer.GetVector(matrix.d);
		Bangers[i].Matrix.Set(matrix);
		tokenizer.MatchToken("}");
		tokenizer.MatchToken("prop_template:");
		tokenizer.GetToken(name, sizeof(name));
		type = FindBangerType(name);
		if (type) {
			Bangers[i].Init(name, type);
			Bangers[i].Reset();
		}
		tokenizer.MatchToken("}");
	}

	if (NumFixed > 0)
#line 209
		Fixed = NEW mcBangerFixed[NumFixed];
	else
		Fixed = 0;
	for (i = 0; i < NumFixed; i++) {
		tokenizer.MatchToken("prop");
		tokenizer.GetInt();
		tokenizer.MatchToken("{");
		tokenizer.MatchToken("matrix");
		tokenizer.MatchToken("{");
		tokenizer.GetVector(matrix.a);
		tokenizer.GetVector(matrix.b);
		tokenizer.GetVector(matrix.c);
		tokenizer.GetVector(matrix.d);
		Fixed[i].Matrix.Set(matrix);
		tokenizer.MatchToken("}");
		tokenizer.MatchToken("prop_template:");
		tokenizer.GetToken(name, sizeof(name));
		type = FindBangerType(name);
		if (type) {
			Fixed[i].Init(name, type);
			Fixed[i].Reset();
		}
		tokenizer.MatchToken("}");
	}

	if (NumGfx > 0)
#line 254
		Gfx = NEW mcBangerGfx[NumGfx];
	else
		Gfx = 0;
	for (i = 0; i < NumGfx; i++) {
		tokenizer.MatchToken("prop");
		tokenizer.GetInt();
		tokenizer.MatchToken("{");
		tokenizer.MatchToken("matrix");
		tokenizer.MatchToken("{");
		tokenizer.GetVector(matrix.a);
		tokenizer.GetVector(matrix.b);
		tokenizer.GetVector(matrix.c);
		tokenizer.GetVector(matrix.d);
		Gfx[i].Matrix.Set(matrix);
		tokenizer.MatchToken("}");
		tokenizer.MatchToken("prop_template:");
		tokenizer.GetToken(name, sizeof(name));
		type = FindBangerType(name);
		if (type) {
			Gfx[i].Init(name, type);
			Gfx[i].Reset();
		}
		tokenizer.MatchToken("}");
	}
	InitLights();
	stream->Close();
	GLASSMGR->InitLights();
}

// 0x00479010
mcRaceBanger *mcBangerManager::AddRaceBanger(int index, const Matrix34 &matrix, const char *name)
{
	mcBangerType *type = FindBangerType(name);
	if (type) {
		type->RefCount++;
	} else {
		mcBangerType *&newType = Types.Append();
#line 393
		newType = NEW mcBangerType;
		newType->RefCount++;
		newType->Init(name);
		newType->LoadTune("tune", "banger");
		type = newType;
	}
	RaceBangers[index].Matrix.Set(matrix);
	RaceBangers[index].Init(name, type);
	RaceBangers[index].PlayAnimation(-1);
	return &RaceBangers[index];
}

// 0x00479130
mcBangerManager *mcBangerManager::Create()
{
#line 740
	Instance = NEW mcBangerManager;
	return Instance;
}
