// The file name and what the messages and the files of the races name are in the exe, the other names are ours.
#include <new>
#include "mcgame/racebase.h"

#include <float.h>
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/callback.h"
#include "data/random.h"
#include "data/string.h"
#include "data/stream.h"
#include "data/tokenizer.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "mcai/ambienttraffic.h"
#include "mcai/brain.h"
#include "mcai/copheli.h"
#include "mcai/manager.h"
#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcsoundfxarea.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcbanger/bangermgr.h"
#include "mceffects/mcparticlefog.h"
#include "mceffects/mcrain.h"
#include "mcgame/caraudio.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/netmgr.h"
#include "mcgame/opponenticon.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racer.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/popup.h"
#include "mchud/popupmgr.h"
#include "mchud/splash.h"
#include "mcped/pedmgr.h"
#include "mcraceed/raceeditor.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "vector/mathutil.h"
#include "mchud/hudLapCounter.h"


#define DEG_TO_RAD (PI / 180.0f)

// 0x00482D60
void mcRaceOpponent::Reset()
{
	Car = -1;
	Kind = -1;
	Unknown09 = -1;
	Enabled = true;
	RespawnCop = false;
	AttackPlayersOnly = false;
	CopBehaveRam = true;
	CopBehaveNudge = true;
	CopBehaveBlock = true;
	CopBehaveAlongside = true;
	Competitor = true;
	ThrottleLimit = 1.0f;
	StartPosition.Zero();
	Route = 0;
	Unknown44 = 0;
	UseEarlyStart = 0.0f;
	InitialSpeed = 0.0f;
	PreRacePath = 0;
	for (int i = 0; i < NUM_PERSONALITY; i++)
		Personality[i] = -1;
	RubberBandMinDist = -1.0f;
	RubberBandMaxDist = -1.0f;
	RubberBandMinThrottle = -1.0f;
	RubberBandMinSpeed = -1.0f;
	RubberBandBehindMinDist = -1.0f;
	RubberBandBehindMaxDist = -1.0f;
	RubberBandBehindMaxThrottle = -1.0f;
	TurnConst = -1.0f;
	HandbrakeEarlyTime = -1.0f;
	HandbrakeSteerMultiplier = -1.0f;
	MaxBrakeDeceleration = -1.0f;
	SteerScalar = -1.0f;
	CarFrictionHandling = -1.0f;
	FrictionMultiplier = -1.0f;
	SlidingFrictionFactor = -1.0f;
}

// 0x00482DF0
void mcPlayerProgress::SetName(int player)
{
	USES_UNICODE;
	if (NETMGR->IsActive())
		WStringFormat(Name, UNICODE_COPY("%s"), NETMGR->GetPeerName(player));
	else
		WStringFormat(Name, UNICODE_COPY("%s"), Options.UserName);
}

// 0x00482E70
void aiShortcut::ComputeLength()
{
	Length = 0.0f;
	if (NumPoints == 0)
		return;
	if (SourceIntersection >= 0) {
		aiRoad *road = RAILNETWORK->GetRoad(SourceIntersection);
		Length += road->Center.Dist(Points[0].Position);
	}
	if (DestinationIntersection >= 0) {
		aiRoad *road = RAILNETWORK->GetRoad(DestinationIntersection);
		Length += road->Center.Dist(Points[NumPoints - 1].Position);
	}
	for (int i = 0; i < NumPoints - 1; i++)
		Length += Points[i].Position.Dist(Points[i + 1].Position);
}

// 0x00482F50
void mcRaceBase::Init()
{
	NumOpponents = 0;
	Unknown010 = 0;
	NumCheckpoints = 0;
	Checkpoints = 0;
	OpponentInfo = 0;
	Opponents = 0;
	Racers = 0;
	NumShortcuts = 0;
	MaxShortcuts = 0;
	Shortcuts = 0;
	NumPathFindingShortcuts = 0;
	PathFindingShortcuts = 0;
	Teams[0].Color = Vector4(0.5f, 0.5f, 0.5f, 1.0f);
	Teams[1].Color = Vector4(0.8f, 0.2f, 0.2f, 1.0f);
	Teams[2].Color = Vector4(0.2f, 0.2f, 0.8f, 1.0f);
	Unknown04Data = false;
	ResultReported = false;
	NumBangers = 0;
	Timed = false;
	RaceStartTime = 0.0f;
	ActualHookman = 0;
	BreakinHookman = 0;
	ResetPositions = 0;
	NumResetPositions = 0;
	ResetNames = 0;
	NumHelicopters = 0;
	Helicopters = 0;
	NumSounds = 0;
	Sounds = 0;
	AutoCopNodes = 0;
	NumAutoCopNodes = 0;
	FollowMaxDistance = 200.0f;
	FollowCountdown = 5.0f;
	if (Type != 15) {
		Triggers.Init();
		PickUps.Init();
	}
	for (int i = 0; i < (int)sizeof(Order); i++)
		Order[i] = 0;
	NumOrder = 0;
	SaveError = 0;
}

// Where a car stands in the starting grid, from the middle of four: two rows with two cars. Our name.
// 0x004830E0
void GetGridOffset(const Vector3 &position, const Vector3 &direction, int index, int count, Vector3 &offset)
{
	Vector3 front(direction.x, direction.y, direction.z);
	Vector3 back(-direction.x, direction.y, -direction.z);
	Vector3 right(direction.z, direction.y, -direction.x);
	Vector3 left(-direction.z, direction.y, direction.x);
	switch (index) {
	case 0:
		front.Scale(4.0f);
		left.Scale(4.0f);
		offset.Set(left + front);
		break;
	case 1:
		front.Scale(4.0f);
		right.Scale(4.0f);
		offset.Set(right + front);
		break;
	case 2:
		back.Scale(4.0f);
		right.Scale(4.0f);
		offset.Set(right + back);
		break;
	case 3:
		back.Scale(4.0f);
		left.Scale(4.0f);
		offset.Set(left + back);
		break;
	}
}

// 0x00483300
void mcRaceBase::LoadResetPositions()
{
	Stream *stream = ASSETP->Open("tune/city", CurrentRace.GetCityName(), "reset", false, true);
	if (stream) {
		datTokenizer tokenizer;
		tokenizer.Init(CurrentRace.GetCityName(), stream);
		ResetPosition = 0;
		int count = tokenizer.GetInt();
		NumResetPositions = count;
		ResetPositions = NEW Vector4[count];
		ResetNames = NEW char *[count];
		for (int i = 0; i < count; i++) {
			Vector4 position;
			tokenizer.GetVector(position);
			char name[32];
			tokenizer.GetToken(name, sizeof(name));
			ResetNames[i] = NEW char[strlen(name) + 1];
			strcpy(ResetNames[i], name);
			while (position.w > 360.0f)
				position.w -= 360.0f;
			position.w *= DEG_TO_RAD;
			ResetPositions[i].Set(position);
		}
		stream->Close();
	} else {
		Warningf("Could not open reset position for %s, defaulting to the origin", CurrentRace.GetCityName());
		NumResetPositions = 2;
		ResetPositions = NEW Vector4[2];
		ResetPositions[0].Set(0.0f, 0.0f, 0.0f, 0.0f);
		ResetPositions[1].Set(0.0f, 0.0f, 0.0f, 0.0f);
	}
}

// 0x00483530
bool mcRaceBase::LoadWeather(datBaseTokenizer &tokenizer)
{
	ClearRainAreas();
	int count = tokenizer.GetInt();
	for (int i = 0; i < count; i++) {
		tokenizer.MatchIToken("Weather");
		tokenizer.MatchToken("{");
		tokenizer.MatchToken("Properties");
		Vector3 center;
		if (tokenizer.CheckToken("Fog")) {
			tokenizer.GetInt();
			tokenizer.MatchToken("Ellipse");
			Vector3 direction;
			tokenizer.GetVector(center);
			tokenizer.GetVector(direction);
			Vector2 radii;
			tokenizer.GetVector(radii);
			tokenizer.MatchToken("}");
			mcParticleFog *fog = NEW mcParticleFog;
			Vector3 size(radii.x, 5.0f, radii.y);
			fog->Init(0, center, size, 0.0f);
			fog->Place();
		} else if (tokenizer.CheckToken("Rain")) {
			int percent = tokenizer.GetInt();
			tokenizer.MatchToken("Circle");
			tokenizer.GetVector(center);
			float radius = tokenizer.GetFloat();
			tokenizer.MatchToken("}");
			float amount = percent * 0.01f;
			AddRainArea(center, radius, amount);
		}
	}
	return true;
}


// 0x004836B0
bool mcRaceBase::LoadBangers(datBaseTokenizer &tokenizer)
{
	NumBangers = tokenizer.GetInt();
	bool create = !CurrentRace.Unknown159;
	if (create)
		mcBangerManager::Get()->SetNumRaceBangers(NumBangers);
	for (int i = 0; i < NumBangers; i++) {
		char type[64];
		tokenizer.GetToken(type, sizeof(type) - 1);
		Vector3 position, direction;
		tokenizer.GetVector(position);
		tokenizer.GetVector(direction);
		Matrix34 matrix;
		matrix.Identity();
		matrix.RotateY(-(float)atan2(direction.z, direction.x));
		matrix.d.Add(position);
		tokenizer.GetFloat();
		tokenizer.GetFloat();
		mcRaceBanger *banger = 0;
		if (create)
			banger = mcBangerManager::Get()->AddRaceBanger(i, matrix, type);
		for (int j = 0; j < 4; j++) {
			char animation[64];
			tokenizer.GetToken(animation, sizeof(animation) - 1);
			if (create && animation[0])
				banger->LoadAnimation(j, animation);
		}
		if (create) {
			banger->Reset();
			banger->InitLights();
		}
	}
	return true;
}

// 0x00483880
bool mcRaceBase::LoadHelicopters(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	NumHelicopters = count;
	if (count <= 0) {
		Helicopters = 0;
		return true;
	}
	if (CurrentRace.Unknown159) {
		aiCopHelicopter helicopter;
		for (int i = 0; i < NumHelicopters; i++)
			helicopter.Load(tokenizer);
		return true;
	}
	Helicopters = NEW aiCopHelicopter[count];
	for (int i = 0; i < NumHelicopters; i++)
		Helicopters[i].Load(tokenizer);
	for (int i = 0; i < NumHelicopters; i++)
		aiCopMgr::AddCop(&Helicopters[i]);
	return true;
}

// 0x004839A0
bool mcRaceBase::LoadCarAiInfo(int opponent, datBaseTokenizer &tokenizer)
{
	mcRaceOpponent *info = &OpponentInfo[opponent];
	if (tokenizer.CheckIToken("NumCarAiInfo") && tokenizer.GetInt()) {
		tokenizer.MatchIToken("CarAiInfo");
		tokenizer.MatchIToken("{");
		if (tokenizer.CheckIToken("TurnConst"))
			info->TurnConst = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("HandbrakeEarlyTime"))
			info->HandbrakeEarlyTime = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("HandbrakeSteerMultiplier"))
			info->HandbrakeSteerMultiplier = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("MaxBrakeDeceleration"))
			info->MaxBrakeDeceleration = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("SteerScalar"))
			info->SteerScalar = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("CarFrictionHandling"))
			info->CarFrictionHandling = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("FrictionMultiplier"))
			info->FrictionMultiplier = tokenizer.GetFloat();
		if (tokenizer.CheckIToken("SlidingFrictionFactor"))
			info->SlidingFrictionFactor = tokenizer.GetFloat();
		tokenizer.MatchIToken("}");
	}
	return true;
}

// 0x00483AF0
bool mcRaceBase::LoadPersonality(int opponent, datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("numPersonality");
	int count = tokenizer.GetInt();
	if (count == 0)
		return false;
	tokenizer.MatchIToken("Personality");
	tokenizer.MatchToken("{");
	int i = 0;
	while (i < count) {
		if (tokenizer.CheckIToken("AvoidSST")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::AVOID_SST] = (signed char)tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("UseSST")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::USE_SST] = (signed char)tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("RamsPlayer")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::RAMS_PLAYER] = (signed char)tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("FishtailPlayer")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::FISHTAIL_PLAYER] = (signed char)tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("BlockPlayer")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::BLOCK_PLAYER] = (signed char)tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("AttackCops")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::ATTACK_COPS] = (signed char)tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("UseBadPowerups")) {
			tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("UseNitro")) {
			tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("UseGoodPowerups")) {
			tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("UseBurnoutStart")) {
			OpponentInfo[opponent].Personality[mcRaceOpponent::USE_BURNOUT_START] = -4;
			tokenizer.GetInt();
			i++;
		}
		if (tokenizer.CheckIToken("UseEarlyStart")) {
			OpponentInfo[opponent].UseEarlyStart = tokenizer.GetFloat();
			i++;
		}
	}
	tokenizer.MatchToken("}");
	return true;
}

// 0x00483CF0
void mcRaceBase::ResetRoads()
{
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		RAILNETWORK->GetRoad(i)->ClearFlag(aiRoad::FLAG_4);
		RAILNETWORK->GetRoad(i)->ClearFlag(aiRoad::FLAG_CLOSED);
	}
}

// 0x00483D40
void mcRaceBase::SetupRoads()
{
	float traffic = TrafficDensity;
	if (CurrentRace.AmbientDensity != 4)
		traffic = GetAmbientDensity(CurrentRace.AmbientDensity);
	float pedestrians = PedestrianDensity;
	if (CurrentRace.PedestrianDensity != 4)
		pedestrians = GetPedestrianDensity(CurrentRace.PedestrianDensity);
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		RAILNETWORK->GetRoad(i)->SetTrafficDensity(traffic);
		RAILNETWORK->GetRoad(i)->PedestrianDensity = pedestrians;
	}
	RAILNETWORK->LimitTrafficDensity();
}

// 0x00483DE0
bool mcRaceBase::LoadAmbientRoads(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	if (count) {
		int setting = CurrentRace.AmbientDensity;
		bool limited = false;
		float scales[5] = { 0.0f, 0.5f, 1.0f, 1.5f, 1.0f };
		bool use = true;
		float limit = 5.0f;
		float scale = 1.0f;
		if (setting != 4) {
			if (setting == 0)
				use = false;
			limited = true;
			limit = GetAmbientDensity(setting);
			scale = scales[setting];
		}
		tokenizer.MatchIToken("AmbientRoads");
		tokenizer.MatchToken("{");
		for (int i = 0; i < count; i++) {
			int index = tokenizer.GetInt();
			if (use) {
				aiRoad *road = RAILNETWORK->GetRoad(index);
				float density = PercentToFraction(tokenizer.GetFloat()) * scale;
				if (limited && density > limit)
					density = limit;
				if (!(road->Flags & (aiRoad::FLAG_CLOSED | aiRoad::FLAG_4)))
					RAILNETWORK->GetRoad(index)->SetTrafficDensity(density);
			} else
				tokenizer.GetFloat();
		}
		tokenizer.MatchToken("}");
	}
	return true;
}

// 0x00483F30
bool mcRaceBase::LoadClosedRoads(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	if (count) {
		tokenizer.MatchIToken("ClosedRoads");
		tokenizer.MatchToken("{");
		for (int i = 0; i < count; i++) {
			int road = tokenizer.GetInt();
			RAILNETWORK->GetRoad(road)->SetFlag(aiRoad::FLAG_CLOSED);
			RAILNETWORK->GetRoad(road)->SetTrafficDensity(0.0f);
			RAILNETWORK->GetRoad(road)->PedestrianDensity = 0.0f;
		}
		tokenizer.MatchToken("}");
	}
	return true;
}

// 0x00483FC0
bool mcRaceBase::LoadCamera(mcPreRaceCam *camera, datBaseTokenizer &tokenizer)
{
	camera->Release();
	tokenizer.MatchIToken("CameraNode");
	tokenizer.MatchIToken("{");
	tokenizer.MatchIToken("PosDir");
	Vector3 position, direction;
	tokenizer.GetVector(position);
	tokenizer.GetVector(direction);
	camera->SetPosDir(position, direction);
	tokenizer.MatchIToken("NumAnimations");
	int count = tokenizer.GetInt();
	camera->SetNumAnimations(count);
	tokenizer.MatchIToken("{");
	for (int i = 0; i < count; i++) {
		char name[100];
		tokenizer.GetToken(name, sizeof(name));
		bool transform = false;
		if (tokenizer.CheckIToken("Transform"))
			transform = true;
		camera->AddAnimation(name, transform);
	}
	tokenizer.MatchIToken("}");
	tokenizer.MatchIToken("}");
	return true;
}


// 0x00484130
bool mcRaceBase::LoadAutoCopNodes(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	NumAutoCopNodes = count;
	if (count) {
		AutoCopNodes = NEW mcAutoCopNode[count];
		for (int i = 0; i < NumAutoCopNodes; i++) {
			char name[128];
			tokenizer.GetToken(name, sizeof(name) - 1);
			Vector3 position;
			tokenizer.GetVector(position);
			float radius = tokenizer.GetFloat();
			AutoCopNodes[i].Position.Set(position);
			AutoCopNodes[i].SetRadius(radius);
		}
		for (int i = 0; i < NumAutoCopNodes; i++)
			aiCopMgr::AddRespawnImmuneArea(&AutoCopNodes[i]);
	}
	return true;
}

// 0x00484230
void mcRaceBase::LinkCheckpoints()
{
	for (int i = 0; i < NumCheckpoints - 1; i++)
		Checkpoints[i].Marker.Next = &Checkpoints[i + 1].Marker;
}

// 0x00484260
void mcRaceBase::DrawNames(int player)
{
	USES_UNICODE;
	if (!PLAYERMGR->IsValid(player))
		return;
	hudHud *hud = PLAYERMGR->GetPlayer(player)->GetHud();
	if (!hud || !hud->IsVisible())
		return;
	gfxRenderState::SetFog(false);
	gfxRenderState::SetZWriteEnable(false);
	if (CurrentRace.Players[player].GetIconTransparency() == 0)
		gfxRenderState::SetZTestEnable(false);
	else
		gfxRenderState::SetZTestEnable(true);
	if (CurrentRace.Unknown163) {
		for (int i = 0; i < NumOpponents; i++) {
			if (OPPONENTMGR->GetOpponent(i)->GetCar()->GetModel()->Unknown965C) {
				aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
				int color;
				if (opponent->Brain->Hookman != -1)
					color = 2;
				else
					color = opponent->Team == 1;
				char name[32];
				formatf(name, sizeof(name), "Opponent #%d", i + 1);
				OPPONENTMGR->GetOpponent(i)->GetCar()->GetModel()->FUN_004c5030(color, 0, UNICODE_COPY(name), 0, 0, false);
			}
		}
	}
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (i == player || !PLAYERMGR->IsValid(i))
			continue;
		const wchar_t *text;
		if (NETMGR->IsActive())
			text = NETMGR->GetPeerName(i);
		else {
			char name[32];
			formatf(name, sizeof(name), "Player #%d", i + 1);
			text = UNICODE_COPY(name);
		}
		if (!CurrentRace.Teams)
			PLAYERMGR->GetPlayer(i)->GetCar()->GetModel()->FUN_004c5030(2, 0, text, 0, 0, false);
		else {
			int team = PLAYERMGR->GetPlayer(i)->Team;
			PLAYERMGR->GetPlayer(i)->GetCar()->GetModel()->FUN_004c5030(team == 1, 0, text, 0, 0, false);
		}
	}
}

// 0x004844E0
void mcRaceBase::DrawTriggers()
{
	Triggers.Draw();
}

// 0x004844F0
int mcRaceBase::AddShortcut(int first, int second, int source, int destination)
{
	int index = NumShortcuts++;
	aiShortcut *shortcut = &Shortcuts[index];
	shortcut->SourceIntersection = source;
	shortcut->DestinationIntersection = destination;
	shortcut->NumPoints = Shortcuts[first].NumPoints;
	if (second >= 0)
		shortcut->NumPoints += Shortcuts[second].NumPoints;
	shortcut->Points = NEW aiShortcutPoint[shortcut->NumPoints];
	int i;
	for (i = 0; i < Shortcuts[first].NumPoints; i++)
		shortcut->Points[i] = Shortcuts[first].Points[i];
	if (second >= 0) {
		for (int j = 0; j < Shortcuts[second].NumPoints; j++, i++)
			shortcut->Points[i] = Shortcuts[second].Points[j];
	}
	shortcut->ComputeLength();
	return index;
}

// 0x00484630
int mcRaceBase::FindShortcuts(int source, int max, aiShortcut **shortcuts)
{
	int count = 0;
	for (int i = 0; i < NumPathFindingShortcuts && count < max; i++) {
		if (PathFindingShortcuts[i].SourceIntersection == source)
			shortcuts[count++] = &PathFindingShortcuts[i];
	}
	return count;
}

// 0x00484680
bool mcRaceBase::HitCheckpoint(int checkpoint, const Vector3 &position, bool extra, float *dist2)
{
	float extraRadius;
	if (extra && checkpoint != NumCheckpoints - 1)
		extraRadius = 4.5f;
	else
		extraRadius = 0.0f;
	mcCheckpoint *c = &Checkpoints[checkpoint];
	Vector3 center = c->Position;
	float dx = center.x - position.x;
	float dz = center.z - position.z;
	float d2 = dx * dx + dz * dz;
	float dy = position.y - center.y;
	if (dist2)
		*dist2 = d2;
	float radius = c->Radius;
	radius += extraRadius;
	radius += 0.9f;
	if (d2 <= radius * radius && c->Height > dy && dy > -1.0f)
		return true;
	return false;
}


// 0x00484750
void mcRaceBase::PlacePlayers(const Vector4 *position)
{
	float heading = position->w;
	Vector3 right((float)cos(heading), 0.0f, -(float)sin(heading));
	Vector3 back((float)sin(heading), 0.0f, (float)cos(heading));
	int count = 0;
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i))
			count++;
	}
	signed char places[8];
	memset(places, -1, sizeof(places));
	int seed = CurrentRace.City * 2003 + CurrentRace.TimeOfDay * 127 + CurrentRace.Weather * 101 + 6211;
	for (int i = 0; i < count; i++) {
		int player;
		do {
			seed = (int)((unsigned int)seed * 214013 + 2531011);
			player = (seed >> 16 & 0x7fff) % CurrentRace.NumPlayers;
		} while (!PLAYERMGR->IsValid(player) || places[player] != -1);
		places[player] = (signed char)i;
		Vector4 start(*position);
		Vector3 offset(0.0f, 0.0f, 0.0f);
		if (CurrentRace.Unknown039) {
			switch (count) {
			case 1:
				offset.Zero();
				break;
			case 2:
				offset.Scale(right, (i - 0.5f) * 3.0f);
				break;
			case 3:
			case 4:
				offset.Scale(right, ((i & 1) - 0.5f) * 3.0f);
				offset.AddScaled(back, ((i >> 1) - 0.5f) * 6.0f);
				break;
			case 5:
				offset.Scale(right, (i % 3 - 1.0f) * 3.0f);
				offset.AddScaled(back, (i / 3 - 0.5f) * 6.0f);
				if (i >= 3)
					offset.AddScaled(right, 1.5f);
				break;
			case 6:
				offset.Scale(right, (i % 3 - 1.0f) * 3.0f);
				offset.AddScaled(back, (i / 3 - 0.5f) * 6.0f);
				break;
			case 7:
				offset.Zero();
				if (i == 0 || i == 3)
					offset.Scale(right, -1.5f);
				else if (i == 2 || i == 5)
					offset.Scale(right, 1.5f);
				if (i == 0 || i == 2)
					offset.AddScaled(back, -3.0f);
				else if (i == 3 || i == 5)
					offset.AddScaled(back, 3.0f);
				else if (i == 1)
					offset.AddScaled(back, -6.0f);
				else if (i == 6)
					offset.AddScaled(back, 6.0f);
				break;
			case 8:
				offset.Scale(right, (i % 3 - 1.0f) * 3.0f);
				offset.AddScaled(back, (i / 3 - 1.0f) * 6.0f);
				if (i >= 6)
					offset.AddScaled(right, 0.5f);
				break;
			}
		} else {
			switch (count) {
			case 1:
				offset.Zero();
				break;
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
				offset.Scale(right, ((i & 1) - 0.5f) * 3.0f);
				offset.AddScaled(back, (i >> 1) * 6.0f);
				break;
			}
		}
		start.x += offset.x;
		start.y += offset.y;
		start.z += offset.z;
		GetPlayer(player)->SetStartPosition(start);
	}
}

// 0x00484D60
void mcRaceBase::ResetPickUps()
{
	PickUps.Reset();
}

// 0x00484D70
void mcRaceBase::DrawPickUps(int player)
{
	PickUps.Draw(player);
}

// 0x00484D80
void mcRaceBase::UpdateTriggers()
{
	Triggers.Update();
	PickUps.Update();
}

// 0x00484DA0
void mcRaceBase::StopSounds()
{
	for (int i = 0; i < NumSounds; i++)
		Sounds[i].Stop();
}

// 0x00484DD0
void mcRaceBase::UpdateSounds()
{
	for (int i = 0; i < NumSounds; i++)
		Sounds[i].Update();
}

// 0x00484E00
aiCopHelicopter *mcRaceBase::GetHelicopter(int index)
{
	return &Helicopters[index];
}

// 0x00484E20
mcSoundFxArea *mcRaceBase::GetSoundArea(int index)
{
	if (index < NumSounds && index >= 0)
		return &Sounds[index];
	return 0;
}

// 0x00484E40
static bool IsSameTime(float a, float b)
{
	if ((int)(a * (1.0f / 60.0f)) == (int)(b * (1.0f / 60.0f)) && (int)a % 60 == (int)b % 60 && (int)(a * 100.0f) % 100 == (int)(b * 100.0f) % 100)
		return true;
	return false;
}

// 0x00484ED0
void mcRaceBase::AddToOrder(int racer)
{
	mcRaceProgress *progress = Racers[racer];
	if (!progress->Finished)
		return;
	float time = progress->Time;
	if (progress->OutOfTime)
		time = 1000000.0f;
	for (int i = 0; i < NumOrder; i++) {
		int other = Order[i];
		if (racer == other)
			return;
		float otherTime = Racers[other]->Time;
		if (Racers[other]->OutOfTime)
			otherTime = 1000000.0f;
		if (IsSameTime(time, otherTime)) {
			if (i == 0) {
				if (Order[0] < CurrentRace.NumPlayers && !Players[Order[0]].OutOfTime)
					Players[Order[0]].Won = true;
				if (racer < CurrentRace.NumPlayers && !Players[Order[0]].OutOfTime)
					Players[racer].Won = true;
			} else {
				if (other < CurrentRace.NumPlayers)
					Players[other].Won = false;
				if (racer < CurrentRace.NumPlayers)
					Players[racer].Won = false;
			}
		} else if (time < otherTime) {
			if (i == 0) {
				if (Order[0] < CurrentRace.NumPlayers)
					Players[Order[0]].Won = false;
				if (racer < CurrentRace.NumPlayers)
					Players[racer].Won = true;
			}
			for (int j = NumOrder - 1; j >= i; j--)
				Order[j + 1] = Order[j];
			Order[i] = (unsigned char)racer;
			NumOrder++;
			return;
		}
	}
	Order[NumOrder] = (unsigned char)racer;
	NumOrder++;
}

// 0x004850A0
void mcRaceBase::ShowUnlockedCars()
{
	mcProgressManager *manager = PROGRESSMGR;
	hudSplashMgr *splash = GetPlayer(CurrentRace.GetPlayer())->GetHud()->GetSplash();
	unsigned long long before = UnlockedCars;
	unsigned long long unlocked = manager->Progress.GetUnlockedCars() ^ before;
	int cars[2] = { 0, 0 };
	int count = 0;
	if (unlocked) {
		for (int i = 0; i < 32; i++) {
			int bit = 1 << i;
			if (unlocked & bit) {
				cars[count] = i;
				Displayf("won the %s", CarNames[i]);
				count++;
			}
		}
		if (count > 0) {
			char identifier[80];
			PAUSEMENU->UnlockedCar = (unsigned char)cars[0];
			splash->SetText(hudSplashMgr::WIN_RACE, STRINGTABLE.Get("you_unlock_car")->GetText());
			splash->Start(hudSplashMgr::WIN_RACE);
			formatf(identifier, sizeof(identifier), "SS_%s", CarNames[cars[0]]);
			splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get(identifier)->GetText());
			splash->Start(hudSplashMgr::PREPARE);
			if (count == 2) {
				formatf(identifier, sizeof(identifier), "SS_%s", CarNames[cars[1]]);
				splash->SetText(hudSplashMgr::PREPARE_2, STRINGTABLE.Get(identifier)->GetText());
				splash->Start(hudSplashMgr::PREPARE_2);
			}
		}
	}
	if (cars[0] == 0)
		PAUSEMENU->UnlockedCar = 0;
}

// 0x00485240
void mcRaceBase::ShowUnlockedAbilities()
{
	if (GameMode != MODE_CAREER)
		return;
	hudSplashMgr *splash = GetPlayer(CurrentRace.GetPlayer())->GetHud()->GetSplash();
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	if (!SlipstreamUnlocked && progress->IsSlipstreamUnlocked(true))
		splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get("Unlock_Slipstream")->Text);
	else if (!BurnoutUnlocked && progress->IsBurnoutUnlocked(true))
		splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get("Unlock_Burnout")->Text);
	else if (!GyroUnlocked && progress->IsGyroUnlocked(true))
		splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get("Unlock_InAirControls")->Text);
	else if (!TwoWheelUnlocked && progress->IsTwoWheelUnlocked(true))
		splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get("Unlock_TwoWheelDriving")->Text);
	else if (!BoostUnlocked && progress->IsBoostUnlocked())
		splash->SetText(hudSplashMgr::PREPARE, STRINGTABLE.Get("Unlock_Nitro")->Text);
	else
		return;
	splash->SetText(hudSplashMgr::WIN_RACE, STRINGTABLE.Get("you_unlock_ability")->Text);
	splash->Start(hudSplashMgr::WIN_RACE);
	splash->Start(hudSplashMgr::PREPARE);
}

// 0x00485390
void mcRaceBase::ShowTeam(int item, int team)
{
	USES_UNICODE;
	Popup->SetAlign(item, 0, mcPopup::ALIGN_LEFT);
	if (team == 1)
		Popup->SetItem("red_team", item, 0, NullCallback, 0, NullCallback);
	else
		Popup->SetItem("blue_team", item, 0, NullCallback, 0, NullCallback);
	Popup->SetAlign(item, 1, mcPopup::ALIGN_RIGHT);
	formatf(ResultText[item], sizeof(ResultText[item]), "%5d", Teams[team].Drops);
	const wchar_t *text = UNICODE_COPY(ResultText[item]);
	Popup->ItemTeams[item] = team;
	Popup->SetItem(text, item, 1, NullCallback, NullCallback, true, 0);
}

// 0x004854F0
void mcRaceBase::ReportResult(int result)
{
	if (!ResultReported && GAMESTATE->State != mcGameStateBase::STATE_REPLAY) {
		PROGRESSMGR->ReportRaceResult(result);
		ResultReported = true;
	}
}

// 0x00485520
void mcRaceBase::ClosePopup()
{
	if (Popup)
		POPUPMGR->Close(Popup);
}

// 0x00485540
void mcRaceBase::FUN_00485540()
{
	ClosePopup();
	RACESTATE->SetState(mcRaceState::STATE_RACE_OVER);
}


// 0x00485560
void mcRaceBase::FUN_00485560()
{
	if (!Timed || (RACESTATE->State != mcRaceState::STATE_RACING && RACESTATE->State != mcRaceState::STATE_FIRST_FINISHED))
		return;
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (!PLAYERMGR->IsValid(i))
			continue;
		mcPlayerProgress *progress = &Players[i];
		float time = progress->TimeLeft;
		int before = (int)(time * 0.2f);
		time -= RACESTATE->GetSeconds();
		progress->TimeLeft = time;
		if (before != (int)(time * 0.2f))
			AUDIOMGR->CountDown(i, before * 5);
		if (progress->TimeLeft <= 0.0f && !progress->Finished) {
			progress->OutOfTime = true;
			progress->Won = false;
			progress->TimeLeft = 0.0f;
			PlayerFinished(i);
			progress->Finished = true;
		} else if (progress->Finished)
			progress->TimeLeft = 0.0f;
	}
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		Opponents[i].TimeLeft -= RACESTATE->GetSeconds();
		if (Opponents[i].TimeLeft <= 0.0f)
			Opponents[i].TimeLeft = 0.0f;
	}
}

// 0x004856C0
void mcRaceBase::Start()
{
	ResetTriggers();
	if (CurrentRace.Unknown159)
		DisableTriggers();
}

// 0x004856E0
void mcRaceBase::KillPlayer(int player)
{
	if (player == 0) {
		for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
			if (i != CurrentRace.Unknown15C && PLAYERMGR->IsValid(i))
				PLAYERMGR->KillPlayer(i);
		}
	} else
		PLAYERMGR->KillPlayer(player);
}

// 0x00485740
void mcRaceBase::ResetTriggers()
{
	Triggers.Reset();
}

// 0x00485750
void mcRaceBase::DisableTriggers()
{
	Triggers.Enabled = false;
}

// 0x00485760
bool mcRaceBase::IsOutOfWorld(mcRacer *racer)
{
	return racer->GetMatrix().d.y < -40.0f;
}

// 0x00485790
void mcCheckpoint::Draw(int player)
{
	Marker.Draw(player);
}

// 0x004857A0
void mcRaceBase::SetNumAmbients(int count)
{
	if (count > 0)
		Triggers.SetNumAmbients(count);
}

// 0x004857C0
int mcRaceBase::FUN_004857c0()
{
	int count = 0;
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		if (OPPONENTMGR->GetOpponent(i)->Brain->Hookman != -1)
			count++;
	}
	return count;
}

// 0x004857F0
const char *mcRaceBase::FUN_004857f0(int index)
{
	int count = index;
	if (ActualHookman)
		return ActualHookman;
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		int hookman = OPPONENTMGR->GetOpponent(i)->Brain->Hookman;
		if (hookman != -1) {
			if (count == 0)
				return CityData[CurrentRace.City].HookmanNames[hookman];
			count--;
		}
	}
	return 0;
}

// 0x00485850
int mcRaceBase::UnknownAC()
{
	Displayf("Fuck, in the wrong one");
	return 0;
}

// 0x00485AF0
mcRaceOpponent::mcRaceOpponent()
{
	Reset();
}

// 0x00485B00
mcRaceOpponent::~mcRaceOpponent()
{
	delete Route;
	delete Unknown44;
	delete PreRacePath;
}

// 0x00485B50
void mcRaceProgress::ClearCheckpoints()
{
	Checkpoint = 0;
	Checkpoints = 0;
	NumSentCheckpoints = 0;
	PassedCheckpoints.Clear();
	SentCheckpoints.Clear();
}


// 0x004864B0
void mcRaceBase::UpdatePlaces()
{
	for (int i = 0; i < RACERS->Count; i++)
		Racers[i]->Place = 1;
	Teams[0].Place = 1;
	Teams[1].Place = 1;
	Teams[2].Place = 1;
	bool drops = IsDropRace(Type);
	for (int i = 0; i < RACERS->Count; i++) {
		mcRaceProgress *a = Racers[i];
		if (a->IsPlayer() && !PLAYERMGR->IsValid(i)) {
			a->Place++;
			continue;
		}
		if (drops) {
			int count = a->Drops;
			for (int j = i + 1; j < RACERS->Count; j++) {
				mcRaceProgress *b = Racers[j];
				int other = b->Drops;
				if (b->IsPlayer() && !PLAYERMGR->IsValid(j))
					b->Place++;
				else if (count < other)
					a->Place++;
				else if (count > other)
					b->Place++;
			}
		} else {
			for (int j = i + 1; j < RACERS->Count; j++) {
				mcRaceProgress *b = Racers[j];
				if (b->IsPlayer() && !PLAYERMGR->IsValid(j))
					b->Place++;
				else if (a->Arrested)
					a->Place++;
				else if (b->Arrested)
					b->Place++;
				else if (a->OutOfTime) {
					if (b->OutOfTime) {
						if (a->Time > b->Time)
							a->Place++;
						else
							b->Place++;
					} else
						a->Place++;
				} else if (b->OutOfTime)
					b->Place++;
				else if (a->Finished && b->Finished) {
					if (a->Time > b->Time)
						a->Place++;
					else
						b->Place++;
				} else if (a->Finished)
					b->Place++;
				else if (b->Finished)
					a->Place++;
				else if (a->Distance > b->Distance)
					a->Place++;
				else
					b->Place++;
			}
		}
		if (!a->IsPlayer()) {
			float distance = FLT_MAX;
			for (int j = 0; j < CurrentRace.NumPlayers; j++) {
				float d = Players[j].Finished ? 0.0f : Players[j].Distance - a->Distance;
				if (d < distance)
					distance = d;
			}
			OPPONENTMGR->GetOpponent(i - CurrentRace.NumPlayers)->Brain->DistanceToPlayer = distance;
		}
	}
	if (CurrentRace.Teams) {
		for (int i = 1; i < 3; i++) {
			int count = Teams[i].Drops;
			for (int j = i + 1; j < 3; j++) {
				if (count < Teams[j].Drops)
					Teams[i].Place++;
				else if (count > Teams[j].Drops)
					Teams[j].Place++;
			}
		}
	}
}


// 0x00487370
void mcRaceBase::UnknownA4(bool accept)
{
	int row = 0;
	int i;
	int minutes, seconds, hundredths;
	char text[64];
	PAUSEMENU->CloseAllBut(PAUSEMENU->Popup);
	Popup = PAUSEMENU->Popup;
	Popup->Clear();
	Popup->Flags = mcPopup::FLAG_DISABLED_COLOR_SAME;
	Popup->Unknown488 = false;
	Popup->SetNumColumns(2);
	Popup->TeamColors[0] = &Teams[1].Color;
	Popup->TeamColors[1] = &Teams[2].Color;
	if (!IsDropRace(Type))
		UpdateOrder();

	if (NETMGR->IsActive() && NETMGR->GetUnknown68() && !NETMGR->PointsDone) {
		for (int place = 0; place < 4; place++) {
			if (NETMGR->GetMyIndex() == Order[place]) {
				int multiplier;
				switch (place) {
				case 0:
					multiplier = 10;
					break;
				case 1:
					multiplier = 5;
					break;
				case 2:
					multiplier = 2;
					break;
				case 3:
					multiplier = 1;
					break;
				default:
					multiplier = 0;
					break;
				}
				int beat = 0;
				for (int j = 0; j < mcRaceConfig::MaxPlayers; j++) {
					if (j != NETMGR->GetPeerCount() && Players[j].Name[0])
						beat++;
				}
				beat -= place;
				Displayf("Placed: %d, Beat: %d, Multiplier: %d", place, beat, multiplier);
				int race = -1;
				bool drops = CurrentRace.IsDropRace();
				if (!CurrentRace.Unknown039 && !drops) {
					race = -1;
					mcConfig::LookupRace(CurrentRace.City, CurrentRace.RaceName, race);
					int hookman = -1;
					if (mcConfig::FindHookman(CurrentRace.City, race, hookman))
						NETMGR->AddHookmanPoints(beat * multiplier);
					else
						NETMGR->AddRacePoints(beat * multiplier);
				} else {
					Displayf("No points awarded in this game mode! (race:%d)", race);
					NETMGR->PointsDone = true;
				}
				break;
			}
		}
	}

	int winners = 0;
	for (i = 0; i < CurrentRace.NumPlayers; i++) {
		if (Players[i].Won)
			winners++;
	}
	bool won = false;
	for (i = 0; i < CurrentRace.NumPlayers; i++) {
		if (Players[i].Won) {
			won = true;
		if (CurrentRace.NumViews == 1 && CurrentRace.Players[i].View == 0) {
				if (winners == 1)
					Popup->SetHeading("hud_you_win");
				else
					Popup->SetHeading("hud_tie");
			} else if (winners != 1)
				Popup->SetHeading("hud_tie");
			else if (CurrentRace.Unknown159) {
				USES_UNICODE;
		static wchar_t heading[64];
				WStringFormat(heading, UNICODE_COPY("%s Won"), Players[i].Name);
				Popup->Heading = heading;
			} else {
				char heading[32];
				formatf(heading, sizeof(heading), "Player %d Won", i + 1);
				Popup->SetHeading(heading);
			}
			break;
		}
	}
	if (!won)
		Popup->SetHeading("hud_you_lost");

	if (!IsDropRace(Type)) {
		for (i = 0; i < NumOrder; i++) {
			Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
			ShowName(Order[i], row);
			bool player = Order[i] < CurrentRace.NumPlayers;
			Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
			if (Racers[Order[i]]->Arrested) {
				formatf(text, sizeof(text), "arrested");
				Popup->SetItem(text, row, 1, NullCallback, 0, NullCallback);
			} else if (Racers[Order[i]]->Finished) {
				float time = Racers[Order[i]]->Time;
				if (time > 1.0f) {
					USES_UNICODE;
					minutes = (int)(time * (1.0f / 60.0f));
					seconds = (int)time % 60;
					hundredths = (int)(time * 100.0f) % 100;
					if (minutes > 99) {
						minutes = 99;
						seconds = 59;
						hundredths = 99;
					}
					formatf(ResultText[i], sizeof(ResultText[i]), "%i:%02i:%02i", minutes, seconds, hundredths);
					Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
				} else {
					Popup->SetItem(STRINGTABLE.Get("hud_time_up")->GetText(), row, 1, NullCallback, NullCallback, true, 0);
				}
			} else {
				formatf(text, sizeof(text), "incomplete");
				Popup->SetItem(text, row, 1, NullCallback, 0, NullCallback);
			}
			row++;
			Popup->Disable(row - 1);
			if (player && PLAYERMGR->IsValid(Order[i])) {
				hudHud *hud = PLAYERMGR->GetPlayer(Order[i])->GetHud();
				if (hud && hud->GetLapCounter()->GetNumLaps() > 1) {
					USES_UNICODE;
					if (NETMGR->IsActive()) {
						if (NETMGR->IsValid(Order[i])) {
							Vector4 color;
							color.Set(ICONGLOBAL->m_iconColor[0]);
							color.Scale(200.0f);
							color.x += 10.0f;
							color.y += 10.0f;
							color.z += 10.0f;
							Popup->ItemTeams[row] = PackColor255(color);
						}
					} else {
						Vector4 color;
						color.Set(ICONGLOBAL->m_iconColor[Order[i]]);
						color.Scale(200.0f);
						color.x += 10.0f;
						color.y += 10.0f;
						color.z += 10.0f;
						Popup->ItemTeams[row] = PackColor255(color);
					}
					formatf(ResultText[i], sizeof(ResultText[i]), "Best Lap:");
					const wchar_t *bestLap = STRINGTABLE.Get(ResultText[i])->Text;
					Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
					Popup->SetItem(bestLap, row, 0, NullCallback, NullCallback, true, 0);
					Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
					float time = hud->GetLapCounter()->GetBestTime();
					if (time == 10000.0f)
						formatf(ResultText[i], sizeof(ResultText[i]), "N/A");
					else {
						minutes = (int)(time * (1.0f / 60.0f));
						seconds = (int)time % 60;
						hundredths = (int)(time * 100.0f) % 100;
						if (minutes > 99) {
							minutes = 99;
							seconds = 59;
							hundredths = 99;
						}
						formatf(ResultText[i], sizeof(ResultText[i]), "%i:%02i:%02i", minutes, seconds, hundredths);
					}
					Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
					row++;
					Popup->Disable(row - 1);
				}
			}
		}
	} else if (CurrentRace.Teams) {
		if (Teams[2].Drops < Teams[1].Drops)
			Popup->SetHeading("red_team_win");
		else if (Teams[2].Drops > Teams[1].Drops)
			Popup->SetHeading("blue_team_win");
		else
			Popup->SetHeading("team_game_tie");
		ShowTeam(0, 1);
		Popup->Disable(0);
		row = 1;
		for (int racer = 0; racer < RACERS->Count; racer++) {
			if (RACERS->Racers[racer] && RACERS->Racers[racer]->Team == 1 && (!CurrentRace.Unknown159 || PLAYERMGR->IsValid(racer))) {
				Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
				ShowName(racer, row);
				Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
				USES_UNICODE;
				formatf(ResultText[racer], sizeof(ResultText[racer]), "%5d", Racers[racer]->Drops);
				Popup->SetItem(UNICODE_COPY(ResultText[racer]), row, 1, NullCallback, NullCallback, true, 0);
				row++;
				Popup->Disable(row - 1);
			}
		}
		ShowTeam(row, 2);
		Popup->Disable(row);
		row++;
		for (int racer = 0; racer < RACERS->Count; racer++) {
			if (RACERS->Racers[racer] && RACERS->Racers[racer]->Team == 2 && (!CurrentRace.Unknown159 || PLAYERMGR->IsValid(racer))) {
				Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
				ShowName(racer, row);
				Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
				USES_UNICODE;
				formatf(ResultText[racer], sizeof(ResultText[racer]), "%5d", Racers[racer]->Drops);
				Popup->SetItem(UNICODE_COPY(ResultText[racer]), row, 1, NullCallback, NullCallback, true, 0);
				row++;
				Popup->Disable(row - 1);
			}
		}
	} else {
		for (int racer = 0; racer < RACERS->Count; racer++) {
			if (!CurrentRace.Unknown159 || PLAYERMGR->IsValid(racer)) {
				Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
				ShowName(racer, row);
				Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
				USES_UNICODE;
				formatf(ResultText[racer], sizeof(ResultText[racer]), "%5d", Racers[racer]->Drops);
				Popup->SetItem(UNICODE_COPY(ResultText[racer]), row, 1, NullCallback, NullCallback, true, 0);
				row++;
				Popup->Disable(row - 1);
			}
		}
	}

	if (accept) {
		Popup->SetColumnSpan(row, 0, 2);
		Popup->SetItem("Accept", row, 0, datCallback((void (datBase::*)())&mcRaceBase::FUN_00485540, this), 0, NullCallback);
		Popup->InputDisabled = false;
		if (CurrentRace.Unknown159)
			Popup->Player = (signed char)CurrentRace.Unknown15C;
		else
			Popup->Player = 0;
	} else
		Popup->InputDisabled = true;
	POPUPMGR->Open(Popup, true);
	mcPopup::UseModelTexture = true;
}


// 0x00489710
bool mcRaceBase::FUN_00489710()
{
	mcRaceEditor *editor = mcRaceEditor::Create();
	editor->FUN_004140c0();
	if (FUN_0040beb0() > 1)
		Type = EditorRace.RaceType;
	else
		Type = 0;
	RACESTATE->BeforeCountdownLength = 0.5f;
	RACESTATE->CountdownLength = 3.0f;
	RaceStartTime = 0.0f;
	NumLaps = editor->NumLaps;
	SetDefaultAudio();
	FollowMaxDistance = 200.0f;
	FollowCountdown = 5.0f;
	SetupRoads();
	ResetRoads();
	NumShortcuts = 0;
	MaxShortcuts = 0;
	NumOpponents = editor->NumOpponents;
	if (CurrentRace.Unknown159)
		NumOpponents = 0;
	if (NumOpponents > 0)
		FUN_00489670();

	// The first two checkpoints give the direction.
	Vector3 direction;
	direction.Zero();
	if (FUN_0040beb0() > 1) {
		int count = 0;
		if (NumOpponents > 0) {
			aiPathGraph *route = editor->FUN_00412b70(count);
			route->Race = this;
			int from = route->Points[0].Road;
			aiRoad *road = RAILNETWORK->GetRoad(from);
			Vector3 first(road->Center.x, 0.0f, road->Center.y);
			int to = route->Points[1].Road;
			road = RAILNETWORK->GetRoad(to);
			direction.Set(road->Center.x, 0.0f, road->Center.y);
			direction.Subtract(first);
			direction.Normalize();
			delete route;
		} else {
			Vector3 first = editor->Points[editor->FUN_0040dfe0(0)].Position;
			const Vector3 &second = editor->Points[editor->FUN_0040dfe0(1)].Position;
			direction.Set(second.x, 0.0f, second.z);
			direction.Subtract(first);
			direction.Normalize();
		}
	}

	int index = FUN_0040beb0() ? editor->FUN_0040dfe0(0) : 0;
	mcRacePoint *point = &editor->Points[index];
	Vector3 position;
	float heading;
	if (!point->Placed) {
		aiRoad *road = RAILNETWORK->GetRoad(point->Intersection);
		Vector2 center = road->Center;
		position.y = RAILNETWORK->GetNode(RAILNETWORK->GetRail(road->Rails[0])->StartNode)->Position.y;
		position.x = center.x;
		position.z = center.y;
		Vector4 &start = ResetPositions[0];
		start.x = position.x;
		start.y = position.y;
		start.z = position.z;
		heading = (float)atan2(-direction.x, -direction.z);
		start.w = heading;
	} else {
		position.Set(point->Position);
		if (EditorCity == mcRaceConfig::CITY_TOKYO && (index == 117 || index == 118 || index == 119 || index == 120 || index == 121))
			position.y += 8.0f;
		Vector4 &start = ResetPositions[0];
		start.x = position.x;
		start.y = position.y;
		start.z = position.z;
		heading = (float)atan2(-direction.x, -direction.z);
		start.w = heading;
	}

	if (FUN_0040beb0() > 1) {
		NumCheckpoints = FUN_0040beb0() - 1;
		if (NumLaps > 1)
			Checkpoints = NEW mcCheckpoint[NumCheckpoints + 1];
		else
			Checkpoints = NEW mcCheckpoint[NumCheckpoints];
		editor->FUN_0040e3d0(&Checkpoints[0], 0);
		RaceStartTime = Checkpoints[0].Time;
		if (RaceStartTime < 5.0f) {
			Checkpoints[0].Time = 5.0f;
			RaceStartTime = 5.0f;
		}
		int i;
		for (i = 0; i < NumCheckpoints; i++)
			editor->FUN_0040e3d0(&Checkpoints[i], i + 1);
		if (NumLaps > 1) {
			NumCheckpoints++;
			editor->FUN_0040e3d0(&Checkpoints[i], 0);
		}
		LinkCheckpoints();

		Unknown010 = NumOpponents;
		if (NumOpponents > 0) {
			OpponentInfo = NEW mcRaceOpponent[NumOpponents];
			Opponents = NEW mcOpponentProgress[NumOpponents];
			for (i = 0; i < NumOpponents; i++) {
				OpponentInfo[i].Car = (signed char)editor->OpponentCars[i];
				Vector3 start(0.0f, 0.0f, 0.0f);
				GetGridOffset(position, direction, i, NumOpponents, start);
				start.Add(position);
				OpponentInfo[i].StartPosition.Set(start, heading);
				OpponentInfo[i].Enabled = true;
				OpponentInfo[i].RespawnCop = false;
				OpponentInfo[i].CopBehaveRam = false;
				OpponentInfo[i].CopBehaveNudge = false;
				OpponentInfo[i].CopBehaveBlock = false;
				OpponentInfo[i].CopBehaveAlongside = false;
				OpponentInfo[i].AttackPlayersOnly = false;
				OpponentInfo[i].InitialSpeed = 0.0f;
				OpponentInfo[i].Kind = mcRaceOpponent::KIND_CAR;
				mcUnlocking &progress = PROGRESSMGR->Progress;
				if (progress.IsSlipstreamUnlocked(true))
					OpponentInfo[i].Personality[mcRaceOpponent::USE_SST] = -5;
				OpponentInfo[i].Personality[mcRaceOpponent::PERSONALITY_5] = -4;
				if (progress.IsBurnoutUnlocked(true))
					OpponentInfo[i].Personality[mcRaceOpponent::USE_BURNOUT_START] = -4;
				int count = 0;
				OpponentInfo[i].Route = editor->FUN_00412b70(count);
				OpponentInfo[i].Route->Race = this;
				OpponentInfo[i].Route->RedoStartCutOnLap = false;
				OpponentInfo[i].Route->NumLaps = (short)NumLaps;
			}
		}
	} else {
		NumOpponents = 0;
		Unknown010 = 0;
	}
	mcRaceEditor::Delete();
	return true;
}

// The exe has one copy for this and other functions with the same code.
// 0x004F8CA0
void mcTeamProgress::Reset()
{
	Drops = 0;
	Place = 0;
}

// 0x00485B70
mcTeamProgress::mcTeamProgress()
{
	Reset();
}

// 0x00485B80
void aiShortcut::Copy(const aiShortcut &shortcut)
{
	SourceIntersection = shortcut.SourceIntersection;
	DestinationIntersection = shortcut.DestinationIntersection;
	NumPoints = shortcut.NumPoints;
	Length = shortcut.Length;
	Points = NEW aiShortcutPoint[NumPoints];
	memcpy(Points, shortcut.Points, NumPoints * sizeof(aiShortcutPoint));
}

// 0x00485BE0
void aiShortcut::Load(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("{");
	tokenizer.MatchIToken("SourceIntersection");
	SourceIntersection = tokenizer.GetInt();
	tokenizer.MatchIToken("DestinationIntersection");
	DestinationIntersection = tokenizer.GetInt();
	tokenizer.MatchIToken("numShortcutNodes");
	int count = tokenizer.GetInt();
	NumPoints = count;
	if (count > 0)
		Points = NEW aiShortcutPoint[count];
	for (int i = 0; i < count; i++) {
		Vector3 position;
		tokenizer.GetVector(position);
		Vector2 &p = Points[i].Position;
		p.x = position.x;
		p.y = position.z;
		Points[i].Radius = tokenizer.GetFloat();
		Points[i].Unknown00 = tokenizer.GetInt() > 0;
		float speed = tokenizer.GetFloat();
		Points[i].Speed = speed < 0.01f ? -1.0f : speed * 0.44704f + 0.5f;
	}
	tokenizer.MatchToken("}");
	ComputeLength();
}

// 0x00485D20
void mcRaceBase::PostLoad()
{
	Racers = NEW mcRaceProgress *[CurrentRace.NumPlayers + NumOpponents];
	for (int i = 0; i < CurrentRace.NumPlayers; i++)
		Racers[i] = &Players[i];
	for (int i = 0; i < NumOpponents; i++)
		Racers[CurrentRace.NumPlayers + i] = &Opponents[i];
	PlacePlayers(ResetPositions);
	if (PickUps.GetCount() != 0) {
		for (int i = 0; i < RACERS->Count; i++) {
			if (RACERS->Racers[i]) {
				carNitro *nitro = RACERS->Racers[i]->GetCar()->GetSim()->Nitro;
				if (nitro)
					nitro->MaxCharges = 5;
			}
		}
	}
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i))
			PLAYERMGR->GetPlayer(i)->GetCar()->GetAudio()->FUN_004d65b0();
	}
	for (int i = 0; i < OPPONENTMGR->GetNumOpponents(); i++)
		OPPONENTMGR->GetOpponent(i)->GetCar()->GetAudio()->FUN_004d65b0();
}

// 0x00485E90
void mcRaceBase::SetupTraffic()
{
	TRAFFIC->SetNumRaceVehicles(ControlledAmbients.GetCount());
	TRAFFIC->AddRaceVehicles(this);
}

// 0x00485EC0
void mcRaceBase::SetupPeds()
{
	if (CurrentRace.NumPlayers <= 1) {
		int count = 0;
		for (int i = 0; i < ControlledPeds.GetCount(); i++)
			count += ControlledPeds[i].NumVariants;
		PEDMGR->SetNumRacePaths(count);
		PEDMGR->AddRacePeds(this);
	}
}

// 0x00485F10
bool mcRaceBase::Load(const char *city, const char *name, mcRaceBase *parent)
{
	Displayf("mcRaceBase:Load - city '%s', race '%s' (%p)", city, name, parent);
	char dir[256];
	formatf(dir, sizeof(dir), "tune/race/%s", city);
	Stream *stream = ASSETP->Open(dir, name, "rac", false, true);
	if (!stream) {
		Warningf("mcRaceBase:Load - race file not found '%s', '%s'", city, name);
		return false;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(name, stream);
	bool result = Load(tokenizer, parent);
	stream->Close();
	return result;
}

// 0x00485FF0
bool mcRaceBase::LoadCheckpoints(datBaseTokenizer &tokenizer)
{
	NumCheckpoints = tokenizer.GetInt();
	Checkpoints = NEW mcCheckpoint[NumCheckpoints];
	for (int i = 0; i < NumCheckpoints; i++) {
		tokenizer.MatchIToken("checkpoint");
		Vector3 position;
		tokenizer.GetVector(position);
		Checkpoints[i].SetPosition(position);
		Checkpoints[i].SetUnknown100(tokenizer.GetFloat());
		Checkpoints[i].SetRadius(tokenizer.GetFloat());
		Checkpoints[i].SetHeight(tokenizer.GetFloat());
		Checkpoints[i].Time = tokenizer.GetFloat();
		Checkpoints[i].Marker.Checkpoint = &Checkpoints[i];
		if (tokenizer.CheckIToken("Arrow")) {
			Checkpoints[i].ArrowHeight = tokenizer.GetFloat();
			Checkpoints[i].ArrowScale = tokenizer.GetInt();
		}
		if (tokenizer.CheckIToken("Type")) {
			if (tokenizer.CheckIToken("Normal"))
				Checkpoints[i].DifferentHeight = false;
			else if (tokenizer.CheckIToken("Different"))
				Checkpoints[i].DifferentHeight = true;
			else
				Quitf("mcRaceBase::LoadCheckpoints ,Illegal Checkpoint Type");
		} else
			Checkpoints[i].DifferentHeight = false;
		bool allowed = true;
		if (tokenizer.CheckIToken("RespawnAllowed"))
			allowed = tokenizer.GetInt() != 0;
		Checkpoints[i].RespawnAllowed = allowed ? true : false;      // the exe compares the bool once more
	}
	LinkCheckpoints();
	return true;
}

// 0x00486320
bool mcRaceBase::LoadPathFindingShortcuts(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("NumShortcut");
	int count = tokenizer.GetInt();
	NumPathFindingShortcuts = count;
	if (count == 0)
		return true;
	PathFindingShortcuts = NEW aiShortcut[count];
	for (int i = 0; i < NumPathFindingShortcuts; i++) {
		tokenizer.MatchIToken("Shortcut");
		PathFindingShortcuts[i].Load(tokenizer);
	}
	return true;
}

// 0x004863C0
bool mcRaceBase::LoadShortcuts(datBaseTokenizer &tokenizer)
{
	NumShortcuts = tokenizer.GetInt();
	MaxShortcuts = NumShortcuts + 11;
	if (NumShortcuts == 0)
		return true;
	Shortcuts = NEW aiShortcut[MaxShortcuts];
	for (int i = 0; i < NumShortcuts; i++) {
		tokenizer.MatchIToken("Shortcut");
		Shortcuts[i].Load(tokenizer);
	}
	return true;
}

// 0x00486460
void mcRaceBase::DrawCheckpoints(int player)
{
	DrawNames(player);
	FUN_00493290();
	for (int i = 0; i < NumCheckpoints; i++)
		Checkpoints[i].Draw(player);
}

// 0x00486770
void mcRaceBase::AddDrops(int racer, int count)
{
	mcRacer *r = RACERS->Racers[racer];
	mcRaceProgress *progress = Racers[racer];
	int rest = 0;
	if (r) {
		int drops = progress->Drops + count;
		if (drops < 0) {
			rest = drops;
			drops = 0;
		}
		if (CurrentRace.Teams) {
			mcTeamProgress *team = &Teams[r->Team];
			int teamDrops = team->Drops - rest + count;
			if (teamDrops < 0)
				teamDrops = 0;
			team->Drops = teamDrops;
		}
		progress->Drops = drops;
	}
}

// 0x004867D0
void mcRaceBase::Unknown18()
{
	UpdateTriggers();
	UpdateSounds();
	for (int i = 0; i < RACERS->Count; i++)
		Racers[i]->ExtraTime = false;
	for (int i = 0; i < PLAYERMGR->GetNumPlayers(); i++) {
		if (!PLAYERMGR->IsValid(i))
			continue;
		if (Players[i].Finished == true)
			PLAYERMGR->GetPlayer(i)->EnableInput(false, false);
		else if (PLAYERMGR->GetPlayer(i)->GetCar()->GetSim()->Mode == 2) {
			aiPursuit *pursuit = aiCopMgr::FindPursuit(PLAYERMGR->GetPlayer(i));
			if (pursuit && aiCopMgr::CountPursuers(pursuit)) {
				AUDIOMGR->PlayerArrested(i);
				Players[i].Arrested = true;
				Players[i].Won = false;
				Players[i].TimeLeft = 0.0f;
				PlayerFinished(i);
				Players[i].Finished = true;
			}
		}
	}
}

// 0x004868E0
void mcRaceBase::UpdateOrder()
{
	if (NETMGR->IsActive()) {
		for (int i = 0; i < RACERS->Count; i++) {
			if (i >= CurrentRace.NumPlayers || PLAYERMGR->IsValid(i))
				AddToOrder(i);
		}
	} else if (CurrentRace.Unknown159) {
		for (int i = 0; i < RACERS->Count; i++) {
			if (i >= CurrentRace.NumPlayers || PLAYERMGR->IsValid(i))
				AddToOrder(i);
		}
	} else {
		for (int i = 0; i < RACERS->Count; i++)
			AddToOrder(i);
	}
}

// 0x004869B0
void mcRaceBase::RetrySave()
{
	ClosePopup();
	RACESTATE->SetState(mcRaceState::STATE_SAVE_TO_MEM_CARD);
}

// 0x004869D0
void mcRaceBase::CancelSave()
{
	ClosePopup();
	RACESTATE->SetState(mcRaceState::STATE_RESULTS);
}

// 0x004869F0
void mcRaceBase::FUN_004869f0()
{
	PLAYERMGR->GetPlayer(CurrentRace.GetPlayer())->GetHud()->SetVisible(false);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	txtFormat format;
	format.SetAlign(txtFormat::CENTER);
	format.Flags |= txtFormat::WORD_WRAP;
	format.SetPosition(0, 150);
	format.SetBox(100, gfxPipeline::m_iHeight - 150, 100, gfxPipeline::m_iWidth - 100);
	format.Color = PackColor(MessageColor);
	switch (SaveError) {
	case 0:
		Font->Draw(0, 0, STRINGTABLE.Get("HUD_IO_MemcardWriteWarning")->Text, 0.9f, 0.9f, &format, false, 0);
		return;
	case 1:
		Popup = PAUSEMENU->Popup;
		Popup->Clear();
		Popup->Kind = mcPopup::KIND_MEMORY_CARD;
		Popup->Unknown488 = false;
		Popup->SetNumColumns(1);
		Popup->Heading = STRINGTABLE.Get("HUD_IO_InsertCorrectCardError")->Text;
		Popup->SetItem("HUD_IO_Retry", 0, 0, datCallback((void (datBase::*)())&mcRaceBase::RetrySave, this), 0, NullCallback);
		Popup->SetItem("HUD_IO_Cancel", 1, 0, datCallback((void (datBase::*)())&mcRaceBase::CancelSave, this), 0, NullCallback);
		POPUPMGR->Open(Popup, true);
		SaveError = 4;
		break;
	case 2:
		Popup = PAUSEMENU->Popup;
		Popup->Clear();
		Popup->Kind = mcPopup::KIND_MEMORY_CARD;
		Popup->Unknown488 = false;
		Popup->SetNumColumns(1);
		Popup->Heading = STRINGTABLE.Get("HUD_IO_GenericSaveError")->Text;
		Popup->SetItem("HUD_IO_Retry", 0, 0, datCallback((void (datBase::*)())&mcRaceBase::RetrySave, this), 0, NullCallback);
		Popup->SetItem("HUD_IO_Cancel", 1, 0, datCallback((void (datBase::*)())&mcRaceBase::CancelSave, this), 0, NullCallback);
		POPUPMGR->Open(Popup, true);
		SaveError = 4;
		break;
	}
	PLAYERMGR->EnableInput(false, false);
}

// 0x00486D70
void mcRaceBase::GetOpponentIdentifier(char *identifier, int opponent)
{
	char prefix[20];
	switch (CurrentRace.City) {
	case mcRaceConfig::CITY_LA:
		formatf(prefix, 5, "LP0%d", opponent);
		break;
	case mcRaceConfig::CITY_PARIS:
		formatf(prefix, 5, "PP0%d", opponent);
		break;
	case mcRaceConfig::CITY_TOKYO:
		formatf(prefix, 5, "TP0%d", opponent);
		break;
	}
	if (FUN_004857f0(0))
		formatf(identifier, 64, "%s%s", prefix, FUN_004857f0(0));
	else if (CurrentRace.RaceType == mcRaceConfig::TYPE_DETONATE || CurrentRace.RaceType == mcRaceConfig::TYPE_CTF)
		formatf(identifier, 64, "%sB", prefix);
	else if (CurrentRace.Unknown039)
		formatf(identifier, 64, "%sRE", prefix);
	else
		formatf(identifier, 64, "%sC", prefix);
}

// 0x00486E80
void mcRaceBase::ShowName(int racer, int item)
{
	USES_UNICODE;
	wchar_t text[64];
	char name[64];
	Vector4 color;
	if (racer < CurrentRace.NumPlayers) {
		if (NETMGR->IsActive()) {
			if (NETMGR->IsValid(racer))
				WStringFormat(text, UNICODE_COPY("%s:"), NETMGR->GetPeerName(racer));
			else
				WStringFormat(text, UNICODE_COPY("%s"), Players[racer].Name);
			Popup->SetItem(text, item, 0, NullCallback, NullCallback, true, 0);
			if (CurrentRace.Unknown15C == racer) {
				color.Set(ICONGLOBAL->m_iconColor[0]);
				color.Scale(200.0f);
				color.x += 10.0f;
				color.y += 10.0f;
				color.z += 10.0f;
				Popup->ItemTeams[item] = PackColor255(color);
			}
		} else if (CurrentRace.Unknown159) {
			WStringFormat(text, UNICODE_COPY("%s"), Players[racer].Name);
			Popup->SetItem(text, item, 0, NullCallback, NullCallback, true, 0);
			if (CurrentRace.Unknown15C == racer) {
				color.Set(ICONGLOBAL->m_iconColor[0]);
				color.Scale(200.0f);
				color.x += 10.0f;
				color.y += 10.0f;
				color.z += 10.0f;
				Popup->ItemTeams[item] = PackColor255(color);
			}
		} else {
			color.Set(ICONGLOBAL->m_iconColor[racer]);
			color.Scale(200.0f);
			color.x += 10.0f;
			color.y += 10.0f;
			color.z += 10.0f;
			Popup->ItemTeams[item] = PackColor255(color);
			if (Options.PlayerName[0] && CurrentRace.NumViews == 1)
				Popup->SetItem(UNICODE_COPY(Options.PlayerName), item, 0, NullCallback, NullCallback, true, 0);
			else {
				formatf(name, sizeof(name), "Player %d:", racer + 1);
				Popup->SetItem(name, item, 0, NullCallback, 0, NullCallback);
			}
		}
	} else {
		int opponent = racer - CurrentRace.NumPlayers;
		const char *hookman;
		if (opponent == 0 && (hookman = FUN_004857f0(0)) != 0) {
			if (GameMode == MODE_CAREER) {
				color.Set(ICONGLOBAL->m_iconColor[2]);
				color.Scale(180.0f);
				color.x += 30.0f;
				color.y += 30.0f;
				color.z += 30.0f;
				Popup->ItemTeams[item] = PackColor255(color);
			}
			formatf(name, sizeof(name), "%s", hookman);
			Popup->SetItem(UNICODE_COPY(name), item, 0, NullCallback, NullCallback, true, 0);
		} else {
			GetOpponentIdentifier(name, racer);
			Popup->SetItem(name, item, 0, NullCallback, 0, NullCallback);
		}
	}
}

// 0x00488400
void mcRaceBase::Unknown98(bool quiet)
{
	bool won = Players[CurrentRace.GetPlayer()].Won;
	ReportResult(won ? mcProgressManager::RESULT_WON : mcProgressManager::RESULT_LOST);
	if (CurrentRace.RaceType == mcRaceConfig::TYPE_HOOKMEN || CurrentRace.RaceType == 3 || CurrentRace.RaceType == mcRaceConfig::TYPE_LOSE_COPS)
		return;
	if (CurrentRace.Unknown159) {
		int index = CurrentRace.Unknown15C;
		if (PLAYERMGR->GetPlayer(index)->GetHud()->IsChatActive() || PAUSEMENU->ControllerLost)
			return;
	}
	if (!quiet)
		AUDIOMGR->RaceDone();
	ClosePopup();
	UnknownA4(quiet);
}

// 0x004884B0
void mcRaceBase::Unknown14()
{
	if (RACESTATE->State == mcRaceState::STATE_SAVE_TO_MEM_CARD)
		return;
	if (Popup && Popup->Active && CurrentRace.Unknown3C0) {
		bool called = false;
		for (int i = 0; i < mcPopup::MaxItems && !called; i++) {
			datCallback *callback = Popup->GetAcceptCallback(i);
			if (callback->IsSet()) {
				callback->Call(0);
				called = true;
			}
		}
	}
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (!PLAYERMGR->IsValid(i))
			continue;
		mcPlayer *player = PLAYERMGR->GetPlayer(i);
		if (IsOutOfWorld(player)) {
			player->GetCar()->GetSim()->Reset();
			if (player->Camera)
				player->Camera->Reset();
		}
	}
	if (RACESTATE->State == mcRaceState::STATE_RACING || RACESTATE->State == mcRaceState::STATE_FIRST_FINISHED) {
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			if (PLAYERMGR->IsValid(i) && CurrentRace.Players[i].View != -1) {
				if (CurrentRace.Players[i].GetCinematicCamera())
					GetPlayer(i)->GetCamera()->UseCinematicCamera = true;
				else
					GetPlayer(i)->GetCamera()->UseCinematicCamera = false;
			}
		}
	}
}

// 0x004885E0
void mcRaceBase::SkipFlythrough()
{
	int count = PreRaceCameras.GetCount();
	for (int i = 0; i < count; i++)
		PreRaceCameras[i].Skip();
}

// 0x00488610
bool mcRaceBase::UpdateFlythrough()
{
	bool active = false;
	int count = PreRaceCameras.GetCount();
	for (int i = 0; i < count; i++) {
		PreRaceCameras[i].FUN_004974a0();
		if (!PreRaceCameras[i].IsDone())
			active = true;
	}
	return active;
}

// 0x00488660
float mcRaceBase::GetFlythroughLength()
{
	float longest = 0.0f;
	int count = PreRaceCameras.GetCount();
	for (int i = 0; i < count; i++) {
		float length = PreRaceCameras[i].GetLength();
		if (longest < length)
			longest = length;
	}
	return longest;
}

// 0x004886C0
void mcRaceBase::SetPreRaceCameras()
{
	int count = PreRaceCameras.GetCount();
	if (count) {
		for (int i = 0; i < CurrentRace.NumPlayers; i++) {
			if (PLAYERMGR->IsValid(i)) {
				mcPlayerCamera *camera = GetPlayer(i)->GetCamera();
				if (camera)
					camera->SetPreRaceCamera(&PreRaceCameras[i % count]);
			}
		}
	}
}

// 0x00488AB0
void mcRaceOpponent::LoadPreRacePath(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckIToken("PreRacePath")) {
		PreRacePath = NEW aiShortcut;
		PreRacePath->Load(tokenizer);
	}
}

// 0x00488B00
void mcRaceProgress::Reset()
{
	ClearCheckpoints();
	ExtraTime = false;
	Time = 0.0f;
	TimeLeft = -1.0f;
	LapTime = -1.0f;
	Finished = false;
	Arrested = false;
	OutOfTime = false;
	LapsLeft = 0;
	Place = 0;
	Drops = 0;
	CheckpointTime = 0.0f;
	Checkpoint = -1;
	CheckpointDist2 = 0.0f;
	Distance = -1.0f;
	DistanceAfterCheckpoint = -1.0f;
}

// 0x00488B40
void mcPlayerProgress::Reset()
{
	mcRaceProgress::Reset();
	ExtraTime = false;
	Unknown4A = false;
	Unknown48 = false;
	Won = false;
}

// 0x00488B60
void mcRaceBase::Shutdown()
{
	for (int i = 0; i < NumResetPositions; i++)
		delete ResetNames[i];
	delete[] ResetNames;
	ResetNames = 0;
	delete[] OpponentInfo;
	OpponentInfo = 0;
	delete[] Shortcuts;
	Shortcuts = 0;
	delete[] PathFindingShortcuts;
	PathFindingShortcuts = 0;
	delete[] Helicopters;
	Helicopters = 0;
	delete[] Checkpoints;
	Checkpoints = 0;
	delete[] ActualHookman;
	ActualHookman = 0;
	delete[] BreakinHookman;
	BreakinHookman = 0;
	for (int i = 0; i < NumSounds; i++) {
		for (int j = 0; j < Sounds[i].NumSounds; j++) {
			const char *name = Sounds[j].Sounds[0];      // the exe has the indices the wrong way round
			if (name && !strncmp(name, "Sequence:", 9))
				AUDIOMGR->RemoveSequence(name);
		}
	}
	delete[] Sounds;
	Sounds = 0;
	delete[] AutoCopNodes;
	AutoCopNodes = 0;
	delete[] Racers;
	Racers = 0;
	delete[] Opponents;
	Opponents = 0;
	mcParticleFog::DestroyAll();
	mcBangerManager::Get()->RemoveRaceBangers();
	delete[] ResetPositions;
	ResetPositions = 0;
	if (Type != 15) {
		Triggers.Shutdown();
		PickUps.Shutdown();
	}
	txtFreeFontTex(Font);
}

// 0x00488E60
bool mcRaceBase::LoadPathFindingShortcuts(const char *city, const char *name)
{
	Displayf("mcRaceBase:LoadPathFindingShortcuts - %s", name);
	char dir[256];
	formatf(dir, sizeof(dir), "tune/race/%s", city);
	Stream *stream = ASSETP->Open(dir, name, "srac", false, true);
	if (!stream) {
		Warningf("mcRaceBase:LoadPathFindingShortcuts - file not found '%s'", name);
		return false;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(name, stream);
	bool result = LoadPathFindingShortcuts(tokenizer);
	stream->Close();
	return result;
}

// 0x00488F20
bool mcRaceBase::LoadControlledPeds(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	ControlledPeds.Clear();
	if (count > 0)
		ControlledPeds.Resize(count);
	for (int i = 0; i < count; i++) {
		ControlledPeds.Append();
		ControlledPeds[i].Load(tokenizer);
	}
	return true;
}

// 0x00488F90
void mcRaceBase::Reset()
{
	ClosePopup();
	Unknown04Data = false;
	ResultReported = false;
	for (int i = 0; i < RACERS->Count; i++) {
		mcRaceProgress *progress = Racers[i];
		progress->Reset();
		progress->TimeLeft = RaceStartTime;
		progress->ExtraTime = true;
		progress->LapsLeft = NumLaps;
	}
	for (int i = 0; i < 3; i++)
		Teams[i].Reset();
	ResetPickUps();
	SetPreRaceCameras();
	StopSounds();
	for (int i = 0; i < (int)sizeof(Order); i++)
		Order[i] = 0;
	NumOrder = 0;
	PAUSEMENU->RestoreHuds();
}

// 0x00489040
bool mcRaceBase::StartFlythrough()
{
	SetPreRaceCameras();
	int count = PreRaceCameras.GetCount();
	for (int i = 0; i < count; i++)
		PreRaceCameras[i].Start();
	return true;
}

// 0x004892F0
mcRaceProgress::mcRaceProgress()
{
	Reset();
}

// 0x00489320
mcPlayerProgress::mcPlayerProgress()
{
	Reset();
	Name[0] = 0;
}

// 0x00489340
mcOpponentProgress::mcOpponentProgress()
{
	Unknown48 = 0;
}

// 0x00489360
mcRaceBase::mcRaceBase(int type)
{
	Type = type;
	TrafficDensity = 0.666f;
	PedestrianDensity = 0.05f;
	SetDefaultAudio();
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	UnlockedCars = progress->GetUnlockedCars();
	SlipstreamUnlocked = progress->IsSlipstreamUnlocked(true);
	BurnoutUnlocked = progress->IsBurnoutUnlocked(true);
	GyroUnlocked = progress->IsGyroUnlocked(true);
	TwoWheelUnlocked = progress->IsTwoWheelUnlocked(true);
	BoostUnlocked = progress->IsBoostUnlocked();
	Popup = 0;
	CameraTransition = 0;
	Init();
	Font = txtGetFontTex("popup", false);
	MessageColor.Set(0.0f, 0.7f, 0.4f);
}

// 0x00489550
void mcRaceBase::UpdateDistance(int checkpoint, mcRaceProgress *progress)
{
	progress->Distance = -1.0f;
}

// 0x00489560
int mcRaceBase::Unknown78()
{
	return CameraTransition;
}

// 0x00489570
mcRaceBase::~mcRaceBase()
{
	Displayf("~mcRaceBase - %p", this);
	Shutdown();
}

// 0x00489670
void mcRaceBase::FUN_00489670()
{
	LoadPathFindingShortcuts(CurrentRace.GetCityName(), CurrentRace.GetCityName());
	if (NumPathFindingShortcuts) {
		Shortcuts = NEW aiShortcut[NumPathFindingShortcuts];
		NumShortcuts = NumPathFindingShortcuts;
		for (int i = 0; i < NumPathFindingShortcuts; i++)
			Shortcuts[i].Copy(*GetPathFindingShortcut(i));
	}
}

// 0x00489DA0
bool mcRaceBase::LoadOpponents(datBaseTokenizer &tokenizer)
{
	NumOpponents = tokenizer.GetInt();
	Unknown010 = NumOpponents;
	OpponentInfo = NEW mcRaceOpponent[NumOpponents];
	Opponents = NEW mcOpponentProgress[NumOpponents];
	for (int i = 0; i < NumOpponents; i++) {
		tokenizer.MatchIToken("opponent");
		tokenizer.MatchToken("{");
		tokenizer.MatchIToken("cartype");
		char name[128];
		tokenizer.GetToken(name, sizeof(name));
		OpponentInfo[i].Car = (signed char)mcConfig::LookupCar(name);
		tokenizer.MatchIToken("posdir");
		Vector3 position, direction;
		tokenizer.GetVector(position);
		tokenizer.GetVector(direction);
		float heading = (float)atan2(-direction.x, -direction.z);
		OpponentInfo[i].StartPosition.Set(position.x, position.y, position.z, heading);
		if (tokenizer.CheckIToken("DisabledAtStart"))
			OpponentInfo[i].Enabled = tokenizer.GetInt() <= 0;
		else
			OpponentInfo[i].Enabled = true;
		if (tokenizer.CheckIToken("RemoveAtEnd"))
			tokenizer.GetInt();
		if (tokenizer.CheckIToken("RespawnCop"))
			OpponentInfo[i].RespawnCop = tokenizer.GetInt() != 0;
		else
			OpponentInfo[i].RespawnCop = false;
		if (tokenizer.CheckIToken("CopBehaveRam"))
			OpponentInfo[i].CopBehaveRam = tokenizer.GetInt() != 0;
		else
			OpponentInfo[i].CopBehaveRam = false;
		if (tokenizer.CheckIToken("CopBehaveNudge"))
			OpponentInfo[i].CopBehaveNudge = tokenizer.GetInt() != 0;
		else
			OpponentInfo[i].CopBehaveNudge = false;
		if (tokenizer.CheckIToken("CopBehaveBlock"))
			OpponentInfo[i].CopBehaveBlock = tokenizer.GetInt() != 0;
		else
			OpponentInfo[i].CopBehaveBlock = false;
		if (tokenizer.CheckIToken("CopBehaveAlongside"))
			OpponentInfo[i].CopBehaveAlongside = tokenizer.GetInt() != 0;
		else
			OpponentInfo[i].CopBehaveAlongside = false;
		if (tokenizer.CheckIToken("AttackPlayersOnly"))
			OpponentInfo[i].AttackPlayersOnly = tokenizer.GetInt() != 0;
		else
			OpponentInfo[i].AttackPlayersOnly = false;
		if (tokenizer.CheckIToken("InitialSpeed"))
			OpponentInfo[i].InitialSpeed = tokenizer.GetFloat() * 0.44704f;
		else
			OpponentInfo[i].InitialSpeed = 0.0f;
		if (tokenizer.CheckIToken("NonCompetitorAI"))
			OpponentInfo[i].Competitor = false;
		else
			OpponentInfo[i].Competitor = true;
		if (tokenizer.CheckIToken("ThrottleLimit"))
			OpponentInfo[i].ThrottleLimit = tokenizer.GetFloat();
		else
			OpponentInfo[i].ThrottleLimit = 1.0f;
		if (IsCopCar(OpponentInfo[i].Car))
			OpponentInfo[i].Kind = mcRaceOpponent::KIND_COP;
		else
			OpponentInfo[i].Kind = mcRaceOpponent::KIND_CAR;
		OpponentInfo[i].Route = NEW aiPathGraph(0);
		if (tokenizer.CheckIToken("NumUsedRubberBand") && tokenizer.GetInt()) {
			tokenizer.MatchIToken("RubberBand");
			tokenizer.MatchIToken("{");
			if (tokenizer.CheckIToken("RubberBandMinDist"))
				OpponentInfo[i].RubberBandMinDist = tokenizer.GetFloat();
			if (tokenizer.CheckIToken("RubberBandMaxDist"))
				OpponentInfo[i].RubberBandMaxDist = tokenizer.GetFloat();
			if (tokenizer.CheckIToken("RubberBandMinThrottle"))
				OpponentInfo[i].RubberBandMinThrottle = tokenizer.GetFloat();
			if (tokenizer.CheckIToken("RubberBandBehindMaxThrottle"))
				OpponentInfo[i].RubberBandBehindMaxThrottle = tokenizer.GetFloat();
			if (tokenizer.CheckIToken("RubberBandMinSpeed"))
				OpponentInfo[i].RubberBandMinSpeed = tokenizer.GetFloat() * 0.44704f;
			if (tokenizer.CheckIToken("RubberBandBehindMinDist"))
				OpponentInfo[i].RubberBandBehindMinDist = tokenizer.GetFloat();
			if (tokenizer.CheckIToken("RubberBandBehindMaxDist"))
				OpponentInfo[i].RubberBandBehindMaxDist = tokenizer.GetFloat();
			tokenizer.MatchIToken("}");
		}
		if (CurrentRace.WeaponMode) {
			OpponentInfo[i].Personality[mcRaceOpponent::PERSONALITY_7] = -5;
			OpponentInfo[i].Personality[mcRaceOpponent::PERSONALITY_8] = -5;
			OpponentInfo[i].Personality[mcRaceOpponent::PERSONALITY_5] = -4;
		}
		LoadPersonality(i, tokenizer);
		LoadCarAiInfo(i, tokenizer);
		tokenizer.MatchIToken("Route");
		tokenizer.MatchToken("{");
		OpponentInfo[i].Route->Load(tokenizer, this);
		tokenizer.MatchToken("}");
		OpponentInfo[i].LoadPreRacePath(tokenizer);
		tokenizer.MatchToken("}");
		if (CurrentRace.Cops == 0 && OpponentInfo[i].Kind == mcRaceOpponent::KIND_COP) {
			delete OpponentInfo[i].Route;
			OpponentInfo[i].Route = 0;
			i--;
			NumOpponents--;
		}
	}
	int max = 11;
	datArgParser::Get("maxopponents", 0, max);
	NumOpponents = Min(NumOpponents, max);
	NumOpponents = Min(NumOpponents, CurrentRace.MaxOpponents);
	if (!CurrentRace.Unknown163)
		NumOpponents = 0;
	for (int j = 0; j < NumOpponents; j++) {
		int car = CurrentRace.FUN_0053acb0(j);
		if (car != 33)
			OpponentInfo[j].Car = (signed char)car;
	}
	return true;
}

// 0x0048A3C0
bool mcRaceBase::LoadSounds(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	NumSounds = count;
	if (count == 0)
		return true;
	bool create = false;
	if (!CurrentRace.Unknown159 && GameMode == MODE_CAREER) {
		create = true;
		Sounds = NEW mcSoundFxArea[count];
	} else
		Sounds = 0;
	for (int i = 0; i < NumSounds; i++) {
		char name[128];
		tokenizer.GetToken(name, sizeof(name) - 1);
		Vector3 position, direction;
		tokenizer.GetVector(position);
		tokenizer.GetVector(direction);
		float radius = tokenizer.GetFloat();
		tokenizer.GetFloat();
		tokenizer.GetToken(name, sizeof(name) - 1);
		tokenizer.GetFloat();
		tokenizer.GetInt();
		if (Sounds) {
			Sounds[i].Init(1, 0);
			Sounds[i].Control.SetCount(1);
			Sounds[i].Control.SetArea(0, position, radius, radius * 4.0f);
			Sounds[i].SetGroup(AUDIOMGR->AmbientGroup);
			Sounds[i].AddSound(name);
			Sounds[i].SetOnDemand();
			if (!strncmp(name, "Sequence:", 9))
				AUDIOMGR->AddSequence(name, 0);
			else if (!strncmp(name, "Stream:", 7))
				Sounds[i].AddStreams(AUDIOMGR->RaceBank, false);
			else if (!strncmp(name, "Playlist:", 9))
				Sounds[i].AddStreams(AUDIOMGR->RaceBank, false);
		}
	}
	if (!create)
		NumSounds = 0;
	return true;
}

// 0x0048A740
bool mcRaceBase::LoadControlledAmbients(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	ControlledAmbients.Clear();
	if (count > 0)
		ControlledAmbients.Resize(count);
	for (int i = 0; i < count; i++) {
		ControlledAmbients.Append();
		ControlledAmbients[i].Load(tokenizer);
	}
	return true;
}

// 0x0048A9D0
bool mcRaceBase::LoadPreRaceCameras(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	if (count == 0) {
		PreRaceCameras.Clear();
		return true;
	}
	if (CurrentRace.NumPlayers > 1) {
		mcPreRaceCam camera;
		for (int i = 0; i < count; i++) {
			LoadCamera(&camera, tokenizer);
			camera.Release();
		}
		return true;
	}
	PreRaceCameras.SetCount(count);
	for (int i = 0; i < count; i++)
		LoadCamera(&PreRaceCameras[i], tokenizer);
	return true;
}

// 0x0048AAA0
int mcRaceBase::LoadStartPositions(const char *city)
{
	int index = mcConfig::LookupCity(city);
	int hookman;
	mcConfig::LookupHookman(index, "Arcade", hookman);
	const char *name = CityData[index].RaceNames[CityData[index].Arcade.Races[0]];
	char dir[256];
	formatf(dir, sizeof(dir), "tune/race/%s", city);
	Stream *stream = ASSETP->Open(dir, name, "rac", false, true);
	if (!stream) {
		Warningf("mcRaceBase:Load - race file not found '%s', '%s'", city, name);
		return 0;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(name, stream);
	bool positionLoaded = false;
	bool camerasLoaded = false;
	do {
		if (tokenizer.CheckIToken("PlayerPosDir")) {
			Vector3 position, direction;
			tokenizer.GetVector(position);
			tokenizer.GetVector(direction);
			float heading = (float)atan2(-direction.x, -direction.z);
			ResetPositions[0].Set(position.x, position.y, position.z, heading);
			positionLoaded = true;
		} else if (tokenizer.CheckIToken("NumPreRaceCameras"))
			camerasLoaded = LoadPreRaceCameras(tokenizer);
		else {
			char token[32];
			tokenizer.GetToken(token, sizeof(token) - 1);
		}
	} while (!positionLoaded || !camerasLoaded);
	CameraTransition = 0;
	stream->Close();
	return 0;
}

// 0x0048AC40
bool mcRaceBase::Load(datBaseTokenizer &tokenizer, mcRaceBase *parent)
{
	NumLaps = 1;
	tokenizer.MatchIToken("racetype");
	char token[128];
	tokenizer.GetToken(token, sizeof(token));
	Type = mcConfig::LookupRaceType(token);
	if (tokenizer.CheckIToken("RaceStartTime"))
		RaceStartTime = tokenizer.GetFloat();
	if (tokenizer.CheckIToken("ActualHookman")) {
		ActualHookman = NEW char[32];
		tokenizer.GetToken(ActualHookman, 31);
	}
	if (tokenizer.CheckIToken("BreakinHookman")) {
		BreakinHookman = NEW char[32];
		tokenizer.GetToken(BreakinHookman, 31);
	}
	if (tokenizer.CheckIToken("NumOfLaps"))
		NumLaps = tokenizer.GetInt();
	if (tokenizer.CheckIToken("RaceDensity")) {
		TrafficDensity = PercentToFraction(tokenizer.GetFloat());
		PedestrianDensity = PercentToFraction(tokenizer.GetFloat());
	}
	if (tokenizer.CheckIToken("RacePreAudio")) {
		RacePreAudio[0] = tokenizer.GetInt() != 0;
		RacePreAudio[1] = tokenizer.GetInt() != 0;
		RacePreAudio[2] = tokenizer.GetInt() != 0;
		RacePreAudio[3] = tokenizer.GetInt() != 0;
		RacePreAudio[4] = tokenizer.GetInt() != 0;
		RacePreAudio[5] = tokenizer.GetInt() != 0;
	}
	if (tokenizer.CheckIToken("RaceDurAudio")) {
		RaceDurAudio[0] = tokenizer.GetInt() != 0;
		RaceDurAudio[1] = tokenizer.GetInt() != 0;
		RaceDurAudio[2] = tokenizer.GetInt() != 0;
		RaceDurAudio[3] = tokenizer.GetInt() != 0;
		RaceDurAudio[4] = tokenizer.GetInt() != 0;
		RaceDurAudio[5] = tokenizer.GetInt() != 0;
		RaceDurAudio[6] = tokenizer.GetInt() != 0;
	}
	if (tokenizer.CheckIToken("BeforeCountDownLength")) {
		float length = tokenizer.GetFloat();
		if (!parent)
			RACESTATE->BeforeCountdownLength = length;
	}
	if (tokenizer.CheckIToken("CountDownLength")) {
		float length = tokenizer.GetFloat();
		if (!parent)
			RACESTATE->CountdownLength = length;
	}
	if (tokenizer.CheckIToken("FinishedLength"))
		RACESTATE->Unknown20 = tokenizer.GetFloat();
	RACESTATE->ShowCountdown = !tokenizer.CheckIToken("DontShowCountdown");
	RACESTATE->WaitForSpeech = tokenizer.CheckIToken("AudioDelayCountdown");
	if (tokenizer.CheckIToken("CameraTransition")) {
		if (tokenizer.CheckIToken("EndOfPreRaceCamera"))
			CameraTransition = 0;
		else if (tokenizer.CheckIToken("CountDownStart"))
			CameraTransition = 1;
		else if (tokenizer.CheckIToken("Go"))
			CameraTransition = 2;
		else
			Quitf("mcRaceBase::Load , Illegal Token for CameraTransition time");
	}
	if (tokenizer.CheckIToken("FollowMaxDistance"))
		FollowMaxDistance = tokenizer.GetFloat();
	if (tokenizer.CheckIToken("FollowCountdown"))
		FollowCountdown = tokenizer.GetFloat();
	if (CurrentRace.RaceType && GameMode != MODE_CAREER)
		RACESTATE->FUN_0053ded0();
	if (!parent)
		ResetRoads();
	SetupRoads();

	bool checkpoints = false;
	bool bangers = false;
	bool opponents = false;
	bool positions = false;
	bool shortcuts = false;
	bool triggers = false;
	bool ambients = false;
	bool ambientRoads = false;
	bool closedRoads = false;
	bool powerUps = false;
	bool peds = false;
	bool cameras = false;
	bool sounds = false;
	bool autoCops = false;
	Vector3 position = ORIGIN;
	Vector3 direction = ORIGIN;
	Vector3 multiPosition = ORIGIN;
	Vector3 multiDirection = ORIGIN;
	bool multi = false;
	while (!opponents || !checkpoints || !positions || !shortcuts || !triggers || !ambients || !bangers || !closedRoads
		|| !ambientRoads || !powerUps || !peds || !cameras || !sounds || !autoCops) {
		bool found = false;
		if (tokenizer.CheckIToken("numopponents")) {
			opponents = LoadOpponents(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("numHelicopters")) {
			LoadHelicopters(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("numcheckpoints")) {
			checkpoints = LoadCheckpoints(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("numBangers")) {
			bangers = LoadBangers(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("numControlledAmbients")) {
			ambients = LoadControlledAmbients(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("PlayerPosDir")) {
			tokenizer.GetVector(position);
			tokenizer.GetVector(direction);
			positions = true;
			found = true;
		}
		if (tokenizer.CheckIToken("MultiPlayer")) {
			tokenizer.MatchIToken("{");
			tokenizer.MatchIToken("PosDir");
			tokenizer.GetVector(multiPosition);
			tokenizer.GetVector(multiDirection);
			multi = true;
			tokenizer.MatchIToken("}");
		}
		if (tokenizer.CheckIToken("NumShortcut")) {
			shortcuts = LoadShortcuts(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("NumTriggers")) {
			Triggers.Load(tokenizer);
			found = true;
			triggers = true;
		}
		if (tokenizer.CheckIToken("NumTimerTriggers")) {
			Triggers.LoadTimers(tokenizer);
			found = true;
			triggers = true;
		}
		if (tokenizer.CheckIToken("numWeatherNodes")) {
			LoadWeather(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("NumAmbientRoads")) {
			LoadAmbientRoads(tokenizer);
			found = true;
			ambientRoads = true;
		}
		if (tokenizer.CheckIToken("NumPedestrianRoads"))
			Quitf("Pedestrian Roads are not supported");
		if (tokenizer.CheckIToken("NumClosedRoads")) {
			LoadClosedRoads(tokenizer);
			found = true;
			closedRoads = true;
		}
		if (tokenizer.CheckIToken("NumPowerUps")) {
			bool twoPlayerCtf = CurrentRace.NumPlayers == 2 && NumOpponents == 0 && !CurrentRace.Unknown159 && Type == mcRaceConfig::TYPE_CTF;
			bool boost = BoostUnlocked || CurrentRace.Unknown159;
			PickUps.Load(tokenizer, twoPlayerCtf, boost);
			found = true;
			powerUps = true;
		}
		if (tokenizer.CheckIToken("numControlledPeds")) {
			peds = LoadControlledPeds(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("NumPreRaceCameras")) {
			cameras = LoadPreRaceCameras(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("numSounds")) {
			sounds = LoadSounds(tokenizer);
			found = true;
		}
		if (tokenizer.CheckIToken("numAutoCopNodes")) {
			autoCops = LoadAutoCopNodes(tokenizer);
			found = true;
		}
		if (!found) {
			// The rest does not have to be there.
			if (opponents && checkpoints && positions && shortcuts)
				break;
			tokenizer.GetToken(token, sizeof(token));
		}
	}

	Vector3 startPosition, startDirection;
	if (multi && CurrentRace.NumPlayers > 1) {
		startPosition.Set(multiPosition);
		startDirection.Set(multiDirection);
	} else {
		startPosition.Set(position);
		startDirection.Set(direction);
	}
	float heading = (float)atan2(-startDirection.x, -startDirection.z);
	if (parent)
		parent->ResetPositions[0].Set(startPosition.x, startPosition.y, startPosition.z, heading);
	else
		ResetPositions[0].Set(startPosition.x, startPosition.y, startPosition.z, heading);
	Triggers.FUN_00515430();
	return true;
}

// LINK merged what follows with functions of other files.
// 0x005C3560
void mcRaceBase::Unknown1C()
{
}

// 0x004069C0
void mcRaceBase::PlayerFinished(int)
{
}

// 0x004069C0
void mcRaceBase::OpponentFinished(int)
{
}

// 0x004069C0
void mcRaceBase::Unknown88(int)
{
}

// 0x004069C0
void mcRaceBase::Unknown8C(mcPopup *)
{
}

// 0x00563260
void mcRaceBase::SwapFlag(int, int)
{
}

// 0x004BB0E0
bool mcRaceBase::GetArrowTarget(int, Vector3 &)
{
	return false;
}

// 0x004AF3A0
int mcRaceBase::GetFinishedPlayers()
{
	return 0;
}

// 0x004AF3A0
int mcRaceBase::GetNumDrops()
{
	return 0;
}

// 0x004AF3A0
int mcRaceBase::GetNumFinishedPlayers()
{
	return 0;
}
