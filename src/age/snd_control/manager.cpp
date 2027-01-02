#include "snd_control/manager.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "snd_control/volumegroup.h"
#include "agesnd/system.h"

#include <string.h>
#include "snd_control/control3d.h"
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

// 0x005D3900
sndManager::~sndManager()
{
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
}

