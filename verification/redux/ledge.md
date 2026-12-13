# Advance ledge-grab playtest

The starting ship supplies a ledge reachable with the Power Suit. In World bank
`$0F`, screen `$76`, the eastern hull tile ends at X 1647 and its upper surface
is Y 1976. The floor outside is Y 2032. The surface metatile table is `$5280`,
the collision table is `$4580`, and the solid threshold is `$64`. The western
hull begins at X 1440 at the same height on screen `$75`. Both approaches stay
in the landing room. The scroll flags on screens `$75` and `$76` are `$0A` and
`$08`, allowing the crossing beneath the ship.

## Reproduce the playtest

Run `make -C gba -j4 check-ledge` with the local World cartridge. It checks the original fall on each side in the playtest base, then the grab in the ledge-patched build. The
[regression](ledge.c) boots independent World and Advance cores and compares
the approach on each update through the last frame before the grab. Both hull
climbs use ordinary buttons from a fresh file. The origins and controls are
listed below. [Current pull-up in both directions](ledge-pull-up.gif)

| Hull | Hanging origin | Pull-up input | Standing origin |
| --- | --- | --- | --- |
| East, facing left | (1647, 1981) | Up | (1637, 1948) |
| West, facing right | (1425, 1981) | Right + A | (1435, 1948) |

After the stationary hang, Samus uses four pull-up poses per facing: pull, tuck, plant the boot, and stand. Each lasts four gameplay updates, including the handoff to normal standing on update 16. The World cartridge uses three poses per facing for a normal run (01:4DC7) and four for Morph Ball (01:4CB5) and spin jump (01:4D2B). The GIF
plays more slowly so the grip and foot placement are visible. At the top,
the World floor probe at origin Y + 28 meets the hull at Y 1976. On the east approach, the same inputs
take the World Samus back to floor Y 2032. The Advance checks compare the
displayed Power Suit and Varia Suit pixels with the oriented hanging sprite.
Branches from the east grip cover a fresh press toward the wall, a held jump
button, both drop inputs, returning from the map, and taking damage.
An equipped Space Jump with a fresh A press still renews at World arc
counter `$6C`, the first eligible entry in the ROM table at `00:1899`.

Terrain fixtures change individual entries in the live ship collision map.
A continuous wall, a destroyed edge, spikes, acid and a fall-through ceiling
reject the grab. A low roof permits hanging and blocks the pull-up. Removing
the roof permits the next climb. Removing the supporting tile mid-climb drops
Samus. The visor and cannon use the suit palettes in both directions. The
free hand stays on the lip through the first part of the climb, then the
forward boot takes her weight.

## Development attempts

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Catch the east side of the hull, 1 | Fresh file at the ship, bank F, (1608, 2004), appearance pose, 39 displayed, 99 energy, 30 missiles, starting suit | Walk out from under the ship and make a short leftward spin jump. Catch beside X 1648, hold with neutral input, then finish standing on the hull. | 21.4 s / 21.4 s | Advance caught at (1647, 1981) on update 91 and stood at (1637, 1948) after a 16-update pull-up. World fell back to the floor. | Keep this approach for the permanent regression. |
| Catch the west side of the hull, 1 | Same fresh file | The level bank has an open seam between screens 75 and 76. Roll under the ship, stand west of X 1440, then jump back to the right. A fresh jump press from the hang should finish at (1435, 1948). | 41.9 s / 41.9 s | A 100-update roll reached (1408, 2004). A spin jump from (1417, 2004) caught at (1425, 1981). A climbed to (1435, 1948) and Samus stayed standing. | Reuse both approaches to check the controls and pose in each direction. |

## Verification

### Jumping out of a hang

Zero Mission’s `SamusHangingOnLedge` at ROM offset `0x9604` checks the D-pad on a fresh jump press. Away turns Samus into an outward spin, neutral gives a short vertical hop, and toward pulls her onto a clear ledge. The Advance version enters the World jump or spin pose for the airborne movement. Holding Away keeps the hang available until A is pressed. Releasing Away without jumping drops Samus, and Down drops immediately. [Zero Mission input handler](https://github.com/metroidret/mzm/blob/6fa80452f53bfd87f303aff8ec69cfaceb1abb6f/src/samus.c#L5265)

The gripping elbow sits closer to the shoulder in both facings. The shorter forearm keeps the glove in contact with the lip during the catch and idle. The focused replay checks three displayed fingertip pixels, the visor and both equipped muzzles. Starting from each hull, it also checks a neutral hop, outward jumps with Away held for zero, one or 24 updates before A, and landing back on the floor. A blocked pull-up still permits a jump away. [Gameplay capture](ledge-grab.gif) · [Sprite guide](ledge-spritesheet-guide.png)

### Title-to-room display

On a new file, the World cartridge starts showing its room transfer while the scene is still being drawn. In the Advance frame capture, the restored LCD exposed stale tiles and the old HUD on updates 14 and 15 after Start. Advance now holds the black backdrop through the first room composition and enables the prepared display at vertical blank. A 110-frame comparison found exactly those two frames changed. The ship appeared on update 16. A cold boot of the ruins save first showed the completed room on update 23. [Captured frames](title-start.png) · [Display regression](wide.c)

### Equipped cannon through the pull-up

The builder takes the sleeve from the facing-specific standing pose and the
tip from the equipped World weapon tile. It rotates that assembly around
the cuff across the catch, idle and climb. The right-facing cannon passes
across the hip; the left-facing gripping arm covers the far barrel. Holding
and releasing R swaps the tip during a hang. Frame 15 restores the native
standing pose with the equipped muzzle in its original sprite draw order.
[Gameplay comparison](ledge-cannon-match.png) · [Beam sheet](ledge-spritesheet.png) · [Missile sheet](ledge-missile-spritesheet.png)

The 2,175,808-byte Advance ROM has SHA-256
`a18787f3b0bb0a425a4c377c2c0b5a27c012aa688de93888ff3cc242efd4d18c`.
The focused mGBA replay passed in 2.581 s and the Advance suite in 31.360 s.
The replay compares visible muzzle inks against World bank 6 while switching
weapons on both hull ledges. All 144 exported cells matched the assembled ROM
graphics; all eight landing poses matched their regular standing sprites.
The 96 regular diagonal frames matched their previous exports. The faithful
ROM retained its verified Build 48 hash. Art editing and diagnosis were untimed.

### Match to the aiming sprites

The catch and idle use the 6×8 cannon from the jumping downward aim. The
middle of the pull-up uses the diagonal beam sprite, and the recovery uses
the forward beam. Intermediate angles rotate the nearest of those three
views around the cuff. Each suit and facing uses its own artwork, including
the far cannon visible beside the left-facing grip.
[Aiming and ledge poses](ledge-cannon-match.png) · [Ship capture](ledge-grab.gif)

The 2,102,072-byte Advance ROM has SHA-256
`d57bf3579eb1962265ab308e68f2416ffb556934be037898e3e2c936d5c13e0b`.
All 72 exported cells matched the packed ROM. Comparing foreground cells
00, 09 and 14 against the regular downward, diagonal and standing pose
data matched every cannon pixel in both suits. The ledge regression now
checks the eight downward-aim rows as well as the visible barrel at the ship.
It passed in 3.619 s including the build. The Advance suite passed in
33.188 s. Art editing was untimed. The faithful ROM matched the verified
Build 48 hash.

### Cannon detail

The foreground barrel uses the standing and downward beam sprites’ three
weapon colors. A highlight along the housing and a dark side seam lead into
the raised muzzle rim. Six barrel angles carry those features through the
pull-up. [West-hull close-ups](ledge-cannon-detail.png) · [Animation](ledge-grab.gif)

The 2,102,072-byte Advance ROM has SHA-256
`b664a541656aec535e4347d9bda55d53f10e2fe92d0952d32d5f6c0cb2883842`.
All 72 exported cells matched the packed graphics. Comparing the indexed
masters located changes at cannon pixels in 16 right-facing cells per suit.
Comparing 260 displayed gameplay frames with the preceding build found
differences on 88 frames, each within the barrel. The ledge replay passed
in 4.025 s including the build and the Advance suite passed in 34.857 s.
Art editing was untimed. The faithful ROM matched the verified Build 48 hash.

### Foreground cannon arm

The west-hull approach shows Samus facing right with her cannon toward the
viewer. The upper arm extends from beneath her shoulder plate to a recessed
elbow. The cannon hangs from that elbow with a broad cuff and tapered muzzle.
As she climbs, the elbow comes forward and the barrel rises into her standing
pose. [West-hull capture](ledge-grab.gif) · [Both suits](ledge-suit-colors.png)

The 2,102,072-byte Advance ROM has SHA-256
`302f1b21a0c528207056e64cda176fb80638985e4fca0371f526e8a4428cd3b2`.
All 72 exported cells matched the packed ROM graphics. A comparison with the
preceding master located the edits in 17 right-facing cells per suit. The
focused replay passed in 3.404 s including the build, and the Advance suite
passed in 33.078 s. The west-hull recording caught the lip on frame 151 and
returned to standing on frame 241. Art editing was untimed. The faithful
ROM retained its verified Build 48 hash.

### Arm overlap and minimap

Samus grips the ledge with her left hand. Facing right, the right-arm cannon
passes in front of the hip. Facing left, the gripping arm crosses the chest,
and the far cannon tip is visible beneath it. The left-facing and right-facing
Power Grip poses in the Zero Mission reference use separate part arrangements.
Both Advance suits retain their native standing frame at the end of the climb.
[Side-by-side poses](ledge-suit-colors.png) · [Ledge animation](ledge-grab.gif)

The USA Zero Mission ROM (SHA-1 `5de8536afe1f0078ee6fe1089f890e8c7aa0a6e8`)
shows nine 8×8 tiles covering (214, 2) through (237, 25) during the attract
demo. The center locator alternates eight frames on and eight off. The
Advance HUD uses the same dimensions, square locator, continuous corridors
and inset doorways with the survey screen’s palette. Its doors come from
the passages recorded by the World survey. The Metroid icon and count stay
at Y 28 while the minimap hides during a crossing. [Gameplay capture](advance-minimap.png)

The 2,102,072-byte Advance ROM has SHA-256
`aee2a9c787119664c64ea9d4e72672da7e8e8855a509b084825bf6e748bb6c27`.
All 72 exported cells matched the graphics packed in that ROM. The focused
ledge test passed in 2.262 s, checking the visible barrel and glove in both
directions and suits. The Advance suite passed in 28.109 s, including the
locator cadence, six pause-map swatches, surveyed doors and SRAM cold boots.
The counter regression caught the old position change on passage frame 906.
It now checks both digits and both icon halves every gameplay frame on the
passage replay and throughout the horizontal lab and vertical shaft fixtures.
An earlier build missed a World camera update at passage frame 1047. Sampling
the door state and frame counter showed the delay immediately after the room
load. Publishing the minimap after the destination fade resolved it. Reference
study and art editing were untimed. The faithful ROM matched the previously
verified Build 48 hash, so its campaign replay was not repeated.

### Native suit detail and facings

The helmet, visor and shoulder come from the standing pose for the equipped
suit and facing. The beam barrel swings down from the shoulder during the
hang. Running, jumping and crouching supply the leg plates and boots. The
free arm and gripping glove are drawn around the fixed lip. Frame 15 matches
the native standing sprite pixel for pixel in all four suit/facing combinations.
[Pose comparison](ledge-suit-colors.png) · [Ship capture](ledge-grab.gif)

Edit [the indexed body sheet](../../gba/art/samus-ledge.bmp) to change the armor and gripping arm. The build adds the equipped cannon using the cuff positions in [the sprite builder](../../gba/tools/diagonal_art.py). Its four rows are Power right, Power left, Varia right and Varia left,
each with sixteen 32×64 cells. Preserve the palette indices and save as an
uncompressed 8-bit BMP. Cell 00 shows the stationary hang. The builder selects cells 02, 06 and 10 for the moving poses. The builder assembles cell 15 directly from the standing sprite. Each row is stored in its display direction. [Transparent sheet](ledge-spritesheet.png) · [Labeled guide](ledge-spritesheet-guide.png)

The 2,101,624-byte Advance ROM has SHA-256
`0fe64aac6dc46347a1478d522582ec7fbc1e8dde3f48d36c63f4613294643000`.
All 72 cells matched the packed ROM graphics. The mGBA ledge replay checked
both approaches in both suits. The final focused run passed in 1.783 s and
the Advance suite in 24.416 s. An initial focused check took 2.451 s. Extending
the climb assertion to the Varia sheet exposed a Power-only expected index
in a 1.682 s test run. Art editing was untimed. No route exploration was needed.
The faithful ROM matched the verified Build 48 hash.

### Suit color correction

Both suits use the same nine visible colors as their standing and jumping
sprites. The Power Suit carries broader amber highlights, the Varia plates
carry more red-orange, and both cannons use the beam's green ramp. Every
opaque pixel occupies the same position as in the Super Metroid revision,
across all 18 frames for each suit. [Pose comparison](ledge-suit-colors.png)

The 2,064,708-byte Advance ROM has SHA-256
`a5a100b8e33a03b82d64e3066983cf4fd975561be1781451fc995812e5e41521`.
The focused ledge check passed in 2.368 s and the Advance suite passed in
25.225 s. All 36 master cells matched the graphics packed in the ROM and
the preview palette matched the ship replay's object palette. Color editing
time was unmeasured. The route and the verified faithful Build 48 ROM were
unchanged.

### Super Metroid sprite revision

The local Japan/USA SNES cartridge has SHA-1
`da957f0d63d14cb441d215462904c4fa8519c613`, matching the disassembly.
The pose graphics were reconstructed from the top and bottom tile transfers
at `$92:8000` and the spritemap indices at `$92:9263` and `$92:945D`.
Pose `$EC` supplied the raised knee and side-on upper body. Poses `$13`,
`$27`, `$35` and `$01` supplied references for the tuck, kneel and recovery.
The free hand and its changing elbow angle were drawn for the ship ledge.
[SNES pose tables](https://github.com/strager/supermetroid/blob/b7785a19024454ef366500243648cb64e687164b/src/bank92.asm)

The Power Suit uses gold plates. The Varia Suit has warmer orange plates
and a wider shoulder shell. Both use a flared steel cannon that swings forward
as the front boot takes the load. The four newly used colors in the suit's
object palette come from the room's existing armor and metal colors, including
their corresponding damage colors. The build reads the indexed artwork directly.
[Editable master](../../gba/art/samus-ledge.bmp) · [Transparent spritesheet](ledge-spritesheet.png) · [Emulator capture](ledge-grab.gif)

The 2,064,808-byte Advance ROM has SHA-256
`ca75a84586e20e1617db379d3a05fa9c5d739c2643792ef551d1cbf68b163bb6`.
The final focused build and ledge replay passed in 2.274 s after an earlier
2.344 s palette check. The Advance suite passed in 25.405 s. Each of the 36
master cells matched the packed sprite data in the ROM, and all 16 preview
palette entries matched the GBA object palette sampled at the ship. The
faithful ROM matched the previously verified Build 48 hash. Reference study
and pixel editing were unmeasured. No new route exploration was needed.

### Power Grip pose study

The local US Zero Mission ROM matches the decomp's SHA-1. The decomp's
`sSamusAnim_PowerSuit_Right_HangingOnLedge` uses the pose order 0, 1, 2, 1
with 16 updates per entry. Its upward and forward pull-ups use different
silhouettes. Viewing those assembled frames showed the grip just above the
visor, the lowered cannon beside the leg, then the cannon swinging forward
as the knees tuck. The new Advance artwork uses those landmarks with the
native suit colors and the existing 16-update movement. [Zero Mission animation
tables](https://github.com/metroidret/mzm/blob/6fa80452f53bfd87f303aff8ec69cfaceb1abb6f/src/data/samus/samus_graphics.c)

The 2,064,708-byte Advance ROM has SHA-256
`afdb78bf2835b011f9e8d61a34a175eeb7d31a64e90e15535f7119b0a91df404`.
The final focused ledge build and replay passed in 12.026 s, after a 13.417 s
pass on the initial redraw. The final Advance suite passed in 34.933 s. The
focused replay also held Samus through an entire resting cycle and checked
the displayed grip on each pose. Every cell in both source rows was compared
pixel-for-pixel with the packed frames in the ROM. The GIF shows a fresh
mGBA run on the east hull, cropped and enlarged 3×. Artwork and reference
study time was unmeasured. No new route exploration was needed. The faithful
ROM still matches the previously verified Build 48 SHA-256.

### Arm and glove revision

The gripping arm now has a broader outlined shape, shaded armor and a
rounded glove. Its elbow bends as Samus rises, and the glove stays anchored
to the ledge. The artwork uses the existing suit palettes for both suits and
is mirrored for the other direction. The revised 2,060,732-byte test build
has SHA-256
`f92692e83d22a162e4287c3f5747300cf409686e50aa5676fa375f572f612e43`.
That build preceded the always-visible minimap. The focused ledge check passed in 11.702s including the artwork rebuild.
The Advance suite passed in 34.951s. Review and editing before the focused
run were not timed. No new route exploration was needed.

### Original prototype verification

The local World ROM has SHA-256
`3080bcc2eb9965de463f5f4e02f0dabbb13b060e1654a18da8b50948c10af4a6`.
The 2,060,732-byte Advance cartridge has SHA-256
`c67ef984776118522b7391c53edf6c3dbd88776c5ad258db714f30a87b65fd0f`.
The ledge check uses libmgba 0.10.5 and the project's stock replay harness.

Implementation and route exploration through the playable candidate took
17m33.2s, including preliminary builds and the two approaches above. Fitting
the new movement into the fast-RAM limit required keeping its four state
fields in EWRAM and reusing the existing body sprite marker. The first
focused check on the final cartridge took 2.086s. Both color suites together
took 34.198s, including the ledge, first passage, map and SRAM cold-boot
checks. A subsequent fixture initially requested a Space Jump two updates
early. Reading the World table and rerunning the stronger hand-pixel and
Space Jump assertions took 57.0s from the first run, including the final
2.349s pass. An isolated clean build and focused replay took 17.996s and
produced the same Advance SHA-256. Both follow-up checks overlapped the
campaign replay. Initial setup, documentation and capture preparation were
untimed.

The full faithful-port suite passed in 17m38.887s with
`make -C gba -j4 CORRECT_SCX=1 check` and the documented mGBA reference
timing correction. The independent cores matched on the standing jump,
passage, campaign, SRAM cold boots and the 2:48 ending. The faithful
cartridge matched archived Build 48 byte for byte. Physical hardware
testing is pending.
