#include "mchud/hudChat.h"
#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "input/keyboard.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/hudChatBox.h"


static const char *BaseName = "Fe-Base";

// 0x00498C20
void hudChat::Init(int player, hudHud *hud, int anchor)
{
	hudElement::Init(player, hud, anchor, "chat");
#line 42
	ChatBox = NEW hudChatBox(70, 10);
	SetReady(true);
}

// 0x00498C80
void hudChat::AddMessage(const char *text, int player)
{
	static Vector3 colors[] = {
		Vector3(237.0f, 236.0f, 123.0f),
		Vector3(179.0f, 228.0f, 142.0f),
		Vector3(218.0f, 162.0f, 210.0f),
		Vector3(250.0f, 150.0f, 181.0f),
		Vector3(153.0f, 171.0f, 231.0f),
		Vector3(114.0f, 187.0f, 179.0f),
		Vector3(181.0f, 165.0f, 214.0f),
		Vector3(245.0f, 182.0f, 84.0f)
	};
	Vector3 color;
	// It should be <: there is no color for player 8.
	if (player <= sizeof(colors) / sizeof(colors[0])) {
		color = colors[player];
		color.Scale(1.0f / 255.0f);
	} else {
		datRandom random;
		random.SetSeed(player);
		color.Set(random.frand(0.1f, 1.0f), random.frand(0.1f, 1.0f), random.frand(0.1f, 1.0f));
	}
	if (ChatBox)
		ChatBox->AddLine(text, color);
}

// 0x00498E30
void hudChatShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
}

// 0x00498E40
hudChat::~hudChat()
{
	delete ChatBox;
}

// 0x00498E90
void hudChat::Reset()
{
	hudChatShared *shared = Shared.operator->();
	shared->Keyboard->Hide(true);
	shared->Input->SetActive(false);
	if (CurrentRace.Unknown159) {
		int player = CurrentRace.Unknown15C;
		PLAYERMGR->GetPlayer(player)->GetHud()->SetChatActive(false);
	}
}

// 0x00498EE0
void hudChat::Draw()
{
	Update();
	if (Visible) {
		Shared->Base->DrawIfUpdated();
		if (ChatBoxVisible)
			ChatBox->Draw();
	}
}

// 0x00498F10
bool hudChat::IsActive()
{
	return Shared->Keyboard->IsActive();
}

// 0x00498F20
void hudChat::SetActive(bool active)
{
	hudChatShared *shared = Shared.operator->();
	if (active) {
		shared->Keyboard->Show(true);
		shared->Keyboard->SetText("");
		shared->Input->SetActive(true);
		shared->Input->Reset();
	} else {
		shared->Keyboard->Hide(true);
		shared->Input->SetActive(false);
	}
}

// 0x00498FA0
void hudChat::Update()
{
	if (Visible && CurrentRace.Unknown159) {
		Shared->Base->Update();
		uiRef<mcUiKeyboard> keyboard = Shared->Keyboard;
		if (keyboard->Accepted) {
			const char *text = keyboard->GetText();
			keyboard->Accepted = false;
			if (NETMGR->GetPeerCount() > 1)
				NETMGR->SendChat(strlen(text), -1, text);
			keyboard->SetText("");
			keyboard->ResetCursor();
			if ((RACESTATE->State == mcRaceState::STATE_RACING && PausedBeforeKeyboard) || RACEMGR->Race->Players[CurrentRace.Unknown15C].Finished)
				Displayf("Do one of race over, results, or racing and pause");
		} else if (keyboard->Cancelled) {
			keyboard->Cancelled = false;
			mcPlayer *player = PLAYERMGR->GetPlayer(CurrentRace.GetPlayer());
			player->ToggleKeyboard();
			player->GetHud()->SetChatActive(false);
		}
		ChatBox->Update();
	}
}

// 0x004990D0
hudChatShared::hudChatShared()
{
	LoadOnce("chat");
	Keyboard = 0;
	Input = 0;
#line 287
	Base = NEW uiBase(BaseName);

	Keyboard = NEW mcUiKeyboard("hudKeyboard", 0);
	Keyboard->Create(7, 10, 39, "", mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS | mcUiKeyboard::KEYS_8 | mcUiKeyboard::KEYS_10 |
		mcUiKeyboard::KEYS_20);
#line 295
	Input = NEW uiInput("hudKeyboardInput", 0);
	Input->SetActive(false);
	Input->SetScanCode(uiInput::Cancel, KEY_ESCAPE);
	Input->AddReceiver(Keyboard, uiInputAny, &uiWidget::ReceiveEvent);
	Input->SetDevices(uiInput::Keyboard | uiInput::PadDirections | uiInput::PadExtras);
	Base->Init();
	Base->Load();
	Keyboard->Hide(false);
	Input->SetActive(false);
	hudChatBox::InitShared();
}

// 0x004992D0
hudChat::hudChat()
{
	ChatBox = 0;
	ChatBoxVisible = true;
}

// 0x00499330
hudChatShared::~hudChatShared()
{
	hudChatBox::KillShared();
	Base = 0;
}
