# Spike shaft Alpha and the 23-Metroid save

The route opens file 1 at the Space Jump pillar with 24 Metroids, Plasma Beam, one Energy Tank and 12 of 70 missiles. Samus drops through the sand, collects an Autoad missile drop and climbs the spike-lined shaft without taking damage. Past the flame corridor, she uses Spider Ball to reach the hidden block, bombs it and defeats the Alpha in five missile hits. She collects a second Energy Tank and retraces the route to the pillar. [Route inputs](route.txt) · [Area guide](https://omegametroid.com/metroid-ii-return-of-samus-walkthrough/the-complex-gamma-metroids/#beam-weaponry)

## Run the comparison

Run this command from the project root against the existing cartridge. It replays the preceding checkpoints from a fresh file. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba check-spike-shaft-alpha
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It checks the undamaged climb, the bomb that opens the hidden block in each direction, the Alpha's five health decrements and the pickup that refills Samus to 299 energy. [Checkpoint assertions](compare.c)

## World checkpoints

Frames are counted from when file 1 reopens with 24 Metroids.

| Frame | Observation |
| ---: | --- |
| 1,435 | An Autoad drop raises ammunition from 12 to 17. |
| 2,190 | Samus reaches the base of the spike shaft at (2226, 2772). |
| 2,740 | She lands in the flame corridor at (2011, 2948) with the same 16 energy. |
| 3,414 | The bomb detonates at the top of the hidden shaft. |
| 3,442 | Samus rolls through the opening to (1365, 2884). |
| 3,863 | The Alpha spawns with five health. |
| 4,011 | The fifth missile hit defeats the Alpha and the HUD changes to 23. |
| 5,746 | Samus picks up the second Energy Tank at (158, 2876), refilling to 299 energy. |
| 8,280 | A second blast opens the rebuilt block on the way back. |
| 9,139 | Samus returns from the flame corridor to (2038, 2436). |
| 10,654 | She is back above the sand at (1389, 2516). |
| 12,145 | Start is accepted at (1207, 1420) with 237 energy and 12 of 70 missiles. |

## Cold boot

All 8,192 World battery bytes are compared with GBA SRAM. File 1 restores 23 Metroids, two Energy Tanks, Plasma Beam, 237 energy and 12 of 70 missiles. The Alpha defeat and Energy Tank persist at save offsets `$1148` and `$116A`. Samus fires Plasma Beam on frame 2 of the reload replay. [Reload inputs](resume.txt) · [Save comparison](../replay.c#L179)

## Alternate flame corridor replay

The alternate crosses the flame corridor after a four-frame wait. The earlier GBA build showed a 457-pixel display difference on frame 2,893 and missed gameplay updates on frames 2,894 and 2,896. The sprite fix brought the first overrun from about 302,000 to 275,000 native cycles. The full `check` suite compares the playfield and gameplay through all 2,906 frames, including this shorter wait. [Alternate inputs](alternate-flame.txt) · [Timing investigation](../lower-ruins-gamma/README.md#gameplay-delay-investigation)

## Alternate Autrack ascent

The alternate uses a different jump sequence from the ledge at frame 11,438. The earlier GBA build showed a 3,776-pixel display difference on frame 11,717 and missed the gameplay update on frame 11,718. The sprite fix brought the preceding iteration from about 282,000 to 263,000 native cycles. The full `check` suite compares all 11,718 frames and requires both cores to reach (1148, 1683) on the last frame. [Alternate inputs](alternate-autrack.txt)

## Verified cartridge

All 12,205 route frames, 8,192 World battery bytes and 36 reload frames matched in the original checkpoint verification. It used libmgba 0.10.5 and the 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
