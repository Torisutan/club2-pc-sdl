# Departures from retail

What the engine does differently on purpose. Repaired bugs of the original stand in `docs/BUGS.md`.

| Where | Retail | Here | Effect |
|---|---|---|---|
| `Timer` (0x00611C60, 0x00611C90) | counts the cycles of the processor (`rdtsc`) in 32 bits, after measuring its speed for 100 ms at the start | the performance counter of the system, whose frequency is known | the count starts again after minutes, not after 1.4 s at 3 GHz; longer waits measure the right time |
| `memMemoryAllocator` (0x00575F00, 0x005772A0) | a lock count and a list of watched blocks that nothing ever sets | removed | none |
| `memMemoryAllocator::SanityCheck` (0x00576240), only with `-checkalloc` | names the function that allocated a damaged block by its address | names the file and the line | messages for developers |
| `datResource` and all that read it (0x00614FC0), the widget `DevResources`, `-noresources`, `-noraceresources`, `-noambientresources`, `-tunelights`, `-noplayerresources`, `-noferesources`, `-logresources` | could load images of objects from `.rsc` and `.rnt` files, in the menus in the background | removed; the menus load their cars and pictures at the start, as retail does without these files | none, no such file ships |
| `datPager` (0x006164C0, 0x006169B0) | could read pages straight from a disc drive, which only the menus with resource files switched on | reads from archives and files | none |
| `-debugsnd`, `-brainspheres`, `-nooverframe`, `-autoprogress`, `-numviews`, `-languageselect` | set values that nothing reads | not known | none |
| `age/gfx`, all that draws | Direct3D 9 | OpenGL 3.3, every frame drawn into a texture and copied to the window | rounding of colours and edges: a few pixels by a few steps |
| `gfxModel::GetVertex` (0x005F2A20) | reads from the copy that Direct3D keeps of each vertex buffer | from positions that the model keeps | 2 to 3.5 MB more in the heap of the game, 27 MB stay free in the cities |
| `gfxPipeline`, fading and gamma ramp | can darken the whole screen through the gamma ramp | removed, the game never does | none |
| `DefaultPrinter` (0x006184D0) | saves and restores the control word of the x87 unit | does not | none, nothing in between changes it |
| `ExceptMain` (0x00618220), `datStack::DoTraceback` (0x00617810) | catch a crash with `__try`, which only the compilers of Microsoft and clang know; afterwards the program leaves as usual | a filter for what nobody handles, and the traceback reads no frame outside the stack | the same report in the log; the program ends at once, with the number of the exception |
| `gfxPipeline::gfxWindowCreate` (0x005ED590), `WindowProc` (0x005ED500), `InputWindowProc` (0x00605860) | with `-window` in the left top corner, without buttons in the title; keys and mouse also go into a queue that nothing reads | a window of SDL, in the middle of the screen and with the usual buttons; no queue | with `-window` it can be closed and minimised with the mouse |
| `gfxTexturePalette`, `gfxLoadPalettizedTexture` (0x005EEED0), `gfxLoadSprImage` (0x005F7490), the other ways in `carreflection.cpp`, `cubemap.c`, `carmodel.c`, `model.c` and `sprites.c`; `-ref`, `-sw`, `-mixedmode`, `-nohwtnl` and the like | textures with a palette in hardware, `.pal` and `.spr` files, `.tga` and `.bmp` with 8 bits; vertices worked out by the processor; cars, windows and headlights without vertex or pixel programs | removed: the game has no such files, and every card since 2001 has the programs | none on a card with programs; cards without them no longer work |
