// The file name is handofgod.cpp; the names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_HANDOFGOD_H
#define MCEFFECTS_HANDOFGOD_H

class sndControl;

// The flash on the screen, with a sound, when the game puts the car back.
class mcHandOfGod {
public:
	mcHandOfGod();                                       // 0x00503DD0
	~mcHandOfGod();                                      // 0x00503B80

	void Reset();                                        // 0x00503BD0
	void Draw();                                         // 0x00503BF0
	void Start();                                        // 0x00503DB0
	void Unknown5C3560();                                // empty, one of many at 0x005C3560

	float StartTime;                                     // +0x00
	int Unknown04;
	float Duration;                                      // +0x08
	bool Active;                                         // +0x0C
	sndControl *Sound;                                   // +0x10
};

#endif
