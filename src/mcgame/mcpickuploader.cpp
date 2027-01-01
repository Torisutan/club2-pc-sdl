// How the powerups get to the streets: from a race file or next to the checkpoints. All names are ours, and so is the file name.
#include "mcgame/mcpickuploader.h"

#include "core/output.h"
#include "data/tokenizer.h"
#include "mcgame/mcdata.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/powerup.h"
#include "mcgame/racebase.h"
#include "mcgame/racemgr.h"
#include "ph/intersection.h"
#include "ph/level.h"


void operator delete[](void *block);

// 0x00662F14
static const char *KindNames[mcPickUp::NumKinds] = { "Powerup", "Flag", "FlagReturn", "Respawn" };

// 0x0052A220
void mcPickUpLoader::ReadPlace(mcPickUp &pickup, datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("Position");
	tokenizer.GetVector(pickup.Position);
	tokenizer.MatchIToken("Radius");
	pickup.SetRadius(tokenizer.GetFloat());
	tokenizer.MatchIToken("Height");
	pickup.Height = tokenizer.GetFloat();
	tokenizer.MatchIToken("PickupType");
	bool found = false;
	for (int i = 0; !found && i < mcPickUp::NumKinds; i++) {
		if (tokenizer.CheckToken(KindNames[i])) {
			pickup.SetKind(i);
			found = true;
		}
	}
	if (!found)
		Quitf("Pick Up Type were found");
	tokenizer.MatchIToken("ResetOnLap");
	pickup.ResetOnLap = tokenizer.GetInt() > 0;
	if (tokenizer.CheckIToken("MysteryPowerUp"))
		pickup.MysteryPowerUp = tokenizer.GetInt() > 0;
	if (tokenizer.CheckIToken("DisableInAIGame"))
		pickup.DisableInAIGame = tokenizer.GetInt() > 0;
	tokenizer.MatchIToken("SpawnInterval");
	pickup.SetSpawnInterval(tokenizer.GetFloat());
}

// 0x0052A350
void mcPickUpLoader::ReadPowerUps(mcPickUp &pickup, datBaseTokenizer &tokenizer)
{
	tokenizer.MatchIToken("NumPowerUpTypes");
	int count = tokenizer.GetInt();
	if (count > 0) {
		int found = 0;
		tokenizer.MatchToken("{");
		for (int i = 0; i < mcPowerUpMgr::NumPowerUps; i++) {
			if (tokenizer.CheckToken(PowerUpNames[i])) {
				// These are not used any more.
				if (i == mcPowerUpMgr::DECOY)
					pickup.AllowPowerUp(mcPowerUpMgr::ICE, true);
				else if (i == mcPowerUpMgr::BOUNCY)
					pickup.AllowPowerUp(mcPowerUpMgr::PULSE, true);
				else if (i == mcPowerUpMgr::SWAP_POSITION)
					pickup.AllowPowerUp(i, false);
				else
					pickup.AllowPowerUp(i, true);
				found++;
			}
		}
		if (found != count)
			Quitf("Not all Power Up Types were found , Found %d < %d In File", found, count);
		tokenizer.MatchToken("}");
	}
}

// 0x0052A4B0
bool mcPickUpLoader::Read(mcPickUp &pickup, datBaseTokenizer &tokenizer, bool skipPowerUps)
{
	tokenizer.MatchIToken("PowerUp");
	tokenizer.MatchToken("{");
	ReadPlace(pickup, tokenizer);
	ReadPowerUps(pickup, tokenizer);
	tokenizer.MatchToken("}");
	if (pickup.Kind == mcPickUp::KIND_POWERUP && skipPowerUps)
		return false;
	return true;
}

// 0x0052A650
void mcPickUpLoader::Start(atArray<mcPickUp> &pickups, int count)
{
	PickUps = &pickups;
	PickUps->SetCount(count);
}

// 0x0052A680
bool mcPickUpLoader::Load(datBaseTokenizer &tokenizer, atArray<mcPickUp> &pickups)
{
	int count = tokenizer.GetInt();
	Start(pickups, count);
	if (count == 0)
		return true;
	int used = 0;
	for (int i = 0; i < count; i++) {
		if (Read((*PickUps)[used], tokenizer, CurrentRace.WeaponMode == 0))
			used++;
	}
	if (used != count)
		PickUps->SetCount(used);
	return true;
}

const float mcPickUpLoader::Offsets[MaxInRow][MaxInRow] = {
	{ 0.0f },
	{ 0.5f, -0.5f },
	{ 0.0f, 1.0f, -1.0f },
	{ 0.5f, -0.5f, 1.5f, -1.5f },
	{ 0.0f, 1.0f, -1.0f, 2.0f, -2.0f },
};

const float mcPickUpLoader::FreeOffsets[MaxInRow][MaxInRow][2] = {
	{ { 0.0f, 0.0f } },
	{ { 0.5f, -0.5f }, { -0.5f, 0.5f } },
	{ { 1.0f, 0.0f }, { 0.707f, 0.707f }, { -0.707f, 0.707f } },
	{ { 1.1f, 1.1f }, { 1.1f, -1.1f }, { -1.1f, -1.1f }, { -1.1f, 1.1f } },
	{ { 1.4f, 1.4f }, { 1.4f, -1.4f }, { -1.4f, -1.4f }, { -1.4f, 1.4f }, { 0.0f, 0.0f } },
};

// 0x0052A700
bool mcPickUpLoader::PlaceAtCheckpoints(int count, mcCheckpoint *checkpoint, atArray<mcPickUp> &pickups)
{
	int size = count * MaxInRow;
	Start(pickups, size);
	if (size != 0) {
		bool ordered = IsOrderedRace(RACEMGR->Race->Type);
		int used = 0;
		Vector3 direction(0.0f, 0.0f, 0.0f);
		for (int i = 0; i < count; i++) {
			if (checkpoint) {
				int inRow = (int)((checkpoint->Radius - 3.0f) * (1.0f / 3.0f));
				if (inRow < 1)
					inRow = 1;
				else if (inRow > MaxInRow)
					inRow = MaxInRow;
				if (ordered) {
					mcCheckpoint *next = checkpoint + 1;
					if (i == count - 1)
						next = checkpoint - 1;
					direction.x = next->Position.x - checkpoint->Position.x;
					direction.y = 0.0f;
					direction.z = next->Position.z - checkpoint->Position.z;
					direction.Normalize();
				}
				for (int j = 0; j < inRow; j++) {
					mcPickUp &pickup = (*PickUps)[used];
					pickup.Position = checkpoint->Position;
					if (ordered) {
						pickup.Position.x += direction.z * Offsets[inRow - 1][j] * 6.0f;
						pickup.Position.z -= direction.x * Offsets[inRow - 1][j] * 6.0f;
					} else {
						pickup.Position.x += FreeOffsets[inRow - 1][j][0] * 6.0f;
						pickup.Position.z += FreeOffsets[inRow - 1][j][1] * 6.0f;
					}
					Vector3 start(pickup.Position.x, pickup.Position.y + 2.0f, pickup.Position.z);
					Vector3 end(pickup.Position.x, pickup.Position.y - 2.0f, pickup.Position.z);
					phSegment segment;
					phIntersection intersection;
					segment.Set(start, end);
					if (PHLEVEL->TestSegment(&segment, &intersection, 0, phLevel::AllTypes)) {
						pickup.Position = intersection.Position;
						pickup.SetRadius(3.5f);
						pickup.Height = checkpoint->GetHeight();
						pickup.SetKind(mcPickUp::KIND_POWERUP);
						pickup.ResetOnLap = true;
						pickup.OnlyLastLap = i == count - 1;
						pickup.MysteryPowerUp = false;
						pickup.DisableInAIGame = false;
						pickup.SetSpawnInterval(2.0f);
						pickup.AllowPowerUp(mcPowerUpMgr::NITRO, true);
						pickup.AllowPowerUp(mcPowerUpMgr::ICE, true);
						pickup.AllowPowerUp(mcPowerUpMgr::REVERSE_STEER, true);
						pickup.AllowPowerUp(mcPowerUpMgr::STEALTH, true);
						pickup.AllowPowerUp(mcPowerUpMgr::DISRUPTOR, true);
						pickup.AllowPowerUp(mcPowerUpMgr::SHIELD, true);
						pickup.AllowPowerUp(mcPowerUpMgr::QUAD_DAMAGE, true);
						pickup.AllowPowerUp(mcPowerUpMgr::GO, true);
						pickup.AllowPowerUp(mcPowerUpMgr::STOP, true);
						pickup.AllowPowerUp(mcPowerUpMgr::PULSE, true);
						pickup.AllowPowerUp(mcPowerUpMgr::BOUNCY, false);
						pickup.AllowPowerUp(mcPowerUpMgr::DECOY, false);
						pickup.AllowPowerUp(mcPowerUpMgr::SWAP_POSITION, false);
						pickup.AllowPowerUp(mcPowerUpMgr::GUNS, false);
						pickup.AllowPowerUp(mcPowerUpMgr::MISSILE, false);
						used++;
					}
				}
				checkpoint++;
			}
		}
		if (used != size)
			PickUps->SetCount(used);
	}
	return true;
}
