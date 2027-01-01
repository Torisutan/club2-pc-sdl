// mcFeLogoScroll and the names of the values in the tuning file are in the exe. The file name and the other names are ours.
#ifndef MCFE_LOGOSCROLL_H
#define MCFE_LOGOSCROLL_H

#include "data/random.h"
#include "mcfe/carstats.h"
#include "mcfe/colors.h"
#include "ui/visual.h"
#include "vector/vector2.h"
#include "vector/vector4.h"

class datParser;
class gfxTexture;

// The logo of the car that is chosen, many times over, in four layers behind the main menu.
class mcFeLogoScroll : public uiVisual {
public:
	mcFeLogoScroll(const char *name, int priority);
	~mcFeLogoScroll();

	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcFeLogoScroll"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeLogoScroll", name)) return true; return uiVisual::IsClass(name); }

private:
	enum { LayerCount = 4 };
	enum { MaxLogos = 20 };
	// What a logo does. A new one is tested first: it only comes if it does not cover another one of its layer.
	enum {
		StateFree, StateWaiting, StateFadingIn, StateShown, StateFadingOut, StateDying, StateFadedOut,
		StateNew = 8, StateDie, StateFadeOut, StateStart, StateFadeIn
	};

	struct Logo {
		Logo();

		float GetRight() const { return Position.x + Size.x; }
		float GetBottom() const { return Position.y + Size.y; }

		float Birth;                         // +0x00
		float StateStart;                    // +0x04
		float StateLength;                   // +0x08, in seconds
		float Death;                         // +0x0C, or 0
		Vector2 Start;                       // +0x10
		Vector2 SpeedVar;                    // +0x18
		float ScaleVar;                      // +0x20
		Vector4 ColorVar;                    // +0x24, is added to the color of the layer
		float Visibility;                    // +0x34
		Vector2 Position;                    // +0x38
		Vector2 Size;                        // +0x40
		gfxTexture *Texture;                 // +0x48
		int State;                           // +0x4C
	};

	// A part of the screen, that can be drawn to find the right values.
	struct Box {
		bool Visible;                        // +0x00
		int X;                               // +0x04
		int Y;                               // +0x08
		int W;                               // +0x0C
		int H;                               // +0x10
	};

	// A size with "Var" at the end is how far the logos differ from the one without it.
	class Layer {
	public:
		Layer();

		virtual void FileIO(datParser &parser, const char *prefix);

		int FreeLogo;                        // +0x04, or -1
		float LastBirth;                     // +0x08
		Logo Logos[MaxLogos];                // +0x0C
		int NewLogo;                         // +0x64C, the one that is tested, or -1
		bool NewLogoFits;                    // +0x650
		int Count;                           // +0x654
		int MaxCount;                        // +0x658
		float RespawnTime;                   // +0x65C
		float Opacity;                       // +0x660
		float OpacityVar;                    // +0x664
		int Color;                           // +0x668, one of mcFeColors
		float ColorVar;                      // +0x66C
		float SpeedX;                        // +0x670
		float SpeedY;                        // +0x674
		float SpeedXVar;                     // +0x678
		float SpeedYVar;                     // +0x67C
		bool SpeedSizeRelationship;          // +0x680, the fast ones are larger
		float Scale;                         // +0x684
		float ScaleVar;                      // +0x688
		float Life;                          // +0x68C, or 0
		float LifeVar;                       // +0x690
		float FadeInDelay;                   // +0x694, this and the next two are lengths
		float FadeInSpeed;                   // +0x698
		float FadeOutSpeed;                  // +0x69C
		int ParticleBorder;                  // +0x6A0
		Box BirthBox;                        // +0x6A4, where they come from
		Box LifeBox;                         // +0x6B8, where they can be
	};

	float Opacity;                       // +0x58, of all
	gfxTexture *Texture;                 // +0x5C, or 0
	uiRef<mcFeColors> Colors;            // +0x60
	uiRef<mcFeCarStats> CarStats;        // +0x64
	datRandom Random;                    // +0x68
	Layer Layers[LayerCount];            // +0x6C
};

#endif
