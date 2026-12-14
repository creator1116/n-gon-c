# Building n-gon for the 3DS (Windows)

The 3DS build has been compiled against the devkitPro headers (`tools/check_3ds.sh`). It has not yet been linked or run anywhere: these steps are the first time it is. Report what happens at each step (copy the error text) and the next turn fixes it.

## 1. Install devkitPro (once)

1. Download the devkitPro installer for Windows: https://github.com/devkitPro/installer/releases (the latest `devkitProUpdater-*.exe`).
2. Run it. On the component screen tick **3DS Development** (it brings devkitARM, libctru, citro3d, citro2d and the 3DS tools). Keep the default folder `C:\devkitPro`.
3. When it finishes, open **devkitPro → MSYS2** from the Start menu. Everything below is typed in that window.

Check it worked:

```
echo $DEVKITARM
arm-none-eabi-gcc --version
```

The first should print `/opt/devkitpro/devkitARM`, the second a version line. If citro2d is missing later, install it with `pacman -S 3ds-dev`.

## 2. Build

Unzip `n-gon-c.zip` somewhere without spaces in the path, for example `C:\ngon`. In the MSYS2 window:

```
cd /c/ngon/n-gon-c
make -f Makefile.3ds
```

The result is `n-gon.3dsx` in the same folder. `make -f Makefile.3ds clean` starts over.

## 3. Run

**On a 3DS with custom firmware and the Homebrew Launcher:** copy `n-gon.3dsx` to `sdmc:/3ds/n-gon/` on the SD card, start the Homebrew Launcher, pick n-gon.

**In an emulator (Azahar, the Citra successor):** File → Load File → `n-gon.3dsx`.

Settings and progress are saved to `sdmc:/3ds/n-gon/localStorage.txt`.

**Sound (turn 432):** copy the `assets/sounds` folder to `sdmc:/3ds/n-gon/sounds/` (downpour's files; the .m4a is not needed, the .mp3 next to it is read instead). Sound needs the DSP firmware dump (`sdmc:/3ds/dspfirm.cdc`, made once with the DSP1 homebrew); without it the game runs silent. Not yet run on hardware.

## Controls

| Input | In play | In menus (title, pause, drafts, difficulty) |
|---|---|---|
| Circle pad | move; up jumps, down crouches | |
| B | jump | |
| R / ZR | fire | |
| L / ZL | field | |
| C-stick (New 3DS), or D-pad | aim | D-pad: move the selection / slider |
| Touch screen | aim from the bottom screen's centre | tap = click |
| Touch screen, the button at the bottom | types the current field's key sequence (e.g. `v > v < ^ ^ v` for the molecular assembler) | none (a field with no sequence shows no button) |
| A | | confirm / start a run |
| X | next gun | research |
| Y | previous gun | cancel / randomize |
| START | pause | resume |
| SELECT | hide / show the frame meter | hide / show the frame meter |

The banned-levels box on the title's bottom screen opens the system keyboard when tapped.

## What to look for first

- **Upside-down picture:** if the game world (or the title text) is upside down while the HUD text is the right way up, rebuild with `make -f Makefile.3ds CFLAGS+=-DNGON_3DS_CANVAS_FLIP=1`. That orientation could not be checked without hardware.
- **"dropped N" in red, bottom-left of the bottom screen:** the frame had more shapes than citro2d's buffer holds (16,000) and some were not drawn. Note the level and what was on screen.
- **Speed:** the Old 3DS CPU is slow; a New 3DS runs the game's logic about 3x faster. Report the model and whether it keeps 60 fps. The frame meter (below) gives the numbers.

## Frame meter (turn 457)

Two yellow lines along the top of the bottom screen, averaged over the last 60 drawn frames (SELECT hides them):

    sim 4.1 x1.00 draw 9.3
    wait 3.1 pres 0.4 58fps max 21

- `sim`: ms of game logic per drawn frame; `x1.00`: logic steps per drawn frame (the logic always runs 60 steps a second; x2.00 means the screen is at 30 fps and each drawn frame carries two steps).
- `draw`: ms the CPU spends building the frame's shapes.
- `wait`: ms waiting for the GPU to finish the last frame or for the screen's refresh. High wait with low sim + draw means the GPU is the limit.
- `pres`: ms to hand the frame to the GPU.
- `fps`, `max`: drawn frames a second and the longest frame (ms).

60 fps needs sim + draw + pres under about 16.7 ms. Every 5 seconds a line (with the level's name) is added to `sdmc:/3ds/n-gon/frametime.txt`; that file is the thing to send back, with the console model (Old or New 3DS) and the levels played. On a New 3DS the game turns on the 804 MHz mode and the L2 cache at start (`osSetSpeedupEnable`).
- **Crashes:** the Luma3DS crash screen's top lines (or the emulator's log) are what's needed.

## Not on the 3DS (yet)

- The "saturation" screen effect (it reads drawn pixels back) is skipped.
- "difference" blending uses the GPU's subtract, the same approximation the PC's GPU path uses.
- No screenshots, no autoplay screenshot aids.


## Testing mode (turn 431)

The bottom screen shows a TESTING bar while you play. Tap it to turn testing mode on or off (same rules as the T key: after the first lore entry, difficulty 5 or lower). While on, a keypad of 8 x 3 keys appears under the bar; each key sends that testing key (see BUILD_PC.md). The warp menu (key 9) draws its list on the bottom screen: D-pad up / down scrolls, a tap loads the level, "cancel" leaves. Compile-checked only; not run on hardware.
