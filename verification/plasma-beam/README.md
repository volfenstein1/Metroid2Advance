# Plasma Beam and the 24-Metroid save

The route opens file 1 at the Space Jump pillar with 25 Metroids and seven missiles. Samus crosses the cleared Gamma arena, shoots down through the sand and collects an Autoad drop and missile tank in the lower corridor. She defeats the Gamma to the west, opens the missile door and breaks the Chozo orb to collect Plasma Beam. On the way back she uses the beam against the Autoads and Space Jumps through the sand and up the Autrack shaft to the pillar. [Route inputs](route.txt) · [Area guide](https://omegametroid.com/metroid-ii-return-of-samus-walkthrough/the-complex-gamma-metroids/#beam-weaponry)

## Run the comparison

Run this command from the project root against the existing cartridge. It replays the preceding checkpoints from a fresh file. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba -j4 check-plasma-beam
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It checks the missile pickups, ten Gamma hits, five missiles spent opening the door, Plasma Beam pickup and file 1 save. [Checkpoint assertions](compare.c)

## World checkpoints

Frames are counted from when file 1 reopens with 25 Metroids.

| Frame | Observation |
| ---: | --- |
| 913 | Samus reaches the sand floor at (1411, 2516). |
| 1,228 | She reaches (1411, 2708) through the opening. |
| 1,594 | An Autoad drop raises ammunition from seven to 12. |
| 1,743 | The tank raises ammunition to 22 and capacity from 60 to 70. |
| 2,536–2,658 | The Alpha evolves into a Gamma with ten health. |
| 3,124 | The tenth missile hit defeats the Gamma and the HUD changes to 24. |
| 4,606 | Five missiles open the Plasma Beam door. Seven missiles remain. |
| 4,765 | An Ice Beam shot breaks the Chozo orb. |
| 4,820 | Samus collects Plasma Beam at (95, 2632). |
| 5,776 | Samus clears the Autoad corridor with Plasma Beam and has 12 missiles. |
| 6,652 | Space Jump brings Samus back above the sand at (1410, 2516). |
| 8,117 | Start is accepted at the pillar at (1207, 1420) with 24 energy and 12 of 70 missiles. |

## Cold boot

All 8,192 World battery bytes match GBA SRAM. File 1 restores 24 Metroids, Plasma Beam as the active weapon, 24 energy and 12 of 70 missiles. The Gamma defeat, opened door and collected missile tank persist at save offsets `$1147`, `$1169` and `$1170`. Samus fires a Plasma projectile on frame 2 after reloading and steps off the pillar by frame 36. [Reload inputs](resume.txt) · [Save comparison](../replay.c#L179)

## Verified cartridge

The focused replay and full `check` suite passed. The 8,177 route frames and 36 cold-boot frames matched in libmgba 0.10.5. Verification used the existing 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
