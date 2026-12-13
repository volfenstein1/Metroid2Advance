# Faster Spider Ball development

Objective: attached movement should average 1.75 pixels per gameplay update,
between World's 1-pixel Spider Ball and 2-pixel Morph Ball. Falling, jumping,
detaching and normal Morph Ball retain their original speeds. The final
cadence is 2, 2, 2, 1 pixels using the original gameplay frame counter.

World geometry and mechanics: `poseFunc_spiderRoll` at `00:1083` chooses a
surface direction and tries a secondary direction if blocked. Right and left
enter `samus_rollRight.spider` (`00:1C94`) and `samus_rollLeft.spider`
(`00:1CC5`); up and down load one pixel at `00:1146` and `00:1152`.
Morph entries load two pixels. The first implementation used larger steps with the original
collision routines. Airborne Spider Ball also calls the horizontal entries,
so the speed override is limited to attached rolling pose `$0B`.

The nearby landing-site fixture boots a fresh file, grants Spider Ball (`$D045` bit
5), then uses three separate Down presses to crouch, morph, and attach.
This fixture tests movement and does not prove acquisition of the upgrade.
The existing ship ledge fixtures establish the hull geometry for ceiling checks.
The leftward trace confirmed the western rock ledges separately.

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Landing-site surface trace / 1 | Fresh native boot at (1608,2004), face-screen pose; grant Spider Ball and attach via buttons | Holding Left should trace the floor and western rock ledges without losing contact; inspect up to 400 frames, stop at 120 without position progress | 1.776 s / 1.776 s | Native trace climbed the western wall but lost contact at (1346,1956); the original 1-pixel trace instead rounds the outside corner and descends at x1347. A 2-pixel step skipped the contact transition. | Replace larger steps with repeated 1-pixel movement and resample contact between them |
| Western outside corner / 2 | Same fresh gunship fixture, native build with repeated 1-pixel substeps | The trace must descend at x1347 after reaching the ledge, matching the original route topology without a falling pose; stop at 120 frames without position progress | 2.967 s / 6.126 s (including the 1.383 s baseline trace) | Native rounds the outside corner, descends at x1347 and climbs the next wall; all poses remain attached. | Permanent regression follows each native endpoint along the independent one-pixel World path |

Ceiling fixture objective: use the existing gunship underside. From the same
fresh Morph fixture, grant Spring Ball for the test jump, hold A for nine
updates, then press Down while holding A to activate airborne Spider Ball.
Hold A for eight further updates and release. The initial success condition was attached pose `$0E`
with ceiling contact `$05`, followed by 42 pixels of leftward travel in 24
updates without changing height. This uses the documented ship hull geometry;
no route or upgrade acquisition claim is made.

Ceiling attempt 1 attached successfully at (1608,1976) with contact `$05`.
The 9.988 s expanded focused run passed the western path regression but rejected
the assumption of 24 frames at constant ceiling height: the hull underside has
protrusions. The revised check follows the actual World underside path at each
native endpoint, rather than assuming a flat ceiling. It also compares jump,
fall and airborne control positions and poses across both independent cores.

## Final implementation and focused result

The speed increase repeats the original attached pose handler on three updates
out of four. Each pass moves only one pixel and recomputes contact before
choosing its direction. The second pass gets a fresh rollback origin. Its
camera displacement is added to the first pass, and the original update's
previous position is restored before returning to the caller. Shared fall and
all conditional exits finish the substep. Normal rolling and airborne handlers
are untouched.

The final focused check passed in 11.069 s. Both independent cores rolled normal
Morph Ball 48 pixels in 24 updates in both directions. World Spider Ball moved
24 pixels; Advance moved 42. Idle and detachment checks passed. Across 320 native
updates on the western ledges, every endpoint matched the independent World's
next one or two one-pixel steps, including the descent at x1347 that the initial
implementation skipped. A further 48 native updates followed the gunship's
actual underside contour. Spring jumps, Spider activation in midair, detachment,
falling and rightward air control matched World positions and poses.

The baseline cartridge correctly fails the new speed assertion (24 rather than
42 pixels). `make -C gba -j4 check-spider` repeats the focused test on the base,
ledge, slow-beep and combined builds. `check-wide` includes this target.

Development required building the specified RGBDS 1.0.4 under `/tmp` because the
assembler and graphics tools were absent. This also allowed ordinary palette
regeneration without the earlier timestamp override. A 12-byte IWRAM overflow
was resolved by keeping the substep scratch state in EWRAM.

Measured surface traces totalled 6.126 s, including the baseline comparison and
initial failed corner approach. The four timed focused development runs totalled
32.177 s, including the failed flat-ceiling assumption. The baseline regression
run, toolchain build, implementation and other diagnosis were not fully timed.
The final broad-suite result and cartridge hashes are recorded below.


## Final broad verification

All four Advance configurations passed `check-spider`. The complete Advance
replay passed, including 639,496 terrain samples, frozen-enemy colors, maps,
all beams and SRAM cold boots. Centered Redux, optional patches, both patch
stacking orders, ledges and low-energy audio also passed in the first combined
run. That run's campaign was stopped after noticing the missing reference-core
timing correction; its duration was not captured. The Advance results were
retained and only the full faithful suite was restarted.

The corrected full suite passed in 1825.280 s (30m25.280s):

```sh
PATH=/tmp/rgbds-1.0.4:$PATH make -C gba -j4 CORRECT_SCX=1 'FINISH_ENV=env LD_PRELOAD=./build/mgba-scx-latch.so stdbuf -oL' check
```

`stdbuf` only exposes progress lines. The documented mGBA SCX correction passed
its 64-case timing fixture. The original, unmodified `verification/replay.c`
compared independent World and faithful native cores through the Queen,
hatchling, ship return and complete 2:48 ending, including pixels, gameplay
state, all battery bytes and SRAM-only cold boots. Standing jump and passage
checks also passed. This full campaign result belongs to the faithful build;
the faster Advance movement is established by its separate surface-path tests.

- Advance SHA-256: `3c0b0a304b9b1fc3eeea5856e435a27ce6bea37a7f2711b8523f731d084b097b`
- Faithful SHA-256: `2b2fcb98170417718333361655e3edc2dfcdd6da401319602d21840c5b5f4f82` (unchanged)

The development and interrupted-run durations remain partly unmeasured; the
successful full-suite timer is not an end-to-end task duration. Documentation
and whitespace checks passed after the final run. No gameplay inputs or source
were changed during either live campaign replay.
