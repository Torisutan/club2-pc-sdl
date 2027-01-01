// The file name is trainmanager.cpp. mcTrainManager and LoadCityTrains are in its messages; the other names are ours.
#ifndef MCAI_TRAINMANAGER_H
#define MCAI_TRAINMANAGER_H

#include "atl/array.h"
#include "mcai/train.h"
#include "mcai/trainbuilder.h"

// All trains of the city.
class mcTrainManager {
public:
	mcTrainManager();                                    // 0x004E94B0
	virtual ~mcTrainManager();                           // 0x004E94E0

	static void Create();                                // 0x004E95C0
	static void Destroy();                               // 0x004E9240

	void LoadCityTrains(const char *city);               // 0x004E97C0
	void Update();                                       // 0x004E9290
	void Reset();                                        // 0x004E9340
	void Draw();                                         // 0x004E92C0

private:
	void Free();                                         // 0x004E92F0
	void Shutdown();                                     // 0x004E94A0

	atArray<mcTrain> Trains;                             // +0x04
	mcTrainBuilder Builder;                              // +0x0C
};

extern mcTrainManager *TRAINMGR;

#endif
