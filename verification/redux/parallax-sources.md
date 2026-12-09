# Advance parallax artwork audit

The landing sky and four cave-wall tiles are the two departures in the underlying backgrounds. The landing borrows stars from the title screen. The cave uses its own tiles with different interior shading. The other room families use their World background tile artwork with Advance colors.

| Room family | World metatile table | Middle and far layer sources |
| --- | --- | --- |
| Landing surface | `08:5280` | Grass tiles `E4–E5` match the cartridge. The far sky on bank F screens `75–77` adds five title-screen star shapes. All five match the World title pixels and shade indices. Their arrangement comes from the widescreen title layout, including its generated margins. The open landing sky uses blank tile `FF` in World. |
| First cave | `08:5080` | Middle rock tiles `78–7B` match World. Far wall tiles `7C–7F` retain the World outlines but use Redux shading. The four tiles differ by 19, 18, 23 and 17 pixels respectively, totaling 77 of 256 pixels. |
| Outer ruins | `08:57BC` | Middle tiles `74–77` and far tiles `78–7B` match World. |
| Inner ruins | `08:4A80` | Middle tiles `78–79` and far tile `67` match World. |
| Root caverns | `08:4880` | Middle tiles `78–7B` and far tile `69` match World. |
| Final laboratory | `08:4C80` | Middle tiles `76–77` and far tile `75` match World. The animated pipe-end gleam is applied to separate foreground tiles. |
| Lava caverns | `08:5480`, `08:5594`, `08:56A8` | Liquid tile `46` matches World for all three graphics sheets across the mid, empty and full tables. Advance separates its bright flecks and base into two scrolling layers, with a one-pixel drift on the flecks. |

Advance introduces the depth and relative motion. Ordinary scenery tiles are selected from the room’s metatile layout and scroll horizontally at half or quarter camera speed. The Queen encounter and unrecognized tilesets bypass these layers. [Layer selection, map streaming and scrolling](../../gba/src/wide_hud.h) · [Landing sky construction](../../gba/tools/redux_colors.py)

The cave drips and splashes, liquid bubbles and ripples, and laboratory pipe gleam are additional ambient effects. The pulsing lights on save pillars and the recharge ring belong to the pedestal. Swaying grass and vines were excluded from the exceptions as requested. [Ambient artwork and placement](../../gba/src/wide_ambient.h) · [Recharge artwork](../../gba/src/wide_hud.h)

## Verification

The comparison used the World cartridge (CRC32 `DEE05370`) and the terrain graphics packed in the Advance ROM. It compared both Game Boy bitplanes for every selected tile in the cave, ruins, root, lab and lava tables, before display palettes were applied. For the landing, an independent World boot verified the two shared grass tiles and the blank sky above the ship. The five star shapes were compared against the World title tilemap at `05:5B34` and its graphics load at `05:5F34`. Coverage is by layer source and tileset. [Tile conversion](../../gba/tools/redux_art.py) · [Landing replay checks](wide.c)
