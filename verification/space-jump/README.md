# Space Jump and the third ruins save

The route starts at the western pillar with 26 Metroids and reuses the third quake approach and crossing. From the next cavern, Samus takes the lower east passage, crosses the Morph Ball maze and acid pool, and uses Spider Ball to reach the upper exit of the long shaft. The corridor beyond it leads to the third Chozo ruins. [Shaft inputs](../third-quake/shaft.txt) · [Crossing inputs](../third-quake/crossing.txt) · [Route guide](https://omegametroid.com/metroid-ii-return-of-samus-walkthrough/the-complex-gamma-metroids/#the-space-jump)

Samus climbs the west face of the ruins, shoots down through the sand and bombs into the room under the roof. An Ice Beam shot breaks the Chozo orb to reveal the Space Jump. Samus returns through the sand and chains in-air jumps to reach the roof. The opening on the east side leads to the save pillar. [Ruins and save inputs](route.txt)

## Run the comparison

Run this command from the project root against the existing GBA cartridge. It replays the preceding checkpoints from a fresh file. Use `check` to include the standing jump and first passage.

```sh
make -C gba -o build/metroid2.gba -j4 check-space-jump
```

The verifier compares the centered 160 × 144 playfield and gameplay state on each frame. It checks the Space Jump orb, the pickup and music, and the jump counter on each of the 14 midair retriggers during the ascent. [Checkpoint assertions](compare.c) · [World jump routine](../../references/M2RoS/SRC/bank_000.asm#L4017)

## World checkpoints

Frames are measured from reopening the 26-Metroid save at the western pillar.

| Frame | Observation |
| ---: | --- |
| 8,247 | Samus reaches (868, 2164) on the far side of the third quake crossing. |
| 9,461 | The lower east passage leads to bank `$0C`. The music changes to track `$07`. |
| 15,198 | The top exit of the long shaft leads to the corridor outside the third ruins. |
| 16,698 | Samus enters the ruins exterior at (1537, 2144). |
| 20,705–20,992 | Spawn `$63` appears as orb `$90`. An Ice Beam shot exposes the item as sprite `$91`. |
| 21,049 | Samus collects the Space Jump at (346, 1604) in bank `$0E`. The equipment byte changes from `$61` to `$69`. |
| 23,475–24,420 | Fourteen midair presses of A reset the spin jump counter from `$6C` to `$28`. Samus lands on the roof at (2763, 1668) with 76 energy. |
| 26,290 | Start is accepted at the pillar at (1207, 1420) with 70 energy and 18 of 60 missiles. |

## Cold boot

File 1 restores the Space Jump, 26 Metroids, both Alpha defeat flags and the collected orb flag. The orb flag at cartridge save offset `$1163` changes from `$FF` to `$02`. All 8,192 World battery bytes are compared with GBA SRAM. [Save comparison](../replay.c#L179)

Samus steps off the pillar into the shaft and starts a spin jump. Frame 226 shows a falling jump at (1182, 1572) with counter `$6C`. Pressing A on frame 227 resets the counter to `$28`. Samus rises 30 pixels by frame 245. [Reload inputs](resume.txt)

## Verified cartridge

The focused replay and full `check` suite passed. All 26,360 frames from the western pillar through the new save and all 245 cold-boot frames matched. The route reuses 8,247 frames from the third quake checkpoint. Verification used libmgba 0.10.5 and the existing 829,317-byte GBA cartridge with SHA-256 `b10f13fedf4896c99f054312d70b212f70425f83324a2d28d76da7658a6a7437`.
