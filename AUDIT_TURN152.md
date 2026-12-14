# Full accuracy audit — turn 152

Reference: uploaded n-gon-master (current). All 11 JS files and matter.min.js
are byte-identical (CR-normalised) to the port's reference copies, so there
is no upstream drift; every gap below is in the port.

## Why the old 93% overstated accuracy
tools/project_audit.py measures PRESENCE (a C function exists under the JS
method's name) and CONSTANT FIDELITY (the method's numeric literals appear in
the reachable C). Both pass invented code that has the right name and numbers.
Every defect found in turns 140-151 scored 100% on both: the dead
simulation.isTimeDilated flag, the inverted Higgs mechanism, the invented
hydra arms, the shared mob id (all but one mob fell through floors), the
missing collision filters, and the static-block pairing.

## Dimensions measured
| Dimension | Result |
|---|---|
| Method presence (project_audit) | 426/460 = 93% |
| Constant fidelity (project_audit) | 88% |
| Techs present by name | 544/544; **7 corrupted names** (trailing JS comment captured: Banach space, beta radiation, cherenkov radiation, frame-dragging, metamaterial absorber, ternary, von Neumann probe) |
| Tech effects that do something in C | 480/544 = 88% (64 inert) |
| Techs whose effect changes state when taken | 416/544 (not all should) |
| Playable / training levels | 19/19, 15/15 |
| Community levels | 38/44 (missing: temple, biohazard, arena, soft, zenith, intervals) |
| Mob spawners | 135/138 live (spiker is dead in n-gon); missing slasherSpiderLeg, blockGroupMob, hallucinationMob |
| Mob property coverage (JS me./this. fields set in C) | mean 77%; 23 below 60% (noisy: shared helpers undercount) |
| Known reconstructions | roundwormBoss, roundwormBoss4, sneakBoss, sneaker, sneakyStriker, sniper, mortar (cloaking), dojo TacticalBoss, mantisBoss babies, finalBoss (33% property coverage) |
| To verify (low coverage) | laserLayer/laserLayerBoss, laserBoss, quasarBoss, snakeBoss, shooterBoss, grenadierBoss, launcherBoss, growBoss, powerUpBossBaby, hopEgg, bomb, hydraBoss2, tendrilBoss; spider slasherSpiderLeg substitution |
| Engine pair types resolved | 9/14: missing player-block, mob-block, bullet-block, bullet-bullet, mob-mob physical response |
| Self-declared gaps in C | 145 NOT PORTED, 48 FLAGGED, 13 "ports with", 7 stand-ins, 6 approximations (level.c alone: 75 NOT PORTED) |
| simulation.js | presence 62%, fidelity 30% |
| lore.js | presence 50% |

## Estimated behavioural accuracy: ~79%
Weighted by gameplay impact: techs 20% (~87%), mobs 20% (~78%), engine
15% (~65%), bullets/guns 15% (~85%), player/fields 10% (~80%), levels 10%
(~80%), simulation/loop 5% (~50%), power-ups 5% (~92%). Range 75-82%.

## Re-planned work to reach 95-100%
| Phase | Turns |
|---|---|
| A. 7 corrupted tech names (+ test every name against the JS) | 0.5 |
| B. Engine: player-block, mob-block, bullet-block, bullet-bullet, mob-mob; physical mob-player push | 3-4 |
| C. Mobs: 3 missing + 10 known reconstructions + verify 14 low-coverage | 6-9 |
| D. Levels: 6 community levels + 75 level NOT PORTED | 4-6 |
| E. Techs: 64 inert effects + 21 tech NOT PORTED | 3-4 |
| F. Bullets/guns: grapple catching, smelting, exponential growth, 4 NOT PORTED | 1-2 |
| G. simulation.js + lore gaps | 2-3 |
| H. Re-audit with this composite after every phase (built into each turn) | - |
| I. 3DS build | 3-5 |
| Total | ~23-34 |
