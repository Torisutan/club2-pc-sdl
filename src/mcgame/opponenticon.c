// #line gives an allocation its original line number, which the exe holds.
#include "mcgame/opponenticon.h"
#include "core/new.h"
#include "data/parser.h"
#include "core/output.h"


mcIconGlobal *ICONGLOBAL;

// 0x004D1570
void CreateOpponentIcon()
{
	if (!ICONGLOBAL) {
#line 26
		ICONGLOBAL = NEW mcIconGlobal;
	}
}

// 0x004D11F0
void DestroyOpponentIcon()
{
	if (ICONGLOBAL) {
		delete ICONGLOBAL;
		ICONGLOBAL = 0;
	}
}

// 0x004D11E0
mcOpponentIcon::mcOpponentIcon()
{
	m_iconHeight = 1.0f;
	m_iconScale = 1.0f;
	m_iconStartHeight = 1.0f;
}

// 0x005C3560
mcOpponentIcon::~mcOpponentIcon()
{
}

// 0x004D1210
void mcOpponentIcon::FileIO(datParser &parser)
{
	parser.AddValue("m_iconHeight", &m_iconHeight);
	parser.AddValue("m_iconScale", &m_iconScale);
	parser.AddValue("m_iconStartHeight", &m_iconStartHeight);
	ICONGLOBAL->Load();
}

// 0x004D1390
mcIconGlobal::mcIconGlobal()
{
	for (int i = 0; i < NumColors; i++) {
		m_laserStartColor[i].Set(0.15f, 0.95f, 0.9f, 0.75f);
		m_laserEndColor[i].Set(0.0f, 0.0f, 0.0f, 0.0f);
		m_iconColor[i].Set(0.15f, 0.95f, 0.9f, 1.0f);
	}
	m_laserStartColor[1].Set(1.0f, 0.0f, 0.0f, 0.75f);
	m_laserEndColor[1].Set(1.0f, 0.0f, 0.0f, 0.0f);
	m_iconColor[1].Set(0.95f, 0.1f, 0.2f, 1.0f);
	m_flagImmuneFlashRate = 40.0f;
	m_flagFlashRate = 5.06f;
	m_flagFlashColor.Set(0.628f, 0.109f, 0.628f, 1.0f);
	SetName("globalIconParams");
}

// 0x004D1270
mcIconGlobal::~mcIconGlobal()
{
}

// 0x004D1290
void mcIconGlobal::FileIO(datParser &parser)
{
	for (int i = 0; i < NumColors; i++) {
		char name[30];
		formatf(name, sizeof(name), "m_laserStartColor%d", i);
		parser.AddValue(name, &m_laserStartColor[i]);
		formatf(name, sizeof(name), "m_laserEndColor%d", i);
		parser.AddValue(name, &m_laserEndColor[i]);
		formatf(name, sizeof(name), "m_iconColor%d", i);
		parser.AddValue(name, &m_iconColor[i]);
	}
	parser.AddValue("m_flagFlashRate", &m_flagFlashRate);
	parser.AddValue("m_flagImmuneFlashRate", &m_flagImmuneFlashRate);
	parser.AddValue("m_flagFlashColor", &m_flagFlashColor);
}
