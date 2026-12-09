# Ending route and release verification

Build 48 passed the fresh-file replay through the Queen, hatchling, return to ship and credits. The natural ending took **2:48** in game time. From the first credits frame, the suite also checked the endings at 3:48, 5:48 and 7:48 using separate clock fixtures. The shorter Tower recording reaches the end at frame 256,299 counted from the post-supply restart. [Full suite output](evidence/build-48-check.log) · [Ending screenshot](evidence/ending-248.png) · [Area and upgrade checklist](area-checklist.md)

Reproduce the check with `make -C gba -j4 CORRECT_SCX=1 check`. The reference Game Boy core uses the documented mGBA 0.10.5 SCX timing correction. The release was tested in emulation. [Reference timing setup](../tools/README.md#reference-scx-timing-diagnostic)

## Historical checkpoints and development notes

Frame numbers below refer to the recordings used at each checkpoint.

**Final pillar save on the earlier recording:** frame **225,908**, bank A screen 99, (2480,2412),
**1 Metroid**, **263 energy and 7/80 missiles**. Ice Beam, Screw Attack and four
Energy Tanks are retained. The final Alpha and all four Omegas are defeated.
All 8,192 SRAM bytes match; fresh World and native cores restore the final save,
inventory and five defeat flags.
The continuation through all eight final larvae and the last quake is verified
at frame **237,665**, with **428 energy, 36 missiles and count 1**. The baseline
cartridge matches all 11,757 frames since the final save. This is a CPU checkpoint;
the SRAM save above predates the nest.

**Reference ending reached:** the World cartridge defeats the Queen, hatches
and escorts the baby, enters the ship and reaches “The End” at frame **256,811**.
The ordinary-input route ends in credits mode `$13`, animation `$15`, scrolling
complete, with the naturally accumulated game time **2:48**. This is World-only
route evidence, not completion of the GBA port or a fresh-file integration proof.

**Native ending verified from the 16-Metroid save.** Build 37 matches the corrected reference through the Queen's defeat, hatchling, ship and every credits frame, including the LCD restart at frame 249,206. The natural ending shows 2:48 at frame 256,811. Setting the hour field at the first credits frame separately reproduced the three other ending variations. Fresh-file integration uses the expanded runner below. [Native ending screen](evidence/ending-248.png)

The [area checklist](area-checklist.md) indexes all 1,792 map coordinates and all 45 upgrade placements. It records which persistent pickup flags were set in file 1 at the final pillar. Optional pickups include Hi-Jump Boots in D:D9 and the Arachnus / Spring Ball encounter in D:C0.

The fixes preserve the interrupted polling instruction across VBlank, accelerate
camera loops with original-ROM register/flag/clock checks, and stage future room
scroll from the original display list. Later source writes refresh only pending
segments. Slower sprite-admission and ARM compiler experiments were reverted.
The [native profiler](../tools/profile-native.c) uses the matching ROM, symbols,
snapshot and recorded input. No executable snapshot code is patched.

**Earlier credits diagnostic:** candidate 28 matches the hatchling, ship return and five
LCD-off loading frames from a diagnostic Queen exit. At **249,206**, checked state
now matches and the native update fits in **255,345 cycles**; pixels still differ
because World has restarted to black while native retains the white loading
screen. The bounded VRAM/SRAM loaders preserve original writes and clocks. This
is not an accepted ending or fresh-file completion.

Focused checks cover 64 camera-actor cases, 170 poll boundaries, 1,728 neck
boundaries, 48 LCD-off VRAM transfers, six credits-SRAM transfers, eight original
STAT display-list cases and 64 early-mask cases, alongside the earlier handler
and OAM fixtures. `check-queen-raster` is included in the final suite. The replay
harness and its pixel/state assertions remain unchanged. No full suite was rerun.
See [attempts, measurements and immutable builds](omega-attempts.md).

**Reference-core timing issue:** World-only tracing finds a six-clock phase drift
on frame 239,426 and a further three clocks on 240,523. At the first event,
scanline 70 lasts 462 clocks after an SCX change. mGBA 0.10.5 computes the Mode 3
length using one SCX value, then recomputes HBlank using the changed value; its
[source includes a TODO to cache those bits](https://raw.githubusercontent.com/mgba-emu/mgba/0.10.5/src/gb/video.c).
[Pan Docs](https://raw.githubusercontent.com/gbdev/pandocs/master/src/Scrolling.md)
says the low three SCX bits are sampled at the beginning of a scanline. This
supports treating the later HUD divider drift as a reference-core issue requiring
separate verification. No phase offset, skipped pixel comparison or emulator
patch has been introduced to hide it.

Use `make -C gba -j4 CORRECT_SCX=1 check` to run the full suite with the version-specific reference correction on the ending replay. This also runs the 64-case SCX test on each reference configuration. Omit the variable to compare the stock emulator.

The fresh-file runner is now wired through `make -C gba check-finish-game`
(and the final `check` target), but this expanded run has not yet passed. It starts
with the existing first-hunt progression, uses the fourth-quake save produced by
that run, verifies the supply-loop reload, and continues through all 49 ending
segments. Four later save checkpoints verify SRAM and fresh-core inventory on
separate branches before restoring the ordinary-input continuation. A duplicated
1,830-frame overlap in `roof-gamma.txt` was removed; the permanent ending chain now
matches all 256,811 accepted reference inputs exactly. Failed exploration elsewhere
still requires review before the final suite.

The following recordings are retained **provisionally, World-only**:

| Recording | Ending frame | Observed endpoint |
| --- | ---: | --- |
| [Queen approach](to-queen.txt) | 238806 | Queen health 150 |
| [Queen fight](queen.txt) | 242491 | Queen defeated, count 0, health 499 |
| [Queen exit](queen-exit.txt) | 242823 | Surface graphics, F:A8 |
| [Hatchling](hatchling.txt) | 243187 | Baby state 2, controls released |
| [Ship return](return-to-ship.txt) | 248967 | Ship pickup triggers credits preparation |
| [Credits](credits.txt) | 256811 | The End, time 2:48, final animation |

The credits recording waits 7,844 frames: the final animation begins after
7,724, followed by 120 frames to show its loop. This removes 4,456 unnecessary
frames from the first reference recording, and the shortened World endpoint
has been rechecked. Other recordings
still have cleanup candidates, notably the plateau crossing and older failed
loops. They must be shortened and independently revalidated before the final
suite. Fresh-file integration, death/ending coverage and final checks remain.

## Final nest verified

| Recording | Ending frame | Count | Frames | Native check, seconds |
| --- | ---: | ---: | ---: | ---: |
| [Final cavern](to-final-cavern.txt) | 226213 | 1 | 305 | 1.154 |
| [Final refills](final-refills.txt) | 228258 | 1 | 2045 | 3.779 |
| [Final lab](to-final-lab.txt) | 230326 | 1 | 2068 | 3.769 |
| [Nest trigger](to-nest-trigger.txt) | 231287 | 9 | 961 | 2.092 |
| [First larva](first-larva.txt) | 232136 | 8 | 849 | 2.017 |
| [Second larva](second-larva.txt) | 233599 | 7 | 1463 | 2.938 |
| [Third larva](third-larva.txt) | 234344 | 6 | 745 | 1.837 |
| [Fourth larva](fourth-larva.txt) | 235023 | 5 | 679 | 1.752 |
| [Fifth larva](fifth-larva.txt) | 235574 | 4 | 551 | 1.709 |
| [Sixth larva](sixth-larva.txt) | 236124 | 3 | 550 | 1.573 |
| [Seventh larva](seventh-larva.txt) | 237032 | 2 | 908 | 2.052 |
| [Last larva](last-larva.txt) | 237665 | 1 | 633 | 1.617 |

These twelve checks total **26.288 seconds**. The overlapping exploration window
was **64.163 minutes** when the last larva was documented; initial context reads
were unmeasured, and subsequent Queen diagnosis is separate. Route discovery,
freeze alignment and the first two larva fights consumed most of that window.
Failed branches are discarded; the first two accepted fights still have cleanup
candidates. The full suite remains deferred until the ending route is stable.

## Final Alpha and all Omegas verified

The accepted route continues from the count-6 Ice pillar through full refills,
the last Alpha and all four Omegas. The native cartridge is unchanged:
SHA-256 `dc76962f1e19eba79aa7ea0c76f6b676479422291bca11f56478586eece01758`.
The unmodified independent replay harness compares each accepted frame, including
pixels, movement, inventory, sound state, enemy state and progression fields.

| Recording | Ending frame | Displayed count | Frames | Measured native check, seconds |
| --- | ---: | ---: | ---: | ---: |
| [Refills](omega-refills.txt) | 168169 | 6 | 5824 | 6.425 |
| [Approach shaft](to-omega-shaft.txt) | 172572 | 6 | 4403 | 4.914 |
| [Final Alpha](to-final-alpha.txt) | 178889 | 5 | 6317 | 7.083 |
| [First Omega approach](to-first-omega.txt) | 183903 | 5 | 5014 | 5.802 |
| [First Omega](first-omega.txt) | 185025 | 4 | 1122 | 1.694 |
| [Drained passage](to-omega-tunnels.txt) | 190624 | 4 | 5599 | 6.466 |
| [Plant entrance](to-plant-tunnels.txt) | 192240 | 4 | 1616 | 2.198 |
| [Second Omega approach](to-second-omega.txt) | 198271 | 4 | 6031 | 6.899 |
| [Second Omega](second-omega.txt) | 199744 | 3 | 1473 | 2.090 |
| [Third Omega approach](to-third-omega.txt) | 203481 | 3 | 3737 | 4.457 |
| [Third Omega](third-omega.txt) | 204981 | 2 | 1500 | 2.114 |
| [Final Omega approach](to-final-omega.txt) | 212048 | 2 | 7067 | 7.771 |
| [Final Omega](final-omega.txt) | 213757 | 1 | 1709 | 3.283 |

Omega health is 40 in the World ROM. Its AI (`02:7631`) rejects vertical
missiles and takes three damage from horizontal back hits versus one from front
hits. The bounded World-only search now favors back positioning and ammunition
conservation, relaxing that cost for finishing sequences. The four fights use
22, 16, 14 and 16 missiles respectively; the third fight is the minimum 14 shots.
These are ordinary-button recordings, not changes to enemy behavior.

`IF_MET_LESS` is inclusive: `doorToken_compare` compares the operand against the
real count and branches on no carry. At displayed count 5 / real `$13`, door
`045` redirects the upper loop into B9E. After the first Omega, real `$12`
selects the drained lower fork. Treating the name as strict comparison caused
an unnecessary loop. Other difficulty came from ledge clearance, spike caps and
normal jumps that cannot renew Space Jump. The [attempt notes](omega-attempts.md)
retain measured search results, failed hypotheses and the corrected routes.

The continuation's first eleven accepted native checks total **49.856 seconds**
for 41,185 frames, from 172572 to 213757. Its measured exploration window was
110.351 minutes when this result was documented, including diagnosis, helper
work and these overlapping checks. Initial context reads were not timed; no
precise split is claimed. The complete suite has not been rerun while the ending
route is still developing. Permanent ending assertions, route cleanup, cold
reloads, remaining timing audits, death/ending coverage and reproducibility remain.

## Phase five

The existing fourth-quake approach and crossing lead to bank `$0A`, (404, 2724).
[phase-five.txt](phase-five.txt) records the next 10,200 input frames: both Octroll
hallways, the shaft between them, the Gamma in bank `$0B`, spawn `$45`, and the
fifth quake. [Assertions](compare.c)

| Source | Exit | Script | Destination |
| --- | --- | --- | --- |
| `$0A:A0` | Left | `$189` | Warp to `$0B:F0`, then scroll left into `$0B:FF`. |
| `$0B:F9` | Left | `$1B4` | Warp to `$0C:6B`, then enter the shaft at `$0C:6A`. |
| `$0C:4A` | Right | `$BF` | Warp to `$0B:4F`, then wrap right into the second hall at `$0B:40`. |
| `$0B:43` | Right | `$1F0` | Load Gamma graphics and enter its chamber at `$0B:44–45`. |

From the original 204-energy starting save, the hunt ends at (1188, 1236), bank
`$0B`, with 15 Metroids, 87 energy and 51 missiles. The ten hit frames, measured
from the cold boot at the 16-Metroid pillar, are 31,650, 31,778, 31,798, 31,856,
31,928, 31,948, 32,009, 32,029, 32,191 and 32,417. Screen shake has ended by 33,617;
Plasma Beam is reselected at 33,625.

The focused comparison used the unmodified `verification/replay.c` with independent
World and GBA cores. All 33,625 frames matched, including the reused approach,
every displayed pixel, inventory, enemy hits and quake state. Focused verification
took 35.268 seconds. The cartridge hash remains
`a560868604331b45f9620911880dc669598225a97d15c6dd1eb11212e7f22d05`.

## Refilled expedition and phase six

The accepted development branch now starts with [supplies.txt](supplies.txt):
15,289 ordinary input frames take the original 16-Metroid pillar save to the
established energy refill and back. A fresh-core reload restores (3754, 3228),
379 energy and 73 missiles. Independent World/GBA verification matched every
frame, all 8,192 World battery bytes and the reload in 16.410 seconds.
The resulting World battery SHA-256 is
`6466ca2e76e2cbab43f96cf0ed6f251be9456c5eace7bb5f98cdd1ae8a89b56b`.

[to-alpha-refill.txt](to-alpha-refill.txt) starts at that refilled cold boot.
Its 50,476 frames cover the fifth-quake hunt, the complete return across both
Octroll halls, the newly drained phase-six entrance, the lower two-husk fork,
and the energy refill beside the Alpha chamber. The Gamma falls at frame
30,734. The first Octroll hall costs only ten energy on the outbound crossing;
the return crosses it without damage. The route ends at (1549, 372), bank `$0A`,
with 399 energy and 36 missiles. All frames, pixels, tracked inventory, active
enemies, hit timing and quake state matched the native GBA in 51.379 seconds.

[sixth-quake.txt](sixth-quake.txt) continues for 12,936 frames. The Alpha in
bank `$0A`, spawn `$40`, falls at frame 52,012, leaving 14 Metroids. The route
returns through the first Flitt hall, climbs the upper branch of the central
shaft, crosses the second Flitt hall, and refills missiles in the right alcove
of `$0A:37`. The Gamma in `$0A:36`, spawn `$41`, falls at frame 62,204 and queues
the sixth quake. The recording ends at frame 63,412, (1613, 884), bank `$0A`,
with 13 Metroids, 226 energy, 63 missiles and no remaining shake. The focused native comparison passed all 63,412 expedition frames in 64.940
seconds, including the previously verified approach. The count-13 state is not
yet a pillar save or a cold-boot checkpoint.

### Confirmed phase-six connections

| Source | Exit | Script | Observed destination |
| --- | --- | --- | --- |
| `$0A:60` | Left | `$33` | Warp `$0C:EA`, scroll left into `$0C:E9`. |
| `$0C:B9` | Left | `$B1` | Warp `$0C:75`, enter `$0C:74`; climb through `$64` to `$54`. |
| `$0C:54` | Left | `$78` | Warp `$0B:F5`, enter the first Flitt hall at `$F4`. |
| `$0B:F1` | Left | `$9A` | Warp `$0A:08`, enter `$07`; descend into `$16–17` for the Alpha. |
| `$0C:99` | Right | `$CE` | Warp `$0C:65`, enter `$66`; climb its right side through `$56` to `$46`. |
| `$0C:46` | Right | `$77` | Warp `$0B:F4`, enter the second Flitt hall at `$F5`. |
| `$0B:F8` | Right | `$9D` | Warp `$0A:25`, enter `$26`; descend into `$36–37` for the Gamma. |

The energy refill is (approximately) at `$0A:16`'s left border; Morph Ball fits
the low passage at Samus Y 372. The missile refill is in the right alcove of
`$0A:37`; jump onto its ledge, then roll in at Samus Y 868. Do not chase
ordinary enemies for random drops when these refills are available.

### Geometry and input lessons

The map helper previously added OAM offsets twice. Collision callers add those
offsets, but `getTilemapAddress` at `00:22BC` subtracts them. The corrected
[map helper](../tools/map.py) marks X plus 8 and pose-dependent Y: plus 10 for
standing, plus 22 for Morph Ball. Standing map collision bounds run from Y
minus 8 to Y plus 28 and X plus 3 to X plus 12.

The upper Morph Ball corridor in `$0A:81` leads to a blocked pocket in `$84`.
Drop off the corridor's left ledge, then jump right through the lower opening
before continuing through `$85` and the `$0C:04–14` maze. The maze requires
rolling around the isolated upper block and descending around successive
left and right ledges; nearby coordinates alone do not describe the route.

Space Jump controllers can stall beneath a platform. Back away from its edge
before jumping. A long jump can also miss a low doorway: 24 frames of Right+A
followed by Right crosses the 48-pixel Flitt-hall exit. Releasing horizontal
input in flight can preserve motion, so settle deliberately on small ledges.
The combat helper now waits while `$C463` reports an entrance cutscene, avoiding
missile consumption while the Metroid is invulnerable.

## Continuing work

Completion is still unproven. The remaining gates are:

- Match the Queen intro, fight, death and exit on native; check physical scanline
  deadlines as well as total frame time. Match hatchling block clearing, ship
  entry, credits text/stars and the final ending animation.
- Connect the ending recordings to the existing fresh-file progression chain,
  retaining independent World/native comparisons, SRAM equality and cold boots.
  The supplied 16-Metroid battery is a development starting point, not the final
  fresh-file proof.
- Remove failed exploration loops and unnecessary waits, especially the older
  Tower loops, first larva fights and return plateau damage. Revalidate each
  changed route; shortening changes enemy and animation timing.
- Resolve the recorded death/countdown difference and cover continue/reload and
  the ending conditions missed by the normal 2:48 completion.
- Audit optimized-helper interrupt boundaries and busy-room timing, and account
  for room/upgrade coverage, including the optional Arachnus/Spring Ball route.
- Run the full suite on the stable ending candidate and reproduce the build.
  Report hardware results separately; hardware is not currently available.
  A revision tag cannot be created while `.git` is only a placeholder.

The Tower, final Alpha, Omegas, final save and eight larvae have already passed
focused native comparisons. The World ending route is established. Earlier
sections below preserve historical route discoveries and failures; their
then-current “remaining” lists are superseded by this list and the status above.

## Tower development log

The World route reaches bank `$09:E4` at expedition frame 84,635 with
12 Metroids, 25 energy and 36 missiles. The native continuation from the
verified frame-77,572 pair first differs by one pixel at (34, 0), frame
78,754; tracked state and VRAM agree there. This is an unresolved renderer
regression, not a passed native checkpoint.

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Tower entrance, initial approach | `/tmp/finish-tower-entry12`, bank 9, (1182,3716), count 12 | Reach left wall passage through E3 | Initial command timing not captured | Target (960,3750) reached; left input stalls at (941,3748). Crouching variants also stall. | Inspected map: the left passage is above this ledge; restore entrance snapshot and jump toward (800,3690). |
| Tower entrance, corrected height | Same entrance snapshot | Clear the ledge, then use E3 left door `$00E`, which warps to bank E screen CC | Seek CPU time 4.427 s; exploration includes map inspection | Reached (807,3688), energy 21, at frame 85,027. | Cross left door; inspect active interior graphics and proceed toward save/refill. |

Timing for the resumed Tower exploration is measured from the monotonic start
record in `/tmp/finish-tower-timing.json`; final totals remain pending.

The pillar in `$0E:AA` is activated with **Start**, after landing on its top.
At frame 87,436 the World save is confirmed by changed SRAM in
`/tmp/finish-tower12-verified-world-battery` (21 energy, 36 missiles, count 12).
Earlier files named `tower12-battery` and `tower12-actual-battery` still contain
the old count-16 save and must not be used. The left exit reaches `$09:C0`;
that low-health ascent was discarded. Return down `$0E:BB–CB` for the right
Tower exterior instead.


### Tower roof and timing investigation

The low-health Gamma-refill branch was discarded after repeated lethal contacts.
The alternative entrance-Gamma `sentry` controller also lost more health than the
accepted fight and is excluded from the final route. The eight-frame hall cut
was rejected: its World replay died and restarted a new file, rather than
reaching the expected save. None of these branches establishes native proof.

From the Tower pillar, return via `$0E:BB–CB` to `$09:E3` and climb the right
side at X 870–910. The actual roof is near Y 660; the rock ceiling near Y 130
is not the building roof. The left roof hole near X 376 uses door `$003`
down into the invisible `$0E:1A–1B` passages. Collision glyphs, rather than
black screenshots, reveal these corridors. Bombs have a **96-frame fuse**.
The upper corridor's right shaft has bombable ceiling at X 2928–2960, Y 352.
A bomb jump at X 2942, then Down to enable Spider Ball, Right to touch the
shaft wall, release, and Up climbs it. Door `$0F8` returns upward into
`$09:22` **under** the roof husk. The Energy Tank at (632,696) cannot be
reached by falling through that solid husk from above. Drop from Spider Ball
and roll left beneath it to collect the tank. The optional dark-room missile
tank branch was discarded before reloading the roof approach.

The native renderer remains unchanged after reverting both fixed-offset timing
experiments. World instruction tracing at frame 78,754 proves VBlank entry
latency of 32 clocks, with interrupted return PC `04:4A72`; the native frame
handler assumes 20. Both cores enter the DMA routine at their relative tick
4,400 and transfer its first byte at 4,428. The original scanline therefore
sees the old sprite at X 39 where the native approximation has replaced it
with X 40. An earlier case at frame 30,577 has the normal 20-clock latency;
a fixed DMA offset breaks that case. The next timing fix must preserve
instruction-boundary interrupt latency, not shift every DMA transfer. Native
snapshots also contain executable IWRAM: loading one after a code change can
restore old machine code. Reconstruct changed cartridges from SRAM cold boots.


The roof tank is now confirmed in the accepted World branch at frame 97,102:
(629,676), bank 9, **499 energy, four Energy Tanks, 36/80 missiles, count 12**.
The focused independent native continuation from the cold-replayed Tower pillar
matches all 9,666 additional frames in **9.970 seconds**, using the unmodified
`verification/replay.c`. The timing candidate's preceding 87,436-frame cold replay
passed in 89.013 seconds with diagnostic code that only adds failure dumps; an
unmodified-harness cold replay and explicit SRAM equality/reload assertions are
still required before final integration. The full suite remains deferred until
the credits candidate is stable. The pillar and roof recordings still require
failed-loop cleanup and permanent endpoint/hit assertions.

The invisible-room bottom floor opens only one 16-pixel block per bomb: align
Samus's full X+3..X+12 bounds within that block before dropping. At X2678 these
bounds straddle the remaining block; X2675 fits and reaches Y436. The roof tank
has a long collection animation; increased HUD energy alone does not mean input
has resumed. Wait for the collection flags or confirm actual movement.


The timing implementation now keeps the original compact native blocks for the
common path and selects annotated native blocks in the last 8,192 clocks before
the gameplay deadline. Those annotations retain SM83 instruction boundaries and
conditional-branch extensions, so `scene_vblank` can preserve interrupt-entry
latency. The candidate is 1,691,925 bytes. Optimized helper-loop boundary coverage
and final busy-room cycle checks remain to be audited; the old fixed-offset
experiments are not present in the renderer.

The roof's upper-right passage is `$09:13` Right → `$0B:4D–4E` → Right door
`$06C` → `$0A:F4–F5`, a sand-filled Gamma arena (spawn `$44`). Inspect collision
properties before calling the sand ordinary rock: its glyphs `$5A–5B` have
shot/bomb properties `$60`. Bombs establish a traversable Morph Ball route;
the attempted level shots did not create enough clearance. Keep those failed
holds out of the accepted recording. The helper file for a bounded bombing
chunk is four repetitions of `3/12 121/10` (496 ordinary frames).


The roof Gamma (bank `$0A:F5`, spawn `$44`) falls at frame **105,010**,
leaving count **11**, 393 energy and ten missiles. Normal button combat records
all ten health changes. Sand restores when the camera streams its ROM metatiles
again, so the return needed bounded bombing chunks too. At frame **107,958** the
accepted World branch is back outside the upper-right Tower door at (972,388),
bank 9, with 373 energy and ten missiles. Next reach the fixed missile refill
in `$09:73` before a Zeta fight. Keep the original game-completion goal intact.


The fixed missile refill is confirmed at frame **108,705**: bank `$09:73`,
(781,1908), **80/80 missiles**, 373 energy and count 11. From the right shaft,
land near (849,1924), morph, and roll left to (813,1940). Enable Spider Ball,
release, press Up for 32 frames to (813,1909), release, then Left for 40 frames.
This reaches the refill directly; no random-drop farming is needed. A standing
jump is required after leaving the alcove: the in-air unmorph jump is a normal
jump and cannot renew with Space Jump until Samus lands and starts a spin jump.


Door `$005` in `$09:53` is behind the **bombable left wall at X864–879,
Y1440–1455**. Its opening is at Morph Ball origin Y1428, not Y1396.
The static map has ordinary solid wall above that gate; targeting a point inside
it sends the search toward a distant opening and is not local progress. Use
Spider Ball on the exterior wall to approach the gate, then bomb it and roll
left. The doorway leads to the Zeta/Screw Attack interior. The unbounded guess
at Y1396 was discarded and must be excluded from the final recording.


The reliable approach to door `$005` descends the **straight Tower wall from
the roof**, avoiding the missile-refill alcove's corners. At roof (861,676),
morph, enable Spider Ball with a new Down press, then Right for 60 frames to
(876,720). Down follows the wall to Y1430. Bomb there, wait for the 96-frame
fuse, cancel bomb knockback with Down then A, and roll left to (813,1428).
Enable Spider, Up 32, release, then Left 100 and wait through the door.
The observed arrival is **(3032,900), bank E**, inside the Zeta/Screw Attack
complex. The earlier attempts at approaching the gate from Y1396 or from
inside the refill alcove were discarded.


The first Zeta on this route (bank `$0E:3A`, spawn `$45`, World AI pointer
`$7276`) falls at frame **116,253**, leaving **10 Metroids**, 53 energy and
48 missiles. The corrected controller fired 32 missiles for its 20 hits.
The World AI's hurt routine explicitly rejects **upward missiles**; the old
controller stalled below it and wasted ammunition. Horizontal and downward
missiles are accepted. Combat now identifies that AI pointer and climbs instead
of firing up. A separate correction treats the 8-bit onscreen delta as signed:
at camera X2725, the Zeta's stored X243 represented -13 onscreen, not a target
to the right of Samus. Both corrections affect exploratory input selection,
not the native game's AI or damage rules.


Screw Attack is collected at frame **119,482**: equipment changes from `$69`
to `$6D`, with count 10, four tanks, 53 energy and 48 missiles. The upper nook
in `$0E:2A` is reached by climbing the arena shaft to (2676,694), then moving
left 32 frames and landing at (2641,724). Bomb jump and place a second bomb in
the air to open its ceiling at X2640–2655, Y688–703. While bombed, Up followed
immediately by A grants the normal in-air unmorph jump; use it to enter the
upper room. The Screw Attack room's corresponding ceiling block is at
**X2976–2991, Y688–703**. Align the floating bomb within that 16-pixel block;
straddling X2992 leaves the ceiling unopened. The opened VRAM entries were
confirmed as `$FF` before jumping. From the upper platform, jump left for
12 frames and fire left to open the orb and collect it. Wait for the pickup
animation before navigating again.


### Platform Gamma and reusable Tower refills

The platform Gamma in `$0E:08` (spawn `$4A`) falls at frame **127,020**,
leaving **9 Metroids**, 339 energy and 31/80 missiles. From Screw Attack at
frame 119,982, all **7,038** frames match independently in the World and native
GBA cores with the unmodified harness (**7.405 seconds**).
[screw-to-platform-gamma.txt](screw-to-platform-gamma.txt) is the provisional
recording; it still contains exploration waits and needs cleanup before final
integration. The successful fight uses the right ledge at (2267,124), where
tracking the Gamma's facing and firing avoids chasing it through the bottom door.
The preceding 600-frame Plasma-only sentry is unnecessary and must be removed.

From the Zeta exit `$0E:3B`, Spider Ball climbs over the 16-pixel husk in the
low corridor. The right door returns to (794,1412), bank 9. Right 25, release,
Down 40 follows the small passage to (842,1428). Unspider, roll right to the
bombable wall, bomb, cancel the boost with Down then A, and continue right.

The platform room is entered **upward** from `$09:84` around X1170, Y2048.
Climb left of the outer overhangs at X1090–1110 to Y2170 before steering right.
After the upward door, hold Left+A during the entry and climb the chamber's
left side to Y94. Land on the platform at (2152,100). The hidden energy refill
is (2061–2067,196), reached through the Morph Ball slot at Y68. Spider Ball
must touch the left cave wall before Up can follow its contour into that slot;
holding Up while still on a floating platform only loops around the platform.
The initial low-health approach happened to enter after enemy knockback; the
return at count 9 confirmed the wall-contour route without that dependency.

To leave the refill, enable Spider Ball, press Right to touch the shaft's right
wall, release, and climb about 140 frames. This rounds the corner at (2078,68).
Right follows the narrow slot. Unspider and roll right to fall through the
bottom exit. A 128-frame climb starting at Y196 stops short of the corner;
the same duration from Y187 succeeds, so starting coordinates matter.

At count 9, the refill restores **499 energy** at frame 128,393. From the lower
exterior, normal-button search reaches (877,1986). Follow the Tower's wall
with Spider Ball up from (861,2069) for 200 frames to (842,1924), then unspider
and roll left to (813,1940). Up 32 and Left 40 with releases reaches the missile
refill at (781,1908). At frame **130,316**, Samus has **499 energy and 80 missiles**.

The next Zeta route is `$09:A4` Right at Samus Y2692 → `$0B:58–5C` → Right →
`$0A:F8–F9` (spawn `$45`, 20 health). The outer approach must pass the ledge
on its left before steering into the right opening. The spike hall needs short
Space Jumps; the final exit corridor is Y1392–1439, standing origin Y1412.
The Zeta arena is filled with destructible sand. Crouch with **one** Down frame,
then fire Plasma to clear the lower row; return to standing shots to open the
walking path. Holding Down 20 instead morphs. Upward Plasma shots open vertical
clearance. Sand returns when it streams offscreen, so clear a local fighting
space rather than traversing the entire arena repeatedly.

The first combat controller stalls directly below the Zeta in a narrow sand
cavity. Three stalled chunks established that jumping there gives no horizontal
or downward firing angle. The changed approach clears the sand and uses a bounded
search over ordinary buttons; experimental driver `/tmp/m2-explore-duel` is not
native proof. A successful sequence must be recorded and replayed independently.


### Tower completed in the World route; native performance investigation

The sand Zeta falls at **136,232**: count **8**, 235 energy, 59 missiles.
After clearing a local corridor with crouched/standing Plasma shots and opening
its ceiling with upward Plasma fire, bounded normal-button search defeats its
20 health in 744 accepted frames (21 missiles, 128 energy lost). The exploratory
search CPU durations were 9.583, 9.758, 10.456 and 5.837 seconds. Its selected
inputs are in [to-sand-zeta.txt](to-sand-zeta.txt), not a change to the game's AI.
The earlier cramped-cavity combat and broad, regrowing-sand experiments were
rolled back; do not retry them.

The return, health refill and pillar save are in
[sand-zeta-to-pillar.txt](sand-zeta-to-pillar.txt). At **143,106**, the World save
is (2699,2668), bank E, count **8**, 489 energy, 59 missiles, four Energy Tanks,
Plasma and equipment `$6D`. A World cold boot restores exactly that inventory
and position. `/tmp/finish-tower8-world-battery` is the actual saved battery.
The refill shaft requires the whole Morph Ball to fit: X2068 catches the right
edge; unspider and move left to X2064 before falling to (2064,196).

From the pillar, jump left over the low step into its left exit. The warp returns
to `$09:C0` at (256,3184). Climb the outer left shaft at X90–110 to Y2428 and
exit left through `$09:90` (opening Y2416–2463). The spike hall leads left into
bank B screen 01. The final Gamma (spawn `$42`) falls at **146,744**, count **7**,
395 energy and 49 missiles. Bounded input search lands all ten required hits
with exactly ten missiles. [Route](to-final-gamma.txt)

Return through the spike hall, fall in the left exterior shaft, and use the
lower-left opening `$09:E0` at standing Y3716. The exit is reached by falling
near X90; holding left too early lands on the ledge at Y2948. The next spike
hall is `$0B:D0–D1`. Its left door reaches the final Zeta (spawn `$4E`) in bank B
screen 04. Hold Left+A when its entrance cutscene releases; waiting near the
right doorway lets knockback push Samus back out. Its 20 health falls at
**150,844** using 20 missiles; count **6**, 169 energy, 29 missiles, quake timer 3.
[to-final-zeta.txt](to-final-zeta.txt) includes the following six neutral frames.
The quake and shake are both finished by **152,173**, outside the Tower.
Ice Beam and resource refills are next, then the Omega region, Queen, hatchling,
ship return and credits. The game-completion goal is still incomplete.

The independent native cold replay through count 9 passes **127,020** frames
with the unmodified harness in **135.346 seconds** on candidate
`78df590e035698c3ae59af9d32726ea61baa28c5e0f1ed68f3ab58b38da684f8`.
The continuation toward the sand Zeta first fails at **134,146**, square-one
sound state `$CEC1`: World `$0A` (Plasma shot), native zero. This is a physical
GBA frame overrun, rather than a shifted gameplay counter: instruction tracing
shows the native sound starts after 280,896 physical CPU cycles although its
emulated clock is correctly 69,224. The original trace reached that write near
306,863 cycles and cleared the request at 311,512.

The 1,024-clock timing-window experiment failed the same frame and was reverted.
Faster enemy metasprite expansion and inactive render-slot bookkeeping preserve
all preceding **134,145** compared frames, but still put the sound write at
284,050 cycles and the request clear at 288,699. ARM compilation of the sound
bank is slower (297,324 and 303,020 cycles respectively), so it too was reverted.
The CPU profiles are `/tmp/finish-sand-profile*.log` and the independent replay
results are `/tmp/finish-render-v[2-4]*`. Native CPU snapshots contain executable
IWRAM; each candidate was reconstructed from a fresh SRAM boot.

The first song-copy performance candidate added a direct copy for the sequencer's
nine-byte channel-state loop. Like the two renderer shortcuts, it falls back to
the original instructions if the optimized operation could cross VBlank. Its
SM83 costs are 48 clocks per byte, 4 fewer for the untaken final branch, plus
RET, less the first load already charged by the translator. The candidate hash
is `c09d3dd9c3d5db4d80766197e4481aaf9e661cc919f3256c5be468090ad944cd`.
That candidate produced no accepted comparison; the corrected build and its
completed SRAM/cold-reload checks are recorded in the next section. Final integration,
failed-loop cleanup, optimized-helper timing audit, busy-room budget checks,
death/ending cases and the complete suite are still required.


### Verified count-6 Ice Beam save and performance fix

The finished Tower route reaches the pillar at **162,345**: (2699,2668), bank E,
count **6**, 126 energy, 24/80 missiles, four Energy Tanks, equipment `$6D` and
Ice Beam (`$D055 = 1`). All 8,192 World battery bytes match native SRAM, and
fresh cores restore that position, inventory and the bank-E Zeta/Gamma defeat
flags. The World battery is `/tmp/finish-tower6-ice-world-battery`; the complete
ordinary recording is `/tmp/finish-through-tower-ice-save6.txt`.

Ice is in `$0E:8A`, accessed through the gallery below the floating platform in
`$0E:4B`. Its floor opening is X2928–2975; the shallow notch in `$0E:4A` is not
the gallery entrance. Descend the gallery, then climb to the bottom beam door at
(2842,2180). Five leftward missiles open it. Inside, jump onto the left platform,
jump/fire left to open the orb, then jump left again to collect Ice. At frame
**157,809**, the beam is `$01`. [Quake and Ice inputs](tower-quake-and-ice.txt)

Return up the gallery via its floor opening, around the left side of the upper
floating platform, and through `$0E:4A`'s left door. Outside, `$09:B0` Right at
Y2948 reenters the **bottom beam gallery**, whereas `$09:C0` Right at Y3204
returns to the **save pillar**. Leave the B0 ledge to the left, verify that Samus
is falling below it, and wait to Y3138 before steering right. A static-map search
can incorrectly prefer the earlier B0 doorway; a partial result is not arrival
at C0. [Return and pillar save](ice-to-pillar.txt)

The native candidate is **1,692,821 bytes**, SHA-256
`dc76962f1e19eba79aa7ea0c76f6b676479422291bca11f56478586eece01758`.
Enemy metasprite expansion, inactive render-slot bookkeeping and nine-byte song
state copies use faster native loops with the original registers, flags and
SM83 costs. They use the original instruction path near a VBlank crossing.
The song loop's final AND leaves **half carry set**, corrected before acceptance.
The optimized World loops are `01:5A61` (enemy metasprites), `01:5A21`
(render dispatch) and `04:4D6C` (song-state copy), as identified in the verified
ROM symbol file and corresponding bank assembly.
The timing-window and ARM sound-bank experiments are absent from this build.

| Independent check with unmodified replay harness | Frames / scope | Measured seconds | Result |
| --- | --- | --- | --- |
| Fresh SRAM boot to just before the Plasma case | 134,145 | 142.414 | Pass |
| Plasma case, sand Zeta and Tower pillar | 8,961, ending at 143,106 | 10.676 | Pass |
| Repeat continuation plus all battery bytes and fresh count-8 reload | 8,961 plus cold boot | 11.231 | Pass |
| Final Gamma, final Zeta, quake and Ice | 17,737, ending at 160,843 | 18.780 | Pass |
| Return to the pillar with Ice | 1,502, ending at 162,345 | 1.937 | Pass |
| Repeat return plus all battery bytes and fresh count-6 reload | 1,502 plus cold boot | 2.371 | Pass |
| Standing jump and passage smoke test | 22 CSV rows and 2,708 passage frames | 3.952 | Pass |

The original Plasma problem frame now starts its sound at **265,609 native
cycles**, clears the request at **270,258**, and finishes the update at
**272,318**, below the **280,896-cycle** GBA frame interval. Profiling used the
freshly produced current-cartridge snapshot; `/tmp/finish-sand-profile-v5.log`
contains the trace. The earlier helper-only and ARM candidates remain failed
experiments, not accepted builds. The first song-copy candidate was terminated
without a completed comparison or reliable total duration; it is not proof.

Native snapshot fingerprints and producer frames are in
`/tmp/finish-current-native-snapshots.json`. The current pair is
`/tmp/finish-native-tower-ice-save6-0/1`. Do not reuse earlier native snapshots
with this cartridge: they contain old executable IWRAM. The World explorer's
resume snapshot is `/tmp/finish-tower-ice-saved6` (session 91134); its journal
continues the whole accepted route without a mid-route cold boot.

**Historical work list at the count-6 checkpoint:** replenish resources; complete the Omega region, Queen, hatchling,
ship return and credits; shorten failed exploration and waits; integrate the
ending route and permanent assertions; audit older optimized-loop interrupt
boundaries; check busy-room budgets, deaths and ending conditions; then run the
full suite and reproduce the final build. No game-completion claim is made.
