// The class name mcTrainBuilder, LoadTrain and LoadTrainTypes are in the messages of the exe; the other names are ours, and so is the name
// of the file.
#ifndef MCAI_TRAINBUILDER_H
#define MCAI_TRAINBUILDER_H

#include "atl/array.h"
#include "mcai/traincontroller.h"
#include "mcai/traintype.h"

class datBaseTokenizer;
class mcTrain;

// Has the kinds of carriages and the tracks of a city, and makes the trains from the lines of a file.
class mcTrainBuilder {
public:
	mcTrainBuilder();                                    // 0x004F8480
	virtual ~mcTrainBuilder();                           // 0x004F85D0

	bool Init(const char *city);                         // 0x004F8640
	void Shutdown();                                     // 0x004F84B0
	bool LoadTrain(mcTrain *train, datBaseTokenizer &tokenizer);	// 0x004F8170

private:
	void LoadProperties(mcTrain *train, datBaseTokenizer &tokenizer);	// 0x004F7B60
	void LoadSegments(mcTrain *train, datBaseTokenizer &tokenizer);	// 0x004F7F70
	bool LoadTrainTypes(const char *city);               // 0x004F82C0
	void FreeTrainTypes();                               // 0x004F7D90
	mcTrainType *FindTrainType(const char *name);        // 0x004F7E00, 0 without one
	mcTrainTrack *GetTrack(int index);                   // 0x004F7E80
	bool FindTracks();                                   // 0x004F84D0
	bool IsTrackStart(const aiRail *rail);               // 0x004F7C20

	mcTrain *Train;                                      // +0x04, the one that was loaded last
	atArray<mcTrainType> Types;                          // +0x08
	atArray<mcTrainTrack> Tracks;                        // +0x10
};

#endif
