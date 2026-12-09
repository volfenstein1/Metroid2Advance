# Western Gamma and the 22-Metroid save

The replay starts at the Space Jump pillar with 23 Metroids remaining, 237 energy, 12 missiles and Plasma Beam. Samus climbs out through the ruins roof, crosses the Yumee corridor and takes the middle exit from the approach shaft. She passes the hunting grounds pillar, descends the next shaft and takes its first west exit. [Hunt inputs](route.txt)

The Alpha evolves into a Gamma and attacks with lightning. Ten missile hits defeat it, leaving Samus with two missiles and the same 202 energy she had when the fight began. She returns through the west passage, Space Jumps up the shaft and saves at the hunting grounds pillar with 198 energy. [Checkpoint assertions](compare.c)

## Run the comparison

Run this command from the project root against the existing GBA cartridge. The target replays the preceding checkpoints from a fresh file.

```sh
make -C gba -o build/metroid2.gba check-western-gamma
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It follows bank `$0B` spawn `$46` through the transformation, missile hits and defeat. [Replay harness](../replay.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 6,366 | Samus takes the middle exit into the hunting grounds. |
| 7,077 | Samus takes the first west exit from the hunting shaft. |
| 7,327–7,502 | The Alpha evolves into a Gamma and control returns. |
| 7,518 and 7,542 | The first two missile hits land. |
| 7,574 | The Gamma requests its lightning sound. |
| 7,832 | The tenth missile hits. The Gamma's health reaches zero and the HUD changes to 22. |
| 9,235 | Start is accepted at (3756, 3228) with 198 energy and two of 70 missiles. |

## Cold boot

The verifier compares all 8,192 World battery bytes against GBA SRAM before starting fresh emulator cores. File 1 restores 22 Metroids, Plasma Beam, both Energy Tanks and the western Gamma defeat at save offset `$1086`. On the 840-frame return trip Samus reaches (2014, 2708), and the Gamma stays absent. [Reload inputs](resume.txt)

## Verified cartridge

The focused replay and full `check` suite passed in libmgba 0.10.5. All 9,295 hunt frames and 840 cold-boot frames matched. Verification used the existing 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
