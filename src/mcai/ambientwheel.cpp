// All names are ours, and so is the name of the file.
#include "mcai/ambientvehicle.h"
#include "data/timemgr.h"
#include "ph/intersection.h"
#include "vector/sumorder.h"



// An inline function of ph/collider.h in the original: this is its first copy that was not expanded.
// 0x004F8680
void phInertialCS::ApplyForce(const Vector3 &force, const Vector3 &position, bool turn)
{
	Force.Add(force);
	if (turn == true) {
		Vector3 torque;
		torque.Subtract(position, Matrix.d);
		torque.Cross(force);
		Torque.Add(torque);
	}
}

// 0x004F8730
aiAmbientWheel::aiAmbientWheel()
{
	InertialCS = 0;
	Vehicle = 0;
	Compression = 0.0f;
	Stretch = 0.0f;
	IsSkidding = false;
	IsUnused = false;
}

// 0x004F8750
void aiAmbientWheel::Init(phInertialCS *inertialCS, aiAmbientVehicle *vehicle)
{
	InertialCS = inertialCS;
	Vehicle = vehicle;
	Compression = 0.0f;
	Stretch = 0.0f;
	IsSkidding = false;
	IsUnused = false;
}

// 0x004F8770
void aiAmbientWheel::Update(const phIntersection &hit, const Vector3 &start, bool steers, bool trailer)
{
	const Matrix34 &matrix = !trailer ? Vehicle->Matrix : Vehicle->Trailer->Inst.Matrix;
	const aiAmbientVehicleType *type = Vehicle->Type;
	if (hit.Inst) {
		const Vector3 &position = hit.Position;
		// The speed of the road under the tire, without that of the turning wheel.
		Vector3 slip;
		InertialCS->GetLocalVelocity(position, slip, 0);
		if (steers) {
			Vector3 direction;
			Vehicle->GetWheelDirection(direction);
			Transform3x3InOrder<231, 123, 123>(direction, direction, matrix);
			Vector3 rolling;
			rolling.Scale(direction, slip.Dot(direction));
			slip.Subtract(rolling);
		} else {
			Vector3 rolling;
			rolling.Scale(matrix.c, Vehicle->Speed);
			slip.Add(rolling);
		}
		const Vector3 &normal = hit.Normal;
		slip.Cross(normal);
		slip.Cross(normal);

		float lastCompression = Compression;
		Vector3 offset;
		offset.Subtract(position, start);
		Compression = offset.Dot(matrix.b);
		float speed = (Compression - lastCompression) * datTimeManager::GetInvSeconds();
		if (lastCompression == 0.0f)
			speed = 0.0f;
		Vector3 force;
		force = normal;
		force.Scale(matrix.b.Dot(normal) * (type->SuspensionSpring * Compression + type->SuspensionDamper * speed));
		force.y += Vehicle->GetWheelWeight(trailer);
		InertialCS->ApplyForce(force, position, true);
		if (Compression > type->SuspensionTravel) {
			force = normal;
			force.Scale(Compression - type->SuspensionTravel);
			InertialCS->Push(force, Vector3(0.0f, 0.0f, 0.0f), -1);
		}

		float lastStretch = Stretch;
		Stretch = slip.Length() * datTimeManager::GetSeconds();
		if (Stretch > type->TireStretch) {
			Stretch = type->TireGrip * type->TireStretch;
			IsSkidding = true;
		} else if (Stretch < -type->TireStretch) {
			Stretch = -(type->TireGrip * type->TireStretch);
			IsSkidding = true;
		} else {
			IsSkidding = false;
		}
		force.Normalize(slip);
		float stretchSpeed = (Stretch - lastStretch) * datTimeManager::GetInvSeconds();
		force.Scale(type->TireSpring * Stretch - stretchSpeed * type->TireDamper);
		InertialCS->ApplyForce(force, position, true);
	} else {
		if (Compression > 0.0f)
			Compression -= datTimeManager::GetSeconds() * matrix.b.y;
		IsSkidding = false;
	}

	if (Compression > type->SuspensionTravel)
		Compression = type->SuspensionTravel;
	else if (Compression < -type->SuspensionTravel)
		Compression = -type->SuspensionTravel;
}

