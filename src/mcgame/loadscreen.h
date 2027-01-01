// The picture that moves on the loading screen while a race is loaded, in mc.cpp. The names are ours.
#ifndef MCGAME_LOADSCREEN_H
#define MCGAME_LOADSCREEN_H

void LoadLoadingIcons();
void FreeLoadingIcons();
void StartLoadingIcon();
void DrawLoadingIcon();
void StopLoadingIcon(bool clear);

extern bool LoadingIconActive;
extern bool KeepLoadingIcon;

#endif
