# Exploration helpers

These tools explore the World cartridge. They do not prove native GBA correctness.
Use the permanent replay harness for that proof.

Build from the project root:

```sh
cc -std=gnu11 -O2 -Wall -Wextra verification/tools/explore.c verification/replay.c -lmgba -o /tmp/m2-explore
/tmp/m2-explore /path/to/validated-world-battery
```

The battery must contain 8,192 World SRAM bytes from normal verified play. The
helper loads file 1. Its frame counter starts at zero after boot.

| Command | Behavior |
| --- | --- |
| `N HEX` | Record and play N frames of hardware buttons; maximum 600 frames. |
| `wait N` | Explicitly record an intentional wait with no buttons. |
| `climb Y LOW_X HIGH_X` | Space Jump toward Y while staying in the X interval. |
| `seek X Y` | Search short ordinary-button sequences against actual World physics toward a map waypoint. |
| `seekfire X Y` | Include firing and aiming in the search through hostile rooms. |
| `west X`, `east X` | Space Jump toward the horizontal target. |
| `westlow X`, `eastlow X` | Use a later jump renewal for lower crossings. |
| `hunt SPAWN` | Use Plasma Beam to engage a normal enemy by hexadecimal spawn ID. |
| `fight SPAWN` | Engage a Metroid with the currently selected missiles. |
| `sentry SPAWN` | Track a Metroid without chasing it through an arena exit; experimental, inspect health and hit rate. |
| `land X` | Descend while steering around X; stop on landing, transition, 120 frames without descent, or 600 frames. |
| `collect SPAWN` | Try to collect its drop; inspect geometry if an obstacle prevents it. |
| `save PATH`, `load PATH` | Save or restore CPU state, the input journal and SRAM. |
| `record PATH` | Export accepted inputs since the journal origin. |
| `battery PATH` | Export the current cartridge SRAM. |
| `cold` | Replace the World core, retain SRAM, boot file 1 and reset the journal. |
| `peek HEX_ADDRESS` | Inspect 32 bytes. |
| `dump PATH` | Dump raw `$8000–FFFF` memory for map rendering. |
| `screen PATH` | Export the current framebuffer as PPM. |
| `mark` | Begin a new recording journal at the current frame. |
| `quit` | Stop the helper. |

Movement commands run for at most 600 frames and stop after 120 frames without
improving their objective. A stalled movement restores its last progress point
and corresponding inputs, so its unsuccessful tail does not enter the accepted
journal. Combat and collection attempts are also limited to 600 frames. Inspect
an obstacle or unsuccessful engagement before repeating it.

`seek` builds a distance field from the current map and collision table, then
tests eight-frame input sequences in a small beam search. It stops after 480
accepted frames, 120 frames without a better score, or 20 seconds of search CPU
time. Only its selected ordinary-button path enters the journal; speculative
states are discarded. Targets must use the current bank's map coordinates;
cross warping doors deliberately and establish a new waypoint afterward.
Navigation folds stored coordinates modulo 4096, matching the bank's map size.
This handles the original game's wrapped Y at the final cavern; it does not
change emulated RAM. `info` reports both raw and folded coordinates, and `map.py`
uses the folded coordinates for its marker.
Candidates that move more than 32 pixels along either axis in eight frames are
rejected, avoiding the World game's low-ceiling screen-jump glitch and accidental
warps while planning a local route.
Inspect partial results and confirm the actual bank, pose, position and health.
The search is a development aid and still requires independent native replay.

A snapshot has `.journal` and `.sram` sidecars. Keep all three files together.
Loading a snapshot rewinds the journal and SRAM along with CPU state. A loaded
snapshot's framebuffer is stale until another recorded frame is played.

`legacy PATH` imports the previous exploratory driver's CPU snapshot format and
begins a new journal. It does not import SRAM; retain the correct initial battery
and document the verified recording that produced that state.

Render a region using a RAM dump with that region's active graphics and tile table:

```sh
python3 verification/tools/map.py /tmp/world-ram c 10 4 1 3 /tmp/shaft.png
```

The arguments are RAM dump, hexadecimal bank, first screen X and Y in decimal,
width and height in screens, and output image. `--scale 0.8` changes output size.
The red marker denotes the pose-dependent center (X+8, Y+10 standing or Y+22
in Morph Ball), not the collision box. OAM offsets cancel in the map conversion;
do not add them a second time. Derive collision points from the source constants
and pose tables.


`duel SPAWN` explores short combat sequences in the World core. Each command
searches at most 240 game frames ahead, stops search after 12 CPU seconds, and
records only its selected ordinary buttons. Its score rewards damage to the
specified enemy while accounting for Samus's energy, BCD missile count and firing
position. It can reposition and aim downward instead of repeating an ineffective
jump directly beneath a Zeta. The beam is heuristic and does not guarantee a safe
fight: inspect health and hit progress after each call, and apply the three-failure
and ten-minute review rules across calls. Native proof still replays the resulting
recording with the unmodified independent harness.

For Omega AI (`02:7631`), `duel` excludes vertical missiles and scores position
behind the enemy's current facing. Its missile cost makes isolated one-HP front
hits less attractive than three-HP back hits, conserving ammunition for later
hunts. At six health or less the missile penalty is relaxed to allow finishing
sequences that include front hits. A kill always wins over the heuristic score. This preference can trade
energy for ammo; inspect both after every call and independently replay accepted
combat on the native cartridge.

For normal Metroid larvae (`02:7A4F`) with Ice Beam selected, `duel` searches
for a freeze and stops once the ice counter becomes nonzero. It penalizes a
latch and retains promising shots while their Ice projectile is still in flight.
After freezing, select missiles and inspect cannon alignment before shooting;
thawing restores all five health points. The Queen uses separate state instead
of these enemy-slot health fields, so `duel` does not handle her fight. `info`
reports her health, AI state, eating state, head position and stun when active.


## Reference SCX timing diagnostic

mGBA 0.10.5 samples the low SCX bits for Mode 3, then reads them again when
scheduling HBlank. A write between those samples can change the total line length.
The original World Queen routine exposes this: one observed line takes 462 clocks.
The upstream [Mode 3 callback](https://raw.githubusercontent.com/mgba-emu/mgba/0.10.5/src/gb/video.c)
contains a TODO to cache SCX. [Pan Docs](https://raw.githubusercontent.com/gbdev/pandocs/master/src/Scrolling.md)
describes the low three bits as latched at the beginning of the line.

The experimental [adapter](mgba-scx-latch.c) caches the value at the original
Mode 2 callback, lets the original Mode 3 callback render unchanged, then corrects
only its scheduled HBlank duration. It does not modify game RAM, cartridge code,
the native port, or replay comparisons. It requires exactly mGBA 0.10.5. The
stock state format lacks the latch, so the adapter rejects Mode 3 snapshots;
use the project's VBlank checkpoints. This has not been enabled for default
verification targets or accepted as a full fresh-file proof.

Run the independent 64-transition timing fixture against both configurations:

```sh
make -C gba check-mgba-scx
```

To run a specifically documented diagnostic from the project root:

```sh
LD_PRELOAD=./gba/build/mgba-scx-latch.so /path/to/diagnostic arguments
```

Keep the path relative as shown: the dynamic loader splits `LD_PRELOAD` on
spaces, including spaces inside this workspace's absolute path. Record whether
a result used the stock core or this experimental correction. The corrected
Queen continuation on candidate 31 removes all eight HUD-digit differences;
six native sprite-timing frames remain. The stock result has 14 pixel-error
frames. Neither is yet a complete accepted Queen/ending comparison.
