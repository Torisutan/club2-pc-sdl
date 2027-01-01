// The options file of the PC version, which the configuration program writes too. All names are ours, after the words in the file.
#ifndef MCGAME_PCOPTIONS_H
#define MCGAME_PCOPTIONS_H

class mcPCOptions {
public:
	mcPCOptions();

	void Init();                                         // empty, one of many at 0x005C3560, our name
	void SetDefaults();
	bool Load();
	bool Save();
	void SaveChanges();

	const char *GetAudioDriver() const;
	int GetScreenWidth() const;
	int GetScreenHeight() const;
	int GetScreenDepth() const;
	int GetDrawDistance() const;
	int GetEnvironmentMapping() const;
	int GetReflections() const;
	int GetShadows() const;
	int GetFullScreenEffects() const;
	int GetInputDevice() const;
	int GetInputDevice2() const;

	void SetAudioDriver(const char *name);
	void SetScreenWidth(int width);
	void SetScreenHeight(int height);
	void SetScreenDepth(int depth);
	void SetDrawDistance(int distance);
	void SetInputDevice(int device, int device2);
	void SetEnvironmentMapping(int on);
	void SetReflections(int on);
	void SetShadows(int on);
	void SetFullScreenEffects(int on);
	void SetLanguage(int language);
	void SetChanged(bool changed);

private:
	int Unknown00;                                       // +0x00
	char AudioDriver[0x40];                              // +0x04
	int ScreenWidth;                                     // +0x44
	int ScreenHeight;                                    // +0x48
	int ScreenDepth;                                     // +0x4C
	int DrawDistance;                                    // +0x50
	int EnvironmentMapping;                              // +0x54
	int Reflections;                                     // +0x58
	int Shadows;                                         // +0x5C
	int FullScreenEffects;                               // +0x60
	int InputDevice;                                     // +0x64
	int InputDevice2;                                    // +0x68
	int Language;                                        // +0x6C
	bool Changed;                                        // +0x70

public:
	bool AudioDriverChanged;                             // +0x71
};

extern mcPCOptions PCOptions;

#endif
