# Metroid II Advance

![Metroid II Advance widescreen title screen](verification/redux/wide-title.png)

*Metroid II Advance* brings Samus’s expedition through SR388 to the Game Boy Advance. The Advance version uses the World cartridge as its reference for movement, combat, and room layouts. Its 240×160 display gives you a wider view of each cavern, with color scenery, diagonal aiming, an exploration map, and a Suit Status screen for switching beams.

## New in v1.2.0

Pan the blue-on-black room map with the D-pad, press **Select** to switch map styles, or open **Suit Status** with **B**. A yellow check marks your equipped beam. During play, the four-column minimap shows more of the route ahead, and Spider Ball moves faster along walls and ceilings.

| Room map at the Tower save platform | Suit Status with Plasma equipped |
| --- | --- |
| ![Blue room contours and a green save marker below the tank counts](verification/redux/save-platform-map.png) | ![Samus in Varia armor beside the beam list and its yellow equipment check](verification/redux/suit-status.png) |

Three new add-ons let you change the opening, movement, and weapons independently. **Gunship Arrival** lands Samus on SR388 and raises her through the hatch. **Heavy Physics** gives jumps and walk-offs the same faster descent. **Projectile Effects** gives each weapon its own trail, from the Power Beam’s two amber echoes to a crystal that blooms when Ice hits an enemy.

| Gunship Arrival on a fresh file | Power Beam with Projectile Effects off and on |
| --- | --- |
| ![The gunship descends and Samus rises through its hatch](verification/redux/gunship-arrival.gif) | ![The same shot with and without two small amber afterimages](verification/redux/projectile-previews/power.gif) |

## Build your copy from the World ROM

1. Download [the Advance v1.2.0 patch](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.0/Metroid-II-Advance-v1.2.0.bps).
2. Open [Rom Patcher JS](https://www.marcrobledo.com/RomPatcher.js/). For **ROM file**, choose your unmodified Game Boy copy of *Metroid II: Return of Samus (World)*. It should be 262,144 bytes and the displayed MD5 should be `9639948ad274fa15281f549e5f9c4d87`.
3. For **Patch file**, choose the downloaded `.bps` and click **Apply patch**. Save the result as **Metroid II Advance.gba**. If the patcher uses a `.gb` extension, rename it to `.gba`.
4. Open **Metroid II Advance.gba** in a Game Boy Advance emulator such as mGBA.

For an offline build, put the patch and your World ROM in the same folder and run Floating IPS there:

```sh
flips --apply Metroid-II-Advance-v1.2.0.bps "Metroid II - Return of Samus (World).gb" "Metroid II Advance.gba"
```

The v1.2.0 output is 2,110,676 bytes. Its SHA-256 is `041527bc0577f7f4c80702f4c2197eed293c83f3b138e09ed21a62e37f988bb0`. [Release notes](https://github.com/volfenstein1/Metroid2Advance/releases/tag/v1.2.0)

## Optional patches

Apply any combination of these v1.2.0 IPS files to the GBA you built above. To combine add-ons, use the output of each patch as the input for the next. All five work together in any order.

| Add-on | What changes |
| --- | --- |
| [Gunship Arrival](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.0/Metroid-II-Advance-v1.2.0-Gunship-arrival.ips) | Play the landing and hatch lift when starting a fresh file. Continuing a save takes you directly to the save point. |
| [Heavy Physics](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.0/Metroid-II-Advance-v1.2.0-Heavy-physics.ips) | Keep full jump height with a shorter hang at the apex. Samus accelerates the same way after a jump or a walk off a ledge. |
| [Projectile Effects](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.0/Metroid-II-Advance-v1.2.0-Projectile-effects.ips) | Add trails to all five beams and missiles, plus a crystal on Ice Beam enemy hits. |
| [Ledge Hang](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.0/Metroid-II-Advance-v1.2.0-Ledge-hang.ips) | Catch an edge, pull up, drop, or jump away. The pull-up uses a shorter animation with redrawn arm and cannon sprites. |
| [Slower Low-Health Beep](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.0/Metroid-II-Advance-v1.2.0-Slower-low-health-beep.ips) | Hear the first warning immediately below 50 energy. Repeat warnings use four times the original interval. |

[Weapon animations](verification/redux/projectile-effects.md#gif-comparisons) · [Jump and fall measurements](verification/redux/heavy-physics.md)

To build the patches locally, run `make -C gba -j4 patches` with Floating IPS installed. The files are written to `releases/playtest/`. Run `make -C gba -j4 check-patches` to verify the add-ons.

## Inside the Advance version

The screenshots and GIFs below were captured in mGBA.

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

When Samus stands still on a save platform, she eases to the center and turns to face the screen. A teal outline frames the save prompt. Press **Start** to save. A mint-colored ring rises from her boots as her energy and missiles refill. Reloading the file returns her to the middle of the pillar. The two pillar lights hold steady for a moment, then resume their slow pulse.

![Samus facing forward at the center of the Tower save platform](verification/redux/save-platform.png)

| Samus recharging | Pillar lights after a save |
| --- | --- |
| ![A recharge ring climbing from Samus’s boots as the HUD refills](verification/redux/save-recharge.gif) | ![The two front windows of the save pillar settling after recharge](verification/redux/ambient-previews/08-save-platform.gif) |

### Exploration map

Press **Start** to open the room map. It draws the contours of the rooms Samus has explored and marks her position, discovered items, and defeated Metroids. A green **S** marks a save platform. Press **Select** to switch between room and sector map styles. The sector overview shows a wider stretch of the route. Hold the **D-pad** to pan either map. Use **L / R** to browse the seven sectors. Both views show play time in hours, minutes, and seconds, alongside Energy Tank and Missile Tank totals. Saving at a platform preserves the seconds for that file. Older saves resume at the start of their recorded minute. The current music continues while the map or suit screen is open.

A bright green arrow marks each recorded passage between sectors. Explored rooms appear in blue on black. The sector view uses 8×8 blocks with openings where the surveyed rooms connect. Samus’s helmet marks her position in either style. A hollow yellow circle marks an available item and a solid green dot marks a collected one.

The gameplay minimap above the Metroid counter spans four columns and three rows. Samus occupies the second column, leaving room for two surveyed screens to the east. Explored corridors use copper fill and gold walls. Green openings mark surveyed doors, and a pale square blinks over Samus’s room.

| Room and sector maps at the first cave | Minimap during play |
| --- | --- |
| ![The same cave and passage arrows in both map styles](verification/redux/pause-map-connections.png) | ![Four-column minimap showing the surface corridor and the surveyed cave entrance](verification/redux/advance-minimap-4x3.png) |

### Suit Status

Press **B** from either map to see Samus’s suit, collected upgrades, current energy, and missiles. Use **Up / Down** to browse the beam list and **A** to equip a collected beam. Press **B** to return to the map or **Start** to resume play. The bright green cursor highlights a beam, and the yellow check marks the one Samus will fire.


### Camera and HUD

The landing stars and recessed cave walls move slowly behind the foreground as Samus walks. Along the lava shoreline, bright flecks drift across the darker liquid. Each room keeps its own colors through a door fade. [Parallax artwork sources by room](verification/redux/parallax-sources.md)

![Surface and lava scenes showing foreground and background layers scrolling at different speeds](verification/redux/parallax-depths.gif)

Scrolling rooms use the full 160-pixel screen height at the original pixel scale. At a floor or ceiling, the display camera shifts to keep the room in view. Energy, reserve tanks and missiles appear at upper left, with the remaining count to the left of the Metroid symbol at upper right. A solid missile icon means missiles are selected. Save and pickup text still use the original temporary message row. During scrolling doors, the camera follows the passage across both rooms at widescreen scale. The Queen encounter uses its original framing.

At closed room edges, the camera shifts to show more of the room. When Samus needs extra space to aim in the left alcove, the renderer extends the shaft’s own wall tiles into the remaining eight pixels.

![The first shaft in v1.1.0 and v1.1.1, showing the right wall reaching the display edge and the left doorway staying open](verification/redux/shaft-camera.png)

| Widescreen HUD at the landing site | Camera following a door crossing |
| --- | --- |
| ![Samus beside the gunship with energy, missiles, and the Metroid count in the upper corners](verification/redux/wide-ship.png) | ![The widescreen camera tracking Samus between rooms](verification/redux/wide-doors.gif) |

All six energy tanks raise Samus’s capacity, giving her up to 699 energy. Loading an older save that already records all six pickups restores the sixth tank and preserves her current energy.

### Ledge grabs

The optional ledge patch gives Samus a ledge grab from the start. Hold toward an exposed edge as a jump peaks or as she falls. Once her hand catches, you can release the D-pad.

| From a hang | Action |
| --- | --- |
| **A** | Hop straight up. |
| Hold **Away**, then press **A** | Spin jump away from the wall. |
| **Toward + A**, tap **Up**, or tap **Toward** again | Pull up onto the ledge. |
| Press **Down** or tap and release **Away** | Drop. |

Try it at the starting ship. Walk out from under its right side, turn left, and make a short jump back toward the tip of the hull. Keep holding **Left** after releasing **A**, then press **Up** once Samus catches.

On the opposite side, roll left under the hull, stand up, and jump back to the right. This approach shows the cannon arm in the foreground. Hold **R** while hanging to see the missile muzzle. [Beam and missile comparison](verification/redux/ledge-cannon-match.png)

![Samus catches the ledge and pulls herself onto the gunship](verification/redux/ledge-pull-up.gif)

### Aiming and combat

Hold **L** to aim diagonally up. While holding **L**, tap **Down** to aim diagonally down or **Up** to aim diagonally up again. Press **B** to fire the selected beam or missile. Samus can aim while standing, running, or jumping.

![In-game poses for diagonal aiming with the beam and missile cannon](verification/redux/advance-diagonal-aim.png)

All five beams are shown below firing diagonally from the same position. These mGBA captures use a fixture to equip each weapon, then fire through normal controls. [Capture procedure](verification/redux/beams.md)

| Power Beam | Ice Beam |
| --- | --- |
| ![Samus firing the yellow Power Beam diagonally upward](verification/redux/beam-power.png) | ![Samus firing the pale-blue Ice Beam diagonally upward](verification/redux/beam-ice.png) |
| **Wave Beam** | **Spazer Beam** |
| ![The blue Wave Beam following its oscillating diagonal path](verification/redux/beam-wave.png) | ![Three orange Spazer projectiles spreading across the diagonal](verification/redux/beam-spazer.png) |
| **Plasma Beam** | |
| ![The green segmented Plasma Beam traveling diagonally upward](verification/redux/beam-plasma.png) | |

Hold **R** to equip missiles and press **B** to fire. Release **R** to restore the beam you were using. **Select** still switches weapons, and **L + R + B** fires a diagonal missile.

Samus and enemies flash warm colors when hit. Frozen enemies turn ice blue. The gunship has copper plating and cool engine glass, and the first cave uses slate-blue stone.

These mGBA captures show the same cave enemy before and after the freeze regression fixture applies its frozen state.

| Normal enemy | Frozen enemy |
| --- | --- |
| ![Orange cave enemy above Samus before freezing](verification/redux/enemy-normal.png) | ![The same cave enemy shaded ice blue while frozen](verification/redux/enemy-frozen.png) |

![Samus firing in the slate-blue stone passage of the first cave](verification/redux/wide-cave.png)

### Spider Ball

Once collected, press **Down** in Morph Ball form to activate Spider Ball, then hold a direction to follow walls and ceilings. Press **A** to detach. Attached movement averages 1.75 pixels per update, slightly slower than normal Morph Ball’s 2 pixels. Each pixel still checks surface contact so Samus follows small corners. [Movement verification](verification/redux/spider.md)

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

## Credits and influences

**Beta testers.** Thanks to [TsukiZero](https://github.com/TsukiZero) and [gothic251](https://github.com/gothic251) for testing Advance and reporting issues and feedback on GitHub.

**The original game.** Nintendo’s Team Metroid created *Metroid II: Return of Samus*. Gunpei Yokoi produced it. Hiroji Kiyotake and Hiroyuki Kimura directed it and designed its graphics, Takahiro Harada led programming, and Ryohji Yoshitomi programmed its sound. Their team’s room layouts, enemy behavior, artwork and audio are the foundation of this fan-made GBA port. The original staff roll names the programmers, artists, designers and testers who made the game. [Original cartridge credits](https://github.com/metroidret/M2RoS/blob/031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810/SRC/data/credits.asm)

**Disassembly and color artwork.** alex-west and the metroidret/M2RoS contributors documented the World cartridge. Their assembly, symbols, and ROM notes made it possible to translate its gameplay and compare the two versions frame by frame. ShadowOne333 and the *Metroid 2 Redux* contributors supplied the color tiles and palettes used for Samus, enemies, scenery and endings. That work builds on Azurelore Korrigan’s *EJRT* colorization, the *EJRTQ* rewrite by Justin Olbrantz (Quantam), and MarioFan2468’s disassembly of EJRTQ. Redux also credits LOO-E, Moehr and Ryallasha N’vetay for work on its Game Boy features, and Liam Major and PJBoy for the Respin patch. [M2RoS](https://github.com/metroidret/M2RoS) · [Redux credits](https://github.com/ShadowOne333/Metroid2-Redux/blob/893d095a5f68c4b34277c8f5cdcad4c618567e14/README.md#credits) · [M2RoS MIT notice](LICENSES/M2RoS-MIT.txt) · [Redux GPLv3 terms](LICENSES/Metroid2-Redux-GPL-3.0.txt)

**Heavy Physics.** Super Metroid Redux’s optional Heavy Physics patch inspired the faster landing, and Metroid: Zero Mission supplied the four-pixel fall cap. [Super Metroid Redux](https://github.com/ShadowOne333/Super-Metroid-Redux#optional-patches) · [Zero Mission movement reference](https://frameadvance.net/mechanics/gravity/)

**Samus, the HUD and the title.** *Super Metroid* supplied the proportions and arm overlap for the hanging sprites. *Metroid Fusion* informed the ledge poses and Suit Status screen. *Metroid: Zero Mission* supplied the Power Grip input reference and the three-by-three minimap layout. The strager/supermetroid disassembly and metroidret/mzm decompilation helped us read those poses and inputs in the original games. Nintendo’s *Super Mario Advance* inspired the small “Advance” lettering beside the II. [Ledge pose and control studies](verification/redux/ledge.md) · [Super Metroid disassembly](https://github.com/strager/supermetroid) · [Zero Mission decompilation](https://github.com/metroidret/mzm) · [Fusion manual](https://www.nintendo.com/eu/media/downloads/games_8/emanuals/game_boy_advance_8/Manual_GameBoyAdvance_MetroidFusion_EN_DE_FR_ES_IT.pdf#page=9) · [Super Mario Advance title](https://www.nintendo.co.jp/n08/amaj/smario01/index.html)

**Mapping and route research.** Moehr’s *Map Patch*, LOO-E’s *Metroid II Map Hack*, and Unkn0wnSignal’s port of the latter to Redux are earlier efforts to bring an in-game map to SR388. Advance draws its own maps from World collision data and the doors each save file has crossed. Omega Metroid and Metroid Recon helped identify routes for the cartridge replay checks. [Moehr’s Map Patch](https://forum.metroidconstruction.com/index.php/topic,5569.0.html) · [LOO-E’s Map Hack](https://metroidconstruction.com/hack.php?id=844) · [Redux map port](https://github.com/Unkn0wnSignal/Metroid2-Redux-Map/tree/f7bec87/MapHack-Port) · [Omega Metroid](https://omegametroid.com/metroid-ii-return-of-samus-walkthrough/the-complex-gamma-metroids/) · [Metroid Recon](https://metroid.retropixel.net/games/metroid2/walkthrough/4.php)

**Building, testing and patching.** RGBDS assembles the Game Boy reference. LLVM’s Clang and LLD build the GBA executable. The mGBA team’s emulator runs both versions for verification and produced the screenshots in this README. The gbdev community’s Pan Docs helped interpret Game Boy display timing. Floating IPS produces the release patches, and Marc Robledo’s Rom Patcher JS applies them in a browser. [RGBDS](https://rgbds.gbdev.io/) · [LLVM](https://llvm.org/) · [mGBA](https://mgba.io/) · [Pan Docs](https://gbdev.io/pandocs/) · [Floating IPS](https://github.com/Alcaro/Flips) · [Rom Patcher JS](https://www.marcrobledo.com/RomPatcher.js/)

## Git checkout

The repository tracks the port source, verification routes, reference screenshots, and release checksums. To recreate the local reference directories from a fresh clone, run these commands from the repository root.

```sh
git clone https://github.com/metroidret/M2RoS references/M2RoS
git -C references/M2RoS checkout --detach 031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810
git clone https://github.com/ShadowOne333/Metroid2-Redux references/Metroid2-Redux
git -C references/Metroid2-Redux checkout --detach 893d095a5f68c4b34277c8f5cdcad4c618567e14
```

Supply your own World cartridge image under `roms/`. The second checkout provides the color artwork and palette data used by the Advance build.

## Build and controls

Press Start at the title to load the selected file. Use the D-pad to move or aim, A to jump, B to fire and Select to toggle missiles. From standing, tap Down twice to enter Morph Ball form. Press B to lay a bomb once equipped.

Build and run from the project root after [rebuilding the Game Boy reference](verification/standing-jump/README.md#rebuild-the-reference).

```sh
make -C gba -j4 wide
mgba-qt gba/build/metroid2-wide.gba
```

The build uses GNU Make 4.3 or later, RGBDS 1.0.4, Python 3.11 or later for the native build scripts, and Clang, LLD and llvm-objcopy with ARM7TDMI support. With a host C compiler and mGBA development files installed, run `make -C gba -j4 check-wide` to verify the Advance version’s controls, maps, save platforms, and widescreen display.

## Workspace

| Path | Purpose |
| --- | --- |
| [gba/src/](gba/src/) | Native frame driver, display, input, sound and cartridge save code. The [build tools](gba/tools/) translate M2RoS gameplay routines and extract the indexed cartridge data. |
| [references/M2RoS/](https://github.com/metroidret/M2RoS/blob/031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810/readme.md) | Disassembly of the original Game Boy game. Use it to trace behavior and interpret the ROM data. |
| [references/Metroid2-Redux/](https://github.com/ShadowOne333/Metroid2-Redux/blob/893d095a5f68c4b34277c8f5cdcad4c618567e14/README.md) | Upstream artwork and palettes used by the Advance version. |
| `roms/` | Local cartridge image used for comparison and asset extraction. |

For the first room, start with the [M2RoS ROM tour](https://github.com/metroidret/M2RoS/blob/031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810/docs/ROM%20Tour.md) to locate the relevant banks. The [assembly entry point](https://github.com/metroidret/M2RoS/blob/031aea34cb1a6c6aae0f27b55dd2a6fe7c36b810/SRC/game.asm) shows how the code, memory definitions, and map banks fit together.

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
