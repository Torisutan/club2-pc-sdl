// All names are ours, and so is the file name.
#ifndef MCGAME_MCPICKUPLOADER_H
#define MCGAME_MCPICKUPLOADER_H

#include "atl/array.h"
#include "mcgame/mcpickup.h"

class datBaseTokenizer;
struct mcCheckpoint;

// Fills the array of mcPickUpManager.
class mcPickUpLoader {
public:
	bool Load(datBaseTokenizer &tokenizer, atArray<mcPickUp> &pickups);	// 0x0052A680
	// Up to five in a row across each checkpoint.
	bool PlaceAtCheckpoints(int count, mcCheckpoint *checkpoints, atArray<mcPickUp> &pickups);	// 0x0052A700

private:
	enum { MaxInRow = 5 };

	void Start(atArray<mcPickUp> &pickups, int count);   // 0x0052A650
	void ReadPlace(mcPickUp &pickup, datBaseTokenizer &tokenizer);	// 0x0052A220
	void ReadPowerUps(mcPickUp &pickup, datBaseTokenizer &tokenizer);	// 0x0052A350
	bool Read(mcPickUp &pickup, datBaseTokenizer &tokenizer, bool skipPowerUps);	// 0x0052A4B0, false if it is not needed

	atArray<mcPickUp> *PickUps;

	static const float Offsets[MaxInRow][MaxInRow];      // 0x0064A790
	static const float FreeOffsets[MaxInRow][MaxInRow][2];	// 0x0064A7F8
};

#endif
