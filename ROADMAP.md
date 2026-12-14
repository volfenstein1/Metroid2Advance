# Metroid II GBA roadmap

The first release target is a native GBA game that plays like the original World cartridge, from file select through the credits. A second release can add a small set of quality-of-life features.

For dated results and the current checkpoint, see the [project log](PROJECT_LOG.md).

## 1. Establish the Game Boy reference

Completed with RGBDS 1.0.4 and Python 3.13.5. The symbol file maps debugger addresses back to M2RoS, and the landing-site trace records inputs, position, and pose through landing. [Build and replay evidence](verification/standing-jump/README.md)

**Done when** the rebuilt ROM compares byte for byte with the supplied World ROM and replaying the recorded inputs from the same state reproduces the same trace.

Use M2RoS’s labels and data descriptions as working interpretations throughout the port. If a translation diverges, find the first differing frame, then check the original ROM bytes or trace the routine that wrote the value. Record a correction with the ROM bank, address, and evidence so the next subsystem can use it. [M2RoS ROM tour](references/M2RoS/docs/ROM%20Tour.md)

## 2. Boot a native GBA landing site

Completed in mGBA. The Clang/LLD build produces a native cartridge. The landing site, Samus and the HUD render in a centered 160 × 144 playfield. All 22 frames of the recorded standing jump match the original in both game state and displayed pixels. [Build and replay](verification/passage/README.md)

**Done when** a clean build produces a bootable `.gba`, the landing site and Samus align with an original-game screenshot, and input is sampled consistently across successive frames.

## 3. Make the landing site and first passage playable

Completed in mGBA. The replay walks and jumps from the ship, crosses the first cave, fires twice, turns before the next shaft and returns to the ship. Both games agree on the playfield, player movement, camera and transition timing throughout the route. [Checkpoints and input recording](verification/passage/README.md)

**Done when** the standing jump matches the recorded position and pose on each gameplay update, and the round trip reproduces the original destination, entry position, and frame when control returns.

## 4. Complete the first hunt and save cycle

Completed in mGBA. A fresh file reaches the first Alpha, takes damage, fires nine missiles and lands five hits. The quake lowers the acid in the eastern passage. Energy and missile drops replenish the HUD on the return trip. A cold boot restores the pillar save with 38 Metroids displayed, 3 energy and 26 missiles. The replay checks the original music and effect choices during the fight and quake. [Recording and verification](verification/first-hunt/README.md)

**Done when** a player can start a file, defeat the Alpha, reach the passage opened by the quake, save, and reload. Compare the Metroid count, equipment, energy, missiles, and world state with what the original restores on the same route.

## 5. Finish the game

**Release verified.** Build 48 passed the full fresh-file playthrough, both Game Over paths, save reloads, credits and all four ending conditions in emulation. [Release verification](verification/finish-game/README.md)


**First Chozo ruins checkpoint completed in mGBA.** The post-Alpha save reaches Bombs and the first Energy Tank. Both tunnel blasts, the increase to 199 energy capacity, the return to the pillar and the cold-booted inventory match the World cartridge. [Recordings and results](verification/first-ruins/README.md)

**Second Alpha checkpoint completed in mGBA.** From the ruins save, Samus collected the Ice Beam and Spider Ball, froze a Chute Leech, climbed to the second Alpha and defeated it. Reopening file 1 restored both upgrades, the defeated enemy flag and 37 Metroids on the HUD. [Recordings and results](verification/second-alpha/README.md)

**Second quake checkpoint completed in mGBA.** Three more Alpha defeats took the HUD from 37 to 34. Samus crossed the drained shaft, saved at the first pillar, then reached the far side again after a cold boot. Replaying the earlier approach to the same cavern shows acid contact before the quake and a dry landing after it. [Recordings and results](verification/second-quake/README.md)

**Second Chozo ruins checkpoint completed in mGBA.** From the 34-Metroid save, Samus crossed the drained shaft, defeated the sixth Alpha and saved at the eastern ruins pillar. File 1 reopened with 33 Metroids. Returning to the spot where the fight began confirmed that the defeat persisted. [Recordings and results](verification/second-ruins/README.md)

**Varia Suit checkpoint completed in mGBA.** From the eastern pillar, Samus collected the underwater missile tank, defeated the seventh Alpha and recovered the Varia Suit beneath the empty Chozo statue. File 1 reopened on the western pillar with the suit equipped, capacity for 60 missiles and 32 Metroids displayed. A return to the tank alcove and Alpha chamber confirmed both stayed empty. [Recordings and results](verification/varia-suit/README.md)

**First Gamma checkpoint completed in mGBA.** A supply run brought the western pillar save to 18 missiles. Samus reached the first Gamma, watched it evolve and defeated it in ten hits. File 1 reopened with 31 Metroids displayed. A second trip confirmed that the arena stayed empty. [Recordings and results](verification/first-gamma/README.md)

**Second Gamma checkpoint completed in mGBA.** From the 31-Metroid save, Samus defeated two Alphas and the second Gamma, reached the energy refill beyond the sand, and returned to the western pillar. File 1 reopened with 28 Metroids and all three defeats persisted. [Recordings and results](verification/second-gamma/README.md)

**Third quake checkpoint completed in mGBA.** Samus defeated the west-wall and roof Alphas and saved with 26 Metroids at the western pillar. The same shaft approach caused acid damage before the quake and reached a dry crossing after reloading the save. Samus rolled through the lower tunnel into the next cavern, and file 1 restored both defeats on a second cold boot. [Recordings and results](verification/third-quake/README.md)

**Space Jump checkpoint completed in mGBA.** Samus crossed the drained shaft, climbed to the third Chozo ruins, collected the Space Jump and used it to reach the roof. File 1 reopened at the pillar below the roof. A second press of A during a spin jump restored upward movement after the cold boot. [Recordings and results](verification/space-jump/README.md)

**Lower ruins Gamma checkpoint completed in mGBA.** Samus descended the Autrack shaft, defeated the Gamma in the right chamber, and climbed back to the Space Jump pillar. File 1 reopened with 25 Metroids, and the chamber stayed empty on the return visit. [Recordings and results](verification/lower-ruins-gamma/README.md)

**Plasma Beam checkpoint completed in mGBA.** Samus opened the sand floor below the cleared Gamma chamber, replenished missiles and defeated the Gamma in the lower corridor. She collected Plasma Beam and returned to the Space Jump pillar. File 1 reopened with 24 Metroids and fired Plasma Beam. [Recordings and results](verification/plasma-beam/README.md)

**Spike shaft Alpha checkpoint completed in mGBA.** Samus climbed the spike shaft, bombed open the hidden tunnel and defeated the Alpha beyond it. She collected a second Energy Tank and saved at the Space Jump pillar. File 1 reopened with 23 Metroids and both tanks. [Recordings and results](verification/spike-shaft-alpha/README.md)

**Western Gamma checkpoint completed in mGBA.** Samus took the middle exit from the approach shaft into the lower hunting grounds and defeated the first western Gamma. File 1 reopened at the hunting grounds pillar with 22 Metroids. The western chamber stayed empty on the return visit. [Recordings and results](verification/western-gamma/README.md)

**Eastern Gamma checkpoint completed in mGBA.** Samus refilled her missiles under the sand outside the ruins, returned to the lower hunting grounds and defeated the Gamma in the eastern branch. File 1 reopened at the hunting grounds pillar with 21 Metroids. The eastern chamber stayed empty on the return visit. [Recordings and results](verification/eastern-gamma/README.md)

**Webbed Alpha checkpoint completed in mGBA.** Samus bombed the floor near the cleared eastern Gamma chamber, took the right passage below it and climbed to the upper exit. She defeated the Alpha in the webbed chamber and returned to the hunting grounds pillar. File 1 reopened with 20 Metroids, and the webbed chamber stayed empty on the return visit. [Recordings and results](verification/webbed-alpha/README.md)

**Webbed Gamma checkpoint completed in mGBA.** Samus followed the roof tunnel beyond the cleared Alpha, dropped through the husk and defeated the Gamma in the next webbed chamber. Two bomb jumps brought her back through the husk shaft. File 1 reopened at the hunting grounds pillar with 19 Metroids, and the Gamma stayed absent. [Recordings and results](verification/webbed-gamma/README.md)

**Refill shaft Gamma checkpoint completed in mGBA.** Samus took the middle passage below the webbed chambers and defeated the Gamma in the next western shaft. During the fight she cleared the plants and reached the energy refill. File 1 reopened at the hunting grounds pillar with 18 Metroids, and the Gamma stayed absent. [Recordings and results](verification/refill-gamma/README.md)

**Husk Gamma checkpoint completed in mGBA.** Samus replenished missiles and energy, climbed the western shaft and passed through the husk into the next Gamma fight. Ten hits brought the HUD to 17. File 1 restores the defeat, 133 energy and 30 missiles. The quake threshold is 16 on the HUD, correcting the earlier prediction of 17. [Recordings and results](verification/husk-gamma/README.md)

**Fourth quake checkpoint completed in mGBA.** Samus collects a third Energy Tank and raises missile capacity to 80 before defeating the exterior Gamma. The HUD reaches 16, the fourth quake runs, and she returns to the hunting grounds pillar with 204 energy and 80 missiles. The same approach from the old and reloaded saves demonstrates acid contact before the quake and the newly accessible dry shaft afterward. [Recordings and results](verification/fourth-quake/README.md)

The release recording covers the Queen, hatchling and return to the ship. The area checklist accounts for optional pickups as well as mandatory progression. [Area and upgrade checklist](verification/finish-game/area-checklist.md)

The sprite renderer now completes the known GBA frame overruns within budget in mGBA. The full replay suite covers the alternate Gamma fight, flame corridor crossing and Autrack ascent. [Gamma timing regression](verification/lower-ruins-gamma/README.md#alternate-replay-regression) · [Flame corridor regression](verification/spike-shaft-alpha/README.md#alternate-flame-corridor-replay) · [Autrack ascent regression](verification/spike-shaft-alpha/README.md#alternate-autrack-ascent)

**Done when** a fresh file reaches the credits through normal play. An area checklist accounts for every room and upgrade, including optional pickups. Targeted playthroughs cover deaths, reloads, and ending conditions that one completion misses.

## 6. Verify and tag the faithful port

Replay the jump, door, combat, progression, and save cases against the World ROM. Check busy rooms and transitions for dropped gameplay updates, missed sound cues, and sprite loss. Test cold boot, controls, audio, and save persistence on a GBA when hardware is available. Record emulator and hardware results separately.

**Done when** the scripted comparisons and full playthrough pass, remaining differences are documented, and the baseline build can be reproduced from the project source and the local ROM. Tag that revision for future remaster comparisons.

## 7. Add the gentle remaster

Choose a small feature set after playing the baseline. A configurable low-energy alert or the ability to pause during the Queen fight are candidates for evaluation. Each proposal should name the inconvenience it addresses and the behavior it intentionally changes. Redux is a reference for these discussions. [Redux project notes](references/Metroid2-Redux/README.md)

**Optional ledge-grab and low-health patches ready for playtesting.** The two patches can be used independently or together. The sound patch adds a quiet gap between low-energy warnings. Samus can catch a ledge when her hand reaches the lip but her boots fall short. Fresh-file runs verified hanging and climbing both sides of the starting ship. [Controls and verification](verification/redux/ledge.md)

**Optional Heavy Physics playtest.** The third IPS keeps full jump height and shortens airtime. The landing-site checks cover short and full jumps, Hi-Jump, Spring Ball, bomb jumps, Space Jump renewal and the gunship ledge with both movement patches active. [Measurements and patch instructions](verification/redux/heavy-physics.md)

**Optional Projectile Effects playtest.** All five beams and missiles have individually animated wakes, from Ice crystals to missile exhaust. The firing replay checks all eight directions and compares gameplay and pixels with the standard Advance build. [Emulator comparison and replay](verification/redux/projectile-effects.md)

**Enemy edge turns corrected.** Advance retains each enemy's world position when camera turns cross the offscreen interval. The first-cave frog regression checks the stored side, rendered pixels and reentry on Heavy Physics builds. The Advance suite, all add-on orders and full faithful campaign pass. [Reproduction and verification](verification/redux/enemy-edge-turn.md)

**Done when** each chosen feature has a focused playtest, the affected route has been replayed, and the faithful baseline is still available for comparison.
