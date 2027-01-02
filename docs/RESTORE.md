# What the original has but does not show

Read from the code and the list of files in the archive; nothing of it has been tried yet. What comes back is the user's decision (Phase 7), each part
behind a setting that is off at first.

| What | Found | Cut by | Work |
|---|---|---|---|
| Difficulty of the opponents | `aiBrain::ApplyDifficulty` scales their throttle; only the cheats `howhardcanitbe0` to `9` set it. The menu variable `DifficultyVar` is left over | no menu entry | small |
| Weapon modes "instant" and "smash" | complete in `carpickups.c`; reached only with `-weaponmode` | the menu sets two of four | small |
| More loading screens | the archive has 16 for Los Angeles, 12 for Paris, 13 for Tokyo; the code picks one of 7 | `irand() % 7` | small |
| Races in no list | 22 in Los Angeles, 8 in Paris, 4 in Tokyo, among them earlier versions (`.._original`); start with `-nofe -level= -race=` | missing in the `.loc` lists | small to medium |
| Power-ups SwapPosition, Bouncy, Decoy | classes exist and races place them, the loader replaces or drops them | `mcpickuploader.cpp` | medium |
| Split screen for two | viewports, drawing, groups of cars, pause menu and part of the HUD are there | `QuitFeToGame`, `InitRace`, one choice in the menu | large; input of a second player not examined |
| Car viewer | complete, `-carview` | no menu entry | small |
| Developer items of the pause menu | `-devmenus` | no menu entry | small |
| Debug drawing of the AI | flags that are read and never set: `raceline.cpp`, `steersource.cpp`, `pathfind.cpp`, `statesteer.cpp`, `raceeditor.cpp` | no switch | small |
| Neon glow | settings for each city, time and weather are loaded; the drawing is gone | `cullable.cpp` switches it off | the effect has to be written |
| Water that wheels throw up on a wet road | each car has eight sprays, their settings and picture are loaded; nothing moves or draws them | the code for it is gone | the effect has to be written |
| Beams of the cars' headlights in the air | settings and model are there, and `mcSpotlightBeam` draws them for the police helicopter; the call for cars is in the history (`carmodel.c` in `19e505e`) | only for graphics cards without pixel shaders | small, if the picture is good |
| City `test2` | level, AI and 58 races are there, its textures are not | not in the menu | unknown whether it loads |

Only names without geometry: qualcomm, testphysics, stunt1 to 3, arena1 to 3, bangertest.

## Unused

- In the files and never used: `MysteryPowerUp` and `ResetOnLap` of a power-up, `PedDensity` and `ForcedCar` of a race. Kept in the source for the first
  two, in case they come back.
- Written and never read, kept: `HookmanWasBeaten`, `IsWheel`, `IsJoystick`, `IsGamepad`, `DifficultyOpen` (`-unlockdifficulty`, belongs to the
  difficulty above).
- Files that no code opens: 51 loading screens as video (`.bik`), `unlockingrules_demo.csv`, three `.pedlist`.
