// The class name and the names of the values in the tuning file are in the exe. The file name and the other names are ours.
#ifndef MCFE_FLARE_H
#define MCFE_FLARE_H

#include "mcfe/hub.h"
#include "ui/visual.h"

class gfxTexture;

// The light that runs along the frame of the screen.
class mcFeFlare : public uiVisual {
public:
	mcFeFlare(const char *name, int priority);
	~mcFeFlare();

	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeFlare"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeFlare", name)) return true; return uiVisual::IsClass(name); }

	virtual void Show(bool atOnce);
	virtual void Hide(bool atOnce);
	virtual bool IsMoving();

private:
	enum { Still, Showing, Hiding };

	float AnimStart;                     // +0x58
	float AnimLength;                    // +0x5C
	int State;                           // +0x60
	float Visibility;                    // +0x64
	float ShowOrHideAnimLength;          // +0x68
	gfxTexture *StarTexture;             // +0x6C
	gfxTexture *GlowTexture;             // +0x70
	float StarOpacity;                   // +0x74
	float GlowOpacity;                   // +0x78
	float TwinkleStarMultiplyerMax;      // +0x7C
	float TwinkleStarMultiplyerMin;      // +0x80
	float TwinkleAnimMaxLength;          // +0x84
	float TwinkleAnimMinLength;          // +0x88
	float TwinkleStartProbabilityPerFrame;                 // +0x8C, in percent
	float StarMultiplier;                // +0x90, of the opacity
	float TwinkleStart;                  // +0x94
	float TwinkleLength;                 // +0x98
	float TwinkleMultiplier;             // +0x9C, StarMultiplier in the middle of the twinkle
};

inline uiRef<mcFeFlare> mcFEHub::GetFlare() const
{
	return Widgets->Flare;
}

#endif
