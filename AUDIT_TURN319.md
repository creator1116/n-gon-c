# Accuracy check, turn 319 (re-runnable)

Run: tools/measure_port.py, tools/project_audit.py, tools/stub_gaps.py 60, the NOT PORTED marker list
(grep), the 15 absent tech fields, then the independent checks: the suite, NGON_TD_DUMP + check_tech_desc.js,
NGON_LORE_TRACE + check_lore.js (YES and NO), NGON_POOL_STRESS, the divide-by-zero sanitizer build.

## Found and fixed this turn
- addResearchToLevel picked among every mob SLOT (mobCount, a high-water mark) instead of the living array
  (n-gon's mob[] is spliced): a research could land at a dead mob. Its header also still claimed it unported.
- spherical harmonics: n-gon's m.harmonicShield becomes harmonicAtomic (the FULL field range); the C kept
  harmonic3Phase (an oscillating max). And the shield loop pushed DEAD mob slots (charging energy).
- mobs.maxMobBody: the C used a fixed 40; n-gon resets 40 each level, interferometer 20, gravitron 25; the
  mass limit x0.4 with isHideHUD; the player's mob-bullet blocks used the pool size instead of the cap.
- cosmogonic myth (5-minute power-up gift) and not a bug (a tech 10 s later) were empty.
- Stale markers corrected (intervals / underpass, isHideHUD, entanglement, descriptions, choiceLog).

## Verified correct (flagged by the tools, false positives)
stub_gaps' 38: ported with a stale "not translated" comment (reaction inhibitor, open-source, dark matter,
Majorana, adiabatic healing, pair production, technical intelligence, extruder, plasma ball, inductive
charging, Bells theorem), or display only (mass-energy's remove, aperture, irradiated drones' HUD, palantir /
motion sickness's camera, blur / hue-rotate / brightness, pop-ups). The 15 "absent" tech fields: never
assigned in n-gon (read as undefined: infinityEdge, isAmmoSword, isStabSword, sizeIllusion, soundSword,
squirrelFx / Jump, isCasimir, isUpgraded, isEndLevelPowerUp), C-named methods, or dead (choiceLog).

## OPEN GAPS (real, by size)
1. The WIRE system (tech "filament", tech.js:5944 class Wire, ~320 lines; reachable at frequency 1) and its
   four dependants: chitin, mycelium, fiber optics, world line (they call tech.wire.setPhysics()).
2. TESTING MODE: the T toggle (not above difficulty 5), simulation.testingLoop, 11 key commands, setCheating.
3. Smaller, each to verify against n-gon before porting: fabrication's re-roll (isRerollBots),
   isResearchReality's world switch, three techs' requestAnimationFrame re-roll / refund tails (tech.c 3876 /
   3944 / 3963), isAddBlockMass's expand chain, player.restitution 0.9 (tech.c 7435), heals on the map turned
   to Casimir (tech.c 787), isThrowBlocks + crouch (player.c 2076), eigenstate, myBall's death, mob hull
   rescale on Body.scale, the gear level's reshaped hulls, randomLevelBoss's explicit boss lists, one level's
   bosses / starting power-ups (level.c 4570), bodyRect's property argument, tlinat's procedural maze.
4. Browser-only by nature (noted, not portable): planetesimals / tamagotchi (a second window), encryption's
   effect on name lookups, cosmogonic myth's tab, pop-ups' alert, the URL build loader.
