// The class name mcPlayer and the file name player.c are in the exe. The member names are ours.
#ifndef MCGAME_PLAYER_H
#define MCGAME_PLAYER_H

#include "mceffects/handofgod.h"
#include "mcgame/car.h"
#include "mcgame/racer.h"
#include "vector/transform.h"

class hudHud;
class mcPlayerCamera;
class mcRain;

// What a player's machine tells the others about the car.
struct mcCarState {
	mcCarState() { Clear(); }
	void Clear()
	{
		Position.Zero();
		Velocity.Zero();
		Collisions = 0;
	}

	Transform Position;                                  // +0x00
	Vector3 Velocity;                                    // +0x1C
	unsigned short Collisions;                           // +0x28, a bit for each player that the car touches
};

class mcPlayer : public mcRacer {
public:
	mcPlayer(int index, const char *carName, int controller, bool hasView);
	virtual ~mcPlayer();

	virtual int Virtual14() { return 0; }
	virtual void Reset();

	void CreateHud();
	void RemoveCar();
	void SetHudVisible(bool visible);
	void ToggleKeyboard();
	void UpdateInput();
	void SetState(const mcCarState &state);
	void GetPositionAndHeading(const Matrix34 &matrix, Vector4 &position);
	void DrawPosition();
	void EnableInput(bool on, bool all);
	void Draw();
	void UpdatePaused();
	void UpdateRemote();
	void Update();

	hudHud *GetHud() const { return Hud; }
	mcPlayerCamera *GetCamera() const { return Camera; }
	void StartHandOfGod()                                // our name
	{
		if (HandOfGod)
			HandOfGod->Start();
	}

	Vector4 Position;                                    // +0x34, w is the heading in degrees
	int Unknown44;                                       // +0x44
	bool Unknown48;                                      // +0x48
	mcPlayerCamera *Camera;                              // +0x4C, 0 without a view
	hudHud *Hud;                                         // +0x50
	bool Unknown54;                                      // +0x54, not with the argument "noPlayerPos"
	bool ShowPosition;                                   // +0x55
	int Index;                                           // +0x58
	bool InputDisabled;                                  // +0x5C
	int Device;                                          // +0x60
	bool Unknown64;                                      // +0x64
	mcRain *Rain;                                        // +0x68
	mcHandOfGod *HandOfGod;                              // +0x6C
	mcCarState State;                                    // +0x70
	bool StateValid;                                     // +0x9C
	float FlagTime;                                      // +0xA0
	unsigned short FlagPlayers;                          // +0xA4
};

mcPlayer *GetPlayer(int index);

// The game was already paused when the player began to write a message. Our name.
extern bool PausedBeforeKeyboard;                        // 0x00696760

#endif
