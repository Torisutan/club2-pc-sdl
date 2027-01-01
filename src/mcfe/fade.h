// The names of the two times are in the exe. The file name and the other names are ours.
#ifndef MCFE_FADE_H
#define MCFE_FADE_H

class datParser;

// How long a fade takes, from the tuning file.
struct mcFeFadeTiming {
	mcFeFadeTiming();
	void FileIO(datParser &parser, const char *name);

	float InitialAnimDelay;                              // +0x00, "InitalAnimDelay" in the file
	float ShowOrHideAnimLength;                          // +0x04
};

// A value that goes from 0 to 1 when something is shown, and back.
struct mcFeFade {
	enum { Still, Showing, Hiding, SwitchingIn, SwitchingOut };

	mcFeFade(const mcFeFadeTiming *timing = 0);
	void SetTiming(const mcFeFadeTiming *timing);
	bool IsMoving();                                     // not while it switches
	bool IsSwitchReady();                                // true once, when it is dark between two texts
	void Show();                                         // from 0, after the delay
	void Show(bool atOnce);                              // from where it is
	void Hide(bool atOnce);
	void Switch();                                       // hides and shows again, in the same time
	void Update();

	float Value;                                         // +0x00
	float Start;                                         // +0x04
	float Duration;                                      // +0x08
	int State;                                           // +0x0C
	const mcFeFadeTiming *Timing;                        // +0x10
	bool SwitchReady;                                    // +0x14

private:
	void SwitchIn();
};

#endif
