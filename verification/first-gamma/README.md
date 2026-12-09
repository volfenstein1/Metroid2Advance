# First Gamma and western ruins save

File 1 starts at the western pillar with the Varia Suit, 32 Metroids and eight missiles. Samus crosses the ruins to collect two five-missile Senjoo drops, then returns to save with 18 missiles. On the hunt she follows the ceiling above the acid pools, defeats the first Gamma and climbs back through the upper shaft exit. [Ammunition run](supplies.txt) · [Hunt and return](route.txt) · [Return to the arena after reload](resume.txt)

## Run the comparison

Run the following command from the project root against the existing GBA cartridge. The target replays the preceding checkpoints from a fresh file before starting the ammunition run. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba -j4 check-first-gamma
```

The harness compares the centered 160 × 144 playfield on each frame and checks position, pose, transitions, inventory, and music. During the encounter it also compares the Gamma and its lightning, the evolution and combat timers, and the sound effect choices. [Replay harness](../replay.c) · [Checkpoint assertions](compare.c)

## World checkpoints

Frames start at zero each time the harness opens file 1 in fresh emulator instances.

| Recording | Frame | Observation |
| --- | ---: | --- |
| Ammunition | 2,463 and 2,611 | The two Senjoo drops raise ammunition from eight to 13 to 18. |
| Ammunition | 6,028 | Samus has saved on the western pillar at (397, 1340) with 32 Metroids, 13 energy and 18 of 60 missiles. |
| Hunt | 4,577 | Spawn `$54` in bank `$0B` appears as an Alpha with ten health. |
| Hunt | 4,602–4,725 | Fight music starts at (3881, 3476). The sprite alternates between Alpha and Gamma. On frame 4,725 the Gamma becomes active and the working flag at `$C554` becomes `$04`. |
| Hunt | 4,781 | The Gamma creates lightning in the next enemy slot and plays noise effect `$14`. |
| Hunt | 4,747 · 4,795 · 4,825 · 4,849 · 4,873 · 4,933 · 4,953 · 4,975 · 5,013 · 5,035 | All ten missiles hit. The final hit plays the defeat effect, leaves eight missiles and changes the working flag to `$02` and the HUD to 31. Samus still has 13 energy. |
| Hunt | 10,501–10,556 | Start activates the western pillar and writes the save. Samus has seven energy after climbing back past the shaft enemies. |
| Reload | 4,617–4,737 | Samus crosses the evolution trigger and waits inside the empty arena. The Gamma stays absent. |

## Cold boot

The verifier compares all 8,192 World battery bytes with the corresponding GBA SRAM. File 1 reopens with 31 Metroids, seven energy, eight of 60 missiles, the Varia Suit, Spider Ball, Bombs, Ice Beam and one Energy Tank. File byte `$1094` changes from `$FF` to `$02`, which reloads at `$C994` and becomes the working spawn flag when Samus re-enters the arena. [Gamma placement](../../references/M2RoS/SRC/maps/enemyData.asm) · [Save routine](../../references/M2RoS/SRC/bank_001.asm)

## Verified cartridge

The focused replay and the full `check` suite passed in libmgba 0.10.5 using the existing 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`. All 21,321 new frames matched.
