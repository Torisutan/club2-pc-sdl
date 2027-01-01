// The memory card of the consoles, which the PC does not have. No name of this file is known: the file name and the variables
// have our names. It lies between pad.cpp and mouse.cpp in the exe, and only mcMemCard::Update uses it.
#ifndef INPUT_MEMCARD_H
#define INPUT_MEMCARD_H

// Goes on with the current operation. True when there is none left; then sets result if one has just ended.
bool FUN_00604360(int *result);

#endif
