#ifndef VEHICLE_DRIVER_H
#define VEHICLE_DRIVER_H

#include "data/fileio.h"
#include "vector/matrix34.h"

class phImpact;
class phInertialCS;
class phInst;
class vehSim;

// The driver on the seat, whose body follows the movements of the car. The class name is from the exe, and so are the names of the
// settings (FileIO). The other names are ours.
class vehDriver : public parFileIO {
public:
	enum { FLAG_ACTIVE = 1 };

	vehDriver();
	~vehDriver();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/vehicle"; }
	virtual const char *GetClassName() { return "vehDriver"; }
	virtual void Reset();
	virtual void Update();
	virtual void Virtual28(int) {}
	virtual void Virtual2C(const Vector3 *) {}	// of a bike that falls over: the impulse of the blow, or 0
	virtual bool Virtual30(phImpact *, phInst *) { return false; }	// a collision

	void Init(vehSim *carSim, const char *name);

	phInertialCS *InertialCS;
	const Matrix34 *BodyMatrix;
	Matrix34 DriverPivot; // in the space of the car. The rows b and c lean the driver.
	Matrix34 DriverMatrix;
	int Flags;
	Vector3 Pose;         // how far the driver is lifted, slides and leans
	Vector3 Velocity;     // of the seat
	Vector3 Acceleration;
	float Filter;         // how much of the new pose is taken over in a frame
	float LiftVel;
	float LiftAcc;
	float LiftMin;
	float LiftMax;
	float SlideVel;
	float SlideAcc;
	float SlideMin;
	float SlideMax;
	float LeanVel;
	float LeanAcc;
	float LeanMin;
	float LeanMax;
	float InvBoundZ;      // from the bound of the driver
	float InvBoundY;
};

#endif
