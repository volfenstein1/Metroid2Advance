# Checkpoint development and verification

The goal is a short, reproducible route with the same behavior on the World
cartridge and native GBA build. The root [agent instructions](../AGENTS.md) set
the exploration limits and test sequence for future checkpoints.

## Establish the route before recording it

1. Read the latest completed checkpoint and define the next checkpoint's defeat,
   traversal, save and reload requirements. Reuse earlier recordings and refills.
2. Read the relevant map data and door scripts. Keep a small table of source bank
   and screen, exit direction, door ID, count condition, destination and observed
   arrival position. Mark untested connections as hypotheses.
3. Check collision coordinates and the available movement abilities before
   designing a controller. Use Morph Ball and Spider Ball for narrow passages.
4. Explore from nearby snapshots using bounded attempts. Log starting and ending
   bank, coordinates, pose, count, health and objective progress. When a movement
   limit is reached, inspect the obstacle before changing the inputs.
5. Assemble the successful route separately. Remove exploration detours and waits
   that do not serve movement, combat, transitions or a verification requirement.
   Revalidate after shortening; enemy phases and hit frames can change.

Keep a short attempt log for each unresolved obstacle: elapsed time, the
hypothesis being tested, start and end state, and what the attempt established.
After three failed variants or ten minutes without a new confirmed route fact
or successful traversal, review the evidence and change the approach before
another movement attempt. Record the finding so the same failed hypothesis is
not retried in a later session.

Use this format in the checkpoint's development notes. Fill in the hypothesis
and success condition before running the attempt, then complete the result and
decision immediately afterward. Several commands testing the same hypothesis
belong to one attempt; splitting commands does not reset the retry count.

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |

Carry the attempt count and unresolved hypotheses into session handoffs. After
the third failed variant, inspect map data, collision or combat mechanics before
another attempt. Record the evidence that supports the new approach. Repeated
partial results, a renamed controller or a reloaded snapshot do not reset this
requirement. At the ten-minute review, report the blocker and changed approach
to the user while continuing useful independent investigation.

## Native frame profiling

`make -C gba build/profile-native` builds a diagnostic tool for one native update.
Export symbols with `llvm-nm -n -S matching-build.elf > symbols.txt`, then run
`gba/build/profile-native matching-build.gba checkpoint-1 symbols.txt KEY_HEX`.
Use the actual recorded input for the failing frame: a neutral frame can conceal
an overrun caused by firing. The checkpoint must belong to that immutable build.
The output reports physical GBA cycles, scanlines, original-game clocks and
function costs. This trace diagnoses deadlines; it is not a World/native pass.

## Geometry and progression lessons

- Map screens are 256 pixels across and use 16 by 16 metatiles. Screen and block
  indices use Y in the upper nibble and X in the lower nibble. See
  `mapUpdate_getSrcAndDest` in [bank 0](../references/M2RoS/SRC/bank_000.asm).
- `IF_MET_LESS` includes equality. The World comparison loads the operand,
  compares it with `metroidCountReal`, and jumps on no carry (operand >= count).
  Resolve the selected script recursively; a later warp can replace an earlier
  destination, and the script name alone does not establish its condition.
- Doors can warp between disconnected coordinates. Trace the exit direction,
  script and transition rather than treating neighboring map screens as a path.
- Samus's stored position is an origin. Derive collision points from
  [constants.asm](../references/M2RoS/SRC/constants.asm), the pose-specific tables
  in `references/M2RoS/SRC/samus/`, and the collision routine being used. Account
  for the whole conversion: collision callers add the OAM offsets, but
  `getTilemapAddress` subtracts them again. For world map coordinates the standing
  bounds are Y minus 8 through Y plus 28 and X plus 3 through X plus 12; the Morph
  Ball center is X plus 8, Y plus 22. Adding OAM offsets again places the marker
  eight pixels right and sixteen pixels below its actual map position. Do not
  substitute sprite-center coordinates or a guessed fixed hitbox.
- Lava appearance or a metatile number alone does not establish collision or acid
  contact. Check the active tile table, glyph properties, actual position and
  `$D062`. Counts and HUD inventory fields can be BCD; verify their encoding.
- The fourth quake is a concrete example: door `$1A0` in bank `$0A`, screen `$84`,
  branches to `$188` at internal count `$24` and changes the destination by 512
  pixels. Both sampled routes use table `$5480`, but one causes acid contact and
  the other reaches a dry shaft. See the [door bytes and comparison](fourth-quake/README.md#passage-before-and-after-the-quake).
- Spider Ball chooses its rolling orientation when a new direction is pressed.
  Release the D-pad before choosing another direction. Check contact geometry
  when a direction produces no movement; extending the input is not a remedy.
- Snapshot state and cartridge SRAM are separate in the exploratory drivers.
  Restore and inspect each deliberately. Cold-boot proof carries only SRAM into
  fresh cores, as implemented by [cold_boot_saved_pair](replay.c).

## Validate in stages

Use a checkpoint produced by normal, verified play for focused development. Keep
its ROM and battery checksums, file slot, position, count, inventory and producer
command alongside it. Temporary exploration snapshots can speed navigation, but
the final route must replay from the documented save through ordinary buttons.

World-only exploration can establish the route quickly. It cannot establish GBA
correctness. A focused native check must use [replay.c](replay.c), the real World
and GBA cartridges, and the checkpoint's permanent assertions. Compare movement,
camera, transitions, displayed pixels, relevant enemy and quake state, inventory,
persistent flags, and save restoration as required by the milestone.

Review the recording's total simulated frames before integration. Search long
repeats and holds for failed movement loops. Preserve necessary timing and test
coverage; do not remove frames blindly or weaken assertions to make a cut pass.
Explain substantial waits in comments. Never edit inputs during an active replay.

A native GBA snapshot includes executable IWRAM. Keep the matching ROM checksum
and immutable cartridge with each exported checkpoint; loading a state into a
different build does not verify that build. When reconstructing a long prefix
after a code change, export passed milestones before the unresolved section.
That makes a later failure available to focused diagnosis without repeating the
whole prefix just to recover a useful starting state.

After the focused route and reload checks pass, run the full suite once:

```sh
make -C gba -j4 check
```

The named checkpoint Make targets in [gba/Makefile](../gba/Makefile) currently
chain the preceding checkpoints from a fresh file. Use a focused driver during
iteration instead of repeatedly invoking that chain. Once the final suite is
running, poll the same process; buffered output is not evidence that it stopped.

Record the final command, outcome, cartridge fingerprint and per-phase elapsed
times in the checkpoint README and project log. Update the roadmap after all
required behavior is verified. Documentation-only changes need a documentation
review, not another full gameplay replay.

Measure exploration (including failed attempts, diagnosis and helper development),
focused verification, and the final full suite separately with a monotonic clock
or process timing. Include repeat runs in each phase's total. If timing was not
captured, state that explicitly instead of estimating a precise split. Retain the
attempt log so a long-running checkpoint's difficulty and duration can be explained.

Include a concise duration report when delivering a checkpoint or handing off
unfinished work: the concrete obstacle, its resolution or remaining blocker,
measured exploration time, focused-check time, full-suite time and any unmeasured
time. Count repeated runs in their phase, avoid summing overlapping timings, and
label checks that have not run. If avoidable retries or detours consumed substantial
time, record the workflow change that prevents repeating them.
