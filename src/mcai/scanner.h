// The names are ours. The code is at 0x004BA550 to 0x004BA6EF, after that of pathfind.cpp.
#ifndef MCAI_SCANNER_H
#define MCAI_SCANNER_H

#include "vector/vector3.h"

class Matrix34;

// Looks for other cars: a circle that goes round the car.
class aiScanner {
public:
	aiScanner();                                         // 0x004BA550
	~aiScanner();                                        // empty, merged by LINK with others at 0x005C3560

	void Reset();                                        // 0x004BA580, merged with vehStuck::Reset
	void Update(const Matrix34 &matrix, const Vector3 &position);	// 0x004BA590
	void Update(const Matrix34 &matrix);                 // 0x004BA6D0
	bool IsInside(const Vector3 &position) const;        // 0x004BA690

	float Offset;                                        // +0x00, of the circle from the car
	float Radius;                                        // +0x04
	float TurnSpeed;                                     // +0x08
	float Angle;                                         // +0x0C
	int Count;                                           // +0x10, the updates so far
	Vector3 Position;                                    // +0x14
};

#endif
