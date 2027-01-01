// A frame of the game: an update and a draw, each between a begin and an end. The names are ours.
#ifndef GFX_UPDATE_H
#define GFX_UPDATE_H

void gfxBeginUpdate();
void gfxEndUpdate();
void gfxBeginDraw(bool clear);
void gfxEndDraw();

// For a screen that is drawn and updated in one go.
void gfxBeginFrame(bool clear);
void gfxEndFrame();

bool gfxWantsToQuit();

// Called at the end of each frame.
class datCallbackArray;
extern datCallbackArray gfxFrameCallbacks;

#endif
