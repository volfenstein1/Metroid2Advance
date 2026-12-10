# Metroid II GBA project log

Add dated entries at the top after a milestone, a test result, or a decision that affects the port. Record what changed, how it was checked, and what comes next. For a corrected interpretation of the disassembly, include the ROM bank and address plus the bytes or trace that support the correction.

## 2026-12-10 — Advance v1.1.3 adds saved seconds, pause music and reversible diagonal aim

The Advance maps show hours, minutes and seconds. Each save slot retains both parts of the sub-minute gameplay counter in the final two bytes of its version 5 survey record. Older records resume at zero seconds within the saved minute. The clock stops while paused and the music continues across both pause pages. With L held, Down and Up select the firing angle.

The widescreen replay saved at 12:48:32, cold-booted the cartridge, and checked all six digits on the map. A separate legacy fixture had nonzero data in the two formerly unused bytes and displayed zero seconds on load. The cold-boot check opens the map before the ship landing animation, which consumes several seconds of play time. The replay also checked song progression during a frozen Queen fight and the shot trajectory after Down followed by Up. The final wide and patch suites passed together in 45.467 s, including both add-on stacking orders. Development and diagnosis were not fully timed. The rebuilt faithful cartridge matched its previous SHA-256, so its earlier full campaign result was reused.

## 2026-12-10 — Advance v1.1.2 fixes horizontal door flicker

At the lab warp from bank `$0D` to `$0E`, v1.1.1 released its rightmost wall tiles as soon as the door activated. The destination tilemap was still loading. At display pixel (218, 100), the wall disappeared on fixture frame 15 and the replacement appeared on frame 19. The widescreen renderer now uses the outgoing room’s wall flags and edge coordinates while the camera is stationary, releasing the edge when World starts the scroll. The same rule covers westbound warps. [Updated door recording](verification/redux/wide-doors.gif) · [Release and installation](https://github.com/volfenstein1/Metroid2Advance/releases/tag/v1.1.2)

A regression compares a 16 × 56 pixel wall strip to its outgoing image through nine stationary frames eastbound and 24 westbound. It fails on the released v1.1.1 BPS and passes on the corrected build. The focused shaft and door replay took 3.750 s. All four Advance configurations passed, including 639,496 passage terrain samples per build. The base, centered Redux and patch checks took 71.152 s together. The combined add-on replay initially started before its ROM finished rebuilding. Its rerun on the finished ROM passed in 49.838 s. All 38 samples in the updated animation matched fresh emulator frames. Exploration was untimed. The independent faithful campaign suite passed through the Queen, ship return and complete 2:48 ending in 22m07.015s.

## 2026-12-10 — Advance v1.1.1

This release includes the gunship firing, diagonal aiming and widescreen camera fixes. Applying the versioned BPS to World and stacking the IPS add-ons in either order reproduced the tested builds byte for byte. [Release and installation](https://github.com/volfenstein1/Metroid2Advance/releases/tag/v1.1.1)

## 2026-12-10 — Widescreen motion and terrain audit

Captured 278 mGBA frames across the reported shaft’s two walls and two scrolling lab doors. The shaft terrain moved at most two pixels per frame as Samus walked and reversed direction. The right edge stayed filled and the left doorway retained its opening. At the horizontal lab door Samus briefly disappears behind the wall on both the independent World core and Advance. [Motion samples from all four scenes](verification/redux/camera-motion.png)

The passage test now checks terrain along all four edges on every frame outside a door transition. Two apparent one-frame errors at the cave exit came from reading the next player position after drawing. An independent trace of mGBA’s displayed background origin confirmed the correct pose at frames 2613 and 2629. All four playtest configurations matched 639,496 terrain samples apiece. The final base, centered Redux and patch checks took 80.928 s together, overlapping the three add-on suites. The faithful passage separately matched all 2,708 states and playfields in 6.409 s. Visual investigation was untimed.

The full faithful suite passed with the documented mGBA SCX timing correction. The World and native cores matched through the Queen, hatchling, ship return and complete 2:48 ending. An earlier run received SIGTERM. The successful retry was monitored for 958 s after startup. Startup and the interrupted run were untimed.

## 2026-12-10 — Gunship firing, diagonal aim and shaft framing

The Advance playtest addresses the three reports in [issue 1](https://github.com/volfenstein1/Metroid2Advance/issues/1). A 240-frame jumping and firing replay at the gunship went from 12 missed updates to zero. Tapping Down while holding L now keeps the downward diagonal through movement and firing. Releasing L resets the aim.

The reported shaft matched 212 terrain tiles on World bank `$0C`, screen `$81`. Its scroll flags close the left, right and bottom edges. The camera now brings the right wall flush with the display, recovering 40 pixels of view. At the left alcove it leaves eight pixels for the aiming pose and repeats the room’s outer tile column there. The same camera offset positions scenery, sprites and projectile bounds. [Shaft comparison](verification/redux/shaft-camera.png)

The focused shaft and door replay passed in 3.766 s. All four Advance configurations passed in mGBA, including 33,728 terrain samples per build. The base suite and patch checks took 74.221 s while the add-on suites ran in parallel. Exploration and diagnosis were untimed. The faithful ROM rebuilt byte for byte as verified Build 48. A fresh faithful campaign replay reached five remaining Metroids before termination, so its ending evidence comes from the archived Build 48 run. Elapsed time for the interrupted replay was not captured.

## 2026-12-10 — Advance v1.1.0

The release packages the verified playtest base and both optional IPS add-ons. The README now traces the original game, disassembly, colorization, map projects, sprite and interface references, and verification tools to their authors. [Release and installation](https://github.com/volfenstein1/Metroid2Advance/releases/tag/v1.1.0) · [Credits and influences](README.md#credits-and-influences)

## 2026-12-10 — Independent ledge and low-energy playtest patches

The playtest base uses World's jump and fall behavior and warning cadence. The ledge IPS adds the catch, stationary hang, climb and jump. The audio IPS keeps the first warning immediate and inserts silence between repeats. The five World intervals are 14, 14, 19, 22 and 24 sound updates in ascending health order. The patched intervals are 56, 56, 76, 88 and 96. Both orders of applying the IPS files reproduced the separately linked combined build byte for byte. [Patches and installation](README.md#optional-patches)

Audio QC found a missed warning after healing to 50 and returning to the same low energy. At World `01:58CD`, the cancellation path clears playback but retains the previous low-energy value at `$D0A1`. A 45 → 50 → 45 trace kept wave effect `$CFE6` at zero on the last hit. The audio patch re-arms that comparison on recovery. The focused replay checks the first warning, audible volume, silence and repeats against an independent World core in every energy band. Both ship ledges also passed in all four configurations. [Audio regression](verification/redux/low-health.c) · [Ledge checks](verification/redux/ledge.md)

Each configuration passed the Advance suite, including map and HUD transitions, suit and cannon art, Queen pause, endings, and save-pillar SRAM cold boots. All 110 title-to-ship frames and 130 pedestal frames in each configuration matched the earlier captures pixel for pixel. The faithful build matched archived Build 48 byte for byte and passed its 2,708-frame World passage comparison. This pass used mGBA and targeted gameplay recordings.

Measured implementation and diagnosis took 119.0 s through the start of focused verification. Initial investigation and final documentation were untimed. The focused matrix took 16.1 s. The four complete Advance runs and frame comparisons took 38.7 s in parallel. After packaging cleanup, a rebuild, repeat patch matrix and centered Redux checks took 39.1 s. The faithful passage took 7.5 s, overlapping the packaging check. The faithful campaign evidence remains the archived Build 48 run.

## 2026-12-10 — Save dialog outline and parallax artwork audit

The pedestal prompt and save confirmation now have a teal rim and dark padding. Across 130 Tower frames, the original lettering and every pixel outside the dialog matched the previous build. The focused save and SRAM cold-boot check took 1.271 s and the full Advance suite passed in 33.078 s. The faithful ROM matched Build 48 byte for byte. Investigation was untimed. [Pedestal capture](verification/redux/save-platform.png)

The seven parallax families were audited against the World cartridge. The landing borrows title-screen stars and four far-wall cave tiles carry Redux shading. The audit also identifies added ambient effects. [Findings by room and tile](verification/redux/parallax-sources.md)

## 2026-12-09 — Restore the original leg length in the stationary hang

The Power and Varia suits use their original leg artwork in both facings. All 128 beam and missile cells matched the earlier hang and pull-up artwork pixel for pixel. The focused replay held each suit and facing for 80 updates and passed in 4.411 s including the build. The full Advance suite passed in 35.048 s. Art restoration was untimed. [Spritesheet](verification/redux/ledge-spritesheet.png) · [Gameplay capture](verification/redux/ledge-grab.gif)

## 2026-12-09 — Stationary ledge hang

The Power and Varia hanging poses now bring the boots three pixels closer to the hips in both facings. Samus holds one frame from the catch until she pulls up, drops or jumps. The focused replay checked each suit and facing for 80 updates and passed in 11.120 s including the build. Every visible Power Suit pixel matched the new sheet throughout the captured holds on both hull edges. The full Advance suite passed in 34.780 s. Art editing was untimed. [Spritesheet](verification/redux/ledge-spritesheet.png) · [Gameplay capture](verification/redux/ledge-grab.gif)

## 2026-12-09 — Jump from a ledge and clear the title flash

Both ship ledges now support Zero Mission’s neutral hop and outward spin jump. Samus can hold Away before pressing A. The gripping arm was shortened in both facings across the catch, idle and pull-up. A new-file frame comparison isolated the title flash to two partially drawn frames. The wide renderer now reveals the completed ship on the same update as before. The ruins save also opens to a complete room. The focused ledge replay passed in 3.457 s including the build, and the full Advance suite passed in 32.784 s. Art editing and investigation were not timed end to end. The faithful ROM matched the verified Build 48 cartridge byte for byte. [Ledge inputs and gameplay capture](verification/redux/ledge.md#jumping-out-of-a-hang) · [Title frame comparison](verification/redux/title-start.png)

## 2026-12-09 — Use the equipped cannon through the ledge animation

The hang and pull-up now turn the standing cannon around its cuff through the whole motion. Holding R on a ledge fits the World missile tip and releasing it restores the beam. The renderer follows the same arm overlap as the regular facing sprites. Both suits passed the ledge replay in 2.581 s and the Advance suite in 31.360 s. All eight landings matched the corresponding native standing pose pixel for pixel. [Gameplay comparison](verification/redux/ledge-cannon-match.png)

## 2026-12-09 — Match the ledge cannon to the aiming sprites

The ledge animation uses each suit’s own downward, diagonal and forward beam artwork. The resting muzzle has the six-by-eight silhouette of the jumping downward aim. The left-facing poses draw the barrel behind the gripping arm. Pixel comparisons matched all three foreground directions for Power and Varia. The focused replay passed in 3.619 s including the build, and the Advance suite passed in 33.188 s. [Aim and ledge comparison](verification/redux/ledge-cannon-match.png)

## 2026-12-09 — Ledge cannon detail

The foreground cannon has a stepped cuff, a shaded barrel seam and a raised muzzle rim around the dark opening. These details turn with the barrel through the right-facing pull-up in both suits. A 260-frame comparison of the west-hull approach found changes confined to the gun on 88 displayed frames. The ledge check passed in 4.025 s including the build, and the Advance suite passed in 34.857 s. [Before and after](verification/redux/ledge-cannon-detail.png)

## 2026-12-09 — Foreground cannon arm on the ledge

In the right-facing hang, a shaded upper-arm plate now joins the shoulder to the elbow and cannon cuff. The muzzle hangs alongside the thigh and swings forward during the pull-up. The west-hull capture shows the revised arm in play. All 72 sheet cells matched the built graphics. Both suits passed the focused ledge replay in 3.404 s, and the Advance suite passed in 33.078 s. [Animation and build details](verification/redux/ledge.md#foreground-cannon-arm)

## 2026-12-09 — Ledge arm overlap and Zero Mission minimap

Samus’s left hand takes her weight in both facings. The cannon is in the foreground facing right and behind the gripping arm facing left. The gameplay minimap now follows the Zero Mission cartridge’s 24×24 layout, corridor openings, door shapes and eight-frame locator blink, using six swatches from the pause map. Waiting for the destination fade before drawing the minimap kept the first cave crossing in sync with World. The icon and count now stay at Y 28 across screen transitions. The new regression detected the former jump on passage frame 906 and checks both horizontal and vertical crossings. The focused ledge check passed in 2.262 s and the Advance suite in 28.109 s. [Pose comparison and verification](verification/redux/ledge.md#arm-overlap-and-minimap) · [Minimap capture](verification/redux/advance-minimap.png)

## 2026-12-09 — Native armor detail on ledges

Samus's ledge frames now reuse the helmet, visor, shoulder and cannon from the native suit sprites, with leg armor from the running, jumping and crouching poses. Separate left and right frames preserve the directional suit details. Each climb ends in its matching native standing frame. Both suits climbed both ship ledges in the focused mGBA replay. The final focused run took 1.783 seconds and the Advance suite took 24.416 seconds. [Pose comparison and verification](verification/redux/ledge.md#native-suit-detail-and-facings)

## 2026-12-09 — Ledge suit colors

The Super Metroid-based hang and climb now share the armor, helmet and cannon colors of the Advance standing and jumping sprites. All 36 silhouettes match the preceding revision pixel for pixel. The focused ledge replay passed in 2.368 seconds and the Advance suite passed in 25.225 seconds. [Side-by-side comparison](verification/redux/ledge-suit-colors.png)

## 2026-12-09 — Super Metroid ledge sprites

Samus's hanging and climbing frames now draw on the SNES raised-knee, jumping and kneeling sprites. The new frames give Power and Varia distinct shoulder plates and carry the cannon from a low hang into a level recovery. Both hull approaches and the resting cycle passed the focused mGBA check in 2.274 seconds. The Advance suite passed in 25.405 seconds. [Sprites, capture and verification](verification/redux/ledge.md#super-metroid-sprite-revision)

## 2026-12-09 — Hanging and pull-up artwork

The new Power and Varia Suit frames use the Zero Mission Power Grip as a pose reference. Samus settles under a fixed glove during a three-pose idle, tucks her knees as she rises, then levels her cannon as the forward boot takes her weight. The editable indexed sheet drives the test ROM. Both ship approaches and the resting cycle passed the focused mGBA replay in 12.0 seconds including the build. The Advance suite passed in 34.9 seconds. [Animation, sheets and verification](verification/redux/ledge.md#power-grip-pose-study)

## 2026-12-09 — Always-visible minimap

The minimap appears during normal gameplay for new files and existing saves, including files that previously had it switched off. The map screen no longer offers a Select toggle. The Advance suite passed in 39.0 seconds, covering fresh files, Select on the map, the explored passage and a cold boot with the former setting cleared. Reusing the rendered tiles across door transitions resolved a camera timing difference. The minimap checks took 67.4 seconds including three earlier runs. The faithful campaign suite running alongside this work passed in 18m30s. [HUD and save checks](verification/redux/wide.c)

## 2026-12-09 — Ledge sprite refinement

The gripping arm has a fuller armored silhouette, shading and a rounded glove. The elbow bends through the pull-up while the glove remains on the edge. The revised animation uses both suit palettes and faces both directions. The focused ledge check passed in 11.7 seconds including the build, and the Advance suite passed in 35.0 seconds. [Animation and verification](verification/redux/ledge.md)

## 2026-12-09 — Ledge-grab playtest

The Advance test build lets Samus catch exposed edges from the start. Holding toward a lip near the apex of a jump or while falling catches it. A fresh press of Up, A, or toward climbs onto the surface in 16 updates. Down or away releases the hold. The Power Suit and Varia Suit each have a free-hand grip and a pull-up animation. [Ship playtest](verification/redux/ledge-grab.gif)

Fresh-file mGBA runs reached both sides of the hull and compared the approach with World. The floor and headroom checks read the live collision map, so a low ceiling blocks the climb and a destroyed support releases the hand. The focused regression also covers damage, both drop inputs, pausing and Space Jump priority. Implementation and route exploration through the playable candidate took 17m33s. The final focused check passed in 2.35s, the Advance and centered Redux suites in 34.2s, and the full faithful campaign suite in 17m39s. A clean Advance build reproduced the test ROM. [Route, fixtures and timings](verification/redux/ledge.md)

## 2026-12-09 — Zero Mission-style HUD minimap

The optional minimap draws blue explored rooms on a dark panel. Shared walls open at confirmed passages, and a pulsing square follows Samus at the center. The widescreen regression suite passed in 23.6 seconds, including sprite bounds, unexplored cells, the first eastward connection and save persistence. The README capture shows the rebuilt HUD during the surface replay. [Minimap screenshot](verification/redux/advance-minimap.png)

## 2026-12-09 — Cross-sector passage labels and optional minimap

Both pause maps mark explored cross-sector passages using the recorded doorway and show the destination sector under the selected screen’s details. Select toggles a 3×3 minimap below the Metroid counter. It uses the room map’s explored connections and starts disabled. Saving records the preference in the active file’s survey header.

The Advance regression suite passed. The surface passage replay checked labels for sectors 2 and 7 at F:77 and A:44. The HUD checks covered a fresh file, the explored neighbor on return, a held Select press, toggling off, and a cold reload. [Passage label](verification/redux/passage-destination.png) · [Minimap](verification/redux/advance-minimap.png)

## 2026-12-09 — Save-platform centering

Standing idle on a pillar moves Samus one pixel per gameplay update to the center of the cap. The standing draw routine then uses the World reload metasprite. Starting a save during the approach records the center for the ring and next reload. An off-center Tower save from an earlier build settled over eleven steps. The widescreen regression replay checked approaches from both sides, movement out of the pose, the visible front sprite during recharge, and a centered cold boot. [Tower pillar](verification/redux/save-platform.png) · [Reload and recharge](verification/redux/save-recharge.gif)

## 2026-12-09 — Room Map 2 layout

Restored the seven-by-seven local view from the Room Map 2 preview. Each map pixel summarizes the four collision tiles in a 16×16 World block. Partially solid blocks trace the ship and cavern edges in pale stone. The explored landing screen matched all 256 reference pixels in an emulator capture. Adjacent unexplored rooms stay hidden. [Landing map](verification/redux/pause-map.png) · [Tower save platform](verification/redux/save-platform-map.png)

## 2026-12-09 — Detailed explored room map

The widescreen room map again draws one pixel per World collision tile. Each visited screen records its metatile set and solidity threshold in the selected save slot. Items use their World spawn coordinates. The sector overview and room view both use the existing exploration mask. Older survey files keep their explored rooms and add terrain on revisits. [First cave map](verification/redux/pause-map.png)

The fresh-file check compared the landing room against the World layout and live metatile definitions, and checked surrounding screens for revealed terrain or markers. The wide and Redux suites passed in 23.4 seconds, including the first passage, recorded door crossings, pause navigation and survey cold boot. Development time was unmeasured. The full campaign and hardware were not tested for this change.

## 2026-12-09 — Wider distribution of vines and cave drips

Six additional plant sites carry eight strands, including two pairs with staggered sway. Four more overhangs drip onto stone or masonry. This brings the widescreen map to nine vine sites and seven drip sites. The anchors use the World room layouts and foreground tile artwork. Each fall ends at the height of its own ledge.

Each of the ten new sites was sampled in mGBA over 256 frames. The captures include both vine poses and the drops landing. [Six vine sites](verification/redux/additional-vines.gif) · [Four drip sites](verification/redux/additional-drips.gif)

## 2026-12-09 — Four additional ambient placements

Two plant rooms in bank C each gained one hanging strand. Two overhangs gained an occasional drip, one above a rocky ledge in bank A and one above a masonry ledge in bank D. Each new drop falls to its own ledge height. Across the map there are now three vine locations and three drip locations. [Four placement previews](verification/redux/sparse-vines-drips.gif)

Emulator captures showed both vine poses and both the fall and splash at each new drip site. The widescreen regression suite passed in 22.2 seconds.

## 2026-12-09 — Additional widescreen visual stress tests

In mGBA, 2,000 consecutive frames of rapid directional and equip inputs each matched one of the 25 complete beam-list images for five cursor positions and five equipped beams. All 144 map and suit transitions displayed complete pages. Four different recharge start times produced 30 steady frames on both pillar windows after the ring disappeared, followed by idle motion. Six saves across the three file slots also checked ring position while walking away.

At the ship, in the laboratory, and at two liquid shores, 64 screen captures per scene matched the previous scenery review pixel for pixel. The laboratory changes from the original scenery were confined to the red midtone, and the two shores used separate bubble animations. The widescreen regression suite passed, including 32,140 viewport terrain samples.

## 2026-12-09 — Equipped beam and recharge feedback

Suit Status uses a gold check beside the equipped beam and in its legend. The cyan outline follows the cursor independently. [Suit Status with Plasma equipped and Spazer highlighted](verification/redux/suit-status.png)

After the recharge ring disappears, both pillar lights hold at full brightness for 30 gameplay updates, then rejoin the idle cycle at the start of a pulse. A frame capture verified both lights through the hold and their return to idle. The beam checks cover browsing a locked beam and moving the check when a collected beam is equipped. [Save platform preview](verification/redux/ambient-previews/08-save-platform.gif)

## 2026-12-09 — Revised widescreen ambient previews

The landing stars have their original brightness throughout gameplay. In the laboratory, a red highlight travels across the curved pipe ends. Bubble style follows the World map bank, so moving along a shoreline preserves its animation. Bank A uses rising bubbles and ripples. The other banks that display this liquid use surface pops. The seven [review GIFs](verification/redux/ambient-previews/) retain their original numbers.

In 256-frame mGBA captures, the two liquid rooms used only their assigned sprite frames. Across 64 sampled laboratory frames, every changed pixel came from the endcaps’ red midtone. The sampled landing sky matched the original static starfield. The wide and centered Redux checks passed in 32.1 seconds.

## 2026-12-09 — Widescreen ambient animation review

Eight numbered [GIF previews](verification/redux/ambient-previews/) show the full emulator screen alongside a magnified detail. Surface grass sways, selected landing stars twinkle and save pillars pulse. A few authored locations have hanging vines, a ceiling drip and laboratory indicator lights. The two liquid previews show a surface bubble popping and a submerged bubble rising to a ripple at different positions along the same damaging shoreline.

The wide and centered Redux checks passed in 28.7 seconds. The landing test compares camera positions at the same point in the animation cycle. Each exported GIF was decoded to verify motion inside its detail panel. Verification used mGBA.

## 2026-12-09 — Widescreen combat, death and ending audit

Three glitches reproduced in mGBA. A lethal hit in the first cave cropped the room to 160×144 and brought back the bottom HUD while Samus dissolved. The renderer now retains the room, its camera offset and the floating HUD until World blanks the LCD for Game Over. The Queen's red attack orbs appeared pale blue because her 80-tile sprite sheet extends into the usual item slots. A 600-frame Queen entrance replay recorded 456 incorrect sprite palette assignments before the fix and zero afterward. [Before and after captures](verification/redux/wide-combat-ending-audit.png)

The ending applied Redux colors by tile number even though World draws 8×8 tiles and Redux draws 8×16 sprites in a different order. The generator now matches the two layouts by pose and pixel position. Samus's skin and hair, the stars and the green clock were checked against the Redux GBC game. Separate 2-, 3-, 5- and 7-hour fixtures ran the credits loader and animation through each ending. A cave replay with one energy took a lethal hit and continued through Game Over to the title.

The widescreen suite now checks the Queen's attack palettes, the room margins during death and visible colors on the ending screen. It also passed the World passage state comparison, 32,140 viewport terrain samples, door fades and scrolling, weapon and damage animation, maps, beam selection, recharge and SRAM cold boots. Additional checks covered 144 menu transitions, repeat saves in all three slots, and surface, cave, lava, plant, ruins and laboratory scenery. Both lava fixtures reproduced all 64 source pixels when their two liquid layers were combined at rest.

Measured investigation through the first final-build checks took 12m21s. The widescreen and centered Redux suites took 37.3s together. The final generator cleanup reproduced the tested ROM byte for byte. The monochrome ROM matched archived Build 48. This audit used emulator scenes and existing checkpoints. Physical hardware and a fresh full-game widescreen playthrough remain untested.

## 2026-12-09 — Widescreen visual bug audit

Frame-by-frame mGBA captures reproduced four issues. Starting a file briefly replaced the Redux title and Advance lettering with the original tiles in gameplay colors. Saving rebuilt the Tower backdrop and introduced a strip of masonry at its left edge. Opening the map at the ship moved Samus above the floor for two frames. On Suit Status, moving the cursor and tapping A on the next frame could leave the previous beam equipped. [Before and after captures](verification/redux/visual-audit.png)

The renderer now retains the title until the cartridge blanks its LCD, keeps the room layers during a save, and preserves gameplay sprites until the map is ready. Beam selection redraws the affected rows in vertical blank. A split gameplay/map frame observed during redraw testing led to a single scanline-counter read at the start of each upload.

The widescreen and centered Redux checks passed in 25.8 seconds. An additional 144 transitions covered the room map, all seven sectors and Suit Status with empty, partial and full inventories. Tests in all three file slots covered repeat saves, walking away during recharge and preservation of neighboring files. A separate cold boot restored 699 energy and 150 missiles. The monochrome ROM matched archived Build 48. Verification used emulation.

## 2026-12-09 — Save platforms refill energy and missiles

Pressing Start on a widescreen save platform fills Samus’s energy tanks and missile supply before the file is written. A mint-colored ring rises from her boots to her helmet over 36 gameplay updates. It uses the platform’s existing confirmation timer and adds no delay to movement. [Tower platform animation](verification/redux/save-recharge.gif)

The mGBA regression loaded a depleted Tower file, waited on the pillar, then activated it with Start. It checked the visible sweep and HUD, then reopened the SRAM in a fresh core at the same pillar with 699 energy and 150 missiles. The build and widescreen and centered Redux checks passed in 25.7 seconds. The monochrome ROM matched archived Build 48 byte for byte.

## 2026-12-09 — Suit and map inventory layout

Suit Status lists collected upgrades by name. The room and sector maps display Energy Tank and Missile Tank collection totals. The widescreen build and emulator checks passed in 21.3 seconds across empty, partial and complete inventories. [Suit screen](verification/redux/suit-status.png) · [Room map](verification/redux/pause-map.png)

## 2026-12-09 — Collected upgrades on Suit Status

The widescreen suit page lists collected gear by name, including the Varia Suit, with a total out of seven. Its Energy Tank and Missile Tank counts use the same pickup flags as the pause map. [Suit screen](verification/redux/suit-status.png)

The 21.4-second widescreen build and emulator check covered empty, partial and complete inventories, including the missile expansion with two placements sharing one flag. Beam switching and save reload checks also passed.

## 2026-12-09 — Suit status and beam selection

Press B on either widescreen pause map to inspect the Power or Varia Suit, energy, missiles and installed equipment. Up and Down select a beam and A equips it. Each file saves its beam collection and current selection. Older files recover the beam in their original inventory and any additional pickups recorded by their widescreen survey. [Suit screen](verification/redux/suit-status.png) · [Fusion status screen reference](https://www.nintendo.com/eu/media/downloads/games_8/emanuals/game_boy_advance_8/Manual_GameBoyAdvance_MetroidFusion_EN_DE_FR_ES_IT.pdf#page=9)

The final widescreen build and emulator checks passed in 21.3 seconds. Two save slots exercised all five beam choices, a locked selection, Ice Beam graphics and firing, hold-R missile release, and save restoration. The centered Redux passage also passed. The monochrome ROM matched archived Build 48.

## 2026-12-09 — Advance title lettering

The widescreen title tucks a small, slanted “Advance” under the right edge of METROID, beside the red II. The letters use the title’s cream, gold and copper with a one-pixel plum shadow. [Title capture](verification/redux/wide-title.png) · [Super Mario Advance title reference](https://www.nintendo.co.jp/n08/amaj/smario01/index.html)

The color builds and both emulator checks passed in 19.7 seconds. A separate 708-frame comparison covered the title animation, all three file slots and arrival at the ship. Every changed pixel fell inside the 48×8 lettering strip. The monochrome ROM matched archived Build 48.

## 2026-12-09 — Full-height gameplay viewport

Scrolling rooms now use all 160 GBA scanlines. The display camera follows the floor or ceiling when the original camera reaches its stop. At the landing site this recovers the 16-pixel strip below the room. Foreground, parallax, actors, aim poses and projectiles share the vertical adjustment. [Landing site](verification/redux/wide-ship.png)

The 14.7-second emulator check matched 32,140 terrain samples along all four edges, checked terrain on the final scanline at the ship and during horizontal and vertical doors, and exercised projectile range, parallax, map resume and Queen rendering. The monochrome ROM matched Build 48.

## 2026-12-09 — Play time and collection totals on the pause map

Both map views display the original saved clock in hours and minutes and global collected/total counts for six energy tanks, 22 missile tanks, seven gear upgrades and nine beam sites. The two missile tank placements sharing a flag count once. Beam sites use the existing per-file survey history. Saves predating the survey cannot recover previous beam station visits. [Map capture](verification/redux/pause-map.png)

The widescreen emulator suite passed in 14.7 seconds. A cold-boot fixture checked the rendered digits for 12:48, all four totals, a shared missile pickup and two beam sites. Map navigation, resume and Queen pause checks also passed.

## 2026-12-09 — Pause during the Queen fight

The widescreen edition now opens the room map when Start is pressed during the Queen fight. The original pause routine tests the Queen room flag and returns at World 00:2C83 (C8). The wide build skips that return and suspends the Queen’s VBlank animation updates while the map is open.

An mGBA regression enters the arena through the shaft, pauses during an attack, navigates the map and checks 90 paused frames for stable map graphics, health, position and animation state. A second Start resumes the attack. The widescreen, Queen interrupt and raster checks passed in 15.2 seconds.

## 2026-12-09 — Sixth energy tank

World has six permanent tank pickups. Its pickup routine compares capacity with five at 00:397D (FE 05). The wide build raises the limit to six and uses the six World pickup flags to recover capacity on older files. The floating HUD and file selector show all six tanks. The hidden Game Boy status row retains its five-byte scratch allocation.

The widescreen emulator check exercised the pickup handler at five tanks, confirmed a refill to 699, checked an older file with one pickup outstanding, and recovered a completed older file at 483 current energy. It checked the sixth icon on both displays and confirmed the restored capacity survived saving and a cold boot. The Redux replay passed and the monochrome ROM matched Build 48 byte for byte.

## 2026-12-09 — Widescreen scrolling doors

A visible bank D to E lab warp dropped the wide foreground for 45 frames when the camera moved. The wide renderer now retains the terrain and scenery layers during scrolling, streams the outgoing side from its original room and clips the view as the shared door edge opens. The downwards camera starts at pixel 192 in the source screen and stops at 72 in the destination (World bank 00, handleCamera and handleCamera_door). [Lab and shaft crossings](verification/redux/wide-doors.gif)

The focused build and check took 13.2 seconds. Two cold-boot fixtures compared the World and wide camera and door state through horizontal and vertical bank changes and sampled both GBA margins for visible terrain. The existing surface fades, map checks, and 19,776 gameplay edge samples passed. Separate checks compared 120 shaft frames and 320 Queen-entry frames. A longer lab walk showed a one-frame timing difference after the crossing at frame 88. Development time was unmeasured. Full-campaign and physical hardware checks remain open.

## 2026-12-09 — Pause-map entry

The original pause handler at World 00:2CD9 writes tiles $36 and $0F over the bottom HUD Metroid. Those two sprites briefly appeared at GBA coordinates (160,144) while the widescreen map was drawing. The wide build skips the two tile writes. A ten-frame capture at the ship confirmed that the bottom 20 rows switch directly from gameplay to the finished map. The widescreen build and emulator checks passed in 18.3 seconds.

## 2026-12-09 — Smaller room-map blocks

The local map now fits 11×11 screens using 10-pixel blocks. Door gaps and Samus’s outline fit the smaller cells around the five-pixel item icons. The widescreen build and emulator checks took 11.5 seconds and covered the landing block, hidden neighbors, navigation, markers and save restoration. [First cave map](verification/redux/pause-map.png)

## 2026-12-09 — Explored blocks and enemy damage colors

The local map and sector overview show one copper block per visited World screen. Open borders indicate connected explored screens. All markers and scan details follow the same exploration mask. The survey reads existing visited bits and traversed doors directly. [First cave map](verification/redux/pause-map.png)

World bank 01 at 5AAD writes enemy attributes after masking off the lower nibble. The wide renderer carries the enemy slot’s stun and freeze state in two of those unused bits. Damage blends each original sprite shade toward the same amber as Samus. Ice Beam contact uses the ice material. The Queen’s body uses her original scanline flash timing.

The final build and focused color checks took 11.6 seconds. A separate cave firing replay verified all three rendered enemy shades after a Power Beam hit and after an Ice Beam hit at frame 1374. Fresh-file map checks covered hidden neighbors in both views. The passage, marker, save and 320-frame Queen-entry checks passed. The faithful ROM matched archived Build 48. Development time was unmeasured. Full-campaign replay and hardware verification remain open.

## 2026-12-09 — Room terrain and damage colors

The wide pause map draws World collision tiles at one pixel per 8×8 tile. It uses gunship copper for surveyed air, cave stone for terrain and visor green for the cursor. Item positions use the original spawn X and Y. A switches between local detail and the seven-sector overview. The local view records the actual source, direction and destination of crossed doors. Older survey files retain their visited screens and acquire detailed room and door data on revisits. Samus keeps distinct armor shades during the visible part of the damage blink. [Cave map](verification/redux/pause-map.png)

The final focused checks took 12.5 seconds. The landing-room map matched the World collision tiles, and the surface passage recorded both crossings between bank F screen 77 and bank A screen 44. Cave combat exercised both the shaded damage frames and the blink. Map navigation, markers, battery restoration and 19,776 expanded-edge terrain samples passed. A separate 320-frame Queen-entry comparison passed. The faithful ROM matched archived Build 48 byte for byte. Development time was unmeasured. The full campaign was not replayed and physical hardware testing remains open.

## 2026-12-08 — Independent scenery depths

The wide edition scrolls existing middle-distance details at half camera speed on BG2 and far details at quarter speed on BG3. The surface pairs vegetation with title stars. The cave, ruins, plant and lab tile tables group connected decorations by depth. Lava separates the bright flecks and base shades of the live liquid tile, inside the original shoreline. BG0 carries terrain and BG1 the message window. Objects flagged behind terrain use a foreground pixel mask. [Surface and lava replay](verification/redux/parallax-depths.gif)

The final focused checks took 12.0 seconds. A 121-pixel pan moved the grass 61 pixels and the stars 30 pixels. The two color passage checks passed, including door fades, map resume, suit silhouettes and 19,776 edge samples. Separate checks cold-booted six underground fixtures, verified all 64 recombined liquid pixels and compared 320 frames of Queen entry against World. Development and fixture timing were unmeasured. The faithful cartridge matched archived Build 48; its campaign suite was not repeated. Widescreen campaign and hardware testing remain open.

## 2026-12-08 — Door fades and the landing sky

The first cave door exposed two visible changes before blackout. The destination palette colored the outgoing terrain, and dropping the distant layer narrowed the viewport and removed background detail. The renderer now retains the outgoing layers during a stationary fade, switches palettes while the screen is black, and prepares the destination layers before fade-in. Moving door scripts retain the cartridge framing. The landing sky uses five existing Redux title star tiles with their original pixel shapes and brightness levels. [Door fades in both directions](verification/redux/door-fades.gif) · [Landing replay](verification/redux/landing-parallax.gif)

The final focused color checks took 13.3 seconds. They exercised all four visible fade steps on the round trip, both blackouts, the original star glyphs, map resume, and 19,776 terrain samples. The separate Queen entry fixture matched World state for 320 frames. Six static underground captures matched the previous build pixel for pixel. Development and fixture capture time were unmeasured. The faithful ROM matched archived Build 48 byte for byte, so its campaign suite was not repeated. Widescreen campaign and hardware verification remain open.

## 2026-12-08 — Parallax from the original room tiles

Removed the generated gameplay scenery and its build step. The distant layer now shares the foreground’s cartridge tiles and color banks. Selected vegetation, cave-wall patterns, masonry and laboratory details follow their authored room layout and scroll horizontally at half speed. The vertical camera stays aligned with the terrain. Lava uses the room’s own liquid texture inside its shoreline.

The mGBA landing replay tracks a 32×24 patch of original vegetation and checks all 768 pixels after scrolling. The surface-to-cave passage checks camera timing against the World ROM, including the first frames after the door transition. Captures cover the landing site and five underground checkpoints. Full-campaign and physical-hardware verification remain open. [Landing replay](verification/redux/landing-parallax.gif) · [Area captures](verification/redux/area-parallax.png)

## 2026-12-08 — Parallax throughout the scrolling rooms

The landing prototype reused the message layer and opened a transparent tile over a second copy of the terrain. Its layer switch could run into visible scanout. The widescreen renderer now combines the central and streamed edge tiles in one foreground, keeps the cartridge message layer available, and commits the foreground and distant layer together during GBA vertical blank. The distant artwork covers surface, cave, ruins, lava, plant and laboratory tilesets. The fully flooded variant uses the original liquid texture. Doors, the Queen raster sequence and scripted screens keep their existing presentation. [Area captures](verification/redux/area-parallax.png) · [Landing replay](verification/redux/landing-parallax.gif)

The final focused build and both color passage checks took 18.1 seconds. Regression checks included an injected stale edge tile, the intact cartridge window and blank tile, and two stars moving at quarter speed. At five stationary cave, ruins, plant, lava and laboratory checkpoints, every previously nonblack pixel matched the earlier widescreen build. The fully flooded texture was checked with a tileset fixture. The faithful ROM matched archived Build 48. Development time was unmeasured. Full-campaign and physical-hardware verification of the widescreen changes remain open.

## 2026-12-08 — Landing-site parallax

The widescreen landing basin uses GBA background layer BG1 for distant stars. The open-sky tile reveals the stars behind the gunship and terrain. Camera movement scrolls this layer at one quarter speed. BG1 resumes its message-window role for pickup and save prompts. The widescreen passage passed in mGBA, including a check that tracks two stars on screen as Samus leaves the ship. [Emulator capture](verification/redux/landing-parallax.gif)

## 2026-12-08 — Full-width title starfield and brighter map colors

The widescreen title extends the Redux sky with its original star tiles. The logo and animated file menu stay centered. The map uses saturated teal for explored rooms, cyan highlights, gold for unclaimed items, green for collected items and orange for defeated Metroids. Both color editions passed their passage replays and title comparisons in mGBA. [Title](verification/redux/wide-title.png) · [Map](verification/redux/pause-map.png)

## 2026-12-08 — Pause map palette

The map uses charcoal cave stone for the grid and gunship blue for explored rooms. Gold outlines mark available items, sage squares mark collected items, and copper crosses mark defeated Metroids. The widescreen mGBA checks passed, including map navigation, all three marker types and save persistence. [Map capture](verification/redux/pause-map.png)

## 2026-12-08 — Stable pause-map redraw and Redux title colors

The widescreen renderer now leaves the map visible while it prepares the next image and transfers the finished tiles during vertical blank. The navigation regression compares the displayed header, legend and footer on every frame during held D-pad and sector inputs.

The two color editions now draw the title from the Redux background and per-position palettes, including its fixed logo overlay. The animated menu uses the Redux object tiles and the cartridge’s object palette offset. The full 160×144 title frame matched an independently emulated copy of the patched Redux GBC cartridge at the same cursor phase. [Corrected title capture](verification/redux/title.png)

## 2026-12-08 — Start map and hold-R missiles

The widescreen cartridge now has a seven-sector pause map. Samus records visited screens independently in each file. The map uses the original room scroll boundaries, spawn locations and persistent collection/defeat flags. Repeatable beam pickups share a spawn flag in the World game, so the widescreen cartridge records each beam station separately. R temporarily equips missiles and works with diagonal aim. [In-game sector map](verification/redux/pause-map.png)

The final focused widescreen build and emulator replay took 13.7 seconds. Checks covered opening the map at the ship, scanning, sector changes, resuming, each marker type, survey saving and cold-boot restoration. L + R + B fired a diagonal missile, spent ammunition and restored Ice Beam on release. The centered Redux passage passed and the faithful ROM matched archived Build 48. A late-game World save supplied the map preview. Development time was unmeasured. Full-campaign replay and physical hardware testing of the map remain open.

## 2026-12-08 — Diagonal cannon silhouette revision

Rebuilt the angled forearm from the original horizontal barrel and the equipped World muzzle tile. Each pose has a short upper arm joining it to the shoulder. The muzzle artwork determines the shot origin for each launcher. The widescreen passage and diagonal weapon checks passed in mGBA. [Before and after at the ship](verification/redux/diagonal-aim.png)

## 2026-12-08 — L-trigger diagonal aim

The widescreen remaster now accepts L to aim up and L + Down to aim down in either facing direction. New diagonal arm and cannon sprites follow the standing, crouching, running and airborne frames for both suits. Each shot keeps its angle after L is released. The original weapon routines still allocate projectiles, spend missiles, play sounds and resolve impacts. [In-game captures](verification/redux/diagonal-aim.png)

The mGBA input checks fired the beam and missile in all four directions, compared horizontal and vertical travel after releasing L, checked missile consumption, and exercised all three running frames and airborne aim. Equipment fixtures covered crouching, Ice, Wave, the three Spazer shots and the three Plasma segments. Both color editions passed their passage replays and the faithful ROM matched archived Build 48. Physical hardware and full-campaign diagonal aiming remain unverified.

## 2026-12-08 — Samus motion and floating HUD sprite review

Reviewed all 55 distinct player metasprites in the World pose table for both suits. The color generator now takes the materials from the corresponding Redux animation frame and preserves every opaque World pixel. It accounts for the swappable muzzle, the adjoining barrel drawn into the body, and the barrel embedded in the downward-aim pose. The renderer identifies Spring Ball, Space Jump and Screw Attack graphics using the equipped upgrades and live tile bytes. The floating counter uses the World HUD tiles 0x9A and 0x9B, mirroring each frame to make the full 16-pixel icon. [Motion comparison](verification/redux/samus-motion-study.png)

Both color builds passed the 2,708-frame surface-to-cave round trip in mGBA. The focused checks compared 123 uploaded suit and equipment tiles against the original opaque masks, checked the barrel join on both sides with both weapons selected, and observed both original HUD animation frames. Equipment variants were inspected from the sprite assets. The original build still matched archived Build 48 byte for byte.

## 2026-12-08 — Widescreen enemy and projectile edges

The wide edition now scans the outer enemy columns, draws sprites in the margins and expires shots at the full viewport bounds. The cartridge stores sprite coordinates in one byte. Keeping each enemy tile relative to its actor until clipping prevents a tile leaving one edge from appearing on the other. Door scripts and the Queen still use the original camera bounds.

The 2,708-frame surface and cave replay in mGBA showed enemy activation and sprite output at both horizontal edges. A beam fired during the recording reached x=237. A separate fixture isolated viewport culling and checked beam and missile movement, hardware sprite output and expiry at all four edges. The replay matched 19,776 terrain samples against the room layouts. Wider activation changes combat timing, so the wide replay checks edge behavior directly. The centered Redux replay passed its original state checks, and the monochrome ROM matched archived Build 48 byte for byte. The final focused wide replay took 6.7 seconds. Development time was unmeasured. Full-campaign and hardware validation of this wide build remain open.

## 2026-12-08 — Standing suit and helmet correction

Both color editions now assemble the front and two side standing poses from Redux’s pose-specific tile lists before splitting them onto the original OAM grid. This preserves the distinct armor, cannon and visor colors even where a World tile spans two Redux materials. The surface replay now checks the visible front suit and both standing helmets against the Redux pixel patterns. Both editions passed that check and the 2,708-frame passage. [Before and after](verification/redux/standing-poses.png)

## 2026-12-08 — First color pass on the wide remaster

The wide edition gives Samus warmer armor and a green visor, separates the ship’s plating from its engines, and cools the stone in the first cave. Both color editions now translate suit and terrain shading from Redux onto the original tile shapes. A comparison of 1,889 generated tile entries found 99 shading changes and identical opaque pixel masks throughout. The standard color edition retains the imported area palette values.

Both builds passed the 2,708-frame first passage, and the wide build passed all 20,082 side-region terrain samples. The Spider Ball ceiling and Queen chamber fixture captures were refreshed in mGBA. The monochrome cartridge still matches Build 48. [Color comparison](verification/redux/color-comparison.png)

## 2026-12-08 — Wide-screen Redux HUD prototype

The separate wide ROM adds a floating HUD and renders the 240×160 playfield at native scale. The original background streamer occasionally leaves an old column at the visible edge. The GBA renderer now fills the outer columns on a separate background layer using the authored room layouts and the current metatile table.

The surface-to-cave round trip matched the recorded World gameplay state for 2,708 frames, including actor status and position checks. All 20,082 sampled terrain tiles in the expanded side regions matched the independent room data. A cold boot from the 37-Metroid development save reached Spider Ball ceiling contact on frame 457. A targeted save fixture positioned Samus in the shaft above the Queen. From there, 320 ordinary-input frames matched through entry into the chamber. These are focused emulator checks. Full-campaign and hardware validation remain open. [Prototype and captures](README.md#wide-screen-hud-prototype)

## 2026-12-08 — Redux palette edition

Added a separate color ROM with 20 gameplay palette sets plus the title and credits palettes from the local Redux mod. The first passage matched the World cartridge across 2,708 gameplay states, including the transitions between the surface and cave. The palette test checked actual GBA palette memory, and emulator captures record the title and landing site. The monochrome ROM reproduced the preserved Build 48 byte for byte. The color edition has not undergone a full-game replay or a hardware test. [Landing site](verification/redux/ship.png)

## 2026-12-08 — Build 48 completes the fresh-file release check

The full replay matched the World cartridge from a fresh file through saves, cold boots, the Queen, hatchling, return to ship, and credits. Both Game Over branches passed. The natural ending showed 2:48. Three clock fixtures exercised the other endings. Removing 256 supply frames and 512 Tower frames preserved the route. The final suite took 60m30.565s wall time. The earlier focused Queen replay took 362.637s. Total exploration time was not measured.

The clean build and workspace ROM have SHA-256 `2b2fcb98170417718333361655e3edc2dfcdd6da401319602d21840c5b5f4f82`. Verification used mGBA 0.10.5 and the documented SCX correction on the reference core. Physical hardware remains untested. [Full test log](verification/finish-game/evidence/build-48-check.log)

## 2026-12-08 — Native credits and all four ending variations match

Build 37 played the 16-Metroid development save through the Queen exit in 357.982 seconds. A continuation from that build's matching exit snapshots passed the hatchling, return to ship and all credits frames through 256,811. Presenting the loaded screen on the emulated LCD enable write fixed frame 249,206. The natural ending time was 2:48. Separate clock fixtures at 3:48, 5:48 and 7:48 matched every remaining frame and restored the original clock. The World core used the experimental mGBA 0.10.5 SCX correction. Cartridge SHA-256 was `7507e1873835b842f11dfce823a2f9aebbafae64600a33c48573cff905b4ec3d`.

Build 38 also passed the focused 37-Metroid death branch through Game Over and reloaded the saved position and inventory. Restoring the branch allowed the full second-quake recording and cold boot to pass. The intermediate reboot animation still diverges. Fresh-file integration and full release checks remain pending.

A clean native build from an empty output directory reproduced build 38 byte for byte in 15.410 seconds (SHA-256 `3f3858ca84d28550d9602649af6f2d636240ff51cd3df960d4b871008dc74ed1`). The original-ROM handler and raster fixtures, stock and corrected SCX tests, standing jump and passage passed. The [area checklist](verification/finish-game/area-checklist.md) enumerates all seven map banks and 45 upgrade placements using the World ROM and the verified final save.

## 2026-12-08 — Queen defeat and exit match from the 16-Metroid save

Candidate 34 passed all 242,823 recorded frames through the exit using the experimental mGBA SCX timing correction. The independent replay took 280.009 seconds. Arming HBlank DMA before preparing the later rows fixed the two remaining HUD errors. The cartridge SHA-256 is `2e316c97afb3c25ed86516b25d52562a1559ff8f061273d5d7f2de2a45dbb8e9`. The next comparison covers the hatchling, ship and credits. Fresh-file integration remains pending.

## 2026-12-08 — Queen state matches through exit; display and credits work continues

- **Queen:** candidate 29 passes through frame 239,432. Its diagnostic continuation has zero checked state differences through defeat and exit at 242,823, with 15 pixel-error frames remaining (six sprite rows, eight HUD digit frames and one exit pose). This remains incomplete gameplay verification. Early mask generation and the exit DMA fix are being replayed in immutable builds 30/31.
- **Credits:** bounded original-equivalent LCD-off VRAM and SRAM transfers now expose the five loading frames. Candidate 28 matches state at the restart and reduces that update from 454,701 to 255,345 native cycles. The remaining mismatch there is black versus white display ordering. Hatchling and ship comparisons start after earlier Queen pixel failures and are diagnostic evidence only.
- **Checks and workflow:** original-ROM camera, interrupt-boundary, loading and display-list fixtures pass; early mask fixtures agree with the existing STAT renderer. Added the raster fixture target to the final suite. Reverted slower ARM compiler experiments and added a rule to benchmark renderer changes before expensive checkpoint reconstruction when practical. The comparison harness and assertions are unchanged; no full suite was run.
- **Next:** finish Queen mask/exit replay, resolve the separately traced reference-core SCX/divider issue and credits restart display, then complete fresh-file integration, death/ending coverage, helper audit, route cleanup, full regression and clean-build proof. [Detailed evidence and timings](verification/finish-game/omega-attempts.md)

## 2026-12-08 — Queen mask fixes and fresh-file runner; native timing unfinished

- **Reference:** the ordinary-input route reaches “The End” at 2:48. Native completion remains unproven.
- **Native:** candidate 17 matches through frame 238,923. Corrected stale sprite masks and late head-window cutoffs; reduced scheduler, DMA and repeated OAM work; moved measured Queen hotspots into fast memory. Frame 238,924 still misses the room-scroll deadline. A diagnostic continuation first differs in state at 238,984: the second missile update fits, but the next update exceeds the physical frame budget by 961 cycles. [Evidence and matching-build checkpoints](verification/finish-game/omega-attempts.md)
- **Integration:** added `check-finish-game` to connect the existing fresh-file chain, supply reload and 49 ending segments, including four later SRAM/cold-boot branches. It compiles but has not passed the full run. Removed a duplicated 1,830-frame overlap; the assembled ending inputs match the accepted 256,811-frame reference exactly.
- **Tools and checks:** added a symbol-driven native profiler and fixed uninitialized logger fields exposed during profiling. The original-ROM handler/loop fixtures pass; the scheduler candidate also passed the standing-jump/passage smoke check. Current candidate's fresh replay validates the earlier route through the Queen entrance. No full suite was run.
- **Timing:** six fresh-prefix checks total 32.293 minutes within a 57.559-minute measured work window; the intervals overlap, so do not add them. Initial reads/profiling before the start marker are unmeasured. These long replays rebuild executable snapshots for each immutable ROM; validated intermediate states and matching ELF files are retained.
- **Next:** resolve room-scroll scheduling and remaining busy missile frames, verify the full ending, finish route cleanup and helper-boundary/death/coverage checks, then run fresh-file integration and final regressions/reproducibility checks.

## 2026-12-08 — Final save and all eight nest larvae verified; Queen entry mismatch

- **Progress.** The final save restores from identical SRAM on fresh cores. All eight final larvae and the last quake subsequently match native through frame 237,665, with 428 energy, 36 missiles and count 1. The SRAM save predates those larva defeats. [Recordings and results](verification/finish-game/README.md#final-nest-verified)
- **Current obstacle.** World reaches the Queen, but native diverges at frame 238,646: vertical scroll is 120 versus 0. Instruction tracing separates premature LCD-off room loading from the missing Queen scanline interrupts. A load-timing candidate is under verification; neither it nor Queen rendering is yet accepted.
- **Timing.** Twelve successful focused checks cover 11,757 frames in 26.288 seconds. The overlapping exploration window was 64.163 minutes at the last-larva checkpoint, including route discovery, combat attempts and helper work; initial reads were unmeasured. Queen diagnosis continues separately. No full suite was rerun.

**Continuing objective: complete the game.** Resolve Queen entry and rendering, then verify the fight, hatchling, ship return and credits, followed by permanent integration, cleanup and remaining checks. The game is not yet complete.

## 2026-12-08 — Final Alpha and all four Omegas verified

- **Progress.** The count falls from 6 to 1 through ordinary inputs. The final Omega endpoint is frame 213,757, bank F (211,3796), with 275 energy and 7/80 missiles. Ice Beam and Screw Attack are retained. The final fight and its aftermath match native across all 1,709 frames; the native cartridge is unchanged. [Recordings and check results](verification/finish-game/README.md#final-alpha-and-all-omegas-verified)
- **Difficulty and changes.** Route diagnosis exposed inclusive `IF_MET_LESS` conditions, short ledge clearances and spike caps that interrupt Spin starts. The World-only combat search now conserves missiles by favoring back hits, with a relaxed finishing penalty. Four Omega fights consume 22, 16, 14 and 16 missiles; the third reaches the 14-shot minimum. No enemy or native gameplay behavior was altered. [Attempt evidence](verification/finish-game/omega-attempts.md)
- **Timing.** Eleven accepted focused native checks from frame 172,572 total 49.856 seconds over 41,185 frames. The measured exploration window was 110.351 minutes when documented and includes overlapping checks, diagnosis and helper work; initial context reads were unmeasured. The full suite remains deferred until the ending route is stable.

**Continuing objective: complete the game.** Descend the pit in F:C1 to the final save and refills, complete the nest, Queen, hatchling, ship return and credits, then finish the permanent assertions, route cleanup, cold-reload proof and remaining final checks. The count-1 CPU snapshot is not a new SRAM save, and the game is not yet complete.

## 2026-12-08 — Tower complete, Ice Beam and verified 6-Metroid save

- **Playable progress.** Four more Tower hunts bring the count from 10 to 6 and trigger the quake. Samus obtains Ice Beam and saves at the central pillar with Screw Attack, four Energy Tanks, 126 energy and 24/80 missiles. Both cartridges restore that position and inventory after comparing all 8,192 battery bytes. [Inputs, route corrections and evidence](verification/finish-game/README.md#verified-count-6-ice-beam-save-and-performance-fix)
- **Native performance.** Plasma fire in the sand arena exposed a physical GBA frame overrun at frame 134,146. Faster enemy sprite expansion, inactive render-slot dispatch and song-state copies preserve the original clocks and flags while falling back to original instructions near VBlank. The affected update now finishes in 272,318 native cycles, below 280,896. The shorter timing window and ARM sound-bank trials were reverted.
- **Validation.** A fresh-SRAM 134,145-frame comparison passes in 142.414 seconds. The following 8,961 frames pass in 10.676 seconds; a repeat with SRAM and cold reload passes in 11.231. Another 17,737 frames through the last Tower hunts and Ice pass in 18.780 seconds. The 1,502-frame pillar return passes in 1.937, and its repeat with SRAM/cold reload passes in 2.371. The standing-jump/passage smoke test passes in 3.952. All use the unmodified replay harness. Cartridge: 1,692,821 bytes, SHA-256 `dc76962f1e19eba79aa7ea0c76f6b676479422291bca11f56478586eece01758`.
- **Workflow.** Added a bounded normal-button combat search and documented the sand-clearing and gallery routes. Required checking a partial navigation result before issuing dependent movement. Failed experiments and their timing are retained separately; phase durations overlap exploration and are not a summed wall-clock total.

**Continuing objective: complete the game.** Refill before the Omega region, then finish the Queen, hatchling, ship return and credits. Final route cleanup/integration, older helper-boundary audit, busy-room checks, targeted death/ending coverage, reproducibility and the full suite remain outstanding. This is an intermediate result, not a completed game.

## 2026-12-08 — Tower Zeta, Screw Attack and interrupt timing candidate

- **Playable progress.** The Tower entrance Gamma, roof Gamma and first Zeta are defeated, leaving 10 Metroids. Screw Attack is collected and native-verified with 53 energy and 48 missiles. The central pillar has a count-12 World save. A roof Energy Tank raises capacity to 499, and the fixed refill in bank 9 screen 73 restores 80 missiles. The remaining Tower hunts, Omegas, Queen, hatchling, ship return and credits remain outstanding.
- **Timing diagnosis.** A one-pixel difference at frame 78,754 comes from a 32-clock VBlank entry in the World cartridge versus the native driver's assumed 20 clocks. Annotated native blocks near the deadline preserve SM83 instruction boundaries and conditional extensions. The common path retains compact blocks in IWRAM. Fixed DMA-offset experiments were reverted. [Trace and remaining audit](verification/finish-game/README.md#tower-roof-and-timing-investigation)
- **Focused checks.** A fresh-SRAM replay matches 87,436 frames to the Tower pillar in 89.013 seconds with added failure diagnostics. Using the unmodified replay harness, the next 9,666 frames through the roof Energy Tank match in 9.970 seconds, and a further 9,026 frames through the roof Gamma match in 9.092 seconds. A further 10,454 frames through the first Zeta match in 11.054 seconds, and all 3,400 frames through Screw Attack match in 3.708 seconds. Generated timing annotations were checked against their original charged cycle totals.
- **Still required.** Audit optimized-helper interrupt boundaries and busy-room GBA cycle budgets, clean failed exploration from the recordings, verify SRAM equality and cold reloads, integrate permanent ending assertions, and run the complete suite after the credits route is stable. This is progress toward **complete the game**, not a completed milestone.

## 2026-12-08 — Make the efficiency rules auditable

- **Request.** Apply lasting workflow changes after the user questioned the roughly 2h 20m checkpoint duration.
- **Instructions.** Retained the existing map-first approach, movement limits, snapshot reuse, route cleanup and staged verification. Strengthened [AGENTS.md](AGENTS.md) to require an attempt log, preserve retry counts across controller changes and handoffs, and inspect unsuccessful combat after three failed variants.
- **Evidence and timing.** Added a concrete attempt-log format to the [verification workflow](verification/README.md). Each attempt records a hypothesis, success condition, observed result and next decision. Phase timing must include retries and diagnosis, use measured wall-clock durations, and identify unmeasured time.
- **Reports and handoffs.** Require a concise explanation of the actual obstacle, its resolution or remaining blocker, per-phase measured durations and pending checks. Explain substantial avoidable time and the preventive change; overlapping timings must not be added together.
- **Validation.** Reviewed the instruction and workflow changes for consistency. Documentation only; gameplay inputs and native code are unchanged, so no gameplay suite was run.

## 2026-12-08 — Ending playthrough in progress: 13 Metroids remaining

- **Progress.** From the verified 16-Metroid pillar, an energy supply loop and a cold boot precede the fifth-quake Gamma, the return across both Octroll halls, the next drained passage, and the phase-six Alpha and Gamma. The sixth quake ends with 13 Metroids, 226 energy and 63 missiles. This is an intermediate result toward the active objective, **complete the game**; no new pillar save has yet been made. [Inputs and route facts](verification/finish-game/README.md)
- **Native verification.** The 15,289-frame supply loop matches the World cartridge, all battery bytes and a cold boot (16.410 seconds). The ensuing 63,412-frame expedition matches every playfield pixel and tracked movement, inventory, active enemy, hit and quake state (64.940 seconds). The native cartridge is unchanged. The full regression suite has not been rerun while the ending route is still developing.
- **Geometry correction.** Corrected the exploration map's double-counted OAM offsets: `getTilemapAddress` subtracts the offsets added by collision callers. Map markers now use X+8 and Y+10 standing or Y+22 in Morph Ball. Recorded the lower return passage and the small maze's actual ledges. The combat helper waits through Metroid entrance cutscenes instead of consuming missiles while they cannot be hurt.

**Continuing objective.** Return to phase five and descend below the husk chamber in `$0A:A0–A1` (active lava table `$5594` at count 13); proceed through the Tower, remaining hunts, Queen, hatchling, ship return and credits, followed by the required final verification. [Remaining work](verification/finish-game/README.md#continuing-work)

## 2026-12-08 — Workflow changes for future checkpoints

The fourth-quake checkpoint took about 2h 20m. Route-finding mistakes, long failed movement loops, additional pickup detours and repeated regression runs made the work unnecessarily slow. The user requested lasting changes to the process.

- **Plan from evidence.** Map door scripts, conditional destinations and collision coordinates before exploring unfamiliar branches. Reuse established refills and limit detours to the checkpoint's needs.
- **Bound attempts.** Uncertain movement runs in chunks of at most 600 frames, with a 120-frame limit on lack of objective progress. After three failed variants, inspect the obstacle before trying again.
- **Watch elapsed time.** Keep an attempt log and change the approach after ten minutes on one obstacle without a new confirmed route fact or successful traversal. Short input chunks do not justify unlimited retries.
- **Shorten and stage verification.** Keep failed exploration out of final recordings, revalidate shortened routes with focused native checks, then run the full suite on the stable candidate. Preserve the final World-versus-GBA pixel, state and SRAM proof.
- **Persist the rules.** Root [AGENTS.md](AGENTS.md) makes these instructions available to future sessions. The [verification workflow](verification/README.md) records the map, collision, snapshot and conditional-door lessons, along with per-phase timing requirements. This update changes documentation only; gameplay replays are unnecessary.

## 2026-12-07 — Fourth quake and the 16-Metroid save

- **Hunt and expansions.** The 74,348-frame recording collects the third Energy Tank and a missile expansion outside the Complex, then defeats bank `$0C` spawn `$41` with ten missile hits. The internal count reaches `$24`, the HUD shows 16, and the fourth quake completes. Samus returns to the hunting grounds pillar with 204 energy and 80 of 80 missiles. [World checkpoints](verification/fourth-quake/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes match GBA SRAM. File 1 restores the inventory and the new flags at offsets `$1164`, `$1022` and `$10C1`. A second cold boot after the passage crossing restores the same pillar and inventory. [Save checks](verification/fourth-quake/README.md#cold-boot)
- **Passage comparison.** The same 22,465 input frames cause acid contact before the quake and reach a dry western shaft after reloading the 16-Metroid save. Door `$1A0` branches to `$188` at internal count `$24`, changing the destination from the old shaft to the one 512 pixels west. Both paths use the mid-level lava table, so the verifier checks the destination, acid contact and energy as well as the table. The 960-frame continuation descends to (404, 2724) without acid damage. [Door bytes and endpoints](verification/fourth-quake/README.md#passage-before-and-after-the-quake)
- **Native build.** No gameplay changes were needed. The rebuild reproduces the 831,089-byte cartridge and preceding SHA-256. The focused comparison and full `make -C gba -j4 check` suite passed, including all 120,238 new input frames, the preceding checkpoints and all three timing regressions. [Cartridge fingerprint](verification/fourth-quake/README.md#verified-cartridge)

**Next checkpoint.** Follow the western passage beyond the drained shaft, defeat the next Gamma to reach 15, compare the next quake and verify the saved defeat. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-07 — Husk Gamma and the 17-Metroid save

- **Hunt and return.** The 39,740-frame recording replenishes missiles outside the ruins and energy beneath the cleared Gamma shaft, then climbs to bank `$0B` spawn `$41`. Samus Space Jumps through the husk and defeats the Gamma in ten hits. She returns to the hunting grounds pillar with 133 energy and 30 missiles. [World checkpoints](verification/husk-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes match GBA SRAM. File 1 restores 17 Metroids and the defeat at offset `$1081`. The 16,151-frame revisit crosses the empty fighting platform; the Gamma stays absent and the fight remains inactive. [Reload checks](verification/husk-gamma/README.md#cold-boot)
- **Quake correction.** The World ROM's threshold bytes at `08:7EDE` are `46 42 34 24 23 21 14 13 12 09 01 FF`. This defeat changes the internal count from `$26` to `$25`; the next quake requires `$24`, or 16 on the HUD. The new check asserts zero quake timer and screen shake throughout. This corrects the previous entry's prediction of a quake at 17. [ROM evidence](verification/husk-gamma/README.md#fourth-quake-correction)
- **Native build.** The existing native code handles the route. Rebuilding reproduces the preceding 831,089-byte cartridge and SHA-256. The focused hunt comparison and full `make -C gba -j4 check` suite passed, including the new reload route and all three timing regressions. [Cartridge fingerprint](verification/husk-gamma/README.md#verified-cartridge)

**Next checkpoint.** Reach 16 Metroids, compare the fourth quake and verify the drained passage and cold-boot save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-07 — Refill shaft Gamma and the 18-Metroid save

- **Hunt and refill.** The 16,298-frame route takes the middle passage below the webbed chambers, descends the next shaft and reaches Gamma spawn `$40` in bank `$0C`. Samus lands one downward missile before clearing the plants and reaching the energy refill. It restores her from two to 299 energy; nine more hits finish the Gamma. She returns to the hunting grounds pillar with 199 energy and one missile. [World checkpoints](verification/refill-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes match GBA SRAM. File 1 restores 18 Metroids and the Gamma defeat at offset `$10C0`. The 5,466-frame return waits beyond its spawn; the enemy stays absent and the fight remains inactive. [Reload checks](verification/refill-gamma/README.md#cold-boot)
- **Native build.** The existing cartridge matches all new hunt and cold-boot frames. Rebuilding reproduces the preceding 831,089-byte cartridge and hash. The focused replay and full `make -C gba -j4 check` suite passed, including all three timing regressions. [Cartridge fingerprint](verification/refill-gamma/README.md#verified-cartridge)

**Next checkpoint.** Replenish missiles, defeat the last Gamma in these hunting grounds, compare the fourth quake and verify a 17-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-07 — Webbed Gamma and the 19-Metroid save

- **Hunt and return.** The 10,796-frame route follows the roof tunnel beyond the cleared Alpha, drops through the husk and defeats Gamma spawn `$44` in ten hits. Two bomb jumps lift Samus back through the husk shaft. She saves at the hunting grounds pillar with 10 energy and 27 of 70 missiles. [World checkpoints](verification/webbed-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes match GBA SRAM. File 1 restores 19 Metroids and the Gamma defeat at offset `$1084`. The 4,590-frame return reaches the empty spawn with six energy and 27 missiles. [Reload verification](verification/webbed-gamma/README.md#cold-boot)
- **Renderer.** A web blast during camera scrolling exposed an eight-pixel difference at frame 5,004. Preparing all four block entries before the HBlank wait lets the bottom pair reach video memory before the next row draws. Workspace and empty-directory builds produced the same 831,089-byte cartridge. The focused replay and full `make -C gba -j4 check` suite passed, including all three timing regressions. [Fix and build](verification/webbed-gamma/README.md#rendering-fix)

**Next checkpoint.** Take the middle exit from the shaft below the webbed chambers, defeat the next Gamma and verify an 18-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-07 — Webbed Alpha and the 20-Metroid save

- **Approach and hunt.** The 6,087-frame route bombs through the eastern Gamma passage floor and reaches the webbed chamber through the upper shaft exit. Samus clears the webs, defeats the Alpha in five missile hits and bombs through the same floor on the way back. She saves at the hunting grounds pillar with 94 energy and 55 of 70 missiles. [World checkpoints](verification/webbed-alpha/README.md#world-checkpoints)
- **Cold boot.** The GBA and World save bytes match. File 1 restores 20 Metroids and the Alpha defeat at offset `$1083` alongside both Gamma defeats. The 3,124-frame reload replay passes the empty Alpha spawn. [Reload inputs and checks](verification/webbed-alpha/README.md#cold-boot)

**Next checkpoint.** Take the upper passage beyond the webbed chamber, defeat the next Gamma and verify a 19-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Eastern Gamma and the 21-Metroid save

- **Refill and hunt.** The 10,242-frame replay matched from the hunting grounds pillar through the missile refill outside the ruins, the return through the middle exit, the eastern Gamma's evolution and ten missile hits. Samus lost 10 energy during the fight and saved at the hunting grounds pillar with 122 energy and 60 of 70 missiles. [World checkpoints](verification/eastern-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 restored 21 Metroids, Plasma Beam, both Energy Tanks and both hunting grounds Gamma defeats. The eastern defeat was stored at file 1 offset `$108F`. The 1,111-frame return trip matched, and the eastern Gamma stayed absent. [Reload inputs and checks](verification/eastern-gamma/README.md#cold-boot)

**Next checkpoint.** Reach the upper webbed chamber through the floor of the cleared eastern Gamma passage, defeat the Alpha and verify a 20-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — GBA gameplay frame overruns

- **Renderer.** A replacement OAM transfer now clears the previous line overlays in the same sprite rebuild. Frames without a replacement clean up at the end of VBlank. Word-sized OAM reads and packed row masks reduce the work in a single rebuild. [Sprite renderer](gba/src/video.c)
- **Timing.** The slow Gamma, flame corridor and Autrack updates took about 253,000, 275,000 and 263,000 native cycles respectively in mGBA. All three are below the 280,896-cycle frame budget. The alternate replays are included in the full `check` suite. [Gamma replay](verification/lower-ruins-gamma/README.md#alternate-replay-regression) · [Flame corridor and Autrack replays](verification/spike-shaft-alpha/README.md#alternate-flame-corridor-replay)
- **Build.** `make -C gba -j4 check` passed in libmgba 0.10.5, including the three alternate replays and all previous checkpoints through the 22-Metroid save. The 830,053-byte cartridge has SHA-256 `e5c718392f513ba44872efb57b9ad846eb3af7b92d6572c95ee4ce9777b5f8cb`.

## 2026-12-06 — Western Gamma and the 22-Metroid save

- **Hunt and return.** The 9,295-frame replay matched from the Space Jump pillar through the middle exit to the lower hunting grounds, the western Gamma's evolution and ten missile hits. Samus took no damage during the fight and saved at the hunting grounds pillar with 198 energy and two of 70 missiles. [World checkpoints](verification/western-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 restored 22 Metroids, Plasma Beam, both Energy Tanks and the western Gamma defeat at file 1 offset `$1086`. The 840-frame return trip matched, and the Gamma stayed absent. [Reload inputs and checks](verification/western-gamma/README.md#cold-boot)

**Next checkpoint.** Defeat the Gamma in the eastern branch of the lower hunting grounds and verify a 21-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Spike shaft Alpha and the 23-Metroid save

- **Hunt and pickup.** Samus cleared the spike shaft without taking damage, bombed open the hidden tunnel and defeated the Alpha in five missile hits. The second Energy Tank refilled Samus to 299 energy. All 12,205 route frames matched the World cartridge through the save at the Space Jump pillar. [World checkpoints](verification/spike-shaft-alpha/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 restored 23 Metroids, both Energy Tanks, Plasma Beam, 237 energy and 12 of 70 missiles. All 36 reload frames matched through a Plasma Beam shot. [Reload inputs and checks](verification/spike-shaft-alpha/README.md#cold-boot)
- **Open timing differences.** An alternate flame corridor route showed a playfield mismatch on frame 2,893. The GBA missed gameplay updates on frames 2,894 and 2,896. An alternate Autrack ascent missed an update on frame 11,718. [Flame corridor reproduction](verification/spike-shaft-alpha/README.md#alternate-flame-corridor-replay) · [Autrack ascent reproduction](verification/spike-shaft-alpha/README.md#alternate-autrack-ascent)

**Next checkpoint.** Reach the lower hunting grounds through the middle exit of the approach shaft, defeat the western Gamma and verify a 22-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Plasma Beam and the 24-Metroid save

- **Hunt and pickup.** Samus shot down through the sand, collected an Autoad drop and missile tank, and defeated the next Gamma in ten hits. Five missiles opened the Plasma Beam door. All 8,177 frames matched the World cartridge through the pickup and return to the pillar. [World checkpoints](verification/plasma-beam/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 restored 24 Metroids, Plasma Beam, 24 energy and 12 of 70 missiles. All 36 reload frames matched through a Plasma Beam shot. [Reload inputs and checks](verification/plasma-beam/README.md#cold-boot)

**Next checkpoint.** Climb the spike shaft east of the lower corridor, defeat the Alpha, collect the Energy Tank and verify a 23-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Lower ruins Gamma and the 25-Metroid save

- **Hunt and return.** The 4,109-frame route matched the World cartridge through the Autrack shaft, the Gamma transformation, ten missile hits and the climb back to the Space Jump pillar. Samus saved with 62 energy and seven of 60 missiles. [World checkpoints](verification/lower-ruins-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 restored 25 Metroids, Space Jump and the defeat flag. All 569 frames back into the empty chamber matched. The existing GBA cartridge passed the full replay suite. [Reload inputs and checks](verification/lower-ruins-gamma/README.md#cold-boot)
- **Timing differences at this checkpoint.** An alternate input sequence showed a 60-pixel playfield difference on frame 1,270 and a gameplay delay on frame 1,685. Instruction profiling traced the delay to two sprite rebuilds in one GBA iteration. A one-frame emulator experiment removed the delay and matched the resulting save. [Reproduction and diagnosis](verification/lower-ruins-gamma/README.md#alternate-replay-regression)

**Next checkpoint.** Replenish missiles, defeat the Gamma below the sand, collect the Plasma Beam and verify a 24-Metroid save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Space Jump and the third ruins save

- **Ruins and upgrade.** The 26,360-frame route matched the World cartridge from the 26-Metroid western pillar save. Samus reached the third ruins through the upper shaft exit, uncovered the Space Jump, and chained 14 in-air jumps to the roof before saving inside. [World checkpoints](verification/space-jump/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 reopened with the Space Jump, 26 Metroids, 70 energy and 18 of 60 missiles. All 245 reload frames matched. The renewed in-air jump raised Samus 30 pixels. The existing GBA cartridge passed the full replay suite. [Reload inputs and checks](verification/space-jump/README.md#cold-boot)

**Next checkpoint.** Descend the Autrack shaft, defeat the Gamma in the lower ruins and verify a save with 25 Metroids remaining. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Third quake and the 26-Metroid save

- **Hunt and quake.** A Senjoo supply run brought ammunition to 18. Five hits each defeated the west-wall and roof Alphas. The 11,688-frame hunt matched the World cartridge through the hatch, quake and western pillar save. [World checkpoints](verification/third-quake/README.md#world-checkpoints)
- **Shaft and save.** The same approach reached (1302, 1526) before and after the quake. The pre-quake run lost seven energy to acid. The post-quake run descended the dry shaft and rolled into the next cavern. All 8,192 World battery bytes matched GBA SRAM. File 1 restored 26 Metroids, both defeats, 161 energy and eight of 60 missiles. The existing GBA cartridge passed the full replay suite. [Cold-boot checks](verification/third-quake/README.md#cold-boot)

**Next checkpoint.** Reach the third Chozo ruins, collect the Space Jump, and verify the upgrade after reloading the nearby pillar save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — Second Gamma and the 28-Metroid save

- **Hunt.** Two supply runs brought ammunition to 28. Five hits each defeated the two Alphas, and ten hits defeated the second Gamma after its evolution and lightning attack. The energy refill beyond the sand restored Samus from five to 199 energy. [World checkpoints](verification/second-gamma/README.md#world-checkpoints)
- **Cold boot.** The 31,759-frame route matched the World cartridge through the save at the western pillar. All 8,192 World battery bytes matched GBA SRAM. File 1 restored 28 Metroids, 197 energy, eight of 60 missiles and all three defeat flags. The subsequent 3,298-frame return to the empty Alpha chamber also matched. The existing GBA cartridge passed the full replay suite. [Reload checks](verification/second-gamma/README.md#cold-boot) · [Cartridge fingerprint](verification/second-gamma/README.md#verified-cartridge)

**Next checkpoint.** Defeat the two Alphas above the western ruins, compare the third quake and the drained passage, and verify a save with 26 Metroids remaining. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-06 — First Gamma and the 31-Metroid save

- **Ammunition.** Two Senjoo drops east of the ruins brought the western pillar save from eight missiles to 18. The 6,028-frame supply recording matched the World cartridge. [Supply route](verification/first-gamma/supplies.txt)
- **Fight.** The 10,556-frame hunt matched through the Alpha-to-Gamma evolution, lightning attack, ten missile hits and the trip back to the pillar. Samus retained 13 energy during the fight and saved with seven energy after the climb out. [World checkpoints](verification/first-gamma/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched GBA SRAM. File 1 restored 31 Metroids, the Varia equipment and eight of 60 missiles. All 4,737 frames matched on the return to the empty arena. The existing GBA cartridge passed the full replay suite. [Reload checks](verification/first-gamma/README.md#cold-boot) · [Cartridge fingerprint](verification/first-gamma/README.md#verified-cartridge)

**Next checkpoint.** Defeat the two nearby Alphas and the second Gamma. Reach the energy refill and verify a save with 28 Metroids remaining. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-04 — Underwater missile tank, seventh Alpha and Varia Suit

- **Playthrough.** From the eastern ruins pillar, the underwater tank raised missile capacity from 50 to 60. Five hits defeated the seventh Alpha and five more missiles opened the Varia door. The GBA matched all 16,320 World frames through the suit transformation, damage on the return trip and the western pillar save. [World checkpoints](verification/varia-suit/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched. File 1 restored the Varia Suit and its graphics, 32 Metroids, 13 energy and eight of 60 missiles. All 2,784 subsequent frames matched through a second visit to the empty tank alcove and Alpha chamber. [Reload checks](verification/varia-suit/README.md#cold-boot)
- **Build.** The workspace and clean builds produced byte-identical cartridges and passed the full replay suite in libmgba 0.10.5. The existing native code handled the pickups, fight and reload. [Build fingerprint](verification/varia-suit/README.md#verified-build)

**Next checkpoint.** Reach the first Gamma, compare its evolution and fight, and verify the resulting save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-03 — Sixth Alpha and the second Chozo ruins save

- **Playthrough.** From the 34-Metroid save, Samus carried eight missiles across the drained shaft, crossed the sand corridor and defeated the sixth Alpha in five hits. A Senjoo drop replenished five missiles outside the ruins. All 10,703 frames through the eastern pillar save matched the World cartridge in the compared state and playfield. [World checkpoints](verification/second-ruins/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched. Fresh emulator instances restored file 1 with 33 Metroids, 30 energy and eight of 50 missiles. During the 1,496-frame return, Samus crossed the Alpha's chamber and waited at the position where it had been active before the fight. Its saved flag persisted and the enemy stayed defeated. [Cold-boot replay](verification/second-ruins/README.md#cold-boot-and-return-to-the-chamber)
- **Build.** The workspace and clean builds produced byte-identical cartridges and passed the full replay suite in libmgba 0.10.5. The existing native code handled the new route. [Build fingerprint](verification/second-ruins/README.md#verified-build)

**Next checkpoint.** Take the underwater route to the next Alpha and the Varia Suit, then verify both on reloading file 1. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-01 — Fifth Alpha, second quake and drained cavern

- **Playthrough.** From the second Alpha save, three five-hit fights brought the HUD from 37 to 34. The quake, the descent into the next cavern and the return to the first pillar matched the World cartridge across 28,680 additional frames. [World checkpoints](verification/second-quake/README.md#world-checkpoints)
- **Cold boot.** All 8,192 World battery bytes matched. File 1 restored the three defeats, 40 energy and 11 of 50 missiles. All 4,116 subsequent frames matched through a second crossing. At (2755, 189), the earlier save registered acid contact. The new save let Samus drop to (2755, 228) with her energy intact. [Cold-boot comparison](verification/second-quake/README.md#cold-boot-and-acid-comparison)
- **Renderer and open issue.** Traced block writes during HBlank and a sprite transfer overlapping the first visible line. The hunt now reproduces every playfield pixel. An alternate route that ends in death still diverges during the death sequence. [Display timing](verification/second-quake/README.md#display-timing) · [Death reproduction](verification/second-quake/README.md#open-death-sequence-difference)
- **Build.** Two builds produced the same 829,317-byte GBA cartridge. Both passed the full replay suite in libmgba 0.10.5. Physical hardware testing is pending. [Build fingerprint](verification/second-quake/README.md#verified-build)

**Next checkpoint.** Defeat the sixth Alpha, reach the second Chozo ruins and verify the save with 33 Metroids remaining. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-01 — Ice Beam, Spider Ball and second Alpha

- **Playthrough.** From the ruins save, Samus collected two missile tanks, the Ice Beam and the Spider Ball. She froze a Chute Leech, climbed from the shell ledge to the upper door, defeated the second Alpha in five missile hits, and returned to the pillar. All 21,579 additional frames matched the World cartridge in the compared game state and every playfield pixel. [World checkpoints](verification/second-alpha/README.md#world-checkpoints)
- **Save.** All 8,192 World battery bytes matched. Fresh emulator instances restored file 1 with 37 Metroids displayed, 110 energy, one Energy Tank, 11 of 50 missiles, Bombs, Ice Beam and Spider Ball. The defeated Alpha's spawn flag persisted. The next 133 frames matched through an ice shot and a roll down the side of the pillar. [Cold-boot replay](verification/second-alpha/README.md#cold-boot)
- **Display.** A late sprite transfer affected four pixels on the first scanline. A changing background tile exposed nine pixels of Samus during an Ice Beam shot. The GBA renderer now reproduces both frames. [Renderer changes](verification/second-alpha/README.md#renderer-changes)
- **Build.** The workspace and clean builds produced identical cartridges and passed the full replay suite in libmgba 0.10.5. Physical GBA testing remains open. [Build fingerprint](verification/second-alpha/README.md#verified-build)

**Next checkpoint.** Defeat the next three Alphas, verify the quake at 34 Metroids displayed, and cross the passage it drains. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-01 — Bombs, first Energy Tank and the ruins save

- **Playthrough.** From the first Alpha save, the GBA matched the World ROM through the ruins missile door, Bombs, two tunnel blasts and the first Energy Tank. The tank increased capacity from 99 to 199. The tunnel block reappeared before the return trip, requiring a second bomb. All 13,243 additional frames matched in the tracked state and every playfield pixel. [World checkpoints](verification/first-ruins/README.md#world-checkpoints)
- **Save.** After comparing all 8,192 World battery bytes, fresh emulator instances restored file 1 on top of the ruins pillar. Both had Bombs, one tank, 184 current energy, one of 30 missiles, and 38 Metroids displayed. All 189 subsequent frames matched, including a bomb detonation and its lift. [Cold-boot replay](verification/first-ruins/README.md#cold-boot-and-saved-equipment)
- **Port and build.** Preserved unfinished gameplay updates across VBlank, accounted for LCD restart timing in the divider, and corrected the draw order where Samus and a projectile overlap at the ruins missile door. Two builds produced the same 827,377-byte cartridge and passed the full replay suite in libmgba 0.10.5. Physical GBA verification is pending. [Porting notes](verification/first-ruins/README.md#porting-notes) · [Build fingerprint](verification/first-ruins/README.md#verified-build)

**Next checkpoint.** Collect the Ice Beam and Spider Ball, climb to the second Alpha, defeat it, and verify the resulting save. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-01 — First Alpha hunt and cold-boot save

- **Fight and progression.** Recorded a fresh-file route that takes ordinary enemy damage, defeats the first Alpha in five missile hits, collects energy and ammo, and reaches the passage drained by the quake. A second route reaches the same passage before the fight and touches acid. The displayed count changes from 39 to 38. [World checkpoints and recordings](verification/first-hunt/README.md#world-checkpoints)
- **Display and timing.** All 13,648 main-route frames match the World ROM in the recorded state and every playfield pixel. Matching drops required sampling the divider on the SM83 read cycle. Matching the fight and save message required enforcing the ten-sprite scanline limit. The earlier jump and passage replays still pass. [Verification result](verification/first-hunt/README.md#verification-result)
- **Audio and saves.** Connected the original sequencer to the four GBA sound channels and the file routines to cartridge SRAM. All 8,192 World save bytes match. After a cold boot, file 1 restores 3 energy, 26 missiles and 38 Metroids displayed. The 710-frame trip back through the drained passage matches the original. Sound cues and sample output were checked in libmgba 0.10.5. Physical hardware verification is pending. [Cold-boot procedure](verification/first-hunt/README.md#cold-boot)

**Next checkpoint.** Reach the first Chozo ruins, acquire Bombs, open the tunnel to the first Energy Tank and verify that both upgrades survive a cold boot. [Roadmap milestone 5](ROADMAP.md#5-finish-the-game)

## 2026-12-01 — Native ship-to-passage round trip

- **GBA build.** Built a native ARM7TDMI cartridge with LLVM 23.1.5 and the verified RGBDS 1.0.4 reference. A second build in an empty build directory reproduced all 723,320 bytes and passed the replay. The GBA displays the original playfield at (40, 8) and reads its hardware keypad. [Build and controls](README.md#play-through-the-first-chozo-ruins)
- **Replay.** In libmgba 0.10.5, all 22 standing-jump samples and 2,708 ship-to-cave round-trip samples match the World ROM in the recorded state and every playfield pixel. The route fires twice and ends standing at the ship at (1608, 2004). Releasing the controls at each door confirmed that input resumes on World frames 1045 and 2804. [Replay instructions and checkpoints](verification/passage/README.md)
- **Timing.** Preserved the original enemy-update scanline deadline and the immediate sprite DMA requested by the door script at `00:239C`. The latter accounts for one frame of Samus’s pose at each door. [Implementation notes](verification/passage/README.md#implementation-notes)

**Next checkpoint.** Record the first Alpha hunt on the World ROM, including missile use, the counter after defeat, the quake, the changed passage and the state restored after a cold boot. Use that route to develop combat, audio and save persistence on GBA. [Roadmap milestone 4](ROADMAP.md#4-complete-the-first-hunt-and-save-cycle)

## 2026-12-01 — Game Boy reference checkpoint complete

- **Rebuild.** Rebuilt M2RoS revision `031aea3` with Python 3.13.5 and RGBDS 1.0.4. A byte comparison with the World ROM passed for all 262,144 bytes. A second build from a clean source tree reproduced the ROM and symbol file. The project uses this verified RGBDS version. [Build instructions and hashes](verification/standing-jump/README.md#rebuild-the-reference)
- **Jump.** Recorded a fresh-file jump at the landing site with libmgba 0.10.5. Up first changed Samus’s pose on frame 510. A on frame 511 initiated a 10-pixel rise, with X fixed throughout. She returned to her starting height and standing pose on frame 529. Replay from the saved starting state and a separate run on the rebuilt ROM matched every sampled row. [Trace](verification/standing-jump/expected.csv) · [Replay instructions](verification/standing-jump/README.md#replay-the-jump)

**Next checkpoint.** Select the native GBA toolchain and boot the landing site with the background and Samus aligned to the original view. [Roadmap milestone 2](ROADMAP.md#2-boot-a-native-gba-landing-site)

## 2026-12-01 — Workspace and reference baseline

- **Workspace.** Set aside `gba/src/` for the native port and moved the two upstream checkouts under `references/`, preserving their histories. Starting revisions are `031aea3` for M2RoS and `5a6396e` for Redux.
- **ROM verification.** The supplied World ROM has MD5 `9639948ad274fa15281f549e5f9c4d87`, matching the value documented by M2RoS. Both checkouts’ ROM links resolve to that file.
- **Porting decision.** Use observed behavior in the World ROM to resolve uncertainties in M2RoS. The faithful port comes first. Redux provides examples for the later quality-of-life pass.
- **Research and planning.** Documented tools for tracing the Game Boy original, inspecting assembly, building for GBA, and comparing gameplay frame by frame. Defined seven milestones with completion checks. [Tool notes](README.md#porting-tools-and-guides) · [Roadmap](ROADMAP.md)

**Next checkpoint.** Rebuild M2RoS, compare the output byte for byte with the World ROM, and retain the symbol file. Then capture and replay a standing jump at the landing site, recording input, position, and pose through landing. The rebuild, trace, and first GBA build are pending.
