# Webbed Alpha and the 20-Metroid save

The replay starts at the hunting grounds pillar with 21 Metroids, 122 energy and 60 of 70 missiles. Samus returns to the cleared eastern Gamma chamber, bombs the floor near its entrance and takes the right passage below it. She uses Space Jump to reach the upper exit of the next shaft and clears the webs with Plasma Beam. [Hunt inputs](route.txt)

The Alpha takes five missile hits. Samus loses 24 energy during the fight. She goes back down the shaft, uses Spider Ball to plant a bomb beneath the floor she opened earlier and crawls back above it. She returns to the hunting grounds pillar with 94 energy and 55 missiles. [Checkpoint assertions](compare.c)

## Run the comparison

Run this command from the project root against the built GBA cartridge. The target replays the preceding checkpoints from a fresh file.

```sh
make -C gba -o build/metroid2.gba check-webbed-alpha
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It checks both blasts, follows bank `$0B` spawn `$43` through the five hits and verifies that the defeated Alpha stays absent after a cold boot. [Replay harness](../replay.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 1,269 | A bomb opens the floor in the cleared eastern chamber. |
| 1,380 | Samus comes to rest in the passage below at (2880, 2772). |
| 1,826 | The east passage leads to the next shaft. |
| 2,746 | Samus takes the upper exit into the webbed chamber. |
| 2,891 | The Alpha spawns with five health. |
| 3,143 | The fifth missile defeats the Alpha and the HUD changes to 20. |
| 4,425 | A second blast opens the floor from below. |
| 4,469 | Spider Ball brings Samus back above the floor at (2875, 2708). |
| 6,027 | Start is accepted at (3756, 3228) with 94 energy and 55 missiles. |

## Cold boot

The verifier compares all 8,192 World battery bytes against GBA SRAM before starting fresh emulator cores. File 1 restores 20 Metroids, Plasma Beam, both Energy Tanks and the three hunting grounds defeats. The Alpha's defeat is stored at file 1 offset `$1083` and the two Gamma defeats at `$1086` and `$108F`. Samus returns to the webbed chamber and waits beyond the Alpha's spawn at (2458, 980). The Alpha stays absent and the fight never starts. [Reload inputs](resume.txt)

## Verified cartridge

The focused replay and full `check` suite passed in libmgba 0.10.5, including all three gameplay-delay regressions. All 6,087 hunt frames and 3,124 cold-boot frames matched. Verification used the 830,053-byte GBA cartridge with SHA-256 `e5c718392f513ba44872efb57b9ad846eb3af7b92d6572c95ee4ce9777b5f8cb`.
