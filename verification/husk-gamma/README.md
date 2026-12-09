# Husk Gamma and the 17-Metroid save

The recording starts at the hunting grounds pillar with 18 Metroids, 199 energy and one of 70 missiles. Samus replenishes missiles outside the ruins, returns through the cleared eastern Gamma passage and uses the energy refill beneath the cleared Gamma shaft. She climbs the next western shaft and takes its upper west exit into the next Gamma chamber. [Hunt inputs](route.txt)

The husk has a narrow opening through its center. Samus aligns beneath it and uses vertical Space Jumps to reach the fighting platform. Ten missile hits defeat bank `$0B`, spawn `$41`. The HUD changes to 17. Samus returns through the pipe shafts, climbs between the spiked walls and saves at the hunting grounds pillar with 133 energy and 30 missiles. [Checkpoint assertions](compare.c)

## Run the comparison

This target reconstructs the earlier saves from a fresh file before running the new checkpoint:

```sh
make -C gba -o build/metroid2.gba check-husk-gamma
```

The checkpoint is included in `make -C gba check`. Every frame compares gameplay state and every pixel in the centered 160 × 144 playfield. The verifier checks the evolution, ten separate health losses, the counter, save prompt, inventory and persistent defeat flags. [Replay harness](../replay.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 6,699 | The missile supply run has restored all 70 missiles. |
| 14,752 | After the energy refill and return climb, Samus has 283 energy and 63 missiles. |
| 21,240 | Bank `$0B` spawn `$41` first appears in the enemy slots. |
| 21,261 | The Gamma evolution begins. |
| 22,259 | Samus has passed upward through the husk at (3530, 572). |
| 22,477 | The first missile hit lowers the Gamma's health to nine. |
| 23,159 | The tenth hit defeats it. Samus has 149 energy and 34 missiles; the HUD shows 17. |
| 39,680 | Start is accepted at the pillar, (3756, 3228), with 133 energy and 30 missiles. |

## Cold boot

All 8,192 World battery bytes match the beginning of GBA SRAM before both emulator cores are replaced. File 1 restores 17 Metroids, Plasma Beam, both Energy Tanks and the Gamma defeat at file 1 offset `$1081`. Earlier hunting grounds defeats remain saved.

The 16,151-frame reload recording returns through the cleared refill shaft, enters the Gamma chamber and passes through the husk again. It ends on the empty fighting platform at (3637, 660), with 191 energy and 23 missiles. Spawn `$41` stays absent, its live flag remains defeated and the fight never starts. [Reload inputs](resume.txt)

## Fourth quake correction

This checkpoint does not trigger a quake. The World ROM's threshold table at `08:7EDE` contains `46 42 34 24 23 21 14 13 12 09 01 FF`. The internal count is eight higher than the HUD count: this defeat changes it from `$26` to `$25`. The next threshold is `$24`, corresponding to 16 on the HUD. The verifier checks that the quake timer and screen shake remain zero throughout the hunt. This corrects the earlier roadmap's prediction of a quake at 17. [Threshold routine](../../references/M2RoS/SRC/bank_008.asm)

## Verified cartridge

All 39,740 hunt frames and 16,151 cold-boot frames match in libmgba 0.10.5. The native code is unchanged. Rebuilding produces the same 831,089-byte cartridge as the preceding checkpoint, with SHA-256 `a560868604331b45f9620911880dc669598225a97d15c6dd1eb11212e7f22d05`.

`make -C gba -j4 check` passed with this checkpoint included, along with every preceding checkpoint, all three gameplay-delay regressions, the standing jump and the first passage. Physical GBA verification remains pending.
