// The class name is that of the community's symbol list; the file name and the members' names are ours.
// The constructor (0x005D39D0) is in docs/wip/manager.cpp.
#ifndef SND_CONTROL_MANAGER_H
#define SND_CONTROL_MANAGER_H

#include "data/base.h"
#include "atl/array.h"
#include "atl/string.h"

// The sound library as a whole. The game derives its own manager from it.
class sndManager : public datBase {
public:
	sndManager(bool enabled, bool archive, int memory);	// the game passes 0x60000
	~sndManager();

	virtual void Pause();
	virtual void Resume();
	virtual void StopAll();
	virtual void Update();

	void SetOutputMode(int mode);
	int FindDevice(int type, const char *name);	// type is always 0. Returns -1 if there is none
	const char *GetDeviceName(int type, int index);
	bool SetDevice(int type, int index);
	bool SetDevice(int type, const char *name);

	static void UpdateInstance();

	bool IsEnabled() const { return Enabled; }

	static sndManager *Instance;

private:
	bool Enabled;                        // +0x04, there is a working driver
	bool Archive;                        // +0x05, the streams are in one file
	atArray<atString> Devices;           // +0x08
	atArray<int> DeviceIds;              // +0x10, what the driver knows them by
};

#endif
