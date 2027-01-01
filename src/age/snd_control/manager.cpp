#include "snd_control/manager.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "snd_control/volumegroup.h"
#include "agesnd/sfx.h"
#include "agesnd/system.h"

#include <string.h>
#include "snd_control/control3d.h"
#include "agesnd/miles.h"
#include "agesnd/stream.h"
#include "data/args.h"
#include "data/asset.h"


sndManager *sndManager::Instance;

// 0x005D3700
void sndManager::UpdateInstance()
{
	Instance->Update();
}

// 0x005D3710
void sndManager::Update()
{
	sndControl::UpdateAll();
	if (Enabled)
		sndSystem::Update();
}

// 0x005D3730
void sndManager::Pause()
{
	sndVolumeGroup::PauseAll(true);
}

// 0x005D3740
void sndManager::Resume()
{
	sndVolumeGroup::PauseAll(false);
}

// 0x005D3750
void sndManager::StopAll()
{
	sndControl::StopAll();
}

// 0x005D3760
void sndManager::SetOutputMode(int mode)
{
	if (Enabled)
		sndSystem::SetOutputMode(mode);
}

// 0x005D37F0
int sndManager::FindDevice(int type, const char *name)
{
	if (type == 0) {
		for (int i = 0; i < Devices.GetCount(); i++) {
			if (stricmp(Devices[i], name) == 0)
				return i;
		}
	}
	return -1;
}

// 0x005D3850
const char *sndManager::GetDeviceName(int type, int index)
{
	if (type == 0 && Devices.GetCount() > index)
		return Devices[index];
	return 0;
}

// 0x005D3890
bool sndManager::SetDevice(int type, int index)
{
	if (type == 0 && DeviceIds.GetCount() > index) {
		int id = DeviceIds[index];
		if (id) {
			sndSfx::SetProvider(0, id);
			return true;
		}
	}
	return false;
}

// 0x005D38D0
bool sndManager::SetDevice(int type, const char *name)
{
	if (type == 0) {
		int index = FindDevice(0, name);
		if (index >= 0)
			return SetDevice(0, index);
	}
	return false;
}

// 0x005D3900
sndManager::~sndManager()
{
	Devices.Resize(0);
	DeviceIds.Resize(0);
	sndControl::DeleteDefaultGroup();
	sndControl::QuitClass();
	sndBankMgr::Destroy();
	sndVolumeGroup::Quit();
	if (Enabled)
		sndSystem::Quit();
	if (Enabled)
		sndSystem::StopAll();
}

// 0x005D39D0
sndManager::sndManager(bool enabled, bool archive, int memory)
{
	Enabled = enabled;
	Archive = archive;
	Instance = this;
	if (Enabled)
		sndSystem::Init(64, 4, 4, memory);
	if (!sndSystem::IsStarted())
		Enabled = false;
	sndVolumeGroup::Init();

	bool useArchive = false;
	char path[256];
	if (datArgParser::Get("audiopath")) {
		const char *argument = 0;
		datArgParser::Get("audiopath", 0, &argument);
		strcpy(path, argument);
	}
	else
		strcpy(path, datAssetManager::GetPath());
	const char *archiveName = 0;
	if (datArgParser::Get("archive", 0, &archiveName)) {
		path[0] = 0;
		useArchive = true;
	}
	else if (Archive)
		useArchive = true;
	if (Enabled)
		sndSystem::Reset();

	char streamPath[256];
	if (useArchive && Enabled) {
		strcpy(streamPath, path);
		strcat(streamPath, "streams_pc.dat");
		sndStream::SetZipFile(streamPath);
		streamPath[0] = 0;
	}
	else {
		strcpy(streamPath, path);
		strcat(streamPath, "AUDIO\\STREAMS\\");
	}
	char songPath[256];
	strcpy(songPath, path);
	strcat(songPath, "AUDIO\\DirectMusic\\PC\\");
	char bankPath[256];
	strcpy(bankPath, path);
	strcat(bankPath, "AUDIO\\WBANKS\\");
	sndBankMgr::Create(bankPath);
	sndControl::InitClass(64, 4, 4, streamPath, songPath);
	sndControl::CreateDefaultGroup();
	snd3DControl::HardwarePositional = sndSystem::Caps.Positional != 0;
	snd3DControl::HardwareDoppler = sndSystem::Caps.Doppler != 0;

	static HPROENUM next = HPROENUM_FIRST;
	HPROVIDER provider;
	char *name;
	while (AIL_enumerate_3D_providers(&next, &provider, &name)) {
		Devices.Append(atString(name));
		DeviceIds.Append(provider);
	}
}

