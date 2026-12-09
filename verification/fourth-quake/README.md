# Fourth quake and the 16-Metroid save

From the hunting grounds pillar, Samus refills her missiles, crosses the Complex roof and descends the east exterior wall. Bombs and Spider Ball open the side room containing the third Energy Tank. The exit tunnel contains a missile expansion, raising capacity from 70 to 80. Samus returns through the sand and takes the upper exterior shaft to the remaining Gamma in bank `$0C`, spawn `$41`. [Hunt inputs](route.txt)

The enemy is already a Gamma when it appears. Ten missile hits take the HUD from 17 to 16 and the internal counter from `$25` to `$24`. The fourth quake follows. Samus climbs back through the sand, crosses the roof and returns to the hunting grounds pillar. Start saves with 204 energy and all 80 missiles. [Checkpoint assertions](compare.c)

## Run the comparison

This target reconstructs the earlier saves from a fresh file before running the new checkpoint:

```sh
make -C gba -o build/metroid2.gba check-fourth-quake
```

The checkpoint is the default final hunt in `make -C gba check`. Every input frame compares gameplay state and every pixel in the centered 160 × 144 playfield. The verifier checks the two expansions, ten separate Gamma health losses, the quake timer, screen shake, vertical scroll, audio state, save prompt and persistent flags. Recordings contain only button inputs; the hunt and both passage approaches start from cold boots using cartridge SRAM. [Replay harness](../replay.c)

## World checkpoints

Hunt frames are measured from reopening the 17-Metroid save.

| Frame | Observation |
| ---: | --- |
| 20,075 | The Energy Tank is collected at (1340, 1618), bank `$0E`. Three tanks provide capacity for 399 energy. |
| 20,844 | The missile expansion is collected at (3380, 2196), bank `$09`. Capacity and ammunition become 80. |
| 24,780 | The exterior Gamma appears as sprite `$A3`, with ten health and no evolution cutscene. |
| 24,927 | The first missile hit lowers its health to nine. |
| 25,989 | The tenth hit defeats it. Samus has 279 energy and 56 missiles; the HUD shows 16. The quake timer becomes three. |
| 26,133 / 26,389 | The quake timer drops to two, then one. |
| 26,645 | The timer reaches zero and screen shake starts at `$FE`. |
| 27,153 | Screen shake finishes. |
| 74,288 | Start is accepted at the pillar, (3754, 3228), with 204 energy and 80 missiles. |
| 74,348 | The save sequence is complete. |

## Passage before and after the quake

The same [22,465-frame approach](before.txt) is replayed from both saves. Samus descends the long approach shaft, crosses the lava pool to its west, returns through the winding Morph Ball tunnels and passes the thin bridge into the older cavern. Some of these earlier pools remain hazardous after the fourth quake; the comparison samples the newly opened passage below the husk.

The gate changes its destination as well as the visible route. Bank `$0A`, screen `$84`, uses door `$1A0`. Its first comparison is `90 24 88 01`: at internal count `$24` or below it selects door `$188`, which begins `4A 82` and redirects the left transition to screen `$82`. Otherwise the script selects the mid-level lava table through door `$1E3`. [World door interpreter](../../references/M2RoS/SRC/bank_000.asm#L6178)

| Observation | 17 Metroids, before | 16 Metroids, reloaded |
| --- | --- | --- |
| Gate at (1024, 2180) | Frame 21,827; door `$1A0`, then `$1E3` | Frame 21,826; door `$1A0`, then `$188` |
| Approach endpoint | (726, 2324), bank `$0A` | (214, 2324), bank `$0A` |
| Lava table | `$5480` | `$5480` |
| Acid contact, `$D062` | `$40` | `$00` |
| Energy at endpoint | 48 | 138 |

The different endpoint X coordinates are the World ROM's conditional doorway behavior. Both versions use the mid-level table at the sample, so checking the table alone would miss this gate. After reloading the 16-Metroid save, the [960-frame continuation](crossing.txt) descends the dry shaft to (404, 2724). Acid contact stays zero and energy stays 138 throughout the crossing.

## Cold boot

All 8,192 World battery bytes match the beginning of GBA SRAM before both emulator cores are replaced. File 1 restores 16 Metroids, Plasma Beam, Bombs, Spider Ball, Space Jump, Varia Suit, three Energy Tanks, 204 energy and 80 of 80 missiles. The new persistent flags are:

| Pickup or defeat | Saved RAM flag | File 1 SRAM offset |
| --- | --- | --- |
| Third Energy Tank, bank `$0E`, spawn `$64` | `$CA64` | `$1164` |
| Missile expansion, bank `$09`, spawn `$62` | `$C922` | `$1022` |
| Exterior Gamma, bank `$0C`, spawn `$41` | `$C9C1` | `$10C1` |

Each flag is `$02` after collection or defeat. Earlier hunting grounds defeats remain saved. A second cold boot after the passage crossing restores the same pillar and inventory.

## Verified cartridge

The native gameplay code is unchanged for this checkpoint. The rebuilt cartridge is 831,089 bytes, with SHA-256 `a560868604331b45f9620911880dc669598225a97d15c6dd1eb11212e7f22d05`. Verification uses libmgba 0.10.5.

The focused comparison and full `make -C gba -j4 check` suite passed. All 120,238 new recorded input frames match, along with the preceding checkpoints, standing jump, first passage and all three timing regressions.
