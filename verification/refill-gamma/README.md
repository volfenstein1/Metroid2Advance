# Refill shaft Gamma and the 18-Metroid save

The recording starts at the hunting grounds pillar with 19 Metroids, 10 energy and 27 of 70 missiles. Samus returns through the cleared eastern Gamma passage, takes the middle exit from the shaft below the webbed chambers and crosses into the next long shaft. She descends its safe side and takes the lower west passage to the Gamma beside the energy refill. [Hunt inputs](route.txt)

A downward missile hit gives Samus time to get below the Gamma. She clears the plants with Plasma Beam and bombs, then uses Spider Ball to reach the refill in the right-hand well. It restores her from two energy to 299 while the Gamma still has nine health. After climbing back into range, she finishes the fight with ten hits in total. The route uses 26 missiles and ends with one remaining.

Samus climbs out through the upper east passage, returns up the long shaft and crosses back to the lower passage beneath the cleared eastern chamber. She bombs through the floor from below and returns to the hunting grounds pillar, saving with 18 Metroids and 199 energy. [Checkpoint assertions](compare.c)

## Run the comparison

This target reconstructs the earlier saves from a fresh file before running the new checkpoint:

```sh
make -C gba -o build/metroid2.gba check-refill-gamma
```

The checkpoint is also included in `make -C gba check`. On every frame, the verifier compares gameplay state and every pixel in the centered 160 × 144 playfield. It checks the Gamma's evolution, each health loss, the energy refill, the save prompt and the defeated spawn after a cold boot. [Replay harness](../replay.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 5,298 | Bank `$0C` spawn `$40` begins evolving from Alpha to Gamma. |
| 5,424 | The evolution finishes. |
| 5,438 | A downward missile hit lowers its health to nine. |
| 6,534 | Samus has two energy before touching the refill. |
| 6,535 | The refill restores 299 energy at (2275, 2404). |
| 9,227 | The tenth hit defeats the Gamma; the HUD changes to 18. Samus has 203 energy and one missile. |
| 12,376 | The return climb reaches (2420, 340), near the long shaft's upper exit. |
| 16,238 | Start is accepted at (3756, 3228), with 199 energy and one missile. |

## Cold boot

All 8,192 World battery bytes match the beginning of GBA SRAM before both emulator cores are replaced. File 1 restores 18 Metroids, Plasma Beam, both Energy Tanks and the Gamma defeat at file 1 offset `$10C0`. The webbed Alpha, webbed Gamma and the two earlier hunting grounds Gamma defeats also persist.

The 5,466-frame reload recording returns through the middle passage and waits at (2148, 2180), where the fight had been active. Bank `$0C` spawn `$40` stays absent, its live flag remains defeated and the fight never starts. Samus retains 195 energy and one missile. [Reload inputs](resume.txt)

## Verified cartridge

All 16,298 hunt frames and 5,466 cold-boot frames passed in libmgba 0.10.5. The existing native code handles this route. Rebuilding produces the same 831,089-byte cartridge as the preceding checkpoint, with SHA-256 `a560868604331b45f9620911880dc669598225a97d15c6dd1eb11212e7f22d05`.

`make -C gba -j4 check` passed with this checkpoint included, along with every preceding checkpoint, all three gameplay-delay regressions, the standing jump and the first passage. Physical GBA verification remains pending.
