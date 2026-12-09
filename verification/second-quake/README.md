# The second quake and the drained cavern

From the second Alpha save, Samus defeats three more Alphas, follows the drained shaft into its next cavern, and returns to the first save pillar. After a cold boot she makes a second trip through the shaft. Both recordings contain only controller inputs captured on the World ROM. [Hunt and return](route.txt) · [Trip after cold boot](resume.txt)

## Run the comparison

After rebuilding the Game Boy reference, run the following command at the project root. It builds the GBA cartridge, plays the preceding routes to create file 1 in memory, and continues from the second Alpha save. Use `make -C gba -j4 check` to include the standing jump and first passage. [Reference build](../standing-jump/README.md#rebuild-the-reference) · [Previous save](../second-alpha/README.md#cold-boot)

```sh
make -C gba -j4 check-second-quake
```

The comparison checks the full 160 × 144 playfield on each frame, Samus and the camera, projectiles, inventory, the active enemy's spawn number and health, defeated-enemy flags, quake timers, vertical scroll and music selection. Absolute checkpoints also establish where the World ROM changed the HUD, drained the cavern and wrote the save. [Quake checks](compare.c) · [Shared replay harness](../replay.c)

## World checkpoints

Frame zero is the cold boot after defeating the second Alpha. Its existing reload recording supplies frames 1–133. This route adds 28,680 frames.

| Frame | Observation |
| --- | --- |
| 5,222 | The energy refill above the crumbling walls restores Samus to 199 energy. |
| 6,161 and 7,151 | Two missile drops in the sand bring ammunition from 11 to 16, then 21. |
| 9,133 | The third Alpha takes its fifth hit. The HUD reads 36 and 16 missiles remain. |
| 11,363 | The fourth Alpha falls in the eastern nest below the second shell. The HUD reads 35 and 11 missiles remain. |
| 12,941 | The fifth Alpha falls in the western nest. The HUD reads 34, six missiles remain, and the quake delay starts. |
| 13,589–14,115 | The shake starts, the quake music takes over on the next frame, and the shake timer eventually reaches zero. |
| 21,025 | Samus reaches (2754, 468) in the large cavern with no acid contact. Before the quake she touched acid one pixel to the right at (2755, 189). |
| 21,567–21,672 | The door at the foot of the shaft takes Samus into the next cavern. She lands at (634, 596). |
| 28,758–28,813 | Start opens the save operation at the first pillar, at (1142, 172). The route ends after the write with 40 energy and 11 of 50 missiles. |

The game's internal Metroid count changes from `$45` to `$42` over the three fights. The World ROM tests the internal count when scheduling the quake and choosing the area's metatile table. The on-screen counter shows 37 through 34. [Earthquake thresholds](../../references/M2RoS/SRC/bank_008.asm) · [Cavern door scripts](../../references/M2RoS/SRC/maps/doors.asm)

## Cold boot and acid comparison

The host compares all 8,192 World battery bytes with GBA SRAM, then opens each cartridge in a fresh emulator instance and selects file 1. Both restore 34 Metroids, 40 energy, one Energy Tank, 11 of 50 missiles, Bombs, Ice Beam and Spider Ball. The three bank-`$0B` spawn flags in the save buffer at `$C990` through `$C992` each hold two, the defeated state. [Save and reload checks](compare.c)

The reload recording revisits the exact point where the earlier ruins recording touched acid. On frame 3,063 of each trip, Samus is at (2755, 189). The earlier trip selects table `08:5480` and registers acid contact `$40`. After the quake and cold boot the table is `08:5594`, contact is zero, and Samus lands at (2755, 228) with all 45 of the energy she brought into the cavern. On frame 4,116 she stands at (634, 596) beyond the shaft again. [Before the quake](../first-ruins/compare.c) · [After the quake](compare.c)

## Display timing

- When sand disappears, the four background tiles making up the block can change during the visible frame. The writes in `01:56E9` wait for HBlank. The GBA renderer lets the old rows finish before committing the new tiles. The time-sensitive block code runs from internal work RAM so the next row receives the update in time. [Original block routine](../../references/M2RoS/SRC/bank_001.asm) · [Native renderer](../../gba/src/video.c) · [Linker placement](../../gba/gba.ld)
- On frame 14,107, a late sprite transfer overlaps the first visible scanline. At the point the World emulator draws the line, 100 OAM bytes have arrived. Moving the cutoff by one byte changes two pixels. The GBA comparison includes that line. [Sprite transfer](../../gba/src/video.c)

## Open death-sequence difference

An alternate input through the nesting ground leads to Samus's death. From the file produced by the full suite, keep Left pressed on route frame 1,641 in place of its single neutral frame. In this branch the two playfields first differ on frame 4,334, and the countdown at `$D066` first differs on frame 4,338. [Route inputs](route.txt) · [Roadmap](../../ROADMAP.md#5-finish-the-game)

The full playthrough writes zero to `$A0C0`, the last selected file. An early reference capture had an erased byte there. The World boot routine takes a different branch for the erased value, shifting the divider phase by 12 clocks and changing an early enemy drop. The published recording was replayed from the battery produced by the preceding checkpoints. [World boot routine](../../references/M2RoS/SRC/bank_000.asm)

## Verified build

The workspace build and an independent build from an empty output directory both passed `make -C gba -j4 check` with libmgba 0.10.5. LLVM 23.1.5 and the RGBDS 1.0.4 reference produced identical 829,317-byte cartridges with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`. Physical GBA testing remains open.
