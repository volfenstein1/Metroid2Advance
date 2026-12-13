# Heavy Physics development

The optional Advance patch shortens the hang time near the top of a jump and
makes ordinary falls accelerate sooner. The tuning keeps the
World cartridge's full jump height and the position and length of its Space
Jump renewal window. The patch draws on the stronger fall in Super Metroid
Redux and Zero Mission's four-pixel fall cap.

The landing-site checks start on a fresh file in World bank `$0F` at
`(1608,2004)`, facing the screen with 99 energy, 30 missiles and 39 Metroids.
Use the known eastern hull approach from the ledge replay to reach the open
floor. The fixtures stay in the landing room.

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Measure the new jump and preserve abilities / 1 | Fresh landing and eastern hull approach in the independent World and native cores | Held and short jumps land sooner, held jumps keep height, Space Jump can renew across its original gate, bomb lift still works | 2.315 s / 2.315 s | Full regular jump retained 69 px and landed on frame 68 instead of 91. A 5 px hop landed on frame 11 instead of 20. The Hi-Jump probe exhausted its 120-frame observation. | Use a bounded 155-frame observation for the longer World arc and correct the fixture bomb bit to bit 0 |
| Measure the new jump and preserve abilities / 2 | Same fresh file and open floor | Capture the full Hi-Jump and bomb arcs, then check both ends of the Space Jump window | 5.645 s / 7.960 s | Hi-Jump retained 132 px, Spring Ball 60 px and bomb jump 47 px with identical bomb timing. The expected Space Jump frame failed in World. ROM bytes at `00:1899` place the first valid counter at `$6C`, two frames after the proposed gate. | Check `$6B` rejected, `$6C` and `$7F` accepted, and `$80` rejected in both cores |
| East gunship ledge with both patches / 1 | Fresh file with the same east hull approach used in the ledge replay | With faster descent, hold A four updates longer to reach the original lip in the catch zone. Observe the actual grip and verify climb and landing. | 1.112 s | Frame 31 reached (1645,1977) in spin. Frame 32 caught at (1647,1981) with the ledge OAM marker and stayed attached through frame 38. | Use the confirmed route for a climb and a walk off the hull to test ordinary falling |

## What the patch changes

World's jump starts with constant lift and then reads the signed per-update
table at `00:184A`. Heavy Physics keeps that launch and distributes the
same 24 pixels in the curved rise across six two-pixel steps and twelve
one-pixel steps. After one stationary update at the apex, jumps and walk-offs use the same
descent. The first four moving updates cover one pixel each, the next three
cover two each, and the next three cover three each. Subsequent updates
cover four pixels each. Renewal first becomes available 13 pixels below
the apex. The Space Jump gate still opens
at `$6C` and lasts through `$7F`, with World's original input checks.

Ordinary standing and Morph Ball falls use a steeper ramp than World's
`00:1386` table. The translated World movement routine performs the floor,
ceiling and water checks. Spider Ball and bomb launch use their dedicated
arcs.

| Landing-site fixture | Peak rise | World landing update | Heavy landing update |
| --- | ---: | ---: | ---: |
| Full standing jump | 69 px | 91 | 65 |
| Three-update hop | 5 px | 20 | 11 |
| Full Hi-Jump | 132 px | 128 | 97 |
| Spring Ball jump | 60 px | 85 | 60 |
| Morph Ball bomb jump | 47 px | 147 | 147 |

Updates are counted from the first input, including the bomb fuse. The
fixture grants upgrades at the landing site to isolate movement. It checks
that the rise tapers and the first part of the fall has no speed reversal,
compares the drop to the renewal gate, and tests Space Jump immediately
before, at both ends of, and immediately after the continuous window. The
builds with Ledge Hang also catch the east hull, climb and walk off it,
landing back on the floor after 28 updates. These checks use separate World
and native cores with the existing replay driver.

Build and verify with `make -C gba -j4 check-heavy-physics`. The broader
playtest and patch matrix use `make -C gba -j4 check-wide check-redux check-patches`.

## Apex retune

A playtester reported that the rise seemed to speed up near the top. The
first tuning left World's two-pixel linear ascent in place, then entered the
curved phase with six three-pixel steps. Its early descent also reached three
pixels just before rejoining World's two- and one-pixel steps at `$6A–$6B`.

| Fixture / attempt | Starting state | Hypothesis and success condition | Wall-clock duration / cumulative time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Apex trace / 1 | Fresh landing-site jump fixture with the first Heavy Physics curve | The curve increases upward speed after the launch. Detect the first increase by comparing Y displacements across the handoff. | 1.037 s / 1.037 s | The old native build went from 2 to 3 px/update at counter `$40`, as reported. | Taper the curve to one-pixel steps and remove the slowdown as descent rejoins World |
| Apex trace / 2 | Same fresh file with a tapered rise and one-pixel approach to the Space Jump window | The rise never speeds up at the handoff, the descent never slows at the rejoin, and height, renewal, bomb and ledge checks still pass | 1.894 s for two checks / 2.931 s | The rise passed. The second check identified a 2-to-1 px/update slowdown at `$6A–$6B`. A separate 0.831 s frame trace confirmed both were distinct updates. | Include those two steps in the taper and distribute all 13 pixels of descent before the gate at one pixel per update |
| Apex trace / 3 | Same fresh file, with the two approach steps included in the taper | Same height and 13-pixel descent before renewal opens, with no speed reversal around the apex | 9.265 s / 13.027 s including the frame trace | Standing, short, High Jump, Spring Ball, bomb and Space Jump checks passed. The shorter old ledge input ended before the slower descent caught the lip. | Trace the confirmed east hull approach to observe the new actual catch frame |
| East hull with tapered apex / 1 | Same fresh file and the verified east hull approach, holding A for 20 updates | Continue toward the known lip for at most 18 released updates. Record the first (1647,1981) hanging pose with ledge OAM. | 0.889 s / 0.889 s | At update 35, Samus reached (1645,1977) in spin. At update 36 she caught at (1647,1981) with the ledge OAM marker. | Use the confirmed input length, then check the climb and walk-off landing |

## Packaging and verification

The first playtest's patch matrix found that Floating IPS could include a
neighboring option byte in a record. Each setting now has alignment padding
around it. The current matrix applies each add-on alone and in all stacking
orders with Ledge Hang, Slower Low-Health Beep and Projectile Effects.

The first version's checks took 44.435 s focused and 88.032 s for the
Advance, centered Redux and patch suite. The retune took 10.502 s for its
focused finale with Ledge Hang. Full campaign coverage for Heavy Physics
remains pending.


The earlier apex-retune Advance and patch suite passed in 121.798 s. The four Heavy
Physics fixtures passed with the retune, and the complete add-on matrix
matched the linked native ROMs in all 24 stacking orders.

| Artifact | SHA-256 |
| --- | --- |
| Apex retune playtest base ROM | `fe20ed68661acaf0aa1236b7d7ff9d2e0109cc27c802035e5b00d45fc26787b3` |
| Apex retune Heavy Physics ROM | `139080439efa5f07b88230148b74e3e2f3cef12beb407f4f15682e0003ae0488` |
| Apex retune Heavy-physics.ips | `85c306d5363b4e500e27e9f0dcbd38e109ac9b97ce3b29538d8fa3e97e690a59` |


## Shared descent playtest

The earlier jump curve took 13 moving updates to descend its first 13
pixels and then inherited alternating one- and two-pixel World steps.
Walk-offs used a separate accelerating ramp. The current landing-site
fixture compares individual airborne displacements against the same ramp
for the east hull drop and jump arcs, excluding floor contact. It also
checks the height and counter boundaries of Space Jump renewal.

The four Heavy Physics configurations passed in 36.920 s. Two development
runs took 7.047 s and 2.117 s to identify a skipped pre-renewal counter
and a floor-contact sample. All 24 patch orders matched the linked builds
in 1.520 s after rebuilding the reference ROM for Ledge Hang plus Slower
Low-Health Beep. Exploration time was only partially measured. Full
campaign verification was not run for this optional patch retune.
