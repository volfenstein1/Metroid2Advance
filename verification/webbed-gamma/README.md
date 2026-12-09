# Webbed Gamma and the 19-Metroid save

The replay starts at the hunting grounds pillar with 20 Metroids, 94 energy and 55 of 70 missiles. Samus returns through the cleared Alpha chamber, follows its right wall into the roof tunnel and drops through the husk in the next room. She rolls into the passage beneath it and bombs through the webs to reach the Gamma. [Hunt inputs](route.txt)

The Gamma evolves, attacks with lightning and takes ten missile hits. The confined chamber and respawning webs absorb several shots; Samus finishes with 10 energy and 27 missiles. On the return, two timed bomb jumps lift her through the shaft beneath the husk. She follows the roof tunnel back, descends the long shaft and saves at the hunting grounds pillar. [Checkpoint assertions](compare.c)

## Run the comparison

From the project root, this command reconstructs all preceding saves from a fresh file before running the new checkpoint:

```sh
make -C gba -o build/metroid2.gba check-webbed-gamma
```

The checkpoint is also included in `make -C gba check`. The verifier compares the centered 160 × 144 playfield and gameplay state on every frame, follows bank `$0B` spawn `$44` through ten single-health losses and verifies the defeat after a cold boot. [Replay harness](../replay.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 4,410 | Samus reaches (2831, 980); Gamma spawn `$44` has ten health. |
| 4,430 | The Alpha begins evolving into a Gamma. |
| 4,556 | The Gamma's evolution finishes. |
| 4,596 | A lightning attack requests sound `$14`. |
| 5,004 | The scrolling web blast reproduces the original's pixels after the rendering fix below. |
| 5,122 | The first missile hit lowers health to nine. |
| 5,762 | The tenth hit defeats the Gamma and the HUD changes to 19. |
| 6,741 | Spider Ball reaches (2688, 945) beneath the husk. |
| 6,869 | The first bomb jump lifts Samus to (2699, 924). |
| 7,010 | The second bomb jump lifts her to (2699, 884). |
| 7,540 | Samus re-enters the roof tunnel at (2598, 788). |
| 10,736 | Start is accepted at (3756, 3228), with 10 energy and 27 missiles. |

## Cold boot

All 8,192 World battery bytes match the beginning of GBA SRAM before both emulator cores are replaced. File 1 restores 19 Metroids, Plasma Beam, both Energy Tanks and the Gamma defeat at file 1 offset `$1084`. The webbed Alpha and the two earlier hunting grounds Gamma defeats also persist. [Reload inputs](resume.txt)

The 4,590-frame reload replay passes the Gamma's original spawn and waits at (2858, 980). The enemy remains absent, the fight stays inactive and Samus retains 27 missiles and six energy.

## Rendering fix

Before the fix, frame 5,004 differed at eight pixels on playfield row 26, X 81–84 and 89–92. The original had cleared the web, while the GBA retained white or gray pixels along its old edge. [World frame before the fix](world-frame-5004.png) · [GBA frame before the fix](gba-frame-5004.png)

The four background entries of a block blast reached GBA video memory separately after the HBlank wait. The bottom pair could arrive after the next scanline began drawing. The renderer now prepares all four entries before waiting and writes them together immediately after the wait. The translated gameplay routine still performs its original RAM writes and register changes. The same handling covers the three block-animation patterns. [Renderer](../../gba/src/video.c) · [Translator](../../gba/tools/translate.py)

## Verified build

The focused hunt and cold-boot replay passed in libmgba 0.10.5. Workspace and empty-directory builds produced the same 831,089-byte cartridge with SHA-256 `a560868604331b45f9620911880dc669598225a97d15c6dd1eb11212e7f22d05`.

`make -C gba -j4 check` passed against this cartridge, including every preceding checkpoint, all three gameplay-delay regressions, the standing jump and the first passage. Physical GBA verification remains pending.
