#include "manager.h"


vehManager *vehManager::Instance;

// 0x00574DB0
vehManager *vehManager::GetInstance()
{
	return Instance;
}

// 0x00574DC0
vehManager::~vehManager()
{
}

// 0x00574DD0
vehManager::vehManager()
{
}
