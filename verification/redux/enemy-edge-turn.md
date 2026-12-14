# Enemies at the edge when Samus turns

Reported in the opening cave with the hopping frog and optional patches enabled.

## Cause and correction

Replaying the passage through input frame 1230 on Heavy Physics, then holding
Left, Right, Left and Right for 32 frames each reproduces the problem without
changing memory. The Hornoad occupies slot `$C660`. During the third hold its
raw X advances from 207 to 219 between deactivation checks. Advance's offscreen
interval is 210–221, split at 216. The final byte therefore selects the left
screen (`$FF`) even though the actor left on the right. It reactivates on the
left four frames later. The previous playtest fails the permanent assertion at
input frame 1321; its sprite reappears at screen X=-7 at frame 1326.

[The native helper](../../gba/src/wide_enemies.c) retains each allocated actor's
world X, unwrapping small position changes against its previous sample. Both
deactivation and metasprite clipping use that position. The original cartridge
still performs activation counts, child deletion, spawn flags and Metroid
bookkeeping. Deactivation substitutes only A's comparison value: the original
instructions and their emulated cycle counts execute on the selected side.
Slot allocation resets the history, including reused child slots.
The history and current drawing anchor occupy 52 bytes in EWRAM.

The corrected trace assigns right screen `$01` at frame 1321, stays inactive
while beyond the right edge, and reenters that edge on the fourth hold. The
faithful ROM is byte-identical to archived Build 48.

## Reproduce the permanent regression

```sh
make -C gba -j4 check-enemy-edge-turn
make -C gba -j4 check-wide check-patches
make -C gba -j4 CORRECT_SCX=1 check
```

[The regression](enemy-edge-turn.c) boots a fresh file, reads the permanent
passage prefix, verifies bank, position, frog identity and spawn number, and
executes the four 32-frame holds. It checks the inactive side, visible sprite
coordinates at both edges, and reentry. It runs on Heavy Physics alone and the
combined Heavy Physics, Ledge Hang, Slower Beep and Projectile Effects build.
It uses the unmodified `verification/replay.c`. The broader Advance comparison
uses independent World and native cores, including state, terrain and SRAM cold
boots. The full faithful campaign uses the documented reference SCX correction.

Actual framebuffer captures at frame 1326 also show the old frog on the left
and no frog there in the corrected build. The left 32 columns differ in 124
pixels. Permanent pixel assertions sample the old eye and body at (3,110),
(2,111) and (2,112), which must retain the black cave background.

The initial focused target passed in 13.612 s including rebuilds. The same
regression failed on the preceding Heavy Physics cartridge in 1.621 s. Review
then made allocation reset unconditional, so slots allocated during black-screen
room loading also discard their previous history. The next focused target
passed in 17.221 s. Framebuffer assertions passed in 4.480 s. Final review
retained the original deactivation instruction path instead of jumping to its
bookkeeping tail; that build passed in 15.581 s. All four focused targets passed
(50.894 s total).

Advance and patch suites passed in 114.409 s initially, 112.070 s after the
reset correction, and 110.392 s on the final timing-preserving build (336.871 s
total). These include the independent World
comparison, 639,496 terrain samples, enemy entries at both edges, frozen enemies,
SRAM cold boots, and all 120 orders of the five add-ons. The regenerated playtest
BPS and all five IPS patches match their linked ROMs. The full faithful suite
passed in 1337.947 s (22m17.947s), including the Queen, return, complete ending,
Game Over paths, ending conditions, state, pixels and SRAM cold boots. The
timing-preserving Advance change does not alter the faithful ROM used by that
run; its final checksum still matches Build 48. `verification/replay.c` is
unmodified (SHA-256 `6457412e17dd98aec6fd291fbdcb46c6216e75b8ee5d1e26b3d5dd8ed481fd48`).

Final SHA-256 fingerprints:

| Cartridge | SHA-256 |
| --- | --- |
| Faithful / Build 48 | `2b2fcb98170417718333361655e3edc2dfcdd6da401319602d21840c5b5f4f82` |
| Advance base | `e566d288cd7fe5f502ee86c0776686937bd1d8c56e2ff1485bcb1da8d164624f` |
| Heavy Physics | `6a53b0f0e7ff329f4b5ed31bad817d800f056fe619289e9d063d55f69fa8101f` |
| Heavy, ledge, beep, effects | `433aea9ee7ed337365da067295c3d47c3d65e34ac7c58be39a28608268f61add` |
| All five add-ons | `4ea6a5d8923da7ff5d9e2241fd6858d9886092584d4cc41ba45a071221f0b539` |

Measured development elapsed time was 760.573 s, including the first focused
check and the start of the broader checks; these timings overlap and should
not be added. Initial reading and later documentation are unmeasured. The
concrete difficulty was separating normal inactive-byte wraps from a wrong
screen assignment. A trace of two reversals, including the interval with no
visible frog, resolved it; single reversals had not reproduced the failure.

## Confirmed reference facts

- World A:45 spawns the Hornoad at local ($80,$C0), spawn flag $0C.
  Its two metasprites use horizontal offsets -12, -4 and +4
  (`01:5A3F` expands them into shadow OAM).
- Enemy positions and camera deltas wrap at 256 pixels. World uses the
  inactive slot's relative X screen to distinguish the two offscreen sides
  (`02:44C0`, `02:452E`, `03:6BD2`). Advance narrows the inactive interval
  to fit the 240-pixel viewport.

## Development attempts

The immutable pre-fix ROM and ELF are in `/tmp/m2-edge-turn/before.*`.
Exploration snapshots are temporary and belong to that ROM only.
Initial reading before the monotonic timer was unmeasured.

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Locate the horizontal wrap | Fresh-file ship: F, (1608,2004), landing pose, starting inventory; passage route snapshots | Short left reversals should expose an active actor jumping between edges; detect an X change over 200 pixels | Cave scan 7.110 s; surface scan 6.574 s; combined scan 13.388 s | No consecutive active-slot wrap. Inactive slots do wrap as intended. A:45 contains the reported Hornoad, rather than the later Autoad. | Inspect rendered Hornoad tiles and activation transitions instead of treating every byte wrap as a bug. |
| Hornoad reversals | Passage frames 1220–1565, snapshots every five frames, each inspected in the live core | A 100-frame reversal near the Hornoad should expose a rendered jump | Base scan 12.953 s | Initial screen-distance diagnostic used the wrong signed range and flagged ordinary movement around screen X=120. | Correct the diagnostic to the GBA's signed 9-bit X and compare the patched build. |
| Rendered Hornoad / inspection | Same nearby passage snapshots, Heavy Physics plus ledge, beep and effects | Inspect both actor state and sprite entries through a reversal; distinguish legitimate deactivation from a teleport | Heavy scan 12.817 s; tile/state scans 26.685 and 26.998 s | Single reversals only reached legitimate offscreen states. Inspecting `02:4551`, `02:44EE` and the draw loop showed that inactivity can hide a wrong-side transition. | Keep the last visible sprite position across hidden frames and reverse back, rather than retrying longer one-way holds. |
| Two reversals | Passage frame 1230, A, (1378,1236), Hornoad active in `$C660`, raw X=117 | Four alternating 32-frame holds should test leaving and returning through the same edge | Matrix 20.432 s; targeted trace 4.525 s | Frame 1321 assigns `$FF` after raw X crosses the gap; frame 1326 draws the frog on the left. | Preserve world X across the gap and use it for clipping and deactivation. |
| Corrected trace | Fresh replay to the same snapshot on the rebuilt ROM | The same holds must assign `$01`, suppress opposite-edge tiles and reactivate on the right | Trace 4.352 s; permanent target 13.612 s | Right screen retained; reentry correct. A build initially exceeded IWRAM by 52 bytes; moving the new history to EWRAM resolved the link. | Run the Advance, add-on matrix and full campaign suites. |

No unresolved route assumption remains for this reproduction. Physical GBA
verification remains untested.
