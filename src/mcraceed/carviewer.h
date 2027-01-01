// Names are ours, except the file name.
#ifndef MCRACEED_CARVIEWER_H
#define MCRACEED_CARVIEWER_H

#include "data/base.h"
#include "vector/vector3.h"

// Shows the car of the first player alone, to turn it with the keyboard.
class mcCarViewer : public datBase {
public:
	mcCarViewer();
	~mcCarViewer();

	static mcCarViewer *Create();
	static void Destroy();
	static mcCarViewer *Get();

	void Init();
	void Update();
	void Draw();

private:
	Vector3 CarPosition;                                 // +0x04
	Vector3 CameraPosition;                              // +0x10
	Vector3 Angles;                                      // +0x1C, of the car, in degrees
	bool Turning;                                        // +0x28, the car turns by itself

	static mcCarViewer *Instance;                        // 0x00695760
};

#endif
