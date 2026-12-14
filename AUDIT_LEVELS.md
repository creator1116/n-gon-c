# Level audit (turn 234): n-gon's level.js against the C, call by call

Method: for each of the 92 registered levels, every spawn.* / level.* /
powerUps.* call kind in the JS level function (comments stripped) is counted
against the C level function plus its helpers (`<name>_...`); and every JS
call with literal coordinates is matched to a C call of the same kind at the
same coordinates. Counts cannot see loops or differently named C helpers, so
each finding needs a look; the coordinate match is exact.

## FIXED in turn 234
- gauntlet: PLACEHOLDER spawns replaced by n-gon's (pickList[0] mob, the
  difficulty-scaled group loop at random positions, the boss at
  (5750, -600), the secondary at (4125, -350)); no extra
  setMobTypeSpawnOrder; no "demo block".
- the pacifist branch (`mobs.mobDeaths < levelsCleared`) is FALSE in n-gon
  (mobs.mobDeaths is never assigned); the C counted deaths: final and reactor
  now never take it.
- biohazard: 4 debris; downpour: the toggle's 4 mobs; interferometer: starting
  power-ups, boss, research; testChamber: its 50/50 boss; stronghold: the
  Bodies.circle map piece (16 vertices, from Matter) and the propsDoor door;
  tunnel: 2 size-30 heals; matterWave / superBall: their own geometry.
- powerUps.addResearchToLevel() was missing in 23 levels (placed where the JS
  has it: last random step, or before furnace / superstructure's trailing
  chooseRandomPowerUp, ngon's boss section, islands' heal).

## OPEN: partial ports (need dedicated work)
- yingYang: DONE in turn 235 (the C's version existed under yy_* names, which
  the sweep missed; it was largely invented and has been rebuilt).
- trial: DONE in turn 236 (its waves existed under trial_* but were wrong:
  rebuilt; see PORTING_GUIDE turn 236).
- subway: the stations (144 randomMob calls, portals, boosts, doorMaps,
  movers, centipede bosses, tetherBoss4).
- diamagnetism: DONE in turns 236-237 (mobs; the challenge setup, back zones,
  checkpoints, the hit -> respawn rule, force fields by bounds, the portall
  portal, custom's order).
- labs: IN PROGRESS. Turn 238: the assembly (V8's sort for rooms and
  columns, the re-roll loop, door sides), outline() (its right wall was the
  up-down size) and outlineUpDown() (missing), the closure lists
  (doCustom / doCustomTopLayer), and enter 0 (lasers, toggle) are 1:1. The
  remaining variants: turn 239 made exit 0-1 and empty 0-2 1:1. STILL
  labs: ALL 11 room variants are 1:1 (turns 238-241): enter, exit 0-1,
  empty 0-2, loot, upDown 0-3. Not ported: the three background gears
  (drawn Body.create compounds; check whether they collide) and
  announceMobTypes (display).
- level.rotor: REBUILT in turn 240. sewers and flocculation REBUILT in turn
  242 (6 rotors per branch each; the sweep's 12 / 14 counted both
  branches). Turn 243: interferometer (6 / 6; its flipped map's
  rotors corrected), basement (none in n-gon: commented out), lock (2 / 2,
  with its two `Math.random() < 1` draws) done; vats' driven rotor done in
  turn 244 with the vats rebuild.
- vats: REBUILT in turn 244 from level.js, quirks kept (see the guide).
- level.elevator: FIXED in turn 249 (n-gon's body and density, setPosition
  semantics, isUp start, add / removeConstraint).
- Level mirroring (turn 245): the flip is now decided by n-gon's seeded
  generator per run (populateLevels), and flipHorizontal no longer toggles the
  flag. All levels' flip logic compared. office's done (turn 246). The
  other three are PARTIAL PORTS, to rebuild from level.js:
  * reservoir: REBUILT in turn 247 (both versions; see the guide).
  * warehouse: REBUILT in turn 248 (both options, both versions).
  * highrise: REBUILT in turn 249 (locks, toggles, both versions).
- Seeded generator users still on other RNGs: spawn.setMobTypeSpawnOrder's
  tier / bossTier seededShuffles (the C samples with Math.random),
  simulation.js:851's seededShuffle(level.constraint).
- `array.sort(() => Math.random() - 0.5)`: V8 TimSort is emulated by
  level_v8SortRandom (verified against Node, 200 cases). Still to switch:
  testChamber's Fisher-Yates loop (level.c, "sort(() => rnd - 0.5)"),
  subway's stationList, and the other level.js sites (powerUpPos, xPos).
- level.flipHorizontal(): the JS calls it per level; the C flips centrally
  with a 50% draw. Compare which levels can flip and when the draw happens.
- display-only calls (trainingText, announceText, announceMobTypes):
  confirm none draws Math.random.
- powerUps.directSpawn in the training levels; level.rotor / spinner /
  button / laser / chain / drip / hazard counts lower in some levels
  (stereoMadness hazards 14/0, drips 5/0; vats; flocculation / sewers rotors
  12/2; gravitron buttons 12/6; factory movers 12/1; substructure lasers
  12/9).
- house's propsDoor bodyRect; tunnel's secret-room sequence; run's
  addResearch (inside a branch); reactor's addResearch (no spawn calls in the
  C level function).

## The full count table after turn 234
```
levels with a call kind the C has FEWER of: 65
  subway          spawn.randomMob 144/72; level.portal 11/0; level.boost 11/0; level.doorMap 8/0; level.mover 6/0; spawn.centipedeBoss 5/0
  labs            level.spinner 12/0; level.button 10/0; spawn.randomGroup 8/0; powerUps.spawnStartingPowerUps 6/0; level.laser 5/0; powerUps.spawn 5/0
  diamagnetism    spawn.sniper 9/0; spawn.stabber 7/0; spawn.pulsar 6/0; spawn.hopper 5/0; spawn.pulsarBoss 4/0; spawn.focuser 3/0
  stereoMadness   level.hazard 14/0; level.drip 5/0; spawn.spawns 1/0; powerUps.directSpawn 1/0
  yingYang        spawn.debris 7/0; spawn.spawnStairs 2/0; spawn.sneaker 2/0; powerUps.spawnBossPowerUp 1/0; spawn.dmgToPlayerByLevelsCleared 1/0; spawn.sniperBullet 1/0
  dungeon         spawn.dmgToPlayerByLevelsCleared 9/1; powerUps.endDraft 5/0; spawn.sniperBullet 1/0; powerUps.showDraft 1/0; powerUps.spawn 1/0
  nailGun         powerUps.directSpawn 9/0; level.trainingText 3/0; level.announceTextTraining 3/0; level.door 1/0
  temple          spawn.dmgToPlayerByLevelsCleared 6/0; spawn.seeker 3/0; powerUps.spawn 9/7; spawn.grenade 1/0; spawn.focuser 1/0; spawn.constrainAllMobCombos 1/0
  flocculation    level.rotor 12/2; level.announceText 1/0; level.announceMobTypes 1/0; powerUps.spawnStartingPowerUps 1/0; level.flipHorizontal 1/0
  superstructure  spawn.bodyRectCorner 5/0; level.boost 4/0; level.announceText 1/0; level.announceMobTypes 1/0; spawn.bodyVertex 1/0; powerUps.spawnStartingPowerUps 1/0
  vats            level.drip 3/0; level.portal 2/0; level.chain 2/0; level.hazard 4/3; level.rotor 1/0; spawn.blockDoor 1/0
  fire            level.trainingText 5/0; level.announceTextTraining 5/0; powerUps.directSpawn 3/1
  factory         level.mover 12/1
  biohazard       powerUps.spawn 5/0; spawn.shield 2/0; spawn.constrain2AdjacentMobs 1/0; spawn.historyBoss 1/0; spawn.bomb 1/0; powerUps.spawnBossPowerUp 1/0
  sewers          level.rotor 12/2; level.flipHorizontal 1/0
  grenades        level.trainingText 4/0; level.announceTextTraining 3/0; powerUps.directSpawn 2/0; spawn.nodeGroup 1/0
  reservoir       level.spinner 4/0; level.announceText 2/0; level.announceMobTypes 1/0; powerUps.spawnStartingPowerUps 1/0; level.flipHorizontal 1/0; level.boost 2/1
  gauntlet        spawn.blockDoor 3/0; spawn.nodeGroup 3/0; spawn.lineGroup 2/0; spawn.starter 1/0; level.flipHorizontal 1/0
  office          level.announceText 4/0; spawn.spawnStairs 4/0; powerUps.spawnStartingPowerUps 1/0; level.flipHorizontal 1/0
  superNgonBros   powerUps.spawn 3/0; spawn.grenade 2/0; spawn.shield 1/0; spawn.bullet 1/0; powerUps.spawnBossPowerUp 1/0; spawn.randomSmallMob 15/14
  gravitron       level.button 12/6; level.addToWorld 2/0; powerUps.spawnStartingPowerUps 1/0
  matterWave      powerUps.directSpawn 4/0; level.trainingText 2/0; level.announceTextTraining 2/0; level.door 1/0
  shotGun         powerUps.directSpawn 4/0; level.trainingText 2/0; level.announceTextTraining 2/0; level.door 1/0
  superBall       powerUps.directSpawn 4/0; level.trainingText 2/0; level.announceTextTraining 2/0; level.door 1/0
  ace             spawn.dmgToPlayerByLevelsCleared 5/2; level.chain 2/0; powerUps.spawnBossPowerUp 1/0; spawn.constrain2AdjacentMobs 1/0; spawn.hopper 1/0
  crimsonTowers   spawn.dmgToPlayerByLevelsCleared 5/0; powerUps.spawnBossPowerUp 1/0; spawn.constrain2AdjacentMobs 1/0; level.nextLevel 1/0
  hold            level.trainingText 4/0; level.announceTextTraining 4/0
  throw           level.trainingText 4/0; level.announceTextTraining 4/0
  mine            level.trainingText 4/1; level.announceTextTraining 4/1
  furnace         level.announceText 2/0; level.announceMobTypes 1/0; spawn.bodyVertex 1/0; level.spinner 1/0; powerUps.spawnStartingPowerUps 1/0
  missile         level.trainingText 2/0; level.announceTextTraining 2/0; powerUps.directSpawn 4/2
  zenith          spawn.orbital 2/0; spawn.shield 1/0; powerUps.spawnBossPowerUp 1/0; spawn.mapRectNow 1/0
  substructure    level.laser 12/9; level.announceText 1/0; level.announceMobTypes 1/0
  trial           powerUps.spawn 3/1; spawn.randomLevelBoss 1/0; spawn.secondaryBossChance 1/0; powerUps.addResearchToLevel 1/0
  warehouse       level.announceText 2/0; level.announceMobTypes 1/0; powerUps.spawnStartingPowerUps 1/0; level.flipHorizontal 1/0
  crouch          level.trainingText 2/0; level.announceTextTraining 2/0
  deflect         level.trainingText 2/0; level.announceTextTraining 2/0
  heal            level.trainingText 2/0; level.announceTextTraining 2/0
  jump            level.trainingText 2/0; level.announceTextTraining 2/0
  stack           level.trainingText 2/0; level.announceTextTraining 2/0
  throwAt         level.trainingText 2/0; level.announceTextTraining 2/0
  turbine         spawn.grenadier 2/0; spawn.pulsar 1/0; spawn.stabber 1/0
  walk            level.trainingText 2/0; level.announceTextTraining 2/0
  interferometer  level.addToWorld 2/0; spawn.secondaryBossChance 1/0
  movers          level.transport 2/1; level.button 1/0; level.elevator 1/0
  dripp           spawn.blockDoor 2/0; powerUps.spawnStartingPowerUps 1/0
  highrise        level.announceText 2/1; powerUps.spawnStartingPowerUps 1/0; level.flipHorizontal 1/0
  pavilion        level.announceText 2/0; level.announceMobTypes 1/0
  skyscrapers     level.announceText 2/0; level.announceMobTypes 1/0
  arena           spawn.dmgToPlayerByLevelsCleared 1/0; powerUps.spawnBossPowerUp 1/0
  soft            spawn.dmgToPlayerByLevelsCleared 2/1; powerUps.spawnBossPowerUp 1/0
  initial         powerUps.spawn 2/0
  dojo            spawn.grenadier 2/0
  lock            level.rotor 2/0
  run             powerUps.spawnRandomPowerUp 3/2; powerUps.addResearchToLevel 1/0
  tunnel          spawn.exploder 1/0; spawn.randomMob 2/1
  harpoon         level.trainingText 2/1
  archipelago     level.button 1/0
  clock           powerUps.directSpawn 1/0
  islands         level.chain 1/0
  ngon            spawn.bodyVertex 1/0
  reactor         powerUps.addResearchToLevel 1/0
  rings           level.announceMobTypes 1/0
  testChamber     level.flipHorizontal 1/0
  towers          spawn.bodyVertex 1/0
```

- spawn props: DONE (turn 250; turbine's door in turn 251).
- Object-count gaps found in turn 250 (to rebuild):
  * stereoMadness: REBUILT in turn 252.
- Hazard kinds: FIXED in turn 252 (every hazard by n-gon's query method).
  * turbine: REBUILT in turn 251.
  * superstructure, archipelago, substructure: FIXED in turn 253.
  * gravitron: FIXED in turn 254 (both builders, frame-31 flip, control
    field survives, velocities kept).
  * interferometer: REBUILT in turn 256 (on level_verticalFlipAndRemove).
  * ace: REBUILT in turn 255.
  * spawn.slasher: REBUILT 1:1 in turn 257.
- vertexCollision domains: check every C sword / laser against its spawn.js
  domain (cloak-aware or not): spawn.js 3142, 3415, 3868, 6348, 6563 include
  the player unconditionally.
  * (gravitron's 12 buttons are its two builders' 6 each; substructure's 12
    lasers are 9 + one of 3: both explained in turn 253.)

- level_buildByName consumes random draws before calling the level function
  (found in turn 251 while testing turbine's draw order): compare with what
  n-gon's level start draws before a level's own code.

## Beam / sword enemies (turn 258 audit; spawn.js)
- REBUILT in turn 259: laserBombingBoss, laserTargetingBoss, pentaLaserBoss.
- REBUILT in turn 260: revolutionBoss, historyBoss, slashBoss (laser_ray_damage retired).
- APPROXIMATE ray tests: FIXED in turn 261 (laser, quadLaser, laserScanBoss
  with its two lasers); Body.rotate's anglePrev fixed in 13 spawners.
- Domains: DONE in turns 262-263 for stinger, softStinger, stingWinger,
  slasher2 / 3 / 4 (rebuilt: they were inert), laserBoss, laserLayer(Boss),
  orbital; spiker is dead code in n-gon. Turn 264: laserBaby, slicer,
  slasher5, stagBeetleBoss done. Turn 265: trainBoss2 and beetleBoss
  rebuilt. Turn 266: trainBoss, spawn.mine checked and fixed (bounceBullet
  matched). Turn 267: the sweep (below); hopsploder fixed.
- MOB SWEEP, CORRECTED in turn 268 (turn 267's ranges were wrong: laserBoss,
  hopMotherBoss, historyBoss checked and fine apart from hopMotherBoss's loop
  bound). Turn 270: kingSnakeBoss rebuilt; spiderBoss / 2 / 3 fine. Turn
  271: centipede / caterpillar / larva / mayfly (one builder) and blockBoss
  done. Turn 272: myriapodsBoss, pitcher4 (it was inert), iceBlockBoss and
  panpsychism done. Turn 273: the nine accelMag enemies read (one real
  mismatch: tendrilBoss3, rebuilt). The spawn.js sweep is complete. Open:
  subway stations (myriapodsBoss's only caller). (stabber delegates to spawn_stabber_ex: fine; trainBoss /
  trainBoss2 counts include their tracks; spawnStairs and
  randomMobByLevelsCleared are utilities.)
  accelMag with several assignments in n-gon, each to read: zombie,
  hopMotherBoss, bigSucker, tendrilBoss3 (setup 0.0004 in n-gon, 0.0002 in
  the C), historyBoss, laserBoss, slashBoss, sneakyStriker, sniperBullet.
  mantisBoss's accelMag fix has no test yet.
- Display-only Math.random draws: NOT a fidelity issue (unseeded); see the
  turn 268 note.
- Stamp order: RE-VERIFIED in turn 269 (33 stamp-first; the 2 damage-first sites are n-gon's own). FIXED in turn 262 (21 sites checked: 18 reordered, 2 kept as
  n-gon damages first, the stinger's invented stamp removed); the stinger and
  the ship's collideMob also ported. (orbital_do's hit test: done in 263.)

- ACCURACY RE-ESTIMATED in turn 274 (PORTING_GUIDE.md "Turn 274", tools/measure_port.py):
  engine 97, mob 92, powerup 85, spawn 94, bullet 90, tech 75, player 88, level 92,
  simulation 58, lore 12, index 35; project 86 (line-weighted). Biggest open area by far:
  tech.js (113 effect stubs, 156 remove stubs, 86 partial allowed checks, 93 dead / absent hooks).
- TECH (turn 275): 8 of the 34 empty effects ported, 2 empty in n-gon, 3 waiting (Lie group: Casimir;
  archetype / aberration: techHistory), 21 display-only. Next: the 76 tech hooks set but never read by C
  gameplay, then the 79 partial effects, 156 removes, 86 allowed checks.
- TECH HOOKS (turn 276): mob.death() rebuilt (14 hooks + 3 fixes). Next: mob.damage() (isChatter,
  isMobLowHealth, isNegAura, energySiphon), then simulation.js (isEnergyRecovery, isHealthRecovery,
  isQuantumEraser, isZeno, overfillDrain, cyclicImmunity), player.js, bullet.js, powerup.js, level.js hooks.
- TECH HOOKS (turn 277): mob.damage() and simulation.js's six done (plus the checks ephemera, which
  was missing almost entirely). Next: player.js, bullet.js, powerup.js, level.js, index.js hooks.
- PLAYER HOOKS (turn 278): throwing (tokamak x3, group throw, static block) and perfect brake done.
  Left: the wormhole field (5 hooks), isHookDefense, isLaserField / isLaserLens, isExtruder,
  isAltRealitySpawn; then the SKIN system (m.resetSkin and the skins: coyote, ledge grab, movement
  parameters; 17 tech effects call it) and m.eigen (eigenstate / entanglement / normal mode).
- PLAYER HOOKS (turn 279): the wormhole field (5 hooks) rebuilt; isAltRealitySpawn; the alternate-reality
  flags. Left in player.js: the grappling hook + isHookDefense (b.harpoon), isLaserField / isLaserLens
  (b.laser), isExtruder (the extruder hold), the skins (coyote, ledge grab), m.eigen.
- TURN 280: b.laser completed; the grappling hook field (b.grapple, hook defense); laser field / lens; the
  lens mechanic. NEXT (weapons): the laser gun's modes (beam splitter, collimator, history, wide beam),
  b.grapple against bullet.js (partial), then the other weapon hooks.
- TURN 281: the laser gun's modes (beam splitter, collimator, history, wide beam, the pulse variants) done.
  NEXT (weapons): b.grapple against bullet.js (partial), then the other weapon hooks.
- TURN 282: b.grapple rebuilt. NEXT (weapons): the remaining weapon tech hooks (rivets, needles, ...).
- TURN 283: weapon hooks (shotgun x7, nail gun rivets / needles, iceEnergy, isNeedleIce, isExponential,
  isTargeting). Left in bullet.js: the spores gun's sticky pod (isZombieMobs, isSporeGrowth) and the
  radioactive drone.
- TURN 284: the sporangium (isZombieMobs, isSporeGrowth, spore colony, isNonStick) and the radioactive drone
  done. Bullet.js hooks: none left dead. Open in bullet.js: the plain drone's power-up branch and its
  body-array shift; the dojo's vanishing blocks (isNonStick) come with the dojo loop.
- TURN 285: the drone's power-ups (effect bug), pauseEjectTech, the choice screen's content layer, the
  description generator (<br>). Open: gun descriptionFunction texts, 181 dynamic tech descriptions.
- TURN 286: skins (resetSkin, parameters, the mech ledge grab, isGrabEnergy, isGrabFireRate, the 19 tech calls).
  Open: scaleInvariance (player-body scaling), eigenstate (m.eigen).
- TURN 287: player resizing (geomScale, torsoDeform) and the scale-invariance skins. Open: eigenstate (m.eigen).
- TURN 288: eigenstate (m.eigen) and m.death (immortality, game over). Open: the throw code's m.eigen branches.
- TURN 289: entanglement, the plasma torch (b.plasma, the extruder hold, the plasma ball) rebuilt.
- TURN 290: austerity, amalgam, zeitgeist, brainstorm, vanishing duplicates. Left: the sword level's tech, the digital pet.
- TURN 291: stub gaps batch 1 (77 statements; damage multipliers, bots, recomputes). Left: 128 stubs by hand.
- TURN 292: gun-upgrade stubs (43 functions). Left: UAV and the non-gun stubs.
- TURN 293: stub gaps batch 3. Left: optical amplifier, strange loop, assimilation, ersatz, Lie group, archetype / aberration (history), the wire techs.
- TURN 294: assimilation, ersatz, optical amplifier, strange loop, Lie group (merged Casimir). Effect/remove stubs: only the deliberate omissions remain.
- TURN 295: the 86 allowed() ported (none left returning true).
- TURN 296: all 14 random-order sites match n-gon (4 Fisher-Yates replaced; setMobTypeSpawnOrder rebuilt, seeded).
- TURN 297: undefined-vs-0 sweep: mine sentry refund and spore lockedOn / follow fixed.
- TURN 298: trial flake explained (4 bosses wipe n-gon's own hook), suite repeatable, mine refund tested.
- TURN 299: community maps setting; intervals ported. Open: underpass, subway stations.
- TURN 300: subway runtime + station 0 + doorMap; buttons use the player's bounds. Open: subway stations 1-9.
- TURN 301: subway stations 1-9 generated 1:1 (branches, guard, bosses, tiers, devices). Open: underpass.
- TURN 302: underpass skeleton (unregistered until its mobs exist). (body_add_compound, a convex hull, has no other callers.)
- TURN 303: underpass wire / sniper / laserEM; seePlayerFreq 0 no longer traps. Open: restoreBoss + projectiles, then register underpass.
- TURN 304: restoreBoss part 1 (constructor, do, field mirror). Open: harmonic3Phase, pilotWave, gun + 7 projectiles, 3 mobs, onHit, orbitals; then register underpass.
- TURN 305: restoreBoss part 2 (gun 10/12, 6 projectiles, lasers, laserMine, drop, seeker, orbital). Open: doLongitudinal, pulse, railGun, harmonic3Phase, pilotWave; then register underpass.
- TURN 306: restoreBoss done; underpass REGISTERED; % 0 and Poly-overrun crash classes fixed; soak test. Open: level.dungeon's own mob copies; lookFrequency modulo audit.
- TURN 307: the dojo's level.custom + its own vanish + the missing spawns. Suite clean under the divide-by-zero sanitizers.
- TURN 308: live descriptions: 142 templates + 122 functions (110 techs, 12 guns), Node-verified 366/366. Left: 69 by hand.
- TURN 309: live descriptions 310 (Node 498/498). Left: 5 UI menus, 4 animated junk, NFT, and a short hand list.
- TURN 310: descriptions done but the 5 menus, rule 30 / 90, NFT; random's and boost's loops; MAX_POWERUPS 64 -> 512 (n-gon caps at 200). Node 537/537. Audit: the other pool sizes against n-gon's real counts.
- TURN 311: pools sized against n-gon's guards and a 94-level stress run; 0 drops. Look later: 7381 draw effects alive at once.
- TURN 312: pause model + inputHTML actions; isLost in descriptions. Next: start / end of a run, settings, the title flow.
- TURN 313: localSettings, difficultyMode string semantics, setDamageAndDefense (was never run), isHideHUD gameplay, splashReturn. Next: storeTech / entanglement, the ending.
- TURN 314: entanglement, the lore tech's count, the final boss's ending. Left in game flow: key bindings, techHistory, personalSeeds, experiment mode, the null level's lore.
- TURN 315: experiment mode model, techHistory (archetype/aberration real), NFT seeds, key data. Left: the null lore level and the conversations.
- TURN 316: lore runtime + level.null's conversation start; chapters 0-1 (Node-verified lines). Next: chapters 2-4.
- TURN 317: lore complete (7 chapters; 5 was wrong); Node-verified traces 160/160 and 169/169.
- TURN 318: 22/22 mutants caught after [437]; draw-effect peak is n-gon's real load; orbital/dynamo foundPlayer + Query.region fixed.
- TURN 319: accuracy check (AUDIT_TURN319.md): 5 fixes, stale markers corrected; open: wire, testing mode, a short list.
- TURN 320: new n-gon release imported (reference/ngon-latest); tools/ngon_update.py + ledger; UPDATE_REPORT.md; PC build compiles (debug viewer); 2 latent bugs (UB in interferometer buttons, tetherBoss table type) fixed.
- TURN 321: PC version playable (run flow, choice screen, HUD, pause, controls, font8x8 text, fixed 60 Hz); autoplay smoke mode with screenshots.
- TURN 322: PC rendering faithful to n-gon's draw code (player skin, mob fill+stroke, level themes via tools/gen_draw_ref.py, palette, bullets, drawList, cursor, field emitter arc, orb icons); m.color reset bug; hsl/transparent/#rrggbbaa colours.
- TURN 323: laser drawing 1:1 (dashes, reflectivity, lens glow, thick-beam caller styles; draw-queue alpha + dashes); a duplicated draw-queue loop removed; cosmetic randomness on its own stream.
- TURN 324: fields' drawing via the draw queue (polygons, difference blend, frame desaturation): m.drawRegenEnergy meter in every field (+ the regen-only-at-or-below-max FIX), cloaking meter, fieldMeterColor per field, drawField for emitter / assembler, standing-wave discs / ellipses, negative-mass difference disc, the rewind's grey world + indicator, cloak rings. Screenshots confirm emitter + meters; standing-wave discs and negative-mass disc NOT YET visible (to diagnose).
- TURN 325: renderer dropped every fill over 32 vertices (now 1024 + ear clipping for concave paths); difference blend falls back per pixel (SDL software refuses custom blends); draw-queue entries layered by normalLoop phase (the map over the fields, as n-gon); time dilation's rewind 1:1 (the C never restored the player; drained before checking; reset the drain on release), m.history recorded in m.move, grabPowerUpEasy. Tests [440]; mutant BT1 caught.
- TURN 326: pilot wave (field ellipse exclusion, energy outline, fieldPhase, pickup flash; FIX: bullets ride the field), wormhole (hole tunnel + ends, aiming preview with continuous dashes, pickup flash), plasma ball (radial gradient, zaps + flash, crackle, outline; FIX: isControlPlasma steering), plasma flame wiggle (one width, cosmetic stream); renderer: polygon difference, radial gradients. Test [441].
- TURN 327: grappling hook (rope with its bow, glowColor, hook spike, powerUpDamage outline, isHookDefense range circle) and perfect diamagnetism (held + free field, isPerfectBrake range) drawn; test [442] for pilot wave's bullet carry (mutant BU1 caught). FOUND, not ported: the grappling hook's Up-Up-Down-Down ground pound (m.fieldEvent: needs key events).
- TURN 328: m.fieldEvent plumbing (every keydown incl. repeats, as Web event.code, to the current field; key logs persist like n-gon's field objects); Matter.Query.ray with width (rectangle + SAT, [...map, ...body], sort by position.y); the grappling hook's ground pound 1:1 incl. the (energy && A) || B precedence. Test [443] (4 checks); mutants BV1, BV2 caught. FOUND: 9 other fields' key combos unported.
- TURN 329: the nine other fields' keydown combos 1:1 (standing wave ratio cycle, diamagnetism slide, negative-mass pull, assembler mode cycle, plasma lightning bolts, time-dilation rewind toggle, cloaking radius toggle, pilot-wave block, wormhole ceiling teleport); fieldUpgrades[6].isRewindMode / [7].smallFieldRadius persist like n-gon's field objects; FIX: normal time dilation's grab range 200000 (was rewind mode's 600000). Test [444] (10 checks); mutants BW1-BW3 caught.
- TURN 330: diamagnetism's blocking graphics (lightning, jittered outline, wedges); FIX isThrowBlocks+down mechanic (was missing) with its highlight; cloak = frame mask (destination-in + clip) as a background ring; grapple hit flash (follows the hook by id) + grabBlocks fades (destroyBlocks is dead code in n-gon); FIX plasma ball explode() (was empty: ~20 frames of damage) + gradient; extruder isWave/isBranch, radius 0.01, n-gon's degrees-on-radians test, the wave line; PC: no pause overlay at death. Test [445] (4 checks); mutants BX1, BX2 caught.
- TURN 331: level.custom / customTopLayer split: LevelField logicLayer / drawLayer / drawFn; normalLoop and timeSkip run layer 1 after m.hold (21 per-level top fields had run BEFORE mobs / the player: a gameplay-order fix); tools/gen_level_layers.py maps 518 level devices to their layers by type ordinal (positive evidence only); door and button draw(); test [446]. Measured: 18 device types (182 ctx calls), the levels' own drawing 5,345 ctx calls.
- TURN 332: level devices drawn: laser (both kinds, + the damage flash), boost (both), elevator moveOnTouch (+ FIX: its missing second half: snaps, bottom glow, the player-touch trigger, time-dilation boundary), toggle, doorMap, mover, drip (FIX: was stroked at width 0, invisible; runs in its draw layer); buttons' own colors (17, generated); two registration-order fixes. Test [447]. NOT YET: hazard modes, portal, wind, fizzler, transport, texts, constraintPopUp, mover drawFast, elevator drawTrack, drip colors.
- TURN 333: hazards drawn (optical / pool / heat) + FIX isOn (dripp's toggle switches its laser walls: was ignored); portal (both colours), fizzler (beam drawn during time dilation as n-gon; + destroy flash), transport, wind (+ particles); n-gon's vector font (tools/gen_font.py, 26 glyphs; Path2D moveTo / lineTo / bezier / ellipse / arcTo) and announceText / announceTextTraining / inGameText (the C's were EMPTY; one shared path as n-gon). Test [448] (3 checks). OPEN: the touch-elevator test does not pass yet (level_elevator returns another index; the fix is unverified). NOT DONE: constraintPopUp (HTML), mob.js's inGameText caller.
- TURN 334: ROOT CAUSE of the failing elevator test: level_elevator returned the BODY index; labs (its two touch elevators) and grenades used it as a FIELD index, so labs gave elevator_moveOnTouch to an unrelated field and its elevators never ran moveOnTouch. Now returns the field index; test [448] elevator check restored (mutant BZ1 caught). tech.isChatter quotes (33, generated from mob.js) as in-game text, test [449].
- TURN 335: the levels' static decorations. tools/gen_level_decor.js (Node + acorn) reads level.js and lifts every canvas call in level.custom / customTopLayer whose arguments and styles are constants (consts and lets of the level function included) into src/level_decor_gen.h: 813 draw ops in 142 tables, per level, per layer, per flip (`if (simulation.isHorizontalFlipped)` branches), split into `before` the devices and `after` them (ponytail: two buckets, n-gon interleaves exactly). Coverage: 2,083 of 3,480 ctx sites in those closures (59.9%); the rest are animated or state-dependent and still need hand porting. tools/check_level_decor.js runs level.js in a vm sandbox with a recording ctx, builds each level, calls its closures and requires the generated ops to appear in order with identical arguments: 900 ops matched, 0 mismatched, 20 unverified (crimsonTowers' customTopLayer: its build throws in the sandbox). Canvas ignores unparsable styles: vats' `"rgba(0, 0, 0, 0.3"` keeps the `#444` before it (both tools model this). C side: DecorOp interpreter in level.c (moveTo / lineTo / closePath / rect / arc; fill, stroke with dashes running on across corners, fillRect, strokeRect), new DQ_PATH queue entry filled by scanline with canvas's nonzero rule (all subpaths together, so overlapping translucent subpaths blend once). Test [450] (8 checks); mutants DC1-DC8 caught except the negative-sweep arc branch, which no level uses.
- TURN 335 (found while checking the screenshots): simulation_main_cycle, the loop the PC build runs, never called level.custom / customTopLayer, so no device logic, exit check or level drawing ran in the PC game. It now runs both at n-gon's positions with the draw layers set (the field's drawing in the hold layer). Suite unchanged (all pass). Also: css_color read #rgba as #rrggbb (17 of n-gon's colours), space-separated rgb() and named colours (red, orange, crimson ...) wrong; tools/check_css_colors.sh checks all 768 literal colours in n-gon's JS: 0 mismatches. ASan/UBSan run of the suite: one global overflow (interferometer_probe_buildFlipped did not reset its arrays), fixed.
- TURN 336: one frame loop. simulation_main_cycle is now index.js cycle() (timers, cycle++, m.cycle++, clearNow, simulation.loop(), microtasks) and simulation_normalLoop is simulation.js normalLoop line for line: gravity, Engine.update + its ground-sensor events (normalLoop had skipped them), wipe, controls, move, look, camera, level.custom, powerUps.do, `if (!m.isTimeDilated) mobs.loop()` (the PC loop ran mobs during time dilation), m.draw, m.hold (was run BEFORE the controls, ahead of the mobs; normalLoop and timeSkip called m.holding instead), customTopLayer, fire, bulletRemove, gated bulletDo, drawCircle (was after the ephemera), runEphemera LAST TO FIRST and only those present when it starts (the C ran first to last and ran ones pushed mid-loop), then startGame's checks (it sits at the front of n-gon's array, so it runs last). simulation.camera() ported: edgeZoomOutSmooth (and the renderer's scale divides by it) and n-gon's mouseInGame formula (the C used player + offset). Removed m_death_check, a C invention that killed the player below y 6000 every frame ahead of n-gon's fallCheck / fallMode. timeSkip / timePlayerSkip: Engine.update's ground events, m.hold. Tests: run_cycles kept; tests that called normalLoop directly now go through normal_frame() (the counters belong to cycle()); a bug there ran normalLoop once inside a 60-iteration loop. Test aim setups now settle the camera (aim_settle: m.look's smoothing) since aim follows n-gon's camera. Test [451] (5 checks); mutants LA-LF caught. ASan/UBSan clean.
- TURN 337: tools/measure_port.py rewritten: per-file gameplay % and drawing % measured from the code, plus PROJECT. Units = methods of n-gon's top-level objects, named array entries (fields, guns, techs), top-level functions. C functions are attributed to units by <object>_<method> name, the JS reference in their header comment, name parts / distinctive entry words / uniquely-owned nested names, then by callers. Gameplay = lines of units with an attributed C function (strict: 0 if that C carries NOT PORTED); drawing = sum per unit of min(JS draw emits, attributed C draw emits) / JS emits, the levels' generated decorations included. tech.js gameplay from its stubs (empty 0, partial 0.5). --units FILE.js lists every unit; --unattributed lists C draw calls credited to nothing; --gaps keeps the turn-274 gap report; --json writes tools/port_measure.json. Baseline at turn 337: PROJECT gameplay 94.2% (strict 80.6%), drawing 41.2% (967 / 2,346 emits). Found along the way: main.c's comments named mobs.draw (n-gon: drawDefault) and powerUps.do (n-gon: simulation.draw.powerUp), now corrected; main.c's mob health bar is a C stand-in, not n-gon's (n-gon mobs call healthBar1-4 from their own do(), red), now marked and not credited.
- TURN 338: enemy drawing. mob.js healthBar1-4 ported (mob_healthBar1..4, healthBar3's random tint from cosmetic_rnd) and every do() that calls one now calls the right one: 83 sites mapped from each C do's JS unit, the rest by hand (slasher3 / 4 by tier; sniper 3, mortar 4, yingYang's sniper 1, spiderBoss2 / 3, hallucinationMob's `healthBar${t}` through Mob.hBar). The C's green stand-in bar in main.c (shown for any damaged mob) is gone; suckerBoss, tetherBoss and tetherBoss4 drew bars n-gon does not have (removed). Drawn now as n-gon draws them: sucker / bigSucker darkness and tether, the three laser mobs (dashed beam from vertex 1 or each vertex, damage disc, charge dot), dodger / slicer blink trail (shared mob_dodgeBlink), the slashers' / slicer's two-stroke dashed beams plus their drawList hit marks, focuser's wedge and lock-on, the insects' wings as filled ellipses in their hsla colour (beetleBoss also sets this.fill), the stingers' dashed stings, the cloaked mobs' bodies at alpha squared, and the white "invulnerable" outline of 30 bosses (reactor_tick draws it for 8). dq_fillRect is one canvas-correct helper now (the two static copies are gone); drawList keeps its own colour copy (some colours are built per frame).
  Gameplay found wrong while porting (fixed): bigSucker's drain / damage / pull were 0.006 / 0.0008 / 0.0016 / 0.00013 (n-gon 0.005 / 0.0005 / 0.00125 / 0.0001); dodger ignored the cloak; dodger turned its velocity only on a landing; softFlutter's wing used ellipticity 1 and 0.02 x damageScale (n-gon's defaults 0.4 / 0.0003); tlinat's ghoster never changed its collision mask; quasarBoss had no onDamage (never went invulnerable); tubeWormBoss never undid its x3 accel; defendingBoss never pushed away; timeBoss never skipped time while invulnerable. NOT fixed, flagged: dragonFlyBoss_do and defendingBoss_do are C inventions, not ports (dragonFly: no wings, no attraction, wrong history depth; defendingBoss: no orbit / shield cycle), and bigSucker still has no Body.scale. Test [452] (6 checks); mutants EA-ED caught. tools/js_draw_lines.py prints a JS unit's drawing code; tools/measure_port.py now follows draw helpers transitively and needs every caller attributed before inheriting a unit.
- TURN 339: Matter.Body.scale on mobs. mob_scale_body (hull, mass x s^2, inertia from the new hull) moved to mob.c so every file uses one. Now scaled as n-gon scales them: mob.grow() (hull, the hsl(144, radius%, 50%) fill, shield removal through removeConsBB; the C changed only the radius), bigSucker both ways (and its shield removal; was NOT PORTED), bounceBoss (Body.scale 0.99 while invulnerable WITHOUT touching radius, and the 1.01 grow-back below mass 100, which was missing), the dungeon / underpass foam bullets (hull only before: mass and inertia now follow). sprayBoss's do was an invention (bounceBoss's speed caps, a shrink n-gon does not have, seekers instead of sniperBullets): re-ported 1:1 (normalDoStuff, burstFire: radial lines, outline, a sniperBullet from all 16 vertices after a 0.02 turn every 20 cycles, phases -2..8, frictionAir 1 then 0, shield kill); its test asserted the invented fireCount and now checks n-gon's phases. Corpses (mob.replace): the C dropped a radius x 1.6 square for every mob; now n-gon's Vertices.hull of the mob, the 25% split into two fromVertices pieces sharing two vertices (when body.length < 35), the 0.95-every-20-ms shrink of corpses over 9 (one) / 16 (two) down to a random limit, and tech.isMobBlockFling's targetedBlock + spin. Test [453] (8 checks); mutants SA-SD caught. Still not ported: arena's infinityEdge sword resize. Found, not fixed: quasarBoss's fire is a C invention too (n-gon pulses through an ephemera and makes its triangle's first vertex 1.5x long).
- TURN 340: soft-body invulnerability. spawn.js groups every soft mob by `softID`; the C's softFlutter and softSlicer stored it in `buffID`, so in the grids that mix them with softBody (caterpillar, larva, mayfly, myriapods) they were never counted, never alerted and never unlocked: the slicer head stayed locked after its three neighbours died (a col > 2 cell starts at damageReduction 0 and only a body cell's death restores it). Now `softID` for all of them. softFlutter's onDeath was a stub (no unlock, no decay, no onDeath nulling of the others); it now shares softBody's, with spawn.js:3582's quirk kept (col + 1, +2, +2: a wing frees TWO columns, not three). The unlock is deferred one frame, as n-gon's requestAnimationFrame (it was immediate). softStinger's (and softSlicer's, the same code in spawn.js) onDeath counted itself, so a stinger with two cells left kept them alive (JS sets isSoftBoss = false before it counts). The white invulnerable outline was missing from softBody (width floor(radius / 2) + 5 random), softFlutter (same) and softSlicer (13 + 5 random); softFlutter's decay also lacked alwaysSeePlayer. Test [454] (11 checks); mutants SE-SI caught. NOT fixed, flagged: softSlicer_do's sword is not spawn.js's swordWaiting / swordGrow (the C starts a slash without the map-ray check and keeps a fixed laserAngle; n-gon picks the vertex farthest from the player, spins up with a torque and sets cd).
- TURN 341: softSlicer's sword 1:1 (spawn.js:3825 swordWaiting, swordGrow, laserSpear). The C started a slash with no map-ray check (Query.ray(map, position, m.pos)), kept a fixed laserAngle, never set the torque and seePlayerByHistory ran with depth 0 (n-gon default 30). Now: swordWaiting picks the vertex FARTHEST from the player, laserAngle = vertex / 5 * 2pi + pi/5, cd = cycle + 74, spin zeroed, torque 0.0003 x inertia toward the player by the cross product; swordGrow damps the spin x0.99, fires from vertices[swordVertex] (the C computed radius * cos / sin), x0.98 velocity, grows / retracts, a stun or a shrink below the initial radius returns it to idle. mob_laserSpear (shared with sliceSpiderLeg, identical in spawn.js) drew NOTHING and pushed no damage mark: now the red beam (15 wide at 0.1 alpha, then 4 wide dashed) and the drawList disc on a hit. sliceSpiderLeg's swordWaiting uses the same helper (it had a fixed pi/5 and no torque). Test [455] (9 checks); mutants TA-TF caught. NOT fixed, flagged: sliceSpiderLeg_do's seePlayerFreq / cd / foundPlayer handling is simplified (JS checks every seePlayerFreq cycles and sets cd = Infinity on loss); softBody_do sets angularVelocity without anglePrev (harmless: infinite inertia).
- TURN 342: sliceSpiderLeg's do() 1:1 (spawn.js:6486). The C looked for the player EVERY frame; n-gon only on the seePlayerFreq beat (`!(cycle % seePlayerFreq)`), sets cd = cycle + delay x 0.7 on the first sighting (cd was Infinity), and resets cd to Infinity on losing sight. Its lostPlayer was a spawn.c stand-in (recall - 1); n-gon's is recall -= seePlayerFreq floored at 0, so spawn.c's stand-in now calls mob.c's mob_lost_player (the second user, at the myriapods-era leg code, gets the fix too). Test [456] (5 checks); mutants UA-UD caught. Still open: nothing here; sliceSpiderLeg_onDamage and onHit already matched.
- TURN 343: arena's infinityEdge sword resize: NOT PORTED, on purpose. `tech.infinityEdge` (and `sizeIllusion`, `isStabSword`) is only READ by the arena sword (level.js:36623 / :36633 / :36642 / :36654 / :36837; level2.js the same) and is never defined by any tech, level or file in n-gon's baseline or latest source, so it is always undefined: the Body.scale of the compound sword, the 0.05 stiffness, the x1.1 damage and the stab branch can never run. The C already behaves as that dead code does. Porting it would need a compound Body.scale in physics.c (17 parts, mass, inertia, the shared compoundShape tables) that nothing could ever call. level.c's comment now says so instead of "mod factors". If a mod or a newer n-gon release defines the tech, tools/ (the update checker) will show it as a changed definition and this entry is the place to start.
- TURN 344: quasarBoss, dragonFlyBoss, defendingBoss re-ported, then every boss's do() checked against spawn.js. New tools: tools/audit_mob_units.py (a vocabulary screen: mob methods, numbers, colours, per unit; tools/mob_audit.json) and tools/js_vs_c.py (a unit's JS beside its C). READ line by line this turn, JS do() against C: orbitalBoss, hopMotherBoss, blinkBoss, bomberBoss, suckerBoss, powerUpBoss, powerUpBossBaby, tubeWormBoss, revolutionBoss, cellBoss, growBoss, timeBoss, mineBoss, bounceBoss, fabricatorBoss, streamBoss, hydraBoss, hydraBoss2, tetherBoss, tetherBoss4, sneakBoss, conductorBoss, timeSkipBoss, grenadierBoss, shooterBoss, launcherBoss, tendrilBoss, mantisBoss, spiderBoss, spiderBoss4, laserLayerBoss, snakeBoss, snakeSpitBoss, pulsarBoss, quasarBoss, shieldingBoss, defendingBoss, dragonFlyBoss (38). NOT re-read, relying on their own earlier re-port turns and the screen: blockBoss, iceBlockBoss, tendrilBoss3, historyBoss, beetleBoss, stagBeetleBoss, laserTargetingBoss, laserBombingBoss, kingSnakeBoss, pentaLaserBoss, sprayBoss, trainBoss, trainBoss2, slashBoss, spawnerBoss, roundwormBoss, roundwormBoss4, laserScanBoss, laserBoss, spiderBoss2, spiderBoss3, finalBoss, the soft bosses (turn 340) and the grid bosses (centipede, caterpillar, larva, mayfly, myriapods; turns 271-272).
  REBUILT (invented C replaced): pulsar, pulsarBoss, quasarBoss (one shared pulse weapon: flipped triangle with the long vertex, turn-to-face aim, the lock `distance - 100` past the vertex, retarget on a player in the beam, charge and beam drawing; quasar's 360-cycle vibrating field as an ephemera; pulsarBoss density 0.01 not 0.02; quasar dr 0.3, orbitals; asleep until the player moves; tether after 2 s); shieldingBoss, defendingBoss (real shield mobs handed to every unshielded non-boss mob each maxCycles, the 1.5x boss shield, dr 0.39 / invulnerable 100 / tether / 0.003 turn, timer and cube drawing; the C set a flag and pushed bullets); snakeBody (the 500 ms cascade down previousTailID, the head released by ANY of its four head segments, tails x0.95; tierKind 2: spawn.tier is an array, so one hit kills a segment below level 14); dragonFlyBoss (attraction, history 40, four damaging wings, head death kills the head segments); snakeSpitBoss and streamBoss (seekers radius 6, density 1e-6, off the nearest vertex / two vertices at 20 / 10 plus own velocity, n-gon's arm / disarm counts); suckerBoss (steers at the remembered player, curls, pulls POWER-UPS not blocks, 7-sided seekers thrown away from the player, dr 0.3, no tier, 1.7 x-pull, death pull by setPosition, the darkness rings); powerUpBoss (power-ups ride its vertices with mask 0, ejectTech, seePlayerCheckByDistance, the countdown, colors()); tubeWormBoss (the Scarf: spring chain, Query.ray hits with +60 immunity and reset, a circle body, drawing, death fade); fabricatorBoss's missing fabrication (6 orbitals + a seeker per vertex every fireFreq); timeSkipBoss's missing time skip; tether bosses' babies (one per `delay` cycles, density 0.01 / tier 4 + 0.002, setAngle with anglePrev).
  FIXED (smaller): spawnOrbitals and randomGroup read simulation.difficulty (the C: difficultyMode); mob.wing's player test is Query.ray's rectangle against the player parts (mob_rayHitsPlayer, Matter's overlap formula; the C tested m.pos against a strip twice as wide); Vertices.rotate(pi) added to softFlutter, softStinger, sniperSpiderLeg, flutter, stinger, stingWinger, shooter, grenadier, freezer; timeBoss x1.02 below 7 / 10, its colour wheel, its death's timePlayerSkip(60) and isSpawnBossPowerUp; mineBoss isSpawnBossPowerUp, drawList, isHideHUD cap; fabricatorBoss's isSpawnBossPowerUp per boss (was one global); conductorBoss's Query.collides(player, map), drawList, map flash; cellBoss seePlayerByDistOrLOS; blinkBoss's grenade pulseRadius; blinkBoss and striker spawn rotation with anglePrev; hopMotherBoss no tier; hydraBoss tendril nodes radius 10 (mobRadius lands in tendrilBody's tier slot); growBoss fill; default-chance orbitals on timeSkipBoss, streamBoss, both tether bosses (the C passed 1); powerUpBoss stash by powerUps.spawn; tetherBoss4 onDamage / do order; boss_init and spawn_stealOneTech deleted.
  Test [457] (92 checks); 30 mutants, all caught (VH needed one more check). Tests corrected: quasar "contracts while charging" (invented), snakeBody accelMag (commented out in spawn.js), the hydra node radius, the tubeWorm contact test (a collapsed scarf has zero-length rays), three RNG / difficulty-dependent counts.
  STILL OPEN: spawn.shield's Constraint (stiffness 0.4, damping 0.1) is not ported, shield_do places the shield on its target (mob_cons_add exists now); bomberBoss's searchTarget is the spawn point, not a random map body's position; drawList / beam drawing missing on sneakBoss, revolutionBoss, laserSword, snakeBoss's hit; tubeWormBoss's scarf is stroked segment by segment (translucent joints blend twice) and its hit disc takes the previous drawList colour (skipped if first); quasar / pulsar aim throws in n-gon before cycle 180 when cloaked (negative m.history index), wrapped here. No SDL screenshot of any of this in play.
- TURN 345: finalBoss and the remaining boss / mob drawing (spawn.js drawing 36.5% -> 65.9%, 166 / 252 emits).
  DRAWN: finalBoss (hsl colour cycle, health display, sierpinski, every mode: boulders, orbitals, ring, black hole, slow zone, antigravity, six lasers), freezeGrenade, darkMatter, snakeBoss / kingSnakeBoss (eaten-mob flashes, colour per mode, power-up line, tail), slashBoss, laserTargetingBoss, historyBoss, roundwormBoss / roundwormBoss4 (beam, ring preview), trainBoss / trainBoss2 (tracks, laser path), pentaLaserBoss, laserLayer / laserLayerBoss, iceBlockBoss / blockBoss (activeBeams), grenade, laserBombingBoss, stagBeetleBoss (horn, eye, shaft dots), revolutionBoss, exploder aura, tetherBoss tether, striker / sneakyStriker / blinkBoss trails, spinner attack vector, blockGroupMob tethers, mantisBoss (feet, blinking outline over its babies), laserBoss (flash colour, beams), spawnerBoss outline, ball comet outline, WIMP, slasherSpiderLeg, the five level-1 wires. New: dq_strokePath takes NaN-separated subpaths.
  FIXED (invented C replaced): finalBoss do() (draw, spawnBoss, the 4 % damage-reduction climb only after a recent hit; no restitution 0, maxMobs 400, bossSpawnRate 5800 - 30 mode^2); freezeGrenade (no gravity, no damage of its own); darkMatter (never damages the player); grenade (no gravity, no explosion on the fuse: n-gon only times out); ball (no gravity; drawOutline undefined until a pong mob claims it, the C defaulted it to true); mob bullets' onHit (the C shared `mass * 10`: bullet 15, grenade 1, ball 20); zombie (health decay 0.0003 a frame, Query.collides bites every touching mob, bites the player for 0.04, forgets its target on the memory beat, speed bands in n-gon's order); WIMP wakes by setTimeout(1000 * rnd), not the same frame; blockMob falls (this.gravity()) and an ice blockMob's death lays the 200-cycle ice field; laserLayer / pentaLaserBoss / trainBoss2 / laserBoss / revolutionBoss / slasherSpiderLeg damage marks; roundwormBoss4 uses its own red laserSpear; spawnerBoss turns transparent when it wakes.
  Test [458] (24 checks); 11 mutants, all caught. Suite 4,208 checks, 0 FAIL.
  NOT PORTED / OPEN: spiker (dead in n-gon: no spawn table or level calls it); historyBoss canvas skew; energyGenGraphic; spawn.shield's Constraint; bomberBoss searchTarget; 26 bosses still not re-read line by line; nothing of this drawing has been looked at in a running SDL frame yet.
- TURN 346: every boss on screen in the PC build, next to n-gon. NGON_AUTOPLAY_BOSS=<name> (with NGON_AUTOPLAY_LEVEL=arena) spawns one boss at (900, -500) in a closed test room, keeps the player unharmed and still, and saves boss_<name>_{150,310,450}.bmp; tools/js_boss_shots.py does the same in n-gon itself (headless Chrome + Playwright), so the two can be laid side by side. All 64 boss-table entries compared.
  FIXED, found on screen (gameplay): simulation.clearMap removed nothing (n-gon removes map, body, mob, powerUp, cons, bullet, composite), so mobs, power-ups and bullets crossed into the next level; level.updateDifficulty never set accelScale / CDScale above mode 1 (min(6, 1.024^d) and max(0.15, 0.964^d)), and mobs.spawn's default accelMag left out accelScale; the player's torso, jump sensor and head sensor were 9.5 / 7.65 / 9.5 too high against player.position (n-gon's compound centre counts the sensors' mass), so the player stood 9.5 lower than n-gon's and every aim, ray and distance to the player was off; spawn.shield is tied on with its 0.4 / 0.1 Constraint and goes to the front of the mob array (mob.unshift) instead of being pinned to its owner and redrawn as a circle; spawn.groupShield swaps itself in front of its nodes and its do() only checks status; mobs.loop and the mob drawing walk n-gon's array order (id, or minus it after unshift) instead of slot order; searchSpring and seePlayerByLookingAt / seePlayerCheckByDistance ignored the cloak, searchSpring tested a random-height map ray only and reset both spring anchors every blind frame (undoing springAttack's wall grab); bomberBoss threw grenades from anywhere (n-gon: spawn.bomb, from above the player with a clear line); spawn.bomb's accelMag 0.0009 was the sniper's; setAngularVelocity on mobs (spawnerBoss, the launchers, the dungeon wrecking ball) set only the field, which the Verlet step overwrote, so they never turned.
  FIXED (drawing): searchSpring's springs and anchors; the looking-around ring sectors; the shield's cube lines; mob.wing colours lost their alpha (three %.17g overran the 48-byte buffer); the renderer's nonzero fill emitted abutting spans that double-blended (seams in translucent strokes), thin strokes broke into dots (now lines, at least 1 px), stroked arcs and circles were 24 separate segments (now one ring, segments by size), circles were 24-gons at any size.
  Test sections [459]-[462] (20 checks); 12 mutants, all caught. Suite 4,228 checks, 0 FAIL.
  STILL DIFFERENT ON SCREEN: power-ups are drawn opaque (n-gon flickers their alpha: powerup.js drawing is 0%); the HUD is the C's own; tendril babies show no health bars; the renderer has no anti-aliasing. RNG streams differ, so positions and timings are compared by eye, not by pixel.
- TURN 347: power-up drawing (powerup.js drawing 0% -> 63.6%, 7 / 11 emits). drawCircle and drawDup ported as named renderer functions: every power-up flickers at globalAlpha 0.4 sin(0.15 cycle) + 0.6 (the C drew them opaque); with duplication on (setPowerUpMode's drawDup) duplicates are their own polygon and the rest full size. directSpawn gives each power-up n-gon's body: 12 sides, a duplicate floor(4 + 2 rnd) or 3 with isPowerUpsVanish, mass 0.001 x polygon area (the C had a circle's). New: ejectGraphic (four marks, 100 / 75 / 50 / 25, 4-16 cycles), animatePowerUpGrab (a disc shrinking 2 a cycle; heal, ammo with its grab-sized alpha, research, coupling, boost, Casimir, instructions, difficulty), simulation.energyGenGraphic (wired to Casimir.random only so far), boost.draw (the gel blown back by m.velocitySmooth, through every skin whose m.draw calls it; egg, mech, strokeGap, energy, anodize and dilate draw their own and are not ported yet), healBrake's range disc, dupExplode's electricity in one stroke.
  FIXED (gameplay): ghoster's hit removed ammo but never knocked it loose (n-gon: three ammo power-ups from directSpawn, updateGunHUD and ejectGraphic only when ammo was removed); mantisBaby lacked updateGunHUD; powerUpBoss / powerUpBossBaby eject marks.
  Test [463] (14 checks); 8 mutants, all caught. Two tests adjusted (healBrake's ephemera found by name; Casimir.random's 2,000-roll loop clears its graphics). Suite 4,242 checks, 0 FAIL.
  NOT PORTED: the difficulty / instructions / draft menus' grey overlays (menus); warp; energyGenGraphic's ~33 other call sites; the alt skins' own gels; duplicates do not rotate (the C power-up body has no angle).
- TURN 348: simulation.energyGenGraphic at its call sites (the field-colour dots rising off the player). simulation_energyGenGraphic / simulation_energyGenGraphicN(cycles) now live in simulation.c (n-gon's file); an explicit cycle count (energy siphon's 3 + floor(10 rnd)) is kept, the default 10 + floor(20 rnd) is drawn only when none is given. Wired where n-gon calls it: dupe-energy (4 branches, 3 dots), pair production (2 + 3), rewind (6), energy investment's return (6), inductive charging / float / grab energy / dark energy (every 6th / 6th / 12th / 12th cycle), deflect (2), tokamak (6), reel (2, block hold and the hook), piezo (ship collision 6, engine 9), orbit-bolt (1), wormholes (min(15, coupling / 5)), kill recovery (2 and 1), the pickup beam (2), ice energy (2), dynamoBot (1, +2 upgraded), energy siphon (min(40, floor(200 regen))). Casimir.random (turn 347) already had it.
  NOT PORTED (gameplay missing in the C, so no dots either): tech.isMutualism's per-drone energy (bullet.js 2973 / 3090 / 3397, simulation.js:1205: bullet flag isMutualismActive does not exist here) and level.js:36409 (the arena ghost player's piezo).
  Test [464] (9 checks); mutants: cadence, dup 3 dots (both branches), explicit-zero cycles, siphon count, all caught after tightening 3 weak checks. Suite 4,251 checks.
- TURN 349: tech.isMutualism ported. Bullet.isMutualismActive; b_worm / b_spore / b_flea pay health (energy with isEnergyHealth) at spawn only while above the floor (worm 0.1 -> 0.02, spore 0.05 -> 0.01, flea 0.1 -> 0.02) and their onEnd refunds the same amount (health capped at max, energy with an energyGenGraphic dot). The three bullets had no onEnd before. The simulation.js:1199 loop is not ported on purpose: it tests `this.isMutualismActive` with `this` = the simulation object, so it never fires in n-gon either.
  Test [465] (7 checks); 5 mutants caught (spore floor, flea refund, cap, dot; the cap check was weak and is now exact). Suite 4,258 checks, 0 FAIL.
  Remaining unported energy dots: level.js:36409 (arena ghost player's piezo).
- TURN 350: the player skins' drawing. New src/canvas.c / canvas.h: a CanvasRenderingContext2D stand-in (save / restore, translate / rotate / scale, beginPath / moveTo / lineTo / closePath, arc and ellipse with canvas's sweep rules, bezier / quadratic curves, fill / stroke / fillRect, globalAlpha, "difference", linear and two-circle radial gradients). Paths go to the draw queue in world coordinates; a new DQ_GRAD kind and rd_fill_path_grad fill gradients (colour every 2 px along each scanline run). m.draw is now one function per skin, ported ctx call for ctx call: defaultDraw + defaultDrawLegs, favicon, egg, mech, polar, scaleInvariance (1 and 2), strokeGap, eigenstate (drawBlock, both eyes, drawLeg, drawSine, the energy / health bars), energy, tungsten, anodize, dilate, dilate2, CPT, verlet, stubs, Sleipnir, diegesis, cat, pareidolia, hexagon, each with its own gel. The player is drawn in m.draw's slot of the cycle (layer DQL_HOLD, before m.hold) instead of by the renderer after it; the renderer had also advanced m.stepSize per rendered frame. m.setFillColors / m.fillColor / m.fillColorDark / m.bodyGradient exist; resetSkin restores white; skins set their colours and gradients.
  FIXED (gameplay): the walk cycle used the new leg flip (n-gon: the previous frame's); every skin eased m.yOff 15% (egg / mech 25%, tungsten 10%); strokeGap's coyote isoWave360Solo was missing; dilate / dilate2 never zoomed the camera; scaleInvariance drew on the frame n-gon returns early; the junk tech "n-gone" (m.draw = () => {}) did nothing.
  Checked against n-gon: tools/js_skin_shots.py and NGON_AUTOPLAY_SKIN=<n> (main.c), all 23 skins walking / standing / boosted, side by side. Differences seen: the eigenstate block held by the field is covered by n-gon's m.drawHold (not ported); thin strokes alias.
  Test [466] (20 checks); 8 mutants caught (one after tightening the anticlockwise arc check). Suite 4,278 checks, 0 FAIL. player drawing 23.7% -> 65.8%.
  NOT PORTED: m.drawHold, ship mode's m.draw, level.js:20053's m.draw, the "prism" junk tech's hue cycling, the arena ghost's drawLeg.
- TURN 351: the rest of the player's drawing, and the gameplay found next to it.
  DRAWING: m.drawHold (the field's wedge fan over a held block) before every m.holding (13 holds) and on a deflected mob in pushMass; lookForBlock's highlight + faint fan; throwBlockDefault's charge wedges (magenta with tokamak, a radial gradient otherwise), its trajectory and isGroupThrow's lift circle; throwSelf's charge and trajectory; pushMass's electricity; ship mode's m.draw (the hull and its thrust gradients); stereoMadness's plane m.draw (level.js:20053); m.timeStop's "saturation" fill (any colour, at its place in the frame: new DQ_SAT + rd_saturation, the W3C blend; the C had only a whole-frame #ccc grey at the end); m.drawHealth (uncalled in n-gon). simulation.wipe with trails: the renderer draws the world into a texture that keeps its pixels (rd_wipe / rd_world_done; the HUD goes on the screen after), set by simulation.trails (30 steps), m.death's immortality, takeDamage's death-avoid (both branches) and level.start's quantum Zeno; startGame restores it. While paused or choosing n-gon draws nothing: the C now keeps the last frame instead of redrawing. Gradient stops interpolate premultiplied, as canvas.
  FIXED (gameplay): diamagnetism, negative mass, cloaking and time dilation's rewind never called m.throwBlock (held blocks could not be thrown); pushMass's player recoil had m.holding's 5 / mass factor; deflectDmg on a shielded mob did nothing (n-gon: damages target.shieldID, x2 or x6; Mob.shieldID added); m.timeStop never did simulation.cycle-- (time dilation's stopped time kept the cycle running; the rewind test now reads one cycle further back, as n-gon); takeDamage's death-avoid lacked the heals (16 now / 16 after 800 ms), the time stop until healed and isDeathTech's tech power-up; "what the block?" did nothing (m.throwBlock = m.throwSelf); m.throwSelf cleared m.holdingTarget and skipped the solid timer and isAddBlockMass; isResearchReality never switched worlds; stereoMadness never ran m.resetSkin() outside its flying stretches.
  Test [467] (21 checks); mutants: recoil, cycle--, diamagnetism's throw, trail alpha (caught after adding the third-step check). Suite 4,299 checks, 0 FAIL. player drawing 65.8% -> 81.1%.
  NOT PORTED: simulation.dmgNumbers (takeDamage's floating numbers), the prism tech's colour cycling, the arena ghost's legs; n-gon's rewind leaves globalCompositeOperation on "saturation" for the rest of its frame (a quirk, not copied).
- TURN 352: health bars on the tendril boss's babies, the rest of the hopper / pitcher family checked against spawn.js, and an n-gon-style HUD.
  FIXED (gameplay + drawing): hopMother had no do() of its own (n-gon: healthBar3, map-or-body hop check, unaware hops drop an egg 20% of the time); hopperBaby ran hopper's do (n-gon: healthBar1, every 7th hop a big one, 0.07 mass + 0.2 lift, 120 cycles; unaware hop frequency drifts by (0.5 - rnd) x 150, floor 80); hopsploder drew healthBar1 (n-gon: healthBar4) and threw its grenade from its centre (n-gon: 35 below); hopper lacked friction 1, its delay's CDScale and its random starting angle; pitcher3 had no stage at all, so it never looked, spun or threw (n-gon: healthBar3, torque 0.00002, two turns, a radius-12 ball that lives 780 cycles, cd 120 x CDScale, recoil 0.01, throw 20 + floor(10 rnd) +-0.5), and no onDeath; pitcher's accelMag lacked accelScale, its cd lacked CDScale, and the held ball's setPosition zeroed its velocity (Matter moves positionPrev with it); pitcher's onDeath drops the boost whenever it holds a ball (n-gon: if (this.myBall)), not only while the ball is alive.
  HUD (index.html / style.css / simulation.js, PC build): Liberation Sans glyphs baked at 20 and 23 px (tools/make_font.py -> src/font_sans.h, SIL OFL); #health-bg, #health (rgb(9,245,166), width 300 x maxHealth x (health / maxHealth)^1.4), #defense-bar (every 15 cycles, 0.25 s), #guns ("name - ammo", the active gun at full opacity), #field, #right-HUD (tech list, lost tech struck through, "(Nx)" counts), #dmg (opacity 0.1 + min(0.6, 4 dmg), #0cf with mass-energy, 1 s fade), #fade-out (0.9 on death, 3 s), with the CSS transitions' easing. takeDamage's hit-stop: dmg > 0.05 drops the frame rate to 4 fps until the next cycle (simulation.fpsCap, m.defaultFPSCycle).
  Test [468] (19 checks); the tier-1 roster test now counts non-shield mobs (hopper's angle roll moves the shield's chance roll). 6 mutants, all caught. Suite 4,313 checks, 0 FAIL.
  NOT PORTED: #text-log (the console lines), the right-HUD's height constraint, emoji glyphs; the HUD's group opacity is applied per element.
- TURN 353: #text-log, n-gon's in-game console, and the HUD count in measure_port. The C printed every console line to stdout; now simulation.inGameConsole / textLog are n-gon's (simulation.js:376-397): isTextLogOpen, isHideHUD and build.isExperimentSelection gate it, a message while an older one is up is appended after a <br> (30 lines, then it starts over), its time is m.cycle + 240 (or the given time), textLog() hides it in the main loop, clearMap and startGame clear it. The text is n-gon's own HTML: simulation.c flattens the subset it uses (span / strong / b / em / u / a / br / div / img, class='color-*' from style.css, style="color: ...", float: right, the .circle-grid and .coupling-circle dots, entities) into styled runs (textLog_parse); main.c lays them out in n-gon's box (bottom 10, left 10, padding 10, radius 4, line height 140%, 1.2em monospace, #555 on 50% white, below #fade-out / #health / #dmg). New: tools/make_mono.py -> src/font_mono.h (Liberation Mono, SIL OFL, regular / bold / italic / bold italic at 19 px, arrows from DejaVu Sans Mono); render_sdl.c's glyph code is one face-agnostic path now (rd_mono_*).
  Lines wired 1:1 with n-gon's HTML: startGame (Math.seed, Engine.create, timeScale), level.onLevel, m.setField (all 11 field combos), the field key-combo events (standing wave, negative mass, molecular assembler, plasma torch, time dilation, metamaterial cloaking, pilot wave), eigenstate's death, immortality's amplitude lines (with the isTextLogOpen flips that stop console spam in m.switchWorlds), b.outOfAmmo, powerUps.choose (gun with its key hints, field / gun tech, tech), ejectTech, heal and over-heal. Removed: the C logged "powerUps.research.count" on a research pickup; n-gon does not.
  Test [469] (19 checks); 6 mutants, caught. Suite 4,332 checks, 0 FAIL.
  measure_port.py now prints a HUD (DOM) line: the ten canvas-overlay elements of index.html and how many main.c draws (9 / 10; right-HUD-constraint is not). The drawing % cannot see the HUD: n-gon builds it with HTML, so it has no ctx emits.
  NOT PORTED: about 270 of n-gon's ~300 inGameConsole calls (level.js 154, player.js 36, tech.js 45, powerup.js's antiscience / paradigm shift / decoherence / brainstorming / peer review lines, lore.js 15, spawn.js 8, mob.js 1): the machinery is there, the call sites are not; wrapping of messages wider than the window; font-size on spans (everything is 19 px); text-shadow, the cloaked animation (that text is simply invisible), the lore-text colour animation.
- TURN 354: console call sites in level.js and tech.js wired 1:1 with n-gon's HTML (simulation_inGameConsole / inGameConsoleEx). About 111 of 121 live level.js sites and 33 of 37 live tech.js sites.
  tech.c: removeTech, junk pool, giveTech random, meta-analysis, hidden variable, technical intelligence, applied science, marginal utility, Pareto, heuristics, mechatronics, fabrication, archetype / aberration, pet bots, Lie group (orb HTML via powerups_orbHtml), Occam's razor, discount, black hole, mobs!, optical amplifier, score (t487_score_tick re-arms at 10000 ms), BEAM robotics (t102_BEAM_robotics_frame), surfactant (t342).
  level.c: credits, announceText / announceMobTypes (level_announceMobTypes; spawn_pickListAt / spawn_mobTierAt, "undefined" past the list), training text, interest line, constraints, run, temple, stereoMadness, superNgonBros brick / bowser, arena, soft, flappyGon, rings, trial, zenith, intervals, subway gate, initial bonus (levelsClearedLastGame); announce calls added to furnace, labs, office, pavilion, reservoir, skyscrapers, substructure, subway, superstructure, warehouse, rings.
  FIXED (gameplay, found while wiring): run had 2 duplicate bumps and an early wall (map rects now 52), its difficulty gates and wall at climb time 7800; BEAM robotics and surfactant were stubs; SSH-style announce stubs; time()/level_rnd split.
  Test [470] (about 30 checks); 10 mutants, all caught (score re-arm needed a second-line check).  Interest CHECK format "10%%" fixed (it crashed -O0 builds in printf). Suite 4,364 checks, 0 FAIL.
  NOT PORTED: digital pet report / death (tamagotchi stub), wiki quiz lines (network), banned-level lines (no settings textbox), tlinat "Watch out for ghosters" (no custom), superNgonBros level.custom (portals, elevators, zone waves, flag, "techs in another castle"), arena genisis switchWorlds amplitude line (36405). Display gaps: span background / radius / padding (constraint lines), font-size scaling (h2 / h3, trainingText 120% / 80%), div block breaks. player.js 36, powerup.js, lore.js 15, spawn.js 8, mob.js 1 call sites still not wired.
- TURN 355: superNgonBros's level.custom / customTopLayer (level.js:27246-27400), and the level re-checked line by line.
  NEW: the flag (x > 14950: flagY -750 -> -150 at 5 a frame, its triangle drawn in customTopLayer after the decor's flagpole), the fall-back from the underground (0 < x, -10000 < y < -9000: takeDamage(0.05 x difficultyMode), setPosition (275, -12175) keeping the velocity), the five mob waves (the first on the first frame; then x > 4100, x > 7000, x > 14300, y < -11000, each once, n-gon's positions including the castle mob in the underground wave), the gravity (on the ground: +0.2 down, +0.1 along a run faster than 0.3; in the air +0.2, +2 holding down), the castle line "Thank you M, but our techs are in another castle!" once past x 21150. The elevators' move() and the portals' query() / draw() were already their fields; the cables and fillRects already level_decor.
  FIXED (gameplay): the exit (22100, -40; the C had portal2's far end, 12325 -2000); all 41 wave mobs spawned at build; 4 map rects that are comments in level.js (886 at firstElevatorY + 10000, -250 -600 twice, 6940 -12360 200 x 120), so 143 rects, not 147; powerUps.addResearchToLevel() was missing; bowser's unaware hop (n-gon: angle -pi/2 + (rnd - 0.5) pi, force x (0.1 + 0.3 rnd), -0.07 mass, drift x 200 (the C: x 100), and a grenade at (-5, 0) each hop; the C had a random-direction aware-style hop and no grenade); bowser's bullet (spawn.bullet(x, y, 25) is tier 25 at radius 9; the C passed tier 1, radius 25); bowser's map-or-body test is now spawn.c's SAT mob_collidesMapOrBody (the C probed a 2r box); the brick's stroke (transparent), mask (player | mob | bullet: no map / body) and pin (Matter's stiffness 0 -> 0.7). Mob.randomHopFrequency / randomHopCD are doubles now: n-gon keeps the drift's fraction (hopper, hopMother, hopperBaby, bowser).
  Test [188] extended (now 20+ checks: map 143 + the portals', fields 8, no wave mobs at build, bullet tier/radius/velocity, unaware hop grenade + force + drift range over 40 hops, brick mask/pin/stroke, each wave's trigger, the flag's step and stop, the void, the four gravity cases, the castle line once). Two latent printf bugs in CHECK messages fixed ("Date.now() % 2000", "(%%ld)"). Test [416]'s reward count now counts only the techs at the third chamber: with this turn's RNG stream the level boss rolled is powerUpBossBaby, whose own power-ups (a tech among them) sit at the boss spot.
  11 mutants (exit, wave trigger, flag step, bullet tier, hop drift, void target, ground push, down boost, castle once, brick mask, first wave), all caught. Suite 4,383 checks, 0 FAIL.
  NOT PORTED: level.enter.draw (no level door drawing in the C at all).
- TURN 356: tlinat's maze, level.custom and customTopLayer (level.js:30521-30742).
  NEW: the maze, the minified generator transcribed: a 50 x 50 recursive backtracker from (0, 0), its four directions shuffled by l.sort(() => Math.random() - .5) (level_v8SortRandom, V8's TimSort), r[49][49] = 1, one mapRect per vertical run longer than a cell, one per horizontal run, four borders, at (1e4, -1e3, 1e4, 1e4). Checked against level.js's own function under node (tools/tlinat_maze_ref.js, Math.random = a fixed formula): 318 rects, 2223 draws, the same checksum. level.custom: below y 1e5 back to (5100, -5925); past x 2500 (once) the teleport to (5100, -5925), a ghoster on each map piece at 75% (the C spawned them at build), "Watch out for <b>ghosters</b><br>Peace ✌️"; on the exit box (vy < .15, once) Matter.Body.scale(player.parts[3], .5, .5). The build's Matter.Body.scale(player.parts[3], 2, 2): parts[3] is the jump sensor (parts[0] is the compound itself), so the jump sensor's width and height double (m.jumpSensorH is a field now, as jumpSensorW). customTopLayer: "JOIN OUR DISCORD SERVER" / "DISCORD.GG/Q8gY4WeUcm" in level.js's 20 px glyph grid of 50 x 50 black fillRects, while -1200 < x < 4500 (screenshot checked).
  FIXED: the boids loop counted dead mobs (the C's mob slots stay after death; n-gon's array holds only the living). The order of the bumps / console line now follows level.js.
  Test [189] (12 new checks: the maze against node, no ghosters at build, the teleport keeps velocity, 75% ghosters + the line, once, the 1e5 fall-back, the sensor x2 and back x0.5 once, vy gate, dead mobs out of the flock). [416]'s tetherBoss orbitals check passed only on a lucky RNG stream (spawnOrbitals is one 25% roll); it now runs at difficulty 150 (chance 1).
  10 mutants: 9 caught; "r[a-1][a-1] = 1" removed survives, as it must: (49, 49) is odd-odd and the backtracker never carves it, so for a = 50 the line is a no-op in n-gon too.
  NOT PORTED: level.enter.draw (no door drawing anywhere); the emoji glyph.
- TURN 357: level enter / exit door drawing (level.enter.draw, level.exit.drawAndCheck's drawing half), every level.
  NEW: the doors are generator ops (tools/gen_level_decor.js emits DC_DOOR_ENTER / DC_DOOR_EXIT in statement order among each level's static decor: 96 / 103 sites; tools/check_level_decor.js records the door calls of n-gon's own closures, 1095 matched, 0 mismatched). Enter: "#ccc" fill, arch bezier (x, y-170, x+100, y-170, x+100, y-80). Exit: "#0ff" fill; with exitCount > 0 the two-sided outline, dash [200, 200], lineDashOffset max(-15, 185 - 2.1 count), "#444" width 2, or "#f00" width 6 + 0.1 count below 0 health; drawn before the count > 100 reset. Levels whose closures are not generated draw the exit at the layer start inside level_exitDrawAndCheck (decorHasDoor gates the double draw). Explicit: interferometer and gravitron (upside-down doors, both flip orders), tlinat, warehouse; temple / subway-style nested ones draw through their own fields.
  FIXED: gravitron's exit check ran while flipped; n-gon sets isExitCheckInCustom there.
  Test [471] (doors per level, shapes, outline dash / offset, red width, frame 99, layer-start fallback, vats ops). 3 mutants (fill colour, hurt width, gate) caught. Suite 4,405 checks, 0 FAIL. Screenshot: vats shows the #ccc arch at the spawn.
  NOT PORTED: door vs device draw order inside a layer (two-bucket approximation); the 28 levels whose closures the sandbox cannot run are unverified by the checker.
- TURN 358: console call sites in player.js, powerup.js and spawn.js (the last unwired ones: 36 + 20 + 8 sites in n-gon; the rest were wired in turns 353-354).
  player.c: setMaxEnergy(isMessage = true) / setMaxHealth(isMessage: undefined, so quiet) are m_set_max_energy_ex / m_set_max_health_ex now; the callers that pass false in n-gon use the quiet forms (setField's end, couplingChange, tech inverse-fire effect / remove / input, standing wave keeps its message), Casimir's setMaxHealth(true) prints. takeDamage: "m.rewind(steps)"; death avoided with research: "m.research--<br>count" (energy and health paths). The wormhole eating a block: "duplicationChance++ //N% for anyon" (n-gon has the same code at two sites; the C has one function for both). couplingChange: the "coupling-circle" line (60 frames, only when coupling < 50 and not on the lore level).
  FIXED (gameplay, found while wiring): the C's m.couplingChange only added and clamped. n-gon also removes this level's coupling power-ups when the sum goes negative (so tech ejection can't be exploited), then setMaxEnergy(false), setFieldRegen, mobs.setMobSpawnHealth, powerUps.setPowerUpMode. setField's end now runs setMaxEnergy / setMaxHealth quiet (it printed none of its own).
  powerup.c: peer review (research.expend and research.use: tech.damage *= 1.02), alternate reality ("simulation.amplitude = Math.random()", shortest round-trip number), a cancelled draft with cancel duplication, antiscience (pickup damage and its ejection at low health, health or energy with defense^0.6), paradigm shift (pauseEjectTech cost and its ejection), decoherence ("tech ejected, options reset" and "options.length = N" once per draft), brainstorming ("energy -= 25").
  spawn.c: the final boss's death and ending: "undefined = techCount/techGoal" (360 ms), "level.levels.push(null)" (720 ms, at 4 s), the per-frame loop's testing-mode hint (count 1, difficulty < 6), "simulation.analysis" every 60 frames with (count / 60 - Math.random()) x 0.1, analysis complete (660), the lore line (780), Engine.clear (1020), and the endless / testing branch ("level.levels.length = Infinite" after 1.5 s; simulation.testing now counts).
  Test [472] (35 checks); 14 mutants, all caught after 3 survivors were fixed (energy-health antiscience at defense 1, the banish line printing on every pick, the analysis interval). Suite 4,442 checks, 0 FAIL.
  NOT PORTED: console call sites left: powerup.js none, spawn.js none, player.js none, lore.js 15, mob.js 1; tamagotchi report / death, wiki quiz, banned-level lines. Display gaps unchanged (span background / radius / padding, font-size scaling).
- TURN 359: the digital pet (tech "tamagotchi", tech.js:14562) and its report after each level (level.js:326).
  NEW: the pet is an ephemera "tamagotchi" (hunger = dcount, energy = aux, cleanliness = size; 340 each, -0.06 a frame). When hunger and energy are both <= 0: "your digital pet died!" (360 frames), m.death(), the ephemera is removed. Removing the tech only clears tech.isDigitalPet (the pet lives on and can still kill, as in n-gon). level_digitalPetReport() (called after level.newLevelOrPhase): "digital pet report:", the three stats toFixed(0), "your digital pet has brought you something!", then sum > 900: tech x1; else Math.random() < 0.33: heal x20 (hunger > 300) or x3; else < 0.5: research x9 (energy > 300) or x2; else ammo x15 (cleanliness > 300) or x4; all spawnDelay(delay 2, at m.pos).
  NOT PORTED: window.open('../tamagotchi-dog/index.html'), the BroadcastChannel ('activate', 'ready', 'death', the stats the pet's page sends back, report() posting the stats): there is no second page, so the pet only decays. The 'death' message from the pet's page can't arrive. The other tab's "tech" message is commented out in n-gon.
  Test [473] (stats, decay, death, hunger alone, removal, report lines, branch edges by chosen LCG seeds, no report without the tech: 20 checks); 10 mutants caught after two survived (the death line's time, tech.remove killing the pet) and a third (toFixed) needed a fractional stat. Added level_probe_setSeed(). Suite 4,460 checks, 0 FAIL.
- TURN 360: lore.js and mob.js console lines.
  mob.js: its one site (1080) is commented out in n-gon: nothing to port. lore.js: 15 sites, 11 live ones wired through simulation_inGameConsoleEx with Infinity (LORE_INF = 2^50 frames): lore.unlockTesting(); every Anand / Miriam line as `input.audio(<span ... 70%>N s</span>): "<span color>say</span>"` with N = (Date.now() / 1000).toFixed(0) (C99 has no millisecond clock: whole seconds); chapter 5's heal command, the 100-coupling command (2 s later), the waves' heal x6 + ammo x10 lines, the extra-tech line, and `Matter.Body.setPosition(player, { x: 0, y: -500 })` (180 frames, at 1.5 s into the walls).
  NOT PORTED: the geolocation lines (738-739, navigator.geolocation: the error path is the one the C takes) and the two commented-out lines (99, 1295). The Infinity lines never fade in the log; the renderer is unchanged.
  Test [474] (9 checks); 6 mutants caught. Suite 4,469 checks, 0 FAIL.
- TURN 361: banned-level console lines (level.js:1216 / 1227) and the wiki quiz (tech.js:134).
  NEW: the ban list. localSettings.banList (index.js's #banned box) is processed in level.populateLevels: commas to spaces, runs of whitespace collapsed, non-word characters removed, split on " "; each name found in level.communityLevels is spliced out for good, then each in level.playableLevels unless playable + communityLevels x isCommunityMaps is already below 10 (checked before each removal). level.communityLevels / level.playableLevels are runtime copies now (they were const). Each removal prints `banned level: <strong style="color: '#f00';">NAME</strong>` ONE frame later (requestAnimationFrame: an ephemera). Runs in training too. Test hooks: level_probe_resetLevelLists / level_probe_levelListLengths.
  NOT PORTED (cannot be): the wiki quiz (tech "Wikipedia": fetch() to en.wikipedia.org, window.open of the page, a tab-closed poll, a browser prompt() for the answer; the lines "correct!", "X is wrong, it was Y", the intro's first words, "hmmm I'm not sure the answer..." all depend on that). A 3DS has no browser tab and the port has no network or text prompt; inventing offline questions would not be n-gon. tech.isWiki is set and does nothing, as the C always did. Nothing in the C reads banList from the 3DS settings screen yet (it is set from localStorage and loaded); no on-screen text box.
  Test [475] (11 checks); 7 mutants caught after two survived (the comma without a space; the community-aware floor). Suite 4,480 checks, 0 FAIL.
- TURN 362: the right-HUD constraint panel (#right-HUD-constraint, level.js:586-628) and span backgrounds (style.css, inline style of the log's spans).
  NEW: hud.constraintDisplay / constraintGrow / constraintTop / constraintSerial / constraintLines, set by level_setConstraints (display block or none; grow only when !isHideHUD; top 6 with difficultyMode > 6, else 9; lines 0 / 1 / 2). main.c ui_hud draws the box: right 10, padding 5 / 10, radius 8, #624 text on rgba(255,215,241,0.4), line-height 120%, `transition: all 0.5s linear` on opacity (1 / 0.35), font-size (23 / 20 px, rounded to the integer face sizes) and top (6 or 9 / 12); the 5 s timeout fades it only if m.alive; a box that was not displayed jumps to the grown state (no before-change style). The #right-HUD tech list moves to top 15 / 57 / 80 by the lines. Text log: inline background-color, border-radius, padding on spans (LogRun.bg / radius / pad), not inherited by children; the level.constraint.description console lines now show their pink pill. Screenshot aid NGON_AUTOPLAY_CONSTRAINT=<difficultyMode>.
  NOT PORTED: level.constraintPopUp() (its call is commented out in n-gon, level.js:588); the pause menu "active constraints" details (index.js:480) belong to the pause menu; the .metallic-sparkle shimmer (only in the unused pop-up).
  Test [476] (10 checks); 6 mutants, 5 caught, the top 9 / 6 boundary survived and got its own check (difficultyMode 6). Suite 4,490 checks.
- TURN 363: arena genisis's mob contact (level.js:36380-36500) and the player's (engine.js:205-309).
  Genisis: `g.switchWorlds` is not defined on g, so with tech.isCollisionRealitySwitch the call throws a TypeError right after g.damage. n-gon never prints that amplitude line (36405), never runs simulation.trails, piezo, onHit, the immunity or the kick, and the exception leaves Events.trigger, Engine.update and simulation.loop. NEW: engine_threw (physics.h). Set by the genisis throw and by an onHit that throws (the dojo boss, which before this only returned from its handler). When it is set, the remaining collisionStart listeners are skipped, then the rest of Engine.update (position and velocity solve, collisionActive / End, the force clear; power-ups keep their Body.update step but neither resolve nor clear force), then the rest of normalLoop. main.c doesn't redraw the canvas, which keeps its last frame (the DOM HUD still updates). Without the switch: isPiezo pushes 6 energyGenGraphic dots off the PLAYER (g.energy += 20.48 makes NaN, which nothing reads), and isCouplingNoHit never fires (g.coupling is undefined). The annihilation else branch draws the contact circle at activeContacts[0].vertex, radius sqrt(dmg) x 200, simulation.mobDmgColor.
  Player (missing until now): the amplitude console line after trails(90), the four isCouplingNoHit circles (17 / 60 / 100 / 135 along a random direction, r 22 / 18 / 14 / 10, time 8 / 16 / 24 / 32), and the contact circle (annihilation: sqrt(dmg) x 500, rgba(255,0,255,0.2); otherwise sqrt(dmg) x 200 in mobDmgColor). NEW: simulation_mobDmgColor, set by mass-energy equivalence (rgba(0, 255, 255,0.6)) and restored on its removal (count > 0). The 3 spawn.c sites now read it. level_newLevelOrPhase's amplitude line now prints JS's shortest number (td_num), not %.17g.
  NOT PORTED: the throw inside simulation.timeSkip / timePlayerSkip (n-gon leaves the whole skip and its caller; the C loop continues). The level.js mobDmgColor drawList sites (2914, 24957 ... 39667) are not checked here.
  Test [477] (14 checks); 10 mutants, all caught after one survived (%.17g matched JS when the 17th digit was 0, so the test now samples 12 draws). Suite 4,503 checks, 0 FAIL.

## TURN 364: level.js mob-damage-colour drawList sites

Checked the 21 `simulation.drawList.push({... color: simulation.mobDmgColor ...})` sites in level.js against level.c.

Wired (same position, radius, colour, time):
- 2914 hazard optical (radius damage*1500*dmgToPlayer, time 20)
- 24957 / 24969 dungeon ball (player circle sqrt(dmg)*200, mob circle 50)
- 27732 / 27744 underpass dong, plus the underpass ball, bullets (rail bullet draws none in JS) and orbital
- 31874 / 32994 ace orbital and wasd. Fix: C ace orbital lacked `this.death()`; added.
- 36860 arena sword collision, 39667 zenith spear
- sword colour is mobDmgColor: tech.soundSword is never defined outside the sword mod.

Not portable (content absent from the C, not ported now): dungeon's own restoreBoss/mob copies (25164, 25346, 25380, 25557, 26814), crimsonTowers' own mob/orbital copy (33145), arena scythe / n-scythe mod (37437, 37459).

Tests: [478] covers hazard, underpass dong, dungeon ball. Mutants killed 3/3. Ace orbital, rb_* onHit and zenith spear are static; no probe, unverified by test.
Suite: 4,507 checks pass.

## TURN 365: door vs device draw order inside a layer

The two-bucket approximation (turn 335/357: decor before the devices, the rest after them) is gone.
- gen_level_decor.js splits each closure's static ops into segments at the statements that may draw. A statement does not
  split when it has no canvas call and every call is a device method whose own body has no canvas calls (computed from
  level.js: level.button's query, door.openClose, portal query, ...), or a Matter / spawn / power-up call. The checker
  still matches all 1095 ops in n-gon's order.
- LEVEL_DECOR_BOUNDS: the boundary statements. LEVEL_DEV_SLOTS: for each device (level, type, ordinal, as
  gen_level_layers.py counts them) the boundary of its first logic call and of its draw(); the C portal's two fields map
  to JS portal[e] (draw) and portal[e + 2] (query). 388 device placements.
- level.c: LevelField.seq / drawSeq (default 1 = the old behaviour). The runner draws segment 0, then per slot k the
  fields' fn (seq k), drawFn (drawSeq k), then segment k. level_decor_seg(layer, k) draws a segment from a level's own
  code (once per pass). level_decor_slot(layer, stmt) finds a boundary by statement text.
- Effect: 31 of 199 door draws were after devices that n-gon draws later; the statement split alone fixed reactor,
  basement, dripp, turbine, diamagnetism, dojo, islands and others (doors and static rects now before button / door
  draws). By hand: subway (its rgba(0,0,0,0.1) screen rect, was missing, then the exit, then the station; and
  stationCustomTopLayer now runs in customTopLayer after the trains' draw, it ran in level.custom), ace (exit, red
  fillRect, then b.pulse), arena (doors at its own drawAndCheck), gravitron (custom after the buttons' draw and the
  fillRect), reservoir top (slime after the fillRects), stereoMadness (static decor before the slime pits).
- Checked and fine because the C draws nothing at the later statements: towers, commandeer, crimsonTowers, zenith,
  dungeon, underpass, downpour, lock, vats, superNgonBros (its portal map pieces).
- Logic order changed with it: a device's fn now runs at its own statement's slot, after slot-1 custom fields
  (reactor: button.query() after the custom's isUp test, as in n-gon; the C pressed and acted the same frame).
NOT PORTED (draws the C does not have, found while checking): towers' #cff entrance/exit rect, block outlines and
constraint lines; commandeer's waterfall; zenith's cL door, background and alpha rect; crimsonTowers' map[272] outline;
ace's drawSeats / drawHead; the portal map pieces' draw() (portal[2], portal[3]).
tools/decor_order_report.js lists the 30 layers whose later statements are the level's own code; each was looked at
above except the ones with no C draw code (clock, null, tunnel, LaunchSite, soft, grenades, pavilion, furnace,
biohazard, archipelago).
Test [479] (10 checks: reactor / diamagnetism / subway / ace order, slots by statement, towers' portal fields, a segment
drawn once, slot 0, unknown statement). 6 mutants (runner slot, ace segment, drawn-once flag, portal element match,
subway rect, default slot), all caught (the element match only after the towers check was added). Suite 4,517 checks, 0 FAIL.

## TURN 366: exceptions thrown during simulation.timePlayerSkip / timeSkip

n-gon's timeSkip / timePlayerSkip have no try/finally. The only C throw model is engine_threw (turn 363: the dojo boss's
onHit, genisis + reality switch), raised inside Engine.update.
- simulation_timePlayerSkip / simulation_timeSkip: after the engine step, a throw ends the loop at once. The remaining
  cycles do not run and simulation.isTimeSkipping stays true until a later skip finishes. While it is stuck, every
  `if (!simulation.isTimeSkipping)` site is off (timeBoss / timeSkipBoss skips, dark matter, the standing-wave and
  zero-G field draws).
- Every timePlayerSkip in n-gon runs inside a requestAnimationFrame callback. The exception ends that callback and
  nothing else; the frame and the other callbacks go on. simulation_rafCatch() models that boundary: it returns true
  and clears engine_threw. Callers: underpass rb timeAttack, mob verlet (tech.isVerlet), timeBoss skip (walk_cycle is
  not added on a throw) and death, timeSkipBoss, closed timelike curve, pair production.
- Pair production: the C ran its 15-cycle skip, energy += 2 and the three energyGenGraphic dots inline on pick-up. In
  n-gon they are one requestAnimationFrame (next frame): now a 1/60 s timeout. On a throw: no energy, no dots. The
  time-dilated branch stays immediate.
- Found while checking the isTimeSkipping sites: m.hold() ran m.harmonicShield() during skips. n-gon gates it with
  `if (!simulation.isTimeSkipping)` (player.js:4872). Added.
NOT PORTED: simulation.timeSkip has no caller in n-gon (kept, same rule). The simulation.loop() each of those callbacks
runs after the skip (an extra frame). Subway's drawMapSight (isTimeSkipping-gated), and dungeon's own timeAttack.
Test [480] (10 checks). 6 mutants (both aborts, the catch's clear, pair production's catch and deferral, the harmonicShield gate): all caught. Suite 4,526 checks, 0 FAIL.

## TURN 367: the draws turn 365 listed as missing (towers, commandeer, zenith)

Ported from level.js, each at the closure statement n-gon draws it (level_decor_slot, turn 365):
- towers (level.custom): the #cff entrance / exit rect before the doors (the exit end, or the entrance end when the level is
  flipped, from isFlippedHorizontal); the slab's 10-wide black outline at the `for (... blocks.length ...)` statement; the two
  constraint lines (rgba(0,0,0,0.2), from pointA to bodyB.position + pointB, the offset unrotated as n-gon draws it) at the
  second ctx.stroke(). The swing's logic moved from slot 1 to slot 3 (after the outline's stroke, as in n-gon; the traction
  half of it has no state in common with the draws, so its order does not show).
- commandeer (level.custom): the waterfall's three fillRects (green rect, two translucent streaks) at the `fillRect(waterFallX,
  ...)` statement, with waterFallWidth easing 0.995 * w + 4 * random each frame. n-gon's `waterFalSmoothlX` typo means
  waterFallSmoothX never moves, so the column stays at x 15900; the C keeps that (it draws x = 15900). The randoms are
  cosmetic_rnd, like the other draw-only randoms, so they do not move the gameplay stream. The field is pushed before the
  controller because the door tests and wiring read the controller as the last field.
- zenith (level.custom): the sky's radial gradient (createRadialGradient(4400, -2939, 10000, 4400, -2939, 0), four stops) at
  boundary 1; cL's red door and its dashed outline at cL.drawAndCheck(), drawn with the count before the > 100 reset and
  teleport, as the exit's is (level_drawExitDoor is now level_drawCountDoor(pos, colour, count); the exit calls it); the
  rgba(68,68,68,a) cover over the start rock at boundary 3, a = 1 outside the rect, else max(0.3, 0.99 - nearest edge /
  212.5). cL's logic moved to slot 2 with its draw (it ran at slot 1, before the rock polygons).
NOT PORTED: zenith's customTopLayer "IX" text (fillText) and the apostle's own draws are as before; crimsonTowers' map[272]
outline, ace's drawSeats / drawHead and the portal map pieces' draw() (turn 365's list, unchanged).
Test [481] (14 checks: towers order, two lines, exit / flipped rect x, swing slot; commandeer order, x / width, width eases and
its slot, settles; zenith order, gradient radii and stops, no outline at count 0, outline when standing in the door, cover
alpha outside / inside / near the edge, the reset frame still draws). Two older counts changed with the new fields (towers 12
to 15, commandeer 19 to 20). Suite 4,540 checks, 0 FAIL.

## TURN 368: zenith "IX", crimsonTowers outline, ace seats and head, portal map pieces
Ported: zenith's customTopLayer text (bold 200px monospace, centred, crimson, "IX" at (-2325, -16550)) through a new DQ_TEXT
primitive (dq_text, rd_mono_world_text); crimsonTowers' 1500-wide miter-joined outline of map[272] (rgba(220, 20, 10, 0.55),
miter limit 100, drawn after the doors); ace's seats (darkgray on the level layer, gray on the top layer), the shaded rect,
nine heads (drawn through the player's body gradient) and the dashed red outline of the wasd body whose dash offset follows
the player's x velocity; every portal's map-piece draw ([2].draw() / [3].draw()), as a LevelField mapSeq / mapLayer pair set
from the generated slot table.
Gap found while porting: crimsonTowers' level.custom calls level.nextLevel() when player.position.y < -20000, and the port had
no such step, so the shaft led nowhere. Added (crimson_custom). Any test that placed the player at y -90000 there would now
leave the level, so crimson tests place the player elsewhere.
NOT PORTED / approximations: the text is the 19 px Liberation Mono bitmap scaled to the requested size, so it is blurrier than
the browser's monospace and its metrics approximate it; the zenith "IX" was not seen in a screenshot (the autoplay camera
stayed away from it), it is checked through the draw list only. A portal's map piece uses themeColor.map at draw time, JS
captured color.map when the portal was made. When several portal pairs share one slot, all sensors draw before all map
pieces (JS interleaves per pair). Ace's q start vertex assumes Matter's top-left-first order. Other fillText sites (downpour
"Audio:", labs "!") can use dq_text now but are not ported.
Test [482] (14 checks). Suite 4,554 checks, 0 FAIL.

## TURN 369: requestAnimationFrame callbacks, and the simulation.loop() after a skip
n-gon runs every timePlayerSkip from a requestAnimationFrame callback, and three of them end with
`simulation.loop(); //ending with a wipe and normal loop fixes some very minor graphical issues`: the reactor boss's
timeAttack (level.js:29431), mob verlet (mob.js:1350) and pair production (powerup.js:1745). The C left that loop out
because its callbacks ran inside the frame (ephemera) or before it (1/60 s timeouts), where a second loop would re-enter it.
- New: a requestAnimationFrame queue (simulation_requestAnimationFrame). index.js cycle() registers itself at the top of each
  frame, so a callback registered during frame N runs in frame N+1 after that frame's cycle(), in registration order, each
  followed by its microtasks; one registered inside a callback waits a further frame. simulation_main_cycle drains it after
  the loop. The browser keeps running queued callbacks while paused (choosing a power-up included), so main.c drains it on
  frames where cycle() does not run.
- simulation_rafSkipThenLoop(n): timePlayerSkip(n), then one simulation.normalLoop() with no cycle++. A throw in either ends
  the callback. Used by the three sites above; pair production adds its energy and dots only if neither threw.
- Moved onto the queue: reactor timeAttack and mob verlet (were ephemera, the same frame), pair production, timeBoss's skip
  and death, timeSkipBoss (were 1/60 s timeouts that ran before the frame's loop), closed timelike curve's inner callback
  (ran inline).
- Closed timelike curve: the inner callback runs one frame after the 720 beat, when cycle % 1440 is 721 or 1, so it
  alternates rewind and skip. The C ran it inline (720 or 0, never > 720) and only ever skipped; test 85 had recorded that as
  an upstream bug ("rewind is unreachable"). It was the port's ordering, not n-gon's. Test rewritten.
NOT PORTED / limits: the frame model is one cycle() per animation frame (a 60 Hz display). On a faster display n-gon's
fpsInterval gate can skip cycle() on some frames, which changes what cycle value a callback sees (the CTC branch included).
The CTC outer loop stays an ephemera: it runs inside skips and is cleared at death / new game, where n-gon's rAF chain does
neither. While paused, main.c does not draw, so the extra loop's picture from a callback run during the choose screen is
not shown (n-gon's canvas would show it). Dungeon's own timeAttack is still not ported.
Test [483] (9 checks), the CTC checks in [85] rewritten (4), [422]'s timeAttack check extended. 8 mutants (same-frame drain,
no loop, CTC inline, pair production without its loop, verlet count, reactor count, paused drain, drain order): all caught,
two of them only after the pair production and drain-order checks were tightened. Suite 4,565 checks, 0 FAIL.

## TURN 370: crimsonTowers' and dungeon's own mobs (arena's scythe not done)
crimsonTowers (level.js:33097). Its `ace` object is line for line level.ace's (first 849 lines identical), so the ported
ace mobs are reused.
- Mobs: ace.slash(0, -13200) after the boosts, and five slasher2 / slasher3 per tower (Math.random() > 0.5), spawned inside
  spawnTower after its 25 blocks. The port had no mobs on this level.
- Build order: the JS builds 6 rects, the 8 chains, then the towers with each long platform after its tower, then the
  vertices. The port built the platforms and vertices first, so map[272] (the exit, and the 1500-wide outline of turn 368)
  was a tower's 50 x 50 block. map[272] is now mapRect(750, -10000, 8000, 100): the exit is at (4750, -9950).
- The Archimedean spiral of 153 100 x 100 map blocks round the boss (missing). The isSus Math.random() draw is consumed.
- forceField1 is crimsonTowers' own forceField(): Query.region([player]), no field key, energy refilled, drawn at its slot.
  The port used diamagnetism's (field key held, point test). Test [197]'s "no lift without the field key" asserted the
  wrong behaviour and is rewritten.
- NOT PORTED: the video the ephemera draws at (-1600, -15000) (and checkVid's play / pause).
dungeon (level.js:24823). underpass (27595) is a later copy: the same 82 map pieces in the same order, the same door,
elevator, slime pit, dong, updraft column and mob roster. level_dungeon now builds through underpass_build(true) and
`rbDun` selects dungeon's differences, read from a diff of the two levels:
- custom: the dong's damage is 0.05 * Math.min(dmgToPlayerByLevelsCleared, difficulty); no key, the exit is (2775, -650)
  from the start and the door never closes (`destroyed` is never set); boost angle 25 rad.
- laserEM: dungeon's laserSword has no vertexCollision of its own, so it calls index.js's vertexCollision(v1, v1End,
  domains) with `map` and `[player]` as the domains list. Each domain is a single body with no `.length`, nothing is
  tested and the beam never hurts. It still takes recall -= 3.
- restoreBoss: no collision-mask switching, no LOS recall reset, no speed cap or dodges, no locatePlayer / pilotWave, no
  me.phase draw; pushM only with no map between (Query.ray); timeAttack runs inside the recall block and is
  `if (!isTimeSkipping || input.field) requestAnimationFrame(timePlayerSkip(5); walk_cycle += flipLegs * Vx * 5)` every
  call; its laserSword takes recall -= 3 (underpass's does not: fixed for underpass too). gun: the nail gun fires at the
  boss's velocity + fireDir * (10 + 8 accelScale); missiles, grenades and drones are empty branches; the rail bullet aims
  at the boss's seePlayer.
- normalBullet aims at the player (underpass's: away from the boss); laserMine's mask has no map; drop is not slowed by
  the map.
- Found in both levels: restoreBoss's Matter.Body.rotate(me, Math.random() * 2 pi) was missing; only the dong's parent
  was isNotHoldable (every part is).
- The port's earlier dungeon was the map and the dong alone: distance tests for the dong's hits, no column, no mobs, a
  slime pit with 0 damage (level.hazard's default is 0.0025).
- NOT PORTED: the loadOut power-up the boss drops on death ("Blessing Of Sal": speed / defense / damage, and the Blade of
  Sal, a Shift-summoned sword mob whose window keydown listener outlives the level); customTopLayer's slanted boss health
  bar and the map overdraw; the laserMine's randomColor stroke.
arena: the genisis ghost's "genisisScythe" ephemera (level.js:37292-37560, the evo blade upgrades, blade segments,
constraint, trails) is still not ported. That is the next item.
Test [484] (15 checks); [197] force field rewritten; [318]'s wrecking-ball mask check loosened to "every
category" (the build uses 0x7fffffff as underpass did). 12 mutants: 11 caught; the dungeon key-gate mutant is
equivalent (dungeon's exit starts where the key would put it) and was replaced by a door mutant, caught. Suite 4,580
checks, 0 FAIL.

## TURN 371: arena's genisisScythe ephemera
level.js:37281-37563, pushed by arena right after the "genisis" ephemera; one per visit, like the genisis state (the
closure's `g`, `evo`, scythe, blade segments, trails). It runs only once the visit's `isOwned` is true (arena's
level.custom sets it when the player has the sword gun).
- evo by g.health: below 500 (above 200) the double scythe; below 200 (above 50) double, phase, melee, stun, scytheRad 1;
  below 50 range 9, rad 6. Exactly 500 / 200 / 50 leave evo as it was, as the JS's chain does.
- createAndSwingScythe(genisis.position, g.angle): this.cycle = g.cycle + 60 + scytheRange * 6; a handle (20 x 200,
  +30 long blade, +200 melee) and 10 (+1 long, +3 melee) Bodies.fromVertices arrows (Matter's hull of the concave four
  points), each rotated -sin(i * 5 deg), a second mirrored row (+pi) for the double scythe; Body.create, setPosition,
  category body, mask mobBullet | player (+ mob after 1000 ms unless melee), Body.scale(-1, 1) when facing right,
  frictionAir 0.01 - 0.01. Every part goes in bullet[] (bulletInertParts), the parent in the world only.
- Each frame: fireCD 30; removed when g.cycle > this.cycle + 30 or genisis is dead (parts out of bullet[], trails
  cleared); thrown at 30 along the swing angle spinning +/-(0.15 pi + rad * 0.1), or (melee) held at genisis spinning
  +/-(0.1 pi -/+ 0.1 stun); a 10-frame trail per blade filled rgba(100, 20, 255, a) with a rising alpha, each blade
  outlined 5 wide miter rgb(100, 20, 255) and filled black.
- Hits test the parent's vertices (Query.collides(this.scythe, ...)): the first mob it touches takes 0.12 x 2.73 x the
  evo scale (bypassing defense), a sqrt(dmg) x 50 circle, a push of 2 on the scythe (not melee), statusStun(90) (stun);
  the player takes 0.02 x the scale, immuneCycle + 10, the circle and the push.
- MAX_COMPOUND_PARTS 24 -> 32 (the double melee scythe has 29 parts).
- Found while porting: the compound-shape table (32 per level) was never freed, so 32 sword swings or scythe throws in
  one level exhausted it. body_add_mcompound now reuses the slot of a compound no live body uses once the table is full.
NOT PORTED / limits: the ephemera's draws are queued where the ephemera runs; the miter outline is level_strokeMiterClosed's
approximation; no screenshot (the autoplay aid's "arena" is a test floor, not the level), checked through the draw queue.
Test [485] (16 checks). 10 mutants (isOwned gate, blade count, throw speed, lifetime, frictionAir, mob damage, player
immunity, the below-200 evo, trail length, slot reuse): all caught. Suite 4,596 checks, 0 FAIL.

## TURN 372: dungeon's loadOut power-up ("Blessing Of Sal") and the Blade of Sal
level.js:24982-25036 (the power-up), 24315-24461 (sword()), 25063 (restoreBoss's onDeath).
- powerUps.pass / activated: dungeon assigns { pass: true, activated: false } once per page (`if (powerUps.pass ==
  undefined)`), so they outlive the run (powerups_salDefined / Pass / Activated in powerup.c).
- restoreBoss's onDeath (dungeon only): powerUps.spawn(position, "loadOut"). New power-up PU_LOADOUT: name "loadOut",
  size 40, colour #000000, through the ordinary spawn (duplication etc. apply as for any name).
- Its effect (if m.alive) opens the "Blessing Of Sal" grid (DRAFT_LOADOUT): Speed Boost, Defense Boost, Damage Boost,
  and the Blade of Sal while pass == true. No research button. Its cancel button (shown unless isSuperDeterminism; "?"
  with an unused isCancelTech, else "x") is endDraft("buff", true); with isCancelTech's first cancel the JS's
  requestAnimationFrame(powerUps["buff"].effect()) throws, so the grid stays open, which the C's early return matches.
- choose(1): squirrelFx += 0.25, squirrelJump += 0.1, m.setMovement(). choose(2) and (3) only close the grid: the
  "Reduce damage by 5%" / "Increase damage by 10%" boosts do nothing in n-gon. choose(4): pass = false and a window
  keydown listener is added, which outlives the level, the run and death.
- The listener (level_salKeydown, called from main.c for every keydown, title screen and pause included, key repeats
  too): event.key "Shift" (either Shift). activated false: sword() and activated = true; true: every isSword mob dies
  and activated = false once per living mob (still true when no mob is alive). Each listener runs per keydown.
- sword(): mobs.spawn at the player, 5 sides, radius 30, transparent; density 1; vertices rotated pi (body.axes kept:
  the vertices are mutated in place, so collisions use the pentagon's axes); category bullet, mask mob | mobBullet; not
  dropping power-ups, shielded, unblockable, a bad target, no health bar or body, isSword. do: health = Infinity; the
  first mob (not isSword) it collides with takes damage(0.25, true) and a 25 circle; it sits 100 along the aim and 30
  up (0 with down held) at angle m.angle + 2 pi; vertices 0, 2, 4 at 550 along the blade on its first cycle
  (setNoseShape), then 2 at 50 and 0 / 4 at 333.3; drawn with its radial gradient blade, a dashed zig-zag and a
  gradient core; energy - 0.002 a cycle while energy > 0, else death and activated = false.
NOT PORTED: the rotated 16px Arial "Ω" at vertex 2 (no rotated text, no Ω glyph), the blade's shadowBlur, the
grid's HTML styling (circle-grid colours, the coloured "Mythical Las Slayer" words).
Correction to turn 371's entry: mob.damage's second argument is isBypassShield, not a defense bypass; the scythe's
`damage(dmg, true)` bypasses the shield.
Test [486] (17 checks). 10 mutants (the pass gate, squirrelJump, onDeath, ShiftRight, the off-toggle's death, the 30 up,
setNoseShape's index, the energy drain, the 0.25, the shield bypass): all caught. Not seen in a screenshot. Suite 4,613
checks, 0 FAIL.

## TURN 373: isCancelTech's re-run, and the player's own pick
- powerUps.endDraft(type, true) with isCancelTech and cancelTechCount 0 (not entanglement): cancelTechCount++, then
  requestAnimationFrame(() => powerUps[type].effect()) and return, so the grid stays open and the game stays paused.
  The C counted it and returned, with no re-run. It now queues the re-run on the turn-369 animation-frame queue: next
  frame the tech / gun / field draft is dealt again, and the drafts' existing `cancelTechCount === 1` branch triples
  its choices and moves the count to 2. dungeon's "buff" grid has no powerUps.buff, so its callback throws a TypeError
  and nothing happens: that grid stays open until a pick or a second cancel.
- Found while porting: every gun, field and tech orb in the SDL game went through powerups_draft_autoPick(), the
  headless stand-in for the player's click, so the game picked a random card the moment an orb was touched and the
  choose screen never waited. main.c now sets powerups_interactiveDraft (unless NGON_AUTOPLAY), and the stand-in only
  picks in the headless build and in autoplay. The re-run follows the same rule (it calls the orb effects).
Test [487] (10 checks). 5 mutants (no queue, inline re-run, the interactive gate, buff mapped to tech, gun mapped to
tech): all caught. Not played by hand. Suite 4,623 checks, 0 FAIL.

## TURN 374 - closed timelike curve's outer loop on the callback queue

The tech's `function loop()` is now a requestAnimationFrame callback (`tech_ctc_loop` in src/tech.c) that checks `!paused && alive && cycle % 720 == 0`, queues the inner callback, and requests itself again, as the JS does. Before, it was an ephemera: it ran inside the cycle rather than after it, and it stopped whenever the ephemera list was cleared (a level change). Now it keeps running through paused frames and level changes. The CTC block in the tech tests (headless_test.c, "closed timelike curve: 5 field orbs") was rewritten with 6 new checks (loop requested not ephemera, beat queues inner plus loop, only loop left after the rewind, paused and dead beats, survives a level change). 3 mutants caught (no re-request, no paused guard, no alive guard). Known limit: taking the tech again in the same run adds a second loop, as in JS; the queue holds 64 callbacks.

## TURN 375 - the other fillText sites (dq_text with rotation, outline and the Arial face)

dq_text became dq_textEx: a font (mono, bold mono, or Arial), an alignment, a rotation about the anchor, an optional strokeText under the fill, and strings up to 127 characters (128 per frame). The renderer turns each glyph about the anchor (SDL_RenderCopyExF) and draws an outline as the text at 8 offsets of half the line width. The sans face gained the Omega and the cent sign (tools/make_font.py; every other glyph is byte-identical). One fact was found on the way: n-gon's canvas starts with textAlign "center" (setupCanvas), so a fillText that sets no alignment is centred.

Ported: dungeon's sword Omega (16 px Arial at vertex 2, turned m.angle + PI/2, drawn 55 px along the turned y axis); temple's six red "!" (100 px Arial) while the third boss's trap runs; downpour's mute readout ("Audio:", "Muted"/"Unmuted", the speaker and its two arcs, red when muted; one field bound to the statement slot of the "Audio:" fillText); and damage numbers: simulation.dmgNumbers, mob.damage's log and per-hit numbers (engine bullet and block hits pass the contact point), the every-30-cycles log display, the 50 px number at a mob's death, and the player's heal, energy and health numbers. Numbers show only when localSettings.showDmgNumbers is on; the SDL game has no menu for it yet (the saved settings file can set it).

Not ported, and why: simulation.testingOutput (a developer readout); temple's shadowBlur glow; stroke width is approximate; the text is still a scaled bitmap, not a true vector font.

Test section [488] has 43 checks. 12 mutants over the new code: 11 caught, 1 equivalent (swapping the two rows of the "!" pairs changes only the draw order of identical texts). Two mutants survived at first (the bullet and block isDmgText flags, the death number's offset); tests for those were added and the mutants are now caught.

## TURN 376 - tunnel's secret-room terminals, and the gameplay that came with them

The C tunnel had no customTopLayer at all, so more than the screens was missing. Ported from level.js tunnel(): the animation state (secretAnimTrans / secretAnimTime and the second pair, secretRoomTrans, fireDmgLevel, hasMob, emergencyActivated) in one state field before the controller; the buttonSec / buttonThird animation (+2 a frame under the button, -1 plus the +3 hold while the 150-frame timer runs); `secretHazard.level(emergencyActivated)`; `door.isClosing = hasMob` (the door never closed before); the room veil (alpha secretRoomTrans, 250 down to 85 inside the room) and the opaque wing over the door side while mobs live; fire damage (the 26 flame points, a 50 px range test, the orange and red bars, `takeDamage(0.001 * (1.5 * inRange + 1))` once the level passes 0, the three flame bundles at the player's feet); the 145 ambient drawFlame polylines a frame (cosmetic randomness) and the nine stalks; drawProject (four cone faces, then the glowing screen from two thirds); both terminals' text, ring, dot and "n-gon inc"; and the emergency: with secretAnimTrans2 at 60 and tech.totalCount >= 10, five exploders at (1614, -3900) (radius 40 + ceil(random * 50)), plus a random mob each at >= 25, then emergencyActivated latches. The shove into x 2800 now ignores dead mobs (the JS array has none).

Two JS quirks kept on purpose: the stroke colour "#00ff00" + hex(floor((t - 40) * 6)) is not a colour when the alpha is one hex digit (t = 42), so the ring keeps the previous stroke style that frame; and the ring path is stroked twice (width 3, then ring plus the line to the dot plus the dot at width 4), so terminal 2's lineWidth is 4 whenever terminal 1's text is up.

Not ported: the shadowBlur glow around the screen rectangle (same limit as the other glows); the secret room's text is the scaled bitmap font like every other text.

Test section [489] (84 checks, suite 4,747, 0 FAIL). 22 mutants over the new code; the first batch left 7 alive (hold +3, the 150-frame timer, emergency feeding trans2, totalCount 9 and 24 boundaries, exact fire damage, the 50 px range, terminal 2's line width), and tests were added for each. A second batch shell-split two patterns on "||" and ran stale binaries; those were rerun. All killed. Screenshots: NGON_AUTOPLAY_LEVEL=tunnel with NGON_AUTOPLAY_AT=3600,-3560 (terminal 1, "AREA HAS MOBS.") and NGON_AUTOPLAY_NOMOBS=1 with 1620,-3545 (terminal 2); the shove makes terminal 2 unreachable while any scoring mob lives, as in n-gon.

## TURN 377 - intervals' quiz screens

The intervals quizzes' gameplay has been ported since turn 299; their screens were not. Ported from level.js intervals() draw() and the custom loop: each chamber's tint and label (green and "✓ " once passed), and, while the player stands in a chamber, the 950 x 675 panel with its border, the bold title, the score bar and "N / 20", the piano (eight white keys, five black, the question's notes lit and folded into one octave; chamber 1 lights the root and the top), chamber 2's "N steps" and its cents (toFixed(1)), the "listening..." and "(x.x ¢)" lines for the audio case (unreachable here: audioAvailable is false, as n-gon without audio), the prompt, the eight option buttons (the interval name under the abbreviation for chambers 1 and 2) with the hover, answered and wrong colours, and the feedback line "✓ correct" or "✗  answer: X". Each piece runs at its own closure statement: the chamber loop at boundary 2, Q1/Q2/Q3.draw() at 3, 4 and 5, then the doors.

n-gon's quirks kept: the hover is computed on the drawn grid (panelY + 260) while onClick tests panelY + 210, so the top 60 px of a drawn button answer that button, the next 18 px answer nothing, and the bottom 32 px answer the button below it (in the last row, nothing); and the red "wrong" highlight goes to the button under the cursor, not the one that was answered.

The baked monospace font gained ✓ (U+2713) and ✗ (U+2717) from DejaVu Sans Mono (Liberation Mono has neither; DejaVu is the usual browser fallback; the bold styles take DejaVu Sans Mono Bold, which also changes the bold ↧), and ¢ from Liberation Mono.

Test section [490] (32 checks; suite 4,779, 0 FAIL), with a test probe (intervals_probe_set) that fixes a question so the piano checks do not depend on the random draw. 20 mutants over the new code: 13 caught at once; 6 survived (the black-key width, the top key, the octave fold, the bar reading qNum instead of correct, the red highlight without the wrong-answer test, the name lookup) and were killed by the added tests; 1 is equivalent (ceil versus floor of 8 / 4). Screenshots of all three chambers (NGON_AUTOPLAY_LEVEL=intervals, NGON_AUTOPLAY_NOMOBS=1, NGON_AUTOPLAY_AT at each chamber) match the layout; the ✓ ✗ ¢ bitmaps were checked by rendering the baked glyphs. The intervals line is gone from the "not ported" list in TURN 375.

## TURN 378 - zenith's "IX" seen on screen, and the Apostle of Destiny boss bar

"IX" (turn 367) is now confirmed in a screenshot: bold crimson over the custom layer's grey band at (-2325, -16550), as customTopLayer draws it after level.custom. Autoplay aids added for it: NGON_AUTOPLAY_LEVEL now also names the current level in level.levels (zenith's ephemera checks it), NGON_AUTOPLAY_PRE="x,y" poses the player for frames 40-59 (and holds health at max until frame 300, since the apostle kills a posed player), and NGON_AUTOPLAY_SHOT=N captures one more frame.

The "zen" ephemera's boss bar is ported. n-gon draws it under ctx.setTransform(1, 0, 0.5, 1, 0, 0), in canvas pixels, once the player has passed x -7500 and while the apostle lives: the dark track (width2 / 2, height2 / 10, width2, 30), the red fill at width2 * health, the pink inner bar inset 10 (its width goes negative below health 20 / width2, and canvas fillRect then spans left of x + 10, which is kept), the 5 px black border, and then, with the identity transform, "Apostle of Destiny" in bold 20 px monospace with a 4 px black stroke. Every rectangle goes through the skew x' = x + 0.5 y, so each is a parallelogram; the border is four bands and four round-join corner discs, all skewed, which is the exact shape of a stroked rectangle under that transform.

New in the draw queue: a screen flag (dqScreen, copied into each entry like dqLayer); the renderer swaps in the identity camera for flagged entries (rd_camera_screen). canvas.width2 / height2 come from simulation.screenW / H halved: simulation.canvasW2 / H2 are never set by the SDL build (only simulation_setupCamera reads them, and the renderer has its own camera), which is noted here and left as is.

Test section [491] (12 checks; suite 4,791, 0 FAIL). 11 mutants over the bar: 9 caught at once; the red fill at full health and the zero-width skip survived until a half-health and a zero-width check were added. Screenshot: NGON_AUTOPLAY_LEVEL=zenith NGON_AUTOPLAY_PRE=-8000,300 NGON_AUTOPLAY_AT=-2325,-16300 NGON_AUTOPLAY_SHOT=250 shows the bar, the name and "IX" in one frame.

Not done: dungeon's and underpass's restoreBoss bars (level.js 27060 and 30113) use the same slanted transform, but their customTopLayer also redraws the whole map first "so the boss bar renders over the map"; that ordering needs its own look.

## TURN 379 - dungeon's and underpass's customTopLayer: the map redraw and the restoreBoss slanted bar

Both levels set color.map to '#00000000', so their map is invisible until customTopLayer redraws it. That function runs door.draw() and then fills every map piece in rgba(68,68,68) "so boss bar renders over the map", over everything the earlier layers drew; after that, for each mob with restoreBoss, it draws a slanted bar under ctx.setTransform(1, 0, 0.5, 1, 0, 0): a grey track rgba(100, 100, 100, 0.3) of (width2 / 2, height2 / 10, width2, 30) and a black fill rgba(0,0,0,0.7) of width2 * health. Both are now ported as rb_topDraw (a draw field in the top layer, drawn from underpass_build, so level_dungeon gets it too). The bar reuses zen_skewRect and the screen flag from turn 378. The door's draw moved to the top layer (drawLayer 1) so it comes before the map redraw, as in JS. A dead boss draws no bar (n-gon removes dead mobs from mob[]); the map is redrawn either way. A fill of zero health draws nothing, as canvas fillRect does.

Dungeon has 83 map pieces in this port and underpass 82; both counts come from world.nMap, not a constant.

Test section [492] (20 checks over both levels; suite 4,811, 0 FAIL). 8 mutants (door layer, map colour, map count, fill without health, track y, dead check, screen flag left on, field layer): all caught. Screenshots: NGON_AUTOPLAY_LEVEL=dungeon (or underpass) NGON_AUTOPLAY=300 NGON_AUTOPLAY_SHOT=250 show the redrawn map and the bar.

Not done: the temple's screen-space room timer bars (canvas.width2 - 288, level.js ~17341), which the screen flag now allows.

## TURN 380 - temple's wave timer bars (DrawHandler.waveTimer)

customTopLayer's waveTimer evaluates three room conditions (first room with room1 cycles under 2400; second room with room2 cycles above 0 and under 2160; third room with room2ToRoom3Anim under 540) and draws in a Promise.then, so the draw happens when the frame's task ends, after everything else the frame drew. It is now a top-layer field (temple_top) that queues one microtask per true condition; the microtask pushes the draws in the last queue layer (DQL_EPHEMERA) with the screen flag, then restores the flag and layer. Under the identity transform: a "#0004" track at (width2 - 288, 50, 576, 20) (written as rgba, since the colour parser takes no 4-digit hex) and a fill of the same top-left: "#0cf" at 0.96 * (600 - room1 cycles % 600); in room 2, "#000" when ceil(cycles / 720) is odd, else "#e1d7ff", at 0.8 * (720 - cycles % 720); in room 3, "#000" at 1.6 * (540 - anim). width2 is the window halved.

Limit: the cloak's end-of-frame mask (m.drawCloak) is applied after the queue, so with the cloak active the bar sits inside the mask; n-gon's bar is drawn after the cloak and is never masked. Not corrected.

Test section [493] (12 checks; suite 4,823, 0 FAIL), with a probe (temple_probe_setClocks). 9 mutants: 8 caught at once; the restore of the draw layer survived because the test reset it, and a check that reads the layer after a room-1 run now kills it. Screenshot: NGON_AUTOPLAY_LEVEL=temple NGON_AUTOPLAY_NOMOBS=1 NGON_AUTOPLAY_AT=1000,-3000 NGON_AUTOPLAY_SHOT=250.

## TURN 381 - Promise.then draws after the cloak mask; m.drawCloak while decloaking

In n-gon, m.drawCloak (inside m.hold) erases everything drawn so far outside the ellipse (destination-in) and then clips every later draw to it, until normalLoop's ctx.restore(). The C applies the same result at the end of draw_world, which is equivalent for every draw before ctx.restore(), screen-space ones included (a canvas clip is in device pixels, so setTransform does not lift it: dungeon's, underpass's and zenith's slanted bars stay masked). Draws made after ctx.restore() are not: the cursor (already drawn after the mask) and the Promise.then draws. New queue layer DQL_AFTER, drawn after the mask and after the cursor; temple's waveTimer now draws there, so its bars stay visible while cloaked.

Found on the way, in player.c's field_cloaking: n-gon calls m.drawCloak() in both branches, the cloaked one and the one where the field grows back by 90 a frame up to 4000 (which also sets fieldDrawRadius = fieldRange). The C masked only while cloaked, so the expanding ellipse after a decloak was missing, and it stepped fieldPhase by 0.007 at the top of the hold every frame plus again in the mask (twice a cloaked frame, once when not cloaked at all). Now one step per drawCloak call, the mask in both branches, the ring only while cloaked.

Screenshot aid: NGON_AUTOPLAY_FIELD now keeps fire off on a level (the level's auto-fire was overriding it), and for field 7 releases the field button, since holding it drains the energy and the cloak never comes on. templeCloak298.png: NGON_AUTOPLAY_LEVEL=temple NGON_AUTOPLAY_NOMOBS=1 NGON_AUTOPLAY_AT=700,-3500 NGON_AUTOPLAY_FIELD=7 NGON_AUTOPLAY_SHOT=298.

Test section [494] (6 checks) plus [493]'s layer check now on DQL_AFTER; suite 4,829, 0 FAIL. 5 mutants (waveTimer layer, top phase step, mask only while cloaked, no fieldDrawRadius on decloak, ring always): all caught. The renderer's placement of DQL_AFTER is not covered by the headless suite; the screenshot shows it.

## TURN 382 - pause screen: the "damage numbers" checkbox

index.js's pause menu has a "damage numbers" checkbox (build.showDmgNumbers): it flips localSettings.showDmgNumbers and writes localSettings to localStorage. The SDL pause screen now has the same box under "P to resume" (the tech list moved down 40 px): click it, or press N while paused, and the flag flips and localSettings_save runs. The numbers themselves (ephemera, turn 375 on) already read the flag. Only this one setting of the menu was asked for; "performance mode" (isHideHUD) still has no control.

Not tested by the headless suite (the code is in main.c, which it does not link); checked by the screenshot only, the click and N paths by reading. The screenshot is of an unchecked box.

## TURN 383 - live test of the pause checkbox

NGON_AUTOPLAY_DMGTEST: frame 905 clicks the checkbox at its centre (ev.click, mouse set), frame 911 sends the KeyN event, and the flag is logged after each (stderr DMGTEST). Run: NGON_AUTOPLAY_DMGTEST=1 NGON_AUTOPLAY=915. Result: after the click flag=1, after N flag=0; the frame-913 screenshot shows the box empty, matching the N result. The click and N paths are now exercised live, not by reading.

## TURN 384 - pause screen: the "performance mode" checkbox

index.js build.hideHUD flips localSettings.isHideHUD (forced false while simulation.isTraining), writes localStorage, and removes and re-adds the "dmgDefBars" ephemera; the C's hud_cycle reads the flag every frame, so the flip is enough. The SDL pause screen has the box under "damage numbers" (click, or H while paused); the tech list moved down another 30 px. The flag already drives the gameplay effects (spawn cap, mob body mass limit, HUD hiding).

Live-tested with NGON_AUTOPLAY_DMGTEST (frames 907 click, 909 H): click gives hide=1 and leaves the damage-numbers flag alone, H gives hide=0. Not covered by the headless suite (main.c). The training-mode guard is by reading only.

## TURN 385 - the 3DS draft layout and the ban-list box

The PC draft grid (620 px cards, 16 px text) cannot fit a 3DS. The 3DS layout is new code, not a port (n-gon has no 3DS screen): the bottom screen (320 x 240, touch) lists the card titles, and the top screen (400 x 240) shows the selected card's title and full text. Controls: D-pad / circle pad up and down step the selection, skipping incoherent cards and wrapping; A picks; a tap selects, and a tap on the selected row picks; 1-9 still pick on PC; research and cancel are buttons on the bottom screen (X, Y). Seven rows fit ((240 - 22 header - 30 buttons) / 24); more cards scroll, and the selected row is always on screen. The layout and hit-testing are platform-free (src/ui_logic.c), so the headless suite tests them.

The title page has n-gon's "banned levels:" box (index.html #banned). PC: click it or press Tab, type, Backspace; Enter, Esc, Tab or a click elsewhere leave it (Esc no longer quits while it has focus). Every edit is index.js's "input" event: localSettings.banList takes the value and localStorage is written (if isAllowed). The box shows the end of a long list, as a scrolled input does. 3DS: a tap opens the system keyboard (swkbd) with the current list; the confirmed text is written once.

3DS status, plainly: there is still no 3DS backend (no render_3ds.c, no 3DS main), and this environment has no devkitARM. src/platform_3ds.c (the swkbd call and the hid-to-event mapping for the draft) is only syntax-checked: tools/check_3ds.sh runs arm-none-eabi-gcc -fsyntax-only against libctru's headers from GitHub. It has never been linked or run on hardware or an emulator. The 3DS screens are previewed on PC with NGON_SCREEN=3ds: a 400 x 480 window, the top screen over the bottom one (x 40); the world is drawn at 400 x 240 in the top screen, and the PC HUD is not adapted to it.

Tests: section [495] (25 checks): layout bounds and overlap, hits on rows, gaps and buttons, 7-row fit, scroll down by one at the boundary, scroll to card 9, no scroll while visible, back to the top, stale scroll reset, the 16-row clamp, D-pad skip and wrap, text box append / truncate / Backspace / UTF-8 / full box, banList written to localStorage only when isAllowed. Suite 4,854, 0 FAIL. 7 mutants on ui_logic.c: 6 caught at once; the scroll boundary (>= vs >) survived and is now caught by the card-8 check. Live runs: NGON_SCREEN=3ds NGON_AUTOPLAY_DRAFT=1 drives research and cancel by tap, Y cancel, the gun by Down + A, the field by two taps, and a 9-card draft scrolled to card 8; NGON_AUTOPLAY_BAN="temple, biohazard " clicks the box, types, backspaces, and checks localStorage and that Enter only leaves the box.

Fixed on the way: my first edit of the draft script dropped its gunDraft / fieldDraft calls; caught by the run log (no gun draft opened) and restored.

## TURN 386 - the difficulty power-up's menu (and two fixes it exposed)

The black "difficulty" power-up spawns on the first level (and from the "difficulty" tech). Grabbing it only played the grab animation; its menu was marked not ported. Now ported (powerup.js:619): the grab pauses the game and opens the menu, drawn over a canvas fill of rgba(150,150,150,0.9) and under nothing but itself (the HUD sits between, as the DOM does). A vertical slider 1-7 (1 at the top), the seven constraint rows (rows above the chosen mode at opacity 0.15), the completion records (U+2686 for modes 1-5, U+2687 for 6 and 7, baked into the mono font from DejaVu Sans Mono), and "confirm difficulty parameters".

The slider sets a STRING (its .value) and fires only on a change; a row click sets the NUMBER i, every click. Each sets localSettings.difficultyMode, runs lore.setTechGoal and setDamageAndDefense, clears levelsClearedLastGame and the stored entanglement, writes localStorage, then runs level.setConstraints. Confirm is level.unPause (30 immune cycles; unpaused only when alive) and, on the first level, if the mode is !== the one at the grab (so the number 2 and the slider's "2" differ), redoes setDamageAndDefense, removes every power-up and re-runs level.initialPowerUps. Approximations: the 8 px UI font replaces the HTML's bold and coloured spans, there is no 0.5 s opacity transition, and Up / Down step the slider (the focused range input's keys; my reading is that Down raises the value, since 1 is at the top). The 3DS layout puts the rows' full text on the top screen and the slider, short rows and confirm (A) on the bottom one.

Fixes found on the way:
- powerups_setDamageAndDefense did not end with spawn.setMobTypeSpawnOrder() (powerup.js:618). tech.setupAllTech and walk call it, so every run skipped one seeded shuffle and pickList reset. Added. The RNG shift exposed two tests that only passed by chance: reincarnation checked "more mobs than before" (true only when a Math.random() < 0.5 extra came up; now one or two per mob), and an intervals branch expected a plain button where the hovered button is the right answer (now #c8ffe0).
- level.initialPowerUps waits until simulation.cycle passes cycle + 10 (a requestAnimationFrame loop: "wait to spawn power ups until unpaused") and spawns a field power-up instead of the starting ones when loreCount is 6. The C spawned at once and had no lore branch. Both fixed. The closing setAngularVelocity spin is not kept (the C's power-ups do not rotate).

Still not ported: the "instructions" power-up's menu.

Test section [496] (20 checks; suite 4,872, 0 FAIL). 8 mutants (history reset, type-aware !==, first level only, isChoosing, alive check, goal >, lore 6, spawn order): 7 caught at once; the spawn-order call survived and is now caught by a pickList check. Live: NGON_AUTOPLAY_DIFFICULTY=<row> grabs the power-up, drags the slider from 4 to 5 (string), clicks the row (number), confirms; mode 6 gives 0.5x damage and only the starting gun, mode 1 gives 2x damage and the 9 extra power-ups. Works with NGON_SCREEN=3ds too.

3DS backend: not started. This environment has no devkitARM (pkg.devkitpro.org is blocked by the network allowlist) and the connected computer (Windows) has no shell this session can use, only file transfer.

## TURN 387 - the 3DS backend (render_3ds.c), shared renderer, 3DS build files

render_sdl.c was split: everything that is only maths (the camera, colour parsing, fills by triangle fan and ear clipping, the nonzero scanline fill, gradient fills, circles, arcs, lines, the radial and lgrad bands, the font layout, rd_ui_text and its wrapping, rounded rects) moved unchanged to render_common.c; a backend supplies five primitives (rb_tris, rb_fill_rects, rb_glyph, rb_glyph8, and the screen size) plus the platform calls (render_backend.h). The SDL build after the split was checked against 29 deterministic autoplay screenshots taken before it (title, play, HUD, dungeon, zenith, temple cloaked, ban box, difficulty menu, pause): all 29 identical to the pixel. The suite is unchanged (4,872, 0 FAIL).

render_3ds.c (citro2d) implements the same interface. The game sees the 400 x 480 layout NGON_SCREEN=3ds previews (top screen over the bottom one at x 40), so main.c's 3DS layouts need no changes; on the 3DS main.c sets that layout itself, keeps localStorage at sdmc:/3ds/n-gon/localStorage.txt and opens the system keyboard for the ban box. The canvas (which keeps trails between frames) is a 512 x 512 RGBA8 render-target texture; the overlay (HUD, menus) is recorded and replayed over it on both screens. Fonts are A8 textures laid out exactly as tex3ds lays them out (its swizzle table, copied). Controls are in BUILD_3DS.md. zenith.c's Date.now uses osGetTime on the 3DS.

Verification, plainly: tools/check_3ds.sh compiles all 20 source files of the 3DS build with arm-none-eabi-gcc against libctru, citro3d and citro2d headers from GitHub (the network here does not reach devkitPro's package server). Nothing is linked or run. Unverified until the user's build: the link, the canvas texture's orientation (NGON_3DS_CANVAS_FLIP switches it), the citro2d budget (16,000 objects a frame; dropped draws are counted on screen), speed on an Old 3DS, memory (the x86 build's static data is 18 MB; ARM's pointers are half the size). Skipped on the 3DS: "saturation" (needs a pixel read-back) and screenshots.

Files: src/render_common.c, src/render_backend.h, src/render_3ds.c, Makefile.3ds, BUILD_3DS.md; render_sdl.c rewritten over render_common.c; platform_3ds.c keeps only the system keyboard (its button mapping moved into render_3ds.c's rd_poll_events).

## TURN 388 - simulation.js work found in the tree, unrecorded

At the start of turn 389 the working tree held changes made after the turn-387 zip that no audit entry described: a new src/sight.c (simulation.sight and lineOfSightPrecalculation, subway's drawMapSight), the vertical camera flip moved into simulation.c (flipT / flipS, rd_set_flip in the renderers), the cooldown cursor (drawCursorCoolDown), circleFlare calls in tech.c and powerup.c, switchGun, mouse-move semantics in main.c, clearMap's drone count flags in bullet.c, tests [497] and [498], and sight.c added to Makefile, Makefile.3ds and tools/check_3ds.sh. They are marked "turn 388" in the code. They were checked at the start of turn 389, as found: both builds compile, the suite passed (4,906, 0 FAIL), the 3DS compile check passed (21 files). simulation.js went from 70.6% to 87.9% with them. No mutants were run on them in turn 389.

## TURN 389 - simulation.js: drawCircle, draw.body's variants, the level-info screen; the done checklist

drawCircle (simulation.js:252) draws each entry and then counts it down: `if (time) time--; else if (!m.isTimeDilated) splice`. An entry pushed with time T is drawn T + 1 times and survives time dilation. The C counted down first and removed at <= 0, so it drew T - 1 times, never drew a time-0 entry, and dropped entries under time dilation. simulation_run_drawList now draws (into the draw queue, after b.bulletDo's draws) and counts down in n-gon's order; main.c no longer draws the list itself.

draw.body has three versions in n-gon. startGame picks the performance-mode one (fill, no stroke) or bodyDefault. Dojo replaces it for the rest of the run with one that skips hidden bodies (its vanishing blocks), and the C drew hidden blocks. Now simulation.drawBody selects the version, and PBody has the `hidden` flag dojo sets.

nextLevel's level-info screen (level.js:1131). Before "final" and "reactor", unless in performance mode or dead, n-gon pauses for 240 animation frames. It shows the level list (cleared levels plain, the next bold and unblurring, the rest blurred), and each frame wipes and strokes every body as a dashed wireframe whose dashes grow until the outlines are whole. Then it unpauses with 30 immune cycles. The pause and count are level.c's (level_newLevelDraw, a requestAnimationFrame callback); main.c draws the wireframe and the card. Not drawn: the one frame between nextLevel and the first callback. Approximations: the blur is a smear of faint copies, the bold is a doubled draw, and the unblur easing is a smoothstep. Two older tests ([323], [326]) end on a level whose next is "final" and now reset the info screen.

Test section [499] (20 checks; suite 4,926, 0 FAIL). 10 mutants (removal under time dilation, draw before the count-down, performance-mode body, the performance-mode and alive gates, 240, final, dojo's body, unpause only when alive): 9 caught at once; the alive check on unpause survived until the "dead by the last frame" check. Live: NGON_AUTOPLAY_LEVELINFO=1 NGON_AUTOPLAY=360 (into "final" at frame 100; shots at 105, 220, 338; unpaused at 340).

DONE_CHECKLIST.md: what "100%" means for the port, every remaining gap as ported, open, justified or the owner's decision, and the rule that the PC and 3DS builds differ on purpose: full detail on PC, simplified drawing allowed on the 3DS, identical gameplay.

## TURN 390 - mutation sweep over the turn-388 code (sight, camera flip, switchGun, circleFlare)

92 mutants over sight.c, the flip loop, switchGun, circleFlare and their callers. The first pass killed 37; 54 survived, one pattern did not match. Survivors showed real holes in the tests, not in the port: circleFlare was checked only by counts, the flip only mid-way, sight only by counts and a few corners, and none of the ten callers' dup values was checked.

New checks, sections [500] and [501] (4,985 checks, 0 FAIL):
- sight.c is compared point by point with n-gon's own simulation.sight code run under node (tools/sight_oracle.js, scenarios in tools/sight_scenarios.json, generated header src/sight_ref_gen.h by tools/gen_sight_ref.py). 16 scenarios: crossings, a self-crossing piece, triangles whose lines cross outside their edges, walls cutting the circle on the right, left and both sides, a vertex 0.4 inside the circle, a plate 1.5 units in front of a corner, a slanted pair found by random search that tells the pi/4 mutant apart. The list is compared up to a rotation, because a point on the line y = 0 left of the viewer sorts first or last by the sign of a 1e-14 error and V8's atan2 and glibc's differ in the last bit; only points on that line may move.
- circleFlare: the random stream is replayed with a second xorshift in the test (mag, angle, colour per bolt; a frame: the 0.2 test, radius, time), and positions, radius, time and colour of every circle are compared. The slot logic is checked with 12 flares in a row and with a queued flare whose slot must not be reused.
- The flip: the mouse flips once (not every frame after the midpoint), the unflip's last frame sets the transform back, flipCameraVertical(0) and unFlipCameraVertical(0), and the frame counts of every caller: gravitron 60 and 60, interferometer 120 and 120, the upside down 900.
- All ten circleFlare callers: the dup value, and no flare while the log is open or in experiment selection. Strange attractor's remove, and cancelling a draft with isCancelDuplication.
- Subway: after a station change the line-of-sight precalculation belongs to the new map.
- switchGun: the inventory index wraps; the wave gun keeps its waves without isLongitudinal.

One real fix: the spark's drawList push called cosmetic_rnd() three times inside one argument list, and C leaves the order of argument evaluation open. JS draws radius first, then time. Now explicit.

The second pass killed every survivor except six that are equivalent code: circleFlare's boltNum x 299 (every real dup gives an integer bolt count, so the loop runs the same times), the slot test `k == flareGlobalLoop` (a finished flare is never referenced again, so reusing its slot is the same), the three clamps in circleLoS (`best.dist >= distance`, and the two `>= radius`: a ray with no hit already carries its end point as the best), and the 1.0 tolerance on a circle point (the error is 1e-13).

## TURN 391 - level drawings: rooftops, aerie, basement, vents, archipelago, LaunchSite, ngon (and stale notes)

The checklist's list of "biggest" drawing gaps was wrong. Per-level emit counts (`measure_port.py --units level`) put underpass (about 106 missing), dungeon (100) and stereoMadness (91) far ahead; the named items were 3 to 8 each. Four of the six "decor" levels named (satellite, stronghold, crossfire, and basement's draws) were already drawn by the decor table; their NOT PORTED notes were stale and are replaced.

Ported (each checked against level.js line by line):
- rooftops and aerie: the `if (isBackwards)` / `if (backwards)` fillRect in both layers, per flip. aerie's flipped closures do not mirror the not-backwards rect exactly (-4050 - 550, -3650, 550, 400); kept.
- basement, reversed: level.custom sets door.isClosing from buttonDoor (up: open) and doorPlateform.isClosing from buttonPlateformEnd (up: closing), then calls door.openClose() twice and doorPlateform.openClose() once. The C left both doors on their default open-ing and drove each once a frame; now the closure drives them and their own fields do not. `hazard.level(button.isUp)` (never called in the C) runs every frame. The reversed buttons get their statement slot by hand: the generator numbers buttons over both branches, the run only counts the built ones.
- vents: spawnStreamer / drawStreamers (forEach + splice skip kept), the customTopLayer shading (rect, or the L-shaped path while bu0 is down), `ro0.rotate()` inside `if (bu1.isUp)` (the C never drove that rotor), and the two wind zones moved to their statement after the buttons' queries (they ran a frame behind). Streamers draw from cosmetic_rnd.
- archipelago: the perlin (permutation shuffled with cosmetic_rnd at build), the three water surfaces in customTopLayer (one vertex per unit of width; vertices outside the camera view are left out, same pixels, and the renderer's 4096-vertex path limit no longer cuts the 10775-wide pool into a sliver), the water queries moved to customTopLayer, `if (!this.isOn) return`, the sky's radial gradient and the cover fill whose alpha follows toggle and button.
- LaunchSite: the beam (rgba(0, 255, 255, leverTimer / 5), two random #00f2ff lines) and the force inside it now run at `if (newMobsSpawned)`, before the toggle's query, as in n-gon (the frame the toggle turns on has no force); the light rain; the last room's cover; the yellow light. The beam's two `ctx.fill()` calls have no beginPath: they fill the canvas's current path, which is the previous frame's cursor. Only drawCursorCoolDown's ring encloses an area, so with the shotgun cooling down n-gon paints a radius-11 disc at the cursor, cyan then #00f2ff, under the world. Ported: main.c records the cursor path (simulation.cursorPathArc / cursorPathPos), the beam fills it in screen space.
- ngon: the mech statue (two legs with the double shift, joints, gradient head, the rim, the implicit line to the eye, the eye). Miter joins vs the port's round joins: every such corner falls inside a joint ring (the head's outer corner pokes 0.24 units out). Four spawn.bodyRect calls at y -10100 were live in the C but are comments in n-gon ("Never gonna give you up"); removed. hangingNGON (the hanging letters, their pins, needGravity) is missing entirely: gameplay, added to DONE_CHECKLIST.md.

Test section [502] (31 checks; suite 5,021, 0 FAIL). Two older checks passed by chance and are corrected: pitcher4 "has no shield" (n-gon calls spawn.shield at the default chance) and lineGroup's spacing (a shooter's shield sat at index 1). Field-count checks of rooftops, aerie, archipelago and LaunchSite updated for the new draw fields.

Mutation sweep, 41 mutants. Equivalent: `if (!this.isOn) return` (nothing in n-gon clears a water's isOn), and the main.c cursor record (main.c is not in the headless build; checked by screenshot). The rest were killed by [502] or by checks added after the first pass (the rotor, the shading gate, a hash-parity permutation for perlin's X & 255, water1's corner vertices, the gradient's radius and stops, the view cull, the knee's double shift).

Numbers: level drawing 53.5% -> 54.6%, project drawing 56.9% -> 57.7%, project strict 82.4% -> 83.4% (the stale notes are gone; ngon now carries a NOT PORTED marker for hangingNGON).

## TURN 392 - underpass and dungeon drawings

Most of the two levels' missing draws were real: level.custom's dynamic statements and every mob draw in their do() functions had been left out as "drawing only". Both levels share one C builder (underpass_build), so each port below covers both, with the dungeon's differences kept.

Canvas support added in canvas.c: setLineDash([on, off]) with lineDashOffset (the pattern restarts on every subpath, dashes stroked one by one) and lineCap. n-gon's setupCanvas sets lineCap and lineJoin to "round" for the whole game (index.js:330); the port mostly strokes with butt caps. This turn's code strokes round; the rest of the port is a new checklist item.

Canvas state that n-gon's code inherits instead of setting: several strokes here set no style (diveAttack's line, the drop's ring, drawField's arc, field mode 3's ring width) and two fills set no fillStyle (drawField in mode 2, and the dungeon's drawField in every mode). Their style is whatever the last code left on ctx: at mobs.loop draw.body's (color.blockS, 2) and fillStyle color.block, then each mob's do(), newest first, outside a save / restore. rbCx / rbFillCss follow that within these levels' own mobs.

Ported (each checked against level.js; underpass 28150-30068, dungeon 25150-27000):
- level.custom: the three clearRects (page background), the stroke of the seven triangles (#d8dadf, round caps), the glyph rects whose alpha follows sin(cycle * 0.015), the chain to the wrecking ball (dashed 125r / 125r, in the cursor's or the exit's style, with its lineDashOffset) and its drawList dot, the two cyan lines, and (underpass only, while the key is missing) the exit's seal with its three dashed arcs. The seal's image is a `new Image()` created each frame and never decoded when drawImage runs, so it draws nothing; its shadowBlur 10 is not drawn (no blur in the renderer). A stroke after the chain hits an empty path (beginPath follows), so draws nothing.
- wires: the quadratic cable from (wireX, -2375) via (wireX, -100), width |10 + floor(r * 10 - r * 10)|, butt caps, #111; a freed wire's fill becomes #111. (Width and wireX live in the mob's pinY / pinX, unused by an unpinned mob.)
- sniper and laserEM: the health bar (60 x 9 at x - 30, y - 42), the thruster flame (gradient triangle behind when far and remembered, in front inside repulsionRange), the body, pupil ring and eye (alpha health squared, written as String(number)); each in n-gon's order within do().
- laserSword: the beam to the hit point or to `look`, dashed then the 20-wide glow, the electricity, the hit's drawList ring. laserEM's is #50f / rgba(80,0,255,0.07), restoreBoss's #000 / rgba(0,0,0,0.07). The dungeon's laserEM calls the global vertexCollision, which tests nothing: its beam always reaches `look` and never hurts (the C returned before drawing).
- restoreBoss: drawField (field mode != 2 and mode 2; the dungeon's without save / restore and without its own fillStyle), the perfect-brake ring, pushM's electricity, diveAttack's line (n-gon puts sin on x and cos on y; kept), teleportAway's trails (one every call, a dot when the boss stays; a second while the player is unseen), the energy bar, thruster and body at globalAlpha 0.5 while immune, the damaged face below half health (flipped when facing left), harmonic3Phase's circles or ellipses, pilotWave's white "exclusion" ellipse (= difference with white) and energy arc, field mode 3's 1000 disc in difference with its dashed ring, field mode 6's saturation (underpass only).
- gun: the wave's arcs and the shaken outlines of blocks it hits, the drones' rings (underpass), the rail gun's field lobes (rgba(50,20,100,0.05); dungeon rgba(50,0,100,0.05)), the laser's charge disc, the pulse's three strokes and its dots.
- projectiles: laserMine's beams (black, 10) and triangle, and the lasers' drawList rings; drop's ring and disc (the dungeon's strokes twice); grenade's outline and its onDeath drawList ring (also missing before).

Not replicated, flagged [?] in DONE_CHECKLIST.md: the dungeon's laserMine sets strokeStyle = randomColor(...), which n-gon never defines. The ReferenceError ends that frame's loop every frame a laserMine lives. The C keeps playing the frame and draws nothing for the mine.

Fix found while testing: the new draw fields were pushed after level.custom's field, and older tests take the last field as the custom one; moved before it (draw order goes by statement slot, so nothing else changes).

Test section [503] (29 checks; suite 5,050, 0 FAIL).

Mutation sweep, 15 mutants. 13 killed by [503] or older checks. Survivors: the dungeon skip of the seal's field is equivalent (the draw itself also checks !rbDun); drawField's unmatched restore in the dungeon was not caught at first (cx_restore on an empty stack does nothing), so a check now draws drawField inside a translated save and tests that the caller's transform survives.  Re-run: killed.

Numbers: level drawing 54.6% -> 57.0%, project drawing 57.7% -> 59.4%. The proxy now credits underpass with 70 of its 135 JS emits; the dungeon still reads 31 / 131 because the shared C functions are attributed to underpass only. Part of the 2.4-point level gain is attribution: 27 C functions are tagged "(level.underpass)" so the tool stops crediting them to nothing.

## TURN 393 - round line caps and joins; stereoMadness drawings

### lineCap / lineJoin "round"
n-gon's setupCanvas sets ctx.lineCap and ctx.lineJoin to "round" (index.js:329-330) and runs at every level start (level.js:211). Only five places set "butt": the wire mobs (spawn.js 15208-15412, each set back), underpass / dungeon's wires (set back), clock's numerals (level.js 23220, set back at 23400, not yet ported), and crimsonTowers' raindrops, which are commented out. So "round" holds everywhere the port draws.

- Renderer: rd_thick_line is now a capsule (round caps, one convex fill, so a translucent line does not double); rd_thick_line_cap(..., false) keeps the butt quad. rd_stroke_path strokes a polyline as one nonzero fill (a quad per segment, a disc per join, discs at both ends when open), so translucent strokes do not darken at joins; rd_stroke_convex (map, mobs, blocks), rd_rect_outline and the field arc's outline use it. rd_stroke_arc adds round end caps to open arcs (wound with the ring). Half-circle segment counts follow the on-screen radius (4 to 32).
- Queue: DrawQ.butt (0 = round) on DQ_LINE / DQ_ARC entries; dq_strokePath's joins and caps use 12 to 48 sides, a multiple of 4 so the extremes along each axis are vertices. 24 dq_strokePath callers that passed butt now pass round; the spawn.js wire mobs stay butt. cx (the canvas emulation) defaults to round.
- Thin strokes (3 units or less) still go out as separate lines (the renderer keeps them at least a pixel wide); with round caps a translucent thin stroke is slightly darker where its segments meet. Noted in code.
- Checked by [504] (the queue and cx) and by a one-off renderer picture (capsule, butt bar, a translucent zigzag with no darker joins, a round-cornered square, capped and butt arcs, a zero-length dot).

### stereoMadness
The decor table already drew the static parts (the black lines, the magenta rects, the cyan and white fillRects). Missing, now ported:
- the 84 jump orbs: one path, each circle after a moveTo 20 right of its centre, so a short line joins it; radius 20 (1 + 0.1 sin(cycle 0.15)); filled with `document.body.style.backgroundColor` (the value last set, read before this frame's change, not the fading colour), stroked white at the lineWidth 10 the black lines left.
- the chain links: 72 strokeRects, 18 per colour (#FF0000, 88, 44, 11), width 10, round joins.
- a `ctx.stroke()` with no beginPath since the orbs: it strokes the current path, which is the last drip drawn this frame (each drip that draws does beginPath; arc; fill), or the orbs if no drip drew. Drawn the same way.
- the chain lines: one path that grows, stroked four times (#FF0000, then the path so far again in 99, 44, 22).
- the eight stars (drawStar: pulsing radii, stroked red 5, filled darkred; its `ctx.strokeSyle` typo does nothing).
- customTopLayer: the end tunnel's roof (rgba(68, 68, 68, a) by the player's height) and the 175-wide gradient strip (#7704FF00 to #00FFFF).
- coins: the "C" (two arcs joined by a moveTo line) and the ring 15 outside; while healing, a #00FFDD55 ring round the player. Coin outline #00000055, spikes and the hunter none (the C used the default stroke). The wounded spike's drawList disc (its random alpha stays on the level stream, as the C already drew it).
- the page background by section (#fb3310, #7704FF, #DD1111) and the end zone's #696969.
- the progress bar div (main.c, z-index 1): black 80vw x 20 at (5em, 80), radius 10; inside, a 1 px gray border calc(x / 1310 vw - 10px) wide. Its background is `m.eyeFillColor`, which n-gon never defines, so the assignment does nothing and only the border shows. (Corrected turn 401: m.eyeFillColor is "#000", player.js:46. The bar is black on the black outer bar, so the picture is the same: only the gray border shows.)

The body's background transition: stereoMadness sets `document.body.style.transitionDuration = "1500ms"`. transition-property's initial value is "all", so the background then fades over 1.5 s with "ease", and the duration stays for the rest of the session: every later level's background change fades too, unless the end zone set it back to 0. Ported as bodyBgTransitionMs and theme_bgTick (simulation.c): a new value in themeColor.background is the target, the shown colour eases toward it, and setting the same value again starts nothing. Not modelled: CSS's shortening of a transition that reverses an unfinished one.

The proxy counts stereoMadness at 20 of 108 JS emits: its strokeRects, orbs and chain lines are now loops over tables generated from level.js, which the tool counts once each. Every JS draw call of the level is accounted for in the list above or in the decor table.

Tests: [504] (8 checks) and [505] (17 checks); suite 5,075, 0 FAIL. Older checks that counted a thin stroke as one filled path now count lines (cone outlines, underpass's [503] strokes).

Mutation sweep, 14 mutants. Caps (6): 5 killed; cx's initial capRound is equivalent (cx_reset sets it before any use). stereoMadness (8): 4 killed at once; 4 survived the first pass (the orbs' fill in the shown colour instead of the set one, a beginPath between the chain strokes, a dropped section colour, the spike disc's alpha) and were killed after checks were added (a mid-fade frame, the second chain stroke's vertex count, every section's colour, the spike's drawList entry).

## TURN 394 - clock rebuilt (gameplay and drawings)

The checklist counted clock as 45 missing draw calls. Reading level.js:21736-23472 showed the C level was a skeleton: it had the map, the elevator, the light button and the mobs, but none of the level's machinery. It also built two things n-gon makes only in the cutscene (the blocks at (2310, -1900) and (2850, -2180), and a gear mob) and two platforms n-gon swaps in and out, and it lacked the tech power-up at (2700, -1675). Its note said the gear mob "re-shapes its hull every frame"; n-gon only draws the gear outline, the body stays a circle. The drawings cannot be right without the bodies they show, so the level is now ported whole:

- pendulum (rod plus a 300 bob, density 100) and the clock hand: Body.create compounds whose position is moved to the pivot by `who.position.y = y` (the parts stay; positionPrev does not move, so the first step sees the jump as velocity, kept), pinned stiffness 1 damping 1. The pendulum swings by setAngle(sin(cycle / 50) 0.3) and carries the player; the hand steps 15 degrees every 60 cycles, carries the player, and spawns a random mob at (300, 600) each time it passes 6.
- three map gears: a Bodies.circle disc plus teeth from getGearTeethVertices (teeth width 70 radians, as written), density 0.0001, turned by setAngle(cycle speed + rot); gear3 (r 1100-1500) reaches the left wall.
- pistons 1 and 2 (customDoor: setPos with its ray tests, piston 1's lock during the fight), driven by the crank angle, and their crush damage to the player and mobs; doors 3 to 7 (horizontalDoor) that open and close on sin((cycle + 15) / 25).
- the cutscene: 250 cycles after the player enters, the roof piece falls and a block replaces it; 100 later 15 background gears fall; then 40 gear mobs, one every 25 - (difficulty - difficultyMode) / 2 cycles; 50 after the last, the wall falls and a spinning block replaces it.
- the platforms at -200 and 825 that swap every half swing (customTopLayer).
- the light: once the button is pressed, a line-of-sight polygon from the lamp at (400, -2775), radius 2950, over the map, the mobs that are not plain circles (or are bosses), the pendulum, gear1, gear2, the player and a radius-31 circle at the player. clock's circleLoS is simulation.sight's with a domain; sight.c takes one now (outlines for the intersections, parts for Query.ray, extra outlines for the aimed-at vertices), with clock's own query point for the circle crossings. The wire to the lamp is an ephemera; while the light is off its strokeStyle "000" is not a colour, so canvas keeps the previous one (customTopLayer's color.blockS here).
- drawings: the background gears (drawBackgroundGear, drawFallingBackgroundGear), the belts and pulleys, the crank pins and rods, the lamp, the clock face and numerals, gear mobs' toothed outlines, the pendulum bob and gear3's disc over the map.
- numerals: n-gon strokes the clock's numerals with lineCap "butt". The decor generator now tracks lineCap (only clock's seven static strokes change); the dynamic numerals are stroked butt by hand.
- canvas: moveTo / lineTo / arc / curves with a non-finite argument are ignored, as canvas does (the belt code can produce NaN angles).

Known gaps, written in the code: the exit check runs at the start of level.custom (the runner's convention), n-gon's runs at its end; Math.random for the hand's mob pick and the gear fight stays on the level stream.

Tests: [506] (19 checks); [219] corrected (31 map rects plus the button base, 16 fields, the gear mob made by a probe). Suite 5,093, 0 FAIL.

Mutation sweep, 8 mutants: 4 killed at once; 4 survived (the roof falling at 200 instead of 250, the platforms' order, every gear mob with 5 teeth, the light's rays ignoring its domain) and were killed after checks were added (the roof still there at 249, which platform comes first, the teeth spread over 7 mobs, a two-square circleLoS where the near square hides the far one's corners).

## TURN 395 - warehouse, interferometer, arena drawings (and rooftops' elevator track)

warehouse was not a skeleton: its map, bodies, elevators or hoists and constraints were all in place. Only the drawing was missing, for two reasons. Every level.custom closure in warehouse sits inside an `if` (flipped or not, elevators or hoists), and the decor generator does not read closures in conditional contexts. The unflipped customTopLayer fills a Path2D (lightingPath), which the generator does not read either; the flipped one is written out with moveTo/lineTo and was already in the table.
- added: the elevators' tracks (elevator.drawTrack(): fillRect(holdX, y, 5, yTravel) in #ccc) or the three hoist cables (one 2 px stroke, rgba(0,0,0,0.15)); the five light fixtures (#444); the exit glow (#cff); the unflipped lighting fill. n-gon mirrors the flipped fixtures and exit by hand (920 - 40, -300 - 350, ...), and so does the port.
- rooftops called elevator.drawTrack() too and had no track: its elevator field now draws it.

interferometer: the custom background (the structure at x 1487 / 1925 in #c5c9c9, or #c3c7c7 when flipped, and the exit room in #d4f4f4), the elevator's path (#ccc, its own fillRect with flipped heights), and customTopLayer's balance centre dots (radius 9, #233, one path), the flickering light over the entrance (rgba(255,255,255, 0.3 * Math.random()), cosmetic random), 6 shadows and 5 ceiling patches, all for both orientations.

arena: the 200 dust particles (radius 8, white, alpha rising to 0.5 and falling back with life) and the pedestal glow (fillRect(-4000, -350, 100, 350) in a linear crimson gradient, or radial in m.fieldMeterColor with energy health). n-gon's particle alpha is NaN on the first frame (maxLife still undefined) and canvas keeps the previous fillStyle; the port skips those particles (ponytail note in the code). The genisis object's drawDefault / drawDamage / drawHealth are never called in n-gon and were not ported.

Measurement note: the proxy undercounts these levels. It counts both of n-gon's flipped and unflipped copies of a draw, and the port's single loop over a table once. warehouse reads 6/34, interferometer 17/35, arena 5/32 (the arena count includes the dead genisis draws).

Tests: [507] (counts) and [508] (12 checks: every rect's place in all four warehouse builds and both interferometer orientations, the cable ends and width and caps, the 33-point lighting path, the dots' centres and radius, the flicker range and place, the particle alpha bound and radius, both pedestal gradients, rooftops' track). Suite 5,110, 0 FAIL.

Mutation sweep, 29 mutants (track place and height, fixture and exit mirroring, a fixture value, cable width and caps, the lighting skip and a vertex, interferometer's structure / exit room / elevator path / shadows / ceiling / flicker range and place / dot centres and radius, the particle alpha formula and its half-life switch and radius, every pedestal gradient parameter, rooftops' track layer): 28 killed by [507]/[508]; the dot radius changed on one axis only survived and was killed by checking the dots' minimum radius too. A cable-end mutant (dropping pointB) was left out as equivalent: these constraints have pointB (0, 0).

## TURN 396 - turbine, temple and intervals drawings; mover.draw's corners

turbine: the decor generator stops at custom's `if (windBoxState == 1)` and loses its path state, so everything after it was missing: the doorway shape (a quad in wind box 1, the open 7-point shape in 2), the two triangles at 740 / 930, fillRect(1400, -1300, 50, 800) and the shape at 500, all #b8b6b6, then the door box and rotor background (the table's segment 5) in place. The wind streaks: 8 a frame in wind box 1 (#b0b0b0 then #828282, x from -4800 + floor(random 9600)), and in wind box 2 five pairs of horizontal and vertical streaks from rand1..rand5. customTopLayer now draws mover.draw() before fizzlers.query() and the hidden room's cover, `rgba(68, 68, 68, intoHiddenRoom)`, with intoHiddenRoom computed at the end of custom as n-gon does (it was not ported at all).
- randomness: turbine's per-frame Math.random calls are draw-only. The C drew rand1..rand5 from the level stream (turn 251) and drew nothing with them; they now come from the cosmetic stream, as every other draw-only random since turn 323. The 160 randList draws at build stay on the level stream (the build order test depends on them).
- mover.draw() was wrong everywhere: the C drew from the mover's centre, n-gon from vertices[0] and [1], the top corners. Fixed in mover_draw, which all movers share.

intervals: nothing was missing. Every screen was drawn since turn 377 and the exit door was already in the top layer (level_layers_gen.h). The proxy missed the screens because the iv_* functions carried no unit name (comments added). A line added this turn to move the door to the top layer was redundant (the sweep showed it) and was taken out; [509] keeps the check that the door draws in the top layer.

temple: the C had the logic and the wave timer only. Ported:
- DrawHandler.base (the whole canvas in color.map #600, then #eab6af on the room the player is in), room1 (the cross, the spawn flame, the altar's five half discs), room2 (the #0006 dimming once the waves run, the slime pit's own draw), room3 (the dimming), entrance (#fca).
- customTopLayer: mobTrails (10 frames of positions, every 4 cycles, #bae diamonds), altar.drawTop (flames and the square in the heal colour or #f00), room2Top (the two lightning bolts, the generated path's #fe79 rects then bolts to each, and the initiator after the frame: the screen shade, the bolts, the shaking ring and the coloured rings).
- DrawTools.lightning with temple's RNG (Math.seed), flame, holy, the random colours.
- The bosses: the suckers' darkness (5 discs), the dark one's line and disc on the player, the light one's bolt and flash; the light obstacle's glow and bolt; the third boss's fill (rgb by charge, #f00 while invulnerable), darkness, line, bolts, flash and its three rings; the grenades' #ace fill, explosion outline and drawList circle on death.
- The transitions: room 1 to 2 translates the rest of the frame's world drawing by 100 - 100 cos(frame / 90 pi) (sim_frameShift, applied to the camera for draw_world only) and burns the canvas with a random colour after the frame (a new "color-burn" whole-canvas composite in the SDL renderer); room 2 to 3 sets canvas.style.filter sepia(a) invert(a) (a new whole-canvas filter, applied after the cursor and the Promise.then draws, before the HUD); the end fades the canvas to black.

Left out, written in the code: shadowBlur (the bolts', the initiator's and the obstacle's glow; the open shadowBlur item); on the 3DS the colour burn and the canvas filter are no-ops (they need the pixels read back, as saturation).

DrawQ's colour field grew from 44 to 80 characters and Mob.fillBuf from 48 to 96: n-gon builds colours from full-precision numbers (the random colours, rgb(charge * 255, ...)) that did not fit and were cut off.

Tests: [509] (27 checks); [367]'s turbine check updated (the streak randoms are off the level stream now); temple [326] loops drain the new Promise.then draws. Suite 5,137, 0 FAIL.

Mutation sweep, 41 mutants: 32 killed at once. One was the redundant intervals door line (equivalent; the line is gone). Eight survived and were killed after checks were added: fillRect(1400, -1300, 50, 800)'s height and turbine's shapes drawn before the rotor background (the box and the order), the fifth streak pair's 1200 spread (40 frames), the bolts' jitter bound (length / 40: every vertex within it plus the half width), the trail sizes by age and the 4-cycle shift (a moved mob leaves no diamond off-cycle), the dark sucker's 50-wide line, the light sucker's radius-40 flash.

## TURN 397 - zenith's apostle, ace's blades (crimsonTowers), the chains, bodies drawn as bullets

zenith's level drawing was done (turn 367); the gap was the apostle boss, which drew nothing of its own:
- its spear: each blade's 10-frame trail (rgba(220, 20, 60, alpha), alpha stepping 1 / length up to 1), then each blade outlined crimson 5 wide with lineJoin "miter" (limit 100) and filled black; in the second phase (shockSpear) the jittered white blades with 10-wide magenta outlines, magenta trails over pale fills, and 1 to 3 random bolts between neighbouring blades.
- invulnerable(): its outline every frame, white (filled at min(1, 120 / (count + 60))) while invulnerable, dark red otherwise, 15 + 6 random wide.
- the black ring arc(30), stroked with whatever lineWidth the draws before it left (5 with the spear, 10 in the second phase, the arc bolt's width after a hit), as n-gon does.
- the spin's chevrons, and the arc hit's 12-step bolt to the player.
- the spear's 7 parts sit in n-gon's bullet[]: b.bulletDraw fills them in color.bullet. The C drew the spear as a body (block colour and outline). A new PBody flag, drawAsBullet, moves such bodies from draw.body to the bullet pass; the arena's two swords and dungeon's compound (their parts are in bullet[] too) now use it.
- randomness: the arc hit burned 24 level-stream draws for its bolt and drew nothing; the bolt is drawn now, from the cosmetic stream (turn 323's rule for draw-only randoms). All the apostle's draw randoms are cosmetic.

crimsonTowers' own `ace` object is a character-for-character copy of level.ace's (849 lines, diff empty), so its mobs were the C's ace mobs, and those drew nothing either:
- slasher2's six laserSwords and slasher3's three laserSpears: a 15-wide rgba(0,0,0,0.1) beam and a 4-wide dashed rgba(0,0,0,0.5) one ([70 + 300 random, 55 random]) to vertexCollision's hit or the blade tip, and a rgba(80,0,255,0.5) drawList mark on a hit. slasher2 was calling the slash boss's laserSword; each kind now uses its own copy.
- the slash boss: its laserSword (25 and 5 wide, a rgba(0,0,0,0.5) mark), the white outline while growing and slashing, and harmField at each vertex (a dashed line to the player and on to a random point, a disc on the player, the dashed range ring and its faint fill).
- ace.stabber: the white outline while its spike is out.
- crimsonTowers' raindrops are dead code in n-gon (their calls are commented out); the video is the [j] item.

level.chain (level.js:3263) was wrong for every chain in the port: 8-gon links from an old vertex cap, a block's mass, inertia, frictions and mask. Now Bodies.polygon(12 sides, vertices written with toFixed(3)), mass 0.001 x area, inertia Infinity, Matter's default frictions and the chain's mask. crimsonTowers' own chain() puts its links in bullet[] (drawn as bullets, counted in bullet.length, mask player / bullet / body).

clearMap never reset bulletInertParts, so the spear's and the swords' parts were still counted in bullet.length on later levels; it is reset with the bullets now.

New: dq_strokeClosedMiter (a closed path with miter joins and a miter limit, as one union fill).

Measurement: the apostle's and ace's functions had no unit name, so the proxy credited nothing; comments added. That moved lines between units and the strict figure fell from 84.9% to 83.4%: a measurement shift, not lost code. crimsonTowers still reads 12 / 28: its ace copy is credited to ace, and the dead raindrop draws and the video count.

Tests: [89]'s chain check updated (12 sides); [510] (17 checks). Suite 5,154, 0 FAIL.

Mutation sweep, 32 mutants: 29 killed at once. Three survived and were killed after checks were added: the blades' outline width (each crimson outline must be the 5-wide miter stroke of the black blade after it), the slash boss's outline width (40 frames: 13 to 18), and slasher3's spear retracting when it goes through the player.

## TURN 398 - labs' rooms, run's climb, downpour's weather, soft's cloth, bodies outside body[]

labs (level.js:6488) is built from rooms that push closures onto doCustom / doCustomTopLayer. The C ported the closures' logic (turns 238-241) but none of their drawing, and the devices inside them (buttons, portals, movers) have draw layer -1 in the generated table because the generator cannot see calls made from closures, so they were never drawn either. Now:
- exit rooms: the #d4f4f4 window behind the exit (x+1550, 450 wide in exit 0; x+1600, 400 wide in exit 1), and in doCustomTopLayer a #233 dot of radius 9 on each of the four spinners' pins (balance1..4.pointA, which never move).
- empty rooms: the rgba(0,0,0,0.05) shade over the gun (280 x 100) or the block loader (325 x 650), button.query() then button.draw(), and in the ammo-clip room the 38 x 70 magenta flash (alpha 0.2 + 0.7 random) at the gun's mouth while the button is held.
- loot room: the #e4e4e9 chamber background, the 6-step #f0f bolt from the tech (toward the player inside the zone, a random direction outside) and the zone's radius-300 outline, both stroked at the same 2 * random width, as n-gon leaves lineWidth set between the two strokes. These randoms were level-stream discards since turn 240; they are draw-only, so they are on the cosmetic stream now (turn 323's rule), and the loot room's level-stream use per frame drops from 15 or 14 draws to the 2 jitter draws.
- tall rooms: button.draw() every frame before the query; room 0, once built, pushes its doCustomTopLayer closure that draws both portals' sensors and map pieces and the four movers' edges (from the next frame: the loop caches its length, as n-gon's does).

run (level.js:15359): the swap of the climbing platforms ran in level.custom; n-gon runs it in level.customTopLayer, after drawing the coming group's five platforms in #888. Moved there, with the preview. n-gon's sweep is a forward `for (i...) if (map[i].isRemove) map.splice(i, 1)`, which skips the element after each removal: of five marked platforms it removes the 1st, 3rd and 5th, and the leftovers meet the next sweeps. The C swept all of them with a reverse loop; the forward loop is ported as is, and [184]'s checks that expected a clean sweep now expect n-gon's counts (base + 7 after the second sweep, base + 8 after the third).

downpour (level.js:23733):
- the do { ... } while (Math.random() < 0.5) loop: each pass fills the two lamp cones (rgba(242,255,0,0.3)) while doortoggle is on, so a frame with more passes shows darker cones, then the rain: 12 streaks filled, 5 more added to the same path and the path filled again (alpha 255 clamps to 1, so the second fill shows nothing new). The template-literal fillStyle in between is `Math.random + 0.3` (a function plus a number): it draws no random and is overwritten. All cosmetic.
- the lightning: stopcycle / flashcycle / hasDoubleFlashed. Past flashcycle the page background is #7391ff and every mob is stunned for 300 - flashcycle each frame; past 300 it resets to #2e416e and rolls the next flash (a double flash 20 frames later one time in five, never twice in a row). These randoms decide stuns, so they are on the level stream; flashcycle's first value was already drawn at build and is now kept. playRandomThunder's random is drawn on the cosmetic stream (the audio is not ported). lightningTime is written and never read.
- the water: hsla(160, 100%, 26%, 0.5 + 0.07 random), the lower river's two streaks and five waterfalls, at their statement (after the slimes, before level.enter.draw()).
- the laser: downpour_custom_do wrote the button state into the hazard's b1, which the hazard never reads, so the laser burned with the button pressed too. Its off flag is b4. It also ran in level.custom; it is customTopLayer's laser.opticalQuery() (the generated slot, statement 3). laser.isOn reads laserbutton.isUp before the button's query, so it follows a frame late, as in n-gon.
- still missing (gameplay, not drawing; on the checklist): customTopLayer's water push (checkForPush on the player, body[] with its nested powerUp loop, mobs and bullets) and the every-frame spawn.mapRect(6250, 200, 150, 12).

Bodies outside n-gon's body[]: simulation.draw.body draws body[] only, and the C drew every live body. main.c now skips every body marked isNotBodyArray. Each case, checked against n-gon:
- factory's spliced block (body.splice without Composite.remove): physical and never drawn in n-gon. An invisible block, as in n-gon.
- soft's cloth: drawn by soft.draw only, which was missing. Ported: one path with a moveTo / lineTo for every constraint in cloth.constraints, including the diagonal links that are in the array but were never added to the world, closePath, fill "black" (two-point subpaths: nothing filled), stroke rgba(0,0,0,0.3) width 2. The C threw away the diagonals' endpoints; SoftCloth keeps each constraint's two bodies now, spliced with it.
- arena's genisis: drawn by g.drawDefault and g.drawHealth, which its ephemera calls every frame while it lives (level.js:37183). Turn 395's note that these are never called was wrong (only drawDamage is). The C drew it as a grey block. Ported: both legs (calcLeg's walk cycle and step size, the 7-wide leg, the 4-wide toes, three joints filled grey and ringed in white, mirrored by flipLegs), the body disc in its linear gradient hsl(0,0%,25%) to hsl(0,0%,50%) along the aim, the white ring, the stray line to the eye and the eye, all at half alpha while immune; and the health bar in screen space under setTransform(1, 0, 0.2, 1, 0, 0), its back rgba(250, 100, 100, 0.3) and its lightblue-to-crimson bar easing 10% a frame toward the health. setFillColors runs after the draws, so on the first frame the fill colours are still null and n-gon fills with whatever fillStyle the canvas holds; the port skips those two fills on that frame. "lightblue" joined the renderer's named colours.
- a compound added with its parts in body[] (dungeon, turbine's chain, ace, level.js:17149's): n-gon draws the parts; the C drew the parts and also the parent's hull over them.
- the spear, arena's swords and scythes, crimsonTowers' links: drawAsBullet (turn 397), unchanged.
- the block mobs' and panpsychism's spliced blocks: removed from the world as well (alive false), never drawn.

Measurement: new comments that said "was NOT PORTED" flagged soft and dropped strict by 1.4 points (the flag is a substring match); reworded. run's new top-layer function had no unit name; tagged. The proxy still reads run at 1 of 15 (a table loop counts once).

Tests: [184] (run) and [209] (downpour laser) updated, [355]'s level-stream counts (2 jitter draws), the mute test's field index; [511] (20 checks). Suite 5,174, 0 FAIL.

Mutation sweep, 33 mutants (a faster runner from this turn: the unchanged files compiled once, the suite stopping at its first FAIL): 24 killed at once. Nine survived and were killed after checks were added: exit 1's window position, the magenta flash's alpha range (200 frames must stay in [0.2, 0.9) and reach both ends), the chamber's size, the portals' map pieces, the bolt's step count (the bolt must be connected, each step under 83), the rain loop's repeat (some frame of 30 must make two passes), the double flash's guard and its 275..285 range (300 resets: never two doubles in a row), and the cloth's diagonal endpoints. That last one survived only because the cloth array kept the previous build's values; a test hook now clears it, and every line must be 40 to 80 long. A second, smaller sweep over genisis's drawing (7 mutants): 4 killed at once; the joint radius, the eye radius and the leg width were killed after a check that reads the joints' radii, the eye and the leg stroke's half width (3.5) around hip-knee-foot.

## TURN 399 - subway, vats, tunnel, biohazard

subway (level.js:4173):
- The stations' devices were never drawn. Every portal, mover and boost in a station is created and drawn from stationCustom / stationCustomTopLayer, which the generated layer table cannot see, so all of them had draw layer -1. Each station now records its devices and its stationCustomTopLayer draws or queries them in n-gon's order: the portal maze, the door station and the portal fling draw their portals (both sensors, then both map pieces, portal by portal); the slime station queries hazard1 there, before its level(), then boost1 and boost2; the jump pads query their three boosts there; the crouch tunnels and angled jumps fill their rgba(0,0,0,0.08) shades (5 and 2); the people movers draw their portals, run elevator0/1.moveOnTouch() (track and car), then each mover's own dash (#000, width 4, [40, 40], 3 px above the mover's top, offset -cycle x VxGoal mod 80; n-gon does not call mover.draw() here). The angled-jump boosts stay in level.custom, as n-gon has them.
- checkGate's button look (its gateButton.draw() is commented out; checkGate draws its own): while up, a pink half-ellipse dome (hsla(345, 100%, 80%, 0.1 + 0.4 random), radii 0.75 and 0.5 of the width, centred at min.y + 6) over a 25-tall hsl(345, 100%, 75%) block; pressed, a 10-tall block; both outlined #000 width 2. The width is the button's argument (125), which the C field keeps as width - 2.

vats (level.js:14038): the decor generator stopped at the button-relative statements, so these were missing. level.custom: each button's #666 pole (fillRect(min.x - 55, max.y + 25, 10, -95), immediate) and lamp housing (radius 20, filled after), then the three lamps, green once their button was pressed, else red. customTopLayer: the exit room's cover rgba(68, 68, 68, max(0.3, min((4200 - x) / 100, 0.99))) at its statement, and the door panel's three lamps at 500, 870 / 820 / 770. The panel housings' fillStyle "rgba(0, 0, 0, 0.3" lacks its ")" and is ignored by the canvas, so they stay #444: the decor table already had that right.

tunnel (level.js:14885): level.custom's own door shapes (the entrance's in #013 at its 1st fill, the exit's in #9ff at its 2nd, over the exit drawAndCheck drew) and three yellow discs on the player every frame: radius 200 / 400 / 700 in #ff25 / #ff22 / #ff21 (#rgba hex).

biohazard (level.js:17824):
- platformShadow's shadows: 35 platforms each cast one from the bottom-left corner down to where a ray from the bottom-right corner first crosses the top edge (vertices[0]-[1]) of a map piece. "First" is in map[] order at the time the platform is built, not the nearest. One path of 35 rects, filled rgba(0,10,30,0.1), at level.custom's 5th fill.
- drawCage: it ran in level.custom; it is customTopLayer's, at its statement. Every cage, alive or dead, draws its 40 x 25 color.map pin block; a live cage its rope (width 7, rgba(0,0,0,0.5)) to cage.position + rope.pointB (pointB turns with the cage), a ring of radius + 30 stroked dashed [125 random, 125 random] width 10 in rgba(255, 100, 0, min(1, tick / 1000)) and filled rgba(255, 0, 0, min(1, tick / 2000)), and for the boss's cage the rgba(38, 0, 255, 0.67) width-10 lines from every live mob to its prisoner. The dashes are drawn as one stroke with round caps (their union); the dash randoms are cosmetic.
- stage 2 (the genetic boss): every draw was missing. drawEnergyBar for the beacons and the boss (rgba(100, 100, 100, 0.3) back, #0cf by energy, while the mob remembers the player); the beacon's fill rgba(energy x 255, 29, 136, 0.80) each frame, its dashed beam to the player (width 3 + |sin((cycle + seed) / 100)| x 2) while the player is not immune, and its 10-15 wide beam to where the boss was while charging (drawn on the frame the charge fires too), both coloured rgb(|sin((cycle + seed + 100) / 100)| x 255 toFixed(3), 204, 255); the beacon keeps seed = cycle at spawn. The energy ball's colour now follows its charge (rgba(150 + 105 charge, 81, 50, 0.6); the C used 255 for every ball), its #e81e1e trail circle every frame and its #f3571d circle when it ends (the random for that circle's time was already drawn on the level stream; the circle was not pushed). The boss's ionizing lines (width 7, rgb(60 - 2 ticks, 50, 50)), the #f24 circle when a bullet is ionized away (its time random: cosmetic), and its fill rgb(((sin(cycle / 100) + 1) / 2) x 100, 32, 58) each frame. The seekers' colour: '#' plus each colour channel's truncated hex, unpadded, joined; n-gon writes strings of 4 to 8 digits (and a minus sign for a mutated negative channel), some of which the canvas rejects; the C passes on the same strings.

Tests: [187] (tunnel's field count, 12 to 15); [512] (24 checks). Suite 5,198, 0 FAIL.

Mutation sweep, 40 mutants over the new code. 31 killed at once. One is equivalent: clearing the station portals' drawFn changes nothing while their generated draw layer is -1. The other 8 survived and were killed after checks were added: the gate dome's position and alpha range (200 draws within [0.1, 0.5)), the crouch-tunnel shades' sizes, the people movers' elevator tracks, the slime station's top-layer hazard and boosts, vats' pole size and per-button panel lamps, the cages' pin block, the turned rope end, the ring radius and the boss cage's drain lines (the first version of that check passed vacuously: it keyed on the prisoner's isBoss instead of the cage's flag), and the shadows' first-crossing rule (a check that re-derives every shadow from map[] order; 14 of the 35 rays cross more than one piece).

## TURN 400 - yingYang, rooftops, aerie, shadowBlur

yingYang (level.js:20552):
- The core (its mob is defined inside the level; the C keeps it in spawn.c as spawn_yyCore). While regenerating it pushes an rgba(0, 255, 20, random x 0.1) drawList circle of radius / 1.5 (the random was drawn before, the circle was not pushed). Each frame it fills three discs at 0.25 / 0.55 / 1 of the pulsing event horizon in rgba(250,250,250,0.9 / 0.5 / 0.1), and while the player is inside, a min(60, 2 x radius) tether to the player in rgba(250,250,250,0.5) and a radius-40 disc on the player in rgba(250,250,250,0.3). The sniper was already drawn.
- The flashlight (customTopLayer, after the lock door): n-gon clips the rest of the frame to a wedge from m.pos (a radius-100 arc from angle + pi / 4 over 3 pi / 2, then a radius-4000 arc from angle - pi / 4 over pi / 2) and fills it with the background colour at 0.3. The C builds the wedge into sim_clipPath and fills it; main.c masks everything outside it with the page colour after the frame (the same mask the sight-blocking code uses).
- color.bullet = "#FFFFFF" and the body's 0 ms background transition were missing.
- drawImage(yy): an image loaded from a URL. [j]: no remote images in the port.
- measure_port.py still reads yingYang as 1 of 8: the core's draws are in spawn.c, which the tool only credits to spawn.js units. The core and the flashlight are 7 of the 8.

rooftops and aerie: nothing is missing. The proxy counts n-gon's explicit flipped copies (the `if (backwards)` blocks) and both branches, while the C draws one branch per flip. Every statement was checked against the C.

shadowBlur (canvas shadows): the renderer now draws them. A draw-queue entry carries the shadow state (blur, colour, and a group: every entry queued since the same dq_shadow call is one canvas draw, so it casts one shadow). On PC each group is drawn to an offscreen target, read back, blurred with three box passes (sigma = blur / 2, the canvas definition), tinted with the shadow colour and its alpha, and blended under the group, which is then drawn normally. The 3DS stubs draw no shadow. A new frame (dq_clear) starts with none, as the frame's ctx.restore() does.
- Sites: temple's lightning (blur 20 in rgb(colour), every bolt), the room 2 initiator (blur 20: the radius-100 ring in #fff / #000, each colour ring in rgb(ring colour)), the light obstacles (blur 10 in rgb(255, 210, 64) from attackCycle 10), the third boss's "!" (blur 10, #f00), tunnel's screen rectangle (blur 10, rgba(0,170,170, ...)), underpass's three seal arcs (blur 10, black).
- Not done: the dungeon sword's gradient glows (blur 10, shadowColor m.eyeFillColor). n-gon never defines m.eyeFillColor, so `shadowColor = undefined` is ignored, and gradient.addColorStop(0, undefined) should throw. The C draws that gradient with #000 (level.c, the sword's do), which contradicts the progress-bar note that treats the same property as unset. Needs a check in a browser before either is changed. umbra's global shadow (tech.js 13482) stays with the page-effect techs. vats' shadow at 14399 wraps a commented-out draw.
- No test reaches the light obstacles' and the "!"'s shadows (both behind temple's static mob code).

Tests: [513] (9 checks). Suite 5,206, 0 FAIL.

Mutation sweep, 23 mutants (22 distinct) over the new code. 17 killed at once. 5 survived and were killed after checks were added: the tunnel screen's shadow left on after its stroke, the flashlight's 3 pi / 2 sweep (a check on the arc's last point), the core's 0.55 disc radius, the player disc's position, and dq_clear's reset.

## TURN 401 - reservoir, highrise, furnace, diamagnetism, soft; the dungeon sword in a browser

A browser check (new this turn). google-chrome is installed in the workspace and runs headless. Two harnesses live outside the repo (/tmp/brwtool): a probe script added to a copy of the reference index.html (js/ and lib/ laid out as the page expects), and a small Node driver over the DevTools protocol that loads a level, holds the player at a point, and takes a screenshot. That gives an n-gon picture to set beside the port's autoplay shot.

The dungeon sword (Blade of Sal): m.eyeFillColor is "#000". It is defined at player.js:46. The turn-400 note that n-gon never defines it was wrong: the grep that turned up nothing had been cut short by `head`. In the browser, the sword summoned with Shift after choosing loadout 4 runs every frame with no errors and drains 0.002 energy a frame, so its draw finishes. (A bare canvas test confirms gradient.addColorStop(0, undefined) does throw a SyntaxError, which is what the turn-400 worry rested on; it never happens, because the value is defined.) The C's #000 was right. Both of the sword's gradient fills now cast their shadowBlur 10 in #000. The stereoMadness progress bar's background is that same #000: black on the black outer bar, so the picture was already right; its notes are corrected.

reservoir (level.js:5413):
- customTopLayer's first statements ran after the shadows: boost1.query() and the elevators' move(). They now run at their statement, followed by the spinners' centre dots, which were missing: one #233 path, radius 9 on each pin.
- The waterfall drew nothing. While it fills: the fall in hsla(160, 100%, 43%, 0.3 + 0.07 random) at the last frame's x and width, then, after they move, a 4-wide strip at a random x across it. Both go from y -5050 down 6175 - slime.height. The draw randoms are cosmetic.

highrise (level.js:11445): the two 1-wide elevator tracks (#444 while the toggle is on, #aaa off) were missing. The flipped version's second track is 740 tall, not 770. The level's customTopLayer had also been running in level.custom's layer.

furnace (level.js:9404): REBUILT. The C was a different furnace:
- all three heat hazards ran every frame, at 0.0003 damage (n-gon: 0.0006);
- level_mover reads 0 as "use the default", so both movers ran at VxGoal -6 (n-gon: 0);
- the two string constraints were pinned to whichever two bodies came last;
- there was no ball on string, no spinner, no spawnStartingPowerUps(1625, 25), and nothing of customTopLayer.

Now:
- The hazards start off and take turns. Each counts down from 60, 60 + 1/3 and 60 + 2/3 of a full cycle. At -1 a hazard turns on for 100 + 30 x difficultyMode cycles, and the movers push the player into it at floor(2 + difficultyMode). Then it is off for 600 x (3 - 0.16 x difficultyMode) and the movers stop.
- Below 240 cycles before turning on, a hazard glows hsla(0, 100%, 45%, 0.3 (1 - countdown / 240) + 0.06 random).
- The ball on string (an unholdable octagon from spawn.bodyVertex) and its two strings are drawn width 1, rgba(0,0,0,0.2). The ends turn with the ball.
- Standing on the ball gives the player its traction and leg speed.
- The spinner and its #233 dot are back.
- The last shade and the exit's cyan glow swap sides when the level is flipped. n-gon flips only those, the spawn and the exit: furnace never calls flipHorizontal.

heatQuery's lift, used by every heat hazard: `hotBlocks = Query.region(body, this)`, and the lift 1.09 - 0.01 i uses i, the index in that result. Turn 198 had read it as the index in body[]. Fixed.

diamagnetism (level.js:43466):
- portall's draw() fills its sensors and map pieces. The C drew none of them (an old test note said portall draws nothing). They are now drawn at portal[0..3].draw().
- The force fields (rgba(0, 250, 250, 0.55) plus a 5-wide rgba(0, 250, 250) strip at a random x), the dodge zones (strokeRect width 5 in hsla(0, 100%, 50%, 0.6 + 0.4 random)) and the respawn zones (rgba(0, 250, 0, 0.11)) are now drawn, each at its statement.
- The image over the gray box is a URL image: [j].

soft (level.js:37637):
- The portals were queried in level.custom and never drawn. They are now queried and drawn in customTopLayer's first statement.
- The beams (the emitter's and the soft laser boss's) were never drawn. Each set is one path: dashed [70 + 300 random, 55 random] width 1.5 (#000 for the emitter, #50f for the boss; the dash restarts on each beam), then 20 wide (rgba(0,0,0,0.07) / rgba(80,0,255,0.07)).
- A hit now pushes its rgba(80,0,255,0.5) circle.
- The boss's flashing fill is set, from the random the C already drew: six hex digits, as spawn.laserBoss draws them. n-gon takes the last six characters of Math.random().toString(16).
- The final cover is drawn: rect(-875, 50, 175, 150) in rgba(68, 68, 68, max(0.3, min((-775 - x) / 100, 0.99))) while the player is at x < -725, y < 175, else color.map.

The page colour with alpha. soft sets the body to "#aaFFFF55". The browser paints it over its white canvas, so it shows pale (about #e3ffff). The port cleared with the colour and dropped the alpha, so soft showed a saturated cyan. main.c now composites the page colour over white wherever it paints it (the frame clear, the level-info screen, the sight mask).

Comparison screenshots (turn401_compare.png): furnace's spinner, ball and strings and diamagnetism's force field match n-gon. The cameras differ: n-gon's follows the mouse, which the driver leaves at (0, 0). In the diamagnetism shot n-gon teleports the held player back to the checkpoint, because the probe keeps it immune.

Tests: [514] (31 checks), the sword's shadow in [?] Blade of Sal, the furnace and soft field indexes, [479]'s diamagnetism slot count (3 to 8). Suite 5,231, 0 FAIL.

Mutation sweep: 43 mutants over the new code. 31 were killed at once. The other 12 survived and were killed after checks were added:
- furnace: the strings' width and their turning ends, the start-up power-ups (the first check counted a nearby chooseRandomPowerUp), the traction on the ball, the warning's alpha and its 240 threshold;
- diamagnetism: the map pieces, the strips' width and the dodge outlines' width;
- soft: the cover's y test, the hit circle and the glow's width.

page_bg (main.c) is not in the headless build. The soft screenshot is its only check.

## TURN 402 - null, factory, towers, zenith

null (level.js:3552): the talking circle and its strands were left out ("decorative"). They are now drawn.
- level.custom: a 40-wide line from the ceiling to the circle (lore.talkingColor at alpha 0.03), then the decor table's pillar, then the circle (#bcc, stroked #abb width 2) and its centre (radius 50 / 8, lore.talkingColor).
- customTopLayer: after the shade, 40 bezier strands from the rim (phase -pi / 2) to (85 i, -800), swaying with the player (x eases toward 0.05 (x - circle.x), y = 2.5 sin(0.015 cycle)), width 0.5 #899.
- The slime's rise now runs after hazardSlime.query(), and in customTopLayer.
- The page colours (#ddd, map #586363) were already set by the theme table.

factory (level.js:6186). Drawing and gameplay:
- The lasers: the C wrote isOn into the hazard's b1, which hazards do not read, so the three lasers burned from the start. They now start off, are queried only by customTopLayer once the power is on the right, and turn on only on the 480-cycle beat (the C turned them on every 160 cycles).
- block2Mob: rebuilt. It was "any block within 40 of the laser". It is now Matter.Query.ray along the laser's diagonal: the first block in body[] order hit by the ray becomes a random mob at the laser's bottom end, flung (8 + 5 r, -(14 + 10 r)), told where the player is, leaving no body and dropping nothing. It runs only with fewer than 100 - 50 x isHideHUD mobs and time not dilated.
- Movers built with VxGoal 0 (four of them) ran at the default -6: level_mover reads 0 as "default". They now keep 0.
- customTopLayer: while the power is left, the right side and upper rooms shaded rgba(0,0,0,0.2) and the left conveyors' outline filled; once it is right, the right conveyors' outline and the left side.

towers (level.js:5859):
- customTopLayer's flip-dependent shade is now drawn: rgba(0,0,0,0.13), 575 wide over the exit room when flipped, else over the entrance room.
- The strings end at bodyB.position + pointB, and Matter turns pointB with the body; the C drew them unrotated.
- The portals' map pieces were already drawn by the device slots, so the old "not ported" note was stale.

zenith: gone through statement by statement. level.custom (the gradient, the five polygons, the cL door, the cover, the eight pillars), customTopLayer's "IX", the apostle (turn 397) and the boss bar are all drawn. The 5 the proxy still counts come from the boss bar's strokeRect and strokeText, which the C draws in other pieces. Nothing is missing.

Browser comparison (turn402_compare.png): null's strands and pillar, factory's shaded conveyor outline, and towers' slab and strings match n-gon. The framing differs (n-gon's camera follows the mouse).

Tests: [515] (16 checks), plus updated factory tests: the lasers' state is b4; they turn on at cycle 480; the block conversion is on the 480 beat; removed bodies stay in the array, not alive. null now has 5 fields, towers 16. Suite 5,246, 0 FAIL.

Mutation sweep: 31 mutants. 25 were killed at once. n_bg and n_map survived because the theme table already sets those colours, so the lines they mutated were redundant; the lines were deleted. f_off80, n_core and n_ringw were killed after checks were added (the old phase-80 test never turned the lasers on first).

## TURN 403 - office, dojo, commandeer, grenades

office (level.js:12090): level.custom's #dff glow over the exit room was missing. It covers the lower-right room normally and the upper-left one when the run is reversed, mirrored in the flipped version. door.draw() is placed after customTopLayer's shades.

dojo (level.js:35381): rightSchwoof.draw() and the lamp beside it (radius 40 at (2615, -220), lightgreen while the state is on, else red) are drawn only while rightSchwoofLive, which the boss's death clears. The C drew the button for the whole level and had no lamp. The other two emits the proxy counts are the draw.body override, which main.c draws (turn 389).

commandeer (level.js:21133): nothing was missing. The waterfall draw lacked its unit tag, so the proxy did not count it; its alpha now uses the JS number format.

grenades (level.js:43245), a training level: REBUILT. The C built this level's map twice and then laid several other training levels' geometry on top (117 rects where n-gon has 14). It ran the elevators from level.custom with no constraints, and had no node group, no heals, no instruction text and none of customTopLayer's drawings. Now, as n-gon:
- Both elevators are constrained at the start.
- customTopLayer: toggle1.query(). The toggle switches elevator 1 on (constraint removed, isUp false, frictionAir 0.2) or off (constraint added). button2 does the same for elevator 2 while pressed (queried and drawn there).
- Each elevator moves only while on. Its 1-wide track is #444 while on, #aaa while off.
- The decor table's exit glow and shade, then a linear gradient (0, -150) to (0, -2300) from rgba(0,0,0,0.35) to clear over the shaft.
- level.custom advances the training text in three steps.
- nodeGroup(1200, -1500, "grenadier", 7, 35, 200), and the two heals when m.health < 1.

spawn.nodeGroup's arguments. spawn_nodeGroupN takes n-gon's node count, radius and side length. buttonbutton's two groups now have their 6 nodes; the C had always used the defaults. Every node group's unused `stiffness` default draws a Math.random, and the C skipped that draw, so the spawn stream ran one value short after every node group. tlinat's maze test bound (rect count 300-340) assumed that stream; the count follows it (294 now), so the bound is now 250-360.

Screenshot aid: NGON_AUTOPLAY_FLIP=0/1 sets the flip before the autoplay level is built, to match the browser probe's (office's first port shot was a flipped build, an empty view).

Browser comparison (turn403_compare.png): office's cyan exit room, dojo's red lamp by the button, and grenades' shaft gradient, tracks and training text match n-gon.

Tests: [516] (6 checks); [207] rewritten for the rebuilt grenades (14 rects, 7 grenadiers, the constraints, the switching, tracks, gradient, the instruction steps); buttonbutton's two node groups. Suite 5,252, 0 FAIL.

Mutation sweep: 20 mutants. 12 were killed at once. 8 were killed after checks were added: the track heights and on colour, the gradient's geometry and colour, the switch-on friction and isUp, and buttonbutton's node counts.

## TURN 404 - the training levels' gameplay

All 18 training levels were compared statement by statement with level.js:41948-43440: walk, crouch, jump, hold, throw, throwAt, deflect, heal, fire, nailGun, shotGun, superBall, matterWave, missile, stack, plus mine, grenades and harpoon, which are commented out of trainingLevels. A script (/tmp/audit/cmp.py) compared each level's map rects, vertices, bodies, power-ups and spawn and level calls. Each mismatch was then read by hand.

What was wrong:
- None of the 15 playlist levels had its level.custom instruction counter. The training text and in-level hint never advanced. Mine and harpoon carried "NOT PORTED" notes for theirs.
- The gun rooms (nailGun, shotGun, superBall, matterWave) shared an invented shell:
  - it healed the player with m.addHealth, which n-gon's gun rooms never call;
  - it stocked the two heals unconditionally (n-gon: only if m.health < 1);
  - it laid nailGun's roof under superBall and matterWave, which have their own maps (17 and 18 pieces);
  - it gave no gun at all (no b.resetAllGuns / b.giveGuns; nailGun's gun is set to 0 ammo);
  - it had no ammo refill (seven orbs in nailGun, two elsewhere);
  - the spinners lacked their setVelocity(0, 62), and every mob lacked isDropPowerUp = false.
- missile spawned 4 springers; n-gon spawns 10. Its heals were also unconditional.
- fire called m.addHealth (n-gon does not). It lacked the gun or ammo respawn when the room has no power-ups.
- jump lacked level.custom's m.health = 1 (can't die).
- deflect's hit reset zeroed the player's velocity. Matter.Body.setPosition keeps it.
- hold, throw and throwAt recycled blocks by shifting world.bodies. That moved the door's own body index (the door is body[1]), so after the first recycle the door field drove the wrong body.
- The door set isClosing one frame late, because the door field ran before the hook that set it. n-gon queries the button, sets isClosing and calls openClose() in that order.
- mine ran its exploder spawn in level.custom (n-gon: customTopLayer, after button.query()) and lacked the red shaft flash.

Shared devices, found through these rooms:
- level.door was a dynamic body. It sagged about 3 px over two seconds and collided with the map. n-gon's door is static, inertia Infinity, and its mask has no cat.map.
- door_blocked used +30 px and +20 px boxes and counted dead mob slots. It is now Query.collides: SAT against the player's four parts, live mobs, and body[] other than itself. level_door_is_jammed keeps the body-only test that bot's arena uses.
- level.vanish was paraphrased:
  - Touch was a +30 px box around the centre. A player standing on the platform sits about 90 px from its centre, so the box never fired. Harpoon's, staircase's, pavilion's, movers' and LaunchSite's vanishes never vanished when stood on.
  - It never shrank. n-gon scales the width (or the height if isVertical) by max(fadeCount / fadeTime, 0.03) about the centre.
  - It was not static.
  - It ran in level.custom. Every JS caller queries it in customTopLayer, except movers' v3.
  - It had no draw. n-gon fills #586370 while it is there, else strokes the original rectangle with alpha 1 - sqrt(returnCount / returnTime).
  - It crushed blocks by shifting the array.
  - Pavilion passed an invented hide of (-9000, -9000). n-gon uses the default (0, 400).
- localSettings saved without a key object left every key code empty, where n-gon calls input.setDefault(). Any text naming a key read "with  or right mouse".

Drawing: harpoon's shaft gradient (rgba(0,90,100,0.35) to clear, from (0, -150) to (0, -2300)) is drawn before the vanishes; mine's red flash is drawn on each spawn.

Not ported:
- walk and heal hide and show the health bar's DOM elements.
- The console's key-input-train box style and the tooltiptext spans of powerUps.orb.gun() and its siblings: the C renderer has no hidden tooltip class, so adding the spans would print "gun" inline.
- Matter's mass change when setVertices runs on the static vanish.
- vanish's x negation on flipped levels.

Browser comparison (docs/turn404_compare.png, n-gon left): hold's "activate your field with Space or right mouse" now names the key; harpoon's gradient and vanishes match.

Tests: [517] (23 checks, with reactor's doors). The old checks in [92]-[96], [157] (harpoon) and [159] (mine) encoded the C behaviour and now expect n-gon's: 10 springers in missile, no heals at full health in the gun rooms, 4 fields in hold and throw, 14 in harpoon, 3 in mine. Suite 5,275, 0 FAIL.

Also fixed: reactor's doorIn and doorOut get collisionFilter.category = cat.map, as n-gon sets them so boson composite cannot skip the level (DONE_CHECKLIST item 5897).

Mutation sweep: 28 mutants (27, plus reactor's door category). 25 were killed at once. recycleX, vanishBox and keyDefaults were killed after the tests were tightened: the block now sits at x 1700, the player stands on the vanish, and the key codes are read back through localSettings_load.

## TURN 405 - removed bodies marked in place; the shared devices against level.js

### Removing bodies

Every place that removed a body by shifting world.bodies now marks it with body_markRemoved (physics.c). The body gets alive false and isNotBodyArray true, the constraints on it are dropped, and it keeps its slot, so every stored body index (doors, vanishes, a drone's target) still means what it did. There were five shifting sites:
- level.fizzler;
- the portal's block removal;
- the button's queryRemove;
- testChamber's catchers;
- the drone's eaten block.

The other sites that already marked by hand (the radioactive drone, the eigen block, the fizzled field-block, simulation's falling-out removal, spawn's blocks) now call the same helper.

Slot reuse: the pool still appends while it has room. When it is full, body_slot reuses the slot removed longest ago, but only once it has been removed for at least 600 engine ticks. Without this, marking would leak slots in levels that keep spawning and deleting blocks. The limit is age, not reference tracking. Compound bodies and mirrored bodies are never reused.

### Fizzler

- Its hit test is Matter.Query.ray: a 25-wide rectangle along the beam, tested by SAT (matter_rayHitsPoly, now shared with mob_rayHitsPlayer). The C tested each block's centre within 25 px of the segment.
- Nothing runs while time is dilated, the beam included.
- The random dot on the beam (5% a frame) is drawn.

### Drone

The C ate the block in do() when the drone started dying. n-gon's flow:
- At deathCycles the drone sets restitution 0.2.
- With isIncendiary it explodes once at radius 200 + 110 isImproved + 60 random (missing in the C).
- With isDroneRespawn it switches to doRespawning: it shrinks and flies at the closest visible block (no range limit; a tie goes to the later block, as reduce does). The rest of that frame's do() still runs.
- The block is eaten in onEnd: closest block within 70 + 30 mass, energy > 0.041, then -0.04 energy, endoThermic 0.4, and ceil(sqrt(mass)) delayed drones.
- The radioactive drone uses the same code with its own numbers.
- Both now draw the black line from the drone to the block and the block's outline fading over 60 frames.

### Shared bounds

matter_body_bounds is now Matter's body.bounds: the AABB of the rotated vertices, widened by the velocity on the side the body moves to. Mobs use their polygon, not a circle. matter_player_bounds does the same for the player's four parts. Query.region users (the button, the hazards, the boost) go through these.

### Button

- Region overlap is inclusive and uses those bounds.
- list[0] is the first body[] entry.
- A block snaps to min.x + width / 2, using the full width 126. The C used 124.
- Draw offsets: the C had the upright and inverted offsets swapped. Upright up is now at min.y - 10, 20 tall; upright down at min.y - 3, 25 tall. Inverted up is at min.y; inverted down at min.y - 12.
- The draw width is this.width.

### Boost (vertical)

- For each of body[], mob[], bullet[] and powerUp[], only the FIRST entry in range is launched. The C launched every body, mob and bullet in range, and skipped power-ups.
- Bullets now get their sideways drift.
- The pad is built: n-gon puts the trapezoid "120 40 -120 40 -50 -40 50 -40" in map[] at (x + 50, y + 35). The angled boost already had its pad.
- The pads shift map[] indices, which matters for crimsonTowers. The browser confirms map.length 431, the pads at map[2] and map[3], and level.exit = map[272].position = (0, -30000): n-gon's exit sits on the diamond at the top. Turn 370 had calibrated map[272] without the pads.

### Hazard

- Player and block bounds are widened by velocity.
- Block and power-up overlap no longer needs height > 0. n-gon's heat and pool only test the player's overlap with the height check.
- The pool's power-up damping writes positionPrev: the C wrote velocity only, which the power-up step ignores.

### Elevator

Matter.Body.setDensity(who, 0.01) after creation is restored. Turn 249 had read only the options object and set 0.001.

### Toggle

The flip is pinned by a real constraint: pointA (x + 65, y - 5) to its centre, stiffness 1, length 0. Its filter is cat.body / player | body. The C had no constraint and snapped the flip onto the pin in each query, zeroing its velocity.

### Portal

- Touching is Query.collides with the 200 x 160 map slab, by SAT against the player's parts and each block's polygon. The C used the centre plus 30 px.
- The player goes through simulation.translatePlayerAndCamera, so the camera and far bots move too. portall keeps Body.setPosition.
- Blocks keep their velocity through setPosition, then setVelocity.
- isRemoveBlocks marks the block in place.
- mapA and mapB now exist: static composite[] slabs, cat.map, masked to bullets, power-ups, mobs and mob bullets. Subway's station change removes them with its fields.

### Lock

- The C spawned both button waves at load as well as on the press: 23 extra mob calls, the secondary boss chance and the level boss.
- n-gon queries each button only while it is up, so once pressed it stays pressed and its pool keeps draining. The C re-queried every frame, so stepping off refilled the pool and re-shut the doors.
- Doors are created in n-gon's order, and isClosing is set before openClose().

### testChamber

- The flipped build now calls level.flipHorizontal(). The C mirrored only the portals and lasers onto an unflipped map.
- The lasers fire only while the button is down.
- Six duplicated map rects are gone.
- Start power-ups come before the walls and mobs, as in n-gon, and the boss chance comes before the portals.

### Not yet checked by statement

mover_do, transport_carries_player, windZone_do and archipelago's water still use centre-plus-30 boxes for the player. ace's orbital does too.

### Tests and sweep

- Tests: [518] (19 checks).
- Updated old checks:
  - map counts for the boost pads: staircase, skyscrapers, run, turbine, zenith, underpass, crimsonTowers (with the browser's exit);
  - the shift-era nBodies checks in fizzler, button, testChamber and drone;
  - the button snap (65);
  - lock's latch;
  - testChamber's 13 fields;
  - soft's hard-block count, which now ignores composite slabs;
  - boost's spawnDelay cap of 200 power-ups.
- Suite 5,293, 0 FAIL.
- Comparison sheet (n-gon left): docs/turn405_compare.png.
- Mutation sweep: 25 mutants, 24 killed at once. droneTie (reduce's tie keeps the later block) was killed after a tie test was added.

## TURN 406 - n-gon's collision checks in the devices; the button, door and portal closures; slot reuse by reference

### Collision checks (the 30 px boxes are gone)

- mover: the player is carried when Query.collides(this, [jumpSensor]) hits, by SAT on the jump sensor. Blocks, mobs and power-ups are tested by SAT against the mover's rectangle.
- transport: boarding is SAT of the train with the jump sensor. The push loop skips movers (the train itself included). The train is static with Infinity inertia and n-gon's mask.
- windZone (vents) and level.wind (HVAC): the player by its parts' bounds or SAT, blocks, bullets, mobs and power-ups by SAT against the zone rectangle. level.wind is Query.ray along the zone's mid line with width = height, which is the zone itself. The C tested centre points.
- archipelago's water: the player by its parts' bounds, power-ups by their polygon's bounds; the push writes positionPrev.
- ace's orbital: rebuilt like spawn.js orbital (its own orbit fields, radius 12, transparent stroke, mobBullet category, bullet mask, setPosition keeping velocity), and it hits the player by SAT on all four parts.

### Levels with buttons, doors and portals

Each level's closure was compared statement by statement with level.js. What was wrong:

- perplex: portal[2], portal[3], portal2[2] and portal2[3] are queried with query(true), so they remove blocks. The C never set isRemoveBlocks.
- cantilever: the controller ran in slot 1, before button.query() (slot 2), and the doors moved on their own, so the end door followed last frame's button. It now runs at the doors' statement and moves them in n-gon's order.
- corridor: n-gon queries only the button that is up, buttonRight first, and re-arms the other one with requestAnimationFrame. The C queried both every frame, so buttonRight was live from the start (n-gon keeps it down until buttonLeft is pressed). The block on the other button is now found with Query.region on the button's bounds, not a 126 x 60 box.
- reactor: button.query() runs only while the button is up. The C queried it every frame: the button popped up when the player stepped off, the doors stayed half shut and the bosses never came. The doors now move after the trapped-player check, the strays spared are isDarkMatter mobs (the C spared isBadTarget ones), and dead boss slots no longer count as bosses.
- trial: the controller ran in level.custom, a frame after button.query() in customTopLayer.
- arena and ace: the door fields ran after isClosing was set, so the doors moved a frame early. n-gon calls openClose() first.
- testing, buttonbutton and movers: n-gon never calls trainStop() on these trains. It turns them at their bounds with changeDirection() and calls move() under the level's own condition. The C ran trainStop() (park at a stop, wait for the player). buttonbutton's train ignored both buttons.
- level.transport: VxGoal = -6 is a default parameter, so an explicit 0 stays 0. The C turned movers' trains at difficulty 0 into -6 trains.
- movers was missing most of its level:
  - the button and train1, which runs while the button is down and train1 is left of 23785;
  - the elevator, and the random boss (2240, -2499, radius 100);
  - its trains used 2 * (i % 2) - 1 where n-gon's (2 * i % 2 - 1) is always -1;
  - all 27 staircase boosts launched, though n-gon queries only the six train boosts;
  - the mapRect(4050, 1175, 600, 325) that n-gon pushes onto map[] every frame while the button is down was built as a solid, visible wall from the start.
  - When the boss pick is "bladeBoss" (one in ten), spawn.js has no such function and the call throws (checked in the browser). The C stops building there, like level.movers().
  - At difficulty 0, train1's width is Math.max(1200 / 0, 200) = Infinity. Matter's NaN bounds never pair it; the C gives it an empty mask.
- commandeer and map: the doors were set in slot 1 from last frame's buttons. customTopLayer's player code was half missing. Outside the waterfall every frame takes 0.2 off velocity.y, and commandeer adds 0.07 along the direction of travel on the ground when faster than 0.5. The C ran only the waterfall branch, in level.custom. commandeer's hazard2.opticalQuery() now runs last in customTopLayer.
- dripp: each door is set and moved right after its own button's query. The C set both in slot 1 from last frame's buttons.
- downpour: the doors, the one-time mobs and both openClose() run after the toggles' query(). They were in slot 1, a frame late.

Checked and left as they were: HVAC, sewers, flocculation, house, office, yingYang, intervals, vats, vents, labs, underpass, archipelago, islands, towers, superNgonBros, final, flappyGon, basement, lock and testChamber. Only perplex and subway call portal query(true).

Not ported: movers' runtime spawn.mapRect only grows map[] (it is never added to the engine or drawn). The C map has no query-only pieces, so its line-of-sight and Query(map) effects are missing. The rest of level.start() after movers' throw (addToWorld, setPaths) is not emulated either.

### Removed slots and constraints

- Constraints on a removed body stay active, as in Matter. Composite.remove(world, body) leaves the constraint in the world, and Constraint.solveAll keeps moving the removed body, which is no longer integrated. body_markRemoved no longer kills them. The solver accepts a removed side, and postSolveAll skips removed bodies, as Composite.allBodies does. Example: interferometer's flip leaves the old rotors' pins in the world, holding the removed rotors.
- body_slot reuses the oldest removed slot that nothing refers to. The 600-tick age rule is gone. The references checked are: live constraints; level fields' bodyIdx; the held block; drones' bodyTarget, grapples' pickUpTarget, neutron bombs stuck to a body, and the eaten-block outline ephemera; a blockBoss's target. Bullets and mobs now start with these indices at -1, not 0. Code that keeps an index with the body's id (ace's wasd, arena's pedestal, the sword) checks the id.

### Tests and sweep

- Tests: [519] (13 checks). In [518] the pool check is rewritten for reuse by reference, with two new checks: a level field holding its slot, and a constraint on a removed body.
- Updated old checks:
  - corridor's button block (found by its fields, re-arm on the next animation frame);
  - reactor's field count and controller index;
  - buttonbutton's count;
  - testing's transport (position, not trainStop's isMoving);
  - commandeer's and map's counts, and the -0.2;
  - dripp's count;
  - interferometer's pins (6: the old rotors' pins stay);
  - the reactor slot check;
  - the pool check;
  - intervals' piano check, which now takes either C key, since the label alone cannot tell them apart.
- Comparison sheet (n-gon left, the port right): docs/turn406_compare.png, movers' train column. At difficulty 0 the trains stand still in both.
- Suite 5,310, 0 FAIL. 3DS compile check ok.
- Mutation sweep: 25 mutants, 19 killed at once. The six survivors were killed after new checks were added:
  - corridor's re-arm of buttonLeft, and kicking only the first block;
  - reactor's isDarkMatter spare, and dead boss slots;
  - trial's layer;
  - buttonbutton's two-button gate.
- One mutant was dropped as equivalent: postSolveAll decaying a removed body's constraint impulse. preSolveAll never applies that impulse, so the decay cannot be observed.

## TURN 407 - query-only map pieces

n-gon's spawn.mapRect only appends a body to map[]. level.start() adds map[] to the engine (addToWorld) and builds the drawn map path (setPaths) once, so a mapRect run while the level is playing lands in map[] alone. Every Query.*(map), map.length and map[random] sees it; collisions and the drawn map do not.

Two levels do this every frame:
- movers adds (4050, 1175, 600, 325) while its button is down;
- downpour adds a copy of its light, (6250, 200, 150, 12), in customTopLayer.

How the port models it:
- A map piece now has `notInWorld` and `copies`. `map_add_queryOnly` appends a notInWorld piece. If the new rectangle is identical to the last query-only piece, it bumps `copies` instead, since n-gon pushes the same rectangle every frame.
- `map_piece_mask` returns 0 for a notInWorld piece. Every engine and resolver loop over world.map already gates on that mask (the detector's block, player, mob and bullet passes, and the legacy body, mob, power-up and bullet resolvers), so none of them pairs it.
- Loops that stand for n-gon's map[] (rays, regions, points, line of sight, flips) still see it.
- The drawn map (fill, the subway stroke, the wireframe, conductorBoss's flash of mapPath) skips it. dungeon and underpass redraw every map[] piece in customTopLayer with a loop over map[] itself, so they still draw it, as n-gon does.
- map.length and map[i] count the copies (`map_jsLength`, `map_jsAt`). This covers mob search targets (mob.js search, level.js's randomMapPos picks) and the drone's isExponential `Query.collides(this, map).length > 1`.
- Effect in downpour: after a few thousand frames nearly all of map[] is the light, so searching mobs head for it, as in n-gon.

Tests: [520] (8 checks). Suite 5,318, 0 FAIL. Sweep: 8 mutants, all killed. The physics.h mask mutant was built by hand, because the sweep script only recompiles .c files.

## TURN 408 - downpour's water push

customTopLayer runs `checkForPush` / `checkForWaterXSpeed` / `checkForWaterYSpeed` after laser.opticalQuery() and before the boosts. Ported as written, quirks included:

- The player: `setVelocity(player, velocity + (X, Y))` at m.pos. The velocity change carries through positionPrev.
- body[]: force.x += X / 300. force.y += Y / 1000, minus another 0.001 when Y is 0, so blocks in the river float.
- Power-ups: n-gon's power-up loop sits inside the body[] loop. Each power-up is therefore pushed once per block in body[], and not at all when body[] is empty. The test point is 50 px above the power-up, but the push values are read at its own position. Each push also writes position.x -= 0.1.
- Mobs: force += (X, Y) / 2000.
- Bullets: for guns 0, 1, 2, 4 and 7 only, velocity += (X, Y) * 100. Body.update replaces that velocity with position - positionPrev at the next step, and the C bullet step does the same.
- The last three tests in checkForWaterYSpeed read player.position, not the object's. While the player stands in a waterfall column, every pushed object gets that column's Y push. Under the first waterfall that 0.8 or 0.3 overrides its own 4, because the later test wins.
- One X test reads m.onGround.

Tests: [521] (12 checks). Suite 5,330, 0 FAIL. Sweep: 13 mutants, all killed.

## TURN 409 (stale NOT PORTED notes, button and toggle bases, all-level autoplay run)

Two notes in level.c said code was missing when it was not:
- level.button's colour argument is already applied from the generated colour table when the field registers (turn 332, test at HVAC's first button). The note was rewritten.
- dripp's three spawn.bodyRect calls pass spawn.propSLide and spawn.propSlide. Neither name exists in n-gon (the real one is propsSlide), so the argument is undefined and the default parameter { friction: 0.05, frictionAir: 0.001 } applies. The C already does that, so the notes were rewritten, not the code.

One real gap found while checking: level.button (with isSpawnBase) and level.toggle set restitution 0, friction 1 and frictionStatic 1 on their base map piece (level.js:2028 and 1957). The C left Matter's defaults (0.1 and 0.5). Matter combines friction by minimum and static friction by maximum, so blocks resting on a button or toggle base slid more than in n-gon. Both bases now get friction 1 and frictionStatic 1 (Poly has no restitution field, and Matter's default is already 0).

Autoplay run: all 88 builders loaded through NGON_AUTOPLAY_LEVEL, 700 frames each with firing on and mobs on. Every run exited 0, no stderr warnings, no body-pool overflow. Three names are not real levels or are special: "door" is a shared part with no level builder (expected message), and "intervals" and "underpass" report the name "initial" because level.js never assigns level.name in either builder. This was a run for crashes and warnings, not a visual comparison.

Tests: [522] (4 checks). Suite 5,334, 0 FAIL. No mutation sweep was run for this change; the four checks assert the exact friction values directly.

### TURN 409, part 2 (the boss-name lists, perplex, and hazard.opticalQuery)

randomLevelBoss's explicit boss list was already ported: spawn_randomLevelBossFrom is used at every level.js caller with a list (corridor, basement, house, coliseum, crossfire, perplex, vats, run, turbine, clock, zenith, commandeer, LaunchSite and the rest). Two NOT PORTED notes in basement and crossfire were stale and are removed. The note at the HVAC builder was also not a gap: level.js comments out that level's bosses, power-ups and research, so it spawns none.

Reading the callers turned up a real bug in perplex. The C spawned two extra random bosses on every difficulty, at (450, -1350) and (-300, -3200), which level.js does not. It also ran addResearchToLevel only at difficulty above 3 and after secondaryBossChance. n-gon's order is: the difficulty-above-3 boss pick (one of two places, from the seven-name list), then addResearchToLevel, then secondaryBossChance. Fixed.

hazard.opticalQuery(): the damage and the flickering red draw were ported (hazard_do), but the layer generator (tools/gen_level_layers.py) only knew `query`, not `opticalQuery` or `heatQuery`. Every hazard queried only through those calls therefore stayed in level.custom. dripp's five thin hazards run in customTopLayer in n-gon, after boost.query() and before slimePit.query(), with hazard.isOn / hazard3.isOn = toggle.isOn after them (so the hazards see the previous frame's toggle). The generator now recognises both calls and dripp's fields are in that order. The same generator change moves the hazards of factory, furnace, commandeer (hazard 2) and downpour into the top layer by default; those builders already set their own layers and sequence numbers, and the whole suite still passes, but I did not compare those four visually.

Tests: [523] (3 checks: dripp's layer and order, the isOn controller, perplex with no boss at difficulty 1) plus one older dripp test now runs the top layer. Suite 5,337, 0 FAIL. Autoplay of dripp and perplex for 500 frames: no warnings. No mutation sweep was run for this part.

### TURN 409, part 3 (dripp compared with the browser)

The first comparison (factory, furnace, commandeer, downpour, dripp) was not usable: the headless browser's viewport was 757 px tall against the port's 900, so the zoom differed. With the viewport forced to 1600 x 900 the platform sizes match. New port aids: NGON_AUTOPLAY_NOFIRE (no firing, so no port-only laser line) and NGON_AUTOPLAY_TOGGLE=0|1 (dripp's lever pushed fully off or on from frame 100). The browser side uses a probe that does the same with Matter.Body.setAngle.

Result at the player position (715, -700), between the first two hazards: with the toggle on, both draw the two red lines and both draw the lines over the player (its ghost body is behind the lines, and its health bar is over the left line); with the toggle off, both draw no lines. The browser's camera trails the port's by a few hundred pixels at that frame, so the frames are not pixel-aligned; the comparison is of what is drawn and in what order. The red lines' brightness differs between shots because it is random per frame. Factory, furnace, commandeer and downpour were not changed by the generator edit (their builders override the layer), so they were not re-compared.

### TURN 409, part 4 (mutation sweep)

Ten mutants over the turn 409 code: button and toggle base friction and static friction (four), perplex's boss condition and its addResearchToLevel call (two), dripp's hazards, slime pit, boost and isOn controller layers (four). Eight were killed at once. Two survived: perplex without addResearchToLevel and dripp's boost left in level.custom. Added a check that dripp's boost is in customTopLayer, and a check over 25 perplex builds that every build with a live mob holds a research power-up (a single build was not enough, because debris can also drop a research orb). Both mutants are now killed. Suite 5,339, 0 FAIL.

## TURN 410 (ngon's hangingNGON; movers after the bladeBoss throw)

### hangingNGON (level.js:14781)

Ported as written. Each call builds n, -, g, o, n:
- n, g and n are `Body.create({ parts })` compounds of three `Bodies.fromVertices` parts. The compound goes into engine.world (and composite[], which nothing draws); its three parts go into body[]. Matter's pairs use the parent's friction, frictionStatic, restitution and slop, and Body.update the parent's frictionAir, so the `properties` object only gives the parts their density (the compound's mass is their sum) and isNotHoldable. The compound keeps Body.create's defaults (friction 0.1, frictionStatic 0.5, frictionAir 0.01, restitution 0) and its default filter (category 1, mask 0xFFFFFFFF) until a 1000 ms setTimeout makes it cat.body with mask body | player | bullet | mob | mobBullet | map. If the level ends first, n-gon sets the filter of a body that has left the world; the C checks the body's id so a reused slot is not touched.
- "-" is `spawn.bodyRect(..., 1, properties)` and then frictionAir 0.05. "o" is `spawn.bodyVertex(..., properties)`. Both are ordinary blocks with every listed property (the second call's restitution 1 applies to them, not to the compounds).
- One `Constraint.create({ pointA, bodyB, pointB, stiffness })` per letter, length taken at creation. `pin` is false in both calls, so no map circles. cons[] is drawn only by testingLoop.
- The compounds are not in body[], so simulation's gravity does not reach them; level.custom adds mass * g to each (needGravity). Gravity on the parts in body[] lands on bodies Matter does not integrate, as in n-gon.
- `Bodies.fromVertices` with a properties density needed `mcomp_fromVertices_density` (Matter computes mass = density x area directly).

Checked against the browser by sampling every 10 engine updates from the level load (positions and angles of the small set, mass and inertia of all ten letters). Masses and inertias are identical (big n 286.2 / 33074760.63, g 386.5625 / 62546082.72, o 298.75 / 56948958.33; small n 0.5724 / 2645.98, g 0.773125 / 5003.69, o 0.5975 / 4555.92). Positions and angles agree to 0.01 px through cycle 40. At cycle ~45 the small letters reach the bottom of their fall and the n's and g's parts touch map piece 9 (top at y -4000): from there the C's n is ~2.5 px left of n-gon's and turns 0.045 rad against 0.038. The soft springs (stiffness 0.0005) amplify that, and from cycle ~120 the C's g knocks the o sideways, which never happens in n-gon (its o stays at x 2360). The big set (stiffness 1, never touches the map) matches throughout. So the letters are built right; the difference is in how the engine resolves a compound's first contacts with a static body. **Open**: compare matter.c's compound pairs (part pairs, contacts, totalContacts, the velocity solve's offsets) with Matter 0.18 on this case.

### movers: the state after the bladeBoss throw

Confirmed in the browser (Math.random forced to the bladeBoss pick, served over http so the error is readable): `spawn[bosses[randomBoss]]` throws a TypeError out of level.movers(), out of level.start() (after `level[...]()`: no setupCanvas, setupCamera, setZoom, addToWorld, setPaths, respawnBots, resetHistory or anything later) and out of index.js's cycle() (no simulation.loop() that frame). requestAnimationFrame(cycle) was already queued, so the game goes on. What remains:
- map[] holds the level's 63 pieces, but none is in engine.world or static: the player falls through everything (in the browser it fell from 342 to 853 in 50 frames). Bodies that add themselves (trains, vanish blocks, portal slabs) stay in the world. map[] pieces still answer Query calls.
- simulation.draw.mapPath is never rebuilt: the screen shows the previous level's map (checked by holding the player over initial's biggest piece after the throw).
- level.custom (set before the throw) keeps running: trains, boosts, mover, vanish.
- index.js's window error listener prints `<strong style='color:red;'>ERROR:</strong> Uncaught TypeError: spawn[bosses[randomBoss]] is not a function <u>FILE:23687</u>`, where FILE is the page's own URL for js/level.js. The port has no page URL, so it prints `js/level.js`; that one string is the only part not taken from n-gon.

The C: level_movers sets `level_buildThrew` and prints the error. level_start returns right after the builder, marking every map[] piece notInWorld (out of the engine and the drawn map, still seen by queries) and setting `map_pathStale`. simulation_main_cycle skips simulation_normalLoop that frame. The three mapPath draws (the map fill, subway's sight stroke, conductorBoss's flash) now read `map_pathAt`: the live map normally, or the path kept by `map_pathSnapshot` at clearMap when stale. The next level's level_start (its setPaths) clears the flag.

Tests: [524] (17 checks). Suite 5,356, 0 FAIL. The grenades nodeGroup check now ignores shield mobs: the ngon change shifted the random stream and a random shield wrapped one grenadier.

Mutation sweep: 17 mutants over the new code (needGravity, the filter timeout and its mask, the parts' isNotHoldable, pointB, the n's 333.3, the dash's frictionAir, the o's restitution, the needGravity field, and every step of the throw: flag, notInWorld, stale path, setPaths, the skipped loop, the snapshot and its guard, the console line). 14 killed at once. n3_y and o_rest survived and are killed by two added checks (the n's centre is its parts' mass-weighted centre; the small o's restitution 1 and frictionAir 0.003). The snapshot's "keep the stale path" guard survived because it is unreachable (only movers throws, and it cannot follow itself), so it was removed.

## TURN 411 (engine: contacts, inertia, mob friction, torque, against Matter 0.18)

Started from ngon's small letters drifting away from n-gon at their first floor contact (turn 410). Method: the same state dumped after every Engine.update in both, n-gon in the browser (Matter.Events afterUpdate, or a wrapped Matter.Resolver function) and the C in a temporary probe, and the first differing number traced to its cause. Then two plain setups run in pure Matter 0.18 (lib/matter.min.js on its own page) and in the C engine: three pentagon mobs landing on a floor, and a 40 x 40 block fired at a wall with and without gravity. Six differences, all fixed:

1. Contact points (engine.c). Matter's Collision.collides takes B's two vertices deepest toward A (`_findSupports(A, B, normal, 1)`), keeps those inside A (`Vertices.contains`), then, if it has fewer than two, A's deepest toward B that lie inside B, and if none, B's first. The C ran only the first search, with no contains test and no reverse pass; and the block-on-map pair searched the block's own vertices in the wrong direction, so every block resting on the map had its contacts on its far face (ngon's letters: y -4121 instead of -4000). Friction there acts on the wrong lever arm, which turned the letters the wrong way. Now one helper does Matter's search for all four kinds of pair (block on map, block on block, the player, mobs and bullets). Matter's contains assumes its clockwise order; arena's sword parts and the player's head wind the other way in the C, so the test follows each polygon's own winding. Normals are oriented with the parts' positions, as Matter does, not a compound's parent position.
2. Live contact vertices (matter.c). A Matter contact holds the body's own vertex, so by the velocity solve it has moved with postSolvePosition and the second constraint pass. The C kept a copy from detection. Each contact now stores its offset from its body and is read back in its body's current position and angle. The collisionStart handlers still read the detection-time point, as n-gon's do.
3. Warm-start keys (matter.c). Pair.update keeps every contact a pair has had, keyed `d.body === parentA ? d.index : c + d.index`, so a vertex keeps its impulses while the pair lasts. The C keyed by support order, and when the two supports swapped places each took the other's impulse (the pentagon at step 41). Pairs now keep an 8-slot keyed table (a ninth vertex reuses the oldest slot).
4. Rectangle inertia (physics.c). Matter's Body.setVertices sets inertia to 4 x Vertices.inertia (`_inertiaScale`). body_add_rect used m(w^2 + h^2)/12, a quarter of that, so every spawn.bodyRect block, door, elevator, platform and train turned four times too easily (a 40 x 40 block: 426.67 against Matter's 1706.67). Polygons, compounds and mobs already used the factor. body_add_compound (only used by old tests) still has its own formula.
5. Mob friction (mob.c). mobs.spawn leaves friction and frictionStatic out, so Matter gives 0.1 and 0.5. The C left 0 and 0: mobs slid frictionlessly on everything.
6. Torque (engine.c). Matter's `_bodiesClearForces` zeroes force and torque after each update. The Matter-step block loop cleared only force, so a torque applied once kept being applied (heat hazards' block torque, levels that spin blocks).

Results:
- ngon's small letters: the first contact (step 48) matches n-gon to 1e-9 (positionPrev, both pairs' contact points and impulses), and after 600 steps all five letters are within 0.01 px and 0.0002 rad of n-gon's.
- Pentagons landing: -24.373, angle 0.3055, as Matter (the C had balanced them on a vertex at -29.43, which two tests encoded).
- Block at a wall: x 180.050 without gravity (the C stopped at 169.2 with Matter's inertia); with gravity 143.926, 4498.345, -2.2231, as Matter.

Tests: [525] (3 checks, n-gon's numbers) and [526] (5 checks: the support search's contains test with either winding, its reverse pass and fallback, a compound's normal oriented by its part, mob friction). Changed checks: the two mob landings (-24.373), the wall block (143.926), the spin check (now exact: torque / inertia x dt^2 and kept, with the player moved off the rect it had been standing on), the movers boss pick fixed to laserBoss, and section [35] clears timers left by earlier sections (a delayed power-up from an earlier section landed under the spawn point and opened a draft that blocked three later sections). Suite 5,364, 0 FAIL. Autoplay of all 88 level builders, 700 frames each: every run exits 0, no new warnings.

Mutation sweep: 16 mutants (the contains winding, the first-pass contains test, the reverse pass, the fallback, both contact keys, the block-on-map search direction, the part position in the normal, the torque clear, the impulse write-back and lookup, the live vertex and its rotation, the rectangle inertia factor, mob friction and frictionStatic). 11 killed at once; the other five are killed by [526].

Found while writing [526] and left open: Matter numbers every body and part from one counter (Common.nextId), so bodyA is whichever was created first. The C has separate counters (blocks from 1, compounds from 1,500,000, mobs, bullets and the player each their own), so between a block and a compound the C always makes the block bodyA. That decides which body's vertices are searched first, the normal's sign and the contact keys. Map pieces are always bodyA in the C, which holds while the map is built before the bodies touching it.

Not checked: whole levels against n-gon after these changes (they change every resting block and mob a little), and bullets' and the player's own contacts beyond what the suite covers.

## TURN 412 (one creation-order id counter for every body, as Matter's Common.nextId)

Matter numbers every body and every part from one counter, Common.nextId, and Collision.collides makes the part with the lower id bodyA. The C had separate counters per kind (blocks, compounds from 1,500,000, mobs, bullets), and the engine fixed the order by kind: the map was bodyA against everything, blocks were bodyA against mobs and bullets, and a block was always bodyA against a compound. One more bug turned up on the way: every block-map pair was keyed with map key 0, so a block resting on two map pieces had a single pair and only the last piece's contact was solved.

What changed:
- physics.c: `matter_nextId()` is the one counter. Map pieces (map_add_poly, query-only copies included), body_add_rect, body_add_compound (reserves its parts' ids first, then the parent's), body_add_mcompound (the parts' ids, then the parent's; the part mirrors carry their part's id), mobs (mobs_spawn) and bullets all take their id from it. mobs_nextId is gone.
- physics.c: `body_part_key(b, q)` gives a compound part's Matter id, parent id minus nParts plus q, so pairs and their order use the part's id as Matter does.
- engine.c: build_collision and its globals are gone. `pair_ordered()` takes both sides' ids and hands the lower one to pair_from_mtv as bodyA. Block-map, block-block, mob-map, mob-block, bullet-map, bullet-block and bullet-mob pairs go through it; mob-mob and bullet-bullet already compared ids; the player stays bodyA, as before. Block-map pairs now use the map piece's id as key, one pair per piece.
- pair_from_mtv already points the normal from A to B by position, so the sign of the vector passed in does not matter; the flip pair_ordered did on a swap was dead and was removed.

Checked against Matter 0.18 (/tmp/brw/ng/mt5.html, mt6.html): a tilted block straddling two floor pieces and a pentagon mob, 150 steps, both creation orders. The C matches Matter to 4 decimals at every 25th step in both orders, has the same three pairs, and the body made first is bodyA in each (bodies first: block and mob are bodyA; floors first: the floors are).

Suite [527] (12 checks): both orders' positions at steps 49 and 149, the pair count and kinds, which side is bodyA; consecutive ids; a compound made right after a block numbers its parts after the block and gets its own pair per part with the floor; a bullet made before a map piece is bodyA against it. [34]'s maxCount check now leaves out bot tech, which n-gon's convertBotsTo gives past maxCount.

Mutation sweep: 13 mutants (the order test flipped and disabled, the swap's normal flip, map key 0, the part key without the part and as the parent's, map id 0, block, mob and bullet ids made later than everything, the compound and mcompound reservations, the mirror id). 8 killed at once; the mcompound reservation and the late bullet id were killed after adding the last two [527] checks. Three survive as equivalent: the swap's normal flip (removed as dead), body_add_compound's reservation (a hull body, so only the absolute numbers change, not the order) and the mirror id (nothing reads it).

Autoplay: all 88 levels, 700 frames each, exit 0, nothing on stderr. Suite 5,376 checks, 0 FAIL. Game build and 3DS compile check pass.

Not checked: whole levels against n-gon after turns 411 and 412; the player's and bullets' contacts beyond the suite; the pair list's solve order against Matter's Detector, which sorts by bounds.min.x.

## TURN 413 (Detector order; whole-level comparison against n-gon: factory, warehouse, ngon)

### Part 1: pairs in Matter's Detector order

Matter 0.18's Detector.collisions sorts detector.bodies by bounds.min.x in place every step (Array.sort, stable). The array is replaced by Composite.allBodies(world), which is engine.world.bodies in Composite.add order, only when the world was modified. Bodies with equal min.x therefore keep the previous step's order, or their add order after a change. Pairs are pushed in that order: bodies t < n, then the earlier body's parts (from 1 in a compound) against the later one's. Pairs.update appends the new pairs to pairs.list, which is the solver's order and collisionStart's.

What changed:
- matter.c: `matter_detector_order()` ranks every world body each step (the player, map pieces in the world, blocks, mobs, bullets), with Matter's bounds (velocity-widened). It keeps the last step's order while the set of bodies and power-ups is unchanged, and goes back to the add order when it changes. `matter_det_rank(id)` looks a rank up.
- engine.c: every pair site sets the detector's key (lower rank, higher rank, then the two part indices) before the pair is created. After detection, the pairs new this step are sorted by it. Existing pairs keep their place, as in pairs.list.
- physics.c: map pieces carry `addSeq`, their place in engine.world. A piece takes its id; level_start, where level.addToWorld runs, moves the builder's pieces after every body the builder made, as Composite.add does.
- ponytail: a change is seen as a change in that set. Matter also resets the order when a constraint is added or removed, and when one body is removed and another added in the same step; neither is modelled.

Found on the way:
- body_add_rect and body_add_compound left frictionStatic at 0. Body.create's default is 0.5, and spawn.bodyRect's props leave it out. pair.frictionStatic = max(sA, sB) hid this against the map (0.5); against another block, a block slid at the first touch.

Checked against Matter 0.18 (/tmp/brw/ng/mt7.html):
- Setup: five 40 px blocks, offsets 0 7 0 11 -3 from the bottom, made top-down so two of them tie on min.x and the add order decides, then the floor.
- Step 0's pairs.list is the same.
- Positions match to 4 decimals at steps 1, 5, 20, 50 and 100, through the whole topple.
- Afterwards the stack scatters. The difference is 1e-12 at step 88 and grows about 4x a step (floating-point order in a chaotic topple, not a branch: checked step by step).

Suite [528] (14 checks): frictionStatic; step 0's order; the five step checkpoints; the stable tie kept between steps; the tie reset by an added body and by an added power-up; the player ranked by its bounds; two compounds' four part pairs in the leftmost one's part order; map addSeq after level start; body_add_compound's frictionStatic.

### Part 2: Collision.collides' SAT

Found while comparing levels. The C's SAT differed from Matter's in three ways:
- **The axes.** The C took every edge normal. Matter's Axes.fromVertices keeps one normal per gradient (key x / y to 3 decimals, Infinity when y is 0): the last edge's normal, at the first one's place. A repeated vertex gives a (0, 0) normal. In the C that was an axis with overlap 0, so the polygon never collided with anything. In Matter it is filed under "Infinity" and the next vertical edge overwrites it. genisis's body and head parts repeat their first vertex (level.js's path closes on it), so in the C genisis sank through floors on its sensors.
- **The overlap.** The C measured the shared length. Matter uses min(maxA - minB, maxB - minA), how far either way pushes them apart. These differ whenever one projection holds the other.
- **The tie rule and the orientation.** Matter takes the first strict minimum, prefers the second body's axes when both overlaps are equal (r.overlap < a.overlap ? r : a), with the two bodies in Detector order, and points the normal by the parts' positions.

What changed:
- physics.c: `matter_axes_from_verts` (Axes.fromVertices) and `matter_sat` (the test itself, giving Matter's raw axis times the overlap). `poly_collide` / `poly_collide_ax` (every Query.collides in the port) are built on it, pointed to push A off B as their callers expect. The old sat_axes helpers are deleted.
- engine.c: `det_collides` calls matter_sat with the two bodies in detector order, at every detector site. A mob passes its own axes, as before. pair_from_mtv and player_part_pair already point the normal by position as Collision.collides does.

Tests changed because they described the old SAT:
- [337]: "genisis lands, then crouches its head into the floor and hops" was the sink. Now it stands on its body part (bottom at -2299.931 on a floor at -2300), crouched while the player is below. A new check moves the player above it, and it jumps at -jumpDv. This follows from Matter's axes; genisis itself was not compared in a browser.
- [24]: "laserBot drained energy" compared the energy at the end. The nails now push the mob out of range and the energy regenerates. It checks the lowest value instead (0.875, from cycle 18).

Speed. The first version built both axis sets for every candidate pair, and the C has no broadphase, so soft's 700 autoplay frames took 3 min 13 s (turn 412: 11.3 s). Two changes fixed that. matter_sat now does a vertex-bounds overlap test first: Matter calls collides only after Bounds.overlaps, in its Detector and in Query.collides. (ponytail: these bounds are not widened by velocity, which only matters for a fast mob with stale axes.) And the gradient key is an integer, round(g x 1000), with "-0.000" kept apart, instead of snprintf. soft now runs in 8.8 s, with the same level-comparison numbers.

Suite [529] (7 checks, with the "-0.000" key): a rectangle's axes; the repeated-vertex polygon colliding; the overlap of a square inside a rectangle (15, not 10); the second body's axis on a tie; poly_collide using it.

### Part 3: whole-level comparison (factory, warehouse, ngon, 300 frames)

How it was run. Both sides use `Math.random = () => 0.99`: the browser before any script loads (indexL.html), the C through a `-Wl,--wrap=rand` build (/tmp/cmp/wrap). With a constant, the order of the calls cannot matter.

To make the two sides comparable, the harness does the following on both sides:
- An empty first level replaces "initial", so none of its timers fire later.
- `spawn.tier` / `bossTier` are restored to their load order.
- `Math.seed` = hash("probe413"), then setMobTypeSpawnOrder.
- simulation.cycle = m.cycle = 600; no horizontal flip; difficulty mode 2, levelsCleared 1.
- Then clearMap and level.start.
- Before the first step, any body sitting exactly on an earlier one is lifted by k × (its height + 3), where k counts the earlier bodies at that spot. With a constant random, spawn.debris puts every block of a group on one spot, and identical coincident squares tie exactly between two axes. The winner then depends on the last bit of the vertices, which Matter moves incrementally and the C recomputes. Real play never spawns twins.
- Snapshots are taken at afterUpdate (a probe hook, engine_afterUpdate) at frames 0, 1, 60 and 300.
- Files: /tmp/brw/ng/probeL.js, NGON_LEVELCMP in headless_test.c, /tmp/cmp/cmpL.py.

Level bugs it found, fixed:
- ngon built four pieces that are commented out in level.js (14606-14607 upper walls, 14615-14616 two mapVertex wedges).
- factory built both of its `Math.random() < 0.5` layouts on top of each other, 4 extra pieces.
- factory made its entrance and exit bumps after the movers, buttons and lasers, and button1 after the walls; level.js makes them first and before. This changed map[] order and every Matter id after them.
- 44 level builders called spawn.setMobTypeSpawnOrder(). level.js never does; only powerup.js:618 does, on a difficulty choice. Each call reset the mob-type order and the pick list and drew from Math.seededRandom, so mob types after the first level differed from n-gon's.

Suite [530] (3 checks): factory's 57 pieces with the bumps first; ngon's 31 pieces, none above -5000; five builders draw nothing from the seeded random.

Where the three levels stand now (C against n-gon):
- **factory:** map[] identical (57). The spawned blocks match exactly at frame 60. At frame 300, 3 of 4 blocks differ, worst 8.9 px: one block on the conveyor turns in the C (angle -2.12) and not in n-gon.
- **warehouse:** map[] identical (23). Bodies: 28 of 30 within 0.01 px at frame 0; at frame 300, 21 of 30 within 0.01 px and the rest within 1.3 px. The one mob matches for its first frame. Then n-gon has 10 mobs at frame 60 and the C has 17: a spawning mob makes a different number of children.
- **ngon:** map[] identical (31). All 4 mobs match to 4 decimals, angle included, through frame 300. Bodies: 45 of 49 match at frame 0 (worst 2.7 px, #36 near (2040, -200), in the starting room); 31 of 49 at frame 300. Some differ by hundreds of px, because the starting room's blocks fall a different way.
- **The player:** 0.011 px apart at frame 0 (it was 6.6 px before the SAT fix). It rests 0.019 px lower in the C on all three levels.

Mutation sweep, 32 mutants, all killed (after adding the checks they called for):
- The detector order: the sort, its direction, the swap, the part bits, the part index, the stable tie, modified always / never, the add order, the player's bounds, the power-ups, map addSeq.
- Both frictionStatic defaults.
- The SAT: the tie rule, the first minimum, the overlap formula, first-wins axes, no dedupe, the caller's order instead of the detector's, no early exit, and the "-0.000" and Infinity keys.

Autoplay of all 88 level builders, 700 frames each: see the checklist line. ("door" in the list is a device, not a level: its NOT PORTED line is the list's fault.)

Open:
- The first-frame difference at ngon #36 and #4-7, where blocks are pushed out of the starting room's geometry.
- warehouse's mob count from frame 60.
- factory's conveyor block.
- The player's 0.019 px rest height.
- The map[] order and pieces of the other 85 levels: the factory and ngon bugs were found by this comparison, so others likely have them.

## TURN 414 (map[] of every level against n-gon)

Method: each level builder runs in headless Chrome on n-gon and in the C probe with one constant random (0.99), and the map[] lists (x, y, w, h per piece, in order) are diffed. 86 of 88 levels were compared. Of those, 27 differed. All are identical now except commandeer, which differs only in one printed number (-804.25: JS toFixed rounds half away from zero, C printf rounds half to even).

Gameplay bugs found:
- dripp had no block doors; gauntlet's three were TODOs and its enter bump sat 40 px off (a private helper used y - 20).
- office was missing 4 spawnStairs; subway was missing its tunnel floor and both roofs.
- LaunchSite spawned 6 power-ups twice; gravitron built a second, mirrored map at top level.
- towers: shape corner size, block spawn chances (0.2, 0.3, 0.5), exit housing built both branches.
- turbine used integer division; pavilion built both random layouts.
- Commented-out pieces had been ported in testing, islands, superstructure and underpass; testing's block door has its own size (58, no +i*3).
- house lacked the bathroom circle (26 Matter vertices).
- Creation order was wrong in skyscrapers, trial, LaunchSite, downpour, archipelago, movers, tunnel, dojo (this decides Matter ids and pair order).
- A private LCG (srnd_level, 33 uses) stood in for Math.random. It is removed; level_rnd uses the test seed only while one is set.

Suite: [531] pins piece counts for 17 levels plus the LaunchSite power-ups, subway floor, office exit bump, dripp door blocks and flappyGon's RNG use. Gauntlet's old "no bodies" checks encoded the missing doors and now expect 12. Underpass 83 -> 81. 5,423 checks, 0 FAIL.

Open: labs (needs a shared varying random in both sides); body[] and mob lists of the other levels; the turn 413 list.

## TURN 415 (body[] and mob lists of every level against n-gon)

Method: the turn 414 harness now dumps body[] and mob[] before the first step and at frames 0, 1, 60 and 300: position, angle, id, mass and vertex count, for 87 levels (labs still hangs under a constant random). Both sides now run at the same difficulty (level.updateDifficulty after levelsCleared = 1). The C side ran at Math.random 0.99 and 0.01; the JS side at both too. A static audit compared every spawn.* and powerUps.* call in level.js (literal arguments, defaults filled) with level.c, and every mobs.spawn's sides in spawn.js with spawn.c.

Harness findings first: warehouse's 10 against 17 mobs (turn 413) was the two sides running at difficulty 0 and 1, so shooterBoss made 3 and 4 orbitals. n-gon's arrays hold some objects twice (below); the comparison dedupes them by id.

Gameplay bugs found and fixed:
- Pacifist mode was dead. simulation.startGame sets mobs.mobDeaths = 0 and every mob death adds one; turn 234 read it as never assigned. gauntlet's starter swarm, final's 250 starters and its opened exit with "null" pushed on lore chapter 6, reactor's punishment wave, and lore chapter 6's "you killed N mobs" are live again. mobs_reset no longer zeroes the count (some C builders call it).
- superstructure had no swinging platform (bodyVertex, two 0.001 constraints, the damping ephemera, level.custom's traction, force and lengths, its draws).
- house: the 10-part person was missing; level.custom's gravity on the chair, chair2 and person parents was missing (Matter ignores forces on parts); the chairs were built last, the chain late, and the boss-room block twice.
- towers: randomLevelBoss(7275, -2475), secondaryBossChance(8400, -1025) and addResearchToLevel were lost.
- spawnStartingPowerUps was missing in highrise, office, gravitron, superstructure and dripp.
- Dropped gates: skyscrapers' two Math.random() blocks (0.9, 0.8), highrise's difficulty < 4 block pair (both built), superstructure's one-of-three secondary boss (all three), run's difficulty > 10 techs; run also lacked spawnRandomPowerUp(1700, -700) and addResearchToLevel and built its blocks before anotherBoss.
- randomSmallMob: 6 calls passed (0, 0, 0), which is "spawn none", where level.js omits the count; 16 calls passed level.js's count as the chance.
- LaunchSite spawned the lever's mobs at build (they also spawn on the lever), plus randomGroup(1700, -900) and randomSmallMob(1300, -70) that are commented out; its groups were out of order.
- mineBoss, bounceBoss, laserScanBoss and timeBoss are mobs.spawn(x, y, 0, r): Matter circles (26 vertices at r >= 25). The C made 12-gons, with 4 % less mass.
- superNgonBros: setDensity(999999) is mass = 999999 x area; the C scaled the 0.001-density mass by 999999, 1000x short.
- testing built two commented-out blocks; vats lacked bodyRect(5225, -2525, 300, 75).

Engine: Matter keeps body.vertices and moves them with the position (Body.update translates by velocity and rotates by angularVelocity about the position; postSolvePosition translates by the position impulse). The C rebuilt them from position + local, which differs by an ulp: a block resting edge to edge on another (ngon's starting room) got a 5.7e-14 overlap and a contact that Matter never makes, and the room's blocks fell differently. Blocks now keep stored vertices, used while position and angle still equal their stamp. ngon: 49 of 49 bodies within 0.01 px through frame 300 (was 18 off, by up to hundreds of px).

n-gon's mob[] holds every spawn.shield twice: mobs.spawn pushes it and mob.unshift(me) adds it again. So mobs.loop runs its do() twice a frame (double torque), the draw draws it twice, and mob.length counts it twice, which caps spawnChance earlier (basement at 0.01 spawned one more small mob in the C). mob.length, mobs.loop, the mob draw and addResearchToLevel's pick now follow the duplicate; shields' angles match n-gon to 4 decimals at frames 60 and 300.

Suite [532] (17 checks). Old checks corrected: final's "no swarm" and lore chapter 6's "killed undefined mobs" (both encoded turn 234's misreading), house's chair count, testing's block count, two RNG-fragile bounds (meteor x, wire width), and two tests that "spliced" mobs by clearing alive only. Mutation: stored vertices off, pacifist forced false, mineBoss back to 12 sides: all killed. 5,440 checks, 0 FAIL.

Open: the other mob[] loops visit a shield once; mobs, power-ups, bullets and the player still rebuild their vertices; Matter's incrementally rotated axes; drift after frame 0 (339 of 1,733 bodies over 0.5 px at frame 60, mostly ace, soft and vats); labs; commandeer and downpour at 0.01 timed out in the browser.

## TURN 416 (stored vertices everywhere, Matter's exact values, drift after frame 0)

Method: an every-frame comparison of the whole level (body[], mob[] and the player at full precision, JS in the browser against the C, both at Math.random 0.99), stopping at the first frame and body that differ, then a per-step trace of that body on both sides (its state when the detector starts, its pairs and contacts, its end-of-step position, positionPrev, velocity and constraint impulse). vats was taken from "first difference at frame 0" to bit-exact through frame 26 and within 1e-6 px through frame 88, where a randomly sized drip block appears on one side only.

Stored vertices and axes (Matter keeps them and moves them in steps; the C rebuilt them from position + offset, an ulp or more off):
- Mobs and bullets keep stored vertices and axes, moved by Body.update, postSolvePosition and the constraint passes. Axes are taken from the creation-frame vertices (Body.setVertices takes Axes.fromVertices before the vertices move to the position), then turned with the body.
- The player's four parts start where Body.create leaves them (around (0, 0), the compound at its parts' centroid (0, -24.71407678244972)) and move by the setPosition delta, the velocity, the position impulse, the crouch's head setPosition and the hip deform. At (4400, -1060) all four parts are now bit-exact with Matter's.
- A contact's vertex is read from its owner's stored vertices (Matter's contact.vertex is a reference to the body's own vertex), not rebuilt as offset turned by cos/sin.
- Constraint.postSolveAll translates and turns a constrained body's vertices by its constraint impulse; the C left them to catch up by position and angle differences.

Exact values:
- Collision.collides' normal is the SAT axis itself and its depth the overlap; the C normalised axis x depth back, an ulp off.
- Bodies.rectangle's mass is density x Vertices.area (0.001 x 8700 = 8.700000000000001), not density x w x h (8.7); its vertices are the path less Vertices.centre.
- Constraint.solve turns pointB by the angle change each call and keeps it; the C turned the body-local offset by the whole angle. Its damping divides by the length (Vector.div) and multiplies in Matter's order.
- level.chain's 12-gons are centred on Vertices.centre (the C left the path uncentred); spawn.c's copy of Vertices.centre took the area as the cross sum, not Vertices.area.

Gameplay bugs:
- level.portal read a block's velocity as position - positionPrev, which a constraint's pull changes; n-gon reads body.velocity. vats' portal platform (pinned by two constraints and teleported every frame) came out of the portal at 61 instead of 21 px per frame from frame 11. Body.setPosition now adds the delta as Matter does.
- level.elevator's move() read pos - posPrev for velocity and skipped its Body.setVelocity calls; it now follows level.js:1715-1725.
- Matter.Query.ray tested every edge normal of the target, so the player torso's repeated vertex gave a (0, 0) axis and no ray hit the player body.

Suite [533] (4 checks). Corrected: the position-warming test sets body.velocity (postSolvePosition tests the impulse against it), the "no vertex inside" support is A's (the shared array), the player's rest depth is 0.069 as n-gon's on vats' ledge (sensor contacts count in totalContacts), a stabber or barrel with no stored axes yet returns its creation axes turned, and downpour's stun test spawns its hopper with shields off. Mutations: normalising the normal back (8 of 24 normals off) and the player built from position + offset (an ulp off) were both caught. 5,444 checks, 0 FAIL.

Open: the other mob[] loops (damage, queries, tech) still visit a shield once (about 185 loops; each needs classifying); power-ups are still circles outside the Matter pipeline; ace differs at frame 0 (a stabber 12.6 px off: ace.shield and the mob order) and soft at frame 0 (soft bodies, 5 px); vats from frame 89 (a drip block's random size); sin, cos and atan2 can differ from V8's fdlibm by an ulp; labs.

## TURN 416 part 2 (ace and soft at frame 0, power-ups in the engine)

Harness, both sides. Three of the frame-0 differences were the comparison itself:
- The browser probe passed its settings as URL parameters (?r=, &every=), and index.js reads any URL parameter as an experiment-mode build: it opened the experiment menu, whose build.reset() runs startGame, so the world held a second player compound (ids 1 to 5) from that start. In ace it overlapped the first stabber and pushed it 12.6 px. The probe now blanks getUrlVars, and both sides respawn the player before the level, so its parts carry no rounding from the empty first level.
- The C probe never ran startGame's tech.resetAllTech() and b.resetAllGuns(), so every tech value was 0: explosions had radius 0 (ace's every-frame b.pulse moved nothing). With them, setDamageAndDefense reshuffles spawn.tier in place; the probe now restores the tiers as the page loaded them, as probeL.js does.
- The C probe printed mob[] in slot order; it now prints n-gon's array order, a shield twice.

Gameplay bugs found and fixed:
- b.pulse exploded only when its beam hit a mob. n-gon explodes on any hit (map, block or mob). The beam, b.laser and the laser bots all used a stand-in for vertexCollision with mobs as circles; they now share one port of index.js's vertexCollision([mob, map, body]), mobs by their polygons in mob[] order (a dead mob skipped on its regular edges only, as n-gon's alive test).
- ace.spawnOrbitals turned its orbitals the wrong way: (Math.random() < 0.5) ? 1 : -1 was ported as > 0.5.
- spawn.groupShield ties itself to mob[mob.length - i - 2] for i < targets.length, the mobs just before it in mob[], not the targets: in ace's slash that is the 6 nodes and the last orbital, and the boss itself is never shielded. Its onDeath clears the targets by id. The C tied it to the targets.
- Gun, field and tech power-ups are 35, 45 and 42 wide (the C had 30 for all three).
- Every static body has friction 1 and restitution 0: Matter.Body.setStatic sets them, and level.addToWorld / mapRectNow call it on every map piece, so a map's friction set during the build (initial's split roof, 0) is undone. The C kept Body.create's 0.1.

Engine (Matter's exact values):
- The player's parts keep the axes Body.create gave them (the torso's chamfer axis came out 0.59999999999999976 from the moved vertices).
- Every mob keeps body.axes from its spawned polygon, turned by Body.rotate; n-gon's later edits of me.vertices (pulsar's and laserLayer's flip and stretched vertex) leave them. soft's first pulsar was 5 px off at frame 0 for this.
- Mob polygons: Vertices.area and Vertices.centre as Matter computes them (the C used the cross sum and its own centroid). Bodies.polygon has one shared copy (toFixed(3) path with JS's tie rule, Vertices.area, less Vertices.centre), used by soft's cloth (which used exact cos/sin, uncentred), the vats polygons and the power-ups.

Power-ups in the engine: they are Bodies.polygon (12 sides with inertia Infinity, a duplicate 3 to 5 sides that turns) in engine.world, masked map | powerUp. They now take a Common.nextId id, integrate in Body.update before the detector with stored vertices and axes, are paired with the map and with each other, and are resolved by the same position and velocity solvers (restitution 0.85, friction 0.1). The C moved them as circles against the map edges after the engine step.

Comparison now: ace bit-exact through frame 32 (a wasd compound part's angle is reported, which Matter leaves at 0, from 33), within 1e-6 px to frame 53; soft has a 1e-14 difference at frame 0 and stays within 1e-6 px to frame 11; office and highrise are within an ulp at frames 0 to 2, power-ups included; vats is unchanged (bit-exact through frame 26, 1e-6 to 88). The remaining mob-count difference in office at frame 5 is a 100 ms setTimeout: the headless browser runs several steps per animation frame.

Suite [534] (5 checks). Tests corrected to n-gon's values: initial's map friction, the cloth node and power-up masses (Matter under Node), Bodies.polygon's first vertex, the laser-mode ratios (the mob at beam height and no reflections, since beams now hit its hexagon). Mutations: power-up pairs off, mob creation axes only for isVerticesChange: both caught. 5,449 checks, 0 FAIL. Autoplay of office, highrise, ace, soft, vats, gauntlet, testing, reactor and subway for 500 frames: exit 0, no warnings.

Open: soft's cloth from frame 0 (1e-14) and its pulsar from frame 12; ace's slash group from frame 54; the shield-twice loops; V8's fdlibm sin/cos/atan2.

## TURN 417 (every mob[] loop as n-gon's array; soft's frame-0 difference)

n-gon's spawn.shield pushes the shield (mobs.spawn) and then unshifts it, so a shield sits in mob[] twice: at the front and at its push place. Turn 415 handled this for mobs.loop, the draw and mob.length. Every other loop over mob[] now goes through one macro, MOB_EACH(i) (MOB_EACH_REV for `while (i--)` and the reverse for-loops). It walks n-gon's array order, visits a shield twice, and takes the length at loop start. The slot list is a VLA of mob.length entries in the for statement's own scope, so nesting, break and return need no cleanup.

- 186 loops converted: damage, force, status, counts, queries and lookups in bullet, player, level, spawn, mob, tech, powerup, simulation and main. They also run in array order now, not in the C's slot order, which matters wherever a loop draws random numbers, breaks on the first match, or applies damage in sequence.
- Left alone, because they walk Matter's world and not mob[]: the mob constraint passes (preSolve, solve, postSolve), the detector, the engine's pair loops, physics.c's fallback integrator, slot allocation, and the order functions themselves.
- Consequences that are n-gon's own behaviour, now reproduced: an explosion or plasma ball damages a shield twice; a deflected hit damages it twice (`mob[i].id === who.shieldID`); the run level damps a shield's velocity by 0.97 twice; flipHorizontal's flipX(mob) moves a shield across and back, so it stays put and its constraint pulls it over.
- mob.length readings: the training levels' door check, factory's `mob.length < 100` cap and snakeSpitBoss's colour alternation used live-slot counts; they read mob_arrayLength now. mob[mob.length - 1] read the last C slot in three places (factory, the deathSpawns velocity, an isMobBlockFling tech); they read mob_recent(1) now, which is the last push.
- Arrays filled per visit (nail, foam and bot target lists, the plasma arc list, clock's hit list) hold 2 x MAX_MOBS.
- temple's `while (mob[i] && !mob[i].isWIMP) mob[i].replace(i)` also replaces the dead, as n-gon does (the C required alive).

Other bugs found on the way:
- flipHorizontal mirrored positionPrev for blocks and mobs, which reversed velocity.x, and left power-ups' positionPrev behind (a 2x jump). Body.setPosition moves both by the delta; it does now.
- hallucinationMob scaled its inertia by 0.01 twice (a duplicated line), and skipped me.matchMob(), which draws one to three randoms at spawn. Both fixed; matchMob picks from the doubled array.

soft's 1e-14 at frame 0 was the comparison harness, not the cloth. The probe lifts bodies that spawn on top of each other (spawn.debris stacks them all at one point under the constant random). The browser does that with Body.setPosition, which adds delta = target - position to every vertex. The C probe moved the position and let the vertices be built fresh at the new place, which differed by an ulp. One 68 px block then overlapped a cloth node by 5.6966666666667436 instead of 5.696666666666729, and the position solve carried that into the node. With the probe fixed, soft is bit-exact (positions and angles, tolerance 0) through frame 11. The cloth node traced through it (C 38, n-gon 47) is bit-exact through frame 59. Frame 12 is the pulsar, which was already open. Traced on the way: a per-constraint log on both sides (CMP_CTRACE in a -DNGON_CMP build, a wrapped Constraint.solve in probeL.js) showed the cloth constraints in the same order with identical results.

Re-checked after the loop change: vats has no difference over 1e-6 px through frame 60; ace still parts at frame 54 (unchanged).

Suite [535] (5 checks): the MOB_EACH order with a shield (forward and reverse), flipHorizontal's doubled shield and kept velocities, hallucinationMob's inertia. Tests corrected: the throwAt and gun-room doors (a mob that is dead but not yet replaced is still in mob.length), the neutron-bomb mob brought back into mob[], the run level's damping (a shield twice). Mutations: no doubled shield in the order (6 checks fail), the duplicated inertia line restored (1 fails). 5,454 checks, 0 FAIL.

Open: soft's pulsar from frame 12; ace from frame 54; Body.setPosition in level code still writes the target, not position + (target - position), so it can be an ulp off; setDensity scales mass and inertia by a ratio instead of Matter's setMass (an ulp); the needle's per-mob hit mask is a 64-bit shift by slot (undefined past slot 63); V8's fdlibm sin/cos/atan2.

## TURN 418 (needle immunity by id)

The C needle kept the mobs it had hit in a 64-bit mask indexed by mob slot (`hitMask >> i`). Past slot 63 that shift is undefined, and a slot is not a mob: n-gon's `immuneList` holds Matter body ids. The list is now a pool of (needle id, mob id) pairs. Needle ids are never reused, so stale pairs cannot match a new needle; when the pool is full, pairs of needles that no longer exist are dropped first. A shield visited twice by MOB_EACH is immune the second time, as JS's Query.collides returns each body once. Suite [536] has three checks (a target in slot 70 is hit once; a second needle has its own list).

Not fixed here: the C needle tests centre distance (radius + 4) where n-gon runs Query.collides on the shapes, so a needle grazing a mob's edge differs.

## TURN 419 (needle do() as bullet.js)

The C needle hit a mob when the needle's centre was within radius + 4 of the mob's centre, and ran its map and block branches after the mob loop instead of in JS's else-if chain. Now both modes follow bullet.js:4585 and :4643. The mob test is `Query.collides(this, mob)`: the needle's and each mob's shapes by SAT with their stored axes, in mob[]'s array order, a shield twice (its second visit is immune), a mob that died this frame included. A pass that hits any mob ends the chain. Non-tunnel then sticks in walls or falls under 30 speed (it no longer penetrates blocks; its mask already lets bodies stop it). Tunnel penetrates walls (turning once, setPosition at -0.98 of the velocity), then blocks (angular velocity 0, -0.94, found by SAT over body[]), then falls. Damage passes tech.isShieldPierce, a stunned mob takes x4 under tech.isCrit, foundPlayer runs when it lives, the damage circle is playerDmgColor (the C drew red). Suite [536] has two shape checks (a tail that reaches a mob 60 from its centre hits; 43 under the centre, clear of the shape, misses).

Not tested here: see TURN 420.

## TURN 420 (needle checks and mutation sweep)

Suite [537] and the rest of [536] now cover the needle's do(): block penetration in tunnel mode (-0.94 of the velocity, angular velocity 0, the previous position moved by the same step, a tail that overlaps a block counts, a dead mob still in mob[] ends the chain), the map in tunnel mode (-0.98, one turn only, previous position kept), the plain needle's stick (mask 0, speed 0) and fall (mass x 0.001 under speed 30, both modes), shield pierce, isCrit x4 only on a stunned mob, isIrradiated x0.25, and the speed gate at 20. `ONLY536=1 ./ngon_headless` runs just these sections, which made a sweep of 27 mutants take a few minutes with an -O0 object build.

First sweep: 24 mutants, 3 survivors. Two were weak tests: the block checks put the needle where the point test also hit (n-gon's bodyRect takes its top-left corner, so the block spans x 0 to 200, not +-100), and the tunnel's gravity had no check. Both fixed. Second sweep, 27 mutants: 25 killed, 2 equivalent. Mob axes ignored: the SAT builds a regular polygon's axes from its vertices and gets the stored ones; they differ only for a mob whose vertices were edited, which no test builds. Dead mob skipped in the damage loop: mob.damage ignores a dead mob, so nothing differs (the query itself includes it, and that is tested).

Still uncovered: isNailCrit's explosion, isCritKill's b_crit, mobs_statusDoT's radiation, foundPlayer, the damage circle, the ice shards on a stuck needle (isNeedleIce).

## TURN 421 (needle tech branches)

Suite [537] gained checks for the needle's four tech branches: isNailCrit (the extra damage of a centred hit lies between b_explosion's at radius 220 and at 270, which are the draws 220 + 50 x random can give; a hit at an angle adds nothing), isCritKill (one crit ephemera for a centred hit, none for a glancing one, none while isNailCrit is on, none without the tech), isIrradiated (one damage-over-time status of 2 x bulletSize ending 180 cycles on, or 715392000 with isLongRadiation) and isNeedleIce (a needle that sticks throws one ice shard or two; 40 trials must show both counts; none without the tech). A glancing test must use y offset 20: the 4-gon's corners reach about 28, so an offset of 30 missed the shape altogether and the first run read 0 damage.

Sweep: 13 mutants (dot thresholds, radius, the else-if, the status tick and the long value, the ice shards), 13 killed. Two survived a first pass (explosion radius, second ice shard always thrown) and the checks above were tightened to kill them.

Still uncovered: foundPlayer, the damage circle, `!who->shield` in the nail-crit test.

## TURN 422 (soft's pulsar and ace's compound: both bit-exact to frame 300)

Method: a full-state comparison of every moving world body after every engine step, at tolerance 0: position, previous position, angle, previous angle and position impulse, for blocks, cloth nodes, compounds, mobs, power-ups and bullets, aligned by id order (tools/levelcmp/allst.sh). The old snapshot only covered body[] and mob[] positions and angles, so a difference in a cloth node, a previous position or a position impulse stayed hidden until it moved something visible. Each split was then narrowed to one pair, one contact and one operation by logging the warm start, every position pass and every velocity pass on both sides; on the page this used Matter's own solveVelocity rebuilt from its source with one log line.

Result: soft and ace match n-gon bit for bit for every moving body through frame 300 (soft was exact to frame 11, ace to frame 32). Nine causes, in the order they appeared:

1. body.speed. Matter sets it in Body.update and setVelocity only. Resolver.solveVelocity rewrites body.velocity as position - positionPrev at every pair, so after a step with contacts speed is not |velocity|. The pulsar's `if (this.speed > 6)` cap read 5.53 in n-gon where the C read |velocity| 6.56 and capped. Every body type now has an MSpeed (vector.h): Body.update records speed and the velocity it wrote; the solver keeps it; a velocity that changed since (the C writes setVelocity inline in about 190 places) means a setVelocity ran, and speed is then |velocity|. ponytail: a setVelocity that writes exactly the solver's last vector keeps the old speed. Only the pulsar and the ghoster read it so far; n-gon reads `.speed` in about 90 places, which still read |velocity|.
2. The ghoster's cap (spawn.js 12438) scaled velocity and left positionPrev, so the next Body.update ignored it. Matter's setVelocity moves positionPrev.
3. pair.contacts. Matter keeps every contact a pair has had, keyed by vertex, with its impulses. The C kept 8 and evicted the oldest-inserted, and one eviction took a key still in use in that update: a tumbling block lost its warm impulse at soft step 20. The table now holds 2 x MAX_POLY_VERTS, every key a pair can have.
4. Power-ups paired only with the map and each other. soft gives its tech power-up `cat.map | cat.body | cat.powerUp` and its hardBody `cat.powerUp` (level.js 38188-38191), so Matter pairs them. Power-up and block pairs now follow both masks.
5. Math.sin, cos, tan, atan, atan2, asin, acos, exp and log. Chrome 153's V8 takes them from LLVM libc (v8 src/base/ieee754.cc), and against a 200-bit reference Chrome was correctly rounded on 50,000 sin/cos inputs and 5,000 each of the others; glibc 2.39 missed on 0.03 to 0.3% of them. Matter turns vertices and axes by cos/sin of the angular velocity every step, so the first one-ulp normal appeared at soft step 22. src/jsmath.c computes the correctly rounded value in double-double (sin, cos, tan: reduction by pi/2 in four doubles and Taylor series; exp: by ln 2; the others: libm's result and one Newton step), and vector.h maps the libm names to it. It matched Chrome on 199,999 of 200,000 sin/cos inputs and on every other sample; the one miss is Chrome's (its cos rounds up where the true value is 1e-21 nearer the lower double), so Chrome is very nearly but not exactly correctly rounded. Math.pow is left to glibc, which matched Chrome everywhere sampled. Cost: about 220 ns a sin and 450 an atan2 on PC (libm 4.5); -DNGON_LIBM turns it off.
6. The detector's bounds. matter_sat tested the bare vertices' bounds; Matter tests body.bounds, which Bounds.update widens by the velocity. soft's pulsar (whose axes are stale after its long vertex was moved) met a block at step 44 only through its 3 px of velocity. The detector now tests the widened bounds and calls the SAT without its own test (matter_sat_nob). Query.collides callers still use the bare bounds.
7. Compound parts. Their vertices were rebuilt every time as position + R(angle) x local, an ulp off Matter's incrementally moved part.vertices, and their axes came from those vertices. Each part now keeps its own stored vertices and axes, starting from the vertices it was built with, moved and turned about the body's position by Body.update, the solver passes and setPosition; the detector and contact_live read them. ace's 12-part compound split at step 33 on one contact vertex.
8. Body.setDensity. Matter sets mass = density x area and inertia = inertia / (mass / 6) x (newMass / 6). The C multiplied both by density / 0.001, an ulp off (ace's 5-gon mob 581, step 55, carried in a contact impulse until step 78). Mobs now keep their area and density and every mob site calls mob_setDensity (113 sites, each density taken from its JS line). One was a real gameplay bug: finalBoss's seekers mode set density 0.00003 on a seeker already at 0.000015 and the C multiplied by 0.03, a mob 50 times too light; the suite's check had encoded it.
9. Body.setPosition adds target - position, which can land an ulp short. soft's power-up rescued by the fall check at frame 240 landed at 1089.6999999999998 in n-gon. The fall rescue (bodies, power-ups, bosses) now uses v_setPos.

Other levels with the same comparison: vats is exact to frame 88, then the C has one body more at 89; factory is exact to 83; ngon is a few ulps off at frame 0 (the hanging letters' placement); warehouse's body count differs from frame 2 (likely the harness, as in turn 415). Not yet traced.

Suite [538] (21 checks): Chrome's values for the nine functions where glibc differs; speed through a solver write and a later setVelocity; the pulsar's cap both ways; a contact kept through nine other keys; bare against widened bounds, at matter_sat and in the detector (two mobs 1 px apart, one moving 3 px); a compound's parts reading back their built vertices and turning each step; setDensity's mass, inertia and density; setPosition's landing; power-up and block pairs with both masks, one mask and neither. Corrected: [295]'s seeker check (x2, not x0.03). 5,508 checks, 0 FAIL.

Mutation sweep, 25 mutants, all killed (after the checks they called for: two rotation steps instead of one, vertices that do not survive a rebuild, an impulse set once instead of every step, a density where the shortcuts round differently, the one-sided mask): speed's solver test, its getter both ways, Body.update's speed, the pulsar's read; the table size; the widening, its sign, the mob velocity; the power-up/block loop and its second mask; the parts' move and their initial vertices; setDensity's density, inertia and mass; v_setPos; and eight in jsmath (the products' error terms, the Taylor coefficients' low parts, atan2's, log's, exp's, asin's, acos's and tan's corrections).

## TURN 423

Asked: vats' extra body at frame 89, factory from frame 84, ngon at frame 0, warehouse's body count. All four are now bit-exact with n-gon for every moving body (position, previous position, angle, previous angle, position impulse, tolerance 0) through frame 300.

Causes, each fixed at its root:

1. Harness, build cycle. index.js builds a level inside cycle(): timers, then cycle++, then the clearNow build, then the loop. The probes built outside a frame, so warehouse's bodies were created one cycle off and their count differed from frame 2. Both probes now set clearNow and snapshot after the build (src/simulation.c: simulation_afterBuild; tools/levelcmp/probeL.js: S.buildCycle).
2. Harness, timers. Headless Chrome's frames are slower than real time, so setTimeout callbacks fired early in game frames. vats' extra body at frame 89 was such a timer on the browser side; the C was right. probeL.js now runs timers on game time (1000/60 ms before each frame, earliest first, ties by order set), the rule simulation_runTimeouts already used. `&rtime=1` restores wall-clock timers.
3. Body.scale (physics.c body_scaleMatter): Matter scales the stored world vertices about the position, rebuilds the axes from them, takes area from them, calls setMass(density x area) (inertia by the mass ratio, density = mass / area), then setInertia(4 x Vertices.inertia) of the vertices translated by -position and back. The C scaled the local shape and recomputed by ratio. PBody now carries density (0 when untracked; taken from mass / area on first use).
4. vats' slime and the movers read body.velocity (Matter's field, written by Body.update), not position - positionPrev. Transports too.
5. setAngularVelocity sets anglePrev = angle - omega. The movers, transports, soft bodies, the pilot wave block and bullet damping scaled angularVelocity and left anglePrev, so the next Body.update undid the damping.
6. Compound bodies (zenith.c): Body.create's centre is Vector.div(sum, mass), a division, where the C multiplied by 1 / mass; Body.setPosition and setAngle add the delta to position and angle, where the C wrote the target. ngon's letters were a few ulps off at frame 0 from both.
7. Bodies.fromVertices: area is Vertices.area of the raw sorted vertices before centring (spawn.c fv_area), inertia of the centred vertices. The C took both from the world vertices.
8. spawn.bodyRect with a density option: Bodies.rectangle computes mass and inertia from that density directly; the C scaled the 0.001 result by a ratio. The rotors and the compound setDensity now use setMass by Matter's rule; the biohazard, underpass and genetic seeker densities go through mob_setDensity.

Checks: suite [539], 16 checks, three of them pinned to values taken from Matter 0.18 in the page (fromVertices of a scaled G1 path at (1401.3, -3666.7): area 41455.03125, inertia 1097384.7103010092; a 20-gon at (0.3, 0.7) at angle 0.3 scaled 0.99 twice: stored vertices, mass, inertia, axes; ngon's letter n compound centre and setPosition to (0.1, 25.731)). Suite total 5,524, 0 FAIL.

Mutation sweep: 17 mutants of the turn-423 code, 15 killed, 2 equivalent. Leaving density unchanged after Body.scale: density x area / area returns the same density in every case tried, and Matter's own value stays 0.001. Dropping the translate-back round trip after setInertia: (v - p) + p equals v for every vertex in the tested shapes and positions (the offsets are small next to the position), so the round trip changes nothing there. The mover velocity reads, the mover anglePrev and bodyRect density mutants are killed by suite checks; the transport, the vats slime loop and the rotor sites are covered only by the whole-level comparison.

## TURN 424

Probe state. The page starts dead (health 0), the C harness alive at health 1. Many first-frame differences in the sweep were this, not the levels. probeL.js now sets the same state on both sides.

Reads of `velocity` and `speed`. n-gon reads the `velocity` field, which after the solver is not `position - positionPrev`, and `speed`, which stays Body.update's value. The elevator touch step (elevator_moveOnTouch, floc_elevator_moveOnTouch), the interferometer elevator stop and drag, the body force pushes and the phonon block, and the bullet cap now read the field (mspeed_get / mspeed_angular for the speed). Every `player.speed` read (`v_mag(m.velocity)` before) in bullet.c, level.c, spawn.c, tech.c, player.c and tech_desc_gen.c is `mspeed_get(&m.sp, m.velocity)`. level.c:1110 stays, since n-gon reads `Vector.magnitude(player.velocity)` there. Not yet audited site by site: `this.speed` (about 50 reads), `mob[i].speed`, `bullet[i].speed`, `who.speed`.

Body.scale on mobs. mob_scale_body used `mass *= s*s`. It now runs Matter's steps through wshape_scaleMatter (shared with body_scaleMatter), so area, mass, density and inertia follow Matter. Other sites still on the ratio: spawn.c 5483, 11615, 12148; bullet.c 2237, 2817, 4164, 4278; simulation.c 900; player.c 3848, 4495; mob.c 525.

Research power-up. level.js calls `powerUps.addResearchToLevel()` at the end of turbine and reactor; the C had neither. JS shipwreck and unchartedCave have no call; the C had one (this was the extra body in both). cantilever's call moved to the last statement (it ran before the lift toggle).

Results of the per-level comparison (300 frames, tolerance 0, every non-static body): 34 levels exact after turn 423's work, plus buttonbutton, cantilever, shipwreck, unchartedCave and reactor now. Turbine matches in count and differs by 8 ulp in y on the research power-up at frame 125 (first contact; the same family as gravitron's 12-gon mob at frame 260). The sweep that listed the rest ran before the research fixes; about 35 levels still differ, among them stronghold, perplex, coliseum, biohazard, yingYang, fortress, commandeer, underpass, dojo, rings, deflect, tunnel, ruins and vents at frame 0 or 1 (alignment by id order breaks as soon as one body is missing or extra, so the first body listed is often not the cause), and highrise, office, gravitron, substructure, corridor, furnace, staircase, islands, arena, flappyGon, nailGun, shotGun, matterWave and missile later. labs hangs on both sides and is untested. None of these is diagnosed yet.

Checks: suite [539] gained seven checks: mob Body.scale 0.99 then 1.01 against Matter's numbers, the train reading the velocity field, the elevator touch step (velocity 2 becomes 1.4, posPrev follows), vats' slime loop, and the rotor (mass 100, inertia 5354166.666666668, anglePrev; density 0.0213 gives mass 213). Mutants killed: mob scale, train velocity read, both elevator reads, train anglePrev, vats read, rotor anglePrev. The rotor density mutant (`inertia *= density/0.001`) survives at 0.01 and 0.0213 and is equivalent there. There is no suite check for the research calls yet.

### TURN 424, part 2: the sweep rerun and its first causes

The sweep ran again on a binary built after the research fixes. Nothing else became exact: the same levels differ at the same frames. Two real bugs came out of triaging the count mismatches.

rings: the sixteen ring slabs were dynamic blocks. level.js mkrect makes them static (inertia Infinity, cat.map with its mask), so the C rings could be pushed and carried mass. Now static, and rotated by Body.setPosition and setAngle deltas. Frame 0 now has the same bodies on both sides; one mob beside a moving slab is still an ulp apart in x (1223.9815790076423 against ...425) after the first step, cause not found.

tunnel: the secret buttons paid out at frame 1 (six extra power-ups). The C read each button's isUp before the button's query ran; level.js queries first, then reads. The three buttons are now queried inside the custom closure in level.js order. Since the shaft's teleport also runs first in level.js, a player pressing the third button while a scoring mob lives is carried to x 2800 before the query, so the suite check sets emergencyActivated before pressing it. Tunnel now matches through frame 46; at frame 47 two blocks at (1350, -1100) and (300, -1100) differ by 5e-7 px and 2e-9 rad, cause not found.

Triage of the rest, by what the first difference looks like. Not diagnosed unless said:
- One ulp in a position or position impulse at frame 0 or 1: office (a 7-gon power-up), substructure, corridor, clock, crimsonTowers, vents, missile (angle 1e-21, noise), superNgonBros (ap), shotGun and gravitron (later frames), ruins (position impulse).
- Body missing or extra, shifts every later index: biohazard (JS has one extra at (0, 31.36) at frame 0), deflect (one extra in JS at frame 91), commandeer (list far apart, 146 against 198), dojo, fortress, coliseum (first bodies far apart, so a different creation order or a different set).
- Same set, small real difference at frame 0 or 1: stronghold (a block at x 2332.31 against 2332.5), house, perplex (x -199.89 against -200), furnace, yingYang (12 bodies off by 0.002), underpass (angle 6.22 against 0 on five bodies).
- Later drift: highrise from frame 23, arena 26, flappyGon 50, stereoMadness 62, matterWave 90, islands 108, nailGun 232, staircase 244.
- arena and commandeer had a page or harness error in one of the two runs and need a rerun.

### TURN 424, part 3: biohazard, deflect, and the `.speed` reads

biohazard: the extra JS body at frame 0 is a harness effect, not a bug. level.js's cage() spawns a throwaway mob at (0, 0), sets alive = false and leaves it in the world until the first mob sweep; the C drops it before the first snapshot. The probe compares frame 0 by index, so every later index shifted by one. `SKIP0=1 allst2.sh <level>` now skips a frame-0 count mismatch. With it, biohazard is bit-exact through frame 101 and differs by one ulp in a mob's angle at frame 102.

deflect: the sniper bullet's do() read `this.speed < 10` as |velocity|. It now reads the solver-stale speed. The bullet is still removed one frame earlier in the C (frame 91, the JS frame 92) after it stops at y -33.2; the cause is not found (suspect query_mob_touches_map or _body against Matter.Query.collides' velocity-widened bounds).

`.speed` reads switched to mspeed_get / mspeed_angular, each checked against its JS line: spawn.c (leaveBody timeout 4872, 4992, 5085, the five `speed < 0.01` mob loops, the 1497 band caps, sniperBullet 12854), mob.c (slow status 83, statusStun 115), level.c (the 7 / 10 / 1 / 2 caps at 30573, 28962, 16159, 16262; the rb collision 25495; the barrel 17939; the spear and sword damage), bullet.c (needle and nail speed gates, tail speed, agility caps, neutron slow, the phonon-block test, the five `target.speed` and `best.who.speed` reads). level.c:24952 and the player-speed read at level.c:1110 stay: n-gon reads Vector.magnitude(velocity) there. Suite unchanged at 5,531 and passing.

Found, not fixed: tech.isPhononBlock has four sites in bullet.js (isoWave360Solo :3232, soundBot :5382, orbitBot :6759 and :6859) and two in level.js. The C has one in bullet.c (the one at 5924) and one in level.c. The wave's body loop in the C (bullet.c about 5463) is also not n-gon's: it walks world.bodies[0..30), where n-gon walks body[] (30 at most) and skips isInvulnerable bodies, draws the vibrating outline every fifth cycle (which consumes Math.random calls), then applies the phonon block push. This needs a port of the three missing sites, with the random draws.


## TURN 425: frame-0 causes (stronghold, perplex, underpass, yingYang, house) and creation order (dojo, fortress, commandeer, coliseum)

Full-state comparison (every moving body, now including the player as id 0) at tolerance 0, 300 frames, random 0.99. First differing frame before, then after:

| level | before | after | cause |
|---|---|---|---|
| stronghold | 0 | exact to 300 | the door's consBB constraint to the circle above it was missing, so the door stood free |
| perplex | 1 | exact to 300 | level.custom's `rotor.rotate()` was never called |
| underpass | 0 | exact to 300 | sniper and laserEM lacked `Vertices.rotate(PI)` and `Body.rotate(random * 2 PI)` (one random draw each); restoreBoss lacked the vertex flip |
| yingYang | 1 | 66 (1-ulp contact rounding among the ghosters) | ghoster: no `searchTarget = map[floor(random * (map.length - 1))].position` (a draw), accelMag 0.0003 instead of 0.0002 + 0.0001 accelScale; then the player (see below) |
| house | 1 | 154 | rotor.rotate() never called; level.custom ran the compounds' gravity first and let the button and door fields act a frame before the latch set isClosing; mobs.spawn's alertRange2 (below) |
| dojo | 0 | 1 (player 1 ulp) | the true floor, slime, vanishes and zigzag were made before the mobs; the elevators after the three platforms |
| fortress | 0 | 1 (two bodies' positionImpulse 1 ulp) | the boss was made after the power-ups; shooterBoss / launcherBoss got their default radius and isSpawnBossPowerUp instead of level.js's (100, false) |
| commandeer | 0 | 141 (one angle, 1.5e-5) | shieldingBoss was made last; level.js makes it before the second ship |
| coliseum | 0 | exact to 300 | powerUps.spawn's `moving = true` default: the C passed false (also the row of 16 ammo at 4600, -30) |

Shared causes found on the way:

- `mobs.spawn`: `alertRange2 = Math.pow(radius * 3 + 550, 2)` (mob.js:1614). The C gave every mob 4,000,000 (a 2000 px alert radius instead of about 640 for a radius-30 mob), so one mob finding the player woke mobs three times farther away. alertNearByMobs also walks every mob[] entry, a dead one too (its locatePlayer draws a random); the C skipped dead ones.
- `mob.search()`: `searchTarget = player.position` is a live reference (the mob then follows the player); the C copied the position once. Both retarget branches can run in one frame (two draws); the C ran one. Map targets go through `map_jsPosition` (a mapRect's centre, any other piece's area centre).
- bomberBoss drew no random for its searchTarget either.
- Player ground state: n-gon sets `m.onGround` from Matter's collision events on the jump sensor (engine.js playerOnGroundCheck / playerOffGroundCheck). Start and Active run enter() for every pair unless the other body is a live mob and the player is not immune; enter() acts only while !onGround; any pair that ends takes the player off the ground. `Engine.clear` at a level change drops the pairs without collisionEnd, so the player keeps the last level's onGround (it falls into the next level under groundControl's 0.92 stopping friction). The C re-tested an overlap with map and blocks every frame and ignored mobs. m_physics_step now keeps the sensor's pair set (map pieces, body parts, mobs, by filter) and fires the three events; physics.c's world_clear drops it as Engine.clear does. `lastOnGroundCycle` is set on leaving, `hardLandCD = 0` there, and hardLandCD is a double (n-gon never rounds it; the C truncated it to a long). Not modelled: the pairs' order (m.standingOn), and the events run after the solver here, before it in Matter.
- level.door's openClose moves position and positionPrev by the delta (Body.setPosition); the C set positionPrev = position.

Still open from this list: dojo's player and fortress's two bodies are 1 ulp off at frame 1; commandeer frame 141; house frame 154; yingYang frame 66. The other C sites that pass `moving = false` to powerups_spawn were checked against level.js (all match); spawn.c, powerup.c and tech.c were not.

## TURN 426: hard stop, and office, corridor, clock, crimsonTowers, vents, missile, furnace

The owner set the stop rule: every level must match n-gon to frame 60 at its first real cause, 1-ulp drift ignored. `allst2.sh` takes `TOL=1e-6` (absolute, every compared field). Results at that tolerance, 300 frames, random 0.99, player included:

| level | at TOL 0 | at TOL 1e-6, after | cause |
|---|---|---|---|
| office | 0 (1 ulp) | exact to 300 | (ulp only) |
| crimsonTowers | 1 (1 ulp) | exact to 300 | (ulp only) |
| clock | 0 (1 ulp), 50 real | exact to 300 | fixed by the friction defaults below |
| vents | 0 | exact to 300 | the swinging door and its two constraints were made after the mobs; level.js makes them before |
| missile | 0 | exact to 300 | springer had no `friction = 0` (below) |
| furnace | 1 | exact to 300 | spawn.bodyVertex gave bodyRect's frictionAir 0.001; n-gon's bodyVertex passes no options, so Body.create's 0.01 (and friction 0.1, frictionStatic 0.5) apply |
| corridor | 21 | exact to 300 | the angled boosts' query ran before `movers[i].push()`, and in an earlier statement slot, so the last mover overwrote a launched block's x velocity; a driver field now runs the four boosts after the movers, in their slot |

Spawner constructor properties. Turn 411 changed the mob default to Matter's friction 0.1 / frictionStatic 0.5 (from 0 / 0); spawners that had relied on the old 0 never got n-gon's explicit `me.friction = 0`. A script compared every constructor-level `me.friction / frictionStatic / frictionAir / restitution` in spawn.js with the C spawner (and its Ex / _ex variant): 17 spawners lacked one or more and now have them, each line tagged with its spawn.js line: roundwormBoss and roundwormBoss4 (all four), sniperSpiderLeg and sliceSpiderLeg (frictionStatic), beamer, focuser, flutter, striker, dodger, shooter, launcherOne, launcher, launchPusher, grenadier (friction), sniper and mortar (friction, frictionStatic, frictionAir), freezer (friction, frictionStatic). The spider bosses set theirs in spiderBoss23_core; spiker is never called in n-gon. level.js's own mobs were spot-checked (yingYang's sniper, biohazard's boss, underpass's and dungeon's mobs): theirs are set.

Not audited yet: other level code that runs a device query relative to movers or boosts in a different order (corridor's was found by the comparison); Bodies.rectangle / polygon blocks built in level.js with no options that the C builds with bodyRect's defaults.

Assets for the owner's turn-426 decisions: the four URL images and the eight downpour sounds are in assets/ (fetched from raw.githubusercontent.com); planetesimals' source is in reference/planetesimals. The video's mp4 (cdn.glitch.me) is not reachable from this workspace.

## TURN 427: the full sweep at TOL 1e-6, and what it found

Sweep: every level, 300 frames, constant random 0.99, TOL 1e-6 (tools/levelcmp/allst2.sh). First pass 69 of 88 exact; after the fixes below, 73 of 87 at a constant random, plus labs, final and tlinat on the new seeded sequence (`allst2.sh level 300 s427`).

Fixed:
- **Dead mobs left the engine a frame early.** n-gon's `death()` only sets `alive = false`; the body stays in `engine.world` (integrated, colliding) until the next `mob.loop` calls `replace(i)`. The C's detector (matter.c), integrator (physics.c `mobs_physics`) and the three mob loops in engine.c skipped `!alive`; they now skip `removed`. The comparison dump does the same. deflect (its first sniper bullet landing, frame 91), stereoMadness and yingYang now match through 300.
- **initial: the instructions power-up** is `requestAnimationFrame` in level.js:3936; the C used `setTimeout(1000 / 60)`, one frame early.
- **Unsequenced random draws.** C leaves the order of function arguments, operator operands and initializer elements unspecified; JS goes left to right. `vec2((rnd() - 0.5) * 15, rnd() * -9 - 3)` (every moving power-up) drew y first under GCC. A constant random cannot see this. `tools/rnd_order_scan.py` found 146 sites in eight files; all now draw into `const double` temporaries in JS order (scanner: 0). Its ceiling: direct draws only, not a call in an argument list that draws inside.
- **V8's sort changed.** Chrome 153 sorts 15 or fewer elements by binary insertion from index 1, with no run detection; 16 and up keep TimSort's run (checked on 1,860 random cases of 2 to 63 elements). The C copied the older V8 that Node 22 still runs. `level_v8SortRandom` and spawn.c's `final_v8_sort_random` follow Chrome now; the suite's 200 sort vectors, the tlinat maze checksum (351 rects, 2,773 draws) and the FinalMode orders were regenerated in Chrome. Ceiling: 64 elements and up would merge runs (PowerSort now); no sort in the port is that long.
- The pair pool's overflow (3,072) is no longer silent.

Harness: a seeded mode (mulberry32 on both sides, reseeded just before the level function). labs cannot run at a constant random (its room shuffle never changes, so the re-shuffle loops forever, in n-gon too), and final's pacifist run puts all 250 starters on one point (about 31,000 pairs). Seeded: final and tlinat exact through 300; labs exact at frame 0 and differs at frame 1 (a body moved by a random offset: a draw-order difference inside the first frame).

Still differing at a constant random (first frame): subway 0, substructure 20, arena 26 (these three miss the frame-60 bar); tunnel 66, flappyGon 79, islands 108, rings 108, staircase 108, commandeer 141, ruins 141, biohazard 200, nailGun 243, shotGun 251.

## TURN 428: subway, substructure and arena first causes; labs on the seeded sequence

- **subway (frame 0):** `level.doorMap` builds its piece with `{ friction: 1, frictionStatic: 1 }`; the C's map_rect kept frictionStatic 0.5. A block resting against a gate went kinetic in the C (friction threshold 0.125 against n-gon's 0.25), and its velocity came out different while its position matched. The same audit found `level.mover`'s piece: n-gon passes `frictionStatic: 0`, and setStatic only sets friction. Both fixed; subway exact through 300.
- **substructure (frame 0, 8e-13, past 1e-6 at frame 20):** an ammo power-up spawns inside the centre circle (`Bodies.polygon(2800, 200, 20, 100)` in map[]) and is pushed out. The pair's normal differed in the 14th digit: Matter computes `body.axes` in Body.setVertices from the path as given, before it centres and moves the vertices; the C took the axes from the world vertices. Map pieces now keep those axes (`world.mapAxes`, set by spawn.mapVertex and the new `map_bodiesPolygon`; `matter_sat_nob` uses them for any map piece it is given, so the engine and every Query.collides caller follow). Four builders also carried Node-rounded tables for `Bodies.polygon` circles (stronghold, house twice, office); they are built from Matter's own steps now. substructure exact through 300 at TOL 0.
- **arena (frame 26):** genisis' groundControl was missing "come to a stop if fast": `if (genisis.speed > 4)` scales the velocity by 0.89 (0.65 crouched), with Matter's stale body.speed. Added; arena exact through 300.
- **labs, seeded (frame 1):** the draw logs agree through the build (108 draws); then each frame n-gon draws 18 more (the loot room's electricity, its line width, the lasers' dash lengths) that the C took from its own cosmetic stream (turn 323, extended turn 398). n-gon's drawing code calls Math.random, so those calls shift every later gameplay roll. `cosmetic_rnd` is Math.random again; every call is in shared game code, none in a renderer, so PC and 3DS draw the same. labs, final and tlinat on the seeded sequence are exact through 300.
- Harness: `clog2` (contact intermediates) never advanced its step counter and read `S` inside the minified solveVelocity, where `S` is a local; use `window.S.built` and the first entries after the build.
- **Correction to TURN 427.** `allst2.sh` printed "all equal through None" when the page returned no frames, and the summaries counted that as a match. Turn 427's second sweep had about 19 such empty pages, so its 73 was too high, and its claim that stereoMadness and yingYang were fixed was wrong (deflect's was right). The script now prints `NO DATA`. Empty pages come from two browser runs at once; rerun them one at a time.
- **Sweep after these fixes** (constant random 0.99, TOL 1e-6, 300 frames, empty pages rerun one at a time): 74 of 87 exact through 300. First differing frame for the rest: stereoMadness 62, tunnel 66, flappyGon 79, yingYang 88, islands 108, rings 108, staircase 108, commandeer 141, ruins 141, biohazard 200, nailGun 243, shotGun 251, and final 0 (its 250 coincident starters; it cannot run at a constant random). On the seeded sequence labs, final and tlinat are exact through 300. Every level now reaches frame 60: the owner's hard stop is met.

## TURN 429: the 7-key cheat on the 3DS

The owner's "7-key mode-toggle cheat sequence" is player.js:5466, the molecular assembler's `v > v < ^ ^ v` (cycles simulation.molecularMode: spores, missiles, ice IX, drones). Turns 328-329 had already ported it and the nine other fields' sequences (every SDL keydown reaches `m_fieldEvent`, main.c), with tests in [443]-[444]. So the PC side was done; the checklist line was stale. What a 3DS lacks is a keyboard.

Added: a button on the bottom screen in play, showing the current field's sequence as `v > v < ^ ^ v`. A tap calls `m_fieldComboType()`, which feeds the keys through `m_fieldEvent` one at a time (the key log and pilot wave's per-keydown size rolls behave as for real keys). It covers fields 1-10; field 0 (field emitter) has no sequence. Sequences that need a held input in n-gon (negative mass and wormhole need the field held, diamagnetism needs down held) still need it: hold L, then tap. The tap in the button's rect does not aim. Rect: `COMBO_X/Y/W/H` in render.h (canvas 60,410,280x50); render_3ds.c sets `PlatformEvents.combo` on a touch-down inside it; the 3DS preview (NGON_SCREEN=3ds) hit-tests a mouse click in main.c.

Checks: suite [444] gained three (field 4 cycles molecularMode 3 to 0 to 1; field 1, 7 and 6 effects; field 0 has none, field 10's is `^ ^ v v`). 5,553 pass; PC build, 3DS compile check ok; preview screenshot of the button read. Not run on hardware. The in-game console log still draws over the preview's bottom screen (the button now draws after it).

## TURN 430: dungeon's laserMine and its frame loss

dungeon's restoreBoss copies the player's gun; with gun 10 it drops a laserMine every 100 cycles while it sees the player (level.js:26766). The mine's do() (level.js:26905) calls `ctx.strokeStyle = randomColor({ hue: "#FF00FF" })`, and n-gon defines no randomColor. Measured in headless Chrome (a probe that calls the boss's own `laserMine` next to the player):

- A ReferenceError every frame the mine is alive, timeLimit included: 189 errors for timeLeft 188. index.js's error listener prints each one: `ERROR: Uncaught ReferenceError: randomColor is not defined <u>.../js/level.js:26919</u>`.
- mobs.loop runs from the newest mob down, so mobs newer than the mine run, the mine runs timeLimit, its spin and its lasers, then throws. Older mobs, the boss among them, do not run (the boss's do() counter stayed 0 for 188 frames). The boss cannot drop a second mine while one lives.
- The rest of simulation.normalLoop is skipped: m.draw, m.hold, customTopLayer, the map path, b.fire, the bullets, drawCircle, the ephemera, ctx.restore() and the cursor. cycle() requests the next frame first, so the game goes on.
- ctx.restore() is skipped, so the camera's ctx.save() stays on the stack and its transform becomes the base of the next frame: per thrown frame the canvas transform gains the camera (scale zoom / edgeZoomOutSmooth, about 0.31 here). ctx.getTransform() matched `a' = a s, e' = e + a (s transX + width2 (1 - s))` within 1e-4 px over 200 frames. It reaches 1e-6 within about 12 frames. After the mine dies the frames run normally under that base, so nothing in world coordinates shows, and clearRect under it clears almost nothing: the canvas keeps its last picture. Only setTransform draws (dungeon's slanted boss bar) and the DOM HUD still show. level.start()'s setupCanvas (`canvas.width = ...`) resets the context at the next level.

Ported:
- `rb_laserMine_do` (dungeon) sets `engine_threw` and prints the console line. `mobs_loop` returns when a do() threw; `simulation_normalLoop` returns right after mobs.loop; `simulation_timeSkip` / `timePlayerSkip` return there too (isTimeSkipping stays true: no finally).
- The canvas base: `sim_leak` (x' = a x + e, y' = a y + f, inside the vertical flip) gains the thrown frame's camera (with any translate level.custom made); `sim_frameLeak` is the base a cycle began under. `level_start` resets it where setupCanvas runs. The renderer applies it (`rd_set_leak`: flip x leak x camera) to world draws and the cursor; setTransform draws (`dqScreen`) ignore it. The wipe under a base clears or fills only the rectangle the base maps (0, 0, width, height) to (`rd_begin_rect` / `rd_wipe_rect`; the canvas keeps its pixels elsewhere, as on PC since turn 351 and on the 3DS canvas). A thrown frame draws up to mobs.loop's queue. Below a scale of 1e-6 only setTransform draws are drawn.
- Found on the way: dungeon's and underpass's customTopLayer (the dong's gravity and setAngularVelocity, door.isClosing, door.openClose) ran in level.custom. It mattered as soon as a frame threw (the dong was one frame of gravity off). It runs in the top layer now (`underpass_top`), with the door's openClose called from it before door.draw.

Checks: `MINE=T allst2.sh dungeon 300` (probeL.js `&mine=T` / the C probe's `MINE`) puts the mine before step T on both sides. dungeon is exact with n-gon through 300 with a mine at 5, 20 and 100 at random 0.99, and at 20 on seeds 7 and 430; dungeon, underpass, vats, ace, arena and perplex without one. Suite [543] (10 checks). 9 mutants (the loop stop, the frame stop, the time-skip stop, the throw, the base formula and its compounding, the frame base, the level reset, the top-layer move), all killed. Screenshots: `NGON_AUTOPLAY_MINE=<frame>` with NGON_AUTOPLAY_LEVEL=dungeon writes mine_-01 / 001 / 003 / 260.bmp; they show what Chrome shows (the map gone, the canvas frozen, the boss bar and the error lines).

Not modelled: other canvas state the skipped restore leaves (clip, lineWidth, globalAlpha; nothing dungeon sets before the throw matters). On the 3DS the renderer centres the camera on its 400 x 480 canvas, not n-gon's 400 x 240, so the base's fixed point there is approximate; the collapse still happens. Promise.then draws after a thrown frame are drawn under the camera as before.

## TURN 431: testing mode

index.js's T key sets `simulation.testing` and swaps `simulation.loop` to testingLoop. testingLoop runs the engine, the player, level.custom, m.draw / m.hold, customTopLayer, then draw.wireFrame, draw.cons, draw.testing, drawCircle, the ephemera, constructCycle and testingOutput. It never calls mobs.loop, powerUps.do, b.fire or the bullet loop, so mobs and bullets freeze (the engine still moves them by velocity) and power-ups do not draw or get picked up.

Ported: `simulation_loop` (picks the loop), `simulation_testingLoop`, `simulation_testingKey` (the T guard: alive, loreCount above 0, not paused, not experiment selection, difficulty 5 or lower; the gun digits are off while testing; every testing key keyed on `event.key`, lower-cased, X only upper-case), the help table, `tech_setCheating`, the HUD-hide flags for L (cleared by build_unPauseGrid and startGame), and the warp menu (`powerups_warp_effect` / `_load` / `_exit`, `level_warpCount` / `_warpName` / `_warpSet`). Found on the way: `startGame` did not reset isCheating or testing; both are cleared now.

3DS: `PlatformEvents.test`, `.tk`, `.keyc[]` carry the bar tap, a keypad key and the typed characters. The bottom screen shows a TESTING bar (TEST_* in render.h) and, while testing, a 3 x 8 keypad (TPAD_*, keys in TPAD_KEYS order of the help table). Neither touches the aim.

Checks: suite [544], 23 checks (T guards: lore, pause, difficulty 6; cheating flag; mobs and power-ups frozen in testingLoop; keys 1, f, h, H, r, -, 7; gun digits blocked then allowed; startGame reset; warp lists, effect and cancel). 5,586 pass. The 3DS compile check is ok.

Not verified: a screenshot comparison of the testing draw against Chrome, and anything on 3DS hardware. Console font: Chrome measures #text-log at 15.6 px, the port draws 19.2 (open since turn 431).

## TURN 432: construction mode, sound, the sweep past frame 60

**stereoMadness, frame 62.** A mob lands on the player's head. The pair's normal, depth and first pass match; from the second velocity pass the C carried 0.004 of tangent impulse where n-gon had 1e-16. In pass 1 the C applied the impact impulse at two points (the head's vertex 1 at x -6.556 and the mob's vertex 1 at x 0), and the off-centre one spun the mob. This Matter's Pair.update keys a support `support.body === parentA ? index : parentA.vertices.length + index`; parentA is the player compound and a support's body is a part, never parentA, so both vertices key the same and share one contact. A Matter contact keeps the vertex it was made from for the pair's life, and activeContacts can hold it twice: warm start and both solves then work on it twice. The C (a) keyed the player as a simple body in pair_from_mtv (player vs mob) and (b) gave every support its own contact at the current vertex. Fixed: the player is a compound there; the contact table keeps each key's first vertex (owner and index); active contacts with one key alias the first (`MContact.alias`) in preSolveVelocity and solveVelocity. stereoMadness is exact through 300. Suite [547].

**staircase 108, rings 108.** A flutter's facing-away nudge (`torque += 0.0002 * inertia * Math.random()`, 0.055 rad at random 0.99) fired in the C only: m.pos.y was 21 px apart. The probe page's empty first level leaves the player standing (yOffGoal 49, yOff easing to it); the C probe starts from m.spawn's 70, as the game's first level does. Harness, not game: probeL.js sets `m.yOff = m.yOffGoal = 70; m.crouch = false` before the build. staircase now parts at 227, rings at 206, both by 1e-6 px on the player. New probe hook: `&snapat=T` / `SNAPAT=T` prints m.pos, the player's crouch state and every mob's AI state before step T.

**Sweep** (TOL 1e-6, 300 frames, constant random 0.99, 91 builders; template, labs, final, door, null not run): 80 exact. No level exact before turn 432 regressed. Differing: tunnel 66, flappyGon 79, islands 108, yingYang 139 (was 88), commandeer 141, ruins 141, biohazard 200, rings 206, staircase 227, nailGun 243, shotGun 251.

**Construction mode.** See DONE_CHECKLIST turn 432. Screenshot (NGON_CONSTRUCT=1 NGON_AUTOPLAY_CONSTRUCT=1 NGON_AUTOPLAY=100 NGON_AUTOPLAY_SHOT=90): the wireframe level, the new map piece, the block, the held drag rectangle and the #construct box draw. Not compared with Chrome.

**Sound.** The mixer was run on SDL's audio thread through the `disk` driver during a downpour autoplay: chemicalLove's 3 s at about 0.55 of full scale, then the rain at 0.125, a thunder near 6 s. Not listened to; no 3DS run.

## TURN 433: the divergences past frame 60

Sweep (TOL 1e-6, 300 frames, constant random 0.99): 87 of 91 exact; yingYang matches until both players die at frame 190. Differing: biohazard 200, rings 206, staircase 227, shotGun 251.

- **tunnel 66.** Two heal power-ups spawned on one spot bounce off each other at step 65; at 66 n-gon's hazard (2300, -3090) lifts the lower one and the C's does not, until 67. Query.region reads body.bounds, which Matter builds in Body.update with the integration velocity (+3.5, falling); the solver's bounce (to +0.07) never rebuilds them. The C widened by the current velocity. Fixed for every body kind (`mspeed_boundsVel`). tunnel then parted at 141.
- **tunnel / commandeer / ruins 141.** shieldingBoss's do() shields its neighbours from inside mobs.loop. spawn.shield ends with mob.unshift(me): the array shifts up one per shield while mobs.loop walks it down by index, so each new shield runs once that frame (its torqueMag: the 1.525e-5 turn) and as many mobs below the boss are skipped. The C's loop ran a list fixed at the start. tunnel and commandeer exact, ruins to 225, then exact after the onGround change.
- **flappyGon 79.** A power-up's buoyancy 7.5e-4 off: the slime's top one rise (0.15) higher in the C. customTopLayer rises and queries; the C's hazard ran as its own field before the rise. Exact.
- **islands 108.** mineBoss does `me.inertia = Infinity` after setDensity: inverseInertia stays 1 / its inertia, so the bounce off the floor (two contacts, one 12 px off centre) turns it in n-gon. Exact.
- **yingYang 139.** n-gon's groundControl (stoppingFriction 0.92) ran at frame 138 and the C's did not: the C took the player off the ground by its own sensor-rectangle test while Matter's jump-sensor pair stayed active. onGround now comes from engine.pairs; a new pair is checked with the immune state before collisionChecks (collisionStart's listener order), a continuing one after. Exact until the player dies at 190 on both sides. nailGun and ruins became exact with it.
- **rings 206 / staircase 227.** The player's position drifts by 2e-8 from frame 175 (rings): a setVelocity after step 174 scales a velocity field that differs by 5e-8 relative. The player's pairs at 174 match. Not found; ring_rot now moves the stored vertices in Matter's order (setAngle about the old position, then setPosition), which changed nothing measurable.

## TURN 434: the tech effects against their own JS, and the last four levels

**Tech audit.** tools-free pass, scripted in /tmp (not kept): every tech's `effect()` and `remove()` body taken from tech.js (544 entries at 8 spaces, matched by index to the C table, `t###_`), and compared with the C bodies three ways: fields written (`tech.x =`, `m.x +=`, ...), numeric literals, and called names (the last segment, case-folded). 123 flagged entries were read by hand. Port bugs found and fixed:
- 12 techs never spent their research while their remove() refunded it (free research on every remove): salvo 2, cargo 2, microstates 3, tessellation 2, polonium-210 2, shaped charge 2, zero point energy 2, dielectric 2, plasma jet 1, holographic principle 2, invariant 1, affine connection 2.
- anthropic principle's `setTimeout(changeRerolls(0), 1000)` and perturbation theory's `changeRerolls(0)`: dropped. (In n-gon the latter cannot eject the tech it belongs to: giveTech counts it after effect(). The next research change above 1 does.)
- filament carried chitin's body (`tech.isChitin = true`): the pick turned on chitin's flag and grew nothing. tech.wire (class Wire) is ported: the verlet chain behind the player, power ups grow it (two with world line), a mob crossing a segment (Query.ray(mob)[0], array order) cuts it, the fade or time-stop ephemera of the cut tail, chitin's worms and mob-death growth, mycelium's spores and slow growth, fiber optics' laser (b.laser with "#f00" and isPlayer false: b_laserEx), 1% duplication and fiber optics' 1.01x damage per segment, level.start's wrap, the vertical flip and translatePlayerAndCamera's reset. chitin / mycelium / fiber optics / world line call setPhysics.
- Majorana fermion was an empty stub (turn 126 removed abelian group's copied body): ported (down key: 90 cycles immune, 230-cycle cooldown, the ellipse).
- aperture's icon ephemera; frame-dragging's fieldHarmReduction 0.66; Bells theorem's fieldFire; orbital-bot upgrade's remove (the ring back to 190 + 100, under its count guard); railgun's remove (ammoPack / 3, ammo ceil / 6); Penrose process's circleFlare.
- player.restitution (bounce 0.9, ship 0.2) and player.friction (negative friction -0.4) reach the engine: the player's MView had both as constants.
- Stale notes removed: spherical harmonics' harmonicShield (player.c picks it by tech.harmonics since turn 319), band gap's boost.damage (powerup.js leaves it null; 1.25 is right).
Not ported, found again: palantír, motion sickness, mouth, all-stars, true colors, encryption and the page-effect techs (section 3), eigenstate's listener, working mass's expand chain, tinker.

**biohazard 200.** A block resting on map piece 20 of a mirrored level. Mirroring negates x, so every map piece winds the other way, and Matter's Vertices.contains (which assumes its own order) finds no vertex inside: the pair falls back to A's vertex (5700, -110). The C's contains followed each polygon's winding and found the block's vertex 3 inside. mt_contains is now Matter's test as written. Exact through 300.

**shotGun 251.** A hopper landing 1e-13 off at step 96. Its spawner does Body.rotate(me, rnd * PI): Matter turns Body.create's vertices (position + path) about the position. The C's first vertex store came after that angle write and built pos + R(angle) local, ulps off. The first store (and mob_world_poly before it) now builds at angle 0 and turns by the angle. Bit-exact through 300.

**staircase 227 / rings 206.** m.pos.y = playerBody.position.y - m.yOff; the C used player.position.y + 24.7141 (49 - 24.2859), n-gon's offset to 4 decimals (24.71407678244972): m.pos sat 2.3e-5 low. A flutter's wing push (normalise(m.pos - position) x 0.75) at step 202 came out 1.4e-8 off. The C now keeps playerBody.position as Matter does (moved with the compound by Body.update's velocity and the position impulses; `m_torsoPos`). setupCamera had player.position too. rings also needed mob_rotateVerticesPi on the stored vertices (Vertices.rotate(me.vertices, PI, position): flutter, the laser bosses), and a vertex written in place (pulsar's vertices[1]) goes to the stored vertices without touching the axes (mob_setVertexWorld). staircase and rings exact through 300 at TOL 1e-6 (rings first parts by an ulp at frame 89).

Checks: [549] (16, the tech fixes), [550] (3), [526]'s counterclockwise case now expects Matter's single support, [251]'s documented list swaps railgun (its remove does undo the pack) for frame-dragging (n-gon resets the reduction only in field 6). 5,670 pass.

**Sweep** (TOL 1e-6, 300 frames, constant random 0.99; labs, final and tlinat seeded): 94 of 94 builders match. yingYang ends at 191 on both sides (the players die). Nothing exact before regressed.

## TURN 435

Rule 30 / rule 90 (tr_* in tech.c): 46 cells, one text row per frame of a 300 ms loop that runs only while paused or choosing; Wolfram bits 30 / 90; a research power-up (powerups_spawn at m.pos plus a 100 px random square) on every 10th row while fewer than 12 have spawned; sound_portamento(300, 600, 100, 0.03).

Fabrication's re-roll loop and five requestAnimationFrame tails (null hypothesis, martingale, arms trade, externality, ectomy) now run through the rAF queue. 162 "not translated" notes: 135 deleted after reading each against its JS, 27 reworded NOT PORTED (page effect).

URL images: src/image.c decodes PNG itself (bit-exact against PIL for the three images); src/images_gen.c holds the bytes. yingYang's ctx.drawImage runs at its own draw slot; the underpass seal draws after the first load, as a cached Image does in Chrome. Console `<img>` boxes draw through image_consoleBox.

Comparison after the image hooks (TOL 1e-6, 300 frames): yingYang equal through 191 (both players die), underpass equal through 300. Suite 5,689.

## TURN 436

Page-effect techs. Ported: palantír (m.look: mouse angle, camera led 2x the mouse offset, smoothed by lookSmoothing), motion sickness (scale 1.2, trans set to its goal), true colors (the six colours [research, heal, ammo, ammo, field, gun] shuffled with V8's sort, then research, heal, ammo, field, tech, gun take [0..5]; power-ups already out follow), prism (m.color = hsl(0,100,50), hue++ and setFillColors every 10 ms of wall time via td_frame), grayscale (an empty stub in the C until now), blur, hue-rotate, brightness. The four filters share one value, sim_pageFilterKind / sim_pageFilterVal (document.documentElement.style.filter is one string: the last writer wins; blur writes every 180th cycle, hue and brightness every cycle). main.c's present_page runs rd_page_filter over the finished frame (HUD included) before rd_present. Screenshots (yingYang, NGON_AUTOPLAY_TECH): grayscale gives r = g = b pixels, hue-rotate shifts the page's blues to green, blur softens the HUD text as well.

Not ported: pitch, umbra, lighter, pop-ups, performance (reasons in DONE_CHECKLIST.md, section 3).
Suite 5,703.

## TURN 437

pitch: `setInterval(() => { if (!simulation.paused) ctx.rotate(0.001 * Math.sin(simulation.cycle * 0.01)) }, 16)`. The interval fires between animation frames, when the context sits at its base (the frame's save / restore are balanced), so each call turns the base about the canvas origin, and the turns add up until level.start()'s setupCanvas (canvas.width = ...) resets the context. Ported as simulation_canvasRotate on sim_leak (now a full 2D matrix), driven by td_frame's wall clock (16 ms, in order, bounded catch-up after a stall). The renderer's base (rd_set_leak) takes the six terms: rc_to_screen, camScale (sqrt |det|), world text (+ atan2(b, a)), the cursor and the wipe. A turned base's clearRect is a rotated rectangle: the corners it misses keep the last frame. The cursor now goes through the base and then the vertical flip (n-gon's order); the old code flipped first, which only differed on a flipped level with a laserMine leak. Screenshot (office, NGON_AUTOPLAY_TECH=pitch, frame 900): the level turned about 15 degrees about the top-left corner. Suite [556], 5,711 checks.

## TURN 438

umbra (`ctx.shadowColor = '#06f'; ctx.shadowBlur = 25`) and lighter (`ctx.globalCompositeOperation = "lighter"`) are picked while choosing, outside a frame, so they are the context's base state: every frame's save() copies it and restore() returns to it. They end at level.start()'s setupCanvas (assigning canvas.width resets every context property) and at startGame (simulation.js:835 writes both back). Inside a frame: the explicit `ctx.shadowBlur = 0` writes (level.js 15354, 16340, 16603, 17327, 17515) end umbra for that frame; the 16 "source-over" writes all follow a difference, exclusion, saturation, destination-in or lighter fill and end lighter for that frame. The renderer models both at the level of its draw phases. Screenshots (office, frame 250/300): umbra glows blue round the map, blocks, door and player; lighter brightens what overlaps on the transparent canvas and leaves the page colour behind it; both together turn the map blue (the shadow is added under it). Map pieces under lighter: one nonzero path (the per-piece fills had added the corner overlaps twice).

## TURN 439

umbra's cost. No GPU in this workspace (llvmpipe under xvfb), and the owner's PC could not be reached (the folder request was refused), so the timing build is handed over: ngon_profile_win64.zip, ngon.exe cross-compiled with mingw-w64 and SDL 2.30.9 (imports SDL2.dll, KERNEL32, msvcrt only), and run_profile.bat, which runs office for 1000 autoplay frames plain, with umbra and with umbra + lighter under NGON_PROFILE=1 and writes profile_results.txt. The shadow pass now works on the drawn area only: rb_tris, rb_image, rb_fill_rects, rb_glyph(8), rd_ui_rect / line / orb record a screen box while a mask is open; rd_shadow_begin clears only what the last mask drew; rd_shadow_end pads the box by 3 sigma, shrinks only that rect twice on the GPU, reads back a quarter of it, blurs and scales it back to the same rect; nothing drawn, no pass. The full-resolution path (blur under 24: tunnel, temple, the sword) reads back only the box too. Software GL, office, umbra: 86 ms a frame before, 43 after (plain 11).

## TURN 440

The real-GPU timing is still missing: profile_results.txt was not pasted, and no folder of the owner's PC is connected. Done meanwhile, with no change to the picture: the quarter shadow pass reuses one readback buffer, two blur buffers and one streaming texture (sized for the whole screen at a quarter) instead of allocating a surface, two float arrays and a texture per pass. Software GL, office, umbra, steady window: 32 ms a frame (44 at turn 439, 86 with the whole-screen pass). ngon_profile_win64.zip rebuilt with it.

## TURN 441

umbra's GPU timing: skipped by the owner. mouth, all-stars, aerodynamics and encryption ported (DONE_CHECKLIST.md, section 3). encryption is gameplay: every pick draws one Math.random per UTF-16 unit after the first of each of the 544 names (6,277), and the shuffled names break every lookup by name for the rest of the page's life, in n-gon and in the port alike. Suite [558], 5,728 checks.

## TURN 442

Eigenstate's keydown listener: `m_eigenKeyListener(code, repeat)` takes every window keydown from main.c (`PlatformEvents.keyRepeat` is new), runs only while the skin's listener is added (`m.eigen.isListening`, cleared by the tech's remove when count > 0), and compares event.code strings, so any other key breaks the three. The C read edges of five input flags each frame, which let a held field or a gun key through and missed n-gon's "any key" reset. The swap now pushes n-gon's streak ephemera. Drawing was already in skin_eigenstateDrawAll.

Molecular assembler rewritten 1:1 (player.js:5486). The old C was a guess: it printed on fire, mode 0 was a flea, mode 2 three spores, mode 3 missing, missiles at size 0. `m_printBlock` and the printer's growth (`body_setVerticesWorld`: Matter.Body.setVertices on world vertices, position unchanged, density kept) are shared with pilot wave's printer branch, which the C had dropped.

isPhononBlock: isoWave360Solo, soundBot's waves, the wave gun's 360 and directional loops. The summary's "orbitBot" sites at :6759 and :6859 are the wave gun (b.guns "wave"), not orbitBot. The two level.js sites (dungeon :26466, underpass :29575) share rb_doLongitudinal, already ported. Behaviour fixes found reading the loops: isoWave360Solo damaged on even cycles; the directional wave grew at 0.9 x waveBeamSpeed instead of 1.8; soundBot and the directional gun hit mobs by a circle test, now `matter_rayHitsPoly` (Query.ray, width 50); body loops now walk body[] in order. The vibe outlines use cosmetic_rnd (the level.c precedent), so the shared Math.random stream differs from n-gon by the draw count, as everywhere else in this port.

Two older checks depended on the shared rand() stream position: clock's gear search now looks from the end, buttonbutton seeds srand(402). Suite 5,751, 0 FAIL. 3DS compile check ok. No screenshots this turn (the autoplay aids hold the field, and the assembler prints only with it released).


TURN 443
Screenshot aid only, no game code changed: NGON_AUTOPLAY_RELEASE=1 releases the field button from frame 61 (the assembler prints only with it released), NGON_AUTOPLAY_MODE=<0-3> sets simulation.molecularMode at frame 60. field4_printing.png: NGON_AUTOPLAY=400 NGON_AUTOPLAY_FIELD=4 NGON_AUTOPLAY_RELEASE=1 NGON_AUTOPLAY_MODE=0 (left, spores) and =3 (right, drone) NGON_AUTOPLAY_SHOT=140. Spores and the drone print, one frame each. Not checked against n-gon pixel for pixel: the printed objects are a few pixels. Suite not rerun (main.c autoplay only); 3DS check below.

TURN 444: entanglement (player.js:3935) against the JS, line by line.
- The throw condition, endCheck (no return: the frame runs on), the target search (Query.ray(map) clear, alive, !isBadTarget, !isInvulnerable, nearest to position + 50 x velocity, mob[]'s order), the 300 count, the burst (5 cycles, 8 waves a frame along 6 x velocity), the 6 waves within 500, THRUST, the counter-gravity force and the setVelocity damping were right.
- Wrong, fixed: (1) the comet drawing (ctx.save, translate, velocitySmooth, rotate, arc(-PI/2..PI/2) and the two bezierCurveTo, fill #888888a5) was missing: only velocitySmooth was kept. (2) THRUST and the damping read |velocity|; n-gon reads m.eigen.block.speed, Body.update's (mspeed_get). (3) this.target is an object: a dead mob's slot reused by a new spawn made the C home on the new mob, and after clearMap (`mob = []`; mobs_reset memsets the slots, so generations restart at 1 and the old check matched) on the new level's mob in the same slot. n-gon keeps the old object: alive (clearMap) or dead, frozen. Now a snapshot pool (entT, 32 round-robin) refreshed while the slot still holds that mob (mobs_resetEpoch + generation). (4) Query.collides(block, [target]) now uses the stored axes (poly_collide_ax). (5) entangle_blockOk stopped on a removed block; n-gon's m.eigen.block is never null.
- m.eigen.block across clearMap: removeAll(body) leaves the reference on the old object; reset() replaces it only while the other state is alive. With the other state dead the old block stays for the run: draw()'s 900-range count and a running entanglement read it. world_clear now copies it (eigenGhost, EIGEN_GHOST = -2) before the memset. In a level, body_isReferenced keeps a removed eigen block's slot.
- Not changed: Query.ray(map, a, b) is the C's segment-crossing test everywhere (a ray wholly inside a map piece is missed); one shared helper, its own item if it matters.
- Suite [560] (6 checks): 5,757, 0 FAIL. Mutants: speed, epoch, ghost, comet colour, generation, alive-stop: 6 of 6 killed. 3DS check ok.

TURN 445: soundBot's waves (bullet.js:5238) against the JS.
- Structure: n-gon keeps `waves: []` on each bot and updates them at the end of that bot's do(), `if (!m.isTimeDilated)`, with its own beginPath / stroke. The C had one 64-wave pool run by b_bulletDo before any bullet's do(), so waves moved before their bot fired that frame, all bots' waves interleaved in one path, and a 65th wave was dropped. Now soundbot_waves(self) runs last in soundbot_do, walking the bot's own waves (one array, tagged by bot id, push order) from the newest down; b_bulletDo only drops waves of removed bots. Cap 2048 (ponytail; n-gon has none), with the pool overflow warning.
- Fixed with it: dmg `(tech.isUpgraded ? 9 : 1.5)` reads tech.isUpgraded, which nothing in this n-gon sets, so 1.5 always (the C used the bot's isUpgraded: 9 with the upgrade). halfArc reads tech.isSoundBotUpgrade at addWave, not the bot's spawn value. Query.ray(mob, v1, v2, 50) returns every body in mob[] (a dead mob before replace() too: force, slow-down, vibes, locatePlayer, damage call); hits are collected first, then processed, as the JS array. The resonance's closest-mob search and the bot's target scan have no alive test. `end` (1200 sqrt(bulletsLastLonger)) is read each frame. The mob slow-down is Body.setVelocity (positionPrev moved too).
- Unchanged: the target scan's Query.ray(map) is the C's segment test, as everywhere.
- Suite [561] (6 checks): 5,763, 0 FAIL. Mutants (own-wave filter, time-dilation skip, dmg 9, alive skip): 4 of 4 killed. 3DS check ok.

## TURN 446: cosmogonic_myth.remove, NFT.remove
- tech.js:14504 and 14692: both `remove() { }`, empty. The C stubs match; nothing to port. Added source-line comments in src/tech.c. No behaviour change, suite unchanged (5,763).

## TURN 447: startGame leftovers
- simulation.js:845-911 against simulation_startGame: m.resetSkin() was not called (the C's m_spawn clears m, so it now runs right after it, still before tech_resetAllTech: coyoteCycles = 5 + 120 x the OLD run's tech.isCoyote, as n-gon); m.definePlayerMass() missing (added after m.alive = true, before onGround = false); engine.timing.timeScale = 1 missing (mengine.timeScale). m_drop() set m.mass only; n-gon's drop() calls definePlayerMass() (movement forces, stand height). endKeySensing: no listener to remove.
- Test [562], 5 checks; suite 5,768, 0 FAIL; 3DS compile ok; 3 mutants killed.
- Note moved here from DONE_CHECKLIST (turn 447, size trim): Query.ray(map) is the C's segment test (query_ray_hits_map) everywhere, as at turn 444; it misses a ray wholly inside a map piece.

## TURN 448: fall teleport camera
- clearMap has no mouseInGame / m.angle code. They sit in startGame's checks ephemera (simulation.js:996-1002 'start', 1021-1027 'position'): after the teleport, m.transX/transY += (before - after), mouseInGame from the mouse, m.angle = atan2 to it. The C moved m.pos only. Added fall_camera_follow, simulation_mouseToGame. Test [563]; suite 5,774; 3DS ok.

## TURN 449: instructions power-up menu and pause
- powerup.js:447 instructions.effect: setVelocity(player, 0), the grab animation, and only when unpaused paused = isChoosing = true (p then cannot unpause: pause_keyPressed returns the grid). The grid's innerHTML is replaced either way, so the C sets draft type DRAFT_INSTRUCTIONS in both cases (a same-frame tech draft is overwritten, as in n-gon).
- The <pre>: powerups_instructionsLine(0..26), checked line for line against the JS template (CRLF normalised, <strong> as \1 toggles); ${lore} is "lore.unlockTesting() //press T to enter testing" once localSettings.loreCount > 0, else empty.
- Drawing (main.c ui_instructions): requestAnimationFrame's rgba(150,150,150,0.9) fill, .choose-grid-no-images (10 px #444 border, radius 8, gap 10, centred, max-height 99vh, overflow cut), the .grid-container (#fff, radius 5, padding 0), the <pre> at 16 px mono (Liberation Mono scaled 16/19), line-height 24, 16 px margins; long lines cut at the 800 px column. Exit: #fafcfd, hover #e5e5ed, 1.3rem centred, line-height 160%; a click calls level.unPause (powerups_warp_exit). Wheel / arrows scroll when the grid is taller than 99vh (not at 900 px).
- Approximate: a glyph the column edge cuts is dropped whole; exit's font is 21 px for 20.8. Fullscreen pointer-lock release, cursor auto / none: not applicable.
- 3DS preview: text in the 8 px font on the top screen (arrows scroll), exit button (or A) on the bottom. Compile-checked only.
- Screenshot: instructions_menu.bmp (NGON_AUTOPLAY_INSTRUCTIONS aid; frame 106 clicks exit, state unpaused after). Not compared against Chrome pixel for pixel.
- Test [564], 8 checks; suite 5,782, 0 FAIL; 3 mutants killed (pause guard, lore condition, setVelocity); 3DS compile ok.

## TURN 450: Query.ray by SAT; 3DS top-screen scrolling
- Matter.Query.ray(bodies, a, b, w = 1e-100) is Bodies.rectangle(mid, |b - a|, w, {angle}) then Query.collides: Bounds.overlaps(body, ray) (inclusive), then Collision.collides(part, ray) (SAT, overlap > 0 on every axis of both; the ray keeps its two creation axes, so a 1e-100 width still works). The C's query_ray_hits_map / query_ray_hits_body tested segment crossings, so a ray wholly inside a piece missed. Both now call matter_rayHitsPoly (bounds pre-test added; a map piece uses its stored axes). Same change in sight.c's domain rays, factory_block2Mob (Query.ray(body)) and underpass_rayHitsBullet (Query.ray(bullet)). Every "Query.ray" comment in src was checked: the rest already used SAT.
- Checked against the real matter.min.js under node: 94 rays (14 picked: inside, along an edge, at a vertex, zero length; 80 random) x a rectangle, a triangle and a pentagon: 0 differ (src/ray450_ref_gen.h, test [565], 5 checks). Note: a ray along a piece's edge at y = 0 hits, because the 1e-100 half-width is representable there; the C builds the same rectangle.
- tools/sight_oracle.js replaced Query.ray with a segment test, so sight's "inside" reference (26 points) was the C's old behaviour. It now calls the real Matter (pieces as Body.create at their centre). n-gon's circleLoS from inside a piece returns 0 points; the C does too. The other 15 scenarios are unchanged. The harness's compare now accepts two empty lists.
- Mutants: segment test back (killed), strict overlap `< 0` (killed), body ray off (killed), bounds pre-test removed (survives: for convex pieces SAT overlap implies box overlap, so it only matters for a concave piece; kept as Matter has it).
- Not re-run: the whole-level Chrome comparison (the browser tools from turns 413-434 are no longer in this workspace). Mob sight changes only where a ray started or ended inside a piece, or grazed a corner.
- 3DS (owner note: text must not be cut or overlap; scroll on the top screen). Menus: the circle pad sends PadUp / PadDown / PadLeft / PadRight (repeat 20 then every 6 frames, as the d-pad); W / S / A / D in the preview. ds_topScroll / ds_topHints (main.c): content size per screen, clamped, corner arrows for what is left. Instructions: both directions, d-pad too. Draft: the title wraps, the description runs in full, the circle pad scrolls (the d-pad still picks the card). Difficulty: rows as tall as their lines (fixed 30 px rows could overlap). Pause: PAUSED, the tech list wrapped and scrolled on an opaque top screen; the two checkboxes on the bottom screen (their hit boxes were at y 162 / 192 on the top screen, out of a tap's reach). The in-game console box is scaled (never up) to fit 312 x 232 on the bottom screen (it began 30 px left of it). Screenshots in the preview: instructions scrolled down and right, pause, console, draft, difficulty. Compile-checked on the 3DS, not run on hardware.
- Left as is: the bottom screen's draft rows clip long names with ".." (the full name is on the top screen); the HUD's gun and tech lists can meet on a 400 px screen when names are long (n-gon's layout, live gameplay: no scrolling there).

## TURN 451: the Chrome comparison rebuilt; the six bots against bullet.js and against n-gon
- Harness: shot4.mjs was lost with /tmp; rebuilt (playwright + Chrome for Testing 153, 1600 x 900) and kept in tools/levelcmp. Sweep at TOL 1e-6, 300 frames, before the bot changes (turn 450's SAT Query.ray in): 93 of 93 level builders exact (labs, final, tlinat on seed s7), yingYang to 191 where both players die, as at turn 434. No regression from turn 450's mob-sight change.
- The six bots, read against bullet.js line by line, then run in n-gon and in the C side by side (new probe options BOTS / MOBAT / BOTAT; m.angle pinned at creation because the probe camera is not exact before frame 300).
- Found and fixed:
  - Every constructor drew Math.random in bot_spawn's order (restitution, acceleration, range), not the object literal's, so each bot desynced the stream; boom drew range twice; dynamo drew three values it should not and missed spin; orbit drew three extra.
  - !m.isCloak gates missing in nail, foam, laser, boom, dynamo, orbit.
  - Shapes: Bodies.polygon's own path (offset theta / 2, toFixed(3), centred), with inertia (bots rotate; the C gave them infinite inertia). Orbit is a 9-gon (was 8). Laser's vertices[0] (its beam origin and target search) now sits where n-gon's does.
  - lockedOn is the mob object (slot + generation), so a mob that takes a dead one's slot is not targeted.
  - nail: targets within 3,000,000 px^2 (was beyond 40,000), Query.ray(body) and !isShielded tests, a fractional lastLookCycle, no alive test (n-gon has none).
  - foam: recoil doubled by tech.isFoamCavitation.
  - laser: its own laser() (3000 px reflections, the wiggle perp2, no power-up grab), (!isBadTarget || isMobBullet), beforeDmg clears the lock, the offPlayer rule for temporary bots.
  - boom: punch distance from vertices[0], lock reset before each search.
  - dynamo: Body.setPosition to m.history[(cycle - followDelay) % 600] with y - yOff + 24.2859 (the C eased 15 % toward it); setAngularVelocity(spin); onEnd re-spreads the delays (it did nothing); Query.region uses body.bounds (velocity-widened).
  - orbit: re-spread on creation, Body.setPosition keeps velocity.
  - tech.c gave orbit and dynamo bots a random offset (two draws n-gon does not make: their default position is player.position); BEAM robotics too. randomBot lacked its first coin flip (match the bot to an upgrade).
  - Shared, found by the side-by-side runs:
    - b.bulletDo fixes len = bullet.length at the start; the C ran bullets made during the loop in the same frame (a foam bubble got one extra frame of gravity: 0.0222 px).
    - Bullet spin: Body.update reads angularVelocity from angle - anglePrev times (1 - frictionAir); the C kept a stale solver value and never damped it (two bots touching spun differently).
    - b.foam is a 20-gon (was 12); its Body.scale keeps density (mass) and makes inertia finite; stuck foam follows the mob's rotation (targetRelativePosition rotated by the mob's angle), sits on targetVertex for isVerticesChange mobs, moves by Body.setPosition, damps the mob's spin by 0.9, and bypasses shields with the bubble's position. nanoparticles 2 (end and speed), 5 (715392000 with long radiation), 6 (shrink / 1.6) were wrong and 8 (the 120-cycle laser ephemera) missing. isFoamAttract uses Query.ray(map).
    - b.laser's iridescence flash (hsla(60 + 283 rnd) for 16 cycles) was missing in the shared laser too.
    - spinner: its 180-cycle cooldown is multiplied by simulation.CDScale.
    - Bullet angles: Body.setAngle moves anglePrev by the same delta and Body.setAngularVelocity / setStatic set anglePrev = angle - v. The C wrote angle or angularVelocity alone (bullet_set_angle, the mine's stick, the needle, the dynamo spin, iceIX, the slug spin); harmless while the spin was a separate number, wrong once Body.update reads angle - anglePrev (the suite's mine flew 1,142 px). bullet_set_av() is now Matter's setAngularVelocity; every such site uses it.
- Results against n-gon (TOL 1e-6, 300 frames, seed s7):
  - Every bot alone and all six together, with no mob near: exact on office, factory, skyscrapers, warehouse, arena, coliseum, stronghold, fortress.
  - With a mob spawned beside the player (grower or spinner, arena or office): nail, dynamo, orbital exact; foam exact on 2 of 3 and 1.1e-6 px at frame 249 on the third; boom exact on 1 of 3, 1e-6 px at frames 223 and 253 on the others; laser exact when the wiggle's m.angle is pinned on both sides (with the live angle the probe's inexact camera moves the beam).
- After the angle fix (rebuilt binary): nail, dynamo, orbital exact in all three mob scenarios; all six together exact on office and stronghold with no mob near; foam exact on 2 of 3 (1.1e-6 px at frame 249); boom exact on 1 of 3 (about 1e-6 px at frames 223 and 253); laser with the wiggle pinned exact on arena + grower and 1e-6 to 2e-6 px late on the other two (a block's previous position at frame 96 on office). Second full sweep with the bot and spin changes: 94 of 94 builders exact through 300 (yingYang 191); crimsonTowers, arena, dungeon, temple, underpass, ace and zenith (levels with bullets) re-run after the angle fix: exact.
- Still open: the probe camera (m.transX / edgeZoomOutSmooth differ by about 5e-7 before frame 300); the 1e-6 drifts above; a hopper next to the player on office differs with no bots at all (pre-existing); dynamo reading m.history at a negative index before cycle 600 (n-gon throws a TypeError, the C wraps); missileBot, soundBot and plasmaBot still use bot_spawn's draw order (not audited this turn); BEAM robotics picks from all seven bot types (n-gon: the not-yet-upgraded ones).
- Test [566], 14 checks (the last: b.bulletDo's loop length). Suite 5,801 checks, 0 FAIL.

## TURN 452: missile, sound and plasma bots; the probe camera exact; the spinner drifts found
- The three bots read against bullet.js line by line and rewritten (missileBot :5083, soundBot :5238, plasmaBot :5667). missileBot: one Math.random in its literal (lookFrequency; bot_spawn drew three more), the !m.isCloak gate, Matter.Body.setAngle to the target, `this.torque += inertia * 0.00004 * (Math.round(Math.random()) ? 1 : -1)` (a draw, and a torque the C bullets never integrated: Body.update's torque / inertia * delta^2 is now in bullets_update), missileCount > 1 as setTimeout(40 * count * Math.random()) per missile reading this.position when it fires (the C fired all at once with no draws). soundBot: restitution, lookFrequency, acceleration, range in the literal's order. plasmaBot: no draws at creation (the C drew three), the cloak gate, the lock as the object, setVelocity every frame then the force when far (the C did one or the other), Body.applyForce at the hit point (with its torque), setVelocity's positionPrev and the second 0.75 damping, the push on any non-static body (blocks, dead mobs), isEnergyHealth's drainThreshold 0.5, and the electricity's nine Math.random draws.
- Matter.Body.rotate in the C (bullet_rotate) turned angle and the vertices but not anglePrev, so the next Body.update spun the body by the same amount again. Every missile homing toward a mob turned twice. Now setAngle(angle + r). The targeting branch moved angle and anglePrev but not the vertices: now bullet_rotate too. missile's `this.lockedOn` is the object (dead or not): lockedGen.
- The spinner drifts (boom, foam, missile, sound, plasma at 1e-6 near t 200-280) were three shared causes, all ulps:
  1. a mob's corpse (Bodies.fromVertices of the hull): Matter clockwiseSorts the hull about its mean, takes Vertices.area of the world points, the centre, 4 x Vertices.inertia, then _initProperties' second setMass round trip. The C kept the hull's order and a cross-sum area: mass 2 ulps off, inertia 2.6e-10. Now body_setVerticesWorld (turn 442's) on the sorted points.
  2. map_rect took the corners x, x + w, y, y + h. Matter builds Bodies.rectangle(x + w / 2, y + h / 2, w, h): the path less Vertices.centre, plus the position. For fractional w or h these differ by an ulp: arena's stairs (spawnStairs, h = 2500 / 15) top out at -2166.6666666666661 in Chrome and ...665 in the C, so a corpse landing on them took a 4.5e-13 deeper contact. Found by logging Resolver.solvePosition on both sides (`&dbgid` / `DBGID`).
  3. foam's Body.scale scaled local and rebuilt pos + local; Matter scales the stored world vertices about the position (wshape_scaleMatter now).
- The probe camera: level.start's simulation.setupCamera() and setZoom() were skipped as display, but setupCamera sets m.pos and transX / transY, which mouseInGame and m.angle read. simulation.zoomScale defaulted to 0 (read before zoom was set) and zoom to 1500 where n-gon's is 1000. Fifteen levels set simulation.zoom = defaultZoom where n-gon calls zoomTransition (120 cycles of easing): rings, null, coliseum, final, cantilever, staircase, flappyGon, skyscrapers, pavilion, substructure, gauntlet, satellite, rooftops, aerie, basement. The transition's step now divides by count even at 0, as n-gon's. With probeL.js and the C probe starting the camera from the same state, m.angle, transX / transY, edgeZoomOutSmooth, mouseInGame and zoom agree bit for bit over 300 frames, and the m.angle pin is gone.
- Result: all nine bots x arena / office x grower / spinner (36 runs, seed s7, no pin) are exact at 1e-6 through 300 frames; laser-bot too (it diverged at turn 451 with the live m.angle). Level sweep at 1e-6, 300 frames: 93 of 93 exact (yingYang to 191 where both players die, as before).
- Test [567], 13 checks. Mutations (bullet_rotate without anglePrev, the corner map_rect, no setupCamera at level start, the hull order for corpses, no torque draw, a guarded count-0 zoom step): 6 of 6 caught. Old [170] checks moved to n-gon's semantics (no acceleration field; missiles on their timeouts). Suite 5,814 checks, 0 FAIL. 3DS compile check ok.
- Still open: a hopper next to the player on office (no bots) as at turn 451, not re-checked; dynamo's negative m.history index before cycle 600; BEAM robotics' bot choice; when a missile bot is removed before its setTimeout fires, n-gon fires from the removed body's last position, and the C skips it.

TURN 453: the office hopper with no bots (open since turn 451).
- Found by logging every pair's solver inputs and outputs on the hit frame, both sides: `&pairlog=<cycle>` in probeL.js (cycle = 601 + frame) and `CLOG2=<frame>,-2,0` in the C, compared by tools/levelcmp/pl.sh (`PT=0` for bit equality). Pair order, depths, normals and frictions agreed; the first velocity pass differed by a warm-start impulse.
- BUG (matter.c, matter_pair_update): Matter's Pair.update pushes a contact once per support, so two supports on one vertex key put the same contact into activeContacts twice, and preSolveVelocity applies its impulse twice. The C aliased the second copy to the first, the solver wrote the first, and the next step's write-back into the key table ran over both copies in order, so the stale second copy (0) overwrote the solver's impulse: the warm start was lost. A hopper landing on the player's head (two supports, one vertex) had its first contact solve 2.4 off in velocity. The write-back now reads each copy through its alias. This touches every pair with a repeated key, on every level.
- BUG (spawn.c, orbital_do): Body.setPosition does part.position += (target - position); the C assigned the target. An ulp apart on some values (y 218.68097728613586 vs ...591 on office seed s3), and the drift grows from there.
- Result: office with a hopper and no bots, seed s7: exact through 300 frames (it differed from frame 150). No-mob control exact. Test [568] (3 checks), both mutants caught. Suite 5,817 checks, 0 FAIL.
- Still open: seed s3 drifts by ulps from frame 176 (hopper on a block; the pair data agrees bit for bit, so the difference sits in the position pass or the update); seed s11's builder makes different draws at frame 0 (35 bodies in JS, 36 in the C; the seeded builder sweep); dynamo's negative m.history index before cycle 600; BEAM robotics' bot choice; a removed missile bot's pending timeouts.

TURN 454: office's seed-3 hopper drift, and the seeded sweep.
- Seed 3 (office, hopper, no bots): logged Resolver.solvePosition pass by pass on both sides (`&poslog=<cycle>,<id>` in probeL.js, `PLOG=<frame>,<id>` in the C, /tmp script po.sh): the block-hopper pair's normal was 1 ulp off, from the hopper's stored axes, which differed from frame 1. Body.setVertices runs Axes.fromVertices on the vertices as given (Bodies.polygon's toFixed path) before Vertices.centre's translate; the C took the edges of the centred local, which rounds differently. Fixed for mobs (mobs.spawn; four callers recomputed them from local afterwards and no longer do; the genome mob's setVertices takes the given vertices), and through a new WShape.ax0 (creation axes from the path) for polygon bullets (foam, the bots), polygon blocks (vats' Matter polygons, the printed block, soft's cloth) and power-ups. office seed 3 and seed 7 now bit-exact (TOL 0) through 300 frames.
- The seeded sweep (tools/levelcmp/sweep_seeded.sh SEED): every level on the mulberry32 sequence, frame 0 included, so the order of every Math.random draw counts. A draw log on both sides finds where the callers part: `&rlog=N` in indexL.html (value, cycle, the two top stack frames) and `RLOG=N` in the C (value, frame, return address; /tmp/cmp/build_dbg.sh builds a -g binary for addr2line); tools/levelcmp/rl.sh LEVEL SEED N -1 prints the first caller mismatch with context.
- Seed 11, first pass: 86 of 93 exact. Fixed:
  1. flutter rolled flapRate before spawn.shield (n-gon: shield first). tools/shield_order_scan.py checks every spawner with a shield for the order of its own draws and the shield call: 27 spawners, 0 differ now.
  2. A fractional loop count truncated with (int) where JS loops ceil(len) times: spawnerBossCulture (num = 8 + min(20, 0.4 difficulty)), orbitalBoss and timeBoss rings (3 + 0.5 sqrt(difficulty), 2 + 0.3 sqrt(difficulty)), islands' boss swarms (difficulty / 20, / 9, / 6), the foam ball (8 mass), the super ball's foam (min(33, 3 + 4 sqrt(mass))), the purple sparkles (10 + 25 charge), and the sentry's extra balls (tech.extraSuperBalls / 4 was integer division).
  3. spawn.lineGroup draws its stiffness default parameter though the constraint is commented out.
  4. gravitron's customTopLayer light (fillStyle rgba(255,255,255, 0.3 rnd) over three rects) was a dynamic decor slot nothing drew: the draw and its Math.random were missing.
  5. randomSmallMob took any negative num as "omitted" and drew the default; n-gon passes -0.4 and -0.2 as num (ngon's level), which spawns nothing and draws nothing for num. The sentinel is -1 exactly.
  6. islands ran its boss lottery a second time from a custom field, a frame after the builder; n-gon's level.custom has no lottery.
  7. locatePlayer with memory Infinity skipped Math.random() (JS evaluates it: Math.round(Infinity x r)); stereoMadness's hunter draws every frame.
  8. The nose mobs (sniper, yingYang's sniper, mortar, shooterBoss) lacked me.isVerticesChange = true, so moving the nose vertex rebuilt their axes from the vertices; n-gon keeps the creation axes, and two of yingYang's snipers met a frame earlier in the C.
- Seed 3, first pass: 92 of 93 (underpass). Two more:
  9. map[i].position: searcher mobs aim at a random map piece's position, which Matter keeps as the point the piece was built at (x + w/2, y + h/2 for mapRect; (x, y) for Bodies.polygon and mapVertex). The C averaged the corners, an ulp off for fractional sizes; the mob's force parted by an ulp from frame 38. Stored now (world.mapPos), also used by flipHorizontal's setPosition(-position.x).
  10. collisionChecks' mob + body branch tests obj.classType === "body". A compound's parts have none (underpass's and dungeon's dong, house's chair and person, ngon's letters, clock's gears, ace, arena's swords, zenith's spear), nor do vanish's and dojo's blocks or interferometer's elevator. The C let any body hit for damage, and underpass's swinging dong killed a mob at frame 113 that n-gon's leaves alive.
- Tests [569] (4 checks: axes from the path for mobs and stored shapes, flutter's order) and [570] (7: randomSmallMob -0.4, locatePlayer's draw, spawnerBossCulture's count, the nose mobs' flag, mapRect's position, a block vs a compound hitting a mob). Mutations: 9 of 9 caught (3 in [569]: mobs.spawn's axes from local, the stored shape ignoring ax0, flutter's old order; 6 in [570]: the negative sentinel, locatePlayer's skipped draw, (int) num, the nose flag, the corners' mean, no classType test). [212] islands, [120] mobs! and [286] stabber updated (the lottery is the builder's; shields are random extras; [286] seeds its own stream).

TURN 455: seeded sweeps on seeds 5, 17 and 29.
- First pass (sequential; a parallel run shares temp files and gives garbage): s5 91 of 93, s17 92, s29 90. Six causes, all fixed 1:1 from the JS:
  1. A stunned mob's effect() ends with ctx.fillStyle = rgba(floor(255 random) x3, 0.5): three more draws per tick (mob.js:154). The C drew only the two for seePlayer.position. Showed on commandeer (s5), where a stunned mob ticks every frame. The fill itself is still not drawn.
  2. vats' spawned blocks (level.js:14331) are Matter.Bodies.polygon with no classType, so collisionChecks' mob + body branch skips them; the C let them kill a mob (s17, s29).
  3. mobs.maxMobBody caps body.length, the body array. The C compared world.nBodies (every physics body, mobs and bullets included) and left no corpse when the world held 40 bodies; yingYang s29 lost the 25 percent split into two corpses. Same wrong count in m.bulletsToBlocks (player.js:4388). body_arrayLength() is now shared.
  4. level.drip keeps dropCycle as a number: cycle + period + floor(40 random) with a fractional period (downpour: 200 + 500 random). The C truncated the period to long, so drips reset up to a cycle early. The field is f5 now (double).
  5. downpour draws `for (drip of drips) drip.draw(); drip1.draw()`: drip1 last. The C built drip1 first, so its draw ran first and took the other drips' values. Built after the loop now.
  6. turbine s29 is not fixed: body 143 drifts 1e-12 from frame 4 (an ulp in a fast body's position, same class as the s3 hopper before the axes fix), 1e-6 by frame 211. The constant-random sweep is clean on turbine.
- Final: s5, s17, s11 and s3 93 of 93; s29 92 of 93 (turbine). Constant sweep as before.
- Test [571] (3 checks: stun's five draws, corpse with 40 non-array bodies, drip's fractional dropCycle); the old drip checks read f5 instead of rc. Mutations 3 of 3 caught (stun draws removed, nBodies instead of body_arrayLength, (long) period).

TURN 456: turbine on seed 29.
- Not a trig call: every sin / cos / atan2 already goes through jsmath.c (vector.h includes jsmath.h, which macros them). Two causes, found by bit-exact comparison (TOL 0):
  1. The snake boss's tail (snakeBody, linked by constrain2AdjacentMobs and the three head constraints, stiffness 1, damping 1). Matter's Constraint.solve computes normal = Vector.div(delta, currentLength) (delta.x / len) and positionPrev -= damping * normal.x * normalVelocity * share, left to right. The mob solver (mob_body_constraint, mob_point_constraint_off) used delta * (1 / len) and normal.x * (damping * normalVelocity * share): an ulp in a tail segment's positionPrev from frame 3. The body solver had the same fix in turn 416; the mob copy was missed. mob_cons_solve (an old force-style solver, no callers) deleted.
  2. turbine's out-of-bounds recovery (`Matter.Body.setPosition(ent, { x: 6000, y: 400 }); setVelocity(ent, 0)`) assigned (6000, 400). setPosition adds target - position, so y lands on old + (400 - old) (399.99999999999994 for a block falling from -372.66). Fixed for blocks, power-ups and mobs with v_setPos.
- turbine s29 is now bit-exact (TOL 0) through 300 frames.
- Test [572] (3 checks: the grouping alone, the 1 / len normal alone, turbine's landing y). Mutants 3 of 3 caught (the first version of the test missed the grouping-only mutant; split into two searches).
- Regression: s29, s5, s17, s11, s3 all 93 of 93 exact; constant-random sweep clean (yingYang to 191 as before). Suite 5,833, 0 FAIL; 3DS compile ok.

TURN 457: speed for the 3DS (no hardware here: PC numbers, and a frame meter for the device).
- jsmath fast path. Each function first evaluates at about 2^-72 (the series' small high-order terms in plain double, the last few Horner steps in cheap double-double steps), then Ziv's rounding test with a 2^-69 bound (measured worst error 2^-76: sin 2^-81, cos 2^-77, exp 2^-76, atan2 2^-78). If the test fails (about 1 in 40,000 calls), the old slow path runs unchanged. sin and cos are computed as a pair (one reduction, one r^2) and the last angle is kept: Matter turns a body's vertices and then its axes by one angle, and asks for cos and sin of each. Below 2^-27, sin x = x and cos x = 1 (proved; the first version used 2^-26 for cos too, which is wrong between 2^-27 and 2^-26.5, and the check against the pre-change file caught it).
  - Bit-identity: tools/jsmath_fast_check.sh compares the fast build with a forced-slow build (no cache, no shortcut): 120 million values, 0 differ. The same inputs against the pre-change jsmath.c: 120 million, 0 differ.
  - PC, per call: cos+sin pair of a small angle 584 to 100 ns, of |x| < 3.5 582 to 144; atan2 620 to 221; exp 424 to 126; log 499 to 180; asin 627 to 231.
- Drawing trig on libm. About 73% of trig calls were drawing (canvas.c's arcs, the stroke joins, mobs' look arcs, slash's ring, ngon's statue, biohazard's cages, portals' slabs, main.c's sight polygon and lamps); drawn coordinates are never read back into the game. canvas.c, render_common.c and render_sdl.c opt out file-wide (NGON_LIBM); the mixed files use draw_sin / draw_cos / draw_atan2 at those sites only. Exact calls per frame after: soft 3,285, ngon 541, ace 366, turbine 98.
- The detector's boxes. detector_find copied each body's polygons and axes and recomputed both bounds for every body pair (soft: 180,000 pairs a step) before the Bounds.overlaps test. Each body's whole box (its parts' bounds widened by its velocity, as det_bounds does each part) and each map piece's box are computed once a step, and a pair whose boxes miss is skipped before the copies. Any part pair that passes the old test passes the box test, so the pairs are the same. Bodies against bodies, against the map, the player and mobs against bodies, mobs against the map.
- Whole frame on PC (headless, 300 frames, no dumps): soft 25.9 to 3.2 ms, ace 8.3 to 3.2, ngon 1.04 to 0.22, yingYang 1.60 to 0.45, turbine 0.66 to 0.20, vats to 0.33. Full state output identical to the old build on soft, ace, ngon, yingYang, turbine, vats. What is left on soft and ace: SAT projections (project), the detector loop itself, shape lookups.
- New 3DS speed mode: osSetSpeedupEnable(true) was never called, so a New 3DS would run at 268 MHz without the L2 cache. Called at start now.
- Frame meter: sim (ms and steps per drawn frame), draw, wait (C3D_FrameBegin: GPU or vsync), present, fps, worst frame; on the 3DS bottom screen (SELECT hides it) and every 300 frames in sdmc:/3ds/n-gon/frametime.txt. PC: NGON_PROFILE=1 (the lines also go to ngon_profile.txt; drawn in the NGON_SCREEN=3ds preview). Screenshot checked in the preview.
- Test [573] (4 checks: the tiny-angle bounds, -0, the pair cache, spot values against mpmath at 300 bits). Mutants 2 of 2 caught (cos bound 2^-26; a quadrant's sign).
- Regression: constant sweep clean; s11 and s29 93 of 93 (reservoir s11 and basement s29 once flagged C 16 bodies ahead at frame 6, both all equal on rerun: the harness's browser timer, as initial's earlier flake). Suite 5,837, 0 FAIL; 3DS compile ok.

## TURN 459: moving flags, neutronium, setPosition deltas
- directSpawn default moving = true: pitcher and pitcher4 boost drops, tech.remove's returned tech were false in C (2 random draws and a velocity each). Turbine's explicit false stays.
- setHoldDefaults: neutronium removed when the field is not negative mass, one moving tech spawned. removeTech(name) isLost now true.
- setPosition as position += (target - position): vanish, level doors, clock doors and player, arena genisis spawn, tunnel's x teleport (it also zeroed the velocity), stereo/vats/diamagnetism/temple player moves.
- Not needed: isCasimir and tech.isUpgraded are never set in JS; choiceLog is write-only.
- Test [574] (5 checks). Suite 5,842, 0 FAIL. 3DS compile ok. Seeded sweep s5 (clock turbine tunnel vats stereoMadness diamagnetism) and s17 (arena temple reservoir basement house): all equal through 300.

## TURN 460: setPosition outside level.c
- Matter's setPosition is position += (target - position) and positionPrev += the same delta. The new helper v_moveBody (vector.h) does both; v_setPos where a setVelocity follows.
- simulation.c: fall rescue modes (all three), bot moves with the fall, the 'r' teleport and its bots, translatePlayerAndCamera and its bots. player.c: rewind (its bots kept a stale positionPrev after velocity 0), pound, history field, plasma ball nose, jump rescue, wormhole bots and hole-swapped bullets, held block (every frame while holding), pilot wave collider (lost its velocity). bullet.c: hops, grenade undo, stuck-to-mob, needle back-steps, wave packets, wiggle bot, harpoon and grapple pickups, bot_setPosition.
- tech.c writes no positions. Not audited: spawn.c (36 JS sites), mob.c, powerup.c.
- Test [575] (2 checks). Suite 5,844, 0 FAIL, 3DS ok. Seeded s29 on soft, ace, vats, factory, office, tunnel: all equal through 300.

## TURN 461: setPosition in spawn.c, mob.c, powerup.c, and a mutation sweep over turns 459 to 461
- All 36 Body.setPosition sites in spawn.js, the one in mob.js (874; powerup.js 489 is text in a dev comment) and powerup.js 1968 were compared with the C. About a dozen were already in the delta form. Changed to v_setPos / v_moveBody: dark matter (setVelocity, then setPosition), the WIMP step, the three history teleports (sneaker, sneakBoss, sneakyStriker), the blinkBoss near branch, the hallucination spawn, the two power-up thieves (powerUpBoss, powerUpBossBaby), the final orbital, the pitcher's ball, the wire head and the foot / knee wires (the C zeroed their velocity), mob_drift (setPosition, then translate by the jitter: two moves), mob_blink and mob_drift's far branch (translate moves positionPrev by the translation itself, not by position minus before), powerups_refHold, powerups_randomize.
- Tests: [576] (3), [577] (7), [578] (9), [579] (2); each target is chosen so that position + (target - position) is an ulp off the target, and the test prints it. Suite 5,864, 0 FAIL, 3DS ok.
- Mutation sweep: MUT=file:line breaks one v_setPos (returns the target) or v_moveBody (leaves positionPrev) call; /tmp-built binary, suite with FAILFAST, one run per site. 41 sites are run by the suite. Round 1: 6 killed, 35 survived. After [577] to [579]: 18 killed, 23 survive.
- Survivors (run, not pinned): bullet.c 1055 (superball teleport), 2608 (mine), 3071 (wave wiggle), 3828 (foam), 4384 (sporangium stuck), 4688 and 4705 (harpoon grabs), 5051 (grapple); level.c 11832 (stereo rescue), 12422 (turbine), 14083 (vats), 14407 (diamagnetism), 23265 (temple freeze); player.c 3254 (grapple pound), 4288 (time dilation); simulation.c 670 (stuck rescue), 675 and 1377 (bullets on a rescue), 1316; spawn.c 1696 (pitcher ball), 1990 (WIMP step), 11726 (final orbital); powerup.c 1618 (randomize).
- Never run by the suite (gcov, -O0 build, one full run; sound checks fail there for lack of assets): bullet.c 1938 2085 2117 3040 4396 4895 5282; player.c 2652 4768 4778 4907; simulation.c 561 580 1321; spawn.c 5681; level.c 1137 1145 1155 11836 11864 14087 17048 18209 18286 19518 19541 21014 22916.
- A one-site break of a v_setPos call only fails where a test's numbers are ulp-sensitive; the mutants are the check that the new numbers are.

## TURN 462: pinning the setPosition survivors, covering the never-run sites
- Sections [580] to [585] (46 new checks, suite 5,911, 0 FAIL, 3DS ok). Each picks a start where position + (target - position) is an ulp off the target (or checks positionPrev moved with it), and prints both numbers.
- Real ports fixed on the way: portal / portall (bots, heals, drones, player), stereoMadness / vats / temple bot rescues, reactor mob teleport, rb_drop / rb_orbital, the dungeon boss pin, heals (target assigned instead of delta form).
- Probes added (test hooks, no behaviour): bullet.c superball_teleport, wave_packet_wiggle, mine_do, grenade_precision, grenade_rpgvac, neutron_stuck, wave_packet_query, grapple_grabBlocks, extruder_do; spawn.c pitcher_spin, wimp_awake, final_orbital_step, blinkBossReal; level.c diamag_dodge, temple_bound, temple_trapPlayer, temple_RNG; simulation.c stuck_fn.
- Mutation re-run (ngon_mut4 / ngon_mut5, MUT=file:line, FAILFAST): the suite now runs 58 of 58 sites. The 23 old survivors and 28 never-run sites are all either killed or listed below.
- Equivalent mutants (no input changes any output): bullet.c superball hop (bullet_set_velocity rewrites positionPrev right after); bullet.c mine settling step (every exit path sets velocity 0, rewriting positionPrev; only a 10-step miss after a rotation would differ and no geometry reaches it); level.c vats rescue (second assignment overwrites); spawn.c WIMP step (target is within chaseSpeed, delta form is exact); temple's first trap call (the second call per frame overwrites it); player.c wormhole failure branch; simulation.c fall_move_bots (change is large, so position - change and the delta form agree on every input).
- Last never-run sites covered: player.c m.rewind bots, wormhole vertical jump and release bots; simulation.c stuck-behind-map return, testing key r bots; spawn.c blink boss in range; level.c temple trap bots, turbine mob teleport.

## TURN 463: whole-level comparison, every level, three random modes, bit-exact
- Comparison binary rebuilt from current source (turns 459 to 462 had changed about 60 setPosition sites; the last full sweep was turn 457). Sweeps over all 94 builders, 300 frames: constant random (0.99), seeded s41 (new), s7 (new as a full sweep; it had only covered labs, final, tlinat), s3 (regression).
- First pass at TOL 1e-6: constant clean; s41 movers off at frame 120; s7 biohazard (frame 0), corridor (241). All fixed, causes:
  1. biohazard s7: the sucker rolled spawn.shield unconditionally (turn 175's audit added it; spawn.js sucker only calls it under level.isMobShields), one Math.random too many, so a later cage took another cage's draws. Test [291] inverted (was asserting the invented roll).
  2. movers s41: level.transport's move() is Matter.Body.setPosition, so a velocity a boost's setVelocity gave the static train stays and acts in its contacts; the C set positionPrev = position. A static body's bounds are rebuilt by setPosition widened by its velocity; the C never widened static bounds (Query.region and the detector). transport_move, matter_body_bounds, det_ref_velocity.
  3. corridor s7: level.boost with an angle builds its pad with Bodies.fromVertices (clockwiseSort, axes from the path) and Body.rotate (Vertices.rotate with dx from the translated vertex, Axes.rotate). The C turned the centroid offsets in one expression, kept the path's order and took the axes from the turned vertices; the pad's SAT depth was 5e-13 off.
- Then TOL 0 (bit-exact) on the constant sweep: 85 of 94 exact; ulp partings in biohazard 102, clock 0, crimsonTowers 2, dojo 1, interferometer 46, islands 163, rings 89, tlinat 0. Fixed:
  4. clock's pendulum: `who.position.y = y` moves y only; the C set x too (400 for the parts' centre 399.99999999999994).
  5. Bodies.circle parts (clock's pendulum bob, its gear discs): Bodies.polygon is Body.create on the local toFixed path (its area, its axes, centred, then the position added). The C ran fromVertices on world points (clockwiseSort, the area of shifted vertices): centre 400.00000000000006.
  6. Compound parts keep Matter's axes: MPart carries them (rectangle path, fromVertices' sorted path, polygon path; Body.rotate / setAngle turn them, Body.scale takes them from the scaled vertices). body_add_mcompound took them from the centred vertices.
  7. Body.setAngle is angle += (target - angle), anglePrev += the same: 7 sites assigned the target (clock_setAngle, the mine's surface turn, stereo spikes, two level mobs, two spawn mobs). clock_setAngle also turns the stored vertices and axes by the delta.
  8. level.setPosToSpawn: Matter.Body.setPosition(player, spawnPos) adds spawnPos - position (tlinat: no change found there; see below).
  9. interferometer: setAngularVelocity(balance, balance.angularVelocity * 0.1) reads Matter's field (Body.update's or the solver's last write); the C read angle - anglePrev, an ulp off after the constraint pass.
- Result: clock and interferometer bit-exact through 300 (constant, s7, s41). Still parting below 1e-6 (none reaches 1e-6 in 300 frames, checked at 1e-6 on s7 and s41): biohazard (constant 102, s7 84, s41 0), crimsonTowers (constant 2, s7 177, s41 early), dojo (frame 1, the player's positionPrev; converges by frame 9), islands (constant 163, s41 191), missile (s7 220), rings (constant 89, s7 110, s41 109), tlinat (frame 0: the player rests 7 ulps lower; the first contact with the entrance bump differs, cause not found).
- Final sweeps: constant TOL 0 as above (no regressions), s7 and s41 TOL 0 (only the levels listed), s3 at 1e-6 clean. yingYang stops at 191 (constant) and 263 (s7): the player dies on both sides and n-gon's page stops.
- Harness: probeL.js `&qreg=F1,F2` logs every Matter.Query.region call (region and the bodies within 60 px, their bounds and velocity); C `QREG=F1,F2` the same for level.boost; `CMP_CTRACE` now also prints the body before the constraint passes (CTR0).
- Tests: [586] (4: the train keeps its velocity, its bounds widen by it, the pad's vertices and axes equal Chrome's to the bit), [587] (4: the pendulum's position, mass and inertia, the bob's axes, setPosToSpawn's delta). Mutants: train positionPrev = position, no static widening, the old pad, axes from the centred vertices: all killed. The rotation-grouping-only mutant of the pad is equivalent for corridor's numbers. The setAngle and interferometer edits are pinned by the bit-exact sweeps, not by a unit test.
- Suite 5,919, 0 FAIL; 3DS compile ok.

## TURN 464: the earliest sub-ulp partings (tlinat 0, dojo 1, crimsonTowers 2), all bit-exact now
- tlinat (frame 0, the player 7 ulps low): `Matter.Body.scale(player.parts[3], 2, 2)` scales the jump sensor alone (Vertices.scale about its own position, Axes.fromVertices). The C's m_ws_sync rebuilt all four parts from position + offset whenever the sensor's size changed, so the torso it rested on lost its stored (translated) vertices. Now only the sensor changes: a size change in both dimensions is Body.scale about jumpSensor.position (tracked as jpos), a width-only change is wall jump's vertex writes (vertices 0 / 3 -dw/2, 1 / 2 +dw/2, tech.js:13741). Body.scale of the whole player (geomScale) still rebuilds.
- dojo (frame 1, the player's positionPrev): the comparison probe left the C player where the empty first level had it; probeL.js's fresh player sits at Body.create's centroid (0, -24.71407678244972), and level.setPosToSpawn's setPosition adds (spawn - that), landing on 500.00000000000006. The probe now starts there (harness fix; level_setPosToSpawn already used the delta form). The landing's velocity then came out -5.7e-14 instead of +5.7e-14, which flipped the sign of the next contact's normal velocity.
- crimsonTowers (frame 2, an orbital's x): ace_orbital_do (ace's orbitals, crimsonTowers' copy) assigned the target and moved positionPrev by the delta; Body.setPosition adds the delta to position too. The turn 459 to 462 audit missed this site.
- Harness: `PLOG=<frame>,-1` prints the player's positionImpulse and its pairs through the position passes (probeL.js `&poslog=<cycle>,11`); `PVLOG=1` the player's velocity before the ground-control setVelocity; `ORBLOG=1` spawn.orbital's target.
- Test [588] (2: the torso and head unchanged bit for bit by the sensor scale, the orbital's delta form). Mutants: rebuild on sensor change (killed), orbital assigning the target (killed).
- Sweeps (TOL 0, 300 frames): constant 91 of 94 bit-exact (biohazard 102, islands 163, rings 89 left; yingYang to 191, the player dies on both sides); s7 91 of 94 (biohazard 84, missile 220, rings 110; yingYang to 263); s41 91 of 94 (biohazard 0, islands 191, rings 109). No regressions.
- Suite 5,921, 0 FAIL; 3DS compile ok.

## TURN 465: biohazard, rings, islands, missile ulp partings, all bit-exact now (one frame-0 note left)
- biohazard (constant frame 102, s7 frame 84, cage rope): Constraint.solve turns the stored pointB by each change of bodyB.angle (`Vector.rotate(pointB, angle - angleB)`, then angleB = angle). The C turned the creation offset by the whole angle every solve; same value on paper, ulps apart in floats. The pinned mob keeps pinPointB / pinAngleB now (mob.c mob_point_constraint_off; level.c sets them at the rope's creation, drawCage reads the kept pointB).
- rings (89 / 110 / 109): level.js mkrect builds `Bodies.rectangle(x, y, w, h)`, centred on (x, y); rot(0)'s setPosition then moves it by the delta. The C centred it at x + w/2, y + h/2, so the delta and every vertex came out an ulp off.
- islands (163 constant, 191 s41): mineBoss (bounceBoss and timeBoss share reactor_bounce_moveK) rewrote positionPrev = position - velocity every cycle. n-gon only calls Matter.Body.setVelocity when a speed is under its cap; with both over, positionPrev stays as Body.update left it, and (pos - vel) is not that value to the ulp.
- missile (s7 frame 220, a springer and its shield near y = 0): mob.js springAttack's blind branch anchors a spring at `vertexCollision(position, look, [map, body])`. The C used query_ray_nearest, an invented parametric segment test (a + (b - a) t), which lands ulps off simulation.checkLineIntersection's point; springTarget2 was 4 ulps off for 100+ frames and showed when the bodies crossed y = 0. query_ray_nearest and seg_intersect_t are deleted (no other caller); spawn.c exports vertex_collision_mapBody over the 1:1 vertex_collision_js.
- biohazard s41 frame 0, not fixed: two of the six build-time throwaway bodies at the origin (JS 78 / 88, C 68 / 74) are an ulp apart in y and positionImpulse at frame 0. All six are gone at frame 1 and frames 1 to 300 are bit-exact, so nothing downstream sees it. Turn 464's trace put it at one broadphase pair among the overlapping throwaways (JS 45 pairs a pass, C 44); not chased further.
- Harness: `FLOG=<mob id>` prints a mob's force, position, positionPrev and velocity in Body.update; probeL.js `&spy=` also logs `force<` (force and Body.update's arguments). `CSLOG=id,id` with `CSC=c0,c1` prints every mob constraint solve touching those mobs, before and after (probeL.js `&cslog=id,id&spyc=c0,c1`). The C's ALLST mob lines carry constraintImpulse x, y, angle (columns 9-11, as probeL's). `VD=<body id>` (C) / `&vd=<id>` (JS) print a body's stored vertices each frame.
- Test [589] (6: pinned pointB turned by each change, rings' four parts to the bit at r 3.0799999999999783 from Chrome, mineBoss over / under its caps, a blind springer's anchor at checkLineIntersection's point with index.js's closing-edge order). Mutants: whole-angle pointB, x + w/2 centring, unconditional positionPrev, parametric anchor (all 4 killed).
- Sweeps (TOL 0, 300 frames): constant 94 of 94 bit-exact (yingYang to 191, the player dies on both sides); s7 94 of 94 (yingYang to 263); s41 93 of 94 (biohazard frame 0 only, above).
- Suite 5,927, 0 FAIL; 3DS compile ok.

## TURN 466: biohazard s41 frame 0, the two TURN 426 audits
- biohazard s41 frame 0 was not a pair. Both sides had the same 16 pairs among the six build-time throwaway mobs (turn 464's "45 vs 44" was a count over a different set). The map pair's depth differed by an ulp because one throwaway's stored vertex did: laserLayer (one of bio_cage's spawn_byName probes at the origin) turned its vertices by PI as a local negation and wrote its two spikes into the local vertices, rebuilding every vertex from the local copy. n-gon runs `Vertices.rotate(me.vertices, Math.PI, me.position)` (cos -1, sin 1.2246e-16) and writes `vertices[i] = position + spike` on the stored vertices. All 23 spawn.js sites now call mob_rotateVerticesPi (10 still negated the local copy); the spike, setNoseShape's vertices[1], the stabber's spike and the genetic seeker's vertex offsets write the stored vertices (mob_setVertexWorld); normalBullet / railBullet (rb_spikeBullet) were missing their rotate; the Blade of Sal's negation is mob_rotateVerticesPi too. biohazard s41 is bit-exact through 300 from frame 0.
- Device-order audit (tools/levelcmp/devorder.sh, devorder_cmp.py): probeL.js `&devlog=C0,C1` wraps every level.js device constructor's methods and logs each call (draws left out); the C tags each device field (DEV_TAG: kind, creation index) and prints DVT lines at each device step (DEVLOG=C0,C1). All 94 builders, cycles 604-606, constant random. Found:
  - devices sharing one closure slot ran in creation order, not call order (LaunchSite, basement, commandeer, movers, rooftops, ruins, staircase, testChamber, underpass, dripp). tools/gen_level_decor.js now emits `sub` (the first logic call's source offset) for every device call and vanish as a device type; the runner orders a slot's devices by sub and leaves its other fields in their places. basement's reversed buttons are numbered over both branches by the generator, so their subs are set by hand (level_dev_slotSub).
  - HVAC's wind ran in level.custom: tools/gen_level_layers.py did not count `do`, `push` or `motionQuery` as logic calls. Regenerated: HVAC's wind in customTopLayer; substructure's lasers, every mover now have a logic layer (their C layer did not change).
  - downpour's doorbutton was queried every frame; n-gon builds it and never calls it.
  - flocculation's elevators run a private moveOnTouch copy (floc_elevator_moveOnTouch, turn 242) beside the shared 1:1 one; same arithmetic, left as it is, traced.
  - Equivalent, not changed: archipelago and vents call button.query() then queryRemove() (and queryPlayer()); after query() the second call finds isUp false and does nothing. diamagnetism's portals are its own portall(), which probeL does not wrap; the C's order (portal queries, then the button, then the doors) is its closure's.
  - Limits: one constant random (one flip of each level), three cycles; a device a level only calls later or on the other flip is not covered.
- Materials audit (tools/levelcmp/matcmp.sh): probeL.js `&mat`, C `MATDUMP=1`: every moving body's friction, frictionStatic, frictionAir, restitution, mass, collision category and mask at frame 0 (bodies, mobs, power-ups, bullets), zipped in id order. 91 of 94 matched first time. Fixed: cantilever's 70 x 1300 block passes `{ friction: .03, frictionAir: .001 }` (the C kept bodyRect's 0.05); dojo's zigzag kept its option mask with powerUp, but spawn.bodyRect overwrites category and mask; arena's two swords had powerUp in the mask, where n-gon writes `cat.powerup` (undefined, so 0). Limit: bodies made after frame 0 are not covered (the swung sword is checked by test).
- Sweeps (TOL 0, 300 frames): constant 94 of 94 (shipwreck flaked once at frame 120 under full CPU load, a rerun is bit-exact; yingYang to 191, both players die), s7 94 of 94 (yingYang to 263), s41 94 of 94. arena, cantilever and dojo re-run on all three after the material fixes.
- Harness: DEVLOG / &devlog, MATDUMP / &mat, devorder.sh, devorder_cmp.py, matcmp.sh.
- Test [590] (15): laserLayer's vertices at three places / radii against Chrome; setNoseShape, stabber's spike, the genetic seeker's offsets write only their vertices; normalBullet / railBullet start turned by Vertices.rotate(PI); a slot's run order; LaunchSite's call order, HVAC's layer, downpour's idle button, staircase's vanishes; cantilever's friction, dojo's mask, arena's two sword masks. Mutants: 14, 13 killed. The survivor: laserLayer's rotate-by-PI site negated again gives the same final vertices in all three test cases and keeps biohazard s41 bit-exact (the spike writes were the cause); it is Matter's operation, so it stays, but it is not shown equivalent in general.
- Suite 5,941 (CHECKS RUN), 0 FAIL; 3DS compile ok.


## TURN 467 (device order on s41 and cycles 900+, materials at frames 60 and 200)

No C bug found; no src behaviour changed. Both audits passed, so the work is the harness reaching further.

- Harness limits found: the C probe stopped at frame 300 (`exit(0)` in cmp_dump) and probeL.js set `S.done` at t = 300, so a window at cycles 900+ saw nothing on the C side and nothing past 901 on the JS side. New: `CMP_FRAMES=N` (C) and `&frames=N` (JS). `&mat=F` / `MATDUMP=F` dump materials at any frame (F was frame 0 only). devorder.sh and matcmp.sh take `SEED=s41` (any seed, labs / final / tlinat included) and `TMO=ms`; matcmp.sh takes `F=frame`.
- Device order, cycles 900-905: s41 94 of 94 levels (92 same, vents and diamagnetism differ in the trace only, both explained in turn 466). Constant seed: 91 same plus the same two; yingYang cannot be compared there: the JS player dies at cycle 792 (m.alive false, simulation.paused) and n-gon's loop stops, the C keeps running. yingYang compared at cycles 740-790 on both seeds instead: same (153 calls).
- Materials at frame 60: 94 of 94 on constant and on s41. At frame 200: 93 of 94 on constant (yingYang NO DATA, same death), 94 of 94 on s41. yingYang at frame 150: same on both seeds. Body counts grow after frame 60 on commandeer, deflect, factory, initial, islands and others, so bodies made after frame 0 are in the check.
- Not covered: bodies that exist only while the player fires or a mob attacks (bullets, bot shots); cycles past 905; yingYang past the player's death on the constant seed.
- Suite 5,941 (CHECKS RUN), 0 FAIL after the headless_test.c edits.

## TURN 467 part 2: the laserLayer rotate-by-PI mutant is not equivalent

Turn 466 reported one surviving mutant: laserLayer's `Vertices.rotate(me.vertices, Math.PI, me.position)` replaced by negating the local vertices. It is not equivalent, and the current suite kills it.

- Arithmetic. Matter computes each turned vertex as `p.x + (dx * cos(PI) - dy * sin(PI))`, with sin(PI) = 1.2246e-16, about 1.10 x 2^-53. That term is more than half an ulp of dx once |dy| > 0.91 x 2^e, where 2^e <= |dx| < 2^(e+1). mobs.spawn's square has its vertices at 45 degrees, so |dy| is about |dx| and the turned offset always moves by one or two ulps from -dx. Whether that survives into the stored vertex depends on the position's size: p.x + offset rounds at p's ulp, which swallows it when |p| is large.
- Measured (probe in a scratch copy, 2000 spawns, the correct and mutant C side by side, every field Matter keeps: angle, position, mass, inertia, four vertices, axes): the mutant's vertices differ in 500 of 500 at the origin, 500 of 500 within 2 px of it, 396 of 500 within 100 px, 25 of 500 within 10,000 px. Angle, mass, inertia and axes never differ (Body.setDensity reads body.area, not the vertices; Vertices.rotate leaves the axes).
- Against Chrome (n-gon's spawn.laserLayer fed the same Math.random stream, 80 of those spawns): the port matches all 80 to the bit (angle, vertices, axes, mass, inertia); the mutant's vertices are wrong in 61.
- Why turn 466 counted it a survivor: /tmp/t466_mut.txt (FAILS 0) came from the first mutant run, before [590] had its two origin checks. With them, the mutant fails both ("laserLayer at the origin", "laserLayer radius 18 at the origin"); the off-origin check at (123.45, -678.9) passes either way, as the numbers above predict.
- No code change. Mutation tally for turn 466 is 14 of 14.

## TURN 467 part 3: fired projectiles (the gun hook)

Probe: `GUN=g GUNAT=5 MOBAT=hopper` (C) and `&gun=g&gunat=5&mobat=hopper` (JS) on `initial`: spawn a hopper at the player + (350, -100), give gun g with 1000 ammo, pin m.angle to atan2(-100, 350) after m.look, hold fire. `allst2.sh` TOL 0 gives the first diff frame; `matcmp.sh` (now exact on every field, inertia included) shows the bullets' materials.

- Nail gun: first diff frame 66, one nail's anglePrev 1 ulp off (J id 77 / C id 33) at the wall hit. The pair rows (separation, normal, contacts, impulses) were equal; the nail's inertia was not: 10.483333333333333 (Matter) against ...334 (C). Matter's Body.setVertices computes it on the unrotated path and options.angle turns the vertices afterwards; the C rotated first.
- Same root, more places: setDensity (Matter's setMass scales the old inertia by the new mass / 6), creation vertices (Matter: translate to the position, Vertices.rotate about it; the C: position + rotated local; new `wshape_createAt`), Bodies.polygon's shape (toFixed(3) path from offset theta / 2, area from it; the C: cos / sin(dir + 2 pi i / n), analytic area).
- Super ball: x1.33 density at spawn (JS: only in isSuperBounce's hit, bullet.js:4110) and frictionStatic 0. Shotgun pellet: Body.scale now moves mass, inertia and stored vertices. Grenades: 16 sides (Bodies.circle(15)), vacuum 20. Wave packet and foam: friction 0.1 (Body.create's). Neutron grenade, mine, flea: frictionStatic 1.
- Result at TOL 0 over 150 frames on `initial`: nail gun, shotgun, super balls, grenades, missiles, laser exact; spores exact until a live-count difference at 120. Bot shots (200 frames): nail, orbital, dynamo, sword bots exact. Controls without firing exact on initial and yingYang.
- Still differing (not fixed this turn): foam 86 (foam-bot 120), mine 41 (1e-14 in y at landing), wave 51 (JS slows the packet there, the C does not; the C's Query.point(mob) is a circle test), drones 6, harpoon 6 (player x 458 vs 460), boom-bot 90 (1e-14), laser-bot 46 (a JS body the C lacks).
- Bad splice found and repaired: an empty `str.replace` pattern wrote 264 MB into src/bullet.c mid-turn; restored from the turn 466 zip and every edit reapplied with asserts.
- Suite 5,945 (CHECKS RUN), 0 FAIL: the three checks that encoded the old super-ball 1.33 and the mine as the frictionStatic default now follow the JS; five new checks (nail inertia, mine / super ball / grenade materials).

## TURN 468: the wave packet's divergence at frame 51

`GUN=3 GUNAT=5 MOBAT=hopper allst2.sh initial` first differed at frame 51 in the hopper (J 76 / C 32), not the packet: JS's hopper flew at 0.66 of the C's speed (0.9^4, four more packet hits). New hook `WVID=id` (C, stderr `WV` lines) / `&wv=id` (JS, window.WV): a packet's position, velocity, slow, cycle, dmgCoolDown and reflectCycle after each step.

Causes, all at the root:
- `Query.point(mob, pos)` was `|pos - mob.position| < radius` over live mobs. Matter tests every mob[] entry (dead ones too, and each takes a dmgCoolDown random), by bounds then Vertices.contains on the stored vertices. Now that, in mob[]'s order.
- `q[i].foundPlayer()` was ported as locatePlayer: no alertNearByMobs, no seePlayer.yes. Same mixup fixed in the needle (bullet.js:4610, :4668) and extruder (:2409). vats s41 diverged at frame 7 from it (a far mob woke in JS only).
- `Matter.Body.setVelocity(q[i], v * 0.9)` wrote velocity only; positionPrev now moves too. Same at neutron slow (:1313), isoWave (:6803), soundBot (:3184), extruder (:2401).
- New `matter_queryPoint_map` / `matter_queryPoint_body` (physics.c): Matter's Query.point. The old helpers used either winding (Matter's Vertices.contains holds nothing on a mirrored level's pieces) and built blocks at pos + local, ignoring the angle. Switched at every site whose JS is Query.point: wave, foam (:4389, :4395), mine launch (:7897, :7907), extruder (:2389), the mine's landing (:2841), hopMother's egg (spawn.js:4402), mycelium (tech.js:5993). The old helpers remain for the needle-stuck, flea, plasma ball sites, whose JS is something else (not checked this turn).
- Bounds: Query.point tests body.bounds first. Left out at first, it made ace s41's wave packet read the velocity of a block JS and C both fling to 1e17 (its vertices collapse to a line, which Vertices.contains holds for every point): C packet at 1e17 by frame 99. Now the vertices' box widened toward the bounds velocity, for bodies, parts, mobs and map pieces.
- b.plasma (the plasma torch, bullet.js:2437): applyForce at path[1] now adds torque for mobs and blocks; setVelocity moves positionPrev; speed read once; a dead mob is pushed as a block (`else if (!isStatic)`), and a static body is not; the damage circle is pushed for every hit (no damageReduction gate). Not compared in the browser (the probe has no field hook).

Result (TOL 0): wave exact on initial (300 frames, constant and s41), office, warehouse, vats, biohazard, factory, soft, ace, stronghold, underpass (200, s41; most also constant). Foam (was 86) and spores (was 120) now exact through 300 on initial, from the same Query.point fix. Nail, shotgun, super balls, grenades, missiles, laser unchanged (exact). Controls: the full sweep at TOL 0, 300 frames, constant random, 94 of 94 (yingYang to 191, where n-gon's page stops), run twice (before and after the bounds test).
Suite [591], 9 checks: Vertices.contains winding, a collapsed shape held only by its bounds, Query.point(body) on a turned block, a packet in a hopper damages it and foundPlayer alerts its neighbour. Suite 5,953, 0 FAIL. Mutants 4 of 4 killed: foundPlayer reverted to locatePlayer, the pos + local body test, Vertices.contains always true, the mob query by radius. (A first mutant run scored the foundPlayer mutant a survivor: its filter dropped every FAIL line containing "play", meant for the sound checks, and "the player" matched.)

## TURN 468 part 2: drones (first diff frame 6) and harpoon (6)

Both runs on `initial` (`GUN=7` / `GUN=9`, `GUNAT=5 MOBAT=hopper`) now match n-gon at TOL 0 through 300 frames, on the constant random and s41; office and vats too (200 frames, both seeds).

Harness, both found here:
- `initial`'s camera was not the C's and not even repeatable in Chrome: on `initial` the probe's "empty first level" is the real one, whose `zoomTransition(1600)` ephemera was still running when the probe rebuilt the level, after a wall-clock number of frames. zoom read 0.8882 or 0.8883 in Chrome against the C's 0.8955 at frame 1, so mouseInGame, the drones' target with no mob locked, differed. probeL.js now drops leftover "zoom" ephemera at the build.
- The game-time timers: probeL.js's cycle wrapper and index.js's cycle() each read Date.now(); when only the second saw the frame due, a frame ran without firing timers (initial's first sneaker at frame 121, once in six runs). One frozen Date.now() per wrapper call now.

Port causes:
- harpoonFire (bullet.js:7760): no recoil (player.force -= 0.035 along the aim, 0.015 crouched); fireCDcycle was 2.5 totalCycles + 15 (n-gon: m.cycle + 5 + 35 fireCDscale (x0.5 isBreakHarpoon) + 60 below 0.05 energy + extraHarpoons; floor kept, every read is `< m.cycle`); the extraHarpoons branch (targets within 450, the rest one requestAnimationFrame apart) was missing. The player x 458 vs 460 at frame 6 was the recoil.
- Bodies.fromVertices for bullets: isConvex ? clockwiseSort : hull (shared with the corpses: `matter_fromVerticesShape`), area and axes from that path, inertia from its centred copy. The harpoon's vertices started one place off (vertices[2] is (30, 2), the grab point; the tip is [1]).
- Body.create's inertia: a `density:` option makes the mass density x area and the inertia at that mass (`bullet_create_density`: harpoon, grapple hook, missile, drone, flea, foam); the C made the body at 0.001 and setDensity'd it, which scales the inertia (1 ulp on the harpoon). _initProperties' second setMass round trip is kept (identity in 200,000 random cases, so its mutant survives as equivalent).
- Body.setAngle on a bullet (`bullet_set_angle`, the harpoon's turn toward its target): the stored vertices and axes turn by the delta about the position (new `wshape_turn`), and part.angle += delta. The C turned local and the next read rebuilt pos + local and took the axes afresh: the frame-10 contact impulse with the hopper was 500 ulps off.
- The harpoon's return: torque += inertia x 0.001 x (rnd - 0.5) when Body.update's angularSpeed < 0.5 (was spin added at once, read from |angularVelocity|); the collision filter cleared a requestAnimationFrame later (was at once, with an invented minDmgSpeed 1e9); `if (target)` steers at a dead target too.
- grabPowerUp (harpoon :2077, grapple :1720): reach powerUp.circleRadius + 50, and a power-up (Bodies.polygon) has circleRadius 0, so 50 (was size + 50); vertices[2] is the stored vertex (`bullet_vertex` now reads the stored vertices for every caller); a caught power-up that was picked up meanwhile stays the caught object (nothing new is grabbed); only the harpoon reads and sets isGrabbed. Office s41 diverged at frame 15 from it.
- harpoon beforeDmg's full-health density is 2.2 x (bullet.js:1929); the C had 2.11, the grapple's figure, with a comment claiming the JS said 2.11.
- Drones: the hit sets velocity normalise(drone - mob) x -20 (into the mob; the C had +20); `dir` is drawn before RADIUS (the C swapped the two randoms: every s41 drone differed at frame 6); a dead or removed target is still steered at until the next look (the removed mob's last position, by its generation, when the slot is taken).

Gun and bot regression (initial, TOL 0): every gun exact through 300 except spores (272) and mine (41); nail, foam, orbital, dynamo, sword and laser bots exact through 200 (foam-bot was 120, laser-bot 46); boom-bot 90. Full control sweep, TOL 0, 300 frames: 94 of 94, run twice this part (after the probe changes and after the last C change).
Suite [592] (11 checks) and fixes to four older checks that encoded the C's errors (harpoon vertex 2 as the tip, retract spin, 2.11, a 300 px grab with size 400) and one that read mob[mobCount - 1] where a random shield can follow the slasher. 5,965 checks, 0 FAIL. Mutants: 10 of 11 killed (drone sign, dead target, removed target's generation, recoil, angle += delta, axes turn, clockwiseSort, retract torque, the 50 reach, the stored vertex); the setMass round trip is equivalent in practice (0 of 200,000 random mass and moment pairs change). The generation and stored-vertex mutants survived the first suite and got their own checks.

## TURN 468 part 3: mine (first diff frame 41) and boom-bot (90)

Both now match n-gon at TOL 0 through 300 frames on `initial` (`GUN=10 GUNAT=5 MOBAT=hopper`; `BOTS=boom-bot BOTAT=1 MOBAT=hopper`), on the constant random and s41. New probe hook `&hook=<base64url JS>`: run once after the build, used here to log Matter.Query.collides at the mine's landing.

Mine, three causes in turn (each one exposed the next):
- Landing (frame 41, 1e-14 in y). The C's mine_do took its collision normal from its own SAT pass and nudged the mine along it by hand. Matter's `Query.collides(this, map)` is `Collision.collides(mapPart, this)`: the map part is bodyA, the axis is the smaller overlap (the body's axes on a tie), and the normal is that axis flipped so it points from the mine into the map; tangent (-n.y, n.x). New `matter_queryCollidesMap` (physics.c) returns those, one hit per map piece. mine_do now follows bullet.js:2820 line by line: `Vector.angle(normal, {1, 0})` is atan2(0 - n.y, 1 - n.x); Body.setAngle(atan2(tangent)) turns the stored vertices (`bullet_set_angle`); the ten-step retry moves by Body.setPosition (a delta on position, positionPrev and the stored vertices, new `bullet_setPosition`); the 100 ms reset check is a game-time setTimeout that re-reads Query.collides and Query.point(map).
- 77 / 112: `mine.arm()` sets `collisionFilter.mask = map | body | mob | mobBullet | mobShield | bullet`. The C had that line as a comment, so an armed mine kept its launch mask, and a welded one kept mask 0 (JS: arm() runs right after the weld's `mask = 0`, so the weld's mask lasts one line).
- s41, 222 ulp: b.mine gives `torque += inertia x 0.0002 x (0.5 - rnd)`, which Body.update turns into spin (torque / inertia x dt^2). The C wrote that spin into angularVelocity at creation. Same mistake fixed in the grapple's retract (`torque += inertia x 0.001 x (rnd - 0.5)` below angularSpeed 0.5).

Boom-bot (frame 90): the pair hopper / boom-bot body (J 76 / C 32 vs J 75 / C 31). Contact vertex x -63.496221600755369 (C) vs -63.49622160075543 (JS), separation 1.3418815695004298 vs ...4245. bot_body built the bot as position + the rotated local path and took mass and inertia from the rotated path. JS's bots are `Bodies.polygon(x, y, sides, r, { angle })` (nail, foam, laser, boom, plasma; dynamo and orbit pass no angle): Body.create places the centred path at the position, then Vertices.rotate about it (dx = v.x - x, so the ulps of x + local stay), turns the path's axes, and takes the inertia from the unrotated path. bot_body is now `bullet_polygon(pos, sides, radius, angle, true)`, which already did that for bullets.

Result (TOL 0, 300 frames): guns 0 to 11 on initial exact except spores (272, open); mine on s41 exact. Bots on initial: boom, nail, foam, orbital, dynamo, laser, sword exact (constant); plasma, sound, missile, boom, nail, laser exact (s41). Guns 0, 3, 7, 9, 10 exact on s41. Full control sweep, TOL 0, 300 frames: 94 of 94 (yingYang to 191).
Suite [593] (11 checks: Query.collides normal and tangent on a floor and a wall, -pi/4 on a floor so no weld, open air, a wall leaning 0.1 rad that reads below -1.5 and welds, eight nail-bots' stored vertices against Vertices.rotate with a control showing the old formula differs at 14 of 32 vertices, the bots' angle and anglePrev) and [123] updated (the mine's spin as torque, the welded mine's category 0 with arm()'s mask). 5,978 checks, 0 FAIL. Mutants 6 of 6: arm()'s mask without cat.bullet, spin at creation, tangent sign, the old bot_body, and the weld's `angle < -1.5` branch dropped (survived the first run; the leaning-wall check added for it) killed by checks; the normal's flip hangs the suite (killed by the 900 s timeout).

## TURN 469: spores (first diff frame 272)

`GUN=6 GUNAT=5 MOBAT=hopper allst2.sh initial` now matches n-gon at TOL 0 through 300 frames on the constant random and s41, and through 200 on office (constant) and vats (s41). Every gun, 0 to 11, is now exact through 300 on `initial`. Four causes in turn, each exposed by the one before:

- Frame 272, seven spores 0.18 px off in y. The hopper (J 76) died at cycle 871. A spore's lock is the mob object: `this.lockedOn && this.lockedOn.alive` is false once that mob is dead, even after its slot in the C's pool is reused. The C read `mob[slot].alive`, so its spores chased whatever took the slot. Now `seek_lockedAlive` compares the slot's generation. The scan (spore :3104, worm :3003, ice IX :3304) has no alive test in n-gon; the C skipped dead mob[] entries. Both fixed. Ice IX also steers at a dead target (`if (this.lockedOn)`), spins by `torque += inertia x spin` (was spin x dt^2 into angularVelocity) and shrinks by Matter's Body.scale (was by hand on local).
- Frame 275, the spores and the hopper's corpse. Spores and worms have `mask: map | mob | mobBullet | mobShield` ("no collide with body", bullet.js:3072, :2941). The C left the default mask, which has cat.body, so its spores struck the corpse. Worms also missed `isFreeze = tech.isSporeFreeze` (every caller passes only `where`) and flagella's 0.0012 thrust.
- Frame 284, the sporangium. Matter 0.18's Collision.collides makes the LOWER id bodyA, and the sporangium takes `stuckTo = collisions[0].bodyA`. When the block it lands on is newer than the pod (here the corpse), bodyA is the pod itself: stuck to itself, it setPositions to its own position + velocity and stays put; on a newer mob it finds no `.alive` and falls with mask map. The C stuck to the corpse and rode it. Ported as `stuckSelf` (stuckKind 6 for a block). A compound block's part is taken as the older body (part ids are not kept), a known limit.
- On the way: `mob_collidesMapOrBody` (the hopper's and nine other spawners' `Query.collides(this, map).length || Query.collides(this, body).length`) and the sporangium's queries were poly_collide over live mobs. Now Matter's: bounds widened by velocity, stored axes, Collision.collides, every mob[] entry (`matter_queryCollidesBodies`, `bullet_queryCollidesMob`).

Regression (TOL 0): guns 0 to 11 on initial, 300 frames, all exact; boom, nail, foam, orbital, dynamo, laser and plasma bots exact through 300. Full control sweep, TOL 0, 300 frames: 94 of 94 (yingYang to 191).
Suite [594], 19 checks: the spore and worm masks, worm isFreeze and flagella thrust, a stale-generation lock falls, the live object is chased, the scan takes a dead entry and then falls, ice IX's torque and dead-target steering, the pod on a newer block (stuck to itself, stays) and an older one (rides it), the pod on a newer mob (unsticks to mask map), and mobs' Query.collides in air, sunk into the floor and against a block.
5,997 checks, 0 FAIL. Mutants 10 of 10 killed: spore mask, worm isFreeze, worm thrust, the lock without the generation, the scan's alive test put back, ice IX's spin into angularVelocity, ice IX's lock requiring alive (survived the first run: the ice moved toward its target either way; the check now fires it away from the mob), both bodyA-lower-id branches, mobs' Query.collides without bodies.
Still open in this area: the radioactive drone's scan keeps an invented alive test and locks by slot (not compared: the molecular assembler's mode 3); about 80 poly_collide sites remain (level.c 44), each a Query.collides that skips Matter's bounds and stored axes; the drone's fractional endCycle; the plasma torch.

## TURN 470: drawing ports (bullet.js, mob.js; simulation.js and tech.js audited)

Drawing work, not comparison work. Every JS draw site in the files with the lowest drawing percentage was read against the C. Result: bullet.js and mob.js had real gaps (ported below); simulation.js and tech.js had none worth porting. tools/measure_port.py was counting wrongly there, not the port missing code.

Ported, bullet.c:
- Harpoon damage aura: `drawDamageAura` (hull stroked twice with lineJoin miter, miterLimit 20, widths 15 and 4, then filled #000) in every `do()` that calls `this.draw()` (ballistic, `do`, return, stuck fall), set at creation by `isHarpoonPowerUp` within 480 cycles; the full-health hit flash ephemera (count 2, live hull, widths 40 and 10). The grapple's hit flash now uses the same miter stroke and fill (count 3). The harpoon's `NOT PORTED` flag is gone.
- Drone: `eatPowerUp`'s count-5 ephemera (3 px line to where the power-up was, a dot of its colour shrinking as size x (count + 2) / 7); the `isDroneTeleport` streak (width 2 x RADIUS, rgba(0,0,0,0.5)). Radioactive drone: the zone disc is drawn with globalCompositeOperation "lighter" and alpha at full precision (it was a plain disc with 2 decimals); the 4 px pickup line.
- Missile: the 80 x 80 targeting square around the mouse (`isTargeting`), the second-blast outline ring (width 4, #000, counts 16 and 14 to 3). Shotgun `isLaserShot`: the muzzle diamond (20 x 10, in the beam's hsl colour) and the beam end kept as made (m.pos + 5000 dir; the C rebuilt it as where + 4985 dir).
- Found while reading, gameplay: grenade fragments and missile fragments passed `targetedNail(pos, n, 40, 1200, 1)`; n-gon's defaults are speed 40 + 10 rnd (drawn after the count's) and damage 1.4. The harpoon's `tech.fragments` nails came from `this.vertices[2]` (the tip), not the centre, and fixed speed 40. The laser mine's three beams started from `position + local[i]`, which never turns; n-gon reads `this.vertices[i]`, the spinning hull.

Ported, mob.c:
- Slow: the hull stroked rgba(0,100,255,0.8), width 15, then filled with the mob's own fill; and `Body.setAngularVelocity(whom, 0)` every tick (the C left the spin). Stun: the half-alpha random fill inside the hull (the three Math.random draws were already made; the fill was not drawn). Ice kill: three rings (radius x 1.2, 0.7, 0.4; time 8, 12, 16), the C pushed one. `pullPlayer`: the `simulation.accelScale` factor on both forces, the beam (width min(60, 2 radius), rgba(0,0,0,0.5)) and the 40 px dot on the player.

Audited, nothing to port: simulation.js dmgNumbers and trails (both ported; the percentage cannot see them), `simulation.draw` (map, body, cons, wireFrame and testing: wireFrame and testing are developer modes; the rest is drawn by main.c's phases), drawCursorBasic and drawCursorCoolDown (main.c's cursor), constructCycle and testingOutput (construction and testing mode, section 3's open keep/adapt/drop list). tech.js: aperture, Majorana fermion, filament's wire (grow dot, time-stop saturation and wire timer, fade), mouth and all-stars are all ported through the canvas.c path API (`cx_*`) or `sim_mobsDrawStyle`; measure_port.py's EMIT_C did not count `cx_fill`, `cx_stroke`, `cx_fillRect`. New flag `--cx` counts them: project drawing 72.0% to 76.1%, player 81.1% to 95.2%, level 71.7% to 75.4%. The default stays as it was so the per-turn figures compare. Also: this turn's mob.c calls to `mob_fillBody` and `mob_strokeBody` moved spawn from 167 to 197 credited emits (66.3% to 78.2%) with no spawn.c change (checked by removing the two calls: back to 167). That +30 is how the tool attributes helper functions, not port progress. Real change, default instrument with the artifact removed: project 1,646 to 1,654 credited emits, plus the six gaps above that the tool attributes elsewhere.

Suite [595], 20 checks (6,017 in all, 0 FAIL): harpoon aura (3 draws in order, none outside the 8 s window, aura then rope on return), the full-health flash (3 draws, none on a hurt mob), missile square and ring (13 ring draws), shotgun diamond, drone eat animation (6 draws), blink streak, radioactive "lighter" disc, slow (spin 0, blue stroke, own-colour fill), stun fill, ice kill rings, pullPlayer (accelScale 2 doubles the force, beam and dot).
Control sweep, TOL 0, 300 frames: see the DONE_CHECKLIST header for the result.
Still open: grapple's `powerUpDamage` hook outline is an open path with miter joins (the C strokes it edge by edge, there is no open-path miter helper); compound-block part ids; radioactive drone's scan; the `poly_collide` sites listed in TURN 469.

## TURN 471: the grapple's open-path miter outline

bullet.js:1486 strokes the open path v0..v4 of the grapple hook twice (25 px "rgba(0,255,255,0.4)", 8 px "rgb(0,255,255)") with lineJoin "miter", miterLimit 30, and n-gon's default lineCap "round", then fills it black. The C drew eight separate round-capped lines, so the joins were round and the translucent stroke was doubled where segments overlapped. New `dq_strokeOpenMiter` in simulation.c builds the stroke as one nonzero union: a quad per edge, a miter wedge (or a bevel past the limit) at each inner corner, a disc at each end.

While porting it: `b_grapple` called rnd() twice and threw the values away. n-gon stores them as drawStringControlMagnitude (1000 + 1000 rnd) and drawStringFlip, and also sets glowColor and powerUpDamage (bullet.js:1446-1458). The C left all four at zero, so the flying rope never bowed, the glow was always the default and the power-up outline was never drawn. b_harpoon carried an invented glowColor and a duplicate powerUpDamage line; both are gone. The number of rnd() draws is unchanged, so no state comparison can move; the level sweep was not rerun.

Tests [595] +6: the corner miter point, the caps, the bevel past the limit, a near reversal, the grapple's fields, the outline as two paths. Suite 6,028.

## TURN 471, part 2: dropped random draws, level drawing residue, index.js input

Dropped random draws. tools/rnd_drop_scan.py lists three kinds of site: a draw cast to (void), a `double x = rnd()` never read, and a JS field set from Math.random() whose name appears nowhere in the C code. After the b.grapple fix it reports 9 VOID and 10 MISSING sites, all accounted for. The VOID sites are draws n-gon makes and never reads: a misspelled variable in level.js (waterFalSmoothlX), turbine's randList1..4 (read only in commented-out code), the video choice, two always-taken `Math.random() < 1`, a one-entry source list, and spawn.js's dead stiffness defaults. The MISSING names live under other names: torqueMagnitude (the laser mine's range sign), tailCycle (the worm's waveCycle), speedCap (the radioactive drone's phase), maxRadioRadius (maxDamageRadius), portFrequency (lookFrequency), drift (simulation.c's death-number ephemera), dropCycle (the drip's f5), _randomColours (temple's tpRandCol), mobType and molecularMode (named the same in other files). b.grapple was the only real loss.

Level drawing residue. The units the measure still showed short (vats 6, tunnel 4, button 3, boost, superstructure, corridor, initial, lock, house) were read draw by draw. Every difference is the measure: a C loop standing for several JS calls, a shared helper credited elsewhere, or a constant rectangle drawn from the decor table, which the measure does not count. Checklist item #40 is closed.

index.js input (src/index.c, new). n-gon's input flags are set and cleared by events: the window's keydown / keyup switch over input.key's codes and the arrows, and the body's mouse buttons. The SDL backend read the keyboard state every frame with W A S D, F and Space fixed in the code, so a saved rebinding did nothing in play, and holding A and ArrowLeft then releasing one behaved differently. Now SDL passes keydown, keyup, mouse button, enter / leave and wheel events, and index.c applies them as index.js does. Differences from the old code that n-gon has: the next / previous gun keys also work while paused or choosing; a wheel event with deltaY 0 switches to the previous gun; mouseleave clears fire; the pause key is ignored during experiment selection. The fullscreen key (O) toggles SDL's desktop fullscreen with input.reset(); Escape leaves fullscreen before it quits. Pointer lock and the inverted mouse modes are not ported. The 3DS keeps its button mapping.

The controls table (index.html:93-165) is on the PC title: the summary opens it, a click on a key cell focuses it (rgb(0,200,255)), the next key goes through input.setKeys (arrows, digits, Minus, Equal and any bound key except fullscreen are refused; key-num binds nothing), reset restores input.setDefault, closing ends the sensing, the testing row stays hidden until the first lore entry. The splash's key letters follow the bindings. The training button (index.html:44) starts a training run. Layout is a stand-in until the splash itself is ported. Screenshot: turn471_title_controls.png. Tests [596], 20 checks; suite 6,048. Control sweep TOL 0: 94 of 94 (yingYang to 191). Mutants 5 of 5 on index.c and the pause check.

## TURN 472: experiment mode, and what comparing it with Chrome found

Experiment mode (PC). src/build.c ports index.js's build object: populateGrid (a card per field, gun and grid tech; a tech is clickable when allowed() or held, and not isInstant unless the JUNK setting is on), choosePowerUp (gun: b.giveGuns(index) with its default 22 ammo packs, a second click takes the gun away with its ammo; field: m.setField, the molecular assembler's mode cycle on a second click; tech: giveTech, then removeTech with its default isLost = true, or the 50 ms flash for an instant tech), updateExperimentText (each descriptionFunction runs once, twice for a disabled card), sortTech, reset, startExperiment, shareURL and openExperimentMenu. The splash's start / training / experiment buttons are in n-gon's bottom-right stack now (the training button was a stand-in at the top left). src/main.c draws #experiment-grid with style.css's three width tiers (285 / 340 / 384 px columns, measured in Chrome 153), the sticky start box with the controls where Chrome lays them out, rows stretched to their tallest card, the REQUIRES: tooltip over a disabled card, the share alert, typing into #sort-input with Enter sorting, and the wheel scroll. Screenshots: docs/turn472_experiment.png and docs/turn472_experiment_chrome.png (same picks). The cards' coloured and bold spans are drawn as plain text; that is the open drawing residue.

The tech array can be reordered. tech.tech is sorted in place by sortTech, and giveTech moves the taken tech to the front (index > 0, not during experiment selection); both orders last for the page's life. techList[] is the array; TECHN(id) reaches a tech by its tech.js index through techPos / techIdAt (152 literal sites converted). sortTech runs V8's PowerSort (src/jssort.c), checked call for call against Chrome 153 (inline limit 15 in this V8). sortKeyword reads n-gon's raw HTML: tools/gen_tech_kw.py records, per tech, where the raw HTML and the C's plain text disagree (TAG, SPLIT) and which keywords sit in a <select> menu n-gon adds when !isLost (MENU: nanoparticles' "+13 energy"); zeitgeist's menu of held tech names is checked at run time. The generator also now takes descriptionFunction over description when a tech has both (diaphragm). tools/js_sort_ref.py records Chrome's order after 11 chained sorts (guntech, fieldtech, damage, heal, bot, energy, duplic, damage taken, defense, allowed, input): all 11 equal. The reference must come from the pristine page: /tmp/brw/ng's index.html loads probe2.js, which starts a game on load (the first reference had m.health 1, n-gon's experiment menu has 0.25).

Faults found by the comparison, all of which also change normal runs:
- 50 allowed() bodies were `return true` (41 marked "complex", 9 arrow functions): AIM-9 Sidewinder, ICBM, every drone, spore, harpoon and explosion tech, CPT symmetry, ship, arsenal, salvo, van der Waals, ... could be offered without what they require. tools/port_stub_allowed.py translated tech.js's bodies.
- 29 allowed() bodies had `build.isExperimentSelection` replaced by `false` (Bayesian, peer review, plasma-bot, holographic principle, rule 30, ...); tech.haveGunCheck lacked its experiment branch (any held gun counts, not only the active one).
- 15 flags tech.js comments out were set: isInstant on bijection, barycenter, Banach space, fine-structure constant, palantír, motion sickness, stationary; isGunTech on UAV, UAV swarm, fault tolerance, surfactant, optical amplifier; isFieldTech on dynamical systems, plasma-bot; isJunk on path integral. tools/check_tech_flags.py: 0 left.
- giveTech's move to the front was skipped as "display order only". It is not: every later loop over tech.tech (random tech, draft pools, removeTech('random')) walks the new order.
- b.convertBotsTo removed every isBotTech tech (35, upgrades and network effect included) as not lost, and gave the new bot back through an index found once; tech.js removes the 12 isBot techs as lost and gives by name each time.
- plasma-bot's remove reset plasmaBotCount outside its `if (this.count > 0)`; its experiment branches (the field cards' selection) are ported.

Tests [597], 9 checks against Chrome: the grid's counts (11 fields, 12 guns, 449 tech cards, 318 disabled), 22 ammo packs, a tech on and off (287 then 281 disabled, isLost), missiles then harpoon (292 then 272 disabled), the 11-sort chain, TECHN after a reorder, giveTech's order and convertBotsTo. The older checks hold positions across giveTech, so the suite runs with techMoveToFront off except in [597]. Suite 6,057, 0 FAIL. Control sweep TOL 0: 94 of 94 (yingYang to 191; run before the plasma-bot remove fix, which no level reaches).
Mutants 8 of 8 killed (haveGunCheck's experiment branch, giveTech's move to the front, convertBotsTo's isBot, removeTech's isLost, the MENU mask, AIM-9's and rebar's allowed(), choosePowerUp's gun branch).

## TURN 473: the pause menu and the build URL

The pause screen is index.js's build.pauseGrid now. build.c generates both sides when n-gon builds their innerHTML (pause key, the grid while choosing, after switchWorlds, after an eject, on a pause sort), so each descriptionFunction runs then and only then, in n-gon's order. Left: the header (PAUSED, "press KeyP to resume", the fullscreen line when fullscreen, copy build URL, performance mode and damage numbers), the simulation variables (toPrecision(4) by the exponent of the rounded value, toFixed through js_toFixedStr, the bots, "initial" or the level, seed, mouse, cycles - 600, velocity, bullets counting the spear's inert parts, power ups, the mob pick list and tiers on levels 1 to 12, "lore disabled" when cheating), the difficulty rows, the active constraints from difficulty 5, the console log as built, the field and each gun ("name - ammo"). Right: the sort row (PAUSE, gun tech, field tech, dmg, dmg, nrg, heal, bot, dup) and the held techs by kind, lost techs struck at 0.4, .pause-eject's techColorCycle when tech.isPauseEjectTech. The details' open state comes from localSettings.pauseMenuDetailsOpen and goes back to it at unPauseGrid. The HUD's #guns, #field, #right-HUD, #health, #health-bg and #defense-bar hide while the menu is up. Screenshots against Chrome at 1600 x 900 match in layout (positions within a pixel or two); the text is drawn plain (n-gon's coloured and bold spans, small-caps, the orb icons' size) and the log box is plain monospace lines. A seam bug found on the way: module rectangles at fractional y left a pixel row uncovered, so the world's cable showed through as dashes; module rectangles now cover whole pixels.

The build URL: the load listener's getUrlVars branch, PC address from argv[1] or NGON_URL. Against Chrome (?&seed=123&gun0=nail%20gun&gun1=missiles&tech0=tungsten%20carbide&tech1=ICBM&molMode=2&field=standing%20wave&difficulty=2): guns 0 and 4, the two techs, standing wave, molMode 2, and tech.tech after the eight 'have' sorts starting seismic wave, ternary, arsenal, salvo. seed and difficulty are not read by n-gon's loader, and are not here.

tools/gen_field_ref.py: the field descriptions' template newlines are HTML whitespace; they had become blank lines in every field card.

Suite [598], 6,066 checks, 0 FAIL. No level sweep this turn: nothing that runs while unpaused changed (the pause-time descriptionFunction draws only happen with the menu, which no level comparison opens).
Mutants 8 of 8 killed (the lost branch, the pause sort's regenerate, the saved details state, the URL's sorts, the toPrecision exponent bound (crashes), hudHideBars, the instant-tech skip after a held 'heals' was added to the test, the empty-URL return).

## TURN 474: coloured and bold text in cards, the pause menu and the console log

Descriptions are n-gon's HTML subset now (strong, em, span with class and style kept; br is a newline; the three entities stay). tools/gen_tech_desc.py and gen_field_ref.py emit it, src/tech_desc_rt.c and the hand ports build it (tech_descriptionMarkup, gun_descriptionMarkup; td_strip gives the plain text the sort, the keywords and the older tests read). tools/check_tech_desc.js against the real tech.js in Node: markup exact 537, plain exact 537, 0 different.

Drawing: textLog_parseCard flattens a description into runs (colour, bold, italic at 0.7 opacity, letter spacing, background, border, padding, line-through, small caps, monospace, font size, float: right); main.c's xr_line draws them (bold and italic sans faces baked at 20 px into font_sans.h). Used by the experiment grid, the pause cards (lost techs: line-through at 0.4), the simulation variables rows (the names coloured, bot lines, JUNK, the coupling span) and the pause console log (monospace runs, dots). `.no-box` is honoured (bot lines).

Not drawn: text-shadow and animations (cloaked, flicker, alt, invulnerable), the wavy underline (straight), the bounce of colour-choice letters (static), absolutely positioned console dots. Underline and line-through offsets are estimates (0.106 em, 0.259 em), not yet fitted to Chrome pixels. A float's children are laid left to right as one box; two adjacent floats on one line would merge into one box.

Suite 6,069 checks, 0 FAIL; mutant (no-box ignored) killed. No level sweep: no gameplay code changed. tools/check_3ds.sh ok (28 files).

## TURN 475: underline and line-through rows pinned to Chrome 153; allowed() audit

Decorations. The first fit (8x device scale) blurred Chrome's snapping; at device scale 1 the rows are constant across the line box's fractional top. Rule (tools/fit_decor.py, 0.05 px steps, 8 to 24 px, Arial and monospace): thickness max(1, floor(px/10)); underline top = baseline row + 1 (+2 above 20 px); line-through top = baseline row - T, T = 3 at 8 px and +1 at 10.05, 12.75, 16.05, 18.25, 21.55, 23.75 (monospace: 10.05, 12.4, 15.65, 17.8, 21.05, 23.35). Baseline row = floor(base): 89 of 100 measured line boxes (tools/fit_baseline.py searched ascent/descent rounding, half-leading floor to 1/64 and the snap; best 11 misses), the rest one row off. Measured with Liberation Sans standing in for Arial. Not pixel-compared in the suite (drawer code).

allowed(). tools/audit_allowed.py lines every tech's allowed() in tech.js against its C body (543 techs). Three differed: filament, pair production (!localSettings.isHideHUD) and tinker (!localSettings.isJunkExperiment) were hard-coded to their defaults; now read the flags. All else equal (field indices, haveGunCheck, costs, research counts). Suite [599] (2 checks), mutant (tinker back to true) killed. 6071 checks.

## TURN 476: Blink's baseline rule recovered; turn 475's two items re-checked

Baseline. Read Chrome 153's layout directly (an empty inline-block's rect gives the layout baseline; an inline span's rect gives the ascent and descent) besides the pixels:
- the painted glyph baseline row is round(layout baseline): 1215 of 1215 line boxes;
- layout baseline = line top in LayoutUnits (CSS top as float, floored to 1/64) + floor(trunc((LayoutUnit(line-height) - 64 (A + D)) / 2) / 64) + A. The leading halves by integer division (toward 0), which is what turn 475's floor got wrong on negative leading;
- A and D are SkScalarRoundToScalar of the hhea values (Liberation Sans 1854 / 434, DejaVu Sans Mono 1901 / 483, per 2048) at the font cache key's size, (unsigned)(px * 100) in float, not at px: fresh pages give ascent 15 at 17.1287 and 17.13 (the float product puts 17.13 in key 1712), 16 at 17.131. Turn 475's 11 misses were sizes just over an x.5 ascent.
Result: 1214 of 1215 random line boxes (Arial and monospace, random size, line-height and fractional top). The one miss (17.1287 inside a page of 405 sizes) is the cache's order effect: within one page the first size seen in a key's bucket can set the metrics. Not modelled; no two card sizes share a bucket.
Decorations, re-measured at every key size 8.00 to 24.00 (3,202 sizes): line-through top = baseline row - ceil(A / 3 + max(1, S / 10) / 2 - 0.5) at the key's size S (turn 475's step table was 0.02 to 0.04 px late at every step: 10.05 for 10.01, 12.75 for 12.71, ...); underline top = baseline row + max(1, ceil(max(1, px / 10) / 2)) (Blink's ComputeUnderlineOffsetAuto gap, at the unquantized size: 20 px gives 1, 20.0004 gives 2); both max(1, floor(px / 10)) thick. 3,201 of 3,202 (miss: monospace 23.34, one row, 0.0003 from the edge, outside every game size). At the 14 real sizes (card 11.0989 / 13.0125 / 14.352, pause 12.064, lost-card 14.144, titles 15.5384 / 18.2175 / 20.0928, console 0.85 em monospace 9.4341 / 11.0606 / 12.1992, text-log 19.2, 10.25) Chrome and the C agree on both rows and the thickness: 14 of 14 (tools/pin_card_decor.py).
Code: ui_logic.c (ui_blinkBaseRow, ui_blinkAscent / Descent, ui_strikeRows, ui_underlineGap), used by every xr_line caller (card descriptions, pause rows, console log, lost cards) and the lost card's title strike. Glyphs are now drawn on the snapped row, as Chrome paints them. Suite [600] (4 checks, 27 line boxes pinned from Chrome); 3 mutants (floor division, raw size, raw size in the strike) each killed.

allowed() re-check. Turn 475's audit read only `allowed() { ... }` bodies: the 30 techs written `allowed: () => expr` were never compared (it fell back to the next tech's block for NFT). Fixed in tools/audit_allowed.py; the comparison also folds field names (m.fieldUpgrades[m.fieldMode].name to the index), b_ / tech_ calls and player.scale. 544 techs: 536 identical, 8 differ only by constants the C writes out (this.cost 2 / 1 / 2 / 2 for exponential growth, holographic principle, invariant, affine connection; this.removeAmmo 30 for rebar and maul, smelting's removeAmmo() inline with TECHN(360) = smelting) and aberration's `!tech.isArchetype`, which nothing in n-gon sets. A strict mode (STRICT=1: parentheses, case and literals kept) was read by hand: no other difference. No new bugs; turn 475's three flag fixes stand.

## TURN 477: card line tops at Blink's layout positions, and 223 descriptions that had lost their markup

Measured: n-gon's own page (reference/ngon-baseline) in Chrome 153 at 1600 x 900, the experiment grid open, a 0 x 0 inline-block at the start of every text line (tools/xg_chrome_probe.py). The C dumps the same quantities (NGON_XG_DUMP; tools/xg_compare.py).

Before: every card's border box was 1 px low (the C put the margin box's top where the border goes: .card-text's margin-top -1px moves the border box up, not the margin box), lines drifted by 16.769 - 16.765625 per line, and the 0.5em padding was not floored. Now xg_cardH and xg_drawCard use Blink's lengths: the line-height in LayoutUnits rounded (16.76896 -> 16.765625), the padding floored to 1/64 (5.54944 -> 5.546875), the border box at row bottom - (margin box + 1), its top border clipped by the module's overflow: hidden when the card is the row's tallest. Each line box is the union of the root inline box and every run's inline box (ui_blinkInlineBox: its own font's ascent / descent and half-leading); floats are outside it. A 92% span makes a line 17.765625 tall (nitinol, 4 more techs).

Result, 472 cards: border tops 472 of 472 to the LayoutUnit, title rows 472 of 472, description rows 467 of 472 cards (921 lines). The 5 left are cards the C draws empty: prototypes, Unified Field Theory, zeitgeist, shotgun shell, nanoparticles (their descriptionFunction builds a <select> through tech.inputHTML; not ported). The lost cards of the pause menu use the LayoutUnit line-height too. Only the 285 px tier (W <= 1709) is reachable: the PC window is 1600 x 900.

Found on the way: tools/gen_tech_desc.py read only backtick descriptions, so the 225 double-quoted ones (197 with markup: every bot, block, dark matter, ... card) fell back to the stripped techList text and were drawn without bold or colour. The generator reads them now; the new TD_TEMPLATE entries were spliced into src/tech_desc_gen.c (a full regeneration would undo hand edits made since turn 310). tools/check_quoted_desc.py: 223 of 223 equal to the browser-side conversion of tech.js (the other 2 have a descriptionFunction, which wins). Turn 474's "537 of 537" covered only what the generator emitted. Also: make does not rebuild tech.c when tech_desc_gen.c changes (it is #included); touch src/tech.c.

Suite [601] (2 checks); mutant (the inline box's descent without its leading) killed.

## TURN 478: the pause menu's right column against Chrome 153

Same method as turn 477 on n-gon's pause menu (build.generatePauseRight): a new game, nail gun and missiles, the techs given and lost, simulation.paused and build.pauseGrid(), then a 0 x 0 inline-block per text line (tools/pg_chrome_probe.py). The C takes the same list (NGON_PAUSE_TECHS, a comma list, "-name" loses it; NGON_AUTOPLAY_PAUSE=1) and dumps the same rows (NGON_PG_DUMP; tools/pg_compare.py).

Found: the .sort box was 48.2 (a rounded Chrome reading); Chrome lays it out at 48.15625, so every card below sat 0.044 px low. That crossed a rounding edge for the first card's first description line (C row 92, Chrome 91.47 -> 91). ui_pauseSortH derives the value from Blink's rules: border 2, the 0.1em padding floored to 1/64 (2.078125), two line boxes of 21. Each line box joins the strut (20.8 px, line-height 100%: ascent side 17) and the 15 px inline-block buttons (font 10.4 px, line-height normal 11, border and padding 1, baseline 11 below the top). Everything else already matched: turn 477's card rules (margin -1, LayoutUnit line-height and padding, union line boxes) and the lost cards' LayoutUnit heights.

Result: sort box exact; set 1 (the C's old picks: fragmentation x2, lost ricochet, tungsten carbide, ICBM, nail-bot) has 5 of 5 cards exact in border top, title row and every line row. Set 2 (nitinol's 92% span, MACHO, liquid-propellant, ternary, dead reckoning, Higgs mechanism, anti-shear topology, Pauli exclusion, arsenal, integrated armament, ICBM x2, two lost) has 13 of 13. Only the 1600 px tier was checked (the window is fixed).

Suite [602] (1 check). Mutants: the button's descent term dropped, killed; the hhea lineGap term dropped, equivalent (it rounds to 0 at 10.4 px).

## TURN 479: the pause menu's left column against Chrome 153

Same method as turns 477-478 on build.generatePauseLeft (tools/pgl_chrome_probe.py, tools/pgl_compare.py; the C: NGON_PGL_DUMP, with NGON_PG_OPEN=1/0 to open or close every <details> and NGON_PG_DIFF=n for the difficulty, its two constraints named "constraint one / two" on both sides).

pg_left was laid out from rounded readings (74.3, 16.8, 20.7, fs * 0.35 baselines). Rewritten from Blink's rules:
- header: padding 8; line 1 is only floats and a <br> (one strut line, LayoutUnit line-height); lines 2 and 3 are a checkbox (margin 3 3 3 4, 13 px, baseline on its border-box bottom, so 16 above and 3 below) plus a 1.15em label, union line boxes of 20.765625; module 74.296875. PAUSED's #678 box is the float's own box (top of line 1, one line tall), not a centred 1.15em band. The build URL button floats right at line 2's top, 18 tall (border 1, padding 1 6, line-height normal 14), text baseline 13 down and 7 in. Labels sat 2 rows high before (by + 11 against Chrome's line top + 16).
- summaries: one line at the details' line-height: 140% in simulation variables (16.890625), the module's elsewhere (16.765625); was 16.8 for all.
- simulation variables: rows at the LayoutUnit 140% (16.890625; was 16.8896 unrounded).
- difficulty parameters: rows of two lines at 130% (15.6875), padding 7 0, margin -5 0; the " " placeholders of absent rows make no line (box 16 with none; the C drew a phantom empty line).
- active constraints: the module's line-height (was the 140% of the variables).
- console log: Blink sizes monospace by its 13 / 16 ratio, so the nested 0.85em module is 8.3317 px, not 10.25, at 139% (11.578125 a line; was 16.89).
Results (every module top and height exact to the LayoutUnit, every text row equal): open with the C's default picks 32 of 32; all closed 23 of 23; open at difficulty 6 (six rows, the constraints module, five bot rows) 37 of 37; open at difficulty 0, 32 of 32. The field and gun cards below already matched (turn 477's rules).
Not compared: horizontal positions, the fullscreen line (fullscreen cannot be entered headless), the coupling and mob-tier rows (one more 16.890625 line each, same rule). Seen in the screenshots, left for later: the difficulty rows and some header text are drawn plain where n-gon colours them (TIER, damage, constraint); the pause cards' titles are bold in Chrome.
Suite [603] (2 checks); mutant (an empty difficulty box given a line) killed.

## TURN 480: pause text styling, the five select cards, a resizable window

Styling: difficulty rows are n-gon's markup (TIER / damage / constraint coloured, constraint rgb(141, 23, 88) added to LOG_CLASS); the header "press P" and fullscreen em are italic at alpha 0.7, FULLSCREEN bold; card titles bold (gun " - ammo" tail regular). Checked on a difficulty-6 screenshot; layout unchanged.

Select cards (tech.js ids 103, 177, 227, 252, 345): descriptions hand-ported in td_hand; the menu is `{sel:ID}` in a float:right span, options in td_selSpec(id) (LogRun text holds 128 chars; inline options looped xr_text forever, fixed with the table and a missing-brace guard). Chrome <select> measured (tools/sel_probe.py): 16 px tall at the line top, width ceil(widest option) + 22, 1 px #333 border, radius 6, #efefef, text 5 px in, chevron 9 px from the right. Experiment grid at 1600: border tops 472/472, title rows 472/472, description rows 472/472 cards (was 467). Pause menu with the five: 7/7 cards. CSS circle colours in descriptions (gun 0,80,218; field 0,204,255; tech 145,107,255) replace the game orb colours.

Resizable window (SDL_WINDOW_RESIZABLE, NGON_WINDOW=WxH, SCR_W/H follow the window each frame). Tiers verified against Chrome at 1800 and 2000: experiment grid border tops 472/472, title rows 472/472, description rows 471/472 (tech 189 line 2, 1 px, both tiers; likely the font-cache-order residual).

Found: the pause right column sat 2 px (sort box) / 1 px (cards) left of Chrome; sort buttons 1 px low and wrongly scaled at 340/384 (Chrome re-wraps: 6+3, 8+1, 9 on one line = 48.15625 / 48.15625 / 27.15625). Fixed; pause right column at 1600 / 1800 / 2000: sort box exact, borders 5/5, line rows 5/5, one title row 1 px off at 1800.
Not done: select popups and clicks (display only); inline {orb:...} icons other than tech/field/gun use game colours, advances unmeasured; pause left column at 1800/2000 (pgl_compare crashes on the C dump format); fullscreen header line; camera behaviour on resize (setZoom) unverified.
Suite [604] (2 checks, 6,082 total, 0 FAIL); mutant (float: right -> left) killed.

## TURN 481: the <select> popups and their onchange (tech.inputHTML)

Source, not guesses: on Linux Chrome draws a select's popup as a page Blink writes itself. InternalPopupMenu::WriteDocument (internal_popup_menu.cc),
list_picker.js, list_picker.css, picker_common.js/.css were read at tag 153.0.8010.12 (raw.githubusercontent.com/chromium/chromium) and the
popup document rebuilt and run in Chrome 153 with each real select's config (tools/sel_popup_probe.py, tools/sel_popup_doc_probe.py).
- Options are 24 px rows (the min-block-size the C++ injects); the list has 1 px rgb(118, 118, 118) borders and at most 20 rows (size=20, 482 px). It opens below the anchor (the menu list's rounded border box) unless there is less room below than above. Width = max(anchor, list); the selected option is scrolled to the bottom edge (scrollIntoView(false)).
- paddingStart = ClientPaddingLeft = 0 + LayoutThemeDefault::PopupInternalPaddingStart 4. This also explains turn 480's menu-list width: 22 = 1 + 4 + (1 + 15 arrow) + 1.
- Colours: rows use the select's background (#efefef) and text colour; the selected row is rgb(25, 103, 210) with white text.

Behaviour, from Chrome 153 with real events (/tmp/t481 bubble2.py, bubble3.py, outside.py, toggle.py, detached.py) and from list_picker.js for mouse events inside the popup, which playwright cannot send:
- mousedown opens the popup, and the click still bubbles to the card's onclick (pauseEjectTech).
- In the experiment grid that click runs choosePowerUp, which rewrites every card's innerHTML. The select and its popup are gone at once, so no popup there; the click is only a card toggle.
- Mouse: hover highlights (no change event); mouseup on an option picks it.
- Keys: Enter or Tab picks; ArrowUp/ArrowDown move a provisional pick (shown in the menu list); Escape or any outside mousedown cancels. A cancel commits a provisional pick. The outside mousedown also reaches the page.
- A second click on the select closes it; a third reopens it. A wheel outside closes it. Keys and keyups go to the popup, so P does not unpause.
- A pick fires change only for a new option, then mouseup (mouse only) and click on the select, which bubble to the card. When the onchange rebuilt the right column (prototypes, shotgun shell) that click is not delivered.
- The option values: nanoparticles 0 1 2 5 3 4 6 7 8, zeitgeist "null" then names, Unified Field Theory the index, prototypes and shotgun shell the names.

C: main.c selpop_* (events run before index.js's listeners and before the Escape-quits check), ui_logic.c ui_selectPopupRect, tech.c tech_selectInput / td_selSetSelected, build.c serialRight (a rebuilt right column = the select left the document), rd_ui_clip, and NGON_AP_EVENTS (scripted mouse and key events in autoplay).

Results:
- Three popups (zeitgeist, Unified Field Theory, nanoparticles): anchors 3/3 and window rects 3/3 equal to Chrome's.
- Pixels: border, background and highlight rows equal; every option's baseline row equal. Descender depth and 1 px antialias columns differ (the renderer's glyphs, as on every card).
- Events: 10 scripted cases (mouse pick, arrows + Enter, arrow + outside click, hover + Escape, second / third click, Unified Field Theory, same-option pick, P while open, prototypes rebuild) behave as Chrome did.

Found on the way: on paused frames the canvas was not copied to the screen again, so the pause grid was drawn over its own last frame. A closed popup left pixels behind, and the 0.4-opacity lost cards were drawn over themselves each frame. While the pause grid is shown, the kept canvas is now recomposited first (rd_canvas_show). Other paused screens (drafts, level info, the death fade) still draw over their last frame; they were not changed.

Not done: tech.inputHTML's buttons and sliders (reserve, preserve; inverse, proportional, rifling). tech_desc_gen.c drops their <button> / <input> tags, so those cards show bold text and no control. Type-ahead matches one character (Chrome also takes a typed prefix within 1 s); Home / End / PageUp / PageDown; the menu list's pressed or focus look; the 3DS (its pause screen is the list).
The popup's wheel scroll uses the page's wheel unit, deltaY 1 a notch. The pause columns and the experiment grid use the same unit, so they scroll 1 px a notch; this looks like an older bug.
Suite [605] (4 checks); mutant (21 rows instead of 20) killed.

## TURN 482: tech.inputHTML's buttons and range sliders

Controls ported: reserve / preserve (<button>, onclick spends ammo / heal and rewrites the orb label) and inverse / proportional / rifling
(<input type="range" class="tech-slider">: oninput sets the trade-off and rewrites its labels; onchange build.generatePauseLeft()).

Markup:
- tech_desc_gen.c dropped both tags. They are now markers: {btn:name:class:label} and {rng:name:min:max:step:value}, the slider on its own line (it is display: block). The same rule is in tools/gen_tech_desc.py and tools/check_tech_desc.js.
- The generator had build.isExperimentSelection as 0, so a selected reserve / preserve in the experiment grid took the paused branch. Now the real flag.
- Node: markup 537/537 and plain text 537/537 exact.

Painting:
- Rules from NativeThemeBase (native_theme_base.cc at 153.0.8010.12): button fill on the rect inset 0.5 with radius 2, 1 px stroke. Slider track 8 thick, centred, inset 1 px, radius clamped to 4, the value part clipped at thumb_x + 4, a 1 px stroke. Thumb a 16 px circle inset 0.5.
- Colours from Chrome's pixels (tools/ctl_probe.py):

  | | fill | border | value / thumb |
  |---|---|---|---|
  | button normal / hover / pressed | #efefef / #e5e5e5 / #f5f5f5 | #767676 / #4f4f4f / #8d8d8d | |
  | slider normal / hover / pressed | the same | the same at 50% (solved from two blended edge pixels: a = 0.50) | #0075ff / #005cc8 / #3793ff |

  The thumb hovers only under the mouse itself.
- Geometry: the track paints on the border box, both edges rounded (1368 to 1554 at 1600 px). The thumb sits on the content box at round(left + fraction × (width − 16)).
- Antialiasing: ctl_paintRR gives Skia-like coverage (4 × 4 samples a pixel).

Layout, measured without markers (tools/lines_probe.py: the marker probe adds a line next to a block):
- slider = a 22 px block (margin 2, 16 + 2 border), width 70% of the card's content box, margin auto.
- button = UA 13.333 px font, padding 1 / 6, border 2: its line box is the union of the strut and the button's box (15 above the baseline, 6 below).
- Result: card tops 5/5 and description baselines 10/10 equal to Chrome. Slider pixels within 8 levels: 98.4 to 98.8% (the rest is the thumb's antialiasing, worst 42). Button outside its label: 96.3 to 96.7%.

Behaviour, from Chrome with real mouse events (tools/slider_drag_probe.py):
- A press on the track centres the thumb on the mouse at once. A press on the thumb moves nothing until the mouse moves.
- Every move centres the thumb (Blink keeps no grab offset); the value snaps to its step.
- input fires per new value, then change (only if the value moved) and click on release. A drag past the end clamps.
- A button clicks only when released on itself.
- The C ran the same 8 cases through NGON_AP_EVENTS with the same values and order.
- Labels after a real drag in Chrome (rifling 1.2: 1.2x bullets, 1.29x spread; inverse 1.7: 0.59x energy, 1.7x fire rate) equal the C's. The card's text is rebuilt in place (build_refreshPauseCardDesc), not the column.

Found:
1. All card text is drawn 1 px above Chrome's. The C computes Chrome's baseline row (227.86 rounds to 228, same in both), but rd_sans_text puts glyph bottoms at argument − 2, where Chrome has row − 1. Last ink rows: C 226 / 243 / 302 / 319, Chrome 227 / 244 / 303 / 320. Turns 476-480 compared computed rows, not pixels.
2. Card borders are 1 px high when the card-text top's fraction is 0.5 or more: the C truncates where Chrome rounds (border 258.64: C row 258, Chrome 259).
3. Makefile: tech_desc_gen.c (#included by tech.c) was no prerequisite, so editing it rebuilt nothing. The game binary had no header prerequisites either. Every #included file is now a prerequisite of all three targets.
4. The inline orb rows are not Chrome's: 11 or 16 small overlapping circles in Chrome, at most 6 large ones in the C (already open).

Not done: the slider's keyboard (arrow keys on the focused input); focus rings; the 3DS (its pause screen is the list).
Suite [606] (4 checks, 6,090 total, 0 FAIL); mutant (the generator's !0 back in reserve) killed.

## TURN 483: text and borders on Chrome's pixel rows

Root causes (both found turn 482):
1. Glyphs. Card text at 11.0989 px scales the 20 px atlas (sc = size / 20). The glyph rect (pen + x0·sc, baseline + y0·sc, w·sc, h·sc) went to SDL as floats and the software renderer truncated it, so a glyph's last ink row landed at baseline − 2. Chrome's is baseline − 1. Example: "x" (y0 −11, h 11) at baseline 228 spans 221.90 to 228.00: truncated, last row 226; both edges rounded, 227 = Chrome.
2. Boxes. Blink pixel-snaps a box as left = round(x), right = round(x + w) (ToPixelSnappedRect). rd_ui_rect truncated x and w, so a border at 258.64 drew on 258 (Chrome 259).

Fix: one helper, ui_snapSpan(a, len) = [round(a), round(a + len) − round(a)] (ui_logic.c), used by face_text for both glyph axes, by rd_ui_rect (SDL and 3DS) and by rd_ui_roundRect. Shared edges now land on one pixel, so no gaps or overlaps between adjacent boxes.

Fallout fixed:
- Module backgrounds were drawn at floor(y) / ceil(h) to hide truncation gaps. With rounding they covered the previous card's bottom border. The floor / ceil went (xg_drawCard, both pause-left rects).
- Select box text (T+13) and popup rows (ry+17) had a hand +1 to make up for the truncation. Now T+12 and ry+16; pixels unchanged.
- HUD baselines were a hand formula ((lh − (A + D)) / 2 + A = 103.76) that truncation used to put on Chrome's row. With rounding it went 1 px low. The HUD now uses ui_blinkBaseRow (turn 476) on Chrome's line boxes: #field 23 px, line-height normal, box 27 (21 + 5 + 1), top 45; #guns 23 px / 27.6 px rows at 82 and 109.59; #right-HUD 20 px / 24 px lines at 15 and 39.
- NGON_AUTOPLAY_PAUSE=hud: gives the autoplay techs and guns without pausing, for HUD screenshots.

Results (baseline row per text line, the 30%-dense row, C against Chrome 153; before = the turn-482 binary):

| screen | before | after |
|---|---|---|
| pause right cards (7 techs) | 1/12 | 12/12 |
| experiment grid (1600 px, open) | 10/106 | 90/106 |
| pause left header + rows | 2/17 | 17/17 |
| pause left rows, right half | 3/10 | 10/10 |
| pause left cards | 1/11 | 8/11 |
| slider cards (turn 482) | 1/9 | 7/9 |
| button cards (turn 482) | 0/6 | 6/6 |
| pause card border rows | 2/5 | 5/5 |
| experiment grid horizontal border rows | 17/34 | 34/34 |
| select boxes (zeitgeist, UFT), popup rows | equal | equal |
| HUD: field 65, guns 102 / 130, right HUD 33 / 57 (bottom rows) | field equal, rest not measurable (no hud mode) | all equal |

The misses left: the 16 experiment-grid lines and 3 left cards are rows with inline orbs (the C's orbs are bigger, open) and title circles. The 2 slider lines are short italic runs whose 30% row falls on glyph shape, not baseline; by eye the baseline is the same.

Still different: glyph shapes. The 20 px atlas scaled with nearest sampling gives taller ascenders and descenders and wider spacing than Chrome's native rasterising at 11.1 px. Fix: rasterise at the real size (per-size atlas or FreeType with light hinting).

Suite [607] (2 checks, 6,092 total, 0 FAIL); mutant (ui_snapSpan right edge truncated again) killed.

## TURN 484: Chrome's own glyphs at each real size

How Chrome 153 draws text on this machine (each step measured against its pixels; tools/chrome_text.py reproduces the chain):
- Font: Liberation Sans (CSS.getPlatformFontsForNode). fontconfig says unhinted, grayscale, so Chrome uses no hinting and subpixel x positioning.
- Size: Blink's font-cache key, size x 100 truncated in float32 (ui_blinkFontSize, turn 476), given to FreeType in 26.6. 11.0989 px is made at 709/64, not 710/64.
- Advances: FreeType's 16.16 linearHoriAdvance at that size. Summed as floats and floored to LayoutUnits they give 1,862 of 1,863 measured glyph positions (21 sizes, an 87-glyph line).
- Subpixel x: 4 bins, rounded by 1/8 (x + 0.125 and x + 0.25 drew alike; x + 0.875 is the next pixel's bin 0). Each glyph's bitmap is made at its bin offset, not shifted afterwards.
- Outline and raster: FreeType's 26.6 points, implied midpoints by integer halving, filled by Skia's path rasteriser. FreeType's own renderer and plain float outlines both missed (the H's cap row: Chrome 118, FreeType 153, float path 181).
- Mask gamma: Skia's SkMaskGamma correcting table, contrast 0.2 and exponent 1.2 (chromium skia/BUILD.gn, Linux), one of 8 tables picked by the text colour's luminance level ((r*54 + g*183 + b*19) >> 8 >> 5). #222 is level 1, not 0.
- Starts: a text fragment starts on a LayoutUnit (5.3 px drew from 5.296875). Every element boundary (colour span, <a>, <b>, <em>) starts the next fragment at the previous one's width ceiled to a LayoutUnit (5 of 5 probes, element boxes and glyph ranges).
- Result on a probe page (5 colours, 3 sizes, 4 start offsets, 80-glyph lines): every glyph pixel within 1 level of Chrome.

Port:
- tools/make_font_exact.py bakes every (size, style) the UI draws (82 faces, from NGON_FONTLOG=1 over the screens) into src/font_exact.h: 4 bitmaps a glyph (one per bin, pre-gamma coverage, cropped) and 16.16 advances. 1.8 MB of masks, an 8.6 MB header. It needs freetype-py and skia-python (tools only).
- render_common.c: exact_face() finds the face by cache-key size and style. exact_text() starts the pen on a LayoutUnit, takes each glyph's bin bitmap at its whole pixel and the rounded baseline row, and moves by the 16.16 advance. rd_sans_width_st / rd_sans_width return a fragment's width ceiled to a LayoutUnit; rd_sans_adv_st / rd_sans_glyph_st are the unceiled, unsnapped forms for glyph-by-glyph runs (letter-spacing, small caps, button labels). Sizes not baked fall back to the scaled 20 px face.
- ui_logic.c: ui_maskGamma (equal to the Python table in all 8 x 256 entries), ui_maskLumIndex, ui_glyphBin.
- render_sdl.c: one texture per (face, luminance level), alpha through the gamma table. The 3DS keeps plain coverage (no gamma; lower detail is allowed there).

Stand-ins found and replaced:
- Card text colour #222 (titles, descriptions, lost cards, the button label default). Chrome's computed colour is rgb(0, 0, 0): the cards inherit body's black, buttons use buttontext.
- Font sizes rounded to whole pixels: card titles (16 for 15.5384), lost-card descriptions, and the pause left column (header, PAUSED, FULLSCREEN, copy build URL, rows, constraints, REQUIRES). Now the real sizes.
- The lost card's title was regular; .grid-title is font-weight 600 (bold).
- Title x was icon + 0.6em. build.*TechText puts the template's spaces after the icon: a 1.5em circle (as a LayoutUnit) + " &nbsp; " for field, gun, tech and JUNK cards; the instant ring (1.15em + two 0.18em borders snapped to whole pixels: 14.75 / 18.953125 / 20.5 px measured) + " &nbsp; "; tech + gun / field and skin-upgrade icons are position:absolute (no advance) + 5 "&nbsp; " pairs; skins 4 pairs. The name's <a> starts on the next LayoutUnit.

Results (text pixels: darker than 200 in either image; within 4 levels / exact; before = the turn-483 binary):

| region | turn 483 | turn 484 |
|---|---|---|
| pause right cards (7 picks) | 26.7% / 18.1% | 74.4% / 45.2% |
| pause left column | 19.0% / 16.3% | 73.9% / 46.0% |
| experiment grid, card rows 1-5 | 38.7% / 16.6% | 85.2% / 41.3% |
| experiment grid, whole | 13.8% / 5.9% | 29.3% / 14.2% |
| slider / button cards | 46.7% / 41.9% | 69.7% / 53.8% |
| body text lines only (grid + pause), within 1 level | 3.7% / 5.5% | 82.0% / 81.1% |

Baseline rows: pause right 12/12 to 11/12 (one italic grey line: its pixels are within 5 levels, the 30%-density detector splits the run at 299 vs 301), grid 90 to 91 of 106, left cards 8 to 10 of 11, left rows 17/17 and 10/10 unchanged.

Still different (not glyph drawing):
- Experiment grid: the selected and disabled tech cards' background colours differ from Chrome's, so every anti-aliased pixel on them differs too (the grid's lower rows).
- Inline orbs and title icons (open since turn 477).
- The pause sort buttons' labels (heal / BOT / DUP) are styled differently.
- The text-log console (monospace, 19 px face scaled) and canvas text in the world are still scaled bitmaps.
- A fresh Chrome run picks different select values for the same picks (foam effect), so the select card's pixels compare against a different option.
- The turn-478 probe's 0 x 0 markers after each title make the first description line start one space later in its screenshots (g_pause, g_sel). Its baselines are unaffected; pixel checks now use tools/pause_clean_shot.py.

Suite [608] (4 checks, 6,096 total, 0 FAIL); mutant (ui_glyphBin without the 1/8 rounding) killed.


## TURN 485: the experiment grid's selected and disabled card backgrounds against Chrome 153

Capture: /tmp/t485/cap.py (playwright, Chrome 153, 1600 x 900): `build.choosePowerUp` for gun 0, field 2 and the first three enabled plain techs, as the C's NGON_AUTOPLAY_EXPERIMENT does, then getComputedStyle plus a screenshot.

What Chrome does, and what the C did wrong:
- Every module carries the inline `hideStyle` ("height:auto; border: none; background-color: transparent;"), so the module paints nothing: above a short card the grid's #aeb6c2 shows. The C filled the whole module with the card (or selected) colour.
- Selected `.card-text` backgrounds are hsl() values. Chrome computes tech 253/100/84% = rgb(191,173,255) (hover 179,158,255), gun 218/100/81% = (158,194,255) (hover 133,177,255), field 193/100/75% = (128,227,255) (hover 92,220,255). The C had tech red 184 / 171, gun green 193, field green 223 / 214. `ui_gridSelectedColor` holds them.
- `.experiment-grid-disabled` is opacity .35 on the module: one group blend over the grid, not per-element alpha. A card (250,252,253) becomes (200,206,214), the #444 border (136,141,149), black text (113,118,126). The C layered module, border and fill at .35 each, so the interior came out (186,188,193). Now every colour drawn inside a disabled card is pre-mixed with the grid (`xg_flat` in css_alpha and ctl_paintRR, `ui_groupBlend` = floor(src*a + under*(1-a))) and drawn opaque; for any coverage that equals the group result. The pause menu keeps its module fill (xgModuleClear is set only around the experiment grid's draws).

Pixels (background colour of each card class, share of Chrome's pixels the C matches exactly): selected field 99.9%, gun 99.6%, tech 99.7%, disabled 98.8% (397,247 px), plain 95.1%, gaps 99.6-100%. What is left: the inline title orbs (the known open item) and one card the C's pointer hovers in the harness.
Pause, select, controls and HUD screens are pixel-identical to turn 484 apart from the random seed text.

Suite [609] (3 checks, 6,099 in all). Mutant (ui_groupBlend rounding to nearest, 201 for 200) killed by two of them.


## TURN 486: title icons and inline orbs drawn like Chrome 153

Probe: tools/orb_chrome_probe.py (Chrome 153, the experiment grid after the C's autoplay picks: every painted element with "circle" in its class, its border box, the baseline of its line from a 0 x 0 marker, its own and effective opacity), tools/orb_compare.py (against the C's NGON_ORB_DUMP), tools/orb_pixels.py (pixels), tools/orb_pause_probe.py (the pause menu).

Layout, from style.css and powerup.js 36-152 (main.c xg_orbRun2 and the title block of xg_drawCard):
- Lengths are LayoutUnits from float, truncated toward 0 (ui_lu: 1.5em of 15.5384 = 23.296875, -0.3em = -4.65625); border widths whole pixels, at least 1 (ui_cssBorderPx); radius 50% of the unsnapped border box (25% for .junk).
- An empty inline-block sits with its margin box bottom on the baseline (border bottom = baseline - margin-bottom): .circle-grid-title (-0.45em), .circle-grid-instant (-0.5em), research (-0.1em), heal (-1px), ammo / coupling / energy / boost (-0.5px), a bare .circle-grid (-0.3em).
- .circle-grid.tooltip holds a hidden .tooltiptext, so its baseline is that text's: top = baseline - the line box's ascent side at the inherited line-height (12.0 at 11.0989 px).
- n > 1 orbs and the skin / gunTech / fieldTech / skin-upgrade title icons are position:absolute in an empty position:relative span, whose top is the baseline less the font's ascent; their top offsets count from the margin box (circle-grid-title's -0.3em margin-top). Inside skin upgrade's absolute div the line holds no in-flow content and the inner span's top is the div's top.
- gunTech / fieldTech in descriptions: -0.55em margins, +-0.55em relative lefts, a collapsed space between, -0.05em up.
- The HTML after the icons: research(1) " ", n > 1 " &nbsp; &nbsp; " + n "&nbsp; " (coupling, energy: " &nbsp; &nbsp;" + n "&thinsp; "). An empty span is transparent to white-space collapsing, an inline-block is not; the last space hangs at a line end.
- Card padding 1em as a LayoutUnit (the C had the raw 11.09888: every icon 0.0051 px right). Run paddings (.color-cancel's 0.2em) as LayoutUnits. U+00A0 drawn with the space glyph (it had no glyph in the baked faces, so "&nbsp;" was 0 px wide). em's opacity reaches its orbs.
- Generator fixes: the bare `<div class="circle-grid X">` of pilot wave (tech 205-208) and the literal `.heal-circle` of tech 14 (convert future heals) and tech 155 were stripped; now {orb:X:0} and {orb:healCircle:1} (tools/gen_tech_desc.py, gen_field_ref.py; the generated tech_desc_gen.c hand-patched, it is no longer regenerated whole).
- Colours: Chrome's computed values. tech hsl(255,100%,71%) = rgb(144,107,255) (the C had 145), junk hsl(254,44%,75%) = (176,163,219) (had 165), research (255,134,194), heal #0d9, ammo #467, coupling #0ae, energy #ff0 with #000 border, boost #f03, skin #eee / #222, eye #fff / #222.

Paint (render_common.c rd_ui_cssBox): the border box snapped as Blink does; background on the box inset by half the border; the border as GraphicsContext::FillDRRect's stroke. A bordered box with opacity is composited first (background, then border), then blended once. Coverage: baked from Chrome itself (tools/make_rrect_masks.py draws each logged size on a white page in headless Chrome; bordered boxes twice, white and black border, to separate border and background coverage), 180 sizes from the grid at 1300 / 1600 / 1800 / 2000 and four pause sets (tools/rrect_keys.txt; a size not baked falls back to 16 x 16 samples and NGON_RRLOG logs it). skia-python was tried first: it equals Chrome on most boxes but an older Skia differs by up to 32 levels on some circles. Some rows still differ near y = 256, 512, ...: Chrome rasterises in 256 px tiles and the analytic AA changes at a tile edge.

Results, 1600 px grid, 1,201 icons: on Chrome's exact border box 1,181 (98.3%); 1800 px 1,169, 2000 px 1,179. What is left is the text before them (en dash, .color-paused, .color-dup advances) and field coupling's description after a field pick (Chrome's text differs). Icon pixels within 4 levels: 59.0% to 99.1% (within 1: 48.0% to 82.4%; exact 41.8% to 54.3%). Pause menu icons within 4: 70.5% to 91.9% and 72.0% to 91.3% (the rest: the sort buttons' orbs, 2 px off, an open item). Whole grid screenshot within 4 levels: 95.5% to 96.8%. Card backgrounds unchanged or better (gun selected 99.6 to 100%, disabled 98.8 to 99.5%).

Suite [610] (4 checks, 6,103 in all). Mutant (ui_lu flooring instead of truncating) killed by the first.

## TURN 487: pause sort buttons, kerning, small caps, text-shadow

Probe: /tmp scripts, kept as tools/xg_chrome_probe.py (PICKS=1 now makes the C's autoplay picks first) and the pause shot of tools/pause_clean_shot.py; the button boxes and text rects came from getBoundingClientRect on every .sort button and its children, at 1300 / 1600 / 1800 / 2000 px.

Sort buttons (main.c xg_sortBtn, used by the pause sort box and the experiment start box): .sort-button is 0.5em = 10.4 px, 1 px #333 border, radius 0.4em, padding 1px 6px, white (#eee hovered); PAUSE is .color-paused (#678 fill, white text, padding 0 2px, radius 0.3em); bot is .color-bot (#146 border, 6 % tint, small caps, padding 0 0.3em 0.08em, no radius). The label's line box is 11 tall (ascent 9 / descent 2 at 10.4 px), its top is border + padding inside the button; labels go through textLog_parseCard + xr_line, so bold, letter-spacing, small caps and the orbs use the same code as the cards. Boxes come from rd_ui_cssBox with Chrome's coverage (27 new masks in rrect_masks.h, 244 keys in tools/rrect_keys.txt); button offsets now carry three decimals (the C had 0.1 px roundings) at every tier. The gunTech / fieldTech orbs were 2 px off because the label was drawn at the wrong baseline: now exact.

Three text bugs found on the way (they hit every screen, not only the buttons):
- Kerning. Chrome applies Liberation Sans' GPOS kern pairs (HarfBuzz's kern feature) to every run, letter-spaced ones too, across a space (" T" is 1.83 px closer at 100 px) but not across a no-break space; the C had none, so "PAUSE" was 35.23 px against Chrome's 34.47. 96 pairs per face (digits "11", capitals with , . and each other, "Te", "Ty", "y."), baked as 16.16 px per face in font_exact.h (tools/kern_pairs.py reads the GPOS with fontTools; all 88 non-space ASCII pairs were checked against Chrome one by one, 0 mismatches), looked up in render_common.c (exact_width, exact_text, rd_sans_kern_st for glyph-by-glyph runs; src/font_kern.h).
- Small caps are round(0.7 x font size) whole px (14 sizes probed: 10.4 px gives 7, not 7.28; 11.0989 gives 8; 15.5384 gives 11), ui_smallCapsPx. Faces 7, 8, 9, 10 (bold too) and 10.4 added to font_exact.h.
- .color-dup has text-shadow 1.5px -1.5px hsla(243,100%,38%,0.2) (no blur): LogRun.shadow, drawn first by xr_draw.

Results: the pause sort box 84.1 % exact / 85.2 % within 4 levels of Chrome's pixels to 93.2 % exact / 100 % within 4 at 1600, 1800 and 2000 px (every button, max difference 4). Experiment start box buttons within 4 (dup: a few shadow edge pixels 40 off at fraction .703). Layout after the width change: pause 5 / 5 cards, sort box height, experiment grid 472 / 472 border tops, title rows and description rows (with the picks made). Whole experiment screenshot within 4 levels 72.49 % to 72.81 % (the picks differ from Chrome's, so the level is not comparable to turn 486's grid number).

The "field coupling description after a field pick" item of turn 486 was a false alarm: NGON_XG_DUMP writes the cards on the first draw, before the autoplay's frame-5 picks; the C regenerates every description after a field pick (m.fieldMode 2 gives "deflecting condenses 0.10 ice IX per", checked with the new NGON_XG_DUMP_AFTER=n and tools/xg_compare.py against Chrome after the same picks).

Not done: the experiment start box's "sort" button and search field are still drawn from guesses (177 and 491 px off by more than 4 levels); kerning does not cross run boundaries (a pair split by a tag, as in "<strong>T</strong>e"); small caps for italic faces (no italic faces at 7 to 10 px baked).

Suite [611] (6 checks, 6,109 in all). Mutants (kerning off; small-caps size 0.7 x without rounding) killed by three of them; the font and mask files are regenerated by tools/make_font_exact.py and tools/make_rrect_masks.py.


TURN 488: experiment start box, the "sort" button and the search field against Chrome 153
Both were drawn from guesses (10 px text, a 2 px border, a blue focus ring). Chrome: both are 0.6em = 12.48 px Arial (Liberation Sans), line box 14. The input: 1 px #333 border (not black), radius 4, padding 0 4px, height 16, text black, placeholder rgb(117,117,117), no focus outline (style.css `*:focus { outline: none }`), so a focused input differs from an unfocused one only by the caret. The sort button: `border: 1.5px #000` computes to 1 px, no radius, padding 1px 6px, white, #eee hovered.
- A value shows the search field's cancel button: an 8 x 8 blue x (a gradient, not a flat colour), at the snapped right edge minus 16, 4 px below the snapped top; baked as 64 pixels from Chrome's screenshot (white around it). Its hit box is 9 x 9, one px past the icon up and left (probed by clicking every pixel); a click there clears the text.
- The caret is 1 px black, 14 rows, at the snapped text origin plus the text width floored (not rounded: 'wow' is 24.95 wide and its caret sits 24 px in; checked on 15 strings). Playwright's screenshot hides carets by default (`caret: 'hide'`); `caret: 'initial'` shows them.
- Faces: 12.48 px added to tools/make_font_exact.py. tools/make_rrect_masks.py cell size was fixed at 56 px, so the 94 px wide input's mask overlapped its neighbours; the cell now fits the widest key. Masks added for 94 x 16, 93 x 16 (the fractional box x at 1300 / 1800 / 2000 snaps to 93) and the 35 x 18 sort button.
- NGON_XG_SORTTEXT=text fills #sort-input for screenshots.
Results: the input and button region, 0 pixels over 4 levels (max 3) at 1300, 1600, 1800 and 2000 px, empty and with 'dam' typed (caret and cancel icon included); hover over the button, the input and the cancel icon within 4. Suite [612] (3 checks, 6,112 in all); mutant (12.48 face removed) killed by all three. Not covered by the suite: the cancel hit box and the caret x live in main.c, which the headless core does not include; they are pinned by the Chrome comparison above.


TURN 489: experiment start box, start / reset / share and the box frame against Chrome 153
Layout and text were already right (the buttons sit at 24.5 / 201.5, 61.3 / 104.2; "Ariel, sans-serif" falls to Liberation Sans, 'start' is 126.42 wide at 65 px, 'reset' 37.8 and 'share' 42.5 at 17 px; face 65 was baked). What differed:
- Corners: .SVG-button is `border: 1.5px` (computes to 1 px), radius 8, white (#eee hovered). The C drew an invented ring. ui_svgButton now uses rd_ui_cssBox when the border is 1 (masks 152x72, 52x27, 54x27 baked); the title buttons (2 px) keep the old path.
- Half-pixel offsets: the <svg> is snapped to whole pixels (104.5 -> 105 at 1300, 74.5 at 1800, 64.5 at 2000), and its text sits in the snapped box. The C placed the text at the fractional x: 949 pixels over 4 levels in 'start' at those widths. Now floor(x + 0.5) + border.
- The box's drop shadow was missing: box-shadow 8px 8px 6px rgba(0,0,50,.15), drawn under the box over the cards beside and below it (rd_shadow_begin / end, blur 6, colour (0,0,50,38); its profile is within 1-2 levels of Chrome's down the bottom edge).
- The bottom corners (radius 10, 2 px border) are two baked 20 x 20 boxes plus plain rows; the old arc path differed by up to 114 levels.
Results (tools/xg_box_compare.py, before the autoplay's frame-5 picks, caret column excluded): whole box, shadow included, 5,129 pixels over 4 levels to 6 (max 27) at 1300, 1600, 1800 and 2000 px. start / reset / share alone: 1 pixel over 4 (max 6, 'start's glyphs, SVG text) at every width; hover on each button within 4. Suite unchanged (6,112): this is drawing in main.c, pinned by the Chrome comparison, not by the headless core.
Note for later comparisons: the autoplay's frame-5 picks change the cards beside the box, so shots after frame 5 differ from an unpicked Chrome page there.

## TURN 490: the title page and its splash buttons vs Chrome 153

Asked: probe the title screen's buttons (.SVG-button-splash) and splash layout. The probe showed the C title was a placeholder (bitmap-font logo and text on #ddd, no start button), so the page itself was ported. Source of each value: index.html 41-49 and 251-343, style.css (#fade-out 696, #splash 67, #info 613, .SVG-button-splash 144, the fade-in / draw-lines keyframes 1654-1740), index.js 285-304 (the training button's <animate>).

- Page: `#fade-out` is #e2e9ec at opacity 1 on the title page (the body is #fff; Chrome's pixel is rgb(226,233,236)). Chrome needs 7.5 s before a shot is final (the fade-ins run 1.5 s + 2 s, the dash draws 5 s).
- SVG: viewBox 800 x 800, meet, centred (offset (W - 800 S) / 2, S = min(W, H) / 800). The shapes are drawn by an exact-area accumulation buffer (fills; Skia's analytic AA is the same area) and, for round-join / round-cap strokes, a 16 x 16 supersample of the distance to the polyline (a union of quads and discs over-counted the edge pixels). The key letters are stroke-only text: Liberation Sans outlines baked by tools/make_glyph_outlines.py (src/glyph_outlines.h, flattened quadratics), stroked with the default miter join (that text group sets no linejoin), butt caps. Skia places a glyph on a quarter pixel in x and a whole pixel in y: the baseline 570.4 is drawn at 570 (a 0.3 px shift fitted per row of letters before the rule was found).
- #info: bottom 3, left 3, 4 rows of 33 px (28.8 px = 1.2 x 1.5em x 16), text origin x 33.515625, disclosure triangles 19 high, 16.33 wide at rows 7..26 of the row (a least-squares fit of Chrome's pixels, 0.003 residual). Summary text 0 pixels over 4 levels.
- Buttons: 86 / 124 / 174 x 49, right 4, bottom 108 / 56 / 4; the border is the 2 px #333 of .SVG-button-splash (baked 86 x 49, 124 x 49, 174 x 49 r8 bw2 masks); #eee on hover; text 30 px at x 10, y 32 inside the border. training's fill animates #5dd;#66f;#5dd over 3 s while `isTrainingNotAttempted && runCount < 30`. Start and experiment: 0 pixels over 4 levels (max 2), hover within 3; training's text differs only by the animation's phase (880 px, max 90).
- Faces baked: (12, 0), (14, 0), (16, 0), (28.8, 0) (tools/make_font_exact.py).
- Clicks: the start button, the `#splash` click (anywhere else starts a run as before), settings toggles the old banned-levels stand-in (index.html's banned box lives in the settings details), controls keeps its stand-in panel, updates / about swallow the click.
- Results at 1300 x 800: 1,025,513 pixels over 4 levels before, 6,681 after. At 1600 x 900 / 1920 x 1080 / 1000 x 700 the buttons and summaries are exact, the art 11,605 to 18,035 px (labels use scaled faces away from 800 px high, max 243).
- Found, not matched: the mouse's fade-in children are composited layers in Chrome and the whole mouse comes out blurred (a 0.5 px gaussian fits best; a translate or affine does not; with the fade-in animations removed Chrome's mouse is sharp and 905 px from the C), 2,197 px (max 96); S and W carry 3-5% more ink than Chrome (E, P, D, A, Q within 1-2%); the SVG's draw-in / fade-in animations are not played.
- Tool: tools/title_compare.py (waits 7.5 s). Suite [613]: 28.8 px widths (settings 99.25, controls 100.84375, updates 102.484375, about 72.078125), the label widths (getComputedTextLength), the glyph table (W 1933 / 2048, S 1366 / 2048; contours A 2, W 1, Q 2). Mutant: FACES without (28.8, 0) fails the first check.

## TURN 491: the title's layers, key letters, and #info as n-gon's

Asked: reproduce the mouse's blurred layer and the S / W stroke ink; make the title look and work like n-gon's.

- Layers: CDP LayerTree at 1300 x 800 lists 10 composited layers in #splash: each fade-in element (ActiveOpacityAnimation; fill-mode forwards keeps it active) and what it overlaps (Overlap). Each layer's origin is its element's local bounds floored to whole local units (mouse body (657, 112), button (651, 106), strokes (652, 2), ellipse (793, 145); keys (0, 0) and (-2, -2); logo (0, 0) and (-1, -2); lines (126, 431)). Removing the fade-ins changes 0 pixels in the logo, keys and lines; the mouse's 2,199. Tests on the real page: the mouse stays soft at scale 0.8 and 0.5, the keys stay sharp at 0.28, so the rule is not the scale; the C resamples the mouse's layers only (rasterised into an 8-bit premultiplied texture whose grid starts at the layer's origin, bilinear onto the page). Mouse 2,197 to 537 pixels over 4 levels (max 96 to 50).
- Key letters: Chrome strokes SVG text as Skia stroked text: the font scaled to the device (38 x 0.8 x S = 30.4), its cache key in 26.6 to FreeType (unhinted; points FT_MulFix'd, implied midpoints halved in integers), the pen on a quarter-pixel bin, the baseline on a whole pixel, miter stroke 1.6 / 1.2 px, then the A8 mask through SkMaskGamma by the stroke's luminance. That model in skia-python puts 0 to 5 pixels a letter over 4 levels against Chrome. (Turn 496: glyph_outlines.h is gone; src/lsa_outlines.h holds the points and the strokes go through ui_dvmRasterStrokeEx.) The C: glyph_outlines.h now held the raw glyf points; the stroke's quads and miter wedges are a true union (16 x 16 samples); the old accumulation summed overlapping pieces on curves' inner sides (S +4.9%, W +3.4% ink, now +0.3%). Left: 100-230 pixels a letter, because Skia also subdivides the stroked quads with its own forward differencing and supersamples (skia-python: the same glyph flattened to 64 segments differs from the curves by 196 pixels).
- #info: the four <details> as n-gon's (index.html 51-232), laid out from Chrome 153's boxes (tools/info_probe.py dumps every box and text run): rows of 33, the triangles fitted (open: 19.01 wide, 16.5 tall, 8.25 down), .details-div corners from a baked 16 x 16 r8 border-2 box and straight edges as rects. Settings: checkboxes (17 px: NativeThemeBase, radii 2.75 / 1.75 fitted), labels at checkbox + margins + a space, the fps select (Arial 24 px, 95 x 31, text at the layout's fraction, the chevron fitted), the two inputs (19.2 px, baseline 18 below the top, placeholder rgb(117,117,117)), previous seed (#bbb, its own extra line), the gamepad SVG button. Controls: 36 px rows from 97, collapsed 2 px borders ending on each rounded edge, centred keys, .key-used, the hidden TESTING row keeps its borders and no background, reset + " to default keys" (the span's leading space). Updates: the toggle GETs api.github.com/repos/landgreen/n-gon/commits (curl in a thread, image.c's url_get), builds the <pre> as n-gon's success callback does, scrolls 53 px a notch (unmeasured). About: tagline, the logo (inline <svg> snapped to whole pixels, gradient #e0e3e6 to #fff), the paragraph as Chrome wrapped it, links and the two selects through the turn-481 popup (ids -2 to -4), opening the system browser (SDL_OpenURL).
- Events: the splash buttons (z-index 12) first, then #info (z-index 10: any click in its rows stays there), else #splash starts a run; Enter starts a run unless a field or the popup has the focus; a click blurs the field and still lands; Escape in the seed box does not quit.
- Seed: index.js:14's Math.initialSeed is the box's placeholder at load; a typed seed becomes Math.initialSeed at populate (level.js:1233); splashReturn writes previous seed and the box's value.
- Results at 1300 x 800, pixels over 4 levels inside each open panel: settings 101 + the seed's clock digits, controls 72, about 1,003, updates (DejaVu-like monospace in Chrome) 46,928. Closed title: 5,886 total.
- Suite [614] (3): splashReturn's seeds, populate taking the typed seed, an empty box keeping the placeholder; [613]'s glyph check reads the raw points. Mutant: populate ignoring the box fails [614]'s second check. 6,118 checks.

## TURN 492: the monospace font (DejaVu Sans Mono) in the console, the updates panel and the instructions

Asked: bake the monospace font (updates panel, console). CDP CSS.getPlatformFontsForNode says Chrome 153 draws the generic `monospace` in DejaVu Sans Mono here (fc-match monospace agrees); only a family list naming Courier / Lucida Console (.color-junk, Courier New) gets Liberation Mono. The C had drawn all of it in Liberation Mono scaled from 19 px.

- Console: computed #text-log font-size 15.6 px (the em of a generic monospace is relative to 13 px), line-height 21.84 (a LayoutUnit 21.84375: four lines make the 87.375 box), padding 10. Baseline 15 below the line top (ascent 14 + half-leading floored 1). The C had used 19.2 px and 26.88.
- Dots: heal-circle 0.95em + 1 px border each side = 16.8125 at 15.6, ammo 13.6875, research 16.03125, boost / coupling / energy 12.90625; the border is max(1, floor(em)). margin-bottom: heal -1px, ammo / coupling / energy / boost -0.5px, research -0.1em, heal-circle-energy -2px: the border box hangs that far below the baseline, and the margin box (height + margin-bottom) is the inline-block's ascent side, so a heal dot (15.8125) lifts the line's baseline from 15 to 15.8125 and the box grows by 0.8125 (Chrome: 64.5 vs 63.6875).
- Spans: background and highlight paint the inline box's content area (ascent + descent), not the line; font-size spans draw at their own px.
- Updates <pre>: 13.65 px, 16 px lines, baseline top + 13 (was +12); the <hr> inset colours are #9a9a9a and #eee (were #808080 and #c0c0c0).
- Instructions <pre>: 16 px / 24, exit module 28.90625 (was 33.28), its text 20.8 px.
- Pause menu console log: faces at 8.3317 / 9.7682 / 10.7737 px, four styles.
- Results: pause console 0 px over 4 levels at 1300 / 1600 / 1800 / 2000; instructions 902 of 544,000 (the grid's top and bottom edge rows: Chrome antialiases the 80.55 px origin); updates panel text 167 px (was 46,928 for the panel); #text-log ink mask xor 35 of 2,615 for plain text, ~375 of 2,509 with dots, spans, highlight, underline (the circles' edges are not antialiased).
- Tools: tools/make_font_mono_exact.py + tools/mono_faces.txt (NGON_FONTLOG=1 prints MONOLOG for an unbaked size), tools/log_compare.py, tools/log_pause_compare.py, tools/instr_compare.py; test aids NGON_LOG_TEST=<html> and NGON_AUTOPLAY_INSTR=1. Suite [615] (4 checks): ten-digit widths at the seven sizes, bold / italic = regular advance, the line box, the dots' border boxes and margins. Mutant: heal-circle's drop 1 -> 3 fails [615].

## TURN 493: canvas world text in DejaVu Sans Mono from its outline

Chrome 153 draws `ctx.font = "27px monospace"` with DejaVu Sans Mono at the zoomed size. Rule found against canvas probes (0 px off over 4 levels, 7 cases): Skia relaxes the matrix zoom to 1/1024; effective size = float32(px) * float32(zoom_relaxed); FreeType size = trunc(eff * 64) (26.6); advances come from the UNSCALED size; x subpixel bin from ui_glyphBin; baseline row floor(y + 0.5); centre/right shift uses the unscaled total times the zoom; mask gamma by fill luminance.
Outlines baked by tools/make_dvm_outlines.py (src/dvm_outlines.h: ASCII, cent, degree, multiply, middle dot, arrows, ellipsis, em dash). ui_dvmRaster rasterises them like Skia's analytic AA: edge-end y snapped to 1/4 px, alpha = trunc(cov * 256), lone-rectangle glyphs ('|', 'I' bars) take the rect path. render_common.c draws them through a 256-entry mask cache (rb_face_release frees textures).
Result vs Skia model (1152 masks): 'I' exact, straight glyphs <=15 levels, curved glyphs up to ~90 levels at one-pixel edges (curve flattening differs; quad subdivision variants tried, no gain). Not done: strokeText exact (8 offsets), turned or flipped text and 3DS keep the scaled Liberation bitmaps.

## TURN 494: Skia's analytic AA ported, curved glyphs exact

Turn 493's rasteriser summed exact pixel areas with a 1/4 px y snap; straight glyphs came within 15 levels, curves were up to ~90 off. Skia m144 (skia-python 144.1, and Chrome 153) always fills anti-aliased paths with AAA, whose coverage is not an exact area: trapezoid rows in 16.16 with quick_inverse slopes, partial_triangle_to_alpha's approximations, quads forward-differenced in fixed point with a y snap to whole pixels for steps of 2 px or more, the mask blitter (<= 32 px wide, <= 1024 bytes) writing some alphas over others, the RLE blitter snapping alphas above 247 to 255 and below 8 to 0, convex paths taking aaa_walk_convex_edges and wide rectangles blitFatAntiRect.
Sources read from github.com/google/skia branch chrome/m144: SkScan_AAAPath.cpp, SkAnalyticEdge.cpp/.h, SkEdgeBuilder.cpp, SkGeometry.cpp (SkChopQuadAtYExtrema), SkPathPriv.cpp (ComputeConvexity), SkBlitter.cpp (blitFatAntiRect, Choose), SkBlitter_ARGB32.cpp (SkARGB32_Black_Blitter), SkTSort.h. Ported 1:1 into src/ui_logic.c (ska_*), ui_dvmRaster now builds the glyph path as tools/chrome_text.py does and fills it there.
Results: standalone port vs skia-python drawPath on 3,904 DejaVu Sans Mono glyph masks (sizes 5 to 300 px, both styles, every baked glyph, all four x bins), 0 pixels differ; ui_dvmRaster vs the turn-493 sweep (1,152 masks), 0 differ (was 1,014 over 4 levels); C masks placed by the canvas rule vs Chrome 153 canvas pages (8 cases, 27 to 200 px, zoom 0.55 to 1.9), max 2 levels. Suite [617] (3 checks); mutants on the 2 px quad snap, the RLE alpha snap and SnapY's 1/4 px each fail it.
Left: SK_RASTERIZE_EVEN_ROUNDING made no difference on these glyphs and is not ported; IsRectContour is the 4-line case only; the 2 levels to Chrome are the destination blend (Chrome draws glyphs into A8, skia-python into N32).

## TURN 495: strokeText through Skia's stroker ("Apostle of Destiny")

zenith's boss bar draws `ctx.strokeText("Apostle of Destiny", ...)` (bold 20 px monospace, lineWidth 4, black) under the fillText; the C drew the fill 8 times at offsets of 2 px. Chrome (SkStrikeSpec: a stroke width above 0 is still a glyph mask) builds each glyph's mask in SkScalerContext::internalGetPath with a frame: the glyph path moved by the subpixel bin, mapped by the inverse of the scaler matrix's 2 x 2, stroked by SkStrokeRec::applyToPath (resScale 1, the paint's join, cap and miter limit), mapped back, then filled (GenerateImageFromPath) and gamma-corrected like any glyph.
Ported 1:1 from github.com/google/skia chrome/m144 into src/ui_logic.c: SkPathStroker (lineTo with its teeny-line and has_valid_tangent rules, quadTo with CheckQuadLinear, quadStroke / compareQuadQuad / intersectRay / strokeCloseEnough, finishContour with the inner path reversed), the joiners (miter, round through SkConic::BuildUnitArc with SkMatrix's concat in double, bevel) and cappers, SkPathBuilder's move / ensureMove / conic-weight-1 rules, and conics in the fill (SkAutoConicToQuads at tolerance 0.25, SkConic::chop). ui_dvmRasterStroke; render_common.c caches stroked masks next to fill masks and rd_world_text_outline uses them for monospace text on PC.
Found by measuring: the scaler matrix is relaxed to 1/1024 like the font size; with the exact zoom 6 pixels at zoom 1.37 were off by up to 9 levels, with the relaxed one 0. lineJoin is round there: n-gon's setupCanvas sets it, and crimsonTowers' "miter" is undone by the frame's ctx.restore().
Results: 448 stroked masks (round, miter, bevel; zoom 1, 1.37, 0.62; both styles) equal skia-python's getFillPath + drawPath; C masks placed by the canvas rule vs Chrome 153 (6 strokeText + fillText strings, 20,063 ink pixels): 0 over 4 levels, max 2.4. Fill masks still 1,152 of 1,152 exact. Suite [618] (4 checks, one at lineWidth 20 so the round-join arcs show); mutants on the arc weight, the zoom relax and the stroker's 1 / (4 resScale) tolerance each fail it.
Left: SkStroke::strokeRect for a one-rectangle path (no stroked glyph is one); the damage numbers' Arial strokeText (Liberation Sans, font 2) still draws 8 offsets; 3DS keeps the old path.

## TURN 496: Arial through the canvas glyph path, the title's key letters through SkStroke, zenith's boss bar through Skia's fill

Three leftovers from turn 495, one mechanism: the code that draws monospace text from its outline (ui_dvmRaster / ui_dvmRasterStroke, turns 493-495) takes a third table.

- Arial (damage numbers, 25 px and the like): `ctx.font = "..px Arial"` is Liberation Sans. tools/make_lsa_outlines.py bakes its glyf points for ASCII 32-126, U+00A0 and U+03A9 plus the GPOS kern pairs into src/lsa_outlines.h; dvm_tab(style 2) selects it, so ui_dvmIndex / ui_dvmAdv16 / dvm_path / ui_dvmRaster / ui_dvmRasterStroke work unchanged. rd_world_text and rd_world_text_outline (PC) draw font 2 through dvm_world_text with per-pair kerns (ui_dvmKern16 = units x FT_DivFix(key64, 2048) / 64, rounded half away). Measured: the canvas shapes a word at a time and never kerns against a space (measureText over all 9,025 ASCII pairs: the 8 pairs with a space differ from the GPOS model), other pairs kern ('1','1' -152 units, 'A','V'). 60 strings x 5 sizes: widths equal Chrome's measureText within 1/64 px. Masks vs skia-python 144.1: 1,880 fills and 940 strokes identical (turn 496 first run), the rebuilt tree's sweep 2,538 cases, 0 differ.
- SkStroke::strokeRect (strokePath's first branch): a closed path that isRect (move, three lines, close) skips the stroker. Outer rect (miter), the 8-point polygon (bevel) or the round rect (SkPath::addRRect, 4 conics weight sqrt(2)/2, start index 6 CW / 7 CCW), plus the inner rect inset by the radius and reversed when the width is below both sides. Glyph rectangles ('-', '_', '.', 'I', 'l', '|') are such paths; before this their strokes differed. strokeTrivialRect in ska_stroke; 2,160 rect-glyph strokes (3 fonts, 3 joins, widths) identical.
- Title key letters: spGlyphStroke now takes the Liberation Sans outline through ui_dvmRasterStrokeEx (zoom 1, miter limit 4, butt caps, width w x viewScale), key64 = floor(floor(float(size x S) x 100) / 100 x 64), composited through the mask gamma. 2,256 masks (3 window scales x 2 widths x 94 characters x 4 bins) equal skia-python's. title_compare 1300 x 800: the letters show no difference; total >4 px 5,886 -> 4,627. Left in that picture: the grey key boxes' top / bottom edge rows (479 / 480 / 527 / 528, ~760 px: a box-stroke case) and the mouse's arc and wheel.
- Zenith's boss bar: `ctx.setTransform(1, 0, 0.5, 1, 0, 0)` then fillRect / strokeRect. SkDraw builds the rect path, strokes it in local space (round join, round cap, miter 10: strokeRect's round rect), maps the points through the matrix and fills with the analytic AA. The C drew polygons through SDL_RenderGeometry with no AA, so half-coverage edge rows (37 / 42 / 67 / 72) were full. Now DQ_SKRECT (simulation.c dq_skRect), rd_skrect (render_common.c; runs of equal coverage through rd_ui_rect; the 3DS keeps parallelogram quads, a stroke as four bands) and ui_skiaRectSkew. Reached in autoplay: NGON_AUTOPLAY_LEVEL=zenith NGON_AUTOPLAY_PRE / AT=-8000,-15000 NGON_AUTOPLAY_NOFIRE=1 NGON_AUTOPLAY_SHOT=300 vs Chrome (startGame, levels = Array(20).fill('zenith'), nextLevel, player pinned at (-8000, -15000), 7.5 s so #fade-out has finished): bar + "Apostle of Destiny" 0 px over 2 (max 2) at 1300 x 800, 1600 x 900, 1024 x 640 (at 1024 x 640 a HUD bar left of it differs, unrelated). Before: 2,738 px over 4 (max 134).
- Suite: [619] (10 checks: 8 masks, advances, kerns), [620] (5 checks: bar masks), [613] reads LSA_OUT; the [490] / [492] bar checks read DQ_SKRECT. 6,145 checks, 0 FAIL. tools/check_3ds.sh ok (28 files). Mutation: the round-rect conic weight 0.7071 -> 0.5 fails two [620] checks (0.70 survives: the arc moves under 1/256 coverage at these radii, an equivalent mutant).
- Left: damage numbers and other Arial text were checked as masks, widths and Chrome canvases, not in an actual damage-number frame; a turned, flipped or non-ASCII Arial glyph and the 3DS keep the scaled bitmaps.

## TURN 497: the title's key boxes through SkStroke and the analytic fill

The eight key boxes (index.html `<g transform="translate(105,480) scale(0.8)">`, stroke #333 2.5 or #777 1.5, stroke-linejoin and -linecap round) are open paths, `M x y+60 h60 v-60 h-60 v60` with no Z; .draw-lines-box-* leaves stroke-dasharray 1000 / offset 0, one dash longer than the 240-unit path, so the dash returns the same lines. Chrome 153's pixels on the 1.2 px grey top edge at 1300 x 800: rows 479 / 480 at 0.505 / 0.507 coverage, the left edge at 0.598; the C's union stroke gave 0.63 on both. The difference is Skia's analytic AA snapping y to quarter pixels (edges 479.4 and 480.6 become 479.5 and 480.5) and not x.

- ui_skiaStrokePoly (ui_logic.c): the polyline as SkPath (move, lines, optional close), ska_stroke in the element's units (width, join, cap, miter limit), points mapped x sx + tx / y sx + ty in float as SkMatrix::mapPoints, dvm_fillToMask. main.c spMaskComp composites any such A8 mask (the key letters use it too, with the mask gamma); the boxes go through it with sx = 0.8 S, tx = ox + 105 S, ty = oy + 480 S.
- skia-python 144.1 (drawPath with DashPathEffect [1000, 1000] under the same matrix): 50 masks (5 boxes x 2 widths x 5 window scales), 45 identical. The 5 others are S = 0.8, grey: 1.5 x 0.8 x 0.8 = 0.96 device px, which SkDrawTreatAsHairline turns into an antialiased hairline at alpha x 0.96 (SkScan_Antihair), another rasteriser. Not ported: a box whose device width is 1 px or less keeps the old union stroke (ponytail note in main.c); that is a window under 667 px tall for the grey boxes, under 400 for the dark ones.
- title_compare: 1300 x 800 total over 4 levels 4,627 to 3,820; key region (boxes + letters) ~778 to 8 (max 164, isolated pixels). 1600 x 900 and 1920 x 1080: boxes and letters show no difference; what is left in that region is the "pause" / "fullscreen" labels and a leader line (scaled faces off 800 px, known).
- Dead code removed: spStrokeMiter, spStrokeMiterPieces, spPieceAdd, spPiecesRaster (unused since turn 496's key-letter change).
- Suite [621] (4 checks: key boxes at three window scales, both widths, against skia-python). 
