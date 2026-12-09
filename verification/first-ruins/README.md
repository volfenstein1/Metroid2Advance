# First Chozo ruins, Bombs and the first Energy Tank

This recording starts with the battery written after the first Alpha hunt. Samus crosses the drained passage, collects Bombs, opens the tunnel to the first Energy Tank, then returns to save on top of the ruins pillar. Both recordings contain only controller inputs captured on the original World cartridge. [Ruins route](route.txt) · [After the ruins save](resume.txt)

## Run the comparison

Rebuild the World reference, then run this command from the project root. It builds the native cartridge, plays the first hunt to generate file 1, and follows that file through both ruins pickups and a second cold boot. The two emulator cores keep their batteries in memory. [Reference build](../standing-jump/README.md#rebuild-the-reference) · [Native build tools](../../README.md#play-through-the-first-chozo-ruins)

```sh
make -C gba -j4 check-ruins
```

Use `make -C gba -j4 check` to include the standing jump and ship-to-cave round trip. On every replay frame the host compares the centered 160 × 144 playfield, pose, player and camera coordinates, projectiles, and door state. The ruins checks also compare the item and room flags, live and displayed inventory, bomb slots, fuses and sound selections. [Shared replay code](../replay.c) · [Ruins checks](compare.c)

## World checkpoints

Frame numbers start at the first cold boot. Frames 1–710 follow the existing recording from the post-Alpha save. The ruins recording supplies the next 13,243 frames. [First-hunt cold boot](../first-hunt/README.md#cold-boot)

| Frame | Observation |
| --- | --- |
| 710 | At (3475, 211) in the drained passage. Samus has 3 energy, 26 missiles, no Bombs, and no Energy Tanks. |
| 7411 | Inside the ruins at (1523, 660) in map bank `$0D`. The route visits the pillar before descending the shaft. |
| 8635 | Five missiles open the door to the statue. One missile remains and the door flag at `$C564` changes to 2. |
| 8862 | Samus takes Bombs at (1117, 1124). Bit 0 at `$D045` is set and the HUD selects pickup message `$05`. |
| 10858–11049 | Samus stays at (2499, 932) in Morph Ball form against the tunnel block. On 10955, B places a bomb with 95 ticks on its fuse. |
| 11050–11074 | The blast changes all four tiles of the block to `$FF`. Samus rolls through to (2535, 932). The original tiles were `$4A $4B` on each row at `$9ADA` and `$9AFA`. |
| 11242 | At (2653, 886), the tank count rises from zero to one. Capacity rises from 99 to 199 and current energy rises from 11 to 199. |
| 12217–12312 | The tunnel block has reappeared on the return trip. A second bomb opens it from the opposite side. |
| 13898–13953 | Start on top of the ruins pillar at (1675, 636) enters save mode. The save cue plays on the following frame. Samus has 184 energy, one of 30 missiles, and 38 Metroids displayed. |

## Cold boot and saved equipment

After the second save, the verifier compares all 8,192 World battery bytes with the corresponding GBA SRAM bytes. It destroys both emulator instances, opens the cartridges in new instances, mounts only their batteries, and selects file 1. Both games restore the ruins pillar coordinates, the original beam, Bombs, one tank, 184 current energy, one missile, and 38 Metroids displayed. The room also remembers both pickups and the opened missile door.

The final 189 inputs test the saved equipment in play. Samus steps off the pillar, enters Morph Ball form and lays a bomb on frame 68. It detonates on frame 163 and lifts her into the air. [Cold-boot recording](resume.txt)

## Porting notes

- **Frame timing.** On ruins-route frame 1555, the World game is still processing the preceding update when VBlank arrives. The native driver preserves the interrupted routine and resumes it after the interrupt. The LCD-off wait at `00:03A4` and the length of the subsequent load also affect the hardware divider. Accounting for that elapsed time reproduces the energy drop on the approach to the ruins. [Frame driver](../../gba/src/scene.c) · [Divider and LCD timing](../../gba/src/timing.c)
- **Sprite priority.** At the missile door, parts of Samus appear behind the background and overlap a foreground projectile. The GBA renderer gives overlapping pieces the same object priority where needed and masks behind-background pixels using the original tile colors. The door replay checks the resulting pixels, including horizontal flips and overlapping pieces of Samus. [Native renderer](../../gba/src/video.c) · [mGBA Game Boy renderer](https://github.com/mgba-emu/mgba/blob/0.10.5/src/gb/renderers/software.c)
- **Pickup semantics.** The World trace shows the Bombs equipment bit change on frame 8862 and the Energy Tank count on 11242. The corresponding pickup routines are `00:3845` and `00:397A`. The latter also refills health. The tunnel tiles can return after scrolling away even though the game remembers the collected items. [Pickup routines](../../references/M2RoS/SRC/bank_000.asm) · [Bomb collision](../../references/M2RoS/SRC/bank_001.asm)

## Verified build

The workspace build and a separate build from an empty output directory both passed `make -C gba check` in libmgba 0.10.5 using LLVM 23.1.5 and the RGBDS 1.0.4 reference. The two cartridges compared byte for byte. The GBA image is 827,377 bytes with SHA-256 `0a7e473311e41ad31110534698346105daf15b31264a69d213310c60503e5099`. Testing on a physical GBA remains open.
