# Metroid II Advance

![Metroid II Advance widescreen title screen](verification/redux/wide-title.png)

*Metroid II Advance* brings Samus’s expedition through SR388 to the Game Boy Advance. The Advance version uses the World cartridge as its reference for movement, combat, and room layouts. Its 240×160 display gives you a wider view of each cavern, with color scenery, diagonal aiming, an exploration map, and a Suit Status screen for switching beams.

[Download v1.2.2](https://github.com/volfenstein1/Metroid2Advance/releases/tag/v1.2.2) · [Installation](#build-your-copy-from-the-world-rom) · [Optional patches](#optional-patches) · [Beam gallery](#beam-effects) · [Walkthrough](#walkthrough) · [Build from source](#git-checkout)

## New in v1.2.2

Enemies now stay on the correct side of the screen when Samus turns quickly. This fixes the first-cave frog reappearing at the opposite edge during camera reversals. [Fix and verification](verification/redux/enemy-edge-turn.md)

### Optional patches

Three add-ons let you choose how Samus lands, moves, and fires. Apply any combination to your patched v1.2.2 GBA in any order. [Base patch and installation](#build-your-copy-from-the-world-rom)

| Add-on | In the game | Download |
| --- | --- | --- |
| **Gunship Arrival** | Start a fresh file with the gunship descending onto its struts. The hatch lift raises Samus onto the roof.<br>![The gunship lands on SR388 and Samus rises through the hatch](verification/redux/gunship-arrival.gif) | [Download Gunship Arrival IPS](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.2/Metroid-II-Advance-v1.2.2-Gunship-arrival.ips) |
| **Heavy Physics** | Samus reaches her usual jump height, spends less time at the apex, and accelerates into the same fall when she walks off a ledge. [Jump and fall measurements](verification/redux/heavy-physics.md) | [Download Heavy Physics IPS](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.2/Metroid-II-Advance-v1.2.2-Heavy-physics.ips) |
| **Projectile Effects** | Each beam and missile leaves its own trail, from two amber Power echoes to curling missile smoke. Ice hits bloom into a six-point crystal. [See the beam gallery](#beam-effects) | [Download Projectile Effects IPS](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.2/Metroid-II-Advance-v1.2.2-Projectile-effects.ips) |

The two returning add-ons work with all three. **Ledge Hang** gains a shorter pull-up animation and redrawn arm and cannon sprites. **Slower Low-Health Beep** spaces out repeat warnings after the first alert. [Ledge Hang IPS](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.2/Metroid-II-Advance-v1.2.2-Ledge-hang.ips) · [Slower Low-Health Beep IPS](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.2/Metroid-II-Advance-v1.2.2-Slower-low-health-beep.ips)

### In the base game

The redesigned pause screens bring room and sector maps, tank totals, and equipped-beam selection together.

| Room map at the Tower save platform | Suit Status with Plasma equipped |
| --- | --- |
| ![Blue room contours and a green save marker below the tank counts](verification/redux/save-platform-map.png) | ![Samus in Varia armor beside the beam list and its yellow equipment check](verification/redux/suit-status.png) |

## Features

- **Widescreen SR388.** The camera follows Samus through doors at the original pixel scale. Stars drift behind the gunship, cave walls scroll in parallax, and animated grass, drips and lava give each area its own motion. [Scenery and save platforms](#scenery-and-save-platforms)
- **Maps that fill in as you explore.** The HUD tracks nearby rooms. Pause to pan across room contours or browse seven sectors, with markers for passages, pickups and defeated Metroids. [Map controls and screenshots](#exploration-map)
- **Diagonal aim and beam switching.** Aim up or down while moving, hold R for missiles, or equip any collected beam from Suit Status. Attached Spider Ball travels faster around walls and ceilings. [Aiming and combat](#aiming-and-combat) · [Spider Ball](#spider-ball)

## Build your copy from the World ROM

1. Download [the Advance v1.2.2 patch](https://github.com/volfenstein1/Metroid2Advance/releases/download/v1.2.2/Metroid-II-Advance-v1.2.2.bps).
2. Open [Rom Patcher JS](https://www.marcrobledo.com/RomPatcher.js/). For **ROM file**, choose your unmodified Game Boy copy of *Metroid II: Return of Samus (World)*. It should be 262,144 bytes and the displayed MD5 should be `9639948ad274fa15281f549e5f9c4d87`.
3. For **Patch file**, choose the downloaded `.bps` and click **Apply patch**. Save the result as **Metroid II Advance.gba**. If the patcher uses a `.gb` extension, rename it to `.gba`.
4. Open **Metroid II Advance.gba** in a Game Boy Advance emulator such as mGBA.

For an offline build, put the patch and your World ROM in the same folder and run Floating IPS there:

```sh
flips --apply Metroid-II-Advance-v1.2.2.bps "Metroid II - Return of Samus (World).gb" "Metroid II Advance.gba"
```

The v1.2.2 output is 2,111,692 bytes. Its SHA-256 is `e566d288cd7fe5f502ee86c0776686937bd1d8c56e2ff1485bcb1da8d164624f`. [Release notes](https://github.com/volfenstein1/Metroid2Advance/releases/tag/v1.2.2)

Use the base patch and add-ons from the same release. Rebuild from World when upgrading from an earlier release, then apply your chosen v1.2.2 add-ons.

To add an optional IPS, use the resulting GBA as the input. For each additional IPS, patch the output of the previous step. [Choose your add-ons](#optional-patches)

## Inside the Advance version

### Scenery and save platforms

Grass stirs beside the gunship, drops splash on cave ledges, and bubbles break at the lava’s surface. At a save pillar, Samus steps to the center and faces the screen. Press **Start** to save and watch the recharge ring climb as her energy and missiles refill. [Ambient animations](verification/redux/ambient-previews/) · [Save and recharge](verification/redux/save-recharge.gif) · [Parallax layers](verification/redux/parallax-sources.md)

### Exploration map

Press **Start** to open the room map. It draws the contours of the rooms Samus has explored and marks her position, discovered items, and defeated Metroids. A green **S** marks a save platform. Press **Select** to switch between room and sector map styles. The sector overview shows a wider stretch of the route. Hold the **D-pad** to pan either map. Use **L / R** to browse the seven sectors. Both views show play time in hours, minutes, and seconds, alongside Energy Tank and Missile Tank totals. Saving at a platform preserves the seconds for that file. Older saves resume at the start of their recorded minute. The current music continues while the map or suit screen is open.

A bright green arrow marks each recorded passage between sectors. Explored rooms appear in blue on black. The sector view uses 8×8 blocks with openings where the surveyed rooms connect. Samus’s helmet marks her position in either style. A hollow yellow circle marks an available item and a solid green dot marks a collected one.

The gameplay minimap above the Metroid counter spans four columns and three rows. Samus occupies the second column, leaving room for two surveyed screens to the east. The minimap uses the pause map’s black background, light-blue rooms, dark-blue outlines and bright-green passages. A white square blinks over Samus’s room.

| Room and sector maps at the first cave | Minimap during play |
| --- | --- |
| ![The same cave and passage arrows in both map styles](verification/redux/pause-map-connections.png) | ![Four-column minimap showing the surface corridor and the surveyed cave entrance](verification/redux/advance-minimap-4x3.png) |

### Suit Status

Press **B** from either map to see Samus’s suit, collected upgrades, current energy, and missiles. Use **Up / Down** to browse the beam list and **A** to equip a collected beam. Press **B** to return to the map or **Start** to resume play. The bright green cursor highlights a beam, and the yellow check marks the one Samus will fire.

### Camera and HUD

The landing stars and recessed cave walls move slowly behind the foreground as Samus walks. Along the lava shoreline, bright flecks drift across the darker liquid. Each room keeps its own colors through a door fade. [Parallax artwork sources by room](verification/redux/parallax-sources.md)

Scrolling rooms use the full 160-pixel screen height at the original pixel scale. At a floor or ceiling, the display camera shifts to keep the room in view. Energy, reserve tanks and missiles appear at upper left, with the remaining count to the left of the Metroid symbol at upper right. A solid missile icon means missiles are selected. Save and pickup text still use the original temporary message row. During scrolling doors, the camera follows the passage across both rooms at widescreen scale. The Queen encounter uses its original framing.

| Landing-site HUD | Inside the first cave |
| --- | --- |
| ![Samus beside the gunship with the blue minimap above the Metroid count](verification/redux/wide-ship.png) | ![Samus firing in the first cave with the same blue minimap](verification/redux/wide-cave.png) |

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

Hold **R** for missiles and press **B** to fire. Release **R** to restore the previous beam. **Select** toggles missiles, and **L + R + B** fires a diagonal missile. Frozen enemies turn ice blue. [Aiming poses](verification/redux/advance-diagonal-aim.png) · [Beam and missile controls](verification/redux/cannon.md)

### Beam effects

These mGBA screenshots show the optional **Projectile Effects** patch in action. Select a shot to see it in motion alongside the standard projectile.

| Power · two amber echoes | Ice · frost grains | Wave · violet ribbon |
| --- | --- | --- |
| [![Power bolt followed by two small amber copies](verification/redux/projectile-previews/power.png)](verification/redux/projectile-previews/power.gif) | [![Ice bolt trailing pale frost grains](verification/redux/projectile-previews/ice.png)](verification/redux/projectile-previews/ice.gif) | [![Violet ribbon following the Wave Beam’s oscillation](verification/redux/projectile-previews/wave.png)](verification/redux/projectile-previews/wave.gif) |
| **Spazer · three copper trails** | **Plasma · green filament** | **Missile · flame and smoke** |
| [![Three Spazer bolts leaving short copper trails](verification/redux/projectile-previews/spazer.png)](verification/redux/projectile-previews/spazer.gif) | [![Green filament connecting the Plasma Beam segments](verification/redux/projectile-previews/plasma.png)](verification/redux/projectile-previews/plasma.gif) | [![Missile with a flame and curling smoke](verification/redux/projectile-previews/missile.png)](verification/redux/projectile-previews/missile.gif) |

Ice also forms a six-point crystal on enemy contact. Select the cave screenshot to watch it grow and splinter. [Compare all six weapons](verification/redux/projectile-effects.md)

[![A six-point ice crystal at the enemy in the first cave, with the blue minimap above](verification/redux/projectile-previews/ice-hit.png)](verification/redux/projectile-previews/ice-hit.gif)

### Spider Ball

Once collected, press **Down** in Morph Ball form to activate Spider Ball, then hold a direction to follow walls and ceilings. Press **A** to detach. Attached movement averages 1.75 pixels per update, slightly slower than normal Morph Ball’s 2 pixels. Each pixel still checks surface contact so Samus follows small corners. [Movement verification](verification/redux/spider.md)

## Walkthrough

Follow the recorded route from the gunship through the Queen fight and the return to the surface. [Area and upgrade checklist](verification/finish-game/area-checklist.md) · [Ending route](verification/finish-game/README.md)

<details>
<summary>Show the full route and checkpoint links (spoilers)</summary>

### Play through the first Chozo ruins

Start a fresh file at the ship, defeat the first Alpha Metroid, and cross the passage drained by the quake. In the first Chozo ruins, open the missile door to collect Bombs. Use a bomb in the narrow tunnel above the gun turret to reach the first Energy Tank. Jump onto the ruins save pillar and press Start when the prompt appears. Reopening file 1 restores the upgrades. [Playthrough checkpoints](verification/first-ruins/README.md)

From the ruins save, the missile tank beneath the Bombs statue supplies enough shots to open the Ice Beam door at the foot of the eastern shaft. The Spider Ball is beyond the shell outside the ruins. Once equipped, press Down in Morph Ball form, then hold a direction to follow walls and ceilings. Climb the ledge above the shell, defeat the second Alpha and return to the pillar to save with 37 Metroids remaining. [Ice Beam, Spider Ball and second Alpha](verification/second-alpha/README.md)

To reach the next three Alphas, take the lower exit from the fork west of the ruins. The wall tunnel hides an energy refill. The Gulluggs in the sand drop missiles. Each Alpha takes five hits. When the HUD reaches 34, return to the large cavern, descend through the opening at its base and enter the next cavern. The recorded route returns to the first pillar to save. [Second quake and drained cavern](verification/second-quake/README.md)

### Reach the second Chozo ruins

From the 34-Metroid save, keep five missiles for the Alpha beyond the drained shaft. Follow the descending passage to the right, jump around the shelf above the acid, then roll left through the narrow tunnel. Climb the west wall of the next shaft with Spider Ball and jump across the floating Septoggs. Defeat the Alpha, continue left into the ruins and press Start on the first pillar inside. File 1 reopens there with 33 Metroids. [Sixth Alpha and second ruins save](verification/second-ruins/README.md)

From that eastern pillar, go west past the floor turret and the other save pillar. Drop through the broken bridge and take the submerged passage to the right. Use Spider Ball on the right wall of the shaft to reach the missile tank. Drop through the staggered gaps, defeat the Alpha and climb the pipe beyond it. Five missiles open the door to an empty Chozo statue. Bomb the floor near the door, follow the low passage to the left and bomb through the pile of orbs. Shoot down at the orb between the two solid blocks to reveal the Varia Suit. The return route saves at the western pillar with 32 Metroids remaining. [Varia Suit route and reload](verification/varia-suit/README.md)

### Defeat the first Gamma

Carry at least ten missiles from the western pillar. The recorded supply run collects two five-missile drops from the Senjoos outside the east entrance. Leave through the west door, cross the broken bridge and use Spider Ball to reach the entrance on the west wall. Descend the shaft and take the lower right exit, then follow the ceiling of the next passage over the acid pools. The Alpha at the far end evolves into a Gamma and takes ten missile hits. Return through the upper shaft exit and save at the western pillar with 31 Metroids displayed. [First Gamma route and reload](verification/first-gamma/README.md)

From that save, take 20 or more missiles into the lower nesting grounds. Turn left at the fork to reach the first Alpha. At the next shaft, cross the east sand passage for the other Alpha, then return to the shaft and take the west sand passage to the second Gamma. Continue west to the energy refill before climbing back to the western pillar. File 1 reopens with 28 Metroids remaining. [Second Gamma route and reload](verification/second-gamma/README.md)

From the 28-Metroid save, take at least ten missiles up the west wall. Defeat the Alpha above the wall, drop onto the ruins roof and bomb the boulder to enter the second Alpha chamber. After the hatch and fight, wait for the third quake and return to the western pillar to save with 26 Metroids. From that save, leave the ruins to the east, descend the drained shaft and roll left through the tunnel at the bottom into the next cavern. [Third quake, save and crossing](verification/third-quake/README.md)

### Collect the Space Jump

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

### Reach the ending

From the 16-Metroid pillar, replenish energy before entering the newly drained passages. The Tower route collects Screw Attack and a fourth Energy Tank. After the last Alpha and four Omegas, take Ice Beam and missiles into the final nest. Freeze the eight larvae, defeat the Queen, and follow the hatchling back to the surface. Drop through the hatch on top of Samus’ ship to start the credits. The recorded ending shows **2:48**. [Ending route and verification](verification/finish-game/README.md) · [Area and upgrade checklist](verification/finish-game/area-checklist.md)

</details>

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

To build the patch files locally, run `make -C gba -j4 patches` with Floating IPS installed. The files are written to `releases/playtest/`. Run `make -C gba -j4 check-patches` to verify the add-ons.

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
