// The places where two rails become one. All names are ours, and so are the names of the files.
#ifndef MCAI_RAILMERGE_H
#define MCAI_RAILMERGE_H

#include "atl/array.h"
#include "atl/map.h"

class aiAmbientVehicle;
struct aiRail;

// Two rails that end at the same node.
class aiMerge {
public:
	enum { NumRails = 2 };

	aiMerge() { aiMerge::Reset(); }

	virtual void Reset();                                // 0x004F8CA0
	virtual bool AddRail(aiRail *rail);                  // 0x004F8CB0, false if there are two already

	int GetNumRails() const { return (Rails[1] != 0) + (Rails[0] != 0); }

	void SetRails(const aiMerge &merge)
	{
		for (unsigned char i = 0; i < NumRails; i++)
			Rails[i] = merge.Rails[i];
	}

	aiRail *Rails[NumRails];                             // +0x04
};

// Who comes first on each of the rails, and who has to wait.
class aiMergeNode : public aiMerge {
public:
	enum { NoRail = 0xff };
	enum { STATE_FREE, STATE_FOLLOW, STATE_FIRST, STATE_BLOCKED };	// guesses

	aiMergeNode() { aiMergeNode::Reset(); }

	virtual void Reset();                                // 0x004F8DC0

	void SetFirst(unsigned char rail, aiAmbientVehicle *vehicle);
	void Enter(aiAmbientVehicle *vehicle, unsigned char &rail);	// 0x004F8DD0
	void Leave(aiAmbientVehicle *vehicle);               // 0x004F8E20
	int GetState(aiAmbientVehicle *vehicle, aiAmbientVehicle *&other);	// 0x004F8E40, and the one to look out for

	unsigned char GetNumVehicles() const { return (Vehicles[1] != 0) + (Vehicles[0] != 0); }

	aiAmbientVehicle *Vehicles[NumRails];                // +0x0C, the first one of each rail
};

class aiMergeMgr {
public:
	aiMergeMgr();                                        // 0x004F6490
	virtual ~aiMergeMgr();                               // 0x004F64C0

	void Init();                                         // 0x004F66C0
	void Reset();                                        // empty
	aiMergeNode *Enter(aiAmbientVehicle *vehicle, unsigned char &rail);	// 0x004F6210, 0 if its rail does not end in one
	void Leave(aiAmbientVehicle *vehicle);               // 0x004F6050

private:
	void FindMerges(atArray<aiMerge> &merges, int &count);
	void CreateNodes(atArray<aiMerge> &merges, int count);
	void CreateMap();

	atArray<aiMergeNode> Nodes;                          // +0x04
	atMap<const void *, int> NodeOfRail;                 // +0x0C, the key is an aiRail
};

#endif
