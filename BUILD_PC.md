# Building and running the PC version

The port is C (C99), not C++: build it with a C compiler (gcc or clang). It needs SDL2 (2.0.18 or newer).

STATUS (turn 321): a playable first version. It runs n-gon's real game: the title screen, a run started exactly as
n-gon starts one, level after level, the upgrade choice screen (techs, guns, fields; research and cancel), pausing
(with your tech listed), death and the return to the title 5 seconds later, and your settings saved in
ngon_localStorage.txt beside the program. On screen: health, energy, your guns and their ammo, the level and
difficulty.
DRAWN AS n-gon DRAWS (turns 322-323): the player's skin (gradient body, eye, legs and joints, hit flicker), mobs (their
fill and stroke), blocks, the map (over the rest), bullets, explosions and effects, the laser (dashed, fading
reflections, the lens glow, thick beams in their callers' styles), the field emitter's arc, each level's colours,
the cursor, power-up icons in descriptions. NOT YET: the other fields' visuals, many mob-specific effects (shields,
mob lasers, special looks), choosing the difficulty (it is the default, 2), the pause menu's controls (sliders, spawn buttons,
dropdowns), experiment mode's grid, the story console, sound.

## Linux (Debian / Ubuntu)
    sudo apt install build-essential libsdl2-dev
    make ngon          # the PC program
    ./ngon
## macOS
    xcode-select --install
    brew install sdl2 pkg-config
    make ngon && ./ngon
## Windows (MSYS2)
    1. Install MSYS2 from https://www.msys2.org and open the "MSYS2 UCRT64" terminal.
    2. pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-SDL2 mingw-w64-ucrt-x86_64-pkgconf make
    3. cd to the unzipped n-gon-c folder, then: make ngon && ./ngon.exe

Controls (n-gon's defaults): W A S D move / jump / crouch, mouse aim, left click or F fire, right click or Space
field, Q / E or the mouse wheel switch guns, P pause, Esc quit. Choice screen: 1-9 or click a card, R research,
C cancel. Title: Enter or click starts a run.

A scripted smoke run with screenshots (no window needed):
    SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=software NGON_AUTOPLAY=1300 ./ngon
writes autoplay_*.bmp: the title, a run, a choice screen, the pause screen. NGON_AUTOPLAY_LEVEL=<level> builds that
level armed with the nail gun, grenades and laser; NGON_AUTOPLAY_LEVEL=arena is a flat test floor with six mobs; NGON_AUTOPLAY_FIELD=<0-10> holds that field (NGON_AUTOPLAY_RELEASE=1 lets go of the field button, so field 4 prints; NGON_AUTOPLAY_MODE=<0-3> sets its print mode);
NGON_AUTOPLAY_POUND=1 (with field 10) types Up Up Down Down for the grappling hook's ground pound.
NGON_AUTOPLAY_MINE=<frame> (with NGON_AUTOPLAY_LEVEL=dungeon) drops the boss's laserMine at that frame and writes mine_-01/001/003/260.bmp: n-gon's ReferenceError frame loss.
Every key press is also passed to the current field (n-gon's m.fieldEvent), so field key combos work on PC.

Sound (turn 432): SDL audio at 44.1 kHz. downpour's files are read from `assets/sounds/` beside the executable (or in the working directory). `NGON_NOSOUND=1` runs without audio. The 14-minute rain track is an m4a in n-gon; `tools/convert_sounds.sh` (ffmpeg) made the mp3 the port reads, which ships in assets/sounds.

Construction mode (turn 432): `NGON_CONSTRUCT=1 ./ngon` makes the first level n-gon's `level.template` room, which turns construction mode on. Press T (testing mode needs the first lore entry). Left-drag adds a map piece, right-drag a block, middle-click writes a random-mob line, the mouse's forward button writes the raw position; Z undoes the last line; the wheel zooms. The lines (C calls such as `spawn_mapRect(125, -300, 150, 125);`) show in the box at the bottom right, print on stdout and go to the clipboard.

Testing mode: press T (after the first lore entry, difficulty 5 or lower). The testing keys are listed in the in-game console while it is on: - = zoom, ` 1-5 power-ups at the mouse, 6 body, 7 mob, 8 boss, 9 warp menu, F field, G guns, H immunity, N health, Y tech, B rerolls, R teleport, U next level, J kill mobs, L hide the HUD, X die.
The test suite needs no SDL: make headless && ./ngon_headless (about 3 min; 5,941 checks).

## Boss screenshots next to n-gon (turn 346)

    SDL_VIDEODRIVER=offscreen SDL_RENDER_DRIVER=software NGON_AUTOPLAY=460 NGON_AUTOPLAY_LEVEL=arena NGON_AUTOPLAY_BOSS=quasarBoss ./ngon

saves boss_quasarBoss_150.bmp, _310.bmp and _450.bmp (one simulation frame per drawn frame in autoplay). The same
scene in n-gon itself: lay out n-gon's index.html, style.css, js/*.js and lib/matter.min.js in one folder, then

    python3 tools/js_boss_shots.py <that folder> <out dir> quasarBoss [more names]

(needs Playwright and Chrome).

## Windows from Linux (turn 439)
    sudo apt install mingw-w64
    # SDL2-devel-2.30.9-mingw.tar.gz from https://github.com/libsdl-org/SDL/releases, unpacked; SDL2W = its x86_64-w64-mingw32 folder
    make ngon.exe SDL2W=/path/to/SDL2-2.30.9/x86_64-w64-mingw32
Copy SDL2.dll from $(SDL2W)/bin beside ngon.exe. The URL images fall back to the built-in bytes on Windows (the fetch
quotes the URL for a POSIX shell).

## Timing (turn 439)
NGON_PROFILE=1 turns vsync off and, every 300 presented frames, prints the mean and worst frame time with the canvas
state (umbra, lighter) and the level to stderr and ngon_profile.txt. NGON_SHFULL=1 makes every shadow pass use the
whole screen (the turn 438 cost), for comparison.
The same line carries the frame meter's split (turn 457: sim ms and steps per drawn frame, draw, wait, present); with
NGON_SCREEN=3ds the meter is also drawn on the bottom screen, as on the 3DS (BUILD_3DS.md).
