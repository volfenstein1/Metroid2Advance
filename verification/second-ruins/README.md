# Sixth Alpha and the second Chozo ruins

From the file with 34 Metroids remaining, Samus crosses the drained shaft, defeats the sixth Alpha and saves at the eastern pillar inside the second Chozo ruins. After a cold boot she returns to the spot where the Alpha was active. Both recordings contain only controller inputs captured on the World cartridge. [Hunt and save](route.txt) · [Return to the chamber](resume.txt)

## Run the comparison

From the project root, build the Game Boy reference and run the command below. It builds the GBA cartridge and creates file 1 in memory by playing the preceding checkpoints. The earlier crossing uses all 11 missiles, so the hunt reopens the same pillar save and uses the Ice Beam for most of the approach. Samus reaches the far side with eight missiles. [Reference build](../standing-jump/README.md#rebuild-the-reference) · [Previous crossing](../second-quake/README.md#cold-boot-and-acid-comparison)

```sh
make -C gba -j4 check-second-ruins
```

Use `make -C gba -j4 check` to include the standing jump and first passage. The host compares every pixel of the centered 160 × 144 playfield on each recorded frame, along with Samus, the camera, door transitions, projectiles, inventory and music. During the fight it also checks the Alpha's spawn number, screen coordinates, animation and health. [Shared replay](../replay.c) · [Second ruins checks](compare.c)

## World checkpoints

Frame zero is the first gameplay frame after reopening the 34-Metroid save. The hunt and save take 10,703 frames.

| Frame | Observation |
| --- | --- |
| 3,063 and 4,116 | Samus passes (2755, 189) without acid contact and lands beyond the drained shaft at (634, 596). She has 45 energy and eight missiles. |
| 6,699 | After rolling through the low tunnel, Samus climbs the west wall in Spider Ball form at (1340, 1974). The upper exit leads to the Septoggs above the sand. |
| 8,988 | At (720, 692) in bank `$0B`, spawn `$40` is active in slot zero with five health. The HUD still reads 34. |
| 9,025 · 9,057 · 9,083 · 9,123 · 9,149 | All five missiles hit. The final hit leaves three missiles, sets the room's defeat flag at `$C540` to two, and changes the HUD to 33. |
| 9,735–9,865 | Samus is outside the second ruins in bank `$09`. A Senjoo drops five missiles, bringing ammunition back to eight. |
| 10,266 | The eastern entrance takes Samus into bank `$0D` at (2048, 1412). Door script `$18` is active and the ruins music is playing. |
| 10,648–10,703 | Start opens the save operation at (1888, 1340). The save cue plays on the next frame. The recording ends with 30 energy and eight of 50 missiles. |

## Cold boot and return to the chamber

The verifier compares all 8,192 World battery bytes with GBA SRAM, opens both cartridges in fresh emulator instances and selects file 1. Both restore Samus on the eastern ruins pillar with 33 Metroids, Bombs, Spider Ball, Ice Beam, one Energy Tank, 30 energy and eight of 50 missiles. The sixth Alpha's byte at file offset `$1080` changes from `$FF` to `$02`. On reload the same value appears at `$C980` in bank `$0B`'s saved flag table. [Enemy placement](../../references/M2RoS/SRC/maps/enemyData.asm) · [Save routine](../../references/M2RoS/SRC/bank_001.asm)

The 1,496-frame reload recording takes the east door back to the chamber. The room's working flag restores to two, and the verifier checks every enemy slot for spawn `$40`. On frame 1,376 Samus reaches (720, 692), the position where the live Alpha had five health on the hunt. She waits there for 120 more frames. The Alpha stays defeated and the HUD reads 33 in both games. [Reload recording](resume.txt) · [Return checks](compare.c)

## Verified build

The workspace build and an independent build from an empty output directory both passed `make -C gba -j4 check` with libmgba 0.10.5. The existing native code reproduced this route. LLVM 23.1.5 and the RGBDS 1.0.4 reference produced identical 829,317-byte cartridges with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`. Physical GBA testing remains open.
