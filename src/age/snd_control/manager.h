// The class name is that of the community's symbol list; the file name and the members' names are ours.
// The constructor (0x005D39D0) is in docs/wip/manager.cpp.
#ifndef SND_CONTROL_MANAGER_H
#define SND_CONTROL_MANAGER_H

#include "data/base.h"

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

	static void UpdateInstance();

	bool IsEnabled() const { return Enabled; }

	static sndManager *Instance;

private:
	bool Enabled;                        // +0x04, there is a working driver
	bool Archive;                        // +0x05, the streams are in one file
};

#endif
