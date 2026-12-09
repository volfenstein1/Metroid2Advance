# Second Gamma and the 28-Metroid save

File 1 starts at the western ruins pillar with 31 Metroids, seven energy and eight missiles. The verifier runs the existing Senjoo supply recording twice, reopening the file after each run. The two runs bring ammunition to 28. [Supply inputs](../first-gamma/supplies.txt) · [Hunt, refill and return](route.txt)

## Run the comparison

Run the following command from the project root against the existing GBA cartridge. The target starts a fresh file and replays the preceding checkpoints before loading the 31-Metroid save. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba -j4 check-second-gamma
```

The verifier compares the centered 160 × 144 playfield on each frame and checks recorded game state, including missile damage, the Gamma evolution and lightning, the energy refill, and the two sand passages as they open and regenerate. [Replay harness](../replay.c) · [Checkpoint assertions](compare.c)

## World checkpoints

Hunt frames are measured from reopening the second supply save with 28 missiles and seven energy.

| Frame | Observation |
| ---: | --- |
| 3,357 | Five missile hits defeat the Alpha at spawn `$53` in bank `$0B`. The HUD reads 30 and 23 missiles remain. |
| 7,987 | Five more hits defeat the Alpha beyond the eastern sand passage, spawn `$56`. The HUD reads 29 and 18 missiles remain. |
| 16,001–16,125 | At (1222, 3697), spawn `$55` alternates between Alpha and Gamma sprites before the fight begins. |
| 16,166 | Lightning appears in the second enemy slot and plays noise effect `$14`. |
| 16,649 | The tenth missile hit defeats the Gamma. The HUD reads 28 and eight missiles remain. Samus had five energy through all three fights. |
| 17,990 | The energy refill at the west end restores energy from five to 199 at (843, 3729). |
| 31,704–31,759 | Samus saves at the western pillar at (397, 1340) with 197 energy after taking a hit on the climb out. |

## Cold boot

The verifier compares all 8,192 World battery bytes against GBA SRAM. File 1 reloads with 28 Metroids, 197 energy, eight of 60 missiles, the Varia equipment and one Energy Tank. Cartridge save offsets `$1093`, `$1095` and `$1096` each change from `$FF` to `$02`. Those defeat flags are restored in the working table for bank `$0B` during the return. Samus waits where the first Alpha previously attacked and the chamber stays empty. [Reload recording](resume.txt) · [Enemy placements](../../references/M2RoS/SRC/maps/enemyData.asm)

## Verified cartridge

The focused replay and the full `check` suite passed. All 47,113 new frames matched across the two supply runs, hunt and reload. Verification used libmgba 0.10.5 and the existing 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
