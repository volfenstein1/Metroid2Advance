# Ice Beam, Spider Ball and the second Alpha

From the first ruins pillar, Samus collects the Ice Beam and Spider Ball, freezes a Chute Leech, climbs to the second Alpha and defeats it. She returns through the Energy Tank tunnel and saves at the same pillar. The recordings contain only controller inputs captured on the World cartridge. [Route inputs](route.txt) · [Cold-boot inputs](resume.txt)

## Run the comparison

After rebuilding the Game Boy reference, run the following command at the project root. It builds the native cartridge, creates file 1 through the earlier hunts and pickups, and uses that save to play this route in both games. For the full suite, including the standing jump and first passage, run `make -C gba -j4 check`. [Reference build](../standing-jump/README.md#rebuild-the-reference) · [Previous ruins save](../first-ruins/README.md)

```sh
make -C gba -j4 check-second-alpha
```

The host compares the centered 160 × 144 playfield on each frame, together with player and camera position, pose, door state, ammunition, projectiles, Spider Ball contact and direction, and the enemy slot used in both the freeze and the Alpha fight. The absolute checks below pin those comparisons to the original cartridge. [Replay harness](../replay.c) · [Second Alpha checks](compare.c)

## World checkpoints

Frame zero is the cold boot after collecting Bombs and the first Energy Tank. The preceding recording supplies frames 1–189. This route continues from frame 190 through 21,768.

| Frame | Observation |
| --- | --- |
| 2,513 | The missile tank below the Bombs statue brings Samus from one of 30 missiles to 11 of 40. |
| 7,789 | The fifth missile opens the Ice Beam door. Six missiles remain. |
| 7,997 | At (2144, 1380), the beam field at `$D055` changes from zero to one. |
| 10,608 | A second missile tank brings ammunition to 16 of 50. |
| 15,218 | Samus collects the Spider Ball at (841, 436). The equipment byte changes from `$01` to `$21`. |
| 17,281–17,282 | An Ice Beam shot hits the Chute Leech by the shell. Its freeze counter starts at one, its stun value becomes `$10` and the projectile slot clears. |
| 17,404–17,911 | Samus rolls up a wall, follows an underside, and reaches (3810, 3460) at the upper door. The replay checks her contact and direction on each surface. |
| 18,235–18,319 | Five missiles land on frames 18,235, 18,259, 18,281, 18,301 and 18,319. The Alpha's health reaches zero, the HUD changes from 38 to 37, and 11 missiles remain. |
| 21,713–21,768 | Start enters save mode at (1667, 636). The recording ends after the write with 110 energy and 11 of 50 missiles. |

## Cold boot

The host compares all 8,192 World battery bytes against the corresponding GBA SRAM bytes, then opens the cartridges in new emulator instances and selects file 1. Both restore Samus at the pillar with Bombs, Ice Beam, Spider Ball, one Energy Tank, 110 energy, 11 of 50 missiles and 37 Metroids displayed. The saved enemy flag at `$CA49` remembers the second Alpha's defeat. The reload recording fires ice on frame 41 and rolls down the side of the pillar to the floor by frame 133. [Save flag transfer](../../references/M2RoS/SRC/bank_002.asm) · [Reload checks](compare.c)

## Renderer changes

- On frame 7,536, the World cartridge starts its OAM transfer late in VBlank. Part of a sprite on the top scanline still uses the preceding horizontal position. The native renderer accounts for how many OAM bytes have arrived by the time the line is drawn. [Frame driver](../../gba/src/scene.c) · [Sprite transfer](../../gba/src/video.c)
- On frame 10,298, an Ice Beam shot changes a tile beside Samus after the sprite transfer. Nine pixels of Samus become visible on that frame. The renderer refreshes the affected sprite rows when the tile changes. Time-sensitive display routines run from internal work RAM. [Native renderer](../../gba/src/video.c) · [Linker placement](../../gba/gba.ld)

## Verified build

The workspace build and an independent build from an empty output directory both passed the full replay suite in libmgba 0.10.5. With LLVM 23.1.5 and the RGBDS 1.0.4 reference, both builds produced an identical 829,029-byte cartridge with SHA-256 `27727eff94e658ef52c2b43e1222163909c58c6535d98dc7ef63c034db480c09`. Physical GBA testing remains open.
