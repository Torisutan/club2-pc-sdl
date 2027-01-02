#ifndef VEHICLE_WHEEL_H
#define VEHICLE_WHEEL_H

#include "data/base.h"
#include "ph/intersection.h"
#include "vector/matrix34.h"

class datParser;
class lvlMaterial;
class phInertialCS;
class vehSim;

// Method names: Midtown Madness 2 linker map. The names of the settings are the ones FileIO reads. The other members are
// named by us; vehWheel in OpenMM2, code/midtown2/veh/vehwheel.h (GPL-3.0), has most of them in the same order.
// Lat, Vert and Long are the directions of the axes of a matrix: a, b and c.
class vehWheel : public datBase {
public:
	vehWheel();
	~vehWheel();

	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser);

	void Init(vehSim *carSim, const char *baseName, const char *name, phInertialCS *inertialCS);
	void ComputeConstants();
	void SetNormalLoad(float load);
	void SetInputs(float steering, float brakes, float handbrake);
	void BrakeWithFriction(float scale);
	void PlaceProbe();
	void CopyVars(const vehWheel *wheel);
	void ComputeDwtdw(float torque, float *slope, float *limit, float *slipSlope);
	float GetVisualDispVert();
	float GetSuspensionDampCoef() const { return SuspensionDampCoef; }	// our name

	vehSim *CarSim;
	phInertialCS *InertialCS;
	Matrix34 WheelMatrix;
	float TireDispLimitLat;
	float TireDispLimitLong;
	float TireDampCoefLat;
	float TireDampCoefLong;
	float TireDragCoefLat;
	float TireDragCoefLong;
	float SteeringLimit;
	float CamberLimit;
	float WobbleLimit;
	float AxleLimit;
	float BrakeCoef;
	float HandbrakeCoef;
	float SteeringOffset;
	float HeightOffset;
	float SuspensionLimit;
	float SuspensionExtent;
	float SuspensionClamp;
	float SuspensionFactor;
	float SuspensionDampCoef;

	phSegment Probe; // from above the wheel to below it, tested against the level
	phIntersection Contact;
	bool Hit;
	float LatVelocity; // of the contact point over the ground
	float LongVelocity;
	float VertVelocity;
	float SlipVelocity; // LongVelocity with the rotation of the wheel
	Matrix34 ContactMatrix;

	Vector3 Center;
	float InnerOffset; // from Center to the middle of the wheel
	float Radius;
	float Width;
	float NormalLoad;

	float Bump; // Bump to GroundWidth come from the material of the ground
	float GroundDrag;
	float GroundFriction;
	float GroundDepth;
	float GroundHeight;
	float GroundWidth;
	float BumpDistance;

	float Rotation;
	float BrakeTorque;
	float MaxBrakeTorque;
	float MaxHandbrakeTorque;
	float SteeringAngle;

	float SuspensionDisp;
	float SuspensionForce;
	float SuspensionRate;
	float PushRate;
	float SuspensionSpring;
	float SuspensionStiffening;
	float SuspensionDamp;
	float Unknown17C;
	float CamberAngle;

	float Slip; // over 0.5 the tire slides
	float GroundEffect; // 0: the friction of the ground does not matter
	bool ProbeInnerSide;
	bool Sliding;
	bool OnGround;
	bool BottomedOut;

	float TireDispLat;
	float TireDispLong;
	float TireForceLat;
	float TireForceLong;
	float RollingTorque;
	float AngVelocity;
	float SlipLat;
	float SlipLong;

	float TireSpringLong;
	float TireDampLong;
	float OptimumSlipPercent;
	float StaticFric;
	float SlidingFric;
	float TireSpringLat;
	float TireDampLat;
	float InvOptimumSlip2;
	const lvlMaterial *Material;

private:
	void CalcSuspensionForce(float disp, bool hit, float cosAngle, float bumpRate);
	float ComputeFriction(float slip, float *slipFraction);
	float GetBumpDisplacement(float distance);
	void ComputeSlip(float *slip, float velocity, float speed);
	float ComputeSuspensionDisp(float distance, float cosAngle);
	void MoveTire(float *disp, float limit, float move, float relax, float *slide, bool *sticking);

	static float WeatherFriction;
};

#endif
