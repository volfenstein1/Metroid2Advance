# Metroid II for Game Boy Advance

![Metroid II Advance widescreen title screen](verification/redux/wide-title.png)

Metroid II Advance is a native Game Boy Advance port of *Metroid II: Return of Samus*. The original World cartridge is the reference for movement, combat, room layouts, and saves. The project includes a faithful monochrome edition, a Redux color edition, and a 240×160 widescreen edition with a detailed exploration map, switchable beams, and animated cave scenery.

The native GBA port is playable from a fresh file through the Queen, the hatchling escort, and the credits. Open [the verified GBA ROM](gba/build/metroid2.gba) in a GBA emulator to play. The recorded playthrough finished in **2:48** game time. [Release verification](verification/finish-game/README.md)

## Small touches in the widescreen remaster

### Scenery and save platforms

The title screen above tucks a small *Advance* beside the red II. At the landing site, grass sways beside the gunship while the distant stars scroll more slowly than the foreground. Underground, vines sway at nine locations. At seven overhangs, a drop occasionally falls and splashes on the ledge below.

| Surface grass | Hanging vines |
| --- | --- |
| ![Grass swaying beside the gunship, with a magnified view of the blades](verification/redux/ambient-previews/01-surface-grass.gif) | ![A hanging vine shifting between two poses](verification/redux/ambient-previews/02-hanging-vines.gif) |
| **Cave drips** | **Laboratory pipes** |
| ![A drop falling from an overhang and splashing on the ledge](verification/redux/ambient-previews/05-cave-drip.gif) | ![A faint highlight crossing the curved red end of a laboratory pipe](verification/redux/ambient-previews/06-laboratory-lights.gif) |

Each liquid shore has one bubble pattern. Some bubbles swell and pop at the surface. Others rise from below and leave a ripple.

| Surface pop | Rising bubble |
| --- | --- |
| ![A bubble swelling and bursting at the lava surface](verification/redux/ambient-previews/03-lava-surface.gif) | ![A submerged bubble rising to the shoreline and spreading into a ripple](verification/redux/ambient-previews/04-acid-bubbles.gif) |

At a save platform, a mint-colored ring rises from Samus’s boots as her energy and missiles refill. The two pillar lights hold steady for a moment, then resume their slow pulse.

| Samus recharging | Pillar lights after a save |
| --- | --- |
| ![A recharge ring climbing from Samus’s boots as the HUD refills](verification/redux/save-recharge.gif) | ![The two front windows of the save pillar settling after recharge](verification/redux/ambient-previews/08-save-platform.gif) |

### Exploration map

Press **Start** to open the room map. It draws the contours of the rooms Samus has explored and marks her position, discovered items, and defeated Metroids. A green **S** marks a save platform. Press **A** to switch to the sector overview for a wider view of your route. Both views show the file’s play time and its Energy Tank and Missile Tank totals.

![Room map in sector six with the Tower save platform selected and tank totals above the legend](verification/redux/save-platform-map.png)

### Suit Status

Press **B** from either map to see Samus’s suit, collected upgrades, current energy, and missiles. Use **Up / Down** to browse the beam list and **A** to equip a collected beam. In the screenshot, the cyan cursor highlights the locked Spazer while the gold check beside Plasma shows which beam Samus will fire.

![Suit Status showing the Varia Suit, four collected upgrades, and Plasma equipped while Spazer is highlighted](verification/redux/suit-status.png)

## Git checkout

The repository tracks the port source, verification routes, reference screenshots, and release checksums. To recreate the local reference directories from a fresh clone, run these commands from the repository root.

```sh
git clone https://github.com/metroidret/M2RoS references/M2RoS
git -C references/M2RoS checkout --detach 031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810
git clone https://github.com/ShadowOne333/Metroid2-Redux references/Metroid2-Redux
git -C references/Metroid2-Redux checkout --detach 893d095a5f68c4b34277c8f5cdcad4c618567e14
```

The optional map reference is [Metroid2-Redux-Map at the revision used here](https://github.com/Unkn0wnSignal/Metroid2-Redux-Map/tree/f7bec873af3b511f849334bbe22a757e742c71d8). Supply your own World cartridge image under `roms/`. The ROM download links in this README point to local build outputs and release artifacts.

## Redux color edition

Open [the Redux-color GBA ROM](gba/build/metroid2-redux.gba) for the original game with the local Metroid II Redux palettes. The separate [Build 48 cartridge](releases/build-48/metroid2.gba) is the monochrome release. [Title screen](verification/redux/title.png) · [Landing site](verification/redux/ship.png)

Build with `make -C gba -j4 redux`. This target also requires the local Redux source and RGBDS’s `rgbgfx`. Run `make -C gba check-redux` to replay the first passage, compare gameplay state against the World cartridge, and verify surface and cave colors in GBA palette RAM.

The importer reads the RGB555 color banks, area assignments from door scripts, and background and sprite color IDs from the [Redux artwork and tables](references/Metroid2-Redux/SRC/colors.asm). It applies these to the original port’s tile art. Where an original background tile has several Redux assignments, the renderer uses its most frequent assignment within the tileset. Loading a save in a shared tileset can require inferring the palette from nearby entrances.

## Wide-screen HUD prototype

[Play the 240×160 Redux prototype](gba/build/metroid2-wide.gba) or [watch the surface replay](verification/redux/wide-surface.gif). The [title starfield](verification/redux/wide-title.png) fills the 240×160 display. Parallax uses each room’s existing vegetation, cave-wall details, masonry or laboratory tiles in their authored layout. Vegetation and nearby details scroll horizontally at half camera speed. The Redux title stars and recessed wall patterns scroll at quarter speed. Both layers follow the terrain vertically. Inside the lava shoreline, the original bright flecks move independently of the darker liquid. Fading doors keep each room’s layers and palette together through the fade.

![Surface and lava scenes showing foreground and background layers scrolling at different speeds](verification/redux/parallax-depths.gif)

Scrolling rooms use the full 160-pixel screen height at the original pixel scale. At a floor or ceiling, the display camera shifts to keep the room in view. Energy, reserve tanks and missiles appear at upper left, with the remaining Metroids at upper right. A solid missile icon means missiles are selected. Save and pickup text still use the original temporary message row. Authored room boundaries clip the scenery. During scrolling doors, the camera follows the passage across both rooms at widescreen scale. The Queen encounter uses its original framing.

| Widescreen HUD at the landing site | Camera following a door crossing |
| --- | --- |
| ![Samus beside the gunship with energy, missiles, and the Metroid count in the upper corners](verification/redux/wide-ship.png) | ![The widescreen camera tracking Samus between rooms](verification/redux/wide-doors.gif) |

All six energy tanks raise Samus’s capacity, giving her up to 699 energy. Loading an older save that already records all six pickups restores the sixth tank and preserves her current energy.

In the widescreen build, hold **L** to aim diagonally up. Hold **L + Down** to aim diagonally down. **B** fires the selected beam or missile. Samus can run or jump while aiming, and holding Down with L keeps a standing Samus on her feet. Release L to return to the original aiming controls.

![In-game poses for diagonal aiming with the beam and missile cannon](verification/redux/diagonal-aim.png)

Hold **R** to equip missiles and press **B** to fire. Release **R** to restore the beam you were using. **Select** still switches weapons, and **L + R + B** fires a diagonal missile.

Press **Start** to open the room map or resume play, including during the Queen fight. The header shows the file’s in-game hours and minutes. Both map views show collected energy tanks and missile tanks across SR388. At a save pillar, press **Start** to refill energy and missiles and save your game. A ring of light rises around Samus as the HUD fills. The local map draws explored rooms at one pixel per 16×16 World block. Copper shows open space, charcoal shows solid ground, pale stone picks out partially solid edges, and a cream square marks Samus. Item symbols use their positions inside each room. A green **S** marks save platforms on both maps once you explore their screens. The sector overview shows one block per explored screen, with gaps between connected screens. Use the **D-pad** to scan, **A** to switch views, and **L / R** to browse the seven sectors. Older survey saves keep their explored screens and recorded doors. Revisiting an outlined room fills in its terrain. [Tower save platform on the room map](verification/redux/save-platform-map.png)

From either pause map, press **B** for Suit Status. **Up / Down** highlights a beam and **A** equips it. **B** returns to the map and **Start** resumes play. The Upgrades list names each piece of gear you have collected. Both map views show your Energy Tank and Missile Tank totals. Current energy and ammunition appear at the top. Each save keeps its collected beams. Older widescreen files recover their equipped beam and any beam pickups recorded on their survey. [Suit status screen](verification/redux/suit-status.png)

The wide edition gives the gunship copper plating and cool engine glass, and uses slate-blue stone in the first cave. Both color editions use the original silhouettes for Samus’s movement frames and apply Redux colors by pose. The cannon keeps its barrel through beam and missile swaps. In the wide edition, damage briefly warms the colors of Samus and enemies, preserving their shading and the original flash timing. Frozen enemies use the Ice Beam palette. The floating counter uses the original two-frame Metroid icon. [Samus motion comparison](verification/redux/samus-motion-study.png)

![Color comparison showing the gunship, cave stone, and Samus’s suit](verification/redux/color-comparison.png)

Build with `make -C gba -j4 wide` and replay the first passage with `make -C gba -j4 check-wide`. During ordinary gameplay, enemies enter through the expanded margins. Beams and missiles can travel to the GBA screen edges and collide with enemies or terrain along the way. [Landing site](verification/redux/wide-ship.png) · [First cave](verification/redux/wide-cave.png) · [Spider Ball ceiling](verification/redux/wide-ceiling.png) · [Queen chamber](verification/redux/wide-queen.png)

## Play through the first Chozo ruins

Start a fresh file at the ship, defeat the first Alpha Metroid, and cross the passage drained by the quake. In the first Chozo ruins, open the missile door to collect Bombs. Use a bomb in the narrow tunnel above the gun turret to reach the first Energy Tank. Jump onto the ruins save pillar and press Start when the prompt appears. Reopening file 1 restores the upgrades. [Playthrough checkpoints](verification/first-ruins/README.md)

From the ruins save, the missile tank beneath the Bombs statue supplies enough shots to open the Ice Beam door at the foot of the eastern shaft. The Spider Ball is beyond the shell outside the ruins. Once equipped, press Down in Morph Ball form, then hold a direction to follow walls and ceilings. Climb the ledge above the shell, defeat the second Alpha and return to the pillar to save with 37 Metroids remaining. [Ice Beam, Spider Ball and second Alpha](verification/second-alpha/README.md)

To reach the next three Alphas, take the lower exit from the fork west of the ruins. The wall tunnel hides an energy refill. The Gulluggs in the sand drop missiles. Each Alpha takes five hits. When the HUD reaches 34, return to the large cavern, descend through the opening at its base and enter the next cavern. The recorded route returns to the first pillar to save. [Second quake and drained cavern](verification/second-quake/README.md)

## Reach the second Chozo ruins

From the 34-Metroid save, keep five missiles for the Alpha beyond the drained shaft. Follow the descending passage to the right, jump around the shelf above the acid, then roll left through the narrow tunnel. Climb the west wall of the next shaft with Spider Ball and jump across the floating Septoggs. Defeat the Alpha, continue left into the ruins and press Start on the first pillar inside. File 1 reopens there with 33 Metroids. [Sixth Alpha and second ruins save](verification/second-ruins/README.md)

From that eastern pillar, go west past the floor turret and the other save pillar. Drop through the broken bridge and take the submerged passage to the right. Use Spider Ball on the right wall of the shaft to reach the missile tank. Drop through the staggered gaps, defeat the Alpha and climb the pipe beyond it. Five missiles open the door to an empty Chozo statue. Bomb the floor near the door, follow the low passage to the left and bomb through the pile of orbs. Shoot down at the orb between the two solid blocks to reveal the Varia Suit. The return route saves at the western pillar with 32 Metroids remaining. [Varia Suit route and reload](verification/varia-suit/README.md)

## Defeat the first Gamma

Carry at least ten missiles from the western pillar. The recorded supply run collects two five-missile drops from the Senjoos outside the east entrance. Leave through the west door, cross the broken bridge and use Spider Ball to reach the entrance on the west wall. Descend the shaft and take the lower right exit, then follow the ceiling of the next passage over the acid pools. The Alpha at the far end evolves into a Gamma and takes ten missile hits. Return through the upper shaft exit and save at the western pillar with 31 Metroids displayed. [First Gamma route and reload](verification/first-gamma/README.md)

From that save, take 20 or more missiles into the lower nesting grounds. Turn left at the fork to reach the first Alpha. At the next shaft, cross the east sand passage for the other Alpha, then return to the shaft and take the west sand passage to the second Gamma. Continue west to the energy refill before climbing back to the western pillar. File 1 reopens with 28 Metroids remaining. [Second Gamma route and reload](verification/second-gamma/README.md)

From the 28-Metroid save, take at least ten missiles up the west wall. Defeat the Alpha above the wall, drop onto the ruins roof and bomb the boulder to enter the second Alpha chamber. After the hatch and fight, wait for the third quake and return to the western pillar to save with 26 Metroids. From that save, leave the ruins to the east, descend the drained shaft and roll left through the tunnel at the bottom into the next cavern. [Third quake, save and crossing](verification/third-quake/README.md)

## Collect the Space Jump

Beyond the drained shaft, take the lower east passage, cross the narrow tunnels and climb to the upper exit of the long shaft. At the third ruins, climb the west wall, shoot down through the sand and take the passage left to the Chozo statue. Break its orb to collect the Space Jump. On the way out, press A during the descent of a spin jump to rise again. Use repeated jumps to get above the roof and drop through the opening on the east side. Save at the pillar below the sand. [Space Jump route and reload](verification/space-jump/README.md)

From the Space Jump pillar, descend the Autrack shaft and take the right passage into the Gamma chamber. The Gamma takes ten missile hits. Use Space Jump and the floating blocks to get back into range, then climb out and save at the pillar with 25 Metroids remaining. [Lower ruins Gamma route and reload](verification/lower-ruins-gamma/README.md)

Shoot through the sand at the bottom of that chamber to reach the lower corridor. Replenish missiles, defeat the Gamma to the west and spend five missiles to open the Plasma Beam room. Bring the beam back to the pillar and save with 24 Metroids remaining. [Plasma Beam route and reload](verification/plasma-beam/README.md)

Take the east exit from the lower corridor and Space Jump up the spike shaft. Use Spider Ball and a bomb to open the hidden tunnel beyond the flame corridor. Defeat the Alpha, collect the Energy Tank and return to the pillar with 23 Metroids remaining. [Spike shaft Alpha route and reload](verification/spike-shaft-alpha/README.md)

From the 23-Metroid save, climb out through the ruins roof and take the middle exit from the approach shaft to reach the lower hunting grounds. Take the first west exit from the next shaft and defeat the Gamma with ten missiles. Return to the hunting grounds pillar and save with 22 Metroids remaining. [Western Gamma route and reload](verification/western-gamma/README.md)

From the hunting grounds pillar, the recorded route tops up missiles at the refill under the sand outside the ruins. Return through the middle exit, descend below the cleared west passage and use Spider Ball to reach the east passage. Defeat the Gamma and return to the pillar to save with 21 Metroids remaining. [Eastern Gamma route and reload](verification/eastern-gamma/README.md)

Return to the cleared eastern Gamma chamber and bomb the floor near its entrance. Follow the passage right and Space Jump to the upper exit of the next shaft. Shoot through the webs with Plasma Beam and defeat the Alpha with five missiles. Bomb the floor from below on the return trip, then save at the hunting grounds pillar with 20 Metroids remaining. [Webbed Alpha route and reload](verification/webbed-alpha/README.md)

Take the upper tunnel beyond the cleared webbed Alpha and drop through the husk in the next room to reach another Gamma. After the fight, climb beneath the husk with Spider Ball and use two bomb jumps to get back above it. Return to the hunting grounds pillar and save with 19 Metroids remaining. [Webbed Gamma route and reload](verification/webbed-gamma/README.md)

Take the middle passage from the shaft below the webbed chambers, cross the corridor and descend the next shaft. The lower west passage leads to another Gamma. A downward missile can stun it while you drop toward the energy refill. Clear the plants with Plasma Beam and bombs, and use Spider Ball in the narrow refill well. Return to the pillar after the fight and save with 18 Metroids remaining. [Refill shaft Gamma route and reload](verification/refill-gamma/README.md)

Replenish missiles outside the ruins and energy beneath the cleared Gamma shaft. Climb the next western shaft and take its upper west exit. Align under the husk and Space Jump through its center to reach the next Gamma. Defeat it in ten hits and return to the hunting grounds pillar to save with 17 Metroids. The fourth quake requires one more defeat. [Husk Gamma route and reload](verification/husk-gamma/README.md)

From the 17-Metroid save, refill missiles, cross the roof and descend the east exterior wall. Collect the third Energy Tank and the missile expansion, then reach the remaining Gamma in the upper exterior shaft. Defeat it to trigger the fourth quake and return to the pillar with 16 Metroids. The reloaded save restores 204 energy and 80 missiles. Backtrack through the winding tunnels to the older cavern; the quake opens the dry western shaft below the husk. [Fourth quake and passage comparison](verification/fourth-quake/README.md)

## Reach the ending

From the 16-Metroid pillar, replenish energy before entering the newly drained passages. The Tower route collects Screw Attack and a fourth Energy Tank. After the last Alpha and four Omegas, take Ice Beam and missiles into the final nest. Freeze the eight larvae, defeat the Queen, and follow the hatchling back to the surface. Drop through the hatch on top of Samus’ ship to start the credits. The recorded ending shows **2:48**. [Ending route and verification](verification/finish-game/README.md) · [Area and upgrade checklist](verification/finish-game/area-checklist.md)

## Build and controls

Press Start at the title to load the selected file. Use the D-pad to move or aim, A to jump, B to fire and Select to toggle missiles. From standing, tap Down twice to enter Morph Ball form. Press B to lay a bomb once equipped.

Build and run from the project root after [rebuilding the Game Boy reference](verification/standing-jump/README.md#rebuild-the-reference).

```sh
make -C gba -j4
mgba-qt gba/build/metroid2.gba
```

The build uses GNU Make 4.3 or later, RGBDS 1.0.4, Python 3.11 or later for the native build scripts, and Clang, LLD and llvm-objcopy with ARM7TDMI support. LLVM 23.1.5 was used for the verified cartridge. With a host C compiler and mGBA 0.10.5 development files installed, `make -C gba -j4 CORRECT_SCX=1 check` runs the fresh-file route through the credits, save and continue paths, four ending variations, and timing regressions. The option enables the tested SCX scanline correction on the reference Game Boy core during the ending replay. The native cartridge runs directly in a GBA emulator. [Verification setup](verification/tools/README.md#reference-scx-timing-diagnostic)

## Workspace

| Path | Purpose |
| --- | --- |
| [gba/src/](gba/src/) | Native frame driver, display, input, sound and cartridge save code. The [build tools](gba/tools/) translate M2RoS gameplay routines and extract the indexed cartridge data. |
| [references/M2RoS/](references/M2RoS/readme.md) | Disassembly of the original Game Boy game. Use it to trace behavior and interpret the ROM data. |
| [references/Metroid2-Redux/](references/Metroid2-Redux/README.md) | Game Boy Color hack with palette work and gameplay changes. Use it to evaluate individual remaster ideas after the port. |
| `roms/` | Local cartridge image used for comparison and asset extraction. |

For the first room, start with the [M2RoS ROM tour](references/M2RoS/docs/ROM%20Tour.md) to locate the relevant banks. The [assembly entry point](references/M2RoS/SRC/game.asm) shows how the code, memory definitions, and map banks fit together.

## Reference inputs

For new checkpoints, follow the [verification workflow](verification/README.md): map transitions and collision geometry first, bound exploration attempts, shorten successful recordings, and use focused checks before the final full suite. Future agents also read these requirements in [AGENTS.md](AGENTS.md).

Use the original World ROM as the authority on gameplay. A byte-identical rebuild verifies the assembled bytes. Labels, comments, and inferred data formats in M2RoS can still need revision. When an interpretation is in doubt, check the relevant ROM bytes or trace the behavior in-game and record the evidence alongside the correction.

The supplied checkouts retain their Git history. Their starting revisions are [metroidret/M2RoS at `031aea3`](https://github.com/metroidret/M2RoS/commit/031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810) and [ShadowOne333/Metroid2-Redux at `5a6396e`](https://github.com/ShadowOne333/Metroid2-Redux/commit/5a6396eafe4deeaf4f703b7c306f09fe99c5514a).

The workspace holds one copy of `Metroid II - Return of Samus (World).gb`. Its MD5 is `9639948ad274fa15281f549e5f9c4d87`, the value M2RoS specifies for a byte-identical rebuild. To verify the local input from the workspace root, run

```sh
md5sum 'roms/Metroid II - Return of Samus (World).gb'
```

Relative symlinks expose this image at `references/M2RoS/Metroid2.gb` for the upstream extractor and at `references/Metroid2-Redux/rom/Metroid II - Return of Samus (World).gb` for the Redux patch builder. Run each project's tools from its own checkout.

## Porting tools and guides

| Question | Resource |
| --- | --- |
| Which routine changes Samus's pose? | Set a write watchpoint on `$D020` (`samusPose`) and perform the move in the original game. The debugger can show the caller and active ROM bank. [SameBoy debugger manual](https://sameboy.github.io/debugger/) |
| How does a difficult assembly routine branch? | Inspect its control flow and C-like pseudocode. Check inferred register arguments, carry arithmetic, and indirect jumps against M2RoS. [Ghidra SM83 extension](https://github.com/minorum/ghidra-sm83) |
| Could part of the ROM be translated automatically? | This experimental recompiler emits C and supplies an SDL2 runtime. Its desktop output could help investigate individual routines. Running that code on GBA hardware would require platform work. [GB Recompiled](https://github.com/arcanite24/gb-recompiled) |
| How do we build and draw the first GBA room? | The official example template builds a native GBA program. Tonc explains how to place tiles and map entries in VRAM and scroll the background. [devkitPro template](https://github.com/devkitPro/gba-examples/tree/master/template) · [Tonc on tiled backgrounds](https://gbadev.net/tonc/regbg.html) |
| Does the port reproduce a jump? | Replay the same button sequence from the same gameplay state and log Samus's position and pose at each frame. mGBA exposes these inputs and memory reads to Lua. The Super Metroid reconstruction is a worked example of comparing two implementations frame by frame. [mGBA scripting API](https://mgba.io/docs/scripting.html) · [snesrev/sm](https://github.com/snesrev/sm) |
