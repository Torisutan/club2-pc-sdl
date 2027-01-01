#include "damage.h"


// 0x005759C0
vehDamage::vehDamage()
{
	Enabled = true;
}

// 0x005759E0
vehDamage::~vehDamage()
{
}

// 0x005759F0
void vehDamage::Reset()
{
	Enabled = true;
}

// LINK merged this with vehChassis::Init.
// 0x00569AB0
void vehDamage::Init(const char *name)
{
	SetName(name);
	Unknown08 |= 1;
	parFileIO::Load();
}
