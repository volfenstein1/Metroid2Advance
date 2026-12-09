# Eastern Gamma and the 21-Metroid save

The replay starts at the hunting grounds pillar with 22 Metroids, 198 energy and two missiles. Samus returns through the approach shaft and Yumee corridor to the ruins exterior. She clears the sand below the ledge to refill to 70 missiles, then returns to the hunting grounds through the middle exit. [Hunt inputs](route.txt) · [Area guide](https://omegametroid.com/metroid-ii-return-of-samus-walkthrough/the-complex-gamma-metroids/)

From the hunting shaft Samus uses Spider Ball to enter the eastern passage below the cleared western branch. The Alpha evolves into a Gamma, attacks with lightning and takes ten missile hits. Samus returns through the hunting shaft and saves at the pillar with 122 energy and 60 missiles. [Checkpoint assertions](compare.c)

## Run the comparison

Run this command from the project root against the built GBA cartridge. The target replays the preceding checkpoints from a fresh file.

```sh
make -C gba -o build/metroid2.gba check-eastern-gamma
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It follows bank `$0B` spawn `$4F` from evolution through defeat. [Replay harness](../replay.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 3,336 | Samus reaches the refill at (1575, 2692) with 70 of 70 missiles. |
| 6,699 | The middle passage leads back to the hunting grounds. |
| 7,838 | Samus enters the east passage at (1010, 3460). |
| 7,922–8,046 | The Alpha evolves into a Gamma and control returns. |
| 8,150 | The Gamma requests its lightning sound. |
| 8,370 | The tenth missile hit defeats the Gamma. The HUD changes to 21. |
| 10,182 | Start is accepted at (3756, 3228) with 122 energy and 60 missiles. |

## Cold boot

The verifier compares all 8,192 World battery bytes against GBA SRAM before starting fresh emulator cores. File 1 restores 21 Metroids, both Energy Tanks, Plasma Beam and the two hunting grounds Gamma defeats at offsets `$1086` and `$108F`. On the 1,111-frame return trip Samus reaches (2959, 2708) and the eastern Gamma stays absent. [Reload inputs](resume.txt)

## Verified cartridge

The focused replay and full `check` suite passed in libmgba 0.10.5, including the gameplay-delay regressions. All 10,242 route frames and 1,111 cold-boot frames matched. Verification used the 830,053-byte GBA cartridge with SHA-256 `e5c718392f513ba44872efb57b9ad846eb3af7b92d6572c95ee4ce9777b5f8cb`.
