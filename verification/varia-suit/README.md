# Underwater missile tank, seventh Alpha and Varia Suit

From the eastern pillar in the second Chozo ruins, Samus retrieves the underwater missile tank, defeats the seventh Alpha and collects the Varia Suit. She saves at the western pillar on the way back from the pool. Both recordings contain only controller inputs captured on the World cartridge. [Hunt and pickups](route.txt) · [Return to the tank and arena](resume.txt)

## Run the comparison

After building the Game Boy reference, run the following command at the project root. It builds the GBA cartridge, plays the preceding checkpoints from a fresh file and reopens the eastern pillar save. Use `make -C gba -j4 check` to include the standing jump and first passage. [Reference build](../standing-jump/README.md#rebuild-the-reference) · [Eastern pillar save](../second-ruins/README.md)

```sh
make -C gba -j4 check-varia-suit
```

The verifier compares every pixel of the centered 160 × 144 playfield on each frame, along with movement, door transitions, projectiles, inventory and music. It also checks the Alpha's spawn, position and health, the pickup flags, and each frame of the suit tile transfer. [Replay harness](../replay.c) · [Checkpoint assertions](compare.c)

## World checkpoints

Frame zero is the first gameplay frame after reopening the eastern pillar save. Samus starts with 33 Metroids displayed, 30 energy and eight of 50 missiles.

| Frame | Observation |
| --- | --- |
| 3,789 | At (155, 2097), Spider Ball reaches the tank in the upper-right alcove of the flooded shaft. Ammunition goes from eight to 18 and capacity from 50 to 60. The tank's pickup message is `$0D`. |
| 4,924 | At (792, 2516), the Alpha in slot zero has five health. Its spawn number in bank `$0D` is `$45`. |
| 4,952 · 4,986 · 5,018 · 5,036 · 5,058 | All five missiles hit. The final hit sets the Alpha's defeat flag to two. The HUD reads 32 and 13 missiles remain. |
| 5,625 · 6,988 | Samus climbs the pipe in Spider Ball form at (883, 2268). Five more missiles open the door to the empty Chozo statue, leaving eight. |
| 9,179–9,246 | After bombing through the floor and the pile of orbs, Samus fires ice downward. The orb between the two solid blocks opens on frame 9,189. Landing on the suit at (64, 1742) starts pickup message `$07`. |
| 9,598–9,791 | After the fanfare, equipment changes from `$21` to `$61` and Samus faces the screen. The transformation cue plays on frame 9,599. The animated transfer flag clears on frame 9,758. By frame 9,791 all 1,968 suit tile bytes match the Varia graphics at `06:4E20` in the World ROM. |
| 13,731 · 14,223 | Two hits on the return through the pool take energy from 30 to 22 to 13. The original shifts damage bytes `$10` and `$12` to `$08` and `$09` before subtracting them from Samus's packed-decimal energy. |
| 16,265–16,320 | Start activates the western pillar at (397, 1340). The save cue plays on the next frame and the recording ends after the write. |

During the transformation, the World ROM updates one byte in each tile of a row on alternate VBlanks. After animating the first five rows, it loads the complete suit tile set. [Pickup and graphics transfer routines](../../references/M2RoS/SRC/bank_000.asm) · [Suit graphics](../../references/M2RoS/SRC/bank_006.asm)

## Cold boot

All 8,192 World battery bytes match the corresponding GBA SRAM bytes. Fresh emulator instances reopen file 1 on the western pillar with the Varia Suit, Bombs, Spider Ball, Ice Beam, one Energy Tank, 13 energy, eight of 60 missiles and 32 Metroids displayed. The restored suit graphics again match all 1,968 World cartridge bytes.

The file bytes at `$1105` (Alpha), `$1129` (Varia orb), `$112A` (missile door) and `$1138` (missile tank) each change from `$FF` to `$02`. The verifier checks the restored flags in the working and saved tables. On reload frame 1,706 Samus reaches the original tank pickup position. On frame 2,664 she reaches the position where the Alpha had five health and waits there for 120 frames. The tank and Alpha stay absent in both games. [Enemy placements](../../references/M2RoS/SRC/maps/enemyData.asm) · [Reload recording](resume.txt)

## Verified build

The workspace build and an independent build from an empty output directory both passed `make -C gba -j4 check` in libmgba 0.10.5. With LLVM 23.1.5 and the RGBDS 1.0.4 reference, the existing native code produced byte-identical 829,317-byte cartridges with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`. Physical GBA verification remains open.
