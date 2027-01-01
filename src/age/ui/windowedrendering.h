// The class name is in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef UI_WINDOWEDRENDERING_H
#define UI_WINDOWEDRENDERING_H

#include "ui/master.h"

class gfxTexture;

// Draws its widgets into a texture and the texture into a part of the screen.
class uiWindowedRendering : public uiMaster {
public:
	uiWindowedRendering(const char *name, int priority, const uiRef<uiMaster> &master);	// 0x00460190
	~uiWindowedRendering();

	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void FileIO(datParser &parser);

	virtual const char *GetClassName() { return "uiWindowedRendering"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiWindowedRendering", name)) return true; return uiMaster::IsClass(name); }

	void SetPosition(int x, int y);                      // 0x004602E0
	void SetSize(int width, int height);                 // 0x00460300, on the screen
	void SetTextureSize(int width, int height);          // 0x00460320
	int GetX() const { return X; }
	int GetY() const { return Y; }
	int GetWidth() const { return Width; }
	int GetHeight() const { return Height; }
	int GetTextureWidth() const { return TextureWidth; }
	int GetTextureHeight() const { return TextureHeight; }

private:
	int GetTextureSize(int size);                        // 0x0040E720, merged by LINK with that of mcRaceEditor

	int X;                                               // +0x70
	int Y;                                               // +0x74
	int Width;                                           // +0x78
	int Height;                                          // +0x7C
	int TextureWidth;                                    // +0x80
	int TextureHeight;                                   // +0x84
	gfxTexture *Texture;                                 // +0x88
	gfxTexture *DepthTexture;                            // +0x8C, 0 if that of the screen is large enough
};

#endif
