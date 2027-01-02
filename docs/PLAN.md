# club2-pc-sdl: plan

A portable engine for Midnight Club 2 (PC), hard-forked from its decompilation. Windows and Linux first, then 64-bit, macOS and ARM64.
No game data in the repository.

This file holds the decisions, the phases and the state. Boxes are ticked only when the item's proof has run.
Findings and next steps go into **State** at the end.

## Decisions (user, 2027-01-01)

1. **Hard fork.** One import from [club2-pc-decomp](https://github.com/Torisutan/club2-pc-decomp) at `32692e9`, drafts included. No upstream
   remote, no merging. A later decomp fix is ported by hand as a normal commit.
2. **The retail program is the reference**, not the exe linked from the decompilation: 463 functions of that are drafts that nothing has proven.
   The reference is the unpacked Steam build (MD5 `3b1816ce5e468abc138dcfbd88a32fae`). A draft that behaves differently is an error of the
   decompilation: repaired here, with a row in `docs/DECOMP_ERRORS.md`.
3. **Arithmetic is bit-identical to retail.** The builds use SSE2 and round where the retail code rounds. A float difference against the
   reference is a bug, not an accepted deviation. This holds for the builds of MSVC, clang and gcc. The VC7 build no longer has to give retail's lines
   (the user's decision, after `f40f50b`, the last commit at which it does).
4. **A proper OpenGL renderer, early.** Written directly in `age/gfx` in place of the Direct3D 9 calls: OpenGL 3.3 core, own GLSL programs,
   vertex and index buffers on the card, state kept by the engine's `gfxRenderState`. No SDL_GPU, no emulation of Direct3D, no driver interface,
   function table or switch between backends. It comes directly after the modern build, before the rest of the platform work.
5. **Consoles are left out for now.** No branches or layers in advance for them.
6. **Public from the start:** github.com/Torisutan/club2-pc-sdl. Every commit is fit for the public.
7. **GPL-3.0**, because the decompilation is. Code from OpenMM2, OpenMC2 and mc2hook may be used with credit.

Carried over from the Rayman ports:

8. **gcc, clang and MSVC** at their strictest warnings, as errors, and AddressSanitizer and UBSan to find bugs. Each comes in when it is useful: see
   Phases 1, 5 and 6. A finding is explained, not silenced: it is an original bug (`docs/BUGS.md`), an error of the decompilation
   (`docs/DECOMP_ERRORS.md`) or ours.
9. **Oversights of the original are repaired** where the code or the data shows what was meant. Each repair is a commit of its own with its row in
   `docs/BUGS.md`; if it changes the engine state in the scenarios, it says which lines and why.
10. **Written as Angel Studios would have.** AGE's modules, file layout, class and method names stay. What depends on a system stands in the
    module that owns it and calls SDL or OpenGL directly.
11. **No traces of byte matching, no generic names.** `#line`, needless temporaries and odd forms go; `FUN_` and `Unknown..` get names: the
    program's own, else one from Midtown Madness 2 for the same function, else one inferred. `docs/NAMES.md` lists old name, new name and
    source. A commit that only renames proves that the compiled code is the same.
12. **LAN first, online last.** Playing with the retail program over LAN is kept while it costs nothing.
13. **Online: a small server of our own** (user, 2027-01-02), after that of the [port of LEGO Racers 2](https://github.com/Torisutan/racers2-pc-sdl/blob/main/docs/SERVER.md): one program
    for Linux and Windows, one UDP port, IPv4 and IPv6, a list of games and a relay. A host stays the host: unlike there the races do not run on the server.
    For the player it is what GameSpy was (user, 2027-01-02: "like gamespy back in the day, but better and more secure"): the lobby of the game with its rooms, chat and list of games,
    and players are introduced to each other so that packets go directly, through the relay only where that fails. The protocol is our own, not GameSpy's: nobody can use the server
    against others, an address is shown only to those who join the same game, no passwords, and results that a host reports are not taken as proof of anything.
    Everything that goes over the internet is encrypted and authenticated, to the server and between players, with a known library and no cryptography of our own (user, 2027-01-02).
    The relay passes on what it cannot read. Games on a LAN stay as they are, for the retail program.
    The network code of the game stays as it is and sees the others as if on a LAN. No server is set by default until the user names one.

## Rules

- Removed code is deleted, not fenced; the decompilation keeps the original.
- No emulation of Win32 or Direct3D APIs, no `#define` of their names.
- No layers, options or extension points the port does not need now.
- The retail addresses stay in the comments.
- A departure from retail gets a row in `docs/DEVIATIONS.md`, an original bug one in `docs/BUGS.md`, an error of the decompilation one in
  `docs/DECOMP_ERRORS.md`, also when it is not fixed yet.
- No game data, retail code, shader byte code or private paths in git. No leaked source code as a reference.
- One concern per commit, with what proved it in the message.

## Measured (2027-01-01)

- Decompilation: 94.5 % of the functions and 74.5 % of the code bytes are exact, the rest are drafts. Linked with the original compiler it plays the intro,
  shows the menu and loads the three cities, and opponents drive. Driving by hand, the end of a race, saving and the network are untested there.
- Import: every function compiled with Visual C++ 7.0 has the code of the decompilation's objects, except `atBinHeap::MoveDown`, a draft that now
  stands in its header (same text).
- About 194,000 lines. Direct3D 9, DirectInput, Miles, DirectMusic, Bink, Winsock and Win32 are named in 69 of 750 files (drafts counted as files of their own).
- clang-cl, syntax only, about four fifths of two halves of the sources: 216 of 222 files clean for 32-bit, 76 of 218 for 64-bit, where 139 errors come from `operator new` in `core/new.h`.
- Data: `assets_p.dat` (32,213 files, 150 types, read field by field), `streams_pc.dat` (10,350 MP3 files), textures and vertex colours of the
  cities in paged `.dat` files. No `.rsc` or `.rnt` file ships: the resource system, which relocates pointers in loaded images, is unused.
- Ambience: 48 DirectMusic segments with 26 DLS banks. Videos: Bink.
- Direct3D 9: fixed function with about 50 render states, ten shader programs in byte code, which is the game's: they are rewritten in GLSL.
- Races run on real frame time (`datTimeManager::RealTime`), with a fixed rate by argument (`-framerate`).
- Retail computes in single precision on the x87: the control word is 0x027F (double) at the start and 0x007F (single) from frame 0 on, in every look over
  900 frames of menu and 1,800 of a race. Direct3D sets it, created without `D3DCREATE_FPU_PRESERVE`. What is computed before the device exists (static
  objects, the first settings) is in double precision. The word limits the mantissa only: the exponent keeps its range, and `fsin` and the like their precision.

## Phases

### Phase 0: import and reference
- [x] repository, licence, notices, rules
- [x] import with the drafts merged in; code compared with the decompilation's objects
- [x] the source links here with the original compiler (Direct3D 9, Miles and Bink as in the decompilation): the "VC7 build", `tools/vc7.py`
- [x] the VC7 build runs: menu and a race
- [x] harness in our builds: scripted input, virtual clock, one line of state digests per frame, unattended, without taking focus
      (`src/age/data/regress.h`, `src/mcgame/regress.cpp`, `tools/regress.py`)
- [x] the same harness in the retail program, at the same functions (`tools/retail.py`, `tools/retail/hook.cpp`)
- [x] the precision of the x87 in retail measured while it runs
- [x] scenarios: menu, checkpoint race, cruise, battle mode, police chase, motorcycle, two players
- [x] proof: retail gives the same lines in two runs of every scenario
- [x] the VC7 build against retail; drafts that differ repaired until all scenarios are equal

### Phase 1: modern 32-bit build
- [x] CMake with MSVC and clang-cl, Direct3D 9 still in place
- [x] warnings that point at wrong drafts (uninitialised, missing return, comparison, truncation) read once with both compilers; findings recorded
- [x] scenarios once under AddressSanitizer; findings recorded, those of the decompilation repaired (none was)
- [x] inline assembly removed
- [x] the resource system removed (only a widget for developers sets `UseResources`; no `.rsc` or `.rnt` file ships)
- [x] other unused parts removed (not in `gfx`, which Phase 2 replaces)
- [x] arithmetic of `src/age/vector` in the order of the original compiler
- [x] results of the C library (sine, power, ..) in physics, cars, traffic and camera rounded where retail rounds them; the shared products of vectors and matrices in the order that
      retail uses most
- [x] the single products whose order in retail is another one, physics first (decision 3)
- [x] numbers below 1.2e-38, which the x87 rounds later than SSE2: reproduced where they show (decision 3)
- [x] results of the C library in HUD, menus, drawing, editors and sound rounded where retail rounds them
- [x] gcc (x86, MinGW) builds the game and gives the same lines as MSVC and clang
- [x] the import libraries and the data that the build takes from the game are made without the old compiler, whose tools leave
- [x] a sweep that loads and runs all three cities at every time of day and weather, once under AddressSanitizer too
- [x] proof: scenarios and sweep equal retail in every field, with the three compilers

### Phase 2: the OpenGL renderer
- [x] inventory of states, vertex formats, texture formats, blend modes and programs actually used (`docs/RENDERER.md`)
- [x] window through SDL3, with the window messages it replaces; Direct3D and DirectInput use it until they leave
- [x] what only old graphics cards needed removed: palettes in hardware, vertices worked out by the processor, other ways to draw without programs
- [x] the renderer, on a branch until complete, with the OpenGL context of the window; the nine programs rewritten in GLSL
- [x] compared by screenshot with the Phase 1 exe (kept as a binary, never as a switch)
- [x] Direct3D 9 deleted in the same merge
- [x] proof: scenarios unchanged, screenshots reviewed, frame time no worse than before
- [x] screenshots of our own renderer in the README, as soon as its picture is right

### Phase 3: the rest of the platform
- [x] keyboard and mouse through SDL3; files with controls keep the key numbers of DirectInput
- [x] gamepads, wheels and joysticks through SDL3, tested with virtual devices only
- [x] force feedback through SDL3, tested without a wheel only; DirectInput gone
- [x] timers through SDL3
- [x] files through SDL3, names in UTF-8
- [x] settings, controls, saves and races of the editor in a per-user folder, taken over from the folder of the game
- [x] sound: samples and 3D sound through a mixer of our own on SDL3, which follows what Miles was measured to do
- [x] sound: MP3 streams through the same mixer, decoded by dr_mp3; the streams of our own format, which nothing could play any more, are gone
- [x] sound: Miles gone, its name too
- [x] ambience and menu music: the segments and DLS banks of DirectMusic through a synthesizer of our own, which follows what DirectMusic was measured to do
- [x] videos: Bink through the reader and decoders of FFmpeg (LGPL parts only), compiled by our own build
- [x] proof: scenarios unchanged; sound level per second compared with a recording from before

### Phase 4: LAN
- [x] map of the protocol (`docs/NETWORK.md`)
- [x] two instances: host, join, race to the end, leave, host quits (scenarios `lan_*`)
- [x] port against retail; packets recorded as test data
- [x] proof: an unattended LAN scenario that later phases run as a gate

### Phase 5: Linux, robustness, names
- [x] wide characters with 16 bits on every system, with string functions of our own (`src/age/data/unicode.h`)
- [x] `windows.h` only where Windows itself is meant: heap, message box, crash report, images, sound format, start of the program, sockets
- [x] 32-bit Linux build with clang and gcc, without warnings about types
- [x] the scenarios on Linux equal retail
- [x] no warning of the compilers' default level in our code, and warnings are errors (zlib is left out)
- [x] MSVC `/W4 /permissive-`, clang and gcc `-Wall -Wextra -Wshadow` as errors in all of `src`; what is left off stands with its reason in `CMakeLists.txt`
- [x] a number that is cut down needs a cast: clang `-Wimplicit-int-conversion -Wfloat-conversion -Wshorten-64-to-32` as errors
- [x] the rest of clang's `-Weverything`, of MSVC and of gcc looked through; on as errors: formats against their arguments, negative constants for unsigned
      numbers (C4245), code that is never reached, conditions that repeat or contradict. Off is what is style: `override`, C casts, `int` for sizes
- [x] scenarios, sweep and LAN under AddressSanitizer and UBSan without findings; from then on a gate
- [ ] names and traces of byte matching (decision 11), module by module
  - [x] comments about compiler and linker, needless forms, empty functions without a name
  - [x] functions of `age/vector`
  - [ ] the other modules: 185 `FUN_`, 328 `Unknown..`, 26 `Virtual..`; empty virtual functions and members that nothing uses go
- [ ] packets the same on every system; everything received is checked; decoders fuzzed
- [ ] proof: a LAN race between Windows and Linux

### Phase 6: 64-bit
- [ ] pointers in integers fixed, their warnings errors
- [ ] Windows x64, Linux x86_64, ARM64, macOS
- [ ] proof: scenarios and sweep against the 32-bit baseline; a LAN race between 32 and 64 bit

### Phase 7: player features
- [ ] what the original has but cannot be reached: list in `docs/RESTORE.md`, the user decides what comes back, each behind a setting
- [ ] the whole interface (menus, HUD, texts, map, icons) grows with the height of the picture, so that in 4K it has the size it has at 640 × 480, sharp where the data allows; a setting for
      a larger or smaller HUD (user, 2027-01-02)
- [ ] widescreen: the view gets wider instead of stretched, each part of the HUD stands at its own border or corner of the real picture, also with two players; menus keep their proportions
      (user, 2027-01-02). Pictures at 4:3, 16:9, 16:10, 21:9 and in 4K
- [ ] port settings
- [ ] RecompLauncher (user, 2027-01-02): `recomplauncher.json` against its [schema](https://recomplauncher.com/schema/recomplauncher.json), as in the ports of Rayman and LEGO Racers 2. For it
      the game needs options for the folder of the installed game, which is only read, and for the one of saves and settings; a check that every option in the file is known to the
      game; then the file also stands under `launchers` in `.recomp.json`, which is the entry on [recomp.fyi](https://recomp.fyi/spec) and follows the state of the project
- [ ] gamepads (user, 2027-01-02): the layout of the original Xbox version as default, from a source that can be named (its manual), changeable as before; a device plugged in or out
      while the game runs is taken or let go, and the race pauses if it was the one in use
- [ ] the help in menus and HUD names the keys of the device used last: Xbox buttons after the gamepad, keys after keyboard or mouse, changed at once. The PC data still has pictures for it
      (`texture_x/ui_icon_a`, `ui_icon_b`, `ui_controller*`, `pm_controller`): look first at what they show and what the program still does with them
- [ ] high frame rates: what depends on the frame time beyond what the original meant
- [ ] proof: scenarios unchanged with every feature off
- [ ] first release, when the user says so

### Phase 8: online
- [x] decision with the user: a small server of our own (decision 13)
- [ ] the original bugs that a stranger's packet can use (`docs/NETWORK.md`, "What breaks it") repaired before any game is open to the internet
- [ ] bytes per second of a race measured with two and with the most players. Here each player sends to each other one, so a relay carries more than in LEGO Racers 2: the numbers decide
      whether the relay is enough or the server also has to introduce the players to each other, for which the game has messages of its own (NAT_START, NAT_STOP, NAT_RESULT)
- [ ] the server: nothing is kept or told before the sender has returned a cookie, no answer is larger than the question, limits for games, players and bytes, for each address and in all;
      installed as a service without rights
- [ ] the design written down before the code: which of the calls in `src/gamespy` the lobby needs (rooms, chat, list, report of a game, NAT), what each becomes on our server, what is left
      out at first (ranks), how keys are exchanged and how a player knows the server is the right one. Look first at Valve's GameNetworkingSockets (open source: encryption, ways through a NAT; its relay
      network is only for Steam): the library itself, or only its order of steps, direct first and then the relay
- [ ] the game's side: the lobby and the list of games of the game work with the server, players reach each other directly or through the relay, over IPv6 too (the game itself knows only
      IPv4)
- [ ] proof: a race between two networks

## State

- **Next:** names, module by module (Phase 5): `age/data`, `age/gfx`, `age/fx`, then `age/ph`.
- **Gate of the sanitizers:** the seven scenarios, the sweep and `lan_leave`, `lan_host_leaves`, `lan_lost` have no findings of AddressSanitizer (preset `asan`) and UBSan (`linux-ubsan`, which
  names each place; `ubsan` on Windows, which stops there, for the LAN). `lan_battle` was not run with them. Under AddressSanitizer battle, motorcycle and checkpoint can differ from
  retail, not the same ones each time: its addresses change the order of the physics.
- Not tried on Linux yet: sound, LAN games, a window on a desktop.
- **Linux, 32 bit** (gcc 15, clang 21, with Mesa in software and without a window): the scenarios and the sweep run to the end with the state of retail. Pictures of the menu and of cruise are those of
  Windows: 8 pixels differ by more than 16 of 255. The launcher `setarch -R` in
  `local.json` keeps addresses the same in each run, on which the order of the physics depends. `GALLIUM_NOOP=true` in its "environment" makes Mesa skip all drawing: a minute instead of an hour, for
  runs that only compare lines. The heap is above 2 GB there, so nothing may use the highest bit of an address.
- **Gate for the network:** the four scenarios `lan_*` of `tools/regress.py`: equal to retail with the three compilers, the three
  short ones under AddressSanitizer without findings.
- **Modern builds against retail** (MSVC, clang and gcc alike, every field of every frame): all scenarios and the sweep equal. Below 1.2e-38 a float has fewer bits, but the
  registers of the x87 have a wider exponent, so retail rounds such numbers only when it stores them. `Wide` (`src/age/vector/wide.h`) does the same, in
  `phInertialCS::UpdateSample` and `phSimulator::ApplyDamping`: bodies that come to rest. Nowhere else did it show; a new difference in such numbers needs it there too.
- **Pictures** (`--shots`): two runs of one program can differ by a few steps of 255 in some pixels (seen in motorcycle and in Los Angeles at dawn), so a difference is
  judged by repeating both.
- **OpenGL:** on a GeForce MX130 menu, cruise, battle and checkpoint equal retail with the three compilers, the sweep with clang; 58 pictures differ from those of
  Direct3D on the same card by less than 0.07 of 255 on average. Open: (1) with the first version the driver of an Intel UHD 620 hung four times in two rounds of
  runs and was restarted by Windows, one run crashed in it and one picture was black. The samplers were changed for each texture then. Since that changed, two runs of cruise of
  20 seconds on that card, one hidden and one in full screen at 1920 × 1080, went without a hang: lines equal to retail, the picture that of the GeForce (0.16 of 255 on average).
  Longer runs, several at once and other scenarios were not tried there. (2) One run of about 150 ended with an access violation within a second of its start, not seen again in 40 starts.
  Frame time is that of Direct3D: cruise 4.95 ms (4.90, median of seven rounds), battle 7.2 ms (7.1, three rounds).
  A video and a larger window (1280 × 960) look right as well. Changing the mode of the window in the
  menu and back gives the same pictures, to the pixel, as a start in that mode. Not tried: full screen in another mode than that of the desktop.
- **Sound** (`tools/regress.py --sound` records a run in real time without a sound device): against the last build with Miles, which played into a fake device,
  the whole of cruise and battle is within 0.1 dB, motorcycle 0.3 and menu 0.5. Single seconds differ by about as much as between two runs of one build. The
  songs are not in that comparison, as DirectMusic would need a real device; they were compared with it on their own. The three videos of the start play in
  the game with picture and sound. With sound on, the random numbers depend on when sounds are loaded, so the lines of such runs do not repeat.
  Nobody has listened to it yet, and no real sound device was opened.
- **Two players** (scenario `twoplayers`, as a network game would have it) equals retail with the three compilers. The first player has the whole window
  although the layout is split: that is retail's own behavior, see `docs/BUGS.md`.
- **Network games** (scenarios `lan_*`: two instances on this computer go through the menus into one race and take turns, so each run repeats): MSVC, clang and gcc
  give the lines of retail on both sides; so does clang in `lan_battle`, over a whole Capture The Flag of five minutes up to the table of results. The client leaves, the host
  leaves, the host is gone without a word: the other side says so and goes on. `lan_battle` takes 14 minutes with three compilers at once, so it runs at the end of a phase, the others always.
  Every packet of these games goes out in the same frame as retail's with the same bytes, except the port and bytes that nothing sets (alignment, what follows the
  end of a text, the filling of the last encrypted block). `packets.txt` in the folder of an instance has them as they are before the encryption. Retail's lines and packets are in
  `build/reference_lan`. Retail has to take turns for them: its harness needs `WaitForTurn` and `NotePacket` of `regress.cpp`, and `gethostname`, `sendto` and
  `netPacket::MakeDigest` (0x005E6D20) replaced. Retail and the port were also seen to play with each other (`--joins=EXE`).
- **Test runs without `--shots` draw no pixels** (the card was what limited them). What is drawn is only tested with pictures, and times are only true with them.
- **Graphics card of the runs:** "environment" in `local.json` keeps test runs away from the card that draws the desktop.
- **Arithmetic:** the retail code runs the x87 in single precision, so each operation rounds as in SSE2. What differs: the order in which the original
  compiler adds and multiplies (the steps of a loop it unrolled can each have their own), quotients by a constant, which it turns into products with the rounded
  reciprocal, results of the C library that it uses before they are rounded (`Unrounded`, `OneMinusCos` in `mathutil.h`), asin, acos and exp of its library
  (`Asin`, `Acos`, `Exp`), and what runs before the device exists, in double precision. In the order of a sum it does not follow the source; most often it
  comes out as z, y, x, so the shared products are written that way. Where retail calls a product instead of inlining it, the order is that of the one copy
  in the program: `Transform` 231, 123, 123; `Dot` with a matrix 231, 132, 132; `Mag` and `Mag2` 123.
- **Finding a difference:** compare with retail's lines, then mix objects of the VC7 and the clang build until one file is left, then look at the raw
  numbers of both. Those tools are private scripts in `build/`, as are the lists of orders read from the code of both compilers.
- **AddressSanitizer:** preset `asan`. Beside `mc2.exe` it needs `clang_rt.asan_dynamic-i386.dll`. `ASAN_OPTIONS=continue_on_error=1` and `COE_LOG_FILE=asan.txt` put the findings into the folder of the run. What is left is open in
  `docs/BUGS.md`. Its heap places objects elsewhere, so its drives need not equal the other builds. Battle does not, and changes with the pattern that fills
  new memory (`max_malloc_fill_size=0`): something reads memory that was never set. Not found yet.
- **Fixed addresses:** the modern builds link without ASLR, as retail. With it a third of the police runs differed, without it none of 24.
- **Modern builds:** `cmake --preset msvc`, `clang` or `gcc`, then `cmake --build --preset` the same; the first two with the x86 tools of Visual Studio, gcc with a
  32-bit MinGW on the UCRT (16.2 of WinLibs) in the path. `tools/gamedata.py` has to run first: it takes the font from
  retail. The `cmake` of WinLibs cannot download over https: configure with the one of cmake.org.
- **Linux builds:** presets `linux-gcc` and `linux-clang`, on x86_64 with the 32-bit packages: compiler (`gcc-multilib`, `g++-multilib`) and the development files of X11 or Wayland, OpenGL
  and the sound system for i386, as SDL asks for them.
- **gcc:** takes a read outside an array as proof that it never happens, which turns loops into endless ones. `-Waggressive-loop-optimizations` and
  `-Warray-bounds` find them. Its C++ headers bring float versions of `sin` and the like, which retail does not use: `CMakeLists.txt` keeps them out, except
  where `<algorithm>` comes before `<math.h>`.
- **Reference:** retail's own lines in `build/reference`. The VC7 build of `f40f50b` gives them in all six scenarios, every frame; later ones need not.
  Retail's lines: `tools/regress.py build/retail/mc2.exe --save=build/reference`, with `sweep` for those of the sweep. The sweep is a drive of 600 frames
  through each city at each time of day in each weather, 27 in all. `src/age/vector/sumorder.h` holds the products whose sums need retail's order. 16 drafts still add in another order where
  no scenario shows it (`docs/DECOMP_ERRORS.md`); the sweep of Phase 1 may.
- **Decompilation:** ported up to `7bf2771`: 22 finished functions and 20 better drafts. 423 drafts are left.
  What it commits after that is ported the same way, by function, each finished one checked against the retail code.
- **Linux:** the retail harness runs under Wine (`"launcher": ["wine"]` in `local.json`, with a virtual desktop) and gives the lines of Windows in all six
  scenarios, every frame. So the slow tests can run there.
- **Tools of the old compiler:** `vc7.py`, `retail.py` and `swap.py`, which puts our version of a function into the retail program to name a draft at fault, are
  in the history up to `e3a95ef`. The old compiler reads the source up to `8281c9a`.
- **Retail:** make it in a checkout of `bfbf74c`: since the resource system went, our classes lie differently from retail's, and the harness reads retail's
  objects by our headers. `build/retail/mc2.exe` is a copy that imports `hook.dll`. The DLL holds the same two sources as our builds; the names of the engine get their
  addresses from the operands of our functions that have the retail code. All six scenarios give the same lines in two runs.
- **Races by argument:** `-nofe -level=CITY -race=NAME`. Main reads `NAME.rinf` before the archive is open, so the runner puts it into the folder of the run;
  without it every race is of type roam, in retail too. `tools/archive.py` lists the 255 races.
- **Not in the digests yet:** pedestrians, trains, traffic that is not an active object, police, the menus beyond the number of the screen. Runs are made with
  `-noaudio`, so waits for speech are not covered.
- **Test runs need a real desktop:** on a hidden one Direct3D 9 has no adapter (`GetDeviceCaps` gives `D3DERR_NOTAVAILABLE`) and the program crashes in
  `ListAdapters`. So the window stays behind the others until OpenGL replaces Direct3D.
- **Open for OpenGL:** the Raspberry Pi 4 offers OpenGL 3.1 and OpenGL ES 3.1, not 3.3 core. Decide at Phase 6 with the renderer's real needs.
- **Blocked:** nothing.
