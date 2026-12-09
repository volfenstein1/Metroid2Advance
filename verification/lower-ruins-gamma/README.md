# Lower ruins Gamma and the 25-Metroid save

The replay starts at the Space Jump pillar with 26 Metroids, 70 energy and 18 missiles. Samus drops through the Autrack shaft and enters the right passage. The Gamma transforms, attacks with lightning and takes ten missile hits. Samus uses Space Jump to regain height in the arena and lands the last hits from or near a floating block. One missile misses, and Samus takes no damage during the fight. [Hunt inputs](route.txt) · [Route guide](https://metroid.retropixel.net/games/metroid2/walkthrough/5.php)

After the fight Samus switches to the Ice Beam, climbs both shafts with Space Jump and saves at the same pillar. File 1 has 25 Metroids, 62 energy and seven of 60 missiles. [Checkpoint assertions](compare.c)

## Run the comparison

Run this command from the project root against the existing GBA cartridge. The target replays the preceding checkpoints from a fresh file. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba -j4 check-lower-ruins-gamma
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It follows bank `$0E` spawn `$46` through the transformation, missile hits and defeat. It also checks the saved equipment and defeat flags after a cold boot. [Replay harness](../replay.c) · [Checkpoint assertions](compare.c)

## World checkpoints

| Frame | Observation |
| ---: | --- |
| 440 | Samus takes the right passage at (1282, 1924) with 62 energy. |
| 519–646 | The fight starts at (1331, 2042). The sprite alternates between Alpha and Gamma before control returns. |
| 676 and 698 | The first two missile hits land during the descent. |
| 1,213–1,776 | Four more hits land across two trips back into range. |
| 2,290–2,392 | The last four hits land. The Gamma's health reaches zero at (1410, 2244) and the HUD changes to 25. |
| 4,049 | Start is accepted at (1207, 1420) with 62 energy, seven missiles and Space Jump equipped. |

## Cold boot

The verifier compares all 8,192 World battery bytes against GBA SRAM. File 1 restores the Gamma defeat flag at save offset `$1146` along with both earlier Alpha defeats and the Space Jump pickup. On the 569-frame return to (1331, 2192), the Gamma stays absent and the fight never starts. [Reload inputs](resume.txt)

## Alternate replay regression

The earlier GBA build showed a 60-pixel display difference on frame 1,270 and dropped a gameplay update on frame 1,685. With the sprite fix, `make -C gba check` compares gameplay and the playfield on all 1,685 alternate frames. Both cores reach (1390, 2279) on frame 1,685. An extended replay through the Gamma defeat also restored 25 Metroids and matched all 8,192 World battery bytes. [Alternate inputs](alternate.txt)

### Gameplay delay investigation

The GBA iteration that begins on frame 1,684 originally took about 321,000 native CPU cycles. This exceeded the 280,896-cycle interval between GBA VBlanks, even though the simulated Game Boy work stayed within its own frame budget. The main loop finished during the next VBlank and waited for another one before starting an update. [Main loop](../../gba/src/video.c) · [Simulated frame budget](../../gba/src/scene.c#L55)

The renderer used to rebuild sprites once to clear the previous line overlays and again when the new OAM transfer arrived. It now lets the new transfer replace those overlays, with a cleanup rebuild at the end of VBlank if no transfer arrives. Word-sized OAM reads and row masks also reduced the cost of each rebuild. The frame 1,684 iteration now takes about 253,000 cycles in mGBA. [Sprite renderer](../../gba/src/video.c)

## Verified cartridge

All 4,109 hunt frames and 569 cold-boot frames matched in the original checkpoint verification. It used libmgba 0.10.5 and the 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
