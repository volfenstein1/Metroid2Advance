# Projectile Effects playtest

The optional Advance IPS gives each shot its own silhouette. The original sprite
forms the head of the shot, and the wake uses a dimmer palette.

| Weapon | Effect in flight |
| --- | --- |
| Power | Two amber copies follow the bolt. One empty pixel separates each pair of visible silhouettes along the firing line. On horizontal shots the first measures 3 × 2 pixels and the second 2 × 1. The second uses a dimmer core and rim. |
| Ice | A pale streak tapers into two dim frost grains that drift straight back along the firing line. A six-point crystal blooms at the point of enemy contact and splinters. |
| Wave | A violet ribbon draws the last six steps of the beam’s oscillation, growing brighter toward the head. |
| Spazer | Each of the three bolts leaves a short copper afterimage that tapers to a broken, one-pixel centerline. |
| Plasma | A green filament winds around the length of the three aligned beam segments. |
| Missile | A short flame appears as the missile clears the cannon. The flame lengthens, then one smoke curl and finally a second appear as the missile accelerates. |

![All six weapons in identical mGBA frames with the effects off and on](projectile-effects-preview.png)

The six pairs use crops of the actual mGBA framebuffers enlarged 3× with
nearest-neighbor sampling. The Ice capture shows the seventeenth update after firing. The other beams show the sixteenth update and the missile shows the thirty-third. Each pair uses the
same crop in both builds.

## GIF comparisons

Each pair shows the standard shot on the left and the optional effect on
the right. The GIFs use a fixed crop for each pair, enlarged 3× with
nearest-neighbor sampling. Ice samples five of every six GBA frames at 50 fps so all four phases of the frost grains appear.
The other clips sample every other GBA frame at 30 fps. All clips play at gameplay speed with a short hold at each end. Wave and Missile get 12 extra frames to show
their slower travel.

| Power Beam | Ice Beam |
| --- | --- |
| ![Power Beam with Projectile Effects off and on](projectile-previews/power.gif) | ![Ice Beam with Projectile Effects off and on](projectile-previews/ice.gif) |
| **Wave Beam** | **Spazer** |
| ![Wave Beam with Projectile Effects off and on](projectile-previews/wave.gif) | ![Spazer with Projectile Effects off and on](projectile-previews/spazer.gif) |
| **Plasma Beam** | **Missile** |
| ![Plasma Beam with Projectile Effects off and on](projectile-previews/plasma.gif) | ![Missile with Projectile Effects off and on](projectile-previews/missile.gif) |

![A diagonal Ice Beam strikes a cave enemy as Samus starts moving](projectile-previews/ice-hit.gif)

To regenerate the GIFs from the current local playtest builds, use the
capture mode and the Pillow encoder.

```sh
make -C gba -j4 patches build/check-projectile-effects
capture_dir=$(mktemp -d)
gba/build/check-projectile-effects gba/build/metroid2-wide.gba \
    gba/build/metroid2-wide-projectile-fx.gba --frames "$capture_dir"
gba/build/check-projectile-effects gba/build/metroid2-wide.gba \
    gba/build/metroid2-wide-projectile-fx.gba --impact verification/passage/route.txt "$capture_dir"
python3 verification/redux/projectile-gifs.py "$capture_dir" verification/redux/projectile-previews \
    --sheet verification/redux/projectile-effects-preview.png --stills verification/redux/projectile-previews
```

## Fixture and verification

The effect attaches to the sprite World emits at `01:5371` after the viewport
checks. World projectile slots at `$DD00–$DD2F` supply the shot type, direction,
and age. Advance supplies the diagonal flag. The effect checks the transferred
OAM word and uses that sprite's screen position, so it follows the actual
camera and disappears with the shot. The renderer clips each wake to leave a pixel of clearance around the displayed suit and cannon. It takes the bounds from Samus’s live sprite tiles or, for diagonal aim, from the artwork for that suit and pose. Flips and camera movement use the same coordinates as the projectile. Spazer and Plasma start their wakes at age six, after the three segments leave the barrel.

The fixture starts both native ROMs on a fresh file at the gunship in World
bank `$0F`, with 99 energy, 30 missiles, and 39 Metroids. It uses the known
floor east of the ship to fire and equip beams through the Suit page. The
higher beam selection is supplied by the fixture. The test compares game
state and display pixels, and checks each cardinal and diagonal direction
using shots placed in open space. It also checks the pause screen and
projectile expiry. These firing fixtures stay in the landing room. The enemy-hit comparison uses the first cave.

World checks the bolt against an enemy hitbox at `00:31B6`. On a confirmed hit, `01:52E5` starts the optional crystal before World retires the projectile. The effect uses the contact coordinates, including hits on enemies that resist Ice. It grows to 23 pixels across, holds for six updates, and fractures over the remaining six. Three independent impact sprites share seven preloaded animation frames. The cave fixture forks the opening passage with a normally fired diagonal shot, compares the enemy slot between builds, and checks crystal placement and expiry while Samus runs. The Power Beam control checks for the same enemy’s death explosion in both builds while verifying that no ice crystal appears. The enemy slot can already hold a pickup by the end of the replay. A shot into the ship hull separately checks an Ice Beam terrain impact.

The paired replay checks that every changed pixel lies within the opaque part
of a new 32×32 sprite after hardware clipping and flips. Wave uses the transverse velocity table at World
`01:5183` to trace the path through a crest. The launch frames follow the missile speed table at World
`01:51A1`. The missile art begins with a flame at 7 pixels of travel, adds the first smoke
curl after 22, and reaches its full length after 32. The live suit bounds can clip these shapes near the muzzle. The game clock keeps the flame
flickering at cruising speed. The fixture checks the opaque trail pixels
against the launch point during diagonal fire and against Samus’s moving
muzzle during a forward run. For each of the six weapons, it also compares every opaque trail pixel with Samus’s actual sprite pixels while firing diagonally and while running in either direction. It also checks that the back of the Ice trail stays on the firing line and that each Spazer tail narrows at its tip.

Run `make -C gba -j4 check-projectile-effects` to test the option by itself
and with the other three add-ons enabled. The captures above use a World ROM
patched first with the current playtest BPS and then with the Projectile Effects
IPS. Both reconstructed cartridges matched their linked builds byte for byte.
All 121 pairs in the encoded GIFs matched the emulator crops and playback timings.

### Earlier fixture development

| Attempt | Starting state and objective | Wall-clock time | Result and decision |
| --- | --- | --- | --- |
| First firing comparison | Fresh file in paired GBA cores. Match the shot state and base sprite, locate every added pixel, and clear the wake on pause and expiry. | 4.899 s | Power and Ice matched. Wave showed no trail. World advances its phase at slot+4 and leaves age at slot+5 alone. Use the phase for Wave. |
| Repeat with Wave phase | Same fresh-file fixtures. Verify the six weapons and eight directions. | 12.093 s | All directions, pause and expiry passed. Power, Ice, Wave and missiles showed one wake per shot. Spazer and Plasma showed three. Proceed to the patched-ROM comparison. |

### Current playtest fingerprints

| Artifact | SHA-256 |
| --- | --- |
| Advance-playtest.bps | `b9b539f8eed7bb4a249a4383a92fea8fd15f021b3770ad813a733c50230e6d6f` |
| Projectile-effects.ips | `6507e68b134e2d9db65e9117aba8005a2a3a435f6bb25db7686fa36bbe974418` |
| Playtest ROM with Projectile Effects | `e496d1716aabb8f6be891c1a2a3d362def7543af8a889d034caa1572ff17c3e1` |
