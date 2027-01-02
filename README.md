# club2-pc-sdl

A portable engine for **Midnight Club 2** (PC, 2003), built from the decompiled source of
[club2-pc-decomp](https://github.com/Torisutan/club2-pc-decomp). The goal is a game that behaves like the original on current systems:
current compilers, SDL3 and OpenGL in place of DirectX, Miles and Bink, then Linux, 64-bit and macOS. The structure of the original engine
(modules, names, data structures) is kept.

You need your own copy of the game: this repository contains no game data.

## Status

**Early, nothing to play yet.** The source builds with current MSVC, clang and gcc on Windows, with clang and gcc on Linux, 32-bit. It draws with OpenGL 3.3, in a window of SDL3, mixes its
sound itself and decodes the videos with FFmpeg. The decisions, the phases and what comes next are in [docs/PLAN.md](docs/PLAN.md).

Drawn by this engine:

| Los Angeles | Paris | Tokyo |
|---|---|---|
| ![Los Angeles at dusk](docs/pictures/losangeles.jpg) | ![Paris at dusk, on a motorcycle](docs/pictures/paris.jpg) | ![Tokyo at midnight, battle](docs/pictures/tokyo.jpg) |

## Layout

| Path | What |
|---|---|
| `src/age` | the engine (AGE, the Angel Game Engine) |
| `src/mc*` | the game |
| `src/gamespy`, `src/zlib` | third-party interfaces and code |
| `docs/` | plan and findings |

A comment `// 0x...` above a function is its address in the original program.

## Licence

GPL-3.0, see [LICENSE](LICENSE); third-party parts are in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md). Midnight Club 2 belongs to its owners;
this project is not connected to them.
