// The file name is not known, the code is at 0x004DF550 to 0x004E16B0. All names are ours but those in FileIO.
#include "mcgame/powerup.h"

#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "mcbanger/forcefield.h"
#include "mceffects/explosion.h"
#include "mceffects/handofgod.h"
#include "mceffects/mceffects.h"
#include "mceffects/turboblurx.h"
#include "mcgame/car.h"
#include "mcgame/cardamage.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/pickupmgr.h"
#include "mcgame/playermgr.h"
#include "mcgame/powerupgfx.h"
#include "mcgame/racer.h"
#include "ph/bound.h"
#include "ph/collider.h"
#include "text/stringtable.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector4.h"
#include "vehicle/chassis.h"
#include "vehicle/wheel.h"
#include "vector/sumorder.h"

#include <math.h>


// 0x004DF550
mcPowerUp::mcPowerUp(const char *name)
{
	Kind = mcCarPickups::NoPowerup;
	ActivateOnBump = false;
	Unknown09 = false;
	ActiveTime = 10.0f;
	Shootable = false;
	ShootTime = 5.0f;
	ShootRange = 20.0f;
	Unknown1C = 1.0f;
	DrawIcon = true;
	Text = STRINGTABLE.Get(name);
}

// 0x004DF5C0
mcPowerUp::~mcPowerUp()
{
}

// 0x004DF5D0
void mcPowerUp::Shoot(mcCar *from, mcCar *to, int powerup)
{
	mcCarPickups *pickups = from->Pickups;
	if (NETMGR->IsActive()) {
		int player = pickups->Player;
		if (player & 0x80)
			player = (player & 0x7f) + PLAYERMGR->GetNumPlayers();
		if (player == NETMGR->GetMyIndex()) {
			int target = to->Pickups->Player;
			if (target & 0x80)
				target = (target & 0x7f) + PLAYERMGR->GetNumPlayers();
			pickups->Deactivate();
			NETMGR->SendShootPlayer(player, target, powerup, 0.0f);
		}
	} else {
		pickups->ShootPlayer(to, powerup);
	}
}

// 0x004DF660
void mcPowerUp::Draw(mcCar *car, const Vector3 *position)
{
	if (DrawIcon && Virtual04()) {
		if (!position) {
			DrawPowerUp(car->GetSim()->GetInst()->Matrix, Kind, -0.5f, 0.25f, false);
		} else {
			Matrix34 matrix;
			matrix.Identity();
			matrix.d = *position;
			DrawPowerUp(matrix, Kind, -0.5f, 0.25f, false);
		}
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		bool lighting = gfxRenderState::GetLighting();
		gfxRenderState::SetLighting(false);
		for (int i = 0; i < 2; i++) {
			Vector3 start;
			start = car->GetSim()->GetInst()->Matrix.d;
			Vector3 offset;
			offset.x = LocalRandom.frand(2.0f);
			offset.y = LocalRandom.frand();
			offset.z = LocalRandom.frand(2.0f);
			offset.Scale(3.0f);
			Vector4 head(0.25f, 0.25f, 0.95f, 0.5f);
			Vector4 tail(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4 color = PowerUpGfx[Kind]->m_glowColor;
			head = color;
			head.w *= 0.5f;
			tail = head;
			tail.w = 0.0f;
			DrawLightning(start, start + offset, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 3, Vector3(0.0f, 0.0f, 0.0f), 0.0f, true, 1.0f);
		}
		gfxRenderState::SetLighting(lighting);
	}
}

// 0x004DF9D0
void mcPowerUp::DrawEnd(mcCar *car, const Vector3 *position, float fade)
{
	if (DrawIcon) {
		if (!position) {
			DrawPowerUp(car->GetSim()->GetInst()->Matrix, Kind, -0.5f, fade * 0.25f, false);
		} else {
			Matrix34 matrix;
			matrix.Identity();
			matrix.d = *position;
			DrawPowerUp(matrix, Kind, -0.5f, fade * 0.25f, false);
		}
	}
}

// 0x004DFAA0
void mcPowerUp::FileIO(datParser &parser)
{
	parser.AddValue("ActiveTime", &ActiveTime);
	parser.AddValue("ActivateOnBump", &ActivateOnBump);
	parser.AddValue("Shootable", &Shootable);
	parser.AddValue("ShootTime", &ShootTime);
	parser.AddValue("ShootRange", &ShootRange);
	parser.AddValue("DrawIcon", &DrawIcon);
}

// 0x004DFB40
mcPowerUpNitro::mcPowerUpNitro() : mcPowerUp("+1 Nitro")
{
	Kind = mcPowerUpMgr::NITRO;
	Unknown09 = true;
}

// 0x004DFB70
void mcPowerUpNitro::Taken(mcCar *car)
{
	carNitro *nitro = car->GetSim()->Nitro;
	if (nitro)
		nitro->Charges++;
	car->Pickups->Powerup = mcCarPickups::NoPowerup;
}

// 0x004DFBA0
mcPowerUpIce::mcPowerUpIce() : mcPowerUp("Ice")
{
	Kind = mcPowerUpMgr::ICE;
	Shootable = true;
}

// 0x004DFBD0
bool mcPowerUpIce::Activate(mcCar *car, int)
{
	car->GetSim()->InputFlags = vehCarSim::INPUT_GROUND_EFFECT;
	return true;
}

// 0x004DFBF0
void mcPowerUpIce::Deactivate(mcCar *car)
{
	car->GetSim()->InputFlags = 0;
}

// 0x004DFC10
mcPowerUpReverseSteer::mcPowerUpReverseSteer() : mcPowerUp("Reverse Steering")
{
	Kind = mcPowerUpMgr::REVERSE_STEER;
	Shootable = true;
}

// 0x004DFC40
bool mcPowerUpReverseSteer::Activate(mcCar *car, int)
{
	car->GetSim()->InputFlags = vehCarSim::INPUT_SWAP_STEERING;
	return true;
}

// LINK merged this with the one of mcPowerUpIce.
// 0x004DFBF0
void mcPowerUpReverseSteer::Deactivate(mcCar *car)
{
	car->GetSim()->InputFlags = 0;
}

// 0x004DFC60
mcPowerUpSwapPosition::mcPowerUpSwapPosition() : mcPowerUp("Swap Position")
{
	Kind = mcPowerUpMgr::SWAP_POSITION;
}

// 0x004DFC80
mcPowerUpStealth::mcPowerUpStealth() : mcPowerUp("Stealth")
{
	Kind = mcPowerUpMgr::STEALTH;
}

// The car comes back in the last second.
// 0x004DFCA0
void mcPowerUpStealth::Update(mcCar *car)
{
	mcCarModel *model = car->GetModel();
	if (model) {
		float time = car->Pickups->Time;
		if (time < 1.0f) {
			if (LocalRandom.frand() < time)
				model->UnknownA161 = true;
			else
				model->UnknownA161 = false;
		}
	}
}

// 0x004DFD20
bool mcPowerUpStealth::Activate(mcCar *car, int)
{
	mcCarModel *model = car->GetModel();
	if (model) {
		model->Unknown965C = false;
		model->UnknownA161 = true;
	}
	car->Pickups->IncludeFlags = car->Archetype->IncludeFlags;
	car->Archetype->IncludeFlags = 0x10001;
	return true;
}

// 0x004DFD60
void mcPowerUpStealth::Deactivate(mcCar *car)
{
	mcCarModel *model = car->GetModel();
	if (model) {
		model->Unknown965C = true;
		model->UnknownA161 = false;
	}
	car->Archetype->IncludeFlags = car->Pickups->IncludeFlags;
}

// 0x004DFD90
mcPowerUpDisruptor::mcPowerUpDisruptor() : mcPowerUp("Disruptor")
{
	Kind = mcPowerUpMgr::DISRUPTOR;
	Shootable = true;
}

// 0x004DFDC0
bool mcPowerUpDisruptor::Activate(mcCar *car, int)
{
	if (!car->IsOpponent) {
		int view = CurrentRace.Players[car->Player].Unknown20;
		if (view >= 0)
			mcTurboBlur::Instance->Unknown24 |= 1 << view;
	}
	return true;
}

// 0x004DFDF0
void mcPowerUpDisruptor::Deactivate(mcCar *car)
{
	if (!car->IsOpponent) {
		int view = CurrentRace.Players[car->Player].Unknown20;
		if (view >= 0)
			mcTurboBlur::Instance->Unknown24 &= ~(1 << view);
	}
}

// 0x004DFE30
void mcPowerUpDisruptor::Draw(mcCar *car, const Vector3 *position)
{
	mcPowerUp::Draw(car, position);
}

gfxModel *ShieldModel;                            // 0x00699440, for the rings of the hits
gfxModel *SphereModel;                            // 0x00699444

// 0x004DFE40
mcPowerUpShield::mcPowerUpShield() : mcPowerUp("Shield")
{
	Kind = mcPowerUpMgr::SHIELD;
	if (!ShieldModel)
		ShieldModel = gfxGetModel("shield", 0, 0x112);
	if (!SphereModel)
		SphereModel = gfxGetModel("simplesphere", 0, 0x112);
	NextHit = 0;
	Flash = 0.1f;
}

// 0x004DFEF0
mcPowerUpShield::~mcPowerUpShield()
{
	if (ShieldModel) {
		gfxReleaseModel(ShieldModel);
		ShieldModel = 0;
	}
	if (SphereModel) {
		gfxReleaseModel(SphereModel);
		SphereModel = 0;
	}
}

// 0x004DFF40
void mcPowerUpShield::Update(mcCar *car)
{
	float hit = car->GetDamage()->LastImpulse * 0.0001f;
	if (hit > 1.0f)
		hit = 1.0f;
	Flash += hit;
	if (hit >= 0.9f) {
		Vector3 position = car->GetDamage()->LastPosition;
		TransformInOrder<231, 123, 123>(position, position, car->Matrix);
		Vector3 velocity = car->GetSim()->GetICS()->Velocity;
		velocity.Scale(0.0f);
		velocity.y += 5.0f;
		FUN_005052b0(100, position, velocity, Vector3(5.0f, 5.0f, 5.0f), Vector4(0.2f, 0.2f, 1.0f, 1.0f),
			Vector4(0.2f, 0.2f, 1.0f, 0.0f), 3.0f, -100000.0f, 0.25f);
	}
	if (hit > 0.1f && car->GetDamage()->LastImpulse > 0.0f && LastHitTime + 0.25f < datTimeManager::GetElapsedTime() &&
		Hits[NextHit].Time > Hits[NextHit].Duration) {
		Hits[NextHit].Time = 0.0f;
		Hits[NextHit].Position = car->GetDamage()->LastPosition;
		Hits[NextHit].Size = hit * 0.5f;
		Hits[NextHit].Duration = hit;
		NextHit++;
		if (NextHit >= MaxHits)
			NextHit = 0;
		LastHitTime = datTimeManager::GetElapsedTime();
	}
	if (Flash > 0.1f)
		Flash -= datTimeManager::GetSeconds();
	if (Flash > 1.0f)
		Flash = 1.0f;
	for (int i = 0; i < MaxHits; i++)
		Hits[i].Time += datTimeManager::GetSeconds();
}


// 0x004E0230
void mcPowerUpShield::Draw(mcCar *car, const Vector3 *position)
{
	float radius = car->Archetype->Bound->GetOverhang();
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetTexTransform(0, 3, true, gfxTexCoord0);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	Vector3 center = car->Archetype->Bound->GetWorldOffset(car->Matrix);
	Matrix34 world = car->Matrix;
	world.c.Scale(-1.0f);
	world.d = center;
	world.Scale(radius);
	float flash = Clamp(Flash, 0.0f, 1.0f);
	Vector4 color;
	color.x = flash * (0.6f - 0.25f) + 0.25f;
	color.y = flash * (0.6f - 0.25f) + 0.25f;
	color.z = flash * 0.0f + 1.0f;
	color.w = flash;
	gfxRenderState::SetColor(PackColor(color));
	gfxRenderState::SetWorld(world);
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	Vector3 eye(camera.x, camera.y, camera.z);
	float distance = eye.Dist(center);
	if (distance < radius)
		gfxRenderState::SetCull(gfxCullClockwise);
	else
		gfxRenderState::SetCull(gfxCullCounterClockwise);

	// First the alpha, then the color.
	gfxRenderState::SetColorWrite(false, true);
	Matrix44 texture;
	texture.Identity();
	texture.a.Scale(2.0f);
	texture.b.Scale(2.0f);
	texture.d.Scale(2.0f);
	texture.c.x = fmodf(datTimeManager::GetElapsedTime() * 0.25f, 1.0f);
	texture.c.y = 0.0f;
	gfxRenderState::SetTexMatrix(0, texture);
	if (SphereModel)
		SphereModel->Draw(SphereModel->Shaders, 1);
	gfxRenderState::SetCull(gfxCullNone);
	gfxRenderState::SetColorWrite(true, false);
	texture.Identity();
	texture.a.Scale(8.0f);
	texture.b.Scale(8.0f);
	texture.d.Scale(8.0f);
	texture.c.x = fmodf(datTimeManager::GetElapsedTime() * 2.0f, 1.0f);
	texture.c.y = texture.d.x;
	gfxRenderState::SetTexMatrix(0, texture);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	if (SphereModel)
		SphereModel->Draw(SphereModel->Shaders, 1);
	gfxRenderState::SetTexMatrix(0, M44_IDENTITY);

	for (int i = 0; i < MaxHits; i++) {
		if (Hits[i].Time < Hits[i].Duration) {
			Vector3 point;
			TransformInOrder<231, 132, 132>(point, Hits[i].Position, car->Matrix);
			Vector3 hit = point;
			world.Identity();
			world.d = center;
			world.LookAt(hit);
			Matrix44 ring;
			ring.Identity();
			float age = 1.0f / (Hits[i].Time / Hits[i].Duration);
			float size = 1.0f / Hits[i].Size;
			float scale = age * size;
			ring.a.Scale(scale);
			ring.b.Scale(scale);
			gfxRenderState::SetTexMatrix(0, ring);
			world.Scale(radius);
			unsigned char fade = (unsigned char)((1.0f - Hits[i].Time / Hits[i].Duration) * 255.0f);
			gfxRenderState::SetColor(PackColor(fade, fade, fade, 255));
			gfxRenderState::SetWorld(world);
			if (ShieldModel)
				ShieldModel->Draw(ShieldModel->Shaders, 1);
			ring.Identity();
			gfxRenderState::SetTexMatrix(0, ring);
		}
	}
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexTransform(0, 0, false, gfxTexCoord0);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetColor(0);
}

// 0x004E08E0
bool mcPowerUpShield::Activate(mcCar *car, int)
{
	mcCarDamage *damage = car->GetDamage();
	if (damage)
		damage->DamageScale = 0.0f;
	Flash = 1.0f;
	return true;
}

// 0x004E0910
void mcPowerUpShield::Deactivate(mcCar *car)
{
	mcCarDamage *damage = car->GetDamage();
	if (damage)
		damage->DamageScale = 1.0f;
}

// 0x004E0930
mcPowerUpQuadDamage::mcPowerUpQuadDamage() : mcPowerUp("Quad Damage")
{
	Kind = mcPowerUpMgr::QUAD_DAMAGE;
}

// 0x004E0950
bool mcPowerUpQuadDamage::Activate(mcCar *car, int)
{
	mcCarDamage *damage = car->GetDamage();
	if (damage)
		damage->Unknown50 = 16.0f;
	return true;
}

// 0x004E0970
void mcPowerUpQuadDamage::Deactivate(mcCar *car)
{
	mcCarDamage *damage = car->GetDamage();
	if (damage)
		damage->Unknown50 = 1.0f;
}

// 0x004E0990
mcPowerUpBouncy::mcPowerUpBouncy() : mcPowerUp("Bouncy")
{
	Kind = mcPowerUpMgr::BOUNCY;
	Shootable = true;
}

// 0x004E09C0
bool mcPowerUpBouncy::Activate(mcCar *car, int)
{
	mcCarPickups *pickups = car->Pickups;
	vehCarSim *sim = car->GetSim();
	pickups->FrontDampCoef = sim->WheelFrontLeft->GetSuspensionDampCoef();
	pickups->BackDampCoef = sim->WheelBackLeft->GetSuspensionDampCoef();
	sim->WheelFrontLeft->SuspensionDampCoef = 0.01f;
	sim->WheelBackLeft->SuspensionDampCoef = 0.01f;
	if (sim->WheelFrontRight)
		sim->WheelFrontRight->SuspensionDampCoef = 0.01f;
	if (sim->WheelBackRight)
		sim->WheelBackRight->SuspensionDampCoef = 0.01f;
	return true;
}

// 0x004E0A30
void mcPowerUpBouncy::Deactivate(mcCar *car)
{
	mcCarPickups *pickups = car->Pickups;
	vehCarSim *sim = car->GetSim();
	float front = pickups->FrontDampCoef;
	float back = pickups->BackDampCoef;
	sim->WheelFrontLeft->SuspensionDampCoef = front;
	sim->WheelBackLeft->SuspensionDampCoef = back;
	if (sim->WheelFrontRight)
		sim->WheelFrontRight->SuspensionDampCoef = front;
	if (sim->WheelBackRight)
		sim->WheelBackRight->SuspensionDampCoef = back;
}

// 0x004E0A90
mcPowerUpGo::mcPowerUpGo() : mcPowerUp("Go")
{
	Kind = mcPowerUpMgr::GO;
	Shootable = true;
}

// 0x004E0AC0
bool mcPowerUpGo::Activate(mcCar *car, int)
{
	car->GetSim()->InputFlags = vehCarSim::INPUT_FULL_THROTTLE | vehCarSim::INPUT_NO_BRAKES;
	car->GetSim()->Nitro->Activate();
	return true;
}

// LINK merged this with the one of mcPowerUpIce.
// 0x004DFBF0
void mcPowerUpGo::Deactivate(mcCar *car)
{
	car->GetSim()->InputFlags = 0;
}

// 0x004E0AF0
mcPowerUpStop::mcPowerUpStop() : mcPowerUp("Stop")
{
	Kind = mcPowerUpMgr::STOP;
	Shootable = true;
}

// 0x004E0B20
bool mcPowerUpStop::Activate(mcCar *car, int)
{
	car->GetSim()->InputFlags = vehCarSim::INPUT_FULL_BRAKES;
	return true;
}

// LINK merged this with the one of mcPowerUpIce.
// 0x004DFBF0
void mcPowerUpStop::Deactivate(mcCar *car)
{
	car->GetSim()->InputFlags = 0;
}

// 0x004E0B40
mcPowerUpPulse::mcPowerUpPulse() : mcPowerUp("Pulse")
{
	Kind = mcPowerUpMgr::PULSE;
	MinForceRadius = 30.0f;
	ForceCoef = 125000.0f;
	MinRadius = 20.0f;
	MaxRadius = 30.0f;
	Height = 0.05f;
}

// 0x004E0B80
bool mcPowerUpPulse::Activate(mcCar *car, int)
{
	Vector3 position = car->Matrix.d;
	position.y += Height;
	mcForceField *field = mcForceFieldManager::Get()->GetActiveForceField(position, false, ForceCoef, MinForceRadius, MinRadius,
		MaxRadius);
	car->Pickups->ForceField = field;
	if (field)
		field->Flags = car->Flags;
	Explosion = FUN_00508dd0(car->Matrix, 0.4f, 4.0f, 0.0f, mcExplosion::SPHERE);
	return true;
}

// 0x004E0C00
void mcPowerUpPulse::Update(mcCar *car)
{
	mcForceField *field = car->Pickups->ForceField;
	if (field) {
		Vector3 position = car->Matrix.d;
		position.y += Height;
		field->SetPosition(position);
	}
	if (Explosion)
		Explosion->Matrix = car->Matrix;
}

// 0x004E0C90
mcPowerUpDecoy::mcPowerUpDecoy() : mcPowerUp("Decoy")
{
	Kind = mcPowerUpMgr::DECOY;
}

// 0x004E0CB0
mcPowerUpGuns::mcPowerUpGuns() : mcPowerUp("Guns")
{
	Kind = mcPowerUpMgr::GUNS;
	Shootable = true;
}

// 0x004E0CE0
bool mcPowerUpGuns::StartShooting(mcCar *car, bool backwards)
{
	car->Pickups->ShootsBackwards = backwards ? 1 : 0;
	if (car->GetModel())
		car->GetModel()->FireGuns(backwards);
	return true;
}

// 0x004E0D10
void mcPowerUpGuns::UpdateShooting(mcCar *car)
{
	if (car->GetModel())
		car->GetModel()->FireGuns(car->Pickups->ShootsBackwards != 0);
}

// 0x004E0D40
mcPowerUpMissile::mcPowerUpMissile() : mcPowerUp("Missile")
{
	Kind = mcPowerUpMgr::MISSILE;
	Shootable = true;
}

// 0x004E0D70
bool mcPowerUpMissile::StartShooting(mcCar *car, bool backwards)
{
	if (car->GetModel())
		car->GetModel()->FireMissile(backwards);
	return true;
}

// 0x004E0D90
void mcPowerUp::UpdateShooting(mcCar *car)
{
	mcCarPickups *pickups = car->Pickups;
	if (pickups) {
		if (pickups->Target) {
			float time = pickups->TargetTime + datTimeManager::GetSeconds();
			if (time > 0.25f)
				Shoot(car, pickups->Target, Kind);
			pickups->TargetTime = time;
		} else {
			mcCar *target = pickups->FindTarget(ShootRange, Unknown1C);
			if (target) {
				pickups->Target = target;
				pickups->TargetTime = 0.0f;
			}
		}
	}
}


// 0x004E0E00
void mcPowerUp::DrawBolt(const Matrix34 &matrix, const Vector3 &position, float time, bool hit)
{
	time *= 0.5f;
	Vector4 head(0.85f, 0.85f, 0.95f, 1.0f);
	Vector4 tail(0.25f, 0.25f, 0.95f, 0.0f);
	Vector4 color = PowerUpGfx[Kind]->m_glowColor;
	head.x = (1.0f - color.x) * 0.5f + color.x;
	head.y = (1.0f - color.y) * 0.5f + color.y;
	head.z = (1.0f - color.z) * 0.5f + color.z;
	head.w = (1.0f - color.w) * 0.5f + color.w;
	tail = head;
	tail.w = 0.0f;
	Vector3 bias = matrix.a * 2.0f;
	DrawLightning(matrix.d, position, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 4, bias, time, false, 2.0f);
	static Vector3 points[4];                            // the last stays 0
	int i;
	if (hit) {
		for (i = 0; i < 3; i++) {
			Matrix34 rotation;
			rotation.MakeRotate(matrix.c, LocalRandom.frand() * 3.14f);
			rotation.d.Zero();                               // not set in the original
			TransformInOrder<132, 132, 132>(points[i], matrix.a, rotation);
			points[i].Scale(LocalRandom.frand() * 5.0f);
		}
	}
	float pointTime = (time - 0.075f) * 2.0f;
	for (i = 0; i < 4; i++) {
		DrawLightning(position, points[i] + position, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 3, Vector3(0.0f, 0.0f, 0.0f), pointTime, true, 1.0f);
	}
}


// 0x004E1170
void mcPowerUp::DrawShooting(mcCar *car, bool backwards)
{
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	Vector4 head(0.25f, 0.25f, 0.95f, 0.25f);
	Vector4 tail(0.0f, 0.0f, 0.0f, 0.0f);
	Vector4 color = PowerUpGfx[Kind]->m_glowColor;
	head = color;
	head.w *= 0.25f;
	tail = head;
	tail.w = 0.0f;
	Vector3 start(0.0f, 0.5f, -1.0f);
	car->Matrix.Transform(start);
	mcCarPickups *pickups = car->Pickups;
	if (pickups->Target) {
		Matrix34 matrix = car->Matrix;
		matrix.d.y += 0.5f;
		matrix.d.Subtract(matrix.c);
		Vector3 target(0.0f, 0.5f, 0.0f);
		TransformInOrder<231, 123, 123>(target, target, pickups->Target->Matrix);
		DrawBolt(matrix, target, pickups->GetTargetTime(), true);
	} else {
		float range = ShootRange;
		if (!backwards)
			range = -ShootRange;
		Vector3 end(0.0f, 0.5f, range);
		TransformInOrder<231, 123, 123>(end, end, car->Matrix);
		Vector3 bias = end;
		TransformInOrder<231, 123, 123>(bias, bias, car->Matrix);
		bias.Normalize();
		gfxRenderState::SetZTestEnable(true);
		bool lighting = gfxRenderState::GetLighting();
		bool zWrite = gfxRenderState::GetZWriteEnable();
		gfxRenderState::SetColor(0);
		gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetLighting(false);
		DrawLightning(start, end, M34_IDENTITY, head, tail, 5, LocalRandom.irand(), 3, bias, 0.0f, true, 1.0f);
		gfxRenderState::SetCull(gfxCullClockwise);
		gfxRenderState::SetLighting(lighting);
		gfxRenderState::SetZWriteEnable(zWrite);
	}
}

// With the second in the list of racers.
// 0x004E14C0
void mcPowerUpSwapPosition::Deactivate(mcCar *car)
{
	mcCar *other = RACERS->Racers[1]->GetCar();
	phInertialCS *otherICS = other->GetSim()->GetICS();
	Matrix34 matrix = otherICS->Matrix;
	Vector3 velocity = otherICS->Velocity;
	Vector3 angVelocity = otherICS->AngVelocity;
	phInertialCS *ics = car->GetSim()->GetICS();
	otherICS->Matrix = ics->Matrix;
	otherICS->SetVelocity(ics->Velocity);
	otherICS->SetAngVelocity(ics->AngVelocity);
	ics->Matrix = matrix;
	ics->SetVelocity(velocity);
	ics->SetAngVelocity(angVelocity);
	mcHandOfGod *handOfGod = PLAYERMGR->GetPlayer(car->Player)->HandOfGod;
	if (handOfGod && !car->IsOpponent)
		handOfGod->Unknown5C3560();
	mcPlayer *player = PLAYERMGR->GetPlayer(other->Player);
	if (!other->IsOpponent)
		player->HandOfGod->Unknown5C3560();
}
