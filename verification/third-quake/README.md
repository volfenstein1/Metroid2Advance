# Third quake and the 26-Metroid save

File 1 starts at the western ruins pillar with 28 Metroids, 197 energy and eight missiles. The Senjoo supply run brings ammunition to 18. Samus climbs above the west wall, defeats the first Alpha, then drops to the ruins roof and bombs the boulder blocking the second chamber. The Alpha inside hatches before the fight. Five missile hits defeat each Alpha. Samus waits for the quake, then returns to the western pillar and saves. [Supply inputs](../first-gamma/supplies.txt) · [Hunt and save](route.txt) · [Route guide](https://metroid.retropixel.net/games/metroid2/walkthrough/4.php)

## Run the comparison

Run this command from the project root against the existing GBA cartridge. It replays the preceding checkpoints from a fresh file. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba -j4 check-third-quake
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It checks the Alpha hit counts and roof hatching, the quake timer, vertical scroll and music selection, and the change in acid collision. [Replay harness](../replay.c) · [Checkpoint assertions](compare.c)

## World checkpoints

Hunt frames are measured from reopening the 28-Metroid file after the supply run.

| Frame | Observation |
| ---: | --- |
| 6,337 | The west-wall Alpha at spawn `$46` in bank `$0D` dies on the fifth missile hit. The HUD reads 27 and 13 missiles remain. |
| 8,018–8,290 | The roof Alpha at spawn `$44` hatches at (1643, 1859). |
| 8,436 | The fifth hit defeats the roof Alpha. Eight missiles remain, the HUD reads 26, and the internal count `$34` arms the quake delay. |
| 8,981–9,489 | The shake timer starts at `$FE`, queues track `$0E` and runs to zero. |
| 11,633 | Start is accepted at the western pillar at (402, 1340). The file saves with 161 energy and eight of 60 missiles. |

The verifier runs the same 7,032-frame approach from both pillar saves. At (1302, 1526) in bank `$0A`, Samus has lost seven energy to acid before the quake. After the quake the approach reaches the same position with zero acid contact and the drained tileset `$5594`. Door `$1B3` chooses the tileset based on the internal Metroid count. [Shaft inputs](shaft.txt) · [Door script](../../references/M2RoS/SRC/maps/doors.asm#L2616)

After the quake Samus descends below that point, rolls left through the tunnel at (1080, 2116), and lands at (868, 2164) in the next cavern. The 1,215-frame crossing stays dry, and the next cavern has its own acid pool. [Crossing inputs](crossing.txt) · [Route guide](https://metroid.retropixel.net/games/metroid2/walkthrough/5.php)

## Cold boot

The 26-Metroid save is at the western pillar before the passage. The verifier boots it to make the crossing and boots it again afterward to confirm that file 1 restores 161 energy, eight of 60 missiles, the Varia equipment and one Energy Tank. Cartridge save offsets `$1104` and `$1106` change from `$FF` to `$02` for the two defeats. Both flags reload and persist through the crossing. All 8,192 World battery bytes are compared with GBA SRAM. [Save comparison](../replay.c#L179)

## Verified cartridge

The focused replay and full `check` suite passed. All 32,995 new frames matched across the supply run, both approaches, the hunt and the crossing. Verification used libmgba 0.10.5 and the existing 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
