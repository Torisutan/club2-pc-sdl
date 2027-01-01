// Starts the parts of the engine that every program needs. ageInit is from fireboyd78 and the messages of the exe; the other name is ours.
#ifndef GFX_SIMPLE_H
#define GFX_SIMPLE_H

// path: where the files of the game are. flat: they are all in that folder. addExtension: they are in folders called after their extension.
// Options of the command line replace all three.
void ageInit(const char *path, bool flat, bool addExtension);

// What gfxWantsToQuit answers when the window is closed.
extern bool (*gfxQuitCallback)();						// 0x00674FA4

#endif
