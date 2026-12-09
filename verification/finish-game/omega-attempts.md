# Omega region development

The goal remains completion through the credits and the required final checks.
Starting evidence: native-verified count-6 Ice/Screw pillar save at frame 162345.
The ordinary route then refills to 499 energy and 80 missiles at frame 168169;
all 5824 refill frames independently match the native cartridge in 6.425 seconds.

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Phase-eight entrance, first mapped crossing | `/tmp/finish-omega-tower-leaving6`, bank9, (1082,3732), count6, 497 energy, 80 missiles | Cross 9:E4 Right into B57; continue right through B58 script071 to C0A, inspect its descending route | Pending | ROM door00F warps B56, door071 warps C09; crossing direction selects the observed adjacent arrival screen | Confirm actual arrival before any dependent movement |

World `02:7631` is the Omega AI. Its hurt routine rejects both vertical missile
directions and deals three health damage for a horizontal shot to its back.
The exploratory `duel` helper now excludes vertical firing for this AI and uses
a horizontal firing-distance score. This changes normal-button route selection,
not native enemy behavior. Each resulting route still needs independent replay.


The first crossing is confirmed at frame170085: C0A (2588,132), 497 energy,
80 missiles. Edge collision inspection resolves the shaft: C3A has its exit on
the **right** at Y880–927, not the left. Its bottom is closed. Source door0B8
warps to A65, so Right should arrive in A66. Do not infer this direction from
the prose walkthrough. World search reaches C2A (2738,644) at frame170349.
Individual map-review duration was not captured; the turn's monotonic exploration
window is `/tmp/finish-omega-timing.json`.


Correction after the first branch: A66 is the return route from the Tower.
A76's right opening through A77/B51–54 returns to the older main cavern A:E0;
that traversal was discarded by restoring `/tmp/finish-omega-main-cavern6`
(frame170729, A66, 497 energy, 80 missiles). The new count-dependent route is
**below A76**, through A86/A96 to AA6's left door03C. Its script tests counts
$14/$13/$12 and warps B9D; this is the route to inspect next. Do not retry the
A77 right-hand branch as new Omega progression. The map already shows both
branches; inspect the full relevant shaft rather than stopping at its first exit.


The lower branch is confirmed: A76 bottom → A86/A96 → AA6 Left door03C →
B9C (3288,2436) at frame171813. Cross the two-screen platform hall left to B9B;
door08A then reaches CA6 (1698,2708) at frame172572. All 4403 frames from the
full-refill snapshot independently match native in 4.914 seconds. The discarded
right branch is absent from `to-omega-shaft.txt`.
The shaft's next exit is CE6 Left at Y3696–3743, script0C1 → BC4 (arrive BC3).


The first 384-frame whole-shaft search reached Samus Y3742 while the camera
was only Y2991; the subsequent map search could not progress. The exact sequence
independently reproduces in World and native (`/tmp/finish-omega-shaft-fall-test.log`),
so this is not evidence for a port fix. Restore the shaft entrance and descend
with room-sized waypoints, checking camera alignment between them. The discarded
whole-shaft search is kept only as a diagnostic recording in `/tmp`.


Room-sized descent plus the planner's new maximum 32-pixel displacement per
8-frame candidate avoids the low-ceiling screen-jump glitch. At frame173172,
Samus reaches CE6 (1577,3716) with camera Y3733. The left door reaches BC3;
waiting on the far side dropped into acid, so reduce such waits in final cleanup.
Cross BC3–C0 left and take door03F to AE7. The Alpha loop's upper exit is **AC7
Right** (Y3184–3231), door045. AE7 has a solid ceiling over the direct X1968
climb: go left through AE6/AD6 and follow the loop instead. The direct climb's
two failed chunks were stopped and restored at their last height progress.


Continuation: AC7 Right reaches B62 at frame175827 (425 energy, 80 missiles).
B63 Right script074 warps C9A, with arrival in C9B; climb C8B and turn left
through C8A toward C7A Left (opening Y1904–1951, Samus Y1924). Script0C8
loads Alpha sprites and warps B69; the final Alpha is bank B screen66, spawn49
(`SPRITE_METROID_1`), confirmed in enemyData.asm. The next target is this Alpha,
not an assumed boss in the first two-screen corridor.


| Final Alpha, combat search 1 | `/tmp/finish-alpha-fight6`, frame178481, B66 (1710,1704), 417 energy, 80 missiles, enemy5 HP | Normal missile selection and bounded search should reduce Alpha health; success is count5 without death | Search timing reported by helper; cumulative recorded below | Pending | Inspect health before further combat |


Alpha search1 succeeds in 168 accepted frames / 6.792 CPU seconds, five HP to
zero with exactly five missiles. After 240 explicit defeat/quake frames, snapshot
`/tmp/finish-final-alpha5` is frame178889, B66 (1686,1700), 409 energy, 75 ammo.
Independent native replay of all6317 approach/fight frames passes in7.083 seconds.
The rightward revisit was discarded: C7A has a closed ceiling, so C6A is not
connected from below. Restore the verified Alpha endpoint and exit the long
arena left through B64 door075 → C0D; trace its lower doorway next.


Critical conditional-door correction: `IF_MET_LESS` is inclusive, despite its
name. World `00:executeDoorScript.doorToken_compare` loads operand A, compares
real count B, and takes `jr nc` when operand >= count. At displayed5 / real$13,
AC7 Right door045 therefore jumps to1E0 and warps B9D, arriving B9E. Revisit
that upper door to reach the first Omega route. The rejected C6A climb and
static multi-bank graph assumed strict comparison; neither establishes a route.
The left-loop return itself is valid but must be shortened after the ending.


Inclusive condition confirmed in play: AC7 Right now arrives B9E at181209
(3612,2436). B9F Right door193 leads C97, whose climb goes through C87,
C86 and C76. C76 Left door198 loads Omega sprites and warps B80; X wraps
within its screen nibble, so Left arrives B8F, not B7F. First Omega is B8D
spawn4C (`SPRITE_ZETA_1` interpreted through the Omega sprite/header set).


C76 Left successfully arrives B8F at182973 (4043,2185), 414 energy/75 missiles.
The C87–C86–C76 climb is confirmed. Omega arena extends across B8B–8F.


| First Omega approach / intro | frame183519 B8D (3550,2089), 411 energy, 75 ammo; spawn4C health40 | Move within80 pixels, complete intro, then search horizontal missiles; success is count4 with surviving energy/ammo | Timed continuation window | Pending | Inspect intro state before spending missiles |


Native comparison of all5014 frames from Alpha endpoint to first Omega fight
passes in5.802 seconds. At183903, B8D (3489,2149),390 energy75missiles,
spawn4C AI7631 health40. First duel selects210frames in8.229 CPU seconds,
health40→28 using4missiles, Samus390unchanged: all four shots hit the back.

Omega duel2:240frames/8.192s, health28→19,390energy,66ammo.
Duel3:204frames/7.802s, health19→12,390energy,61ammo. All advance boss health.

Duel4:204frames/8.106s, health12→1,381energy,54ammo.


Duel5 kills firstOmega in24frames/0.655s. Full combat882frames uses22missiles
and loses9energy after intro; count4 at184785. After240aftermath frames,
`/tmp/finish-first-omega4` frame185025 B8D(3452,2196),381energy53ammo.
All1122frames independently match native in1.694s. Acceptedfight is permanent
`first-omega.txt`; next goal remains remainingOmegas, Queen andcredits.
B8B Left door190 → C0E, then C1E Left door197 → A66 returns to approach.


Return direction correction: C1E has **Right** openingY368–415; Left has
no opening. The pending route note inferring Left was wrong. One seek and80Left
stop at(3645,388); inspect exact edge data before another exit attempt. Door197
therefore arrives A68, not A66. Do not retry the solid left wall.


Return A68: two search targets toward A78 stop with no accepted frames.
Map inspection shows the useful route goes **right through A69 before dropping
into A79**; A78 is disconnected from A79 at the imagined lower seam. Start
remains frame186389 A68(2115,1668),375energy53ammo. Test A69(2320,1720).

A68→A69(2312,1716)→A79 Right(2512,1924) succeeds at186749. Door186
returns A:C6 and real12 selects table6, draining the lower fork.


Count4 dry fork confirmed: from A:C6, descend to AE6 Left, door04C→CDD.
CDF shaft exit is **C:FD Left**, Y3952–3999 (Sam3972), door0F2→B9B
(arriveB9A). At188017 Sam isC(3366,3962),375energy53ammo, nextLeft100.
B9A–97 is a four-screen hallway; B97 Left031→C:CA.

Dry-region hall reached via C:FD Left at188117 B9A(2732,2441).
B97 Left crossed at189329 into C:CA(2727,3213),372energy53ammo.
Next climb CA–BA–AA–9A; 9A Left028→C:EB and further climb toward C:AB.

C9A Left reached C:EB at190610, landedat190624(2982,3748),377energy53ammo.
The full5599frame return/drypassage segment is `to-omega-tunnels.txt`;
independent native replay running. Climb this second shaft EB–DB–CB–BB–AB,
then AB Left081 (Sam2692) loads plantbubble region andwarpsC:CD→C:CC.


Plant entrance C:CC reached192240(3288,3204),377energy53ammo.
All1616frames from the second shaft base independently match native in2.198s.
The plant shaft climbs CC–BC–AC–9C–8C–7C–6C. Its next exit is **6C Right**
Y1648–1695 (Sam1668), door0C5→C:BD. This direction is collision-confirmed.


Plant shaft climb accepts1984frames in four bounded partials plus88finalframes;
all strictly improve height, no health/ammo loss. C6C Right0C5 arrivesC:BD
at194324(3351,2948),377energy53ammo. Next C:AD Right0D8→F:C0; cross F:C0–C3
Right07B→C:3C, then descend C:4C/5C/etc to Omega corridor entrances.


C3C lower shaft: static seek1400 rejects unreachable lower save room. One
upward search was discarded. Inspection of active collision properties finds
C4C row26 (Y1232–1247), X3136–3247 is bomb/shot destructible (glyphs4C–4F).
Test from `/tmp/finish-omega-side-room4`,196010,(3148,1204),373energy53ammo:
Morph/Bomb and observe actual descent before claiming a route through its floor.


Ten-minute map review: the required exit is **C4C Right**, not down through
its spike floor. A static graph using active plant collision plus destructible
tiles and inclusive door conditions finds C4C Right→C4D Down→C5D Down→C6D
Left door0C6→F:B5; cross left throughF:B2 (door164 loads Omega) toF:B0 spawn43.
C4C right edge is ordinary openY1136–1183 (Sam1156); no bombing is required.
The spike-floor and upper-shaft experiments were discarded by restoring196010;
Select switches to Ice Beam before traversing the opening. The graph is a map
hypothesis until each connection is confirmed in normal play.

C4C Right succeeds196287 atC4D(3407,1177); side shaft descent reaches
C6D(3371,1657) at196503,369energy53ammo. NextLeft0C6→F:B5.

F:B5 entered196603(1476,2948) inMorph. Up/release/Up stands; westward
Screw traversal stops before FB2 left door164 at197562(541,2838),369/53.
Collision-confirmed mouthY2928–2975, Sam2948; align beforeLeft.


Second Omega (F:B0 spawn43) approached198020(140,2892),369energy53ammo.
Intro will be checked after250frames before firing, then bounded duel with
horizontal-only missiles. Success is count3 while retaining enough resources.

Native approach192240→198271 all6031frames passes6.899s. SecondOmega
duel1 selects174frames/8.307s:40→37health,369energy,50ammo (3 HP for3missiles; hit directions were not traced).


SecondOmega duel2 (oldscore)240frames/8.183s gives37→35HP,357energy48ammo.
Restore verified198271 entry for an efficiency experiment: Omega search now
rewards positioning behind its current facing and charges12000score/missile
versus10000/health, so a one-HP front hit alone is unprofitable, a three-HP back
hit is profitable. Actual kills always override the score to allow the final
remainingHP. Normal-button selection only; no World/native gameplay changes.
New driver `/tmp/m2-explore-omega-efficient`, session3772. Inspect three calls
before repeating any ineffective positioning loop.

EfficientOmega search1:234frames/7.726s,40→31HP,357energy50ammo.
Search2:102frames/7.859s,31→25HP,357energy48ammo. All five missiles hit
the back (15HP loss is the maximum possible for five shots).

Efficient search3:54frames/7.969s,25→19HP,357energy46ammo.

Efficient search4:42frames/7.979s,19→19HP,357energy46ammo; positioning
only, first call without health progress. Do not reset the failed-combat counter
for incidental coordinate movement.

Efficient search5:48frames/7.869s,19→16HP,357energy45ammo; health
progress resumes with one back hit.

Efficient search6:198frames/7.953s,16→13HP,345energy44ammo.
Map hypothesis for subsequent hunts: leave F:B5 Right030→C6D; climbC5D
Right0C2→F:D0, cross F:D3 Right152→B75, then B76 spawn4A. Return the
same corridor after defeating it, then C4D Left→C4C Up→C3C Left0B9→F:C3.
Cross left toF:C0 Left079→C:AD; **C9D Left0D0**→F:E5 then west through
F:E2 Left157→F:E0 spawn40 (last Omega). Each edge remains to confirm inplay.

Efficient search7:18frames/7.743s,13→13HP,345energy44ammo; first
position-only call since last health progress.

Efficient search8:42frames/7.760s,13→13HP,333energy44ammo; second
consecutive call without health progress. Inspect if next call fails.

Efficient search9:6frames/7.847s,13→13HP,333energy44ammo: third
consecutive failure. Inspection shows Samus remains in normal jump pose1
while Omega is in state2 with its back exposed; normal jumps cannot renew
Space Jump in air. Its missile line is below the enemy. Change approach:
land aroundX150 to reset the jump, then start a horizontal spin jump before
resuming search. SourceOmega state5 can be interrupted by crouching, but
currentstate2 is waiting for fireballs; no crouch exploit is needed here.

Landing45frames resets at(152,3028),333energy44ammo; Right+A18 starts
Spinpose2. Search10 then selects240frames/8.006s,13→10HP,321energy43ammo.
The changed approach restores health progress with one back hit.

Efficient search11:72frames/7.864s,10→4HP,321energy41ammo.

Efficient search12:6frames/7.905s,4→4HP,321energy41ammo; target still
in stunned spriteC4, first positioning-only call since last damage.

Efficient search13:36frames/7.952s,4→4HP,321energy41ammo, second
consecutive failed finishing call. Score inspection shows a front shot costs
12000 for10000 health benefit and is pruned even when it could set up the kill.
Change search policy at initial Omega health<=6 to5000/missile; keep12000
for healthier Omegas. This permits finishing shots without abandoning the back
hit preference during the bulk of each fight. Saved199432 atlast4hp.

Finishing-policy search14 kills in72frames/2.139s,4→0HP using4missiles,
321energy37ammo, count3 at199504. Total accepted combat1233frames uses16
missiles and48energy. All twelve non-finishing hits are back hits (36HP/12shots);
last4health is four front hits. Snapshot/journal exported after240aftermathframes.
Current driver `/tmp/m2-explore-omega-finish`, session7813; earlier3772/76049quit.

All1473 second-Omega combat/aftermathframes match independentnative in2.090s.
Native endpoint199744 F:B0(127,2996),321energy37ammo count3, noquake.

Return F:B5 Right030 confirms C6D at201405. Climb to C5D Right
(3528,1400) at201739; a Screw drop restores20energy to337,37ammo.
NextRight0C2→F:D0, then FD3 Right152 (Sam3460) into B75.

C5D Right0C2→F:D0 confirmed201839; FD3 Right152→B75 confirmed
203035(1337,1924),333energy37ammo. ThirdOmegaB76 spawn4A. Approach
toX1580 then hold horizontal+A through introduction to establish Spin and
move past its facing before the efficient duel. Inspect actual intro/health.


ThirdOmega search1:156frames/8.495s,40→34HP,324energy35ammo.
Subsequent bounded call results are retained in `/tmp/finish-third-omega-duel-log.txt`;
failed call at31HP stops after36frames, the next call resumes12HP damage.
Final search6.231s finishes at204741, count2,312energy23ammo.
Total combat1260frames uses exactly14missiles (13backhits +1fronthit),21energy.
All3737 approachframes matchnative in4.457s; combat replay follows.

All1500 third-Omega combat/aftermathframes matchnative in2.114s.
Count2 endpoint204981 B76(1653,1956),312energy23ammo. B75 Left151
usesSam1924; align nearX1295 before crossing toF:D3 for the final hunt.

Last-hunt return: B75 Left151→FD3, west acrossFD3–D0, align near
(21,3452) at206498 beforeLeft07C→C5D. Climb C4D Left (Sam1156) to
C4C, then C3C Left0B9 (Sam900), returning through F:C3 corridor.

C4D return climb reaches(3377,1239),332energy23ammo at207012.
A second seek repeats nearlythe same normal-jump apex (207108,3376,1239);
this is no traversal progress. Inspect pose1: A-only jumps cannot renew Space
Jump, and the next exit is above their reach. Land near3370 and deliberately
start a horizontal Spin jump before using the height controller.

Explicit Spin climb stops at207262(3357,1190), blocked by ledge. Map
inspection now finds rowY1184–1199 only openX3392–3519; atY1216–1231
there is also a platformX3392–3439. Go around the **right** end, then climb
and steer left aboveY1184. Search target(3430,1156) from savedledge snapshot.

Target3430 search only reaches3379,1190 and collects20energy (352/23),
not the exit. Geometry has a16-pixel channel between upper/lower ledges;
the search distance field models a small anchor, while standing Samus cannot
fit. Drop below the lower ledge, shift toX3448 (clear of its righttip3440),
then startSpin/climb1156 inX3440–3460. Do not retry the narrow channel.

C4D ledge bypass succeeds: dropRight70,land3448 (actual3429,1364),
Right+A20,Left6, thenSpinclimb1156 inX3438–3442. Column must remain
left of overhead platform atX3456,Y1312 and right of platform ending3440
atY1216; SamusX3440 clearsboth. At207655(3440,1156),352energy23ammo.
No damage in this bypass; navigate left aboveY1184 to the mouth.

C4D Left normal transition→C4C at207827; seek across upper shaft to
C3C Left reaches(3092,894) at208307,348energy23ammo (4spike damage).
Next0B9Left→F:C3 then crosswesttoF:C0 Left079→C:AD.

F:C3 westward traversal stalls at209007(397,3095) against hanging
columns inF:C1; the unsuccessful tail restores0acceptedframes. Collision
inspection shows ceiling posts atX384–399 downthroughY3159. Drop and
seek(40,3204) below their ends instead of repeating a high SpaceJump crossing.

Low crossing reachesF:C0(35,3204) at209415 unchanged348/23. Left079
returnsCAD(3491,2706); landat2756 andLeft+A10startsSpin before seeking
C9D Left (Sam2436) towardlastOmega.

C9D final entrance has the same two-ledge geometry as C4D, shifted1280
pixels down. Seek reaches(3379,2470) then cannot advance through16pxgap.
Use the already proven dropRight70/land3448/Right+A20/Left6 bypass and
climb inX3438–3442. StopatY2440 (upperplatformX3440–3487,Y2416), then
steerleft intoSam2436 mouth ratherthan forcing a taller jump under that ceiling.

C9D translated bypass succeeds210229(3352,2436),348energy23ammo.
Left0D0→F:E5 then west toF:E2 Left157 (Sam3716) into the last arenaF:E0.

Last corridorF:E5: west controller hits tallplantcolumn atX1392–1407
(at210351,1405,3749), restoresstale tail. Landed1408,3780 at210362.
Collisiondata shows a16px gapX1408–1423 between columns; startSpin and
climb3670 inX1406–1410 before crossingleft over the columns.

F:E5 spike floor interrupts the Spin start: Left+A10 costs4energy and
leavesnormalpose1. Changeapproach: selectIce, fireDown to destroy the
shot-destructible spikecap below, land on safe underlyingfloor, thenSpin.
This spends no missiles. Do not retry jump starts directly on the spikes.

DownwardIcecapclear succeeds: safe landing210408(1407,3796),344/23.
Right+A10 nowstartsSpin; boundedclimb3670 X1406–1410 succeeds in98frames
at210516(1410,3670) withresourcesunchanged. Seekwest towardFE2mouth3716.

Low/Spin corridor search reachesFE2 Left211428(544,3711),344energy23ammo.
Left157entersfinalarenaFE1 at211528(432,3718), Ice selected. LastOmega
isF:E0 spawn40. Completeintro withhorizontal+A, then selectMissiles.


LastOmega entry212048 FE0(127,3646),344energy23ammo selectedMissiles.
All7067 approachframes matchnative in7.771s. Initial five call results are
retained in tool log:40→31→22→16→10HP for10missiles, then two no-damage
calls at10HP in normalpose1. Knownfailuremode: reseton ground andstartSpin
insteadof spending a third expensive search at the same air pose.
Current213044(181,3719),287energy13ammo.

LastOmega reset gives10→7HP in72frames/12.060s. Two6frame searches
then give no damage (11.770/11.732CPU seconds). Sourceinspection identifies
C4sprite as the16-tick back-hit stun (C462), while Samus has lostSpin.
Use a known landing/Spin reset to let stunexpire and realign; keep12ammo.

LastOmega finalreset:228frames/11.748s gives7→4HP (275energy11ammo),
then54frames/2.097s kills for4missiles. Count1 at213517,275energy7ammo.
Total combat1469frames uses16missiles,69energy. Full per-call log is
`/tmp/finish-final-omega-duel-log.txt`;240aftermathframes reach213757.
AllOmegas are defeated, but Queen/larvae/hatchling/ship/credits and final
verification remain. Do not mark the game-completion goal achieved.

After lastkill: selectIce, exitFE1 Right156, clear/avoid spikecap before
longreturn. Fall-pose Downshot alone doesnotclear in time; landingthenRight+A
causes4spikedamage. A normal-jump Downshot8 and land600 thenRight+A18
restoresSpin at214229(615,3718),271energy7ammo; seekFE5Right1490,3716.

Lastquake finishesduringreturnat215125 (FE5Right1496,3716),271energy7ammo.
FE5Right07D→C9D then downwardsearch reachesCADRight3527,2692 at215361.
Next0D8Right→F:C0; pit isFC1 Down, bottomopeningX352–415. Door07A
loadsCaveA anddrytable6 at real09, WARP C74Down→C84.

Pit approach: seekfire384,3288 stopsat215613(147,3136), normaljump1,
then a secondcall accepts0frames. ColumnX160–175 startsY3160; normal
jumpapexfeet3164 cannotclearit. IcefiringbreaksSpin. Clear spikecapbelow
withnormal-jumpDownshot, land, startSpin, climb3120 inX144–146 (clear
verticalgap), thensteerrightovercolumn towardthepit. No more normal-jump
variants atthiswall; the failure is fourpixels of clearance plus absentSpin.

Pit cap cleared only when shot nearfloor: normaljump10Right+A, release1,
DownB8,land147→215721(147,3284),267energy7ammo. High shotfrom3136
missesfloor offscreen. NewRight+A10startsSpin; climb3120 X144–146 reaches
215882(144,3120) in151frames. This nowclearscolumnX160top3160.

Finalpit segment2589frames matchesnative in4.644s using the latest count6
battery mounted in bothcores (CPU states do not carry SRAM). In caveC84,
traverse down C94/CA4/CB4 Right0D4≤09→19B, warpC:DE Right→CDF.
CDF entered216998; land3492/startSpin217019(3920,3472),263energy7ammo.
Climb shaftDF–CF–BF–AF–9F–8F; **C8F Left0A9**, Sam2180, loads
CaveFirst background/solidity3/table4 andwarpsA:CFLeft→A:CE.

C8FLeft0A9 transition reachesA:CE at219131(3800,3204),263energy7ammo.
All2785frames fromfinalpit matchnative (timein `/tmp/finish-final-cave-first1.time`).
CaveFirst narrowpool corridor runsCE–C9; C9Left046→C:D8 (warpsCD9).
WalkboundedLeft acrossknownflatfloor, then alignSam3204 atleftmouth.

Secondwater corridorAB9–BD exitsRight044→CF8 at222703. Upwardseek
choosesnormaljumpapex222879(2208,3894), so resetbefore repeating:
land2208→3972 andstartRightSpin. The rightsideX2210–2220 clears the
left-projecting platforms; climb3716 thenseekleft towardCE8mouth.
Maptrace identifiesfinalsavecandidateA99 after nextwaterrow9E–9B and
CC7Left0E1→A99; this avoids exploring unrelatedbranches.

Thirdwater row9E–9B exitsLeft039→CC7 at224579. CC7→CB7Right0DB
warpsA97, arrivingA98; continueRight intoA99save (samecaveFirst table4).
Do not takeCC7Left16pxedge fromthe coarsegraph: the wideintendedroute
isup andRight. Upwardseekchoosesnormalapex3126 at224659, so land/start
Spin before continuing toCB7Right (Sam2948).

CB7Right0DB reachesA98(2100,2436) at225316. CrossA98Rightnormal
transitionintoA99; savepillar collisionglyphs10–13 areX2480–2495,
Y2440–2455. StandSamX2480,Y2412 andpressStart; nohealth/ammo losses
throughwaterapproach (263energy7ammo). Current225570Spin fromleftpool.

Finalsave at225908 A99(2480,2412),263energy7ammo;Startat225728
followed180saveframes. All6777water/saveframesmatchnative in11.185s,
including all8192SRAMbytes andfreshcores restoringcount1,Ice/Screw/tanks4,
max80 andallfiveAlpha/Omegadefeatflags C989,C98C,CA83,C98A,CA80=2.
Worldbattery `/tmp/finish-final-save1-world-battery`; nativepre-coldpair
`/tmp/finish-native-final-save1-0/1`. UpopeninginA99X2416–2447 leads
via037WARP F0C Up→F:FC (massivecavernbottomwaterpool); startSpinleft
andalign2420,2316 beforecrossing.

Cavern continuation: snapshot `/tmp/finish-final-cavern-entry1`, frame226213,
raw(3264,65492), map(3264,4052). The native 305-frame transition passes.
Navigation helpers now mask positions to the 4096px map only; RAM is untouched.
Objective: ascend the mapped open central cavern to the right ceiling passage,
then identify its refill route. Start Spin with horizontal+A from the water floor;
climb inside X3250–3260 to Y3100, inspecting each bounded segment. Success is
confirmed height gain followed by an identified ceiling door, not a partial seek.
Right ceiling is F:BD, X3440–3471, door17E WARP E:E3 upward into E:D3.
Climb reaches the queued transition at227930. Holding A for80 frames caused
an immediate return through E:D3's door1CE (F:AD), before reaching refills.
Discarded this80-frame continuation; replayed the accepted1717-frame climb
from226213 and saved `/tmp/finish-refill-door1`. Source upward transition moves
camera4px and Samus1.5px/frame; 36frames completes the camera from low72 to184.
Inspect then renew SpaceJump with a released A, instead of holding it throughout.
At227966 the entrance is complete, Sam(888,3536), Spin arc4E; climb3440
X886–890 succeeds124frames without returning. Seek832,3444 refills499energy
at228146; seek944,3444 refills80missiles at228258. Snapshot final-refills1.
Next: exit the same floor shaft, cross central cavern to F:BB (left opening
X2928–2959), door17C WARP D:51 upward into D:41. D:41 has free upward
scroll into D:31; door166 there loads finalLab. Map confirms broad shaft.
Refill departure: walking into the hole leaves pose7; jumping from the high
refill pedestal also reaches pose7 before the low doorway (arc passes128).
These two return variants are discarded. Floor-map evidence gives a lower
ledge beside the shaft, so start Spin there instead of the high pedestal.
If that does not retain Spin, accept the safe drop and bounded reclimb rather
than continuing to optimize this return indefinitely.
Refill return succeeded via lower ledge: seek864,3524 reachesSpin at(870,3515),
19Right crosses door1CE stillSpin. After32transitionframes, land3447 stops
on the Septogg atY2973, not the distant floor. RestartSpin and cross left.
F:BB17C reachesD:41 at229572; climb toD:31 at229857. Map D:31 has its
clear edge on the LEFT atY880–895, so door166 is a leftward background
transition, not evidence that the shaft continues upward. Seek to that mouth.
Egg shaft correction: E:21 cap glyphs50–53 have collision properties0 and are
solid; the egg is only a preview above the floor. The actual route is the16px
horizontal gap atY720–735 under it. Climb and two Up-shots did not open the cap;
all discarded. Source poseFunc_jump/spinJump cannot morph in midair. Return to
the nearby D:20 platform checkpoint (230875,126,548), enter as Morph via a bomb
jump, then use Spider contact if needed. No Spring Ball detour is required.
Success: Morph body in horizontal gap and movement toward E:22.
Morph entry success: from230875 Down/release/Down, Bomb1 then113wait queues
upward0FF at230994. Transition graphics loading means D08E clearing is NOT
sufficient to prove camera motion finished; D00E/cutsceneActive are needed.
At231056 Morph-bomb pose at(383,707), Down activatesSpider, Right attaches;
release thenRight crawls through underside passage. Metroid stinger spawn43
raisesHUD1→9 at231287 and freezes controls for138 AI updates;150wait finishes.
Right260 reachesE32shaft; neutral16 lands onplatform(627,804). A disables
Spider, Up/release/Up stands at231717. First larva isE33spawn44, then route
continues right acrossE34. Full resources retained. Trigger segment961frames
passes independent native comparison.
First larva E33spawn44 at231861, Sam761,908; manualRightIce shot missed,
then two bounded freeze searches reached overlap without freezing, the second
losing1HP. Inspection confirms generalVar(slot+7)=1 and C475=2: latched,
which excludes normal freeze reactions until bombed off. These three variants
are discarded. Search now penalizes latching and retains Ice-in-flight branches;
it had previously scored those like non-firing positions. Retry from231861,
not the latched state. No enemy/native logic is changed.
First larva: revised freeze search succeeds54frames to231915, noHP loss.
Two downward hits were awkward because Samus stood on the frozen larva and
platform geometry obstructed shots. Drop left to floorY964, standX781 and
Up+Missile finishes reliably at232136 (HUD8,499energy73missiles). Seven used,
five hit; one miss and one extra final held shot remain candidates for cleanup.
All849frames fromnesttrigger matchnative. For later larvae prefer a clear
sideways or upward firing line from a stable floor after freezing.
E34Right146 WARP D41→D42 brings secondlarvaspawn43 at232628,Sam548,1148.
D42 ascends toD32, thenRightD33 (thirdspawn42), thenUpD23 (fourthspawn41).
Second larva: two freeze searches (42 and24 acceptedframes,~12.3CPU s each)
stopped on the left platform, with larva trapped below the solid floor.
Waypoint660,1244 moved to the bottom floor but larva latched on arrival;
confirmed slot+7=1, noHP loss yet. No further freeze searches while latched.
Use the source's required Bomb unlatch, then aimIce upward during retreat.
This also exercises the normal latch/bomb mechanic rather than altering state.
Second larva defeated233599,428energy66missiles; all1463frames fromfirstkill
matchnative. SingleBomb attempts at bottom relatch/failed to release; holding
Bomb160 produces sustained blasts and confirms generalVar=0/C475=0 at233379.
Unmorph then18-frame freeze succeeds233398. The upward firing line required
SamX668, not660: enemy onscreen coordinates cannot be treated as Samus's raw
map origin. Source collision_projectileEnemies uses tileX/Y minus C206/C205;
use those exact scroll values and cannon offsets to align future shots.
After correction five missiles hit in65frames. Earlier repeated singleBombs,
missedshots and waits remain provisional cleanup candidates, separately logged.
Third larva D33spawn42: walk off left platform to(923,945), faceLeft and
holdIce32 whilelanding. Frozen234258 at(922,980). Select, wait20 for cannon
load, holdB65: five missiles/noHP loss, HUD6 at234344. Native745frames pass.
Fourth D23spawn41: firstUpIce whileairborne missed and endedSpin; recover
via left platform at(872,676), duel freezes in6frames234902. C206=08 and
enemyX=100 gives map-low collisionX108. Upward cannon offsets are14 facing
Left/18Right, so standSam862 (low94), faceLeft. Five missiles over65frames
then30 neutralflightframes kill at235023, HUD5,428energy56ammo. Native679
frames pass. D13Left0FA warpsE06 intoE05; nextlarvaeE05spawn42/E03spawn41.
Fifth E05spawn42 freezes from entrance crouch after standingIce missed its
lower flight line; five missiles, noHP loss, kill235574/native551frames pass.
Sixth E03spawn41 freezes12frames withduel, landsSam997,164 onrightplatform,
five horizontal missiles plus20flightframes kill236124/native550frames pass.
Seventh D00spawn47 isbelowrightplatform. WalkLeft50+20 dropsleftedge,
neutral12 thenRight1 aimsacross. Shooting atSamY189 is too high: falling cannon
collisionY=Sam+29=218, enemycenter235 (top224). It latched at236959,losing2HP.
Discard these24shotframes; replayto236935, wait4moreframes (Sam~197), thenIce.
Last larva D10spawn40 freezes237196 after a measured drop: Left40,wait16+6,
Right1,Ice24. Firstduel hits2; secondduel onlyrepositions84frames; a shortjump
hits1; nextduel only6positionframes. Dropping tolowerplatformY420 makesenemy
Y255 (offscreen), so projectiles cannot collide until jumping toscrollup.
That reaches1HP, but it thawsbeforethelastmissile andresets5HP at237481.
Discard this entire finishingattempt. Inspection: frozen collisioncenter(175,365),
standing cannonY=379 is too low fromledgeY356. Stayonledge, moveSam121,
shortSpinRightjump12 thenpulseMissiles whileapex alignsY361–373; no more
floor/offscreen attempts. Keep every accepted frame ordinarybuttons.


### Queen entrance: native raster diagnosis (2026-12-08)

The eighth larva is defeated at frame 237,293 by five actual missiles from two
short jumps; the quake finishes at 237,665. The 633-frame native comparison
passes with 428 energy, 36 missiles and count 1. All eight final larvae are now
verified. The twelve focused checks since the final save cover 11,757 frames in
26.288 seconds; the overlapping exploration window was 64.163 minutes at this
checkpoint (initial context reads unmeasured).

| Obstacle / attempt | Starting snapshot and state | Hypothesis and success condition | Wall-clock duration / cumulative obstacle time | Observed result and evidence | Next decision |
| --- | --- | --- | --- | --- | --- |
| Queen entrance, diagnosis 1 | Native pair `/tmp/finish-native-last-larva1`, frame 237665, count 1, 428 energy, 36 missiles | Trace the first differing register and interrupt sequence; identify the omitted native behavior before changing code | In progress; monotonic timer `/tmp/finish-queen-diagnosis-timing.json` | Existing focused check fails at frame 238646: SCY ($FF42) World 120, native 0. Queen LCD handler is original 03:7C7F through 00:0048; native scene driver currently invokes only 00:0040. | Compare transition state and raster writes on both cores, then implement the demonstrated missing behavior. |


| Queen combat, attempt 1 (World route only) | `/tmp/finish-queen-entry1`, frame 238806, Samus 3811,4004, Queen health 150/state 18, 428 energy/36 missiles | Observe the first neck extension from the floor, then stun the open mouth with a missile and enter as plain Morph Ball. Success is eating state 1 then pose 19; no native correctness is inferred. | In progress; overlaps the load-prefix verification | Source 03:772B/7785 and poses 00:0DF0/0E36 require stunned mouth contact in Morph Ball, then a new Left press to swallow. | Observe in bounded chunks and inspect the mouth actor before firing. |

Queen combat attempt 1 succeeds on World: at238979, open mouth actorF6 is
(114,71), Samus3819,4004. HoldB12 stuns it (health149, eating10) at238991.
Down3/release3/Down3 enters plainMorph; Left+A8 capturesSamus at239008.
Wait60 reachespose19/eating3. NewLeft3 then62neutral reachesstomachpose1B.
Bomb3, wait230 covers fuse, escape andvomit: frame239366 Queen119, Samus391
energy/35missiles. `/tmp/finish-queen-first-bomb1` and fullrecording retained.
This branch includes one20-energy hit while observing the closed first extension;
cleanup can avoid it later. Measured diagnosis/exploration elapsed so far:
11.219 minutes, overlapping native replay.
Load candidate1 failed at134147 (busy sandroom native frame overrun) after190.356s;
loading guard moved out of the hot dispatcher into a separate loading path.
Candidate2 fresh-SRAM prefix replay is running; no pass is claimed yet.

Post-bomb observation branch239366→239832 is discarded: standing through
projectiles and a randomly closed second extension lost60energy with no damage
to the Queen. Reload first-bomb snapshot; do not retain this wait loop. Next
combat attempt should use Screw Attack to avoid projectiles/closed extensions,
then land for a confirmed open mouth. One failed post-bomb observation variant.


Load timing candidate2 passes all238645 preceding frames from supplied count16
SRAM in344.091seconds, plus allfiveframes through238650 from the resulting
checkpoint. Existing replay.c and permanent comparisons are unchanged. The
separate loading dispatcher avoids the busy sandroom regression. Cartridge
SHA256 `8329cfb1bdab0c1df10cbfdfa2c1289e898fcfc3e214d5f61851a3fa5d010b64`, immutable `/tmp/finish-queen-load-v2.gba`.
Fresh native pairs `/tmp/finish-native-before-queen-load2` (238645) and
`/tmp/finish-native-queen-loaded2` (238650) belong to this cartridge only.
Elapsed diagnosis window at this pass: 14.285minutes,
including overlapping World combat exploration and verification. Queen scanline
interrupts remain unimplemented; do not infer Queen playfield correctness.

Post-bomb attempt2: reload239366 (391energy), stand and positionright, then
start Screw Attack as the spit projectiles approach instead of standing through
them. Success is surviving the projectile phase without its prior30-energy loss
and landing for a later open extension. Use bounded chunks and inspect poses.

Post-bomb attempt2 succeeds: stand, moveRight8, faceLeft1, wait26, SpinRight12,
holdA30 andneutral48 returns tofloor withoutprojectile damage. FaceLeft3,
Down3/release3/Down3 hidesunderclosedfirstextension; wait60 thenUp3/release3/Up3
andwait23 reachesopenmouth239604. Missile12, morph9, Left+A8 capture239633.
Wait60, Left3/wait62, Bomb3/wait230 finishessecondbomb239991: Queen88,
Samus374energy/34missiles. No damage betweencaptures; only17energy inside.
Snapshot `/tmp/finish-queen-second-bomb1` and fullrecording retained.

Raster candidate2 freshly reconstructs238650frames in287.674s, butfails238652:
native stops in translated00:031D waitingfor hVBlankDoneFlag afterSTAT wokeHALT.
Read-only ARM trace findsPC0800ADF2 repeatedly withDMGclock4504. Sourcewaitloops
00:031D/2C64 poll28clocks andmustyieldto laterinterrupts. Candidate4 adds this
yield and instruction-end pollingdelay; build4 succeeds andfreshreplayisrunning.
Candidate1 rasterbuild exceededIWRAM36bytes; begin_raster keptoutofinlining.
An accidentallystartedstale-ROM replaywasimmediatelycancelled, not counted asproof.
Candidate3buildfailedforThumbdivisionhelper; pollmodulus movedtoARMtiming.c.

Thirdbomb: firstextensionafterprojectiles isopenbelow100HP. RepeatScrewavoidance,
faceLeft3/wait17, Missile12 at240145 (mouth120,73), thenmorph9/Left+A8,
wait60/Left3/wait62/Bomb3. Queen57 by240490. Original230postbombwait
reaches240532 with20damage fromnextneck; cut42frames andresume240490.
Fourthcapture attempt1 fails: standingtoo farleft3803 letheadhitSamus;
firingduringknockbackstunsmouth at(117,75), too highforfloorMorphcontact.
Afterrecovering, Morph/Left+A16 hitsrighthead instead, losesanother20HP.
Discardbranchfrom240490. Attempt2: stayMorph andmoveRight to3819 first,
stand/faceLeft, thenfirelaterinextension so mouthreachesY78–80 as in allthree
successfulcaptures. Observable success: pose18/eating1 withnoheadcollision.

Raster candidate4 reconstructs238650frames in288.149s. Focusedentryfails238652
withSCY112/0. Unlikecandidate2, originalhandlernowruns: pointeradvancesfromAE
toB0, thenB1 onephysicalframelate. ARMcycleprofile (`/tmp/finish-queen-raster-profile4.log`)
provesoverrun: frame starts280919, firstSTATfinishes561764 (nextVBlank561792),
HUDSTATfinishes581603 andscene_frames583828. The Queen scheduler isROM-bound;
240kcycles fromscene_step tofirstSTAT. Candidate5 cachesLYCevents andplaces
onlytheQueen scheduler inIWRAM, movingtheinfrequentframepresentationlooptoROM.
This preservesIWRAMstackspace. Freshprefixverificationisrunning.

Fourthcaptureattempt2succeeds240586: MorphRight13 from240490, Up3/neutral3/Up3,
Left1, Missile12 stunsmouth130,80 butcosts10energyfromcollision. Wait44 toland,
Morph9/Left+A8 captureswith347energy/32missiles. Firstfailedvariant discarded.

Fourthbomb completes240904: Queen26, Samus330/32, fallingMorphafterescape.
Snapshot `/tmp/finish-queen-fourth-bomb1`. Fifthcaptureattempt1: repeatScrew
projectileavoidance (noHP loss) butwait14afterlandingislatebelow50health:
by241095 headisfullyextended,state4,mouthstillF6 butSamushit10. Low-health
neck advancesfaster. Discardfrom241088, sevenframesearlier; shootthere during
extension instead of waitingfor the normal-health timing. Onefailedvariant.

Queen defeat on World: fifthcapture firessevenframesearlier at241088 duefaster
low-healthneck. Stunsat127,79 with10damage; recover44frames, Morph9/Left+A10,
wait60/Left3/wait62/Bomb3. Health0 by241491, Samus303/31. Intentionaldeath
animationwait1000 ends242491, Queenstate16, bothcounts0, healthrefilled499.
Snapshot `/tmp/finish-queen-defeated1`, fullrecording retained. Five actual
missiles/fivestomachbombs. NativeQueenfight remainsunverified.

Queen exit attempt1: atcount0, FEleft uses19E→19F (inclusiveIF_MET_LESS0),
EXIT_QUEEN andWARP F:A9; leftarrivalshouldbeF:A8. ROMmapstillshowsbody,
butactualVRAMcollisionrows3944–3999 areclearedafterdeath. Do notplanusing
thestaticbodytiles. Stand, jumpLeft over32pxfloorstep to3972ledge, thenwalkleft
throughclearedbody toexit. Success: transition19F andnewbank/screenA8.

Queen exit succeeds: stand, Left+A36, Left60 reachesledge3693,3972; Left55+12
queues19F at242663. Wait160 completesgraphics andwarp:242823 F:A8(2264,2692),
499energy31missiles,count0. `/tmp/finish-queen-exit1` retained. Finalnest defeat
flags shouldnowbecheckedCA00/01/02/03/07 andCA41/42/44 (bankflushcompleted).
Hatchling route attempt1: F:A8→A7→A6 lowerhorizontalhall hasnodoorwarp;
staticmapandcurrentcollisionconfirmfloorroutelefttowardeggplatform. Advance
Left200, inspectposition/actors beforefurthermovement.

Hatchlingattempt1 overshotegg: Left200stalledat16pxstump2126,2708;
Left+A24 thenseek1710,2740 reached1720,2708 buttargetYwasinsolidfloor.
Inspectenemydata03:61C7: `42 A6 AC A7 FF` iseggspawn42,spriteA6 atF:A7,
world(1964,2727), notA6. AI02:7BE5 requiresonscreenXdistance<24,Y<16;
jumpingpastdoesnotactivateegg. Extendedenemycoordinate604wasnotreliablefor
thisinactiveNPC. Discardhatchlingbranchfrom242823. Attempt2: Left68 before
stump, Left+A24, seek1956,2708 onfloornearactualegg, theninspectcutscene/state.


Queen raster candidate 6: fresh prefix 238650 passed in 242.050 seconds
(including driver startup). Intro still fails pixels at 238681, but diagnostic
comparison reduces 372 differences to 34, all on row 112. Checked Queen state
and scroll registers match. The previous prefix process ended with SIGTERM;
its cause and exact duration are unknown; the successful restart is measured.
Candidate 7 fills each STAT table segment only until the next LYC event, rather
than overwriting rows which the next handler replaces. It also checks the live
STAT enable mask before delivery, because the exit script disables interrupts.
Fresh prefix reconstruction is running. No native Queen fight is accepted yet.

Hatchling attempt 2 succeeds on World: from Queen exit 242823, Left68,
Left+A24, seek1956,2708 reaches1978,2708 at243027 and freezes Samus for the egg
cutscene. Neutral160 completes hatching by243187: C41C=2 (active baby),
C463=0 (controls released), C465=1. Snapshot finish-hatchling-active1 and full
journal retained in /tmp. C462 is not the baby state; the symbol is C41C.
The return shaft in F:A6 is only x1632..1679 above y2592. A climb constrained
to1650..1710 stopped at2598; corrected seek1636,2520 reached2530, then
climb2400,1636..1660 reached1660,2399 at243962. No damage or ammo spent.
Door table confirms A6/96/97/98/88/89/8A/79/7A have no warp. F:6A uses053
(WARP A:58), F:77 uses1DF (WARP A:43), so the visible ship copy atF:76 is
not reached by assuming adjacency through the solidF:78 screen.

Hatchling corridor diagnosis: seek2110,2436 from243962 cannot find a connected
static path (distance1000000, zero accepted frames). Metatile7E expands to
four glyph64, the baby-clearable blocks; collision threshold69 treats them as
solid. The helper uses immutable ROM geometry and cannot plan across the
baby's dynamic clearings. Use bounded actual rightward inputs, inspecting
progress. Right80 reaches1784,2436; Right35 crosses the first column to1838.
This is a helper limitation, not an impassable game route.

Raster candidate7 prefix passes242.776 seconds; next39frames match through
238689. Firstpixel failure238690 has78differences atrows85–86. Native profile:
window-bottom update at185600cycles (physicalLY82, target84), body-bottom
update199141cycles (LY93, target92), framecomplete206659cycles. World trace
confirms body-bottomSCX takes effect atrow84; no assertion change is justified.
Candidate8 replaces03:7C7F with a native interpreter for the original STAT list.
A new original-ROM unit test runs16 token/palette cases and compares all WRAM,
residual stack bytes, register preservation and exact SM83 clocks (236–596).
All pass. Full ordinary-button replay through Queen exit is running.
The permanent target is `make -C gba check-queen-handler`.

World reaches ship exterior at248952 (3698,1492),435HP31missiles. The surface
return is the large U-shaped cavern F:49→19→1E→5E, all zero door indices;
F:76 is a different copy. The first plateau crossing lost64energy (cleanup
candidate); the second eastlow crossing lostnone. Ship spawnF:5E is0F, missile
refill, local08,C0. Atcount0 that pickup starts credits mode12.
Ship entry attempt1 landed to the right, walked under the hull, then jump and
standing were blocked by its floor. Collision inspection shows the roof hatch
is x3584..3599 at y1432; land with Samusx3584 through the hatch from above.
Discard this under-hull branch and reconstruct248502 from plateau snapshot.

Ship hatch entry succeeds on World: reconstruct248502 above ship, land3586
ends248922 at3588,1404 on right lip. Left3 thenLeft2 reaches3585,1405 falling
through the16px hatch. Neutral40 triggers mode12 at248967,3585,1452,435HP.
Snapshot finish-credits-trigger1 and full recording retained. No clock or RAM
was edited. Native candidate8 still fails pixel238690; the isolated handler
semantics pass, so inspect its actual physical deadline before another change.
Replay reconstruction now exports useful intermediate checkpoints for diagnosis.

Reference ending complete at261267: credits mode13, animation15, scroll-done1,
natural game clock02:48. Ordinary inputs from the supplied verified16-Metroid
save; fresh-file chain integration remains outstanding. The six segments from
237665 through261267 are now retained in verification/finish-game, explicitly
marked provisional World-only. New ending assertions compile, but have not yet
passed native replay. All8 nest flags in CA00/01/02/03/07 andCA41/42/44 are2
in the post-exit World dump.

Candidate8 profile reduces238690 to35 wrong pixels, allrow85. Its body-bottom
table update starts198468cycles atphysicalLY93, one scanline late. The fast
handler only saves673cycles here; the initial table fill still consumes9920.
Candidate9 bounds the initial fill too, using the firstLYC when STAT is enabled,
saving work on rows which later handlers replace. Full replay through Queen
exit is running with validated intermediate checkpoint exports. Candidate8b
freshprefix238650 passed295.604seconds; no full suite was run.

Candidate9 validates the full entrance and first98fight frames, through238904.
The fresh run fails pixels at238905 after328.185seconds. Updated assertions
(including baby state and Queen death/head fields) also pass those98frames.
The next frame profile shows the body-bottom update at198126cycles, physical
LY92 versus target79, and head-bottom217282 atLY108 versus94. Totalframe224639
fits; individual deadlines do not. Function profiling attributes39359cycles to
update_sprites,35354 to page03_71,13600 to page03_72 and25615 to the scheduler.
The hot page contains queen_writeOam's byte-copy loops.
Candidate10 accelerates the original neck/wall copy loops, retaining byte order,
registers, DEC flags, clocks and a VBlank-boundary fallback. Eight independent
World instruction fixtures (counts1/8/48/256, both carries) pass, as does the
fallback preservation check. Immutable candidate10 is /tmp/finish-queen-raster10.gba,
SHA2562735e6bad4afe2defb933a5c23be818e1ada69de44e86066f7a69fbc2019b3a7.
Fresh replay through Queen exit is running; no native ending claim is made.

Credits cleanup: World trace first entersfinalanimation15 at256691, wait7724
fromshiptrigger. Shortencredits to7844neutralframes, retaining120frames ofthe
finalhairanimation, ending256811. ReplayedfromshiptriggerCPU+SRAM snapshot:
mode13,anim15,scrollDone1,time02:48 allconfirmed. Removed4456unnecessaryframes.
Updatedpermanentcreditsrecordingandendassertion; nativecreditsremainunverified.

Candidate10 freshprefix reaches238905, fails238906pixels after267.229seconds.
The failed row's update begins182666cycles atphysicalLY80, target79. Diagnostic
continuation (not proof) first differs in Queen state at238980: C3AA B5/B4.
Using the actual missile button2 in the profiler is essential: this frame ends
at284925cycles, beyond280896. Neutral input on that same snapshot ends238991
cycles and would conceal the overrun. The first missile desynchronizes later
combat; do not treat later diagnostic damage/death as independent route errors.
Candidate11 accelerates03:721A wall-camera adjustment; eight original-ROM
count/delta fixtures pass, plus boundary fallback. Display preparation now
uses already-latched WX/WY and C3AC headBottom, and the final LYC135 HUD token,
to prepare immutable head/control/HUD entries before gameplay. Background SCX
still follows actual interrupts; palette ranges are updated only on changes.
This avoids waiting for CPU execution to determine values fixed at VBlank.
Immutable candidate11: /tmp/finish-queen-raster11.gba, SHA256
663e22d45fe51241c0097d4ea3e46348550a46d03ea3cefd84613c362ade5333.
Fresh replay through Queen exit remains running.

Candidate11 fresh replay still firstfails238906pixels, after504.241seconds.
Diagnosticfullfight reduces that frame to10pixels but first state difference
remains238980 at the first missile. More work is required before accepting any
Queen fight. Do not mistake the reference completion for a native pass.

Checkpoint strategy correction: investigate fresh boot from the already-verified
final-save SRAM instead of rebuilding238kframes from the count16save for every
native change. First trial omitted the post-load standing wait and stayed at
pillar; discarded. Trial2 waits60frames to leave pose13, then replays the305frame
cavern route. It reaches the original cavern endpoint (3264,4052 folded), bankF,
atfreshframe365. Continue validating the shorter ordinary-input approach.

Candidate11 actual-missile profile (frame238980, matching immutable ROM and
snapshot): begin_raster62550, first scroll update78171, gameplay82039,
body restore192697, head cutoff226940, HUD289426, frame end289860 cycles.
The 161-row head/control preparation costs15621 cycles before the first scroll
update and worsens the total. Full precomputation is unsafe: queenHandler and
queen_adjustBodyForCamera can change body palette/scroll during gameplay.
Next candidate restores bounded segment fills, retains wall adjustment, and
prepares only the fixed HUD rows when the preceding interrupt schedules LY135.
Success requires passing the first missile and subsequent full fight.
Cold-save shortcut attempts2 and3 failed in the first larva combat, even after
matching the global frame-counter phase with82 idle frames. Three failed variants
are exhausted; no more blind idle-offset retries. The route is not reusable from
that cold boot without a new verified combat recording.

While candidate12's immutable replay runs, source inspection identifies avoidable
per-block scheduler checks: the next STAT deadline cannot change between handlers.
Candidate13 moves ordinary dispatch into a loop bounded by that deadline, retaining
HALT/poll delays, live interrupt-enable checks, VBlank limits and original handlers.
This targets the measured33796-cycle scheduler cost on candidate10's missile frame.
Candidate12 uses segment fills plus early constant HUD; its replay remains separate.

Candidate12: fresh comparison fails pixels238906 after374.637seconds. Diagnostic
first state divergence moves to238981. The actual missile frame238980 now takes
281156nativecycles, still260 over the280896 budget. Scheduler costs33374cycles;
body restore table177568, head table213204, HUDtable279272. Early HUD avoids its
late display deadline but does not reduce the remaining scheduler work.
The reusable profile-native tool reproduced this trace from matching ROM/ELF and
snapshot. Its first O2 run exposed uninitialized mStandardLogger fields: zero
initialization removed the reproducible boot crash. Applied the same initialization
to the six existing verification entry points; comparison logic is unchanged.

Candidate13 fresh replay still fails238906 after449.369seconds. Profiling proves
that frame's raster updates are now early, yet10pixels remain atx152..153,y82..88.
OAM shows Samus's behind-BG sprites overlapping the Queen's front-priority wall.
The masks were built during VBlank OAM DMA before VBlank_drawQueen resets the
previous HUD scroll/window. First missile238980 now finishes272571cycles; next
frame238981 takes286597, with46552cycles in sprite work and11322 in background_mask.
Candidate14 defers Queen VBlank sprite setup until its registers/tiles are ready,
and generates promoted sprite masks once per actual STAT segment. Head WX/WY are
VBlank-fixed, so four small DMAs share one background-scroll source and omit the
redundant per-line head offsets. Success is pixel/state agreement through fight.

Fresh-file integration prepared (not yet run): check-finish-game extends the
existing first-hunt through fourth-quake chain, performs the supply loop/cold boot,
then all49 accepted ending segments. Four saved checkpoints branch through fresh
cores with SRAM equality and position/inventory checks, preserving both CPU and
battery for the original continuation. Audit found roof-gamma.txt duplicated1830
frames belonging to to-first-zeta.txt; trimmed that overlap. The concatenated
permanent recordings now match all256811 reference inputs byte-for-byte, SHA256
21fabf1689ca9863ec903e3a31274bbf73e85ac48142b4c6c1bd60df514d123b.

Candidate14 moves first pixel failure from238906 to238913 (293.366wall /292.337CPU
seconds). The remaining five pixels are stale masks: atx147,y71, current tile/map
and scratch data agree with the reference, but the mask update starts atphysical
LY84 after target79. The head window is fixed atVBlank, so head-only mask rows can
be prepared immediately and excluded from later segment work. Second missile frame
still overruns at293860cycles. Candidate15 moves the profiled mask and three Queen
services into IWRAM, displacing the1712-byte page00_22 (only712cycles in the earlier
missile profile), and prepares fixed head rows early. Prefix replay must check the
ordinary rooms after this memory-layout tradeoff; no full suite yet.
Candidate15 fits with STAT, OAM-copy and raster-mask routines in IWRAM; wall adjustment remains in ROM. Its immutable ROM SHA256 is ef4cb446ed689f5c428bb3a4dd992969e22971f75a3b742cd72f693a7d7c09e2.

Candidate15 passes through238915, failing14pixels at238916 after264.197wall /
262.994CPU seconds. Pixelsx152..158,y87..88 are a late head-window cutoff; the
original VBlank already fixed that cutoff, so candidate16 caches its control rows
and changes only the interval moved since the previous frame. It also tracks only
pending dynamic mask rows (fixed head rows no longer rescanned per segment), and
avoids rewriting the preprepared HUD at the last STAT event. Candidate15's second
missile frame still costs286839cycles; those redundant mask/table passes are the
next measured work to remove. Queen state still first differs238981.

Candidate16 reaches238923 before a587pixel failure at238924 (273.380wall /
271.866CPU seconds). Head-window errors are gone. Room scroll restoration begins
atphysicalLY97, target87; VBlank sprite setup costs52697cycles on that frame.
Second missile238981 finishes281876cycles (980 over budget); state first diverges
238982. Candidate17 caches the immutable160-byte OAM on the fast stack for all
repeated overlap/scanline passes, targeting that measured sprite cost without
changing the selected sprites, flags or pixels. The cache is rebuilt each update.

Candidate17 fresh replay fails238924 (560pixels), after282.638wall /281.363CPU
seconds. It passes through238923. Diagnostic state first diverges238984: the second
missile update238981 now fits at278576cycles; update238983 takes281857, skipping
the next physical frame. Frame238924 room-scroll table still starts200786cycles,
physicalLY94 versus target87. Matching ROM/ELF and passed237665/238806/238923
checkpoints are retained under /tmp/finish-queen-raster17.* and
/tmp/finish-native-raster17-frame*. The ROM SHA256 is
e2dad724136ef1eabee6bf54c5d44c88a42b885529a5bdb856db7115907d523f.
Diagnostic-only late pairs are /tmp/finish-native-pixel17-before238980 and
/tmp/finish-native-pixel17late-before238982; these have earlier pixel failures and
are not accepted gameplay checkpoints. Profiles: /tmp/finish-queen-profile17-pixel.log,
/tmp/finish-queen-profile17-shot2.log and /tmp/finish-queen-profile17-shot3.log.
No replay remains running. Native Queen completion remains unproven.
Measured window through this report: 56.332minutes; six fresh-prefix checks
sum 32.293minutes within that window. Initial reads and
first profiling before the start marker are unmeasured; smoke/unit checks were not
separately timed. No full suite was run. Raw timing: /tmp/finish-queen-turn-report17.json.
Next: address the room-scroll deadline separately from the whole-frame overrun.
The original VBlank list fixes split positions, but room SCX can change during
Samus movement; any early preparation must capture the value at the original STAT
event, including writes before that event. Do not assume the previous SCX is fixed.
Queen camera-adjustment loop03:71EE is another unaccelerated hot loop to inspect;
any helper must preserve original flags/clocks and interrupt boundaries.

## Candidate 18: neck camera loop

Starting evidence: candidate17's matching frame238923 pair; room restore starts
at200786 native cycles and update238983 takes281857. Hypothesis: the repeated
03:71EE neck camera loop contributes avoidable dispatch/memory work before both
failures. Replace only this original-byte-asserted loop, preserving all registers,
flags, writes and clocks, with fallback across STAT/VBlank and unusual pointers.
Success: original-ROM fixtures match, then an immutable fresh candidate advances
past238924 and the busy missile updates. Do not mix candidate17 states with18.

Candidate18's 16 new neck fixtures and STAT/VBlank fallback checks pass. Immutable
ROM b446de7545c571e0d2452a94a7f257c50ecf09d95196a4b135e486e6fdfa43ba is replaying.
While it runs, instruction profiling of matching17 shows16,594 native cycles in
sprite promotion's repeated later-object scans (of49,500 total sprite setup).
Candidate19 hypothesis: retaining only eligible foreground/promoted coordinates
while scanning OAM backwards preserves the same transitive overlap result with
less repeated filtering. No object ordering or masking rule changes. Success is
an improved measured deadline and unchanged World/native prefix comparisons.
Candidate19 immutable SHA256:
41571944998723376c0fa2a04e4d95d8f6df65657ab92dee45573e8ab76eef66.
The extracted old/new promotion code matches100,000 generated OAM fixtures at
both8/16-pixel heights and both mixed-priority settings (400,000 comparisons),
including clustered overlaps. Fixture source /tmp/finish-promotion-check19.c.
Native gameplay proof remains the separate immutable-build replay.
Candidate18 fresh replay took345.655wall/344.069CPU seconds; first pixel failure
remains238924, now444pixels. Matching profile shows room table196170cycles, LY91
(target87), saving4616cycles. Diagnostic state first differs240132 (C3CA2/0,
C3CB2/1), a substantial advance from238984, but native Queen health ends86 vs0.
Both diagnostic-only pre-failure pairs are retained as
/tmp/finish-native-diag18-before-{pixel,state}-{0,1}; no full ending proof.
Candidate19 passes through239432; firstpixel239433 (525pixels). Fresh replay took
386.357wall/384.654CPU seconds. Both18/19 diagnostic Queen state first differs
240132. This is not a physical overrun:18 updates240131/240132 take157385/154324
cycles. Original-ROM tracing finds the first branch difference at03:78D1's DIV
read: World49 vs native48. World starts that16-clock load at25848 clocks; native
has25848 after charging it. Investigate the16-clock accounting difference before
altering any random/gameplay outcome. Pre-state WRAM agrees except CF2E/CF8F sound
scratch and unused stack bytes. Head-only first differences areC3CA/C3CB.

Candidate19 pixel239433's actual key is01. The neck loop straddles the next STAT
and falls back for all12 iterations; run_queen regains control only after the
compiled page returns. Room table at201314cycles/LY95 is late for target85.
Need preserve interrupt timing while accelerating the safe prefix of that loop,
and/or reduce the separately measured6239-cycle sprite scanline admission pass.
Clock tracing localizes the missing16 clocks to VBlank return, not the handler:
World/native agree through01EC at3276 clocks; World next reaches031D at3408,
native3392. STAT woke HALT earlier, so VBlank interrupted LDH in the28-clock
FF82 poll. The scheduler retained interrupt entry delay but always resumed at
031D, dropping AND+JR. Candidate20 preserves the actual poll instruction PC,
registers and flags across VBlank, and completes the residual poll after STAT.
Success: original-ROM poll fixtures plus matching DIV branch and longer native
replay. Existing inputs remain fixed.
Candidate20's170 polling fixtures pass; immutable ROM
0173960a50439a936387f9b1999ee5ad5d80ec92960398c765818451a85a3da6 is replaying.
Candidate21 changes the neck helper's deadline path: bulk-process only complete
iterations strictly before the next interrupt, then preserve the exact next
instruction PC/flags/memory at the crossing. Generated entries cover every tail
instruction. This targets candidate19's12 slow fallback iterations and also
removes its page-sized STAT latency. Original-ROM tests must cover all864 clock
positions under both STAT and VBlank before any gameplay replay.
Candidate21's1728 neck boundary fixtures pass, alongside170 poll fixtures and
48 complete handler/OAM/wall/neck fixtures. The helper's WRAM accesses use its
validated address range directly; an initial host link failure from generic
write-service references was corrected before preserving or running the build.
Immutable21 SHA256:
01aef9f696624da999c1dfa0f1b9da720725be56e4f22434d6e3d02882158421.
The fresh replay exports239432/240130/240131 in addition to earlier milestones.
Candidate20's full Queen diagnostic passes all permanent nonpixel state checks
through242823; only76 frames have pixel errors. Hatchling364frames and the ship
return also pass from that diagnostic endpoint, but credits first differ249201.
These later checks are diagnostic continuation evidence, not an accepted ending.
Candidate21 takes352.784wall/350.947CPU seconds; firstpixel still239433, reduced
from529 to223pixels. Room restore193763cycles/LY89 remains late for target85.
All permanent state checks still match through242823;74 pixel-error frames remain.

Candidate22 targets two measured raster issues. Limit ten-sprite admission work
to the span of lines whose total sprite count exceeds ten;17's measured admission
pass costs6239cycles even with just one crowded line. Also prepare the HUD only
when the original pending display-list token is4. During the exit VRAM transfer,
LYC remains135 but the list pointer is already atFF: unconditionally preparing a
HUD incorrectly replaces the bottom8rows (768pixels across43frames). Success:
preserve all sprite admission decisions and advance the matching native replay.
Candidate22 fits after moving the144-byte sprite-fetch timing lookup to EWRAM;
the linker had reported96 bytes of IWRAM overflow. Immutable SHA256:
20cf1da728c7843fb53cee0bf8b384cf9a183e54795f736a4db3d5fc1506c847.

Candidate23 addresses the independently traced palette error at240840. Original
STAT enters onLY45 with body palette93; the write03:6E59 changes it to03 afterward.
Native's compiled block changed the palette before returning to the scheduler.
Add scheduling boundaries before direct stores to the three STAT-shared source
bytes (room scroll, body scroll, body palette), flushing preceding clocks and
yielding if STAT is already due. Clear the deadline during interrupt service and
outside Queen gameplay. This preserves the store's side of the interrupt rather
than special-casing the observed color or frame. Verify with a matching fresh
build and the original ordinary-input replay.

Candidate23 replay took705.226wall/592.498CPU seconds. It passes through239432;
the all-state diagnostic reaches Queen defeat and exit242823 with zero checked
state differences and38 pixel-error frames. The palette error240840 is resolved.
Candidate22's crowded-line optimization measured slower and will be reverted;
its independent HUD display-list fix is retained. The HUD digit investigation
also finds reference-core clock drift after SCX writes (first line462 clocks).
This is not authorization to insert a phase offset or relax pixel assertions.

Candidate24 starts from matching23 frame239432 and its measured late room-scroll
update197248 native cycles. Hypothesis: reverting crowded-range admission and
accelerating the original03:7200/720F camera actor loops removes unnecessary work
before STAT. Preserve original bytes, flags, clocks and residual CALL stack writes;
fall back before crossing STAT/VBlank or for unusual pointers. Success requires
original-ROM fixtures and a fresh immutable replay advancing past239433.
The preceding status-only turn made no implementation progress; this attempt
resumes the existing goal without narrowing its completion requirements.

Candidate24: all64 actor fixtures,170 poll and1728 neck boundary fixtures pass.
Immutable ROM SHA256 94f2d774ca9af6270df79decbe43eb90a904c3bb776156daa28565f4f8721137. Fresh prefix replay started.

Credits inspection (matching20 frame249200, ordinary neutral input): World writes
LCDC03 at05:58AD after2432 clocks, then exposes five LCD-off frames at72668,
142896,213124,283348,353572. It reenables LCDC at421456 and reaches mode13 on
frame249206. Native runs this entire transfer inside one scene_step and is still
busy after three physical frames; its displayed transition is black, World white.
Candidate25 hypothesis: dispatch prepare-credits through the existing LCD-off
loader, expose its elapsed-clock boundaries and white blank display, and replace
only the LCD-off credits clear/copy loops with bounded original-equivalent work.
No alternate route or gameplay state injection; correctness still needs a fresh
matching build and ordinary ending inputs. Build24 remains immutable and running.

Candidate25:48 original LCD-off partial-transfer fixtures pass. The first link
failed because variable division required an unavailable runtime helper; explicit
constant divisors fix the build and fixtures still pass. No stale ROM was run.
Immutable SHA256 2bbaabcc8e5558079b782a84e14c4c7411354c12d2bec9a788f366446e00ce45. Fresh replay started.

Candidate24 finished in339.562wall/338.201CPU seconds, firstpixel239433 (127pixels).
The room-scroll event advances from197248 to190562 native cycles (LY86 vs92),
but target85 is still missed. Full diagnostic has31 pixel-error frames and zero
state differences through242823. Frame239437 starts gameplay at76387 vs58682
because sprite preparation is heavier; its background_mask alone costs19816
cycles for the frame. This inspection changes the next optimization target from
camera loops to the renderer. Candidate26 hypothesis: compiling background_mask
in ARM mode reduces Thumb register shuffling in its measured hot geometry path.
Keep its logic unchanged and retain only if the matching fresh replay/profile
shows improved deadlines. Build25's independent credits replay remains running.

Candidate26 immutable SHA256 265e6c803056dd520485c40be0a2ee03887837c41207022a9675e2fb7cd9b1fe.
ARM background_mask is288bytes vs588bytes Thumb; fresh replay/profile pending.

Candidate25 fresh replay takes272.378wall/271.292CPU seconds and still fails239433.
Its Queen diagnostic retains31 pixel-error frames and zero state differences.
Hatchling and ship return match in diagnostic continuation; credits now pass the
five blank load frames through249205, then state differs249206. A matching profile
finds454701nativecycles in the restart update:311846 in00:3C's unoptimized SRAM
credits-text copy. That loop, rather than LCD restart timing, is the next target.
Candidate26 is rejected: fresh replay first fails113818 after139.355wall/138.712CPU
seconds. Isolated native mask fixtures (fresh cores, synthetic RAM and calls;
no imported executable snapshot) match all2048 values but cost271.16cycles/call
vs123.17 for24. ARM wrapper calls a Thumb helper in ROM. Candidate27 also compiles
the inner helpers as ARM, but costs208.34cycles/call; reject without long replay.
Its initial link overflow152bytes was resolved by relocating masked-sprite data,
but both ARM attributes and relocation are now reverted to25. Immutable27 kept
for the synthetic fixture evidence. Future renderer trials should run these
isolated call benchmarks before spending time reconstructing gameplay snapshots.
Candidate28 retains25 and accelerates only the measured LCD-off credits-text copy,
preserving SRAM, original CP flags/clocks and bounded loading chunks. Success is
original-ROM fixture agreement, then ordinary-input credits advancing past249206.

Candidate28 passes6 original credits-SRAM fixtures,48 VRAM transfer fixtures,
64 camera actor fixtures,170 polls and1728 neck boundary fixtures.
Immutable SHA256 3d6f0747f242c1dae5325601942951fc0693ec24bc8ed9ee7956ef751a508c56. Fresh prefix replay started.

Further24 inspection: on ordinary frame239437 C206 remains96 throughout native
execution; the room-scroll value was available before gameplay. The late table
write is therefore avoidable. The prior frame's body segment persists at the new
room boundary until STAT runs. Next hypothesis: prepare future room segments from
the original VBlank display list, and refresh pending segments on C206 writes.
Only token2 restores room scroll/palette93; token3 retains them; tokens1/4 end the
room segment. Keep original STAT execution, gameplay and all assertions unchanged.
The staging path must honor current list pointer and never rewrite already-
consumed segments after a later source write. This addresses the missed display
deadline directly; it does not guess a constant scroll or adjust game clocks.

Candidate29 implements future token2 staging and refreshes only pending
room segments after direct C206 writes. Immutable SHA256 c1c1d446e36f878963cbb4c673fd06ff0423fbaf41d727129b15462aeb355942.
Fresh gameplay replay and original-handler display-list fixtures pending.

Candidate29 staged rows match8 original-ROM display-list fixtures, including
chained tokens, repeated room/body segments and writes after tokens were consumed.
A temporary fixture compile typo was corrected before the test ran.
Candidate28 fresh replay takes375.151wall/373.460CPU seconds, firstpixel239433.

Candidate28 diagnostic still has31 Queen pixel-error frames and zero checked
state differences. Hatchling and ship return pass from that diagnostic endpoint.
Credits now pass state at249206, with a pixel-only mismatch: World black, native
white. The matching profile completes in255345nativecycles vs25's454701, below
280896, but present() still shows the LCD-off frame. Costs include99419cycles in
presentation/tile decoding,61725 in scanning credits text and50093 copying it.
The next credits change should combine scan/copy (preserving the F0 sentinel and
SRAM mirror), measure a small fast-memory loop, move invisible LCD-off tile decode
after the loading work, and present the restart's black screen before visible
scanlines. Do not insert a hardcoded frame skip or relax the replay assertions.
Matching28 restart pair: /tmp/finish-native-post-queen28-frame249205-{0,1}.
Profile: /tmp/finish-credits-profile28-restart.log; rendered frame artifacts:
/tmp/finish-credits28-restart-{0,1}.rgb.png. No accepted full ending yet.

Candidate29 replay takes474.411wall/433.671CPU seconds and still stops239433, but
only7pixels differ (x145..151,y77). Full Queen diagnostic now has15 error frames,
zero state differences: six sparse sprite-row errors, eight HUD digit artifacts,
and the known exit frame242654. OAM16 atx153,y86,tileF1,attrC0 covers the first
error row (8-pixel height, vertically flipped) and is promoted by the overlapping
foreground wall. Its room-dependent mask is generated after the deadline, while
the staged background scroll is correct. Candidate30 prepares pending room-mask
rows alongside the staged scroll, with the future window state from token3.
Retain pending flags until the actual STAT event so a later source update can
refresh the preparation. Preserve original RAM/OAM, clocks and assertions.

Candidate30 passes64 early-mask fixtures against the existing STAT renderer,
preserving pending flags, plus8 original-handler scroll/palette fixtures including
coordinate wrap. The common Thumb background_mask remains588bytes, avoiding the
26/27 compiler regression. Immutable SHA256 237507faa8f9231c15e79c37060eced9dfb4b41f2fbe4f6a8d5eccee5b33a1ec.

Exit242654 diagnosis on matching29: pixels differ only in Samus's pose, while
all160 display OAM bytes match after the frame. The main routine calls sprite DMA
at816 original clocks, after present(), at9590nativecycles (physicalLY167).
transfer_sprites unconditionally defers Queen DMA when ticks<4560, so this main-
loop transfer waits an extra physical frame. Candidate31 tracks actual VBlank
service and defers only transfers made inside it. The original model/OAM/clocks
remain unchanged. This corrects the observed stale pose without a frame-specific
exception; fresh gameplay comparison must verify it. Candidate30 remains running.

Candidate31 builds and the64 mask/8 original display-list fixtures pass.
Immutable SHA256 7f22e7254d90372979eca009f05225f99cb1bf60b344d494e908279001771d42. Fresh replay started.

Candidate30 fresh replay takes303.986wall/302.757CPU seconds. It fixes29's seven
pixels at room row77, but first239433 now has17pixels atx145..152,y69..73: extra
preparation makes the preceding head-cutoff mask late. The profile shows a second
prepare_queen_room call at24388original clocks even though C206 stays96. Candidate32
keeps31 and skips only that renderer refresh when the original store does not
change C206. The original store still executes, and real changes still refresh
pending rows. This removes measured redundant work rather than changing timing.

Candidate32 immutable SHA256 1aa6ae647b155811d946db016a6c592c3b6254135d9ea61b315c3b39b4eed6e7. Fresh replay started.

Candidate31 fresh replay takes378.883wall/377.140CPU seconds; firstpixel239433.
Full diagnostic has14 pixel-error frames and zero state differences. The exit
pose242654 is fixed. Candidate30's full diagnostic had15 error frames; early
room masks shifted the six native sprite errors but redundant refresh is still
present in30/31. Candidate32's matching fresh prefix is running (unchanged input).

Reference-core diagnostic: an isolated mGBA0.10.5 callback adapter caches SCXlow
at the original mode2 callback and corrects only the scheduled HBlank after the
original mode3 renderer returns. It changes no game RAM, native clocks or test
assertions. All64 old/new SCXlow combinations expose456+old-new clocks in stock
and456 clocks with the adapter. The ordinary recorded first-drift frame also
loses its erroneous462-clock line. Candidate31's corrected-core Queen diagnostic
has6 pixel-error frames and zero state differences: all8 HUD artifacts disappear.
The adapter is experimental, version-gated, rejects mode3 snapshots, and is not
enabled for default tests. Source/commands are in verification/tools/README.md.
A source-download attempt was denied by sandbox DNS; no escalation was attempted.
The adapter avoids replacing the system library. No full fresh-file proof yet.

Candidate32 takes480.940wall/438.659CPU seconds, now passes through239436 and first
fails239437. Corrected-reference diagnostic has5 native pixel-error frames and
zero state differences; stock additionally has8 HUD artifacts. First239437 has
four pixels atx145..151,y77 and28 atx3..60,y84. Its display list is1,76,3,84,2,135,4:
head cutoff77 precedes room restore85. The current preparation handles room-token2
rows only; the intervening token3 rows retain body scroll94 and are still stale.
Candidate33 generalizes preparation to all pending1/2/3 segments, retaining the
actual current scroll/palette for consumed tokens, and refreshing on changed
C206/C3A1/C3D2 sources. It also prepares those intermediate sprite masks using the
segment's captured scroll. The original handler, model state and clocks remain
unchanged. Success: original-handler fixtures and ordinary native replay past
all five remaining sprite/background timing cases, separately identifying the
stock reference core's eight HUD artifacts.

Candidate33 passes64 mask fixtures plus8 original-handler fixtures with body,
room and palette source changes after consumed tokens. Immutable SHA256 96ac8925946b9e59c00fd9a64ee7f08c6ea77a30e683b40ccbcc03316a9eff24.
Its fresh prefix uses the explicitly documented experimental SCX correction from
boot, with the original replay assertions unchanged. This tests whether the
correction preserves the earlier route as well as resolving the Queen HUD drift.

### 2026-12-08 continuation: measured comparison attempts

These runs boot the supplied verified 16-Metroid development battery; they are
not the final new-file integration. Prefix checks overlap the exploration work
and sometimes each other. Do not sum them as elapsed work time. Fixture runs,
profiling and diagnostic continuations were not separately timed in this turn.
No full regression suite has run.

| Attempt | Starting evidence | Hypothesis / success condition | Fresh-comparison wall / CPU seconds | Observed result | Decision |
| --- | --- | --- | --- | --- | --- |
| 24 | Matching 23 frame 239432 | Revert slow admission; accelerate camera actors | 339.562 / 338.201 | First error 239433; 31 Queen pixel-error frames, state matches through exit | Retain camera improvement; inspect masks |
| 25 | Matching 20 credits frame 249200 | Expose original LCD-off loading boundaries | 272.378 / 271.292 | Five blank credits frames pass; restart update overruns | Accelerate measured SRAM copy |
| 26 | Matching 24 mask profile | ARM mask wrapper should reduce cost | 139.355 / 138.712 | Earlier failure 113818; isolated mean 271.16 versus 123.17 cycles | Reject |
| 27 | 26 compiler output | Keep mask internals in ARM mode | No long replay | Isolated mean 208.34 cycles; output fixtures match | Reject before rebuilding gameplay checkpoints |
| 28 | Matching 25 restart profile | Bounded original-equivalent SRAM copy | 375.151 / 373.460 | Restart state matches; 255345 cycles; black/white display differs | Retain; fix display ordering next |
| 29 | Matching 24/28 room deadlines | Stage pending room scroll/palette | 474.411 / 433.671 | 15 Queen error frames; first failure only seven pixels | Stage sprite rows too |
| 30 | Matching 29 OAM and seven pixels | Prepare future room sprite masks | 303.986 / 302.757 | Fixes room row, delays preceding body segment; 15 error frames | Remove redundant refresh; cover intermediate segments |
| 31 | Matching 29 exit OAM trace | Defer only actual VBlank sprite transfers | 378.883 / 377.140 | Exit pose fixed; 14 stock errors, six with reference correction | Retain |
| 32 | Matching 30 unchanged C206 store | Skip redundant renderer refresh | 480.940 / 438.659 | Passes through 239436; 13 stock errors, five corrected-reference errors | Stage retained body scroll after head cutoff |
| 33 | Matching 32 display list and sparse pixel coordinates | Prepare all pending body/room segments; refresh changed sources | Running | Original-handler and mask fixtures pass; fresh corrected-reference prefix running | Inspect the live result before further changes |

The reference-core fixture independently verifies 64 SCX transitions against both
stock and corrected timing. Original handler/loading fixtures and raster fixtures
also pass with the experimental adapter. It remains opt-in and is not yet a full
fresh-file verification result.

Candidate33 corrected-reference fresh replay takes236.216wall/235.852CPU seconds;
firstpixel239437. All earlier route state/pixels match with the correction active
from boot. The full Queen diagnostic now has only2 pixel-error frames (239437,
240063), both144 pixels on HUD row136, and zero state differences. All five prior
body/sprite cases are resolved. Profile33's DMA0 arms at85137nativecycles, physical
LY1: preparing all future rows before enabling HBlank DMA starts the stream one
scanline late. Candidate34 moves preparation after DMA setup, leaving initial
rows ready before arming while filling future rows before their deadlines. This
changes ordering only; original clocks/state remain unchanged. The matching
profile must show DMA armed during VBlank and the corrected replay must pass.

Candidate34 builds;64 mask/8 original display-list fixtures pass. Immutable
SHA256 2e316c97afb3c25ed86516b25d52562a1559ff8f061273d5d7f2de2a45dbb8e9. Fresh corrected-reference replay started.

Candidate 35 targets the credits restart at 249206. Run LCD-off loading work before presentation so the restart is visible that frame, and copy through the text terminator in one pass. Check original-ROM transfer fixtures followed by the ordinary ending replay.

Candidate 34 passed the corrected-reference route to frame 242823 in 280.009 wall seconds. Hatchling and ship passed. The strict replay stopped at the known restart frame 249206. A separate continuation counted pixels to 256811 and found exactly one mismatching credits frame. The final mode, stage, scroll-complete flag, 2:48 time, and final pixels matched. The screenshot in evidence/ending-248.png shows the following neutral frame from the same matching ROM and endpoint. Candidate 35 passes the original-ROM loader fixtures and is under strict replay.

Candidate 36 uses the same bounded LCD-off transfer for Game Over. From the 37-Metroid branch, original mode 5 disables LCD at clock 520 on frame 4334, spends four frames in the clear/copy loops and enables it on frame 4338. Native previously reached mode 7 two frames late. Test the identical 36DE copy instruction sequence and both display transitions.

Candidate 35 passed the Queen prefix in 428.332 s and reduced the credits restart difference from the entire white screen to the first 16 rows. The game writes LCDC at physical LY213 in VBlank, but presentation waits through audio work until LY24. Candidate 37 presents at the actual LCDC enable write.

### Route cleanup at the Tower pillar and platform Gamma

| Obstacle / attempt | Starting state | Hypothesis and success condition | Result |
| --- | --- | --- | --- |
| Tower save waits | Verified World frame 77,572, count 13. Replay the accepted approach to the pillar before changing the inputs. | Remove stationary input after reaching the pillar. Require the saved position (2699,2668), count 12, 21 energy and 36 missiles. Then test the retained inputs through the next fight and ending. | In progress. |
| Platform Gamma sentry | World frame 125,580 at the energy refill. The accepted journal also reaches the right wall at 125,732. | Locate the actual sentry on the accepted route before cutting it. Require the same Gamma defeat, inventory and subsequent traversal. | In progress. |

The pillar contained three 260-frame neutral waits after directional inputs, before Start actually saved. Removing 256 frames from each preserved the pillar, the roof tank, platform Gamma, sand Zeta and count-6 save. The unchanged later inputs missed the final Alpha and eventually died; this 768-frame cut is excluded. World replay took 106.444 seconds. At the platform Gamma, the first 230 frames of the recorded 600-frame beam attempt include the approach to the ledge. A 256-frame stationary cut left four enemy HP (1.506 seconds). Selecting missiles at the start instead killed the Gamma 72 frames earlier but used 19 extra missiles. The following traversal died before the next pillar (1.247 and 10.310 seconds). These trials remain outside the checked recording.

The verified 364-frame neutral stretch on the return to the ship is the descent from Y around 330 to the hatch, at three pixels per frame. Cutting this fall would omit part of the traversal.

Removing exactly two neutral blocks (512 frames total) at the Tower preserved the final Alpha, all four Omegas, Queen, hatchling, ship and ending on World. The 61.654-second replay ended at the new frame 256,299, stage 15, with scrolling complete and the same natural 2:48 clock. Removing only the first 256 frames had missed the final Alpha (56.279 seconds). Those outcomes rule out estimating phase compatibility from the duration of a stationary wait alone.

In the initial supply loop, the first Start saved at X3756 and activated the original 255-update save-message cooldown (01:57F2). Shortening the following wait alone left the wrong save coordinates in SRAM (5.943 and 5.178 seconds). Omitting that redundant Start allowed the intended save at X3754 to execute 256 frames earlier. The resulting 8,192 bytes exactly match the prior supplied battery (SHA-256 `6466ca2e76e2cbab43f96cf0ed6f251be9456c5eace7bb5f98cdd1ae8a89b56b`, 5.068 seconds). The input changes were staged separately from the active replay.
