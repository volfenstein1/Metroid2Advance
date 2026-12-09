# First Alpha hunt and cold-boot save

From a fresh file, the replay crosses the first cave, rolls through the shaft, shoots out the floor, passes the save pillar and descends to the first Alpha Metroid. On the way back Samus collects energy and missile drops, visits the eastern passage after the quake and saves at the pillar. A separate trip east before the fight establishes where the acid used to be.

## Run the comparison

Rebuild the World reference, then run the hunt from the project root. It uses a host C compiler and libmgba development files. [Reference build](../standing-jump/README.md#rebuild-the-reference) · [GBA build tools](../../README.md#play-through-the-first-chozo-ruins)

```sh
make -C gba -j4 check-hunt
```

Use `make -C gba -j4 check` to include the standing jump and ship-to-cave round trip. The comparison uses in-memory batteries and leaves existing player saves alone.

The [hunt](hunt.txt), [pre-quake branch](before-quake.txt) and [cold-boot route](resume.txt) contain controller inputs. Each row starts with a repeat count followed by pairs of frame count and hexadecimal button mask. Both cartridges receive one input per display frame after synchronization at the ship. Frame 509 is the World recording’s ship anchor, shared with the [passage replay](../passage/README.md). [Comparison code](compare.c)

## World checkpoints

| World frame | Observation on both cartridges |
| --- | --- |
| 3334 | In the save-station cavern, fork east before the fight. With the internal count at `$47`, bank `$0B` uses the mid-level acid metatiles at `08:5480`. Samus touches acid on the branch. Restore the cavern snapshot and continue west. |
| 4951 | An ordinary enemy hit reduces energy from 99 to 94. |
| 7055 | The first Alpha has 5 health. Its encounter music starts. |
| 7321–7526 | Select missiles and fire nine. Hits on 7358, 7380, 7410, 7442 and 7526 deplete the Alpha’s health. The HUD count falls from 39 to 38, the internal BCD count falls from `$47` to `$46`, and 21 of the initial 30 missiles remain. |
| 8214–8724 | The quake timer starts at `$FE`. The sequencer selects track `$0E` on 8215, the first changing quake samples follow on 8216, and the timer clears on 8724. |
| 9618–9623 | An energy drop raises health from 29 to 34. The HUD counts up to 34 over the next five frames. |
| 9914 | A missile drop raises ammunition from 21 to 26. |
| 13192–13339 | The eastern passage now uses the drained metatiles at `08:5594`. Samus descends below her former acid-contact height without touching acid. |
| 14108–14109 | Back at the pillar, Start opens the save operation at (1142, 172). The battery write and save cue follow. |

The [comparison](compare.c) checks player and projectile positions, poses, camera, door scripts, game clock, live and displayed health and ammo, progression flags, earthquake timing, and music and effect selections. The original effect allocator runs on GBA. Its square, wave and noise register writes go to the corresponding hardware sound channels. During the fight, the square-1 missile effect (`$08`) gives way to the hit effect (`$1B`) and the Alpha death uses noise effect `$0D`. The test samples the audio output of both emulator cores at these cues. Sample rates and waveforms differ between the machines. [Sound bridge](../../gba/src/cartridge.c)

The drop decision at `02:56E7` reads the hardware divider. To replay the same drops, the port advances the divider across frames and samples it on the SM83 data-read cycle. The time spent waiting for video memory also matters. The Game Boy fetches up to ten sprites per scanline and the original routines poll STAT at fixed intervals. [Explosion and drop routine](../../references/M2RoS/SRC/bank_002.asm) · [Native timing](../../gba/src/timing.c)

## Cold boot

After saving, the test compares all 8,192 World battery bytes with the first 8,192 bytes of the GBA’s 32 KiB SRAM. It destroys both emulator instances, opens the cartridges in new instances, and mounts only the battery data. At file select it moves to file 2, returns to file 1 and starts the game.

Both cartridges restore Samus at the pillar at (1142, 172) with the original beam, the same equipment flags, 3 energy, 26 of 30 missiles and 38 Metroids displayed. The next 710 frames take her through the eastern passage to (3475, 211) with 3 energy and the drained metatile table still active. The pre-quake comparison uses a temporary emulator snapshot. The cold boot uses cartridge SRAM.

## Verification result

In libmgba 0.10.5, the recorded game state and all 160 × 144 playfield pixels match the World cartridge at all 13,648 hunt frames, all 1,308 frames of the pre-quake branch and all 710 inputs after loading the saved file. This includes the breaking floor, Alpha hatching and death, earthquake, HUD animation and save prompt. The renderer applies tilemap and window-height writes during the frame and observes the original limit of ten sprites per scanline. On the Alpha hit and on leaving the pillar, the GBA must clip individual sprite rows to reproduce the original. [GBA renderer](../../gba/src/video.c)

A second native build from an empty build directory passed the full replay suite and reproduced all 825,645 cartridge bytes. Its SHA-256 is `0db905b677db2588e1ccf5bcc9b20fecc12532a8cbed11a8b8982c08e38c0c43` with Clang/LLD 23.1.5 and the RGBDS 1.0.4 reference. Physical GBA display, speaker output and power-cycle save testing remain open.
