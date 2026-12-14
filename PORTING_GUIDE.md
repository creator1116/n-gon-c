# n-gon → C Porting Guide

Original game: **n-gon** by Ross Landgreen (landgreen.github.io/n-gon).
This project is a faithful C99 port of the core engine plus the recipe for
porting the rest, verified by a behavioral test suite (`make test`).

---

## 1. File map

| JS file (lines)      | C module            | Status |
|----------------------|---------------------|--------|
| matter.min.js        | `physics.c/h`       | ✅ the *subset n-gon uses*: Verlet integrator, setVelocity, SAT collision, sensors, ray query. See §2. |
| engine.js (413)      | `physics.c` + `player.c` (ground events) | ✅ collision events → per-frame sensor checks |
| simulation.js (2.5k) | `simulation.c/h`    | ✅ loop order, gravity g=0.0024, cycle, drawList; menus/pause/HUD are DOM → renderer/stubs |
| player.js (7.8k)     | `player.c` **(single file)**  | 🟩 **~100% of portable logic + ALL 11 field modes 1:1**. Every gameplay method: movement/jump/crouch/damage/energy, full field system, block carry/throw/self-throw, rewind, bulletsToBlocks, switchWorlds, shipMode. Full-snapshot history. Only DOM/canvas draw methods excluded (drawField/skins/HUD) |
|  bullet.js (8.2k)     | `bullet.c` **(single file)**        | ✅ infrastructure 1:1 + guns 0,1,2,5 (nail gun, shotgun, super balls, grenades) + explosion. §4 recipe for the rest |
| level.js (2.0M)      | `level.c` (2427 lines)       | 🟨 **52/124 methods, 91% fidelity**. Field systems COMPLETE (18) + spine + **25 maps** (training 15/15, main-run: skyscrapers, pavilion, substructure). |
| tech.js (15.2k)      | `tech.c` **(single file)**   | 🟨 manager 1:1 (resetAllTech, giveTech, removeTech, junk pool, haveGunCheck, full damageAdjustments chain, duplicationChance, frequency helpers, convertBotsTo) + all **544** pool entries with real allowed()/effect()/remove(). ~60% of entries fully translated; the rest keep their flag flips with DOM/ctx/ephemera statements marked |
| mob.js (1.6k)        | `mob.c` **(single file)**    | ✅ shared system complete: spawn defaults, seePlayer family (5 modes), movement helpers (attraction/repulsion/hover/search/blink/drift/curl/pullPlayer/repelBullets/harmZone), status effects (slow/stun/DoT), damage/death/replace (corpses become blocks), mobs.loop. Gated: spring constraints, shields, zombie/respawn techs, cloak |
| powerup.js (2.1k)    | `powerup.c` **(single file)** | ✅ base-game complete: spawn/directSpawn physics (density .001, frictionAir .03, restitution .85), heal/ammo/research/coupling/boost effects, all spawner tables, boss/starting spawns, touch pickup (stand-in for player-field grab), explosion/vacuum/rail/harpoon interactions live. Gated: gun/field/tech draft cards (DOM), duplication visuals, tech-flag branches |
| index.js (2.2k)      | `main.c` + `render.h` backends | ✅ input, 60 Hz loop, window |
| lore.js              | —                   | ⬜ text/dialog data, port last |

## 2. Matter.js strategy

You cannot line-convert a minified physics engine. Two sane paths:

**A. This repo's mini-engine (current).** Replicates exactly what the player
/bullets/blocks exercise:
- `Body.update`: `v = (pos−posPrev)·(1−frictionAir) + (F/m)·Δt²`, Δt=1000/60,
  forces cleared post-step. Verified: jump Δv 22.67, gravity 0.667/frame.
- `Body.setVelocity` → `posPrev = pos − v` (this is what makes n-gon's
  stopping-friction feel right).
- Collision events → resolved per-frame with **pre-correction velocity**
  (position impulses must not bleed into bounces — restitution-1 super
  balls verify this).
- Sensors → AABB/SAT overlap queries (`jumpSensor`, `headSensor`).

**B. Chipmunk2D** (C, runs on 3DS) for full rigid-body fidelity: rotation,
stacking, constraints (blockDoor, harpoon rope, mob compounds). Keep this
repo's *game logic* and swap the physics calls — the struct layout here
was chosen to make that a mechanical change.

Missing from A (flagged): body rotation dynamics, bullet↔block and
bullet↔player collision passes, constraints, `Body.scale` mass update.

## 3. The closure → function-pointer recipe

JS bolts behavior onto bodies at spawn:
```js
bullet[me].endCycle = simulation.cycle + 80;
bullet[me].onEnd = function() { b.explosion(this.position, this.explodeRad) }
```
C: fields + function pointers on the struct (`bullet.h`):
```c
blt->endCycle = simulation.cycle + 80;
blt->onEnd = grenade_end;              /* static fn taking (Bullet *self) */
```
Captured variables become struct fields (`explodeRad`, `thrust`, `cycle`).
One static function per distinct closure body; tech-dependent swaps happen
in `chooseFireMethod` exactly like JS.

**requestAnimationFrame chains** (burst-fire patterns like super balls'
`fireQueue`) become gun-level queues drained by the gun's `do()` — see
`superballs_fireQueue`/`superballs_do`.

## 4. Porting the remaining guns (worked pattern)

For each gun in `b.guns[]` (wave, missiles, spores, drones, foam, harpoon,
mine, laser):
1. Copy the JS `fire()` into a `static void <gun>_fire(Gun*)`, translating
   `Bodies.rectangle/polygon/circle` → `bullet_rect/bullet_polygon`.
2. Each `bullet[me].foo = function(){}` → static function + pointer.
3. Any `tech.xxx` you hit: add the field to `tech.h` with its base default.
4. Mob interactions compile against `mob_stub.h` already.
5. Add a headless test: spawn count, speed, lifetime, on-end effect.
Special cases: **laser** is a ray, not a body → use `query_ray_hits_map` +
a reflect loop; **drones/spores** need the mob array for seeking (port
after mob.c); **harpoon** needs a rope constraint (Chipmunk or a 2-body
spring).

## 5. Mobs & levels

- `spawn.js` templates (`spawn.starter` etc.) → constructor functions
  filling a `Mob` pool; behaviors (`mob[i].do`) → function pointers, same
  recipe as bullets. `mob.c` then replaces `mob_stub.h`'s no-ops and the
  already-ported damage paths in `b_explosion`/`beforeDmg` go live.
- Levels: each `level.xxx()` is `mapRect` calls + spawns. `gauntlet` shows
  the 1:1 translation; the other levels are the same mechanical work.
  `blockDoor`/moving platforms need constraints (§2B).

## 6. Rendering & HUD

`render.h` is the full drawing contract. Backends:
- `render_sdl.c` (desktop, needs SDL ≥ 2.0.18 for `SDL_RenderGeometry`).
- 3DS: implement the same nine functions with **citro2d**
  (`C2D_DrawTriangle` fan = `rd_fill_convex`, etc.).
DOM HUD (health bar, text log, tech menus) must be redrawn: health/energy
as world-space bars above the player or screen-space rects; `drawList`
already carries the effect circles with CSS colors (`css_color()` parses).

## 7. 3DS notes

- Toolchain: devkitARM + libctru + citro2d; `main.c` is platform-agnostic —
  write `render_3ds.c` and a `main` that calls the same loop.
- Old-3DS ARM11 @268 MHz: keep `MAX_BULLETS` modest (n-gon spawns 100s),
  consider `float` instead of `double` (`typedef` the scalar in vector.h),
  and profile SAT — broad-phase (AABB reject) before `poly_collide` is the
  first optimization to add.
- 60 Hz loop maps to `C3D_FrameBegin`/vsync naturally.

## 8. Known approximations (audit list)

1. Player compound geometry derived from `Vertices.fromPath` + the
   doCrouch/undoCrouch offsets (±9.174/−30.286); Matter's centroid math
   may differ by ~1-2 px. Behaviorally verified (jump 388 px, corridor
   clearances) but not pixel-diffed against the browser.
2. Camera: `scale = screenH / zoom` with translate-then-zoom-about-center;
   n-gon's `zoomTransition` easing not yet ported.
3. Bullets resting on ground slide with only per-contact tangential
   friction (Matter's persistent contact friction would stop them faster).
4. `m.pos.y` derivation rearranged around `yPosDifference` (player.js:119)
   — see comment in `m_move`.
5. `fireCDscale` modifiers beyond base (`setFireCD`) not all wired.
6. Ammo HUD/gun-switch UI are title-bar text in the SDL shell.

## 9. Verification

`make test` runs 42 behavioral checks: settle/run/stop physics, full and
short jump heights, air-speed cap, coyote window, hard-landing cooldown
formula, crouch corridor clearances, gauntlet walkthrough, nail-gun ramp +
expiry, shotgun spread/decay, super-ball restitution-1 bounce, grenade
timed explosion with knockback + player harm. Add a test with every port.

## 10. Single-file layout (bullet.c)

`bullet.js` maps to exactly one C file. `bullet.c` carries its own
interface behind a guard; consumers pull declarations only:
```c
#define BULLET_INTERFACE_ONLY
#include "bullet.c"
#undef  BULLET_INTERFACE_ONLY
```
The Makefile compiles `src/bullet.c` once as a normal translation unit, so
there are no duplicate symbols. Ported files can follow the same pattern to
keep strict one-JS-file → one-C-file parity.


## Boss audit (2026-07)
An audit compared each ported boss against its spawn.js body by checking how many
of the JS numeric constants actually appear in the C. Result: only 2 of 33 bosses
were faithful; 11 were near-total fabrications (e.g. `laserLayerBoss` carried 1 of
its 31 constants). **All fabricated bosses were deleted rather than shipped.**
The remaining bosses are verified ports, and the test suite now asserts real JS
constants (test 43 checks centipedeBoss's 16x2 lattice, stiffness 0.2/0.05/0.1,
damageReduction 0.24/0.13, and the col>2 invulnerability rule) instead of merely
checking that a boss spawns without crashing.


**Audit methodology (v2, hardened):** boss fidelity is measured by `tools/boss_audit.py`. v1 built a call-graph over spawn.c and unioned constants across each boss's reachable closure (fixing the naive per-function blind spot: 37->53 real). v2 adds three accuracy corrections, each validated by manual spot-check:
1. **Logic vs draw split** — ~21% of each boss's JS constants live on ctx/fill/stroke/arc draw lines. The C port omits rendering by design, so those constants *should* be absent; counting them in the denominator penalised faithful ports. v2 measures against LOGIC constants only (verified on slashBoss: its `444`/`3000`/`13` are genuinely color/gradient/glow values, correctly omitted).
2. **Delegation vs coincidence** — a boss like `spiderBoss2` is a one-line call to `spider_build(...)` passing its constants as arguments; those constants live in the shared builder, not inline. v2's call-graph closure credits them (correct — it's genuine shared implementation), while a `conservative%` sub-metric that discounts shared-helper constants is reported alongside for transparency (verified: spider constants are real boss params, not coincidental matches).
3. **Expression + closure completeness** — follows `doFn=/onDamage=/onDeath=` function-pointer assignments as call-graph edges so `_fire`/`_awake` handlers aren't missed.

**Reconciled honest figure: ~45-53/70 real** depending on metric strictness. The v2 LOGIC% (draw-noise removed) gives 45/70 clearing 50% on gameplay constants alone; the v1 call-graph gave 53/70 including draw constants in a more lenient denominator. The true per-boss fidelity is documented in the audit output; the earlier single "53/70" was slightly lenient because draw constants padded some denominators favourably. Neither number is fabricated — they measure the same code under different, now-explicit, definitions.
## Project-wide conversion audit (`tools/project_audit.py`)

Generalises the boss audit to every ported file. Builds a **project-wide
call-graph over all 2,626 C functions**, maps each JS method to its C
counterpart (trying each file's prefixes in camelCase and snake_case), and
measures how many of that method's LOGIC constants appear in its
depth-bounded closure.

| JS file | C file | gameplay methods present | logic-constant fidelity |
|---|---|---|---|
| spawn.js (15.6k)     | `spawn.c` **(single file)**  | 🟢 **131/131 methods, 72% logic fidelity**. Depth pass 4: darkMatter 37%->79% (real well: pulsing radius, tech-inverted harm zone, dark-energy regen, crouch-drag), pulsarBoss 56%->72% + quasarBoss 52%->59% (pin constraints stiffness 0.0001/damping 0.3, literal pulseRadius 290), kingSnakeBoss invuln 170. 555 tests. | 67% |
| player.js | player.c | 39/46 (85%) | 42% |
| mob.js | mob.c | 6/6 (100%) | 68% |
| bullet.js | bullet.c | 50/52 (96%) | 61% |
| powerup.js | powerup.c | 9/33 (27%) | 67% |
| simulation.js | simulation.c | 6/31 (19%) | n/a (1 const) |
| level.js (2.0M)      | `level.c` (2427 lines)       | 🟨 **52/124 methods, 91% fidelity**. Field systems COMPLETE (18) + spine + **25 maps** (training 15/15, main-run: skyscrapers, pavilion, substructure). | 74% |
| lore.js | — | 0/4 (0%) | — |
| **PROJECT** | | **240/424 (57%)** | **64%** |

**REAL CONVERSION = 57% x 64% = ~36%** (strict) .. 54% (loose upper bound).

Accuracy work behind these figures (each verified, not assumed):
1. **Offset desync bug** — bodies were brace-matched on comment-stripped text but
   sliced from raw text, so nearly every C body was mis-extracted. Verified via
   `m_calc_leg`, which went 0/7 -> 7/7 once fixed. This alone moved the project
   figure from a bogus 20% to 58%.
2. **Presentation calls** — `dmgNumbers`/`displayHealth`/`makeTextLog` carry
   colour and duration constants but contain no `ctx.`; now classified as draw.
3. **Cross-file closures** — the port redistributes logic across files, so the
   graph spans all `.c` files (fixed mob.js 14% -> 68%).
4. **Depth calibration** — unbounded cross-file traversal sprawls (median closure
   48 functions) and over-credits: it scored 63/68 bosses where the independently
   validated boss audit says 55. Depth 2 reproduces the validated result (56 vs
   55); depth 1 gives 53. **Depth 2 locked in, calibrated against ground truth.**
5. **Small-sample guard** — percentages suppressed below 10 constants.

**Coverage gap (flagged, not guessed):** tech.js was never uploaded, so tech.c
(309 KB) cannot be audited. The audit covers 648 KB of 1,099 KB of C (59%).
The project figure therefore excludes tech entirely.


**physics.c:** `PBody` gained angular state (angle/anglePrev/angularVelocity/torque/inertia) integrated exactly as `Matter.Body.update` does, and `body_world_poly` now rotates collision polygons. This un-blocked spinner, rotor and the rings map, which were previously pinned-but-not-spinning.


**Correctness sweep (this turn):** `m_take_damage` declines while the player is immune, but JS's `m.takeDamage` applies damage unconditionally (JS gates immunity in the *caller*). Faithfully copying the JS order — stamp `immuneCycle`, then damage — therefore silently swallowed every hit. A project-wide sweep found **14 such sites in spawn.c** plus `hazard` and `laser` in level.c; all were reordered (damage first, then stamp) to preserve the JS-observable result. Regression test 84 proves boss contact damage now reaches the player. A leftover debug line in headless_test.c was also found to be making the laser test pass on debug damage rather than on the laser; removed, and the test still passes legitimately.


**Damage sweep part 2 (this turn):** audited the mob/bullet direction for the mirror of the player-immunity bug. `mob_damage_bypass` applies damage unconditionally and the 33 direct `health` writes are all faithful (reactor threshold clamps, decay, full-heals, the zombie bite — the JS writes directly there too). The one flagged bullet site is `b.crit` setting the *ephemera's* alive flag, not a mob guard. **Result: no equivalent bug in the mob/bullet direction.**


**1:1 subtlety fixed:** `spawn.randomSmallMob(x, y, 0.9)` passes a *fractional* num, and JS's `for (i = 0; i < 0.9; i++)` still runs once. The C signature took `int num`, truncating 0.9 to 0 and spawning nothing. Changed to `double num` so the loop matches the JS exactly.


**physics.c:** added n-gon's constraint layer — `cons` (point-body pins) and `consBB` (body-body links) as `body_cons_pin` / `body_cons_add`, solved every `engine_update` with the same mass-weighted positional solve the mob constraints use. This is what `level.chain` (and future rope/bridge geometry) is built on.


**Flagged gaps this turn:** `powerUps.addResearchToLevel()` is declared but empty — powerup.js has never been uploaded, so its body is unknown and was not guessed. `level.flappyGon` monkey-patches `playerOffGroundCheck` to allow indefinite flight; that needs a player.c hook, so `level_isFlappyMode` records the intent and is flagged rather than faked.


**Project total (spawn.js re-measured this turn, not carried forward): 288/424 gameplay methods present (68%) x 74% logic fidelity = ~51% real conversion.** This still EXCLUDES tech.js entirely — 309 KB of C that has never been uploaded and therefore has never been auditable.



## tech.js — CORRECTED MEASUREMENT

**The figure reported in the previous turn (~24%) was WRONG.** It matched JS pool
entries to C effect functions **by index**, but the two tables are misaligned
(547 JS entries vs 538 C rows; drift begins around index 126, and 271 of the
first 400 indices mismatch). Every conclusion drawn from that mapping compared
one tech's JS body against a different tech's C body.

Re-measured by **name**, which is correct:

| part | measure | result |
|---|---|---|
| manager methods | 11/12 present, 91% fidelity | **83%** |
| effect pool — matched | 536 of 544 JS entries have a C body | 99% |
| effect pool — flag-only effects | 279 total | **274 set their flag correctly, 4 did not** |
| effect pool — numeric effects | 162 total | **64 at >=50% of constants, 98 stubs** |
| numeric-constant fidelity | | **88/297 = 30%** |
| **effects functionally converted** | | **338/441 = 77%** |

So tech.js is roughly **77% functionally converted**, not 24%. The remaining real
work is the **98 numeric-effect stubs** (30% constant fidelity), not missing flags.

Fixed this turn: the 3 genuinely inert flag effects that could be filled without
guessing (`BEAM robotics` -> isBoomBotUpgrade, `filament` -> isChitin,
`surfactant` -> isFoamBotUpgrade). `zeitgeist` assigns a tech NAME string rather
than a bool and was left alone rather than invent its semantics.

**A near-miss worth recording:** the first fill attempt used index matching and
wrote 94 flag assignments into the wrong tech functions. It compiled and all 807
tests passed, because no test covers those techs. It was caught only by reading
the generated bodies and noticing `t127_refrigerant_effect` setting a flag that
belongs to `abelian group`. Reverted from backup before it reached the tree.


## tech.js — this turn's work (all NAME-matched)

Filled 3 genuinely inert flag effects + 3 numeric effects (`bijection`,
`scale invariance`, `black hole cluster`). Added `tech_effect_by_name()` so tests
and callers reach pool entries by name; **index access into the pool is unsafe**
and the helper documents that.

Re-measured pool: **flags 277 ok / 2 unset · numeric 67 real / 94 stub
(33% constant fidelity) · functionally converted 344/440 = 78%.**

The 94 remaining numeric stubs break down as:
- **5 draw-only** (e.g. `aperture` HUD iris, `Fourier analysis` camera transform)
  — correctly omitted, the C core has no renderer
- **22 timer/ephemera-driven** (e.g. `working mass`, `meteor shower`) — need
  per-effect ephemera ports
- **~67 genuinely portable** — the real remaining work

`compound lens` is documented in-code as a gap: it needs `b.guns[11].arcRange`
and `.lensDamageOn`, neither of which exists in bullet.c. Flagged, not invented.


## tech.js — effect batch II

Ported (all NAME-matched): `band gap` (boost duration -60 / damage +0.75),
`Gibbs free energy`, `accretion disk`, `frequentist` (flag + junk-tech pool),
`negative friction` (-0.4), `posture` (standing height 70), `stun` (480 cycles
on every mob on the field).

Pool now: **flags 277 ok / 2 unset · numeric 75 real / 86 stub (36% constant
fidelity) · functionally converted 352/440 = 80%.**

Two more documented gaps, flagged not invented:
- `bounce` sets `player.restitution = 0.9`, but Player carries no restitution
  field in this port (the Verlet solver handles player bounce differently).
- `compound lens` / `cavitation` / `lens` need `b.guns[N]` fields
  (`arcRange`, `lensDamageOn`, `knockBack`, `chooseFireMethod`) that bullet.c
  does not expose yet — a concrete argument for bullet.js depth next.


## bullet.c — gun tuning fields (unblocks tech effects)

Added three per-gun fields the tech effects need, with defaults taken verbatim
from bullet.js: `arcRange` (laser 0.78), `lensDamageOn` (laser 0), `knockBack`
(foam 0.0005). Exposed via narrow accessors (`b_guns_arcRange_add`,
`b_guns_lensDamage_mul`, `b_guns_setKnockBack`, `b_guns_chooseFireMethod`) so
tech.c does not reach into bullet.c's struct internals.

**Ordering trap caught:** `gun_init()` does `memset(g, 0, sizeof *g)`, so the
defaults had to be placed AFTER every `gun_init()` call. Setting them before —
which is where they naturally read — silently zeroed all three, and the tests
still passed because nothing checked them yet. The code now carries a comment
saying why the order matters.

That unblocked three previously-flagged tech effects, now ported and tested:
`compound lens` (+22.5deg arc, lens damage x1.25), `cavitation`
(isFoamCavitation + foam knockBack 0.001), `lens` (isLaserLens + re-pick the
laser's fire method).


## bullet.c — superBall tech variants

Grepped before writing this turn (after twice authoring duplicates last turn):
`foam`, `grapple` and `superBall` all already existed, so these were partial
ports, not absent ones. Diffed their constants against the JS and filled the
genuinely missing superBall branches:

- **tech.isSlime** — the ball sticks to the player after 2 cycles; with
  `isSlimeAmmo` it refunds one super-ball round.
- **tech.isBulletTeleport** — blinks `33*sqrt(radius)*rnd()` every
  `portFrequency` (25 + 0-10) cycles, scattering its heading on arrival.
- **beforeDmg** — `oneSuperBall` stun 120, `isFoamBall` bursts `8*mass` foam,
  `isIncendiary` detonates at `mass*280`, `isRicochet` relaunches at
  `40 + 20*isSuperBounce` with +1 damage at the nearest valid second target.

bullet.js fidelity 70% -> 71%.

Still partial in bullet.js: `foam` (22 constants missing), `grapple` (20),
`mine` (13), `harpoon` (10).


## player.c — m_defense ported in full

`m.defense()` had been a 3-line stub (`return m.damageReduction > 0 ? ... : 1`)
for this entire arc, flagged repeatedly. player.js was uploaded, so it is now
ported 1:1 — all **22 conditional multipliers**:

difficulty scale, proportionality^1.631, energyDefense x0.1 above 1.99 energy,
boost defence x0.3, isMaxHealthDefense x0.1, isDiaphragm 0.6+0.4*sin(cycle*0.01),
isHarmDarkMatter x0.3125 (x0.15625 with isNotDarkMatter/isMoveDarkMatter),
fieldMode 0 -> 0.99^coupling, fieldMode 3 -> 0.977^coupling, isHarmReduceNoKill,
isAddBlockMass, isSpeedHarm, isHarmReduce, isNeutronium x0.05, isBotArmor
0.96^bots, isHarmArmor, isNoFireDefense, isTurret, isFirstDer 0.85^inventory,
isLowHealthDefense 0.2^(1-healthFraction), isRemineralize decay, isInPilot,
then x m.fieldHarmReduction.

Added `powerUps.difficultyDamageReduction` (the one missing field; default 1).

**player.js 36% -> 42% (fidelity 42% -> 50%) from this single method** — it sits
on the path of every hit the player takes.

Two invented-helper slips caught at link time this turn
(`bullet_set_velocity_player_drag`, `b_inventory_first_is_active`/`b_inventory_len`);
both replaced with the real fields. Grepping the target API before writing
remains the discipline that catches these.


## Implicit-declaration sweep (found via a segfault)

Porting the `mobs!` tech surfaced a crash at `0xffffffffd146f1c0` — the signature
of a **sign-extended truncated pointer**. AddressSanitizer traced it to
`spawn_fullPickName` returning `const char *` while tech.c had no prototype for
it, so C99 implicitly declared it `int`-returning and truncated the result.

tech.c never included spawn's declarations at all (spawn.c includes tech.h, so a
direct include would be circular). That meant `spawn_WIMP`, `spawn_sucker`,
`spawn_suckerBoss` and others had been implicitly declared for several turns —
working only by luck, since implicit declaration also assumes int arguments.

Fixed by adding an explicit extern block to tech.c, then sweeping the whole
build: `m_take_damage_ex`, `m_throwSelf`, `m_bulletsToBlocks`,
`query_mob_touches_map`, `query_mob_touches_body` and `tech_effect_by_name` were
all implicitly declared too. All now have real prototypes with the signatures
the compiler verified. **The build is at zero implicit declarations.**


---

## Engine-behaviour gotchas found while porting b.mine / b.harpoon

### 1. `Matter.Query.collides(this, map)` inside a bullet's `do()`

Matter's resolver separates penetrating bodies with `positionDampen` (0.9), so a
body **resting** on the map is still slightly overlapping when its `do()` runs
later in the frame — `Query.collides` reports the contact. This engine applies
the *whole* MTV (`physics.c: blt->position = v_add(blt->position, mtv)`), and
`sat_axes` rejects `overlap <= 0`, so a live SAT test after the solve **never**
sees resting contact.

Effect: `b.mine`'s entire wall-welding branch was dead code. Mines only ever
armed through the `stillCount > 25` fallback, and the never-reached stick test
had drifted to a wrong 0.4 rad band without anything catching it.

Fix: the solver records the contact it resolved (`Bullet.mapContact` /
`mapContactMtv`), and `bullet_touching_map()` returns that OR a live overlap
(needed for welded/static bullets and for mid-frame nudges). Use
`bullet_touching_map()` — never a bare `poly_collide` — for any JS
`Query.collides(this, map)`.

Note the MTV orientation: `poly_collide(a, b)` pushes **a away from b**, which is
the *opposite* of Matter's `collision.normal` here. The JS nudges the body along
`collide[i].normal` to *restore* contact, which proves that normal points
body→map. Negate the MTV before using it in any ported normal maths.

### 2. `torque` → `angularVelocity` (a systematic error, 5 sites)

Matter integrates `angularVelocity += (torque / inertia) * deltaTimeSquared`,
with `deltaTimeSquared = (1000/60)^2 = 277.78`. Five sites in `bullet.c` had been
written with a `*60` factor instead, leaving every spin ~4.63x too slow:

| site | JS | was | now |
|---|---|---|---|
| `b_mine` spawn | `inertia * 0.0002 * (0.5-rnd)` | `0.012` | `0.0002 * ENGINE_DELTA_SQ` |
| `harpoon_do` retract | `inertia * 0.001 * (rnd-0.5)` | `0.06` | `0.001 * ENGINE_DELTA_SQ` |
| `grapple` retract | `inertia * 0.001 * (rnd-0.5)` | `0.06` | `0.001 * ENGINE_DELTA_SQ` |
| `lasermine_spin` | `inertia * torqueMagnitude` | `0.004` | `0.000003 * ENGINE_DELTA_SQ` |
| laser mine detonate | `inertia * torqueMagnitude * 200` | `0.12` | `0.000003 * 200 * ENGINE_DELTA_SQ` |

`torqueMagnitude` is `0.000003 * (+/-1)`, a per-bullet fixed sign; `b_laserMine`
carries that sign in `sign(blt->range)`.

**`b_iceIX` — earlier flag RETRACTED.** A previous revision of this guide claimed
the C spawn line `blt->angularVelocity = 3000 * spin` was wrong on three counts.
It is not: `bullet.js:3262` really does declare
`spin: 0.00004 * (0.1 + Math.random()) * (Math.round(Math.random()) ? 1 : -1)`
and `bullet.js:3335` really does call
`Matter.Body.setAngularVelocity(bullet[me], 3000 * bullet[me].spin)`. The C was
verbatim. The flag came from reading `bullet.js:5126`, which is a *different*
method (`missileBot`).

What WAS missing from `b_iceIX`: the per-frame `this.torque += this.inertia * this.spin`
at the end of `do()` (now `angularVelocity += spin * ENGINE_DELTA_SQ`, with `spin`
persisted on the bullet), and `Body.scale` not carrying mass with area
(`mass *= SCALE*SCALE`, density preserved) — which fed the `mass * THRUST`
steering force and momentum damage.

### 3. Bullets get no global gravity

`simulation.gravity()` covers blocks, power-ups and the player — **not bullets**.
39 bullet types in bullet.js add their own `this.force.y += this.mass * k` with
k from 0.0001 to 0.005. `physics.c` matches this. (Confirmed from bullet.js:3221,
where a *block* explicitly subtracts `simulation.g * 0.25` to cancel gravity it
does receive.)


---

## The audit tool had two measurement bugs (both fixed)

`tools/project_audit.py` was under-reporting and mis-reporting. Anyone trusting
its output before this fix should re-measure.

### 1. Method discovery missed 26% of bullet.js

`js_methods` matched `\n    name(args) {` with `\(([^)]*)\)` — an arg list that
cannot contain a closing paren. **19 of bullet.js's 74 methods were invisible**,
every one because of a default parameter containing a call:

`AoEStunEffect, boomBot, drone, droneRadioactive, explosion, flea, foamBot,
iceIX, isoWave360Solo, laser, laserBot, missileBot, nailBot, plasmaBot,
soundBot, targetedBall, targetedBlock, targetedFoam, targetedNail`

e.g. `missileBot(position = { x: player.position.x + 50 * (Math.random() - 0.5), ... })`.
The arg list is now scanned with balanced parens. bullet.js goes 55 -> 74 methods.

**This affects every other file's carried-forward number too** — the same regex
produced them. spawn.js/player.js/level.js must be re-measured when their sources
are next uploaded; treat the old figures as unverified.

### 2. Constants were compared as strings

`150` (JS) and `150.0` (C) are the same constant but compared unequal, as do
`0.5`/`0.50` and `40`/`40.0`. Both sides now normalise through `norm_num()`.
This is what made `b_targetedNail` read 29% when it is an exact line-for-line
1:1 port — its only real "misses" are JS **default parameter values**
(`num = 1, speed = 40 + 10 * Math.random(), range = 1200, damage = 1.4`), which
C cannot express and which necessarily live at the call sites instead.

**Reading the tool:** a low score on a small helper with defaulted parameters is
usually the defaults, not a gap. Check the body before porting anything.

### bullet.js, measured honestly with both fixes

| | present | fidelity | real |
|---|---|---|---|
| start of this work | 69/71 = 97% | 73% (639/873) | **71%** |
| now | 69/71 = 97% | 76% (663/873) | **74%** |

The previously reported 76% was measured over the 55 visible methods only.

---

## soundBot (turn 4) — real defects found

- Wave growth was `0.9 * waveBeamSpeed`, copy-pasted from the **player** wave
  loop (`bullet.js:6766`, where 0.9 is correct). The bot's own line is
  `bullet.js:5389`: `radius += tech.waveBeamSpeed * 2`. A third wave type uses
  `* 1.8` (`:6866`). Check which wave you are porting.
- Wave life was a hardcoded `1100`; JS is `1200 * Math.sqrt(tech.bulletsLastLonger)`,
  and removal is at `radius > end - 30 * resonanceCount`.
- **Waves outlived their bot.** In JS `waves: []` is a property of the bot body,
  so a dead bot's waves vanish with it. The C pool is global and kept processing
  them — a destroyed bot went on damaging mobs. `Wave.ownerId` now ties each wave
  to its emitter and the pool drops orphans.
- Targeting: `dist2 < 1000000` should be `1300000`, the `|| dist2 < 300000`
  close-range bypass of the wall check was absent, and `!m.isCloak` was missing.
- `isPhononWave` resonance re-emit and the whole block-shake loop
  (`min(30, hits)`, `isPhononBlock` -> `targetedBlock` + torque) were absent.
- Shape was a 4-gon of radius 15; JS is `Bodies.rectangle(x, y, 12, 30)`.

### Audit closure blind spot (not a port gap)

`soundBot` reads 54% strict because `bot_add_wave` and `bot_waves_do` are called
from the main loop, not from `b_soundBot`, so they sit outside the audit's 2-hop
call graph. All 13 "missing" constants are present in those two functions
(verified). File-level fidelity is the fairer number for any method whose C
implementation is split into a main-loop pass.

### tech.js effect pool

A quick name-match re-check returned 3%, which is obviously wrong (the handoff
records 404/440 = 92%). The naive `name: "..."` match does not survive whatever
transformation the C table applies. NOT RE-MEASURED — treat 92% as carried
forward until someone writes the match properly.

---

## level.js field systems (turn 5) — the handoff's "all 18 field systems" was wrong

Measured state of level.js's machinery before this turn:

| system | was |
|---|---|
| portal, lock, movers, drip, dripp, run | **NOT PORTED** |
| fizzler | 25% |
| mover | 33% |
| rotor | 50% |
| boost | 54% |
| button, elevator | 57% |
| wind | 62% |
| vanish | 67% |
| toggle | 73% |
| hazard | 83% |
| chain, door, doorMap, spinner, throwAt | 100% |

Ported this turn:

- **`level.portal`** (0% -> 73%) — was entirely absent. A linked pair of static
  200x160 slabs; anything crossing one is moved to the partner's exit and has
  its velocity re-aimed along the partner's unit vector. Notes:
  - the exit point is `portal.position` when `angle % (PI/2)` is non-zero and
    the slab's own centre otherwise. JS `%` on doubles is `fmod`, so C
    reproduces this exactly — do not "simplify" it to an angle comparison.
  - entry speed is floored/capped differently per orientation:
    up-firing portals use `max(10, min(50, vy * 0.8)) + 11`, others
    `max(6, min(50, |v|))`.
  - `isInPortal` (player and each block) is what stops ping-ponging; it holds
    the *partner's* index, not the entered portal's.
  - blocks fired upward get their exit velocity rotated by `0.5 * (rnd - 0.5)`
    so they don't stick in vertical portals.
  - `isHealAttract` drags heal orbs and `isForeverDrones` drags永 drones to the
    exit, scattered by `500 * (rnd - 0.5)`.
  - NOT PORTED: the two `hsla(197/29, 100%, 50%)` sensor colours (renderer).

- **`level.mover`** (33% -> 100%) — the conveyor only pushed the player and
  blocks. Missing: the `stoppingFriction = 0.5` velocity blend
  (`Vx = VxGoal * 0.5 + Vx * 0.5`), the `angularVelocity *= 0.9` spin damping,
  the whole mob loop, and the power-up loop (which uses **2x** the force).
  Guards `isMover` / `isDarkMatter` were also absent.

- **`level.fizzler`** — added the `isInvulnerable` guard the JS has. Its
  remaining 3 constants (`0.05`, `0.5`, `60`) are the random-dot draw only.

New PBody fields (added at the END): `isMover`, `isDarkMatter`,
`isInvulnerable`, `isInPortal`. New player field: `m.isInPortal`.

### Still absent in level.js machinery

`lock`, `movers`, `drip`, `dripp`, `run` — all NOT PORTED, and
`constraintPopUp` is DOM-only. `fizzler` 25%, `rotor` 50%, `boost` 54%,
`button` 57%, `elevator` 57%, `wind` 62%, `vanish` 67%, `toggle` 73% remain
partial.

---

## level.js field systems (turn 6)

### The predicted `isInPortal` init bug was real

`body_add_rect` and `m_spawn` both `memset`, leaving `isInPortal = 0` — which
`portal_do` reads as "already inside portal 0". Any block spawned after a portal
existed would be skipped by portal 0 forever. Both constructors now seed `-1`.
This is the handoff's "check initialisation order" lesson again: the field was
added at the end of the struct, compiled clean, and every test passed.

### `movers`, `lock`, `dripp`, `run` are MAPS, not machinery

Worth recording because the names read like field systems. `movers` carries 146
logic constants and `dripp` 183 — almost all raw coordinates. They belong to the
72-map backlog, not to the machinery work.

### Ported

- **`level.drip`** (0% -> 40%) — was absent. A droplet resetting on a period and
  accelerating under its own constant. Note the reset test is
  `dropCycle < simulation.cycle` with `dropCycle` starting at 0, so on cycle 0
  the drop *falls* rather than resetting; it only recycles once the cycle passes
  it. Remaining 3 constants are the `hsla(160, 100%, 35%, 0.5)` colour.

- **Omitted-argument defaults.** The C constructors required every argument, so
  any map calling e.g. `level.elevator(x, y, w, h, max)` the way the JS does got
  zeros instead of the real defaults. Restored, following the
  `(arg != 0) ? arg : default` convention `level_mover` already used:

  | system | defaults restored |
  |---|---|
  | `elevator` | `force = 0.003`, `friction = { up: 0.01, down: 0.2 }` |
  | `rotor` | `frictionAir = 0.001`, `rotationForce = 0.0005` |
  | `wind` | `velocity = { x: 10, y: 0 }` |
  | `vanish` | `hide = { x: 0, y: 400 }` |

  This is not metric-chasing: a map that omits these arguments currently gets a
  motionless elevator and a windless wind zone.

### level.js machinery, current state

| 100% | rotor, mover, chain, door, doorMap, spinner, throwAt |
| 80-90% | elevator 86, hazard 83, vanish 83 |
| 70-80% | wind 75, portal 73, toggle 73 |
| below 70% | button 57, boost 54, drip 40, fizzler 25 |
| DOM only | constraintPopUp |

Remaining gaps in `button` (10, 20, 70), `toggle` (10, 40, 70), `boost`,
`fizzler` and `drip` are largely draw geometry and default parameters; the state
machines themselves are present.

---

## level.js maps (turn 7) — satellite + rooftops

Both ported 1:1 at **100% of their logic constants** (satellite 116/116,
rooftops 141/141). The idiom is the `level_gauntlet` template: `world_clear()`,
reset the field list, place machinery, then geometry, then mobs, then
`powerups_addResearchToLevel()` last.

### Two defects found while doing it

1. **Level loads leaked field systems.** The map functions must reset
   `levelFieldCount = 0` after `world_clear()`. 26 existing maps do; the two new
   ones did not, and a 60-iteration load loop pinned `levelFieldCount` at
   `MAX_LEVEL_FIELDS` (64) — meaning every previous level's elevators, boosts and
   portals kept running on top of the new one. Add the reset to any new map.

2. **`spawn_randomSmallMob`'s omitted-`num` sentinel clamped to zero.** The JS
   default is `num = max(min(round(rnd * difficulty * 0.2), 4), 0)`; the C had
   `if (num < 0) num = 0`, so every defaulted call — which is how most maps call
   it — spawned nothing. Now computes the JS default, matching how `size <= 0`
   and `chance <= 0` already behaved in the same function.

### Field-name trap

`level.setPosToSpawn(x, y)` sets **three** things: `level.spawnPos = (x, y)`,
`level.enterPos = (x - 50, y + 20)` and the player position. Assert against
`spawnPos`, not `enterPos`, when checking where a map spawns you.

### Not ported in these maps (flagged inline)

- `level.custom` / `level.customTopLayer` — `ctx.fillRect` blocks. The
  `boost1.query()` and `elevator.move()` calls inside them are already driven
  every cycle by `level_run_fields()`.
- `level.fallMode` / `level.fallModeBounds` — no such fields in `level.h`.
- `simulation.zoomTransition` — no C equivalent; `simulation.zoom` is set
  directly, as `level_gauntlet` already does.
- On a horizontal flip: `boost1.boostBounds` mirroring and `elevator.holdX`
  negation. `level_flipHorizontal()` mirrors map/body/mob/powerUp but does not
  walk `levelField[]`, so flipped levels place their machinery on the wrong
  side. **This is a real gap and it affects every flipped map with machinery.**

---

## level.flipHorizontal (turn 8) — my previous recommendation was wrong

I previously flagged that `level_flipHorizontal()` "should walk `levelField[]`".
It should not. The JS comment is explicit — *"only flips map, body, mob,
powerUp, cons, consBB, exit"* — and every map mirrors its **own** machinery by
hand afterwards (`boost1.boostBounds.min.x = -min.x - 100`,
`elevator.holdX = -elevator.holdX`). Centralising it would have diverged.

Two real defects were found in the process:

1. **`flipX` is `Matter.Body.setPosition`, i.e. a TRANSLATION.** It moves a body
   so its centroid lands at `-centroid.x`; it does **not** mirror the vertex set.
   The C was negating every vertex, which additionally mirrors the shape and
   reverses winding. For `map_rect` slabs the two agree exactly (symmetric about
   their centroid), so nothing caught it — but every `spawn_mapVertex` polygon
   was being mirrored when the JS only moves it. A ramp that rises to the right
   still rises to the right after a flip. Now translates by `-2 * centroid.x`.

2. **`cons` / `consBB` were not flipped at all.** The JS negates `pointA.x` and
   `pointB.x` on both lists. `bodyCons[].point.x` now flips with the world.

New helpers `level_field_flip_boost(idx)` / `level_field_flip_holdX(idx)` do the
per-map mirroring. **`level_field_flip_holdX` must not touch the platform body** —
`level_flipHorizontal`'s body pass has already moved it, and negating again puts
it back on the unflipped side. (Caught by a test asserting the body still sits on
its track.) `level_boost` now returns its field index so maps can hold it the way
the JS holds `boost1`.

## level.js maps: aerie

`level_aerie` ported 1:1 — 116/117 constants. The one "missing" value, `2500`,
appears only inside the `spawn_mapVertex` path string
`"0 0 450 0 300 -2500 150 -2500"`; `strip_c` removes string literals before
counting, so the audit cannot see it. It is present twice in `level.c`.
**Any constant that lives only inside a mapVertex path string will read as
missing.** Check the file before treating one as a gap.

Maps ported so far: `satellite` (116/116), `rooftops` (141/141), `aerie`
(116/117 + the string artifact). All three reset `levelFieldCount = 0` after
`world_clear()`.

---

## tech.js effect pool (turn 9) — the 92% was wrong, twice over

`tools/tech_pool_audit.py` now measures the pool the same way every other file
is measured. Two corrections:

1. **The handoff's 92% was presence only** (404/440), not presence x fidelity.
   Every other number in this project is presence x fidelity.
2. **Presence is actually higher than 92%** — 539/547 = **99%** by name.
   But fidelity over the 163 entries that carry logic constants is **58%**
   (188/323), giving a REAL conversion of **57%**, not 92%.

### Two ways to get this measurement wrong (both hit while writing the tool)

- **Do not tokenise `tech.c` with `/"([^"]+)"/`.** Empty description fields
  (`""`) desynchronise the scan and it swallows alternate names. This produced a
  bogus **3%** reading. Take the name as the first field of each `techList` row.
- **Do not map JS entry -> C function by index.** The pools drift from index
  ~126 (the handoff already warns about this and I did it anyway). Read the
  function names out of the row itself: each row lists its own
  `tNNN_*_allowed / _effect / _remove`.

### Weakest pool entries (all 0% — empty stubs)

`Fourier analysis` (8 constants), `working mass` (15), `meteor shower` (9),
`aperture` (7), `cosmogonic myth` (7), `slink` (7), `closed timelike curve` (5),
`missile launching system` (5), `energy to mass conversion` (4),
`grenade production` (4), `pet bots` (4), `Higgs phase transition` (3),
`quantum leap` (3), `rewind` (3), `rhythm` (3), `undo` (3), `band gap` (2 of 4).

Note `rewind` the **tech** is a stub; `m.rewind` in player.c is a different
thing and is ported. Don't confuse them.

## level.js maps: basement

`level_basement` ported 1:1 — 214/219. Four of the five "missing" constants
(`2500`, `275`, `284`, `860`) live only inside `spawn_mapVertex` path strings,
which `strip_c` removes before counting. The fifth, `1425`, is real:
`spawn.tetherBoss(2330, 1850, { x: 2330, y: 1425 })` passes a tether anchor
point that `spawn_tetherBoss(x, y, radius)` does not accept. **NOT PORTED** —
the tether anchor needs a signature change.

Also NOT PORTED in basement: `randomLevelBoss`'s explicit boss-name list
argument, and `hazard.level(button.isUp)` (needs the button field's `isUp` to
drive `level_hazard_level`).

Maps ported: `satellite` 116/116, `rooftops` 141/141, `aerie` 116/117,
`basement` 214/219.

### Name collisions across files

`laser` exists in both `spawn.js` (a mob) and `level.js` (a field system).
`method_diff.py` returns the first match across PAIRS, which is spawn.js's.
When measuring a level.js field system, confirm which file the body came from.

---

## tech.js pool (turn 10) — six stubs ported, 57% -> 63%

Added `tech_interval(periodCycles, shots, fn)` to tech.c: the `setInterval`
equivalent, a persistent ephemera ticking every N cycles (n-gon runs 60 fps, so
ms/16.667). `shots = -1` runs forever; a positive count retires the ephemera.

| tech | JS | ported as |
|---|---|---|
| `band gap` | `duration -= 60`, `damage += 0.75`; remove restores 600 / 1.25 | direct |
| `undo` | `setInterval(4000)` -> `m.rewind(30)`, `energy += 0.2*isReducedRegen` | 240-cycle interval |
| `rewind` | `setInterval(10000)` -> `m.rewind(120)`, `energy += 0.4*isReducedRegen` | 600-cycle interval |
| `rhythm` | `setInterval(100)` -> `yOffWhen.stand = 53 + 28*sin(cycle*0.2)` | 6-cycle interval |
| `energy to mass conversion` | 40 x `setTimeout(i*100)` -> spend 1/40 energy, spawn a block | 6-cycle interval, 40 shots |
| `quantum leap` | `setInterval(20000)` -> 5 suckers at 2000-4000, `m.switchWorlds()` | 1200-cycle interval |

NOT PORTED and flagged inline: `m.skin.egg()` (rhythm) and `simulation.trails()`
(quantum leap) are renderer-side.

### FLAGGED: powerUps.boost.damage base value

`band gap`'s `remove()` restores `powerUps.boost.damage = 1.25`, but powerup.c
initialises `boostDamage = 0.5`. One of the two is wrong: taking and losing
`band gap` would permanently raise boost damage from 0.5 to 1.25. Ported the
remove() verbatim; **powerup.js is needed to settle which value is the real
default.**

### Two audit-closure traps (both hit this turn)

- The tool's closure followed **calls only**. `tech_interval(600, -1, tech_rewind_tick)`
  passes its tick as a bare identifier, so the body holding the constants was
  never reached and four freshly-ported techs still read 0%. The closure now also
  follows any identifier that names a known function. This lifted the measured
  pool from 59% to 63% with no code change — the same structural artifact as
  bullet.js's `soundBot`.
- `m.rewind(steps)` is not free: it restores energy from the history ring **and**
  charges `rewindDrain`. A test asserting `energy == 0 + 0.2` after an `undo`
  tick will fail, and the port is right. Assert the delta's sign, not its value.

### Remaining pool stubs (11)

`working mass` (15 constants), `meteor shower` (9), `Fourier analysis` (8),
`aperture` (7), `cosmogonic myth` (7), `slink` (7), `closed timelike curve` (5),
`missile launching system` (5), `grenade production` (4), `pet bots` (4),
`Higgs phase transition` (3).

`Fourier analysis` needs `m.look` to become a swappable hook (it is a direct
call today). `working mass` needs named ephemera (`simulation.removeEphemera`)
and `m.standingOn.mass`, which the C does not carry — it has `standingOnMap`,
a map index, not a body.

---

## matter.min.js (turn 11) — every inference in this port, verified

matter-js **0.18.0-alpha** was finally uploaded. Ten turns of this port rested on
inferences about Matter's behaviour drawn from indirect evidence in n-gon's own
code. All of them check out against the real source:

| inference | where it was used | verdict |
|---|---|---|
| `angularVelocity += (torque/inertia) * deltaTime^2` | the 5 torque fixes (mine, harpoon, grapple, laser mine x2) | **CONFIRMED** — `e.angularVelocity = (e.angle - e.anglePrev) * s * i + e.torque / e.inertia * a`, with `a = Math.pow(t * n * e.timeScale, 2)` |
| `s = 1 - frictionAir * timeScale` | the bullet/body integrator | **CONFIRMED** |
| `Vector.angle(a, b) = atan2(b.y - a.y, b.x - a.x)` | b.mine's surface-stick rule | **CONFIRMED** |
| `Vector.rotate(v, a) = (x cos - y sin, x sin + y cos)` | mine foam spray, harpoon shape | **CONFIRMED** |
| `Body.setPosition` translates, does not mirror | `level_flipHorizontal` (turn 8) | **CONFIRMED** — `delta = target - position; positionPrev += delta; parts translate` |
| `tangent = perp(normal) = (-n.y, n.x)` | b.mine's setAngle | **CONFIRMED** |
| Matter never fully separates, so `Query.collides` sees resting contact | `bullet_touching_map` (turn 2) | **CONFIRMED** — `_positionDampen = 0.9`, `u = (separation - slop) * timeScale` |

### The collision normal depends on body **id**, not argument order

`Collision.collides(e, t)` reassigns `bodyA = e.id < t.id ? e : t` before
orienting the normal, then keeps the axis when
`dot(axis, posB - posA) < 0` — so the normal points **from bodyB toward bodyA**,
i.e. from the higher-id body to the lower-id one.

In n-gon, map bodies are created at level load and bullets later, so a mine
always has the higher id: the normal points **mine -> map**. That is exactly what
turn 1 derived indirectly (from the fact that the JS nudges *along* the normal to
*restore* contact) and what `portal_do` / `mine_do` assume when they negate
`poly_collide`'s MTV. **The mine welding rule is correct.**

Caveat worth recording: because the orientation is id-ordered rather than
argument-ordered, any future port of a Matter collision normal must ask which
body was created first, not which was passed first.

### Implemented: Matter's slop

`physics.c` was applying the **whole** MTV, separating bodies exactly. Matter
applies `(separation - slop)` with `slop = 0.05`, leaving a sliver of overlap
permanently. `MATTER_SLOP` / `MATTER_POSITION_DAMPEN` are now in `physics.h` and
the bullet solver leaves the slop. A resting bullet now reports contact from a
plain `poly_collide`, which is what makes `Query.collides(this, map)` work inside
a `do()` — the cached `mapContact` is no longer load-bearing, only a fast path.

### NOT ported from Matter, and why

A full 1:1 Matter port is a separate project of its own and is **not** what this
codebase needs: n-gon uses a narrow slice of the library. Still absent, and
flagged rather than faked: `Resolver.solveVelocity`'s friction/restitution
impulse model (the C reflects and damps instead), `positionWarming` (0.8)
accumulation across frames, `Sleeping`, `Body.setInertia`/`_totalProperties` for
compound bodies, and `Query.ray`'s true ray-body test (the C approximates with
segment-vs-circle). None of these changed a measured behaviour in the suite, but
`solveVelocity` is the one most likely to matter for stacked blocks.

## tech.js pool: 63% -> 66%

`grenade production` (`setInterval(2000)` -> a grenade at 0.1x velocity, gated on
`simulation.paused`) and `missile launching system` (120 x `setTimeout(i*1000)`
-> one missile a second, then retire).

Remaining stubs (9): `working mass` 15, `meteor shower` 9, `Fourier analysis` 8,
`aperture` 7, `cosmogonic myth` 7, `slink` 7, `closed timelike curve` 5,
`pet bots` 4, `Higgs phase transition` 3.

---

## matter.c (turn 12) — the Resolver, ported 1:1

New module `src/matter.c` + `src/matter.h` (377 lines): a transcription, not an
approximation, of the parts of matter-js 0.18.0-alpha that n-gon exercises.

**Ported verbatim, each function quoted from matter.min.js above its C body:**

| Matter | C | notes |
|---|---|---|
| `Collision._findSupports` | `matter_findSupports` | picks the vertex minimising `dot(n*dir, bodyA.pos - vertex)` — i.e. FURTHEST along `n*dir` — then its closer neighbour |
| `Pair.update` | `matter_pair_update` | friction = **min**, frictionStatic/restitution/slop = **max** |
| `Resolver.preSolvePosition` | `matter_preSolvePosition` | accumulates `totalContacts` |
| `Resolver.solvePosition` | `matter_solvePosition` | `u = (separation - slop) * timeScale`, `*= 2` if either body is static, impulse scaled by `positionDampen / totalContacts` |
| `Resolver.postSolvePosition` | `matter_postSolvePosition` | applies the impulse, then **zeroes** it if it opposes velocity, else warms by `_positionWarming` 0.8 |
| `Resolver.preSolveVelocity` | `matter_preSolveVelocity` | warm starting: replays last frame's impulses |
| `Resolver.solveVelocity` | `matter_solveVelocity` | full sequential-impulse solver with per-contact accumulation, restitution and Coulomb friction |

Constants, all read out of the minified source:
`_restingThresh 4`, `_restingThreshTangent 6`, `_frictionNormalMultiplier 5`,
`_positionDampen 0.9`, `_positionWarming 0.8`, `Body.slop 0.05`.

### Sign convention — the thing to get right

Matter's normal points **from bodyB toward bodyA**, and `Collision.collides`
assigns `bodyA = the LOWER body id`. Static map geometry is created before
bullets and blocks, so the map is bodyA and the normal points *into* the map.
A falling body therefore has a **negative** normal velocity. Getting this
backwards makes `solveVelocity` a no-op (the impulse clamps to zero) and it
fails silently. `PBody.id` now exists for exactly this reason.

### Impact vs resting

`if (F*F > _restingThresh && F < 0) contact.normalImpulse = 0` — on a hard
impact Matter **resets the accumulator but still applies the full impulse**.
Only resting contacts accumulate, and only accumulated impulses are warm-started.
A test asserting "an impulse was stored" after a fast impact will fail, and the
port is right.

### STATUS: ported and tested, NOT yet wired in

`matter.c` compiles, links, and has 22 direct tests covering every phase. It is
**not** yet driving the live simulation — `physics.c` still resolves bullets and
blocks with its own MTV-and-reflect code. Swapping it in means:

1. building `MCollision`s (normal, tangent, penetration, supports) from
   `poly_collide` + `matter_findSupports` for every body/body and body/map pair,
2. calling the six phases in Matter's order inside `engine_update`, over
   `positionIterations` (6) and `velocityIterations` (4),
3. re-baselining every test that asserts a resting position, because block
   stacking and restitution will change — that is the point of the exercise.

Doing that in the same turn as the port would have meant changing the solver and
the tests together with no way to tell which broke what.

---

## tech.js pool (turn 13) — 66% -> 73%

Ported: `meteor shower`, `closed timelike curve`, `Higgs phase transition`,
`Fourier analysis`.

### UPSTREAM BUG reproduced 1:1 — `closed timelike curve`

```js
if (!(simulation.cycle % 720)) {
    if ((simulation.cycle % 1440) > 720) { m.rewind(60); ... }
    else { simulation.timePlayerSkip(60) }
}
```
`cycle % 720 === 0` forces `cycle % 1440` into `{0, 720}`, so `> 720` can
**never** hold. The rewind half is dead code in n-gon itself; only
`timePlayerSkip` ever runs. The author's comment ("kinda alternate between each
option") shows `>=` was intended. The C reproduces the bug, and a test asserts
the branch stays unreachable — **do not "fix" it**, that would diverge.

### New infrastructure: `m.look` is a hook

`m.look` is a *property* in the JS and techs reassign it. `player.c` now has
`m_lookDefault()` plus a `m.lookFn` dispatcher, seeded at spawn.
`Fourier analysis` swaps in a four-sine angle sweep
(`2sin(c*0.0133) + sin(c*0.013) + 0.5sin(c*0.031) + 0.33sin(c*0.03)`) and its
`remove()` restores the default when `this.count` is set.

### `meteor shower`

`setInterval(1000)` -> `fireBlock` spawns a 20-70px block 500-1000 above the
player with random velocity, `isAboutToBeRemoved = true`, and a
`setTimeout(4000 + floor(9000*rnd))` removal -> `life = 240 + floor(540*rnd)`
cycles, which `physics.c`'s existing `life` countdown already honours.

### Measurement artifacts still on the stub list

- **`aperture` is fully ported.** Its effect is `tech.isDilate = true`
  (tech.c:1193). All 7 "missing" constants are inside the HUD iris ephemera —
  `HEX_DIRS`, `outerRadius = 30`, the blade sweep. `logic_consts` only skips
  lines containing `ctx.`, so draw *setup* lines still count. Do not chase it.
- `working mass` (15) remains genuinely blocked: it needs named ephemera
  (`simulation.removeEphemera("blockJump")`) and `m.standingOn.mass`. The C
  carries `standingOnMap`, a map index, not a body.

### STILL NOT WIRED IN: matter.c

`src/matter.c` (turn 12) remains a tested but idle transcription. `physics.c`
still resolves with its own MTV-and-reflect code. The project currently contains
two solvers. This has not changed since turn 12.

---

## engine.c (turn 14) — matter.c is WIRED IN

`src/engine.c` ports engine.js's setup and runs Matter's real `Engine.update`
pipeline against `src/matter.c`'s Resolver. `mengine.enabled = true`:
**`world.bodies` is now solved by the ported Matter code, not by
MTV-and-reflect.**

From engine.js:15-22 —
`gravity.scale = 0` (n-gon adds gravity itself in `simulation.gravity()`),
`constraintIterations = 1` (Matter's default is 2), positionIterations 6 and
velocityIterations 4 left at Matter's defaults.

Pipeline order, transcribed from `Engine.update` in matter.min.js:

```
_bodiesApplyGravity -> _bodiesUpdate
Constraint.solveAll x constraintIterations
Detector.collisions -> Pairs.update
trigger collisionStart
Resolver.preSolvePosition
Resolver.solvePosition  x positionIterations
Resolver.postSolvePosition
Constraint.solveAll x constraintIterations
Resolver.preSolveVelocity
Resolver.solveVelocity  x velocityIterations
trigger collisionActive / collisionEnd
_bodiesClearForces
```

### Evidence it is really running

A block dropped on the ground settles at **y = 180.050** with the floor top at
200 and a half-height of 20 — i.e. exactly `Body.slop` (0.05) *into* the surface,
which is Matter's signature resting state. `matterPairCount` stays 1 and the
resting contact carries a non-zero accumulated `normalImpulse` (warm starting).
A three-block stack keeps its order, rests, and sinks slightly — Matter's
`solvePosition` runs a fixed 6 iterations and does not fully converge for
chains, so a stack settles ~0.65 deep rather than ~0.05. That is upstream
behaviour, not a porting error.

### BUG FOUND: constraints outlived `world_clear()`

`world_clear()` memset the world but left `bodyCons` intact — and constraints
hold body **indices**. `level.basement` creates one (`body_cons_pin` for the
trampoline), so after loading basement *every subsequent level* had a stray
constraint yanking whichever block happened to land at that index. It launched
a test block to y = -1494 in one frame.

Same class as the `levelFieldCount` leak from turn 7: **anything holding an
index into the world must be cleared with the world.** `world_clear()` now calls
`body_cons_clear()` and resets the Matter pair list.

This bug predates the Matter work — the old solver had it too, it was just never
visible because nothing tested a block near a stale constraint's anchor.

### Still on the old path

Bullets (`bullets_update`), mobs and the player keep their existing solvers.
They are Matter bodies in the JS, so they should migrate to the same pipeline;
doing all four in one turn would have made the failures unattributable.
`engine_onCollisionStart` / `engine_onCollisionActive` hooks exist for when
engine.js's `collisionChecks` handlers move across from physics.c.

---

## Turn 15 — bullet migration: BUILT, TESTED, AND DISABLED

### What landed and works

1. **The Resolver is now body-type agnostic.** `matter.c` addressed `PBody*`
   directly; blocks and bullets are different structs in this port, so it now
   works through `MRef { void *p; MKind kind; }` and an `MView` of pointers
   resolved by `mview()`. `MB_NONE` is static map geometry.
   **This refactor is behaviour-neutral — 1291/1291 before and after.**

2. **`Bullet` gained the Matter fields it lacked**, at the end of the struct:
   `anglePrev, inertia, frictionStatic, positionImpulse, totalContacts,
   isSleeping`.

3. **`Vertices.inertia` ported** (`matter_vertices_inertia`), transcribed from
   matter.min.js: `mass/6 * (sum |cross(v1,v0)| * (v1.v1 + v1.v0 + v0.v0)) / sum |cross|`.

4. **The detector builds bullet-vs-map manifolds**, sets `mapContact` and fires
   `onWallHit`.

### What does NOT work — `mengine.bulletsEnabled = false`

Enabling it produces **wrong dynamics**: bullets gain energy instead of losing
it. The clearest symptom is the pellet frictionAir test — a pellet that should
decay from 56.5 goes *up* to 151.1 — and several mine tests fail because the
mine never arms. The suite also stops completing, so something does not settle.

Two causes identified but not fixed:

- **Integration order.** Matter integrates every body *before* the detector
  runs. `engine_update` was calling `engine_matter_step()` and only then
  `bullets_update()`, so contacts were computed from the previous frame's
  positions. Moving `bullets_update()` ahead of the step fixed the hang at
  test [18] but not the energy gain.
- **`frictionStatic` is 0 on every bullet.** In `solveVelocity`,
  `maxFriction = friction * frictionStatic * 5 * timeScale^2`, so it is 0 and
  the tangent branch always takes the "sliding" path, applying
  `friction * sign * ts^2` clamped only by the tangent velocity. `b.mine` has
  `friction = 1`. Matter's `Body.create` defaults `frictionStatic` to **0.5**,
  which `bullet.js` never overrides and this port never set. That default has
  not been applied because it needs checking against `Body.create` in
  matter.min.js first, and there was no budget left to do that honestly.

**The gate is a flag, not a revert.** All the code is in the build and compiles;
flipping `mengine.bulletsEnabled` to true re-enables it. Blocks remain on the
Matter pipeline (`mengine.enabled = true`) and are unaffected.

### Next turn should start here

1. Read `Body.create` in matter.min.js and set the real defaults on `Bullet`
   (`frictionStatic`, `slop`, `inertia` via `matter_vertices_inertia`).
2. Re-enable `bulletsEnabled` and work the failures one at a time — pellet
   frictionAir first, since energy gain is the clearest signal.
3. Only then look at `b.mine`, whose welding path depends on `mapContact`
   coming from the detector rather than the old solve.

---

## Turn 16 — Body.create defaults verified; energy-gain bug FIXED; migration still gated

### `Body.create` defaults, read out of matter.min.js

```
density .001   restitution 0   friction .1   frictionStatic .5
frictionAir .01   slop .05   inertia 0 (derived)   Body._inertiaScale = 4
```

`Body.setVertices` then does:
`area = Vertices.area` -> `setMass(density*area)` -> **centre the vertices on
their centroid** -> `setInertia(_inertiaScale * Vertices.inertia(centred, mass))`.
`Bullet.local[]` is already centroid-relative, so it feeds straight in.

### THE ENERGY-GAIN BUG IS FIXED

`b.fireAttributes` overrides `friction` to 0.5 and `frictionAir` to 0 but
**never touches `frictionStatic`**, and this port left it at 0. In
`solveVelocity`, `maxFriction = friction * frictionStatic * 5 * timeScale^2`,
so it was 0 and every contact took the *sliding* branch, applying
`friction * sign * ts^2` bounded only by the tangent velocity — pumping energy
in. With `frictionStatic = 0.5` the pellet frictionAir failure (56.5 -> 151.1)
is gone.

Also fixed: **`solveVelocity` must write velocity back.** Matter aliases
`g = bodyA.velocity` and then assigns `g.x = position.x - positionPrev.x`, so
`body.velocity` is *refreshed* inside the solver. The port kept it in a local.
Anything reading velocity after the solve (b.mine's `stillCount`) depends on it.

All three fixes are correct on either path and are live now:
`frictionStatic = 0.5`, `inertia = 4 * Vertices.inertia(local, mass)`
(recomputed by `setDensity`, as `Body.setMass` does), and the write-back.

### Still gated: `mengine.bulletsEnabled = false`

Enabling it no longer pumps energy, but three problems remain:

1. **`b.mine` does not arm.** Test [17] reports `armed=0`. Its welding path now
   takes `mapContact` from the detector rather than the old solve.
2. **The suite hangs at test [18]**, which is `while (bulletCount) run_cycles(30)`.
   That is a *consequence* of (1): a mine that never arms never detonates, and
   its `endCycle` is effectively infinite, so the loop never terminates. Fix the
   mine and the hang goes with it.
3. **Behaviour drift, not bugs.** "block knocked back by explosion" now reads
   |v| = 0 at cycle 85 because friction is real for the first time and the block
   stops sooner. That assertion encodes the old solver's behaviour and needs
   re-baselining against the JS, not "fixing".

**Do not re-enable without budget to work (1) properly** — it is the head of the
chain and everything else is downstream of it.

---

## Turn 17 — BULLETS ARE ON THE MATTER PIPELINE

`mengine.bulletsEnabled = true`. Blocks and bullets are both solved by the
ported Matter Resolver. 1305/1305 green.

### The bug: `anglePrev` was never maintained for bullets

Matter's `Body.update` ends with `e.anglePrev = e.angle, e.angle += e.angularVelocity`.
`bullets_update` rotated the local vertices and advanced `angle` but **never set
`anglePrev`** — harmless for years, because nothing read it.

The Resolver reads it. `solveVelocity` derives angular velocity as
`angle - anglePrev`, so with `anglePrev` stuck at 0 it received the **absolute
angle** instead of the per-frame delta. Combined with lever arms of ~22 (half a
mine's 45-unit length) that produced contact velocities in the tens:

```
solveVel F=-69.329 ...   <- should have been about -1.4
solveVel F=+69.917 ...   <- the second contact then flipped sign
```

The two contacts fought each other and ejected the mine at 36 units/frame. It
never landed, never armed, never detonated, and `while (bulletCount)` in test
[18] hung forever. **One missing assignment produced an energy explosion, a
non-arming mine, and an infinite loop three tests later.**

### How it was found

Not by reading. By tracing `mine_do` per frame (id, y, velocity, angular
velocity, touch, mapContact), then `solvePosition`, then `solveVelocity`. The
position solver was visibly perfect — separation converged 13.483 -> 0.050
(exactly slop) in 6 iterations — which ruled out half the system in one look.
`F = -69` against a body moving at 1.4 pointed straight at the angular term.

**Trace to stderr, not stdout.** A timeout kills the process before stdout is
flushed and the log looks like a crash at the wrong test.

### Also fixed this turn

Nothing else. The `frictionStatic`/inertia/velocity-write-back fixes from turn 16
were prerequisites; `anglePrev` was the last one.

### Verified live, not assumed

`[138]` asserts `mengine.bulletsEnabled`, that a mine landing produces a Matter
pair whose `parentB.kind == MB_BULLET`, that its `mapContact` comes from the
detector, and that it rests at exactly `floorTop - halfHeight + slop`
(92.05 for a 45x16 mine on a floor topped at 100).

### Still on the old solver

Mobs and the player. The player is a compound two-part body and needs
`Body._totalProperties` for its inertia before it can migrate.

---

## Turn 18 — mob.js: the angular path, and status-effect techs

### The predicted `anglePrev` bug was there

Last turn's `anglePrev` finding in bullets was flagged as likely to repeat in
mobs. It did, worse: **`Mob` had no `anglePrev` field at all, and
`mobs_physics` had no angular integration whatsoever.** `torque` was accumulated
(mob.c:821) and then silently discarded every frame.

Three related defects, all now fixed:

| what | was | now |
|---|---|---|
| angular integration | absent | `angularVelocity = (angle-anglePrev)*fa + torque/inertia*delta^2`, then `anglePrev = angle; angle += angularVelocity; torque = 0` |
| idle spin | `angle += lookTorque * 40000` | `torque = lookTorque * inertia` (mob.js:466, :627) |
| inertia | `mass * r^2 * 0.5` ("Matter inertia ~") | `4 * Vertices.inertia(polygon)` per `Bodies.polygon` |

`lookTorque * 40000` vs the correct `lookTorque * delta^2` is a **144x**
overspin, and it bypassed `angularVelocity` so the spin never accumulated or
decayed. Same family as bullet.c's five torque sites from turn 2.

Note mobs are `Matter.Bodies.polygon(x, y, sides, radius)` with `density: 0.001`,
so their inertia comes from the regular n-gon Matter lays out at
`angle = theta/2 + i*theta`, `theta = 2*PI/sides`.

### Status effects

- **`statusDoT`** (10% -> 20%): `startCycle` was never set, so the `%30` tick
  beat was wrong from the first application. The JS uses
  `startCycle: simulation.cycle + 29` — "makes sure it doesn't tick on first
  application". Also added `isRadStackDamage` (`dmg *= 1 + 0.07 * status.length`).
- **`statusSlow`** (14% -> 50%): the inner `applySlow(whom)` is now a real
  function, with `isIceMaxHealthLoss` (caps health at 0.66),
  `isIceKill` (`damage(Infinity)` below 0.34) and `isAoESlow`
  (range^2 = `(200 + 170*rnd)^2`, applied to every other mob in reach).

Remaining constants in both are `simulation.drawList` colours and radii.

### Testing note

`mob_check_status` is the tick driver. A bare `mobs_spawn` mob does **not**
reach it through `simulation_main_cycle` — drive it directly in tests.

### Mobs are NOT on the Matter pipeline, and why

Bullets migrated cleanly because they already carried `local[]` polygon
vertices. **Mobs are circles in this port** (`mobs_physics` does circle-vs-map-
edge resolution) while n-gon builds them with `Bodies.polygon`. Migrating them
means giving mobs real polygon geometry first, which changes every hit test,
knockback and damage path. That is a dedicated turn, not a tail-end of this one.

`Mob.mass` is also still the port's own value rather than
`density * Vertices.area(polygon)`. **NOT CHANGED** — mass feeds damage and
knockback everywhere, and it could not be verified in the remaining budget.

---

## Turn 19 — MOBS ARE ON THE MATTER PIPELINE

`mengine.mobsEnabled = true`. Blocks, bullets and mobs are all solved by the
ported Matter Resolver. 1335/1335 green.

### Mobs now have real polygon geometry

`mob.js` builds them with `Matter.Bodies.polygon(x, y, sides, radius)`, but this
port treated them as circles and `mobs_physics` did circle-vs-map-edge
resolution. `Mob` now carries `local[]` / `nVerts`, laid out exactly as
`Bodies.polygon` does — `angle = theta/2 + i*theta`, `theta = 2*PI/sides` — plus
the Resolver fields (`positionImpulse`, `totalContacts`, `isStatic`,
`isSleeping`). `mob_world_poly()` rotates them by `angle`.

**`MAX_POLY_VERTS` had to grow from 8 to 16**: n-gon spawns mobs with up to 16
sides and an 8-vertex cap silently truncated them. Cost is 67 KB across
`world.map[256]`.

Evidence it is live: an 8-gon of circumradius 40 dropped on a floor topped at
y=200 rests at **163.09**, which is `200 - 40*cos(PI/8) + 0.05` — sitting on a
flat edge at its apothem, slop-deep. The circle approximation could not produce
that number.

### CORRECTION to turn 18's guide entry

Turn 18 flagged `Mob.mass` as "the port's own value rather than
`density * Vertices.area(polygon)`". **That was wrong.** mob.c:303 has
`mass = 0.001 * 0.5 * sides * radius^2 * sin(2*PI/sides)`, which *is*
`density * area` of a regular n-gon. It was correct all along and needed no
change. A test now pins it.

### Why this migration was easy and the bullet one was not

The `anglePrev` bug was fixed preemptively last turn, before any mob touched the
Resolver. Bullets cost two turns because the same bug was found *after* wiring,
through a cascade of unrelated-looking failures. **Fix the body-state fields
first, wire second.**

### Mobs get no global gravity

`simulation.gravity()` covers blocks, power-ups and the player. n-gon applies
mob gravity per mob type inside each mob's `do()`. A bare `mobs_spawn` mob
floats — tests that expect one to land must add the force themselves.

### Still on the old solver

Only the player, which is a compound two-part body and needs
`Body._totalProperties` for its inertia. Check its `anglePrev` and torque
conversions *before* wiring it.

---

## Turn 20 — player.js field systems

### CORRECTION: the player does NOT need `Body._totalProperties`

Turn 19 recommended porting compound-body inertia before migrating the player.
**Wrong.** `player.js:25` creates the body with `inertia: Infinity` — the player
never rotates. `inverseInertia` is 0, so the Resolver's whole angular term
vanishes and no `anglePrev` maintenance is needed.

The one exception is `m.shipMode()`, which calls `Body.setVertices` with the
20-point ship hull; that recomputes a finite inertia, which is why the ship
rotates under `player.torque += torque`. Anything migrating the player must
handle those two regimes separately.

### The field systems are a DATA POOL, not methods

`m.fieldUpgrades` is an array of 11 objects — the same shape as tech.js's effect
pool, and invisible to `project_audit.py` for the same reason. player.js's 60%
covers its 46 methods only.

`tools/field_audit.py` measures the pool by name. **Treat its number with
suspicion:** two matcher revisions gave 17% and 13%, and neither is trustworthy,
because player.c groups fields as commented banners
(`/* -- field 4: molecular assembler -- ... */`) whose text sits *above* the
function and outside any brace-matched body. Verified by hand instead: the
fields are structurally present (dispatch, `fieldRegen` rates, the shared
deflect/grab base) but several distinctive mechanics are stubbed, and
`field_molecularAssembler` says so in its own comment.

**Do not publish a field-pool percentage until the matcher is rewritten against
the banner structure and spot-checked by hand.**

### Ported: `m.fieldUpgrades[4].endoThermic(drain)`

The `endothermic` tech (tech.c:8015) set `tech.isEndothermic` and **nothing in
the port ever read it**. `player.js:5456` is the consumer:

```
endoThermic(drain) {
    if (tech.isEndothermic) {
        const len = 10 * drain
        if (Math.random() < len) for (let i = 0; i < len; i++) b.iceIX(1)
    }
}
```

Now `m_field_endoThermic()`, wired into `m_takeDamage` at the JS's call site
(`min(5 * dmg, 1)`, player.js:804).

Note the fractional loop: `len = 0.5` still runs **once**, so a small drain
prints one crystal whenever the `rnd < len` gate passes. The same
fractional-count idiom appears in `spawn_randomSmallMob`. A test asserting
"len < 1 prints nothing" fails, and the port is right.

---

## Turn 21 — powerup.js

### RESOLVED: the `boostDamage` contradiction (open since turn 10)

`powerup.js:804` declares the boost power-up with
`duration: null, damage: null  //set by "tech: band gap"`. powerup.js **never
writes them** — it only reads them in three places. The sole writer is band
gap's `remove()`, which sets `600` and `1.25`, and n-gon runs every tech's
`remove()` at setup to establish defaults.

**So 1.25 is correct and powerup.c's `0.5` was wrong.** Taking then losing band
gap raised boost damage permanently, from 0.5 to 1.25. Fixed in both
initialisers.

### FLAGGED: `tech_reset` does not run every `remove()`

n-gon's `tech.setupAllTech()` does, and that is the mechanism behind the boost
defaults above. Adding the loop to `tech_reset` **breaks 5 tests** — several C
`remove()` implementations have side effects (they spawn power-ups) that the JS
guards with `if (this.count)`. `Fourier analysis` does exactly that:
`remove() { if (this.count) m.look = m.lookDefault }`.

**Do not switch this on until every `remove()` has been audited for a count
guard.** Reverted rather than shipped; a `FLAGGED, NOT DONE` note sits at the
site in tech.c.

### Ported

- **`onPickUp`** (0/6 -> full): `isTechDamage` (0.1 health cost on a tech
  pickup, with the antiscience-eject branch flagged as DOM), `isPairProduction`
  (+2 energy, `isBarycenter` orbit bot with `endCycle + 1440`), `isMineDrop`
  (`bullet.length < 150`, 50% chance, `isLaserMine` + `input.down` variant), and
  `level.isNoDamage` stamping `noDamageCycle`.
- **`attractHeal`**: pulls heal orbs at `0.015 * mass`, **cancels their gravity**
  (`- mass * simulation.g`) and damps velocity to `0.7x`. This is what
  `tech.isHealAttract` needs — the portal port (turn 5) already referenced it.
- **`dupExplode`**: duplicated orbs decay at `0.003`/frame into
  `b.explosion(pos, 175 + (11 + 3*rnd) * size)`.
- **`spawnDelay`**: added the `cap = 200` limit, the `isChoosing` gate, the
  `+/-50` scatter and `count *= delay`, all of which were missing.

### Most of powerup.js's "NOT PORTED" list is DOM

`techText`, `gunText`, `fieldText`, `showDraft`, `endDraft`, `choose`,
`buildColumns`, `constraintText` and ~10 siblings are HTML card/draft builders.
They inflate the missing-method count and are not gameplay. Judge powerup.js on
`onPickUp` / `spawn*` / `attract*` / `dup*`, not on the raw ratio.

---

## Turn 22 — simulation.js: four blocked flags closed

### Ported

- **`simulation.timePlayerSkip(cycles = 60)`** (simulation.js:98) — runs the
  world forward without the player acting: `cycle++`, `gravity`, `Engine.update`,
  `mobs.loop`, `m.hold` (unless `fieldMode === 7`), `bulletRemove`, `bulletDo`,
  `runEphemera`. `level.custom` and the draw layers are commented out upstream
  too, so nothing is missing.
- **`simulation.zoomTransition(newZoomScale)`** (simulation.js:441) — the live
  body is the ephemera rewrite: 120 cycles (1 if `simulation.testing`), each
  stepping by `(target - zoomScale) / count`, snapping on the last. The older
  `requestAnimationFrame` version above it is commented out; do not port that.
- **`level.fallMode` / `simulation.fallHeight`** (simulation.js:978) — all three
  branches. `"start"` teleports to `enter.y - 3000` with a 160-cycle damper;
  `"position"` clamps x to `fallModeBounds` and drops from `enter.y - 4000` with
  a 180-cycle damper; the default returns to `enter + (50, -20)` and scatters
  bots within 250. The damper shaves 1% off velocity above 70 **and again**
  above 90 — two separate ifs, not an else.

### Flags closed as a result

| site | was |
|---|---|
| tech.c `closed timelike curve` | `NOT PORTED: simulation.timePlayerSkip(60)` |
| powerup.c `isPairProduction` | `NOT PORTED: simulation.timePlayerSkip(15)` |
| level.c `satellite`, `aerie` | `NOT PORTED: level.fallMode = "start"` |
| level.c `rooftops` | `NOT PORTED: level.fallMode = "position"` |

`fallHeight` defaults to 3000 (the value `clearMap` sets), `isAutoZoom` to true.

### A test that had to change

`[135]`'s CTC check used `m.energy` as a proxy for "did the rewind branch run".
Once `timePlayerSkip` actually runs the world, energy moves on *both* paths.
The probe is now `simulation.cycle` advancing by 60, which only the skip branch
does. The upstream unreachability assertion still holds.

### NOT PORTED from simulation.js

`clearMap()` is largely DOM (`document.body.style`, `ctx.setTransform`, the
`color` object, `updateGunHUD`) plus level teardown. Its gameplay parts —
mine-ammo recovery into `b.guns[10].ammo`, `isMutualism` healing,
`isEndLevelPowerUp` consuming leftover orbs, `isHealAttract` / `isDronesTravel`
carrying things to the next level — need the gun array and draft systems, which
are not ported. `Higgs phase transition`'s `clearMap()` trigger therefore stays
flagged.

simulation.js measures 24% by method, but 25 of its 33 gameplay methods are
canvas/DOM (`draw*`, `text*`, `wipe`, `camera*`, `updateGunHUD`). Judge it on the
loop, gravity, ephemera, timePlayerSkip and the fall system.

---

## Turn 23 — the remove() guard audit; tech_reset loop is ON

### The audit

546 `remove()` bodies in tech.js: **95 empty, 134 guarded by `this.count`,
317 unguarded**. Comparing each against its C counterpart:

- 91 C removes lack a guard their JS counterpart has — but **90 of those are
  idempotent** (`tech.isX = false`, `tech.slowFire = 1`). Running them
  unguarded is a no-op. The JS guards them because the same block also does
  DOM/`circleFlare` work, not because the assignment is unsafe.
- Filtering to **unguarded AND non-idempotent** (`+= -= *= /=`) left exactly
  **one**: `t219_strange_attractor_remove`, doing `tech.duplication += 0.11`.

That single missing guard was the whole reason the `tech_reset` loop broke five
tests. Every `tech_reset()` added 0.11 duplication, so power-ups silently
duplicated for the rest of the run — and the count compounded with each reset.

The real JS is:

```js
remove() {
    if (this.count > 0 && m.alive) {
        tech.duplication += 0.11
        powerUps.setPowerUpMode()
        m.damageDone /= this.damage      // 1.1
        this.frequency = 0
    }
}
```

The C had only the `+=` line and none of the guard, the damage undo or the
frequency zeroing. All four are now ported, and `t219_..._effect` gained the
`m.damageDone *= 1.1` it was missing too.

### `tech_reset` now runs every `remove()`

As `tech.setupAllTech()` does. This is how `powerUps.boost.duration/damage` get
their 600/1.25 defaults — powerup.js declares them `null` and band gap's
`remove()` is the only writer.

### The lesson, and the test that enforces it

**A `remove()` must be idempotent unless it is guarded.** `[145]` calls
`tech_reset()` 25 times and asserts `duplication`, `damageDone`, `slowFire` and
`overfillDrain` do not drift, then checks strange attractor's guard from both
sides — held vs unheld, alive vs dead.

Audit command for future removes:

```
grep unguarded removes for += -= *= /=   -> must be zero
```

### Method for finding this class

Do **not** eyeball 546 functions. Script it:
1. classify JS removes by whether `this.count` appears,
2. pull the matching C remove out of the `techList` row (never by index),
3. filter to non-idempotent operators.

91 candidates collapsed to 1 real defect in three scripted steps.

---

## Turn 24 — field_audit.py rewritten; the field pool is 52%

`m.fieldUpgrades` (11 entries, 288 logic constants) is a **data pool**, so
`project_audit.py` has never seen it — the same blind spot that hid tech.js's
547-entry effect pool. `tools/field_audit.py` now measures it, and the number is
**52% (150/288)**.

### Four earlier versions of this tool were wrong. Here is why.

| version | said | actual bug |
|---|---|---|
| 1 | 17% | matched only function *bodies*; the field banners sit ABOVE the function, outside any brace-matched body |
| 2 | 13%, some fields 0% | matched banner sections only — 14-line sections against 36-constant JS bodies |
| 3 | 30% | `text.index('fieldUpgrades')` found a **reference** (`m.fieldUpgrades.length`, ~3000 lines earlier), not the declaration, so every slice started at the wrong offset |
| 3b | 33% | the LAST field's slice used a fixed `pos + 20000` window, overrunning the array and giving `grappling hook` 33 foreign constants from `m.shipMode`'s hull |
| 4 (now) | **52%** | adds call-graph closure |

A field's C implementation is spread over **four** places, and the tool needs all
of them:

1. its banner section `/* -- field N: <name> -- ... -- */` to the next banner,
2. functions whose name encodes the field (`field_plasmaTorch`, ...),
3. every brace-block conditioned on `m.fieldMode == N` (player.c has 24 such
   sites, tech.c 107),
4. **the 2-hop call-graph closure of all of the above** — field 2's entire body
   is 14 lines delegating to `m_pushMobsFacing` / `m_grabPowerUp` /
   `m_regenEnergy`, and without closure it scored 17% while being half present.

### How the bugs were found: hand-checking, not reasoning

Each fix came from taking the **worst-scoring field**, printing its missing
constants, and grepping them by hand:

- `grappling hook`'s missing list contained `13.780113820536943` and friends —
  obviously not grappling-hook code. That exposed the slice overrun.
- `perfect diamagnetism` reported `0.35` and `250` missing, but `grep` found
  them in player.c. That exposed the absent closure.
- `plasma torch` reported 30 missing and they were **genuinely absent** — the C
  is a plain range + `m_lookingAt` cone with `0.02 * fieldDamage`, against the
  JS's full plasma arc (`0.997` decay, `6.28` sweep, `1600` reach,
  `isPlasmaRange` / `isPlasmaBall`). That confirmed the number.

`field_audit.py --show "<field>"` prints the missing list. **Use it on the worst
field before trusting any future figure from this tool.**

### Current standing (52%, worst first)

`plasma torch` 35, `pilot wave` 41, `negative mass` 45, `wormhole` 45,
`perfect diamagnetism` 50, `metamaterial cloaking` 54, `time dilation` 65,
`molecular assembler` 68, `grappling hook` 70, `standing wave` 85.

---

## Turn 25 — negative mass ported; plasma torch and pilot wave are BLOCKED

### Ported: `negative mass` 45% -> 61%

The C had the wrong code entirely: it used the **secret ephemera's** logic
(range 1700, `0.012 * dist/1000` push, `1.1` anti-gravity) as the *main hold*.
The real hold is `moveThis(who, range, mag = 1.06)` — cancel gravity times `mag`
on everything inside an **easing** radius, and carry it sideways with the player
at `FxAir * mass / 10`.

Six arms, all now present:

| tech | input | FxAir | radius eases to | mag | player |
|---|---|---|---|---|---|
| isFlyFaster | down | 0.01 | 500 | **0** | `+0.5 g` |
| isFlyFaster | up | 0.01 | 1100 | 1.8 | `-2.25 g`, 5x energy |
| isFlyFaster | — | 0.01 | 800 | 1.06 | — |
| — | down | 0.005 | 400 | 0.7 | `-0.5 g` |
| — | — | 0.005 | 650 | 1.06 | — |

`fieldDrawRadius = fieldDrawRadius * 0.97 + target * 0.03` — it **eases**, so a
test must pre-warm it or nearby objects are out of range on the first frame.

NOT PORTED and flagged inline: the `input.up` arm of the non-`isFlyFaster`
branch. Its constants were not confirmed in the source read, so it is flagged
rather than guessed.

### BLOCKED, not skipped: `plasma torch` and `pilot wave`

Both were on the plan and neither is a transcription job:

- **`plasma torch`** (35%): its remaining constants live in `m.plasmaBall` — a
  tech-gated `Bodies.circle` with nested ephemera, `radiusLimit` scaling and an
  `effectRadius` that depends on `tech.isPlasmaRange` — plus a 5-key secret
  (←↓→→↓) that spawns a target-seeking plasma ephemera. The field's own
  `effect()` is only `fieldMeterColor` + `set()`.
- **`pilot wave`** (41%): needs a dedicated physics-body slot for the steerable
  collider, which the port has no allocation for.

Each is a turn of its own. **Do not attempt them alongside another field.**

### Watch out: editing between field banners

Replacing the text from one `field N:` banner to the next deleted
`m_field_endoThermic`, which had been placed just above field 4's banner in
turn 20. The build failed at link time, not compile time. Check what else lives
in the gap before replacing a banner-to-banner span.

---

## Turn 26 — wormhole 45 -> 76%, perfect diamagnetism 53 -> 61%; pool 55 -> 61%

### `wormhole`: the block half of m.hole was missing

The power-up suction and the vertical-jump secret were already ported. Absent was
the **block** loop (`suckRange 500`, `shrinkRange 100`, `shrinkScale 0.97`,
`slowScale 0.9`):

- pick the nearer mouth, and inside `suckRange` set
  `velocity = velocity * slowScale + unit(mouth - pos)` — a unit-magnitude pull,
  not a force,
- inside `shrinkRange`, `Body.scale(shrinkScale, shrinkScale)` each frame,
- when `mass < 0.05` the block is swallowed: `fieldRange *= 0.8`,
  `energy += 0.03 * coupling * level.isReducedRegen` (gated on
  `m.immuneCycle < m.cycle && m.coupling > 0`), `isWormholeWorms` fires
  `1 + floor(4*rnd)` worms at `fieldRange * 0.4` from mouth 2 with velocity
  `perp(hole.unit) * -10`, and `isBlockDup` adds `0.02` to `blockDupCount`
  while it is under `0.4`.

`m.hole.unit` has no C field; it is `norm(holePos2 - holePos1)`.
Mob shield links run the other way in this port: the JS matches
`mob[j].id === mob[i].shieldID`, the C walks `mob[j].shieldOwner`.

### `perfect diamagnetism`: m.perfectPush

Its deflection was using the generic `m_pushMobsFacing`. The real
`m.perfectPush` filters on `isUnblockable`, the `fieldThreshold` cone and line of
sight, sets `fieldCDcycle = cycle + fieldBlockCD + (isShielded ? 10 : 0)`, sprays
ice IX per coupling point (`0.1 * coupling - i > rnd`, angle
`fieldAngle + 4 * fieldArc * (rnd - 0.5)`, radius `fieldRange * (0.6 + 0.3*rnd)`,
speed `6 + 6*rnd`, gated on `bullet.length < 250`), and applies
`tech.deflectDmg` electricity — 6x through a shield, 3x to a mob bullet with
`isBlockRadiation`.

### Field constants belong in setField, not the per-frame hold

`fieldBlockCD = 3` and `grabPowerUpRange2 = 10000000` are set by the JS field's
**`effect()`**, which runs when the field is selected. Putting them in the hold
means they are absent until the player first holds the field button, and
`m_setField` had already reset them to base. Three test failures, one cause.

### Push direction

`unit = norm(fieldPosition - mob.position)` points from the mob TOWARD the field,
so `force -= unit * mass * 0.005` pushes the mob AWAY. A mob at +x of the origin
therefore gets a **positive** force.x. My first assertion had this backwards.

---

## Turn 27 — cloaking 58 -> 77%, negative mass 64 -> 88%; pool 61 -> 67%

### THE CLOAK TRIGGER WAS WRONG

`field_cloaking` set `m.isCloak = true` while **`input.field` was held**. That is
not the mechanic. In the JS:

```js
if (m.energy < 0.05 && m.fireCDcycle < m.cycle && !input.fire) m.fireCDcycle = m.cycle
if (m.fireCDcycle + 10 < m.cycle && !input.fire) { ...enter cloak... }
else if (m.isCloak) { ...exit cloak... }
```

The cloak is **automatic**: it comes on 10 cycles after you stop firing, and
`input.field` is the *grab*. Two existing tests asserted "cloaked while field
held" — they encoded the bug, and are now re-baselined.

Also ported: `enterCloakCycle` / `sneakAttackCycle` stamps,
`isCloakHealLastHit` (`heal = min(0.75 * lastHit, energy)`), `isCloakStun`
(stun 120 within `fieldDrawRadius * 1.25`, LoS-gated, skipping `isBadTarget`),
and the field-size behaviour: cloaked `fieldRange = fieldRange*0.85 +
smallFieldRadius` (fixed point `smallFieldRadius/0.15`), `fieldDrawRadius =
fieldRange * 1.1`, and uncloaked regrowth of `+90` per cycle up to 4000.
`smallFieldRadius` toggles 130 <-> 70, which is the 4.5x <-> 6x decloak damage.

**NOT PORTED (flagged):** `tech.isIntangible` swaps every non-orbit bot's
`collisionFilter.mask` to drop `cat.body | cat.mob`. `Bullet` has no per-category
mask here, only `noMapCollide`, so faking it would also change map collision.

### negative mass: the flagged arm is closed

Turn 25 flagged the `input.up` arm of the non-`isFlyFaster` branch. Confirmed and
ported: `energy -= 5 * negativeMassCost`, radius eases to **850**,
`force.y -= 1.45 * mass * g`, `verticalForce(..., 1.38)`. The neutral arm also
had a missing `force.y -= 1.07 * mass * g` slow upward drift.

The 5-key secret (left-up-right-up-up) is now `m_negativeMass_attract()`: costs
`0.13` when `negativeMassCost` is set, installs a 60-cycle ephemera that
**attracts** everything within `1700` at `0.012 * dist/1000 * mass`, cancels
`1.1x` gravity and damps velocity to `0.9`.

### The player clock is not the simulation clock

`m.cycle` and `simulation.cycle` are different counters, and `m_field()` advances
neither. Six test failures came from incrementing `simulation.cycle` while the
gate under test read `m.cycle`. Back-date `m.fireCDcycle` instead.

---

## Turn 28 — diamagnetism 61->86%, molecular assembler 73->95%, time dilation 71->88%; pool 67 -> 73%

### I FABRICATED A CONSTANT. Recording it so it does not recur.

The JS is:

```js
const angleReduction = 0.5 + 0.7 * (Math.PI / 2 - Math.min(Math.PI / 2, Math.abs(m.angle + Math.PI / 2)))
```

I read that line from a 100-character-truncated grep, assumed the parenthesised
term was normalised, and wrote `/ (M_PI / 2)`. **There is no such division.**
It flattened the glide's range from 0.5..1.6 to 0.5..1.2 — a silent 33% weakening
of `perfect diamagnetism`'s core mechanic, and it compiled and passed.

Caught only because a test asserted the wrong direction and made me re-read the
full line. **Never transcribe from truncated grep output. Widen the window
(`grep -o "expr.\\{0,140\\}"`) or slice the file.**

### perfect diamagnetism

`fieldRange = 180 + 12*wave + 100*isBigField`, `fieldArc = 0.35 + 0.045*wave +
0.065*isBigField` with `wave = sin(m.cycle * 0.022)`, then
`calculateFieldThreshold()`. The glide: while `velocity.y > 1`,
`force.y -= angleReduction * (isBigField ? 0.95 : 0.5) * mass * g`, a `0.0007 *
angleReduction * mass` horizontal push in the direction of travel, and
`velocity.y *= 0.98`. `isFloatEnergy` pays `12 * fieldRegen * isReducedRegen`
back while gliding. **angleReduction peaks at `angle = -PI/2` — facing UP glides
hardest, not sideways.**

### molecular assembler: the molecularMode dispatch

| mode | drain | prints |
|---|---|---|
| 0 | 0.2 | `b.flea` at `35 * scale`, speed `crouch ? 20+8rnd : 10+3rnd` |
| 1 | 0.33 | `b.missile` at `30 * scale`, speed -15, plus `perp * 0.08` scatter and `force.y += 0.005` |
| 2 | 0.04 | three `b.spore` at `6.28*rnd`, offset `unit*25`, velocity `unit*10`, each gated on `energy > 3*drain` |
| 3 | 0.9 | radioactive drone — **NOT PORTED**, needs a spawn set this port does not assemble |

Every arm calls `endoThermic(drain)`. The 7-key mode toggle is input-driven and
NOT PORTED.

### time dilation has TWO variants

The port ran the `isRewindMode` one unconditionally. The **default** is a flat
`drain = 0.0026 / (1 + 0.05 * coupling)`, plus `tech.isTimeStop`, which freezes
time automatically while standing still on the ground and not firing.

The rewind variant now walks `rewindCount += 2` back through `m.history[600]`,
and at `> 599` resets: `resetHistory()`, a 60-cycle lockout, and
`immuneCycle = m.cycle` so harm immunity ends with the history.

---

## Turn 29 — the m.plasmaBall subsystem; plasma torch 43 -> 67%, pool 73 -> 78%

`tech.isPlasmaBall` replaces the plasma cone with a growable, throwable sensor
ball. It is a `Bodies.circle` with its own methods, now a struct on `m` plus an
eight-function API in player.c.

### Defaults (Bodies.circle options, player.js)

`isSensor: true`, `frictionAir: 0`, `alpha: 0.7`, `drain: 0.0018`,
`radiusLimit: 10`, `damage: 0.7`, `effectRadius: 10`, radius 1.

### The methods

| JS | behaviour |
|---|---|
| `setPositionToNose()` | nose = pos + `27 * scale` along `m.angle`; `effectRadius = 2 * circleRadius`; position = nose + `normalise(nose - m.pos) * effectRadius` |
| `fire()` | drain **0.06**, detach, `speed = 5 + min(15, 80 / mass)`, velocity `(player.vx * 0.4 + speed*cos, speed*sin)` |
| `scale(s)` | only shrinks **above** `radiusLimit` |
| `reset()` | `Body.scale(1 / circleRadius)` back to radius 1, `alpha 0.7`, `isOn = false` |
| `do()` | `effectRadius = 2r * (0.6 + 0.4 * isPlasmaRange)`; map contact erodes an attached ball by `max(0.9, 0.99 - 0.1/r)` and detonates a thrown one; mobs inside `effectRadius + radius` take `damage * (isControlPlasma && !isAttached ? 2 : 1)` and are slowed to **0.6x** above speed 5, **0.93x** below; mobs inside `dischargeRange = 150 + 1600*plasmaDischarge + 1.3*effectRadius` with line of sight join an arc list, and each arc has a `plasmaDischarge` chance to hit a random member for **4x** damage |

### Growth while held

`scale = 1 + 16 * max(1, r)^-1.8`, or `48` with `tech.isCapacitor`, and a second
`16` application while `energy > maxEnergy`. `Body.scale` on a circle scales
`circleRadius` linearly and **mass by scale^2** — the throw speed depends on
mass, so getting that wrong changes how far a charged ball flies.

### Still missing (15 of 46)

The 5-key secret (left-down-right-right-down) that spawns a target-seeking plasma
ephemera, and the `explode()` draw burst. `m_plasmaBall_explode()` is a
documented no-op: both JS call sites `reset()` immediately after, and that half
is ported.

---

## Turn 30 — the pilot wave collider; 44 -> 78%, pool 78 -> 83%

**No field is structurally blocked any more.** All ten are at 67-95%.

### The collider

`Bodies.polygon(m.pos, 8, 35)` with `friction 0`, `frictionAir 0.12`, and
`collisionFilter { category: cat.player, mask: cat.map }` — it collides with the
**map and nothing else**. Because it is not in `world.bodies`, it gets its own
Verlet step (`m_pilotCollider_step`) using the same integrator and the same
`MATTER_SLOP` separation as every other body.

### Steering

```
fieldMassScale = max(1.5, fieldMass^0.3)
scaledMag      = 0.00000017 / fieldMassScale * mag^2     // mag SQUARED:
                                                         // fine control up close
push           = normalise(mouse - collider.pos) * scaledMag
cap            = 0.17 / fieldMassScale
```

`fieldMass` accumulates every block inside the radius each frame, so a loaded
field is measurably harder to steer — there is a test for it (9.09 -> 1.06).

### Radius and drain

| line of sight to the player | radiusGoal | smooth | drainPassive |
|---|---|---|---|
| blocked | 0 | 0.995 | `1.5 * fieldRegen * drain` |
| clear | `max(50, 250 - 2 * collider.speed)` | 0.97 | `fieldRegen * drain` |

`tech.isNoPilotCost` zeroes the drain **and inverts the button** — the field is
on when it is NOT held. Running out of energy sets a 60-cycle cooldown and
collapses the radius.

### Dragging

Blocks inside `fieldRadius` and not `isNotHoldable` cost
`drain * speedChange * mass * 0.000095`, take the collider's velocity outright,
have their spin damped to `0.8x`, get a `0.0001 * mass * |sub|` pull toward the
field centre, and have gravity cancelled. `speedChange` is
`max(0, speed - lastSpeed)`, so only *accelerating* the field costs energy.

Power-ups within `1.2 * fieldRadius` are consumed outright (the `+200` in the
distance test is in the JS, not a fudge).

### Still missing (7 of 32)

The 7-key secret (down-down-right-down-left-down-down) that prints a platform
block under the player, and `tech.isPrinter`'s block-growing branch.

---

## Turn 31 — three maps ported: crossfire, stronghold, shipwreck. level.js 44 -> 49%

### crossfire (100%, 96/96), stronghold (97%, 129/133), shipwreck (100%, 187/187)

All 1:1: geometry, hazard pits/boost pads, the difficulty-gated boss ladders,
mob spawns, power-ups. `stronghold`'s 4 misses are a genuine engine gap (below).

### ENGINE BUG FOUND: `MAX_BODIES` was 64, and real maps need hundreds

`shipwreck` alone spawns 85 blocks with `spawn.bodyRect`. `office` needs 444,
`warehouse` 465, `sewers` 598. With the old cap, **every block past the 64th
was silently dropped** (`body_add_rect` returns 0 past the limit) — this would
have broken every dense map ported so far without a single test noticing,
because nothing had ever spawned more than ~30 blocks before. Raised to 700.
This is not a shipwreck-specific fix; it was blocking three of the largest
unported maps outright.

### FLAGGED, not faked: `stronghold`'s circle-above-door mechanism

```js
map[map.length] = Bodies.polygon(2325, -205, 0, 15);   // a circular map body
spawn.bodyRect(2325, -180, 15, 170, 1, spawn.propsDoor);
consBB[...] = Constraint.create({ bodyA: body[...], pointA:{x:0,y:-90},
                                   bodyB: map[...], stiffness: 1 });
```

No map-circle constructor exists in this port (`map_add_poly` takes an explicit
vertex list). Approximating a circle as an N-gon was **not** done — that would
be inventing geometry the source doesn't specify a segment count for. The door
body and its swing constraint are consequently also not ported: a door with
nothing to swing from would be a new bug, not a partial port. 4 constants
(`180 205 2325 65`) are flagged at the site.

Also not ported project-wide: `spawn.bodyRect`'s 6th argument
(`spawn.propsSlide` / `propsHoist` / `propsDoor` / `propsFriction` /
`propsIsNotHoldable`) — this port's `spawn_bodyRect(x,y,w,h,chance)` has no
prop-function slot. Blocks are placed with the correct position/size/chance;
friction/slide/hoist/door specialisation is not. Affects every map that uses
these props, not just stronghold.

### Test bug found in my own work, not the port

`spawn_spawnChance`'s ambient mob cap is `5 * log(levelsCleared + 1)` (or a
flat 2 at `difficultyMode == 1`). My shipwreck test left `levelsCleared = 0`,
so `log(1) = 0` and the cap was **0** regardless of difficultyMode — mobs
correctly refused to spawn. Not a level.js bug; a test-setup bug. Any map test
asserting a mob count must set `level.levelsCleared` to something realistic.

### Method for these three turns

Slice the source with brace-matching (not grep) for the whole function body,
confirm every C helper's signature before writing a call, and for
high-repetition maps (shipwreck's 279 geometry lines) extract programmatically
with a regex per call-shape rather than transcribe by hand — faster and it
cannot introduce a typo the audit would show as 100% while human error slipped
a digit.

Maps done: satellite, rooftops, aerie, basement, crossfire, stronghold,
shipwreck (7). 65 remain.

---

## Turn 32 — corridor ported (96%, 189/197); level.js 49 -> 50%

`vents` and `towers` were sized and set aside deliberately: both need real new
machinery (vents has two buttons gating manual wind-zone application to
body/mob/bullet/powerUp/player plus a rotor and a dynamically-retargeted
constraint pointA; towers needs a `spawn.bodyVertex` with a material-options
object this port's signature doesn't carry, plus a swinging block whose
constraint LENGTH is animated by `sin(cycle * rate)`). Neither is a
transcription job. `dojo` was not reached this turn.

### corridor — a real state machine, not a stub

Two buttons hand control of `mover[0]`'s direction back and forth: whichever
button is "up" (unpressed) is watched; when something presses it, the OTHER
button takes over, the mover's `VxGoal`/`force` flip sign, and any block
sitting on the button that just took control gets a velocity kick.

Implemented as a **controller field** — `LevelField.fn` is generic, so a field
with no geometry of its own and a callback that reads two button indices and
a mover index (stored in `f1`/`f2`/`f3`) works. This is the same pattern used
for `closed timelike curve` and `Higgs phase transition` in tech.js.

### A transition-detection bug caught before it shipped

My first draft checked `if (br->b1) { if (!br->b1) ... }` — dead code, because
`button_do()` for both buttons already ran earlier in the same
`level_run_fields()` pass (buttons are pushed before the controller), so by the
time the controller reads `b1` it already reflects *this* cycle's press/release.
The JS's `if (isUp) { query(); if (!isUp) }` needs the value **before** that
query, which this engine has already overwritten by the time a same-cycle
controller runs. Fixed by having the controller remember last cycle's state in
its own unused `f4`/`aux` slots and diff against that — not the state, which
level_run_fields() had already advanced.

**General lesson for any future controller field**: if you need "was this true
last cycle, and is it false now", you cannot read another field's live state
inside the same pass and expect it to still hold the pre-pass value. Store it
yourself.

### A test bug caught the same way

My first test simulated "buttonLeft released" by setting `b1 = false` directly
and moving the player away — which `button_do()` immediately overwrote back to
`true`, since nothing was on it. Fixed by actually standing the player on the
button so `button_do()` does the real transition.

### 8 "missing" constants, all accounted for

6 are draw colours/styles (`0.09`, `255`, `444`, `500`-as-fillRect,
`850`-as-fizzler-arg). The remaining 2 (`1200`, `500`-again) live only inside
`spawn_mapVertex` path strings — the same string-literal audit artifact noted
in earlier map turns.

Maps done: 8 of 72 (satellite, rooftops, aerie, basement, crossfire,
stronghold, shipwreck, corridor).

---

## Turn 33 — HVAC (90%) + buttonbutton (100%); level.js 50 -> 52%

### `dojo` was read and declined

It contains a **recursive pathfinder** (`pathFind` branching over a
`pathPoints` graph with `Matter.Query.ray` obstruction tests and hop-count
minimisation), plus `vanishes`/`smoofes` arrays. That is an algorithm, not
transcription. Deferred with `vents` and `towers`.

### A better way to pick maps

Rather than sorting by line count, the unported list is now scored by counting
machinery keywords in each body:

```
hard = count of: 'function ', 'Constraint.create', 'Query.ray', 'Query.region',
                 'ephemera', 'requestAnimationFrame', 'bodyVertex', '=> {'
```

Sorting by `(lines, ctx, hard)` surfaced `HVAC` (78 lines) and `buttonbutton`
(106) — both of which needed **zero** new machinery — where a line-count sort
alone had pointed at `dojo` and `vents`. Worth reusing: line count does not
predict portability, keyword density does.

### HVAC

Nearly pure geometry plus three `level.wind` zones. Two things worth recording:

- its button starts **pressed** (`isUp = false`), which is unusual;
- **every** mob, boss and power-up call in the JS is commented out, so the map
  genuinely spawns nothing. A test asserts `mobCount == 0` so that a future
  "fix" adding spawns gets caught.

4 missing constants: 2 are colour strings (`330`, `474444`), 2 are `edge`/`hh`
locals the JS declares and never uses.

### buttonbutton (100%)

`level_transport_stops` already implements the JS's `changeDirection`
auto-reverse at the stop bounds, so no new code was needed for the train.
`spawn_nodeGroup(x, y, type)` takes no node count — the JS passes 6 and this
port picks its own 4-6; flagged at the site.

Maps done: 10 of 72 (satellite, rooftops, aerie, basement, crossfire,
stronghold, shipwreck, corridor, HVAC, buttonbutton).

### Remaining low-machinery candidates, pre-scored

`reactor` (150 lines, hard 1), `fortress` (140, hard 1), `testChamber`
(263, hard 1), `harpoon` (90, hard 1), `mine` (87, hard 1 — but it is a
training level needing `b.giveGuns` / `level.trainingText`), `trial`
(186, hard 2), `tlinat` (221, hard 2).

---

## Turn 34 — fortress (100%), harpoon (100%), HVAC follow-on; level.js 52 -> 53%

### BUG FOUND: `spawn_byName` silently downgrades bosses

`spawn_byName(name, x, y)` walks `spawnTable[]` and, on a miss, falls back to
`spawn_starter` — "so the level still populates instead of silently spawning
nothing". But **`spawnTable[] does not contain any bosses`**, while
`spawn_laserBoss`, `spawn_blinkBoss`, `spawn_shooterBoss`,
`spawn_launcherBoss` and `spawn_pulsarBoss` all exist as real C functions.

So any map calling `spawn_byName("laserBoss", ...)` got a **tier-0 starter mob
with `isBoss` never set** — no error, no warning, and a test asserting "a boss
spawned" fails in a way that looks like a map bug. `fortress` now calls the
five boss functions directly through a switch.

**Check `spawnTable[]` before using `spawn_byName` for anything above tier 0.**
Any already-ported map that routes a boss through it has the same defect.

### fortress (100%, 180/180)

Pure transcription. Its boss line is
`spawn[[...10 names...][Math.floor(Math.random() * 5)]]` — the index is `rnd*5`
over a **ten**-name list, so only the first five names are reachable. The last
five are dead entries in the source; do not port them as if they were live.

### harpoon (100%, 45/45)

A training level: `b.resetAllGuns()` + `b.giveGuns("harpoon")` (the C takes the
`GUN_HARPOON` enum, not a string), twelve `level.vanish` platforms, eight
`spawn.grower`, and a pity-heal pair gated on `m.health < 1`. Tests cover both
health branches and assert the inventory is exactly one gun.

### reactor and testChamber declined

`reactor` is an arena state machine: two doors that lock the player in, a
`Query.collides`-gated re-open if a block jams them, a boss-wave selector with
five weighted branches, a 250-mob punishment branch for low `mobDeaths`, and
periodic mob containment that teleports strays back into the arena. Not
transcription.

Maps done: 13 of 72 (satellite, rooftops, aerie, basement, crossfire,
stronghold, shipwreck, corridor, HVAC, buttonbutton, fortress, harpoon,
+ gauntlet).

---

## Turn 35 — the spawn_byName boss sweep; 42 bosses added to spawnTable

### Blast radius: smaller than feared, latent risk much larger

**Zero live `spawn_byName` boss calls remained in level.c** — turn 34's fix
removed the only one. So no already-ported map was affected. But the hazard was
still armed for the 59 unported maps: level.js references **44 distinct boss
names**, and `spawnTable[]` contained **none of them**.

`spawn_byName` falls through to `spawn_starter` on a table miss "so the level
still populates". That defensive fallback is exactly what hid the bug: a boss
request produced a tier-0 mob with `isBoss` never set, no error, no warning.

**Fixed centrally**: all 42 bosses that have C implementations are now in
`spawnTable[]`. 17 needed thin adapters because `SpawnEntry.fn` is
`(x, y, radius)` while the constructors take four different shapes:

| shape | count | adapter |
|---|---|---|
| `(x, y, radius)` | 25 | none needed |
| `(x, y)` | 5 | `sb_*` drops radius |
| `(x, y, radius, isSpawnBossPowerUp)` | 6 | passes `true` |
| `(x, y, radius, gridX, gridY, flipHead)` | 3 | passes `0, 0, false` |
| `(x, y, vertices, radius)` / `(x, y, radius, isNonCollide)` | 2 | reorders / passes `false` |

`bladeBoss` and `restoreBoss` are referenced by level.js but have **no C
implementation at all** — still absent, now explicitly known.

`pickList` is built from `mobTypeSpawnOrder`, not `spawnTable`, so the new
entries cannot leak into random mob spawns. A test asserts 0 bosses in 200
`spawn_randomMob` calls.

### BUG FOUND: pulsarBoss was not a boss

The regression test came back 22/23. Investigating rather than loosening the
assertion found that C `spawn_pulsarBoss` set neither `isBoss` nor
`damageReduction`, while the JS sets `me.isBoss = true` and
`me.damageReduction = 0.29`. Both added.

**I nearly dismissed this as correct.** A 700-character window of the JS body
did not reach the `isBoss` line, and I briefly concluded "the JS doesn't set it
either". That is the exact truncation trap recorded in turn 28. The habit that
caught it: grep the whole brace-matched body for the specific field rather than
eyeballing a fixed-size slice.

### Reusable check

```
grep every "<name>Boss" in level.js -> does spawn_<name>Boss exist in spawn.c?
                                    -> is "<name>Boss" in spawnTable[]?
```
Both must be true, or the boss silently becomes a starter mob.

---

## Turn 36 — mine ported (98%); trial and tlinat declined

### TOOL BUG: method_diff measured the wrong `mine`

`mine` exists in **both** spawn.js (a mob) and level.js (a training map).
`method_diff.py` walks `PA.PAIRS` and takes the first match, which is spawn.js —
so the level map was being scored against a completely unrelated mob, reporting
69% with nonsense "missing" constants (`0.45`, `190`) that appear nowhere in the
map. Measured against the correct body it is **98% (40/41)**.

`method_diff.py` now takes `--file=level.js` to force the source. **Any name
that exists in two JS files must be measured with it.** Known collisions so far:
`mine`, `laser`, `boost`. This is the same hazard recorded in turn 9; it has now
produced a wrong number twice, so the fix is in the tool rather than the habit.

### mine (98%)

A training map: `b.giveGuns(GUN_MINE)`, twelve map rects, and a button that
spawns one `exploder` per press and slams it downward at 20. The press-latch
(`button.isReady`) is a controller field — the same pattern as corridor's
mover-swap. Tests confirm holding the button yields exactly one mob, not one
per frame, and that the ammo-refill only fires when the gun is dry AND no ammo
is already on the field.

The single missing constant, `1635`, is the instruction-counter threshold —
text-only, flagged inline.

### trial and tlinat declined, with reasons

- **`trial`** defines two custom mob types inline (`assassin`, `mercenary`) with
  their own `do()` closures, `onDamage` handlers, wall-clock lifespans via
  `window.performance.now()`, and a `randomWave` generator. That is new mob
  code living inside a map.
- **`tlinat`** implements **boids flocking** (cohesion/separation/alignment over
  all mobs) plus its own `ghoster` variant.

Neither is transcription. Both belong with the `Query.region` machinery batch.

Maps done: 14 of 72.

### The transcription seam has closed

Every remaining unported map now needs at least one of: `Query.region`-style
body iteration, `bodyVertex` material options, inline custom mob definitions,
or an arena state machine. There are no more "read it and type it" maps.

---

## Turn 37 — the Query.region machinery; wind zones built and tested

### FOUND ON ARRIVAL: matter.c did not compile

`make headless` reported 2 errors at the start of this turn — partial
`Query.region` work from an earlier turn referenced `powerUp` / `powerUpCount`
without including powerup.c. **The zip shipped in a non-building state.** Fixed
by adding the `POWERUP_INTERFACE_ONLY` include.

Lesson: the clean-room verify at the end of each turn unzips and builds, but the
*start* of a turn must re-verify too — an interrupted turn can leave the tree
broken in a way the previous turn's own verification never saw.

### Query.region verified against matter.min.js

```
Query.region  = filter bodies whose bounds overlap, with an `outside` inversion
Bounds.overlaps = a.min.x <= b.max.x && a.max.x >= b.min.x
                  && a.max.y >= b.min.y && a.min.y <= b.max.y
```

The C `matter_bounds_overlaps` matches character for character. The `outside`
flag is **not** implemented — level.js never passes it (checked all 40 call
sites), so it is a genuine non-need rather than an omission.

### level_windZone — the reusable primitive

`vents`' `applyWind(zone, bodies)` runs `Query.region` over **five** lists:
`body`, `mob`, `bullet`, `powerUp` and `[player]`, skipping statics, adding
`zone.force` with the **x term halved past x > 650**.

`level_windZone(boundsMin, boundsMax, force, halfPastX, gateUpIdx,
gateDownIdx, gatedMaxX)` generalises it:

- `gateUpIdx` — the zone only blows while that button field is **up**
- `gateDownIdx` + `gatedMaxX` — reproduces `bounds.max.x = bu0.isUp ? 3050 : -800`,
  a button that *shrinks* the zone rather than switching it off
- `halfPastX = 0` disables the halving

Twelve tests: each of the five body classes pushed, bodies outside the bounds
untouched, statics skipped, the halving exact, and both gate polarities.

### Test trap repeated (turn 32's, again)

Clearing a button's `b1` by hand does nothing — `button_do()` runs every cycle
and resets it. Press it by moving `m.position` onto the button.

### Status

`vents`, `towers`, `dojo` and `reactor` are no longer blocked on region
iteration. `towers` still needs `bodyVertex` material options; `dojo` still
needs its recursive pathfinder; `reactor` still needs its arena state machine.
**The primitive is built and proven, but none of the four is ported yet** —
that is the next turn's work, not this one's.

---

## Turn 38 — vents ported (96%); constraints gained a pointB offset

### New capability: `body_cons_pin_at(a, point, pointB, stiffness, damping)`

The old `body_cons_pin` pinned a body's **centre** to a fixed anchor. Matter's
`Constraint.create` takes a `pointB` **body-local offset**, and vents' door
hangs from two constraints at `pointB {x: +300}` and `{x: -300}` — a hinge at
each end of a 700-wide slab. Without the offset that door cannot be expressed
at all; with a centre-pin it would be a rigidly-held block, not a swinging one.

`BodyCons` now carries `pointB`, and the solver rotates it by the body's angle
before measuring:

```
attach = body.pos + rotate(pointB, body.angle)
delta  = anchor - attach
```

### vents (96%, 131/137)

Wind zones via last turn's `level_windZone`, an elevator, two spinners, a
mover, a rotor, two buttons, the hinged door, and a **controller field** that
retargets the door's connector anchor between `(-1150, -550)` and
`(-1000, 100)` as bu0 is pressed.

The 6 remaining constants are all `spawnStreamer` — a decorative ctx ribbon.

**Caught by measuring**: my programmatic extractor silently dropped
`spawn.randomLevelBoss(472, -1403)` and `spawn.secondaryBossChance(-2056, -3178)`
because they did not match its `mapRect`/`bodyRect`/`randomMob` patterns. The
audit's missing-constant list is what surfaced them — 93% -> 96% once added.
**When extracting a map programmatically, diff the audit's missing list against
the "decoration only" expectation; anything else is a dropped call.**

### FLAGGED: wind zone 1's second gate

The JS applies zone 1 only when `bu1.isUp && !bu0.isUp`.
`level_windZone` has one `gateUp` slot, taken by bu1, so the `!bu0.isUp`
condition is absent — zone 1 blows whenever bu1 is up. Flagged inline rather
than faked; fixing it means a second gate slot on the field.

### Button polarity — recorded because it cost three test iterations

`button_do()` sets `isUp = true` whenever **nothing is standing on the button**.
So a button with the player away is UP, and its gated effect is ON. Pressing it
turns the effect OFF. `level.js:42` sets every button `isUp = false` at
creation, but the first `level_run_fields()` raises any unoccupied one.

Maps done: 15 of 72.

---

## Turn 39 — towers (96%); bodyVertex options; the vents flag closed

### spawn_bodyVertex_opts

`spawn.bodyVertex(x, y, path, options)` is used 6 times in level.js, 3 with an
options object — and both distinct objects are identical:
`{ density: 0.0002, friction: 1, frictionStatic: 1, frictionAir: 0.2,
isNotHoldable: true }`. Added as `spawn_bodyVertex_opts` rather than changing
the existing 3-arg signature. `density` feeds setDensity (mass = density*area).

### towers (96%, 175/182)

Seven boosts, two portal pairs, `fallMode = "position"` with bounds, and a
600-wide slab swinging between two constraints whose **lengths** are animated:

```
blockCycle++            (starts at 180)
block.force.x   = 0.004 * sin(blockCycle * 0.011 + 0.2) * mass
constraint1.len = 1550 + 1630 * sin(blockCycle * 0.011)
constraint2.len = 1550 + 1630 * sin(blockCycle * 0.011 + PI)   // antiphase
```

plus a 25-cycle ephemera that drops the slab's `frictionAir` from 0.2 to 0.02
after spawn. Both constraints use last turn's `pointB` offsets (-300 / +300).

### THE EXTRACTOR DROPPED 11 CALLS — the audit caught it again

My regex only matched `spawn.mapVertex(x, y, "quoted string")`. towers builds
**ten** of its shapes with **template literals** (`` `${-a} ${-a+c} ...` `` with
`a = 900`, `c = 100`), plus three `chooseRandomPowerUp` calls. All were silently
dropped: 91% -> 96% once added.

This is the second consecutive turn where programmatic extraction lost real
calls and only the missing-constant list revealed it. **Rule: after extracting a
map by script, every unexplained missing constant is a dropped call until
proven otherwise.** Template literals are the specific blind spot.

### FLAGGED: the slab's traction transfer

```js
if (m.standingOn === blocks[i]) { m.moverX = block.vx; m.Vx = player.vx - block.vx }
```
`m` tracks `standingOnMap` (a map-poly index) but has **no standingOn-body
reference**, so "am I standing on this block?" cannot be asked. Faking it with
a proximity test would be a different mechanic. Not ported.

### vents' second gate — flag closed

`level_windZone_ex(..., gateMustBeDownIdx)` adds a fourth gate: the zone only
blows while that button is **down**. vents' zone 1 needs
`bu1.isUp && !bu0.isUp`; it now has both conditions.

Maps done: 16 of 72.

---

## Turn 40 — reactor ported (98%); the machinery batch is complete

### reactor (98%, 63/64)

An arena state machine, ported as a controller field with three flags
(`b1` isDoorsLocked, `b2` isFightOver, `b3` isSpawnedBoss — `b2`/`b3` are new
on `LevelField`, added at the END of the struct):

1. every 180 cycles, mobs outside `x[0,3000] / y[-2000,150]` and not
   `isBadTarget` are teleported back to `1500±200, -1500±100`;
2. pressing the button while the player is past `x > 0` closes both doors;
3. **if a block jams either doorway the seal aborts** — the button pops back
   up and the doors reopen (`Query.collides(door, body).length > 1`, which
   `door_blocked()` already implemented);
4. once both doors are closed the wave spawns;
5. retreating to `x < -300` unlocks the doors so the player cannot be trapped
   in the starting room;
6. every 180 cycles after that, if no `isBoss` mob remains, the fight ends and
   three tech power-ups drop.

The one missing constant is `color.map = "#303639"`, a renderer colour.

### The wave selector's probabilities are NESTED, not weighted

```js
if (Math.random() < 0.125)      laserScanBoss x count
else if (Math.random() < 0.25)  timeBoss      x count      // a FRESH random
else if (Math.random() < 0.33)  bounceBoss    x count      // and another
```
Each `else if` rolls a **new** `Math.random()`, so these are not a single
weighted pick over one roll. Collapsing them into cumulative thresholds would
change every branch's real probability. Ported as written, with a comment.

Also: `mobs.mobDeaths < level.levelsCleared && !simulation.isCheating` spawns
**250 starter mobs** instead of the boss wave — a punishment for clearing
levels without killing things. Ported.

### New: `level_door_is_jammed(fieldIdx)`

Exposes the existing `door_blocked()` as the JS's
`Query.collides(door, body).length > 1`. Note `level_door_is_closed` already
existed — I wrote a duplicate and the compiler caught it. **Grep before adding
a predicate, even a small one.**

### Test trap, third occurrence

Setting `button.b1 = false` by hand does nothing: `button_do()` runs every
cycle and restores it. Stand the player on the button. In reactor the button is
at (1400, 0), which also satisfies the `player.position.x > 0` gate — that is
not a coincidence in the level design.

Maps done: 17 of 72. The `Query.region` machinery batch (vents, towers,
reactor) is complete; only `dojo` remains from that group, blocked on its
recursive pathfinder.

---

## Turn 41 — dojo ported (88%); the machinery batch is COMPLETE

### level_pathFind — a reusable hop-count DFS

dojo's boss navigates a 9-waypoint graph. The JS is explicit that it
**minimises HOP COUNT, not path length** ("path length was buggy"), so the
prune is `if (path && curPath.length >= path.length) return`. `isObstructed`
is `Matter.Query.ray(map, ...)`, which is `query_ray_hits_map` here.

Ported as `level_pathFind(pf, goal, start, &firstHop)` over a `PathFinder`
struct (waypoints + best path). Recursion carries `curPath` by value, as the
JS spread `[...curPath]` does.

**`firstHop` is left untouched when no path exists** — the JS returns early and
the caller drifts. A test asserts this, because the alternative (writing a
stale value) is exactly what made my first test pass vacuously.

### BUG FOUND: dojo's exit is assigned twice

```js
level.exit.x = 51500;  level.exit.y = -1875;   // dead
...
level.exit.x = 2560;   level.exit.y = -90;     // live
```
I ported the first pair. The audit's missing-constant list showed `2560` absent
and that is what caught it. **When a map sets `level.exit` more than once, only
the last assignment counts** — grep for every assignment, not the first.

### Three vacuous test passes, caught and fixed

My first pathfinder tests all passed while proving nothing:
- an `if (ok) {...} else { CHECK(!ok, ...) }` shape that passes either way;
- waypoints placed on the **same side** of the wall as the start, so no route
  existed and the "detour" branch never ran;
- `hop` retaining a stale value from the previous call, which the assertions
  then misread as a real result.

Fixed by placing a waypoint that genuinely clears the wall's top edge, and by
asserting the negative case explicitly (wrong-side waypoint -> no path, and
`firstHop` untouched). **A test that passes in both branches of an `if` is not
a test.**

### NOT PORTED (flagged): the boss's inner closure

dojo's boss carries its own mode-switch timer, stab attack, shield spawn and
draw logic inside `level.custom`'s closure. This port has no per-mob custom
`do()` slot, so the mode machine is driven by a controller field with the four
modes, but the timer/attack internals are absent. 6 of the 8 missing constants
live there.

Maps done: 18 of 72. **The Query.region machinery batch (vents, towers,
reactor, dojo) is complete.**

---

## Turn 42 — powerup.js: every gameplay method now at 100%

`addResearchToLevel` 0 -> 100%, `ejectTech` 0 -> 100%, `randomize` 71 -> 100%.
`directSpawn` stays 83% — its one missing constant is `polygonSides = 12`,
render geometry.

**powerup.js's headline 40% is presence over 39 methods, ~15 of which are HTML
draft/card builders** (`techText`, `gunText`, `showDraft`, `buildColumns`,
`constraintText`, `*TechText` x8, `endDraft`, `choose`, `cancelText`,
`ejectGraphic`, `pauseEjectTech`, `researchText`). Fidelity where ported is now
**98-100%**. The gameplay surface is done.

### NAME COLLISION FOUND: two different `powerups_ejectTech`

spawn.c already had a `static bool powerups_ejectTech(void)` used by
`powerUpBoss`'s onHit — but with **different semantics**: it filters on
`isLore`/`isNonRefundable`, while powerup.js's `powerUps.ejectTech` filters on
`isInstant`. They are not the same function and must not be merged.

Renamed the boss-local one to `spawn_stealOneTech`. **Before adding a function
named after a JS method, grep for the name across all of src/ — a `static` in
another translation unit will not collide at link time, so the compiler may not
warn.**

### randomize's three branches

```
smallIndexes > 2 && rnd < 0.66  -> remove 3 smalls, spawn 1 big
bigIndexes   > 0 && rnd < 0.5   -> remove 1 big,    spawn 3 bigs
smallIndexes > 0                -> remove 1 random, spawn 1 small
```
The `options` array is rebuilt for the third branch from the SMALL list
declared at the top of the method (`heal/Casimir`, `research`, `ammo/boost`,
plus `coupling`/`boost`/`Casimir` when the techs are held) — not the
`["tech","tech","tech","gun","gun","field"]` list used by the first two.
Reusing the big list there would be wrong.

### Another vacuous assertion caught

`CHECK(x != before || x == before, ...)` is a tautology. Replaced with the two
reachable outcomes, plus a 60-run loop asserting **both branches actually
occur**. Second consecutive turn finding one of these — when a test's condition
contains `||`, check whether the two sides together cover everything.

### ejectTech's flagged call site is closed

turn 21's `onPickUp` gap (`isTechDamage` ejecting antiscience at low health)
now calls the real `powerups_ejectTech(idx, false)`.

---

## Turn 43 — player.js: jump 100%, shipMode 12 -> 52%; standingOnBody added

### Two of the three "0%" methods were MEASUREMENT ARTIFACTS

- **`doCrouch` / `undoCrouch`** read 0% because their constants
  (`9.1740767`, `30.28592321`) live in `#define HEAD_Y_CROUCH/STAND` at file
  scope, outside the function bodies the audit scans. Both were already
  correct.

  The JS guards the head reposition with `if ((head.y - body.y) < 0)`; the C
  assigns the offset unconditionally. **These are equivalent** — the guard
  fires exactly when the offset would change, so it is an optimisation, not
  behaviour. Verified before concluding, not assumed.

- **`jump`** was a REAL gap. Both missing constants needed `m.standingOn`.

### New: `m.standingOnBody` + `query_rect_body_index`

The jump sensor only probed the map. `query_rect_body_index(cx,cy,w,h)` mirrors
`query_rect_map_index` against `world.bodies`, and `m.standingOnBody` now
carries the JS's `m.standingOn`. That unlocked:

```js
if (m.cycle - m.lastOnGroundCycle < 6)
    applyForce(m.standingOn, ..., { y: m.jumpForce * 0.12 * min(mass, 5) })
setVelocity(player, { y: max(-10, min(m.standingOn.velocity.y, 10)) })
```
Jumping off a block now shoves it down and carries its vertical velocity,
clamped to +/-10.

**It also closed turn 39's towers flag** — the swinging slab's traction
transfer (`m.moverX = block.vx`) needed exactly this reference.

### BUG FOUND: shipMode's hull was synthesised, not transcribed

The C generated a regular 20-gon at `r = 30.35415`. The JS lists **20 explicit
points whose radii range 30.35267..30.35335** — a slightly irregular shape.
Replaced with the real vertices; `MAX_POLY_VERTS` grew 16 -> 20 (+16 KB).

The old test asserted the *synthesised* radius, so it had been locking the bug
in place. Now it asserts vertex 0 exactly, plus that the hull **is** irregular —
which a synthesised polygon could not satisfy.

**Generating geometry from a radius when the source lists points is
fabrication**, even when the shape looks right.

### shipMode's remaining 24 constants

The flight model (`airControl` tank controls, `move`, the history ring) lives in
closures assigned to `m.airControl` / `m.move` inside `shipMode`. The port has
`m.shipThrust/Drag/Torque/RotationDrag` stored but drives them from
`m_air_control`, so the audit does not see them in `m_shipMode`'s body. Worth a
closure-aware measurement before treating those as absent.

---

## Turn 44 — working mass, slink, pet bots; tech pool fidelity 74 -> 79%

### Named ephemera — the turn-13 blocker, closed

`Ephemera` gained a `name[24]` field and `simulation_removeEphemera(name, isAll)`
now exists, matching the JS. Three techs needed it.

### working mass

A mid-air second jump that PRINTS a block beneath you and kicks off it.
`blockJumpPhase` (0 grounded / 1 airborne-with-jump-released / 2 spent) lives in
the ephemera's `i` slot. The block gets `velocity (0.9*vx - horizontal, 10)` and
`force.y += jumpForce * 0.12 * min(standingOn.mass, 5)` — which only works
because turn 43 added `m.standingOnBody`.

NOT PORTED (flagged inline): `tech.isAddBlockMass`'s `expand`, a `setTimeout`
chain scaling the block 1.04x every 20 ms. Wall-clock recursion, not a cycle
loop.

### slink — do not duplicate a function to change one term

`slink` replaces `m.groundControl` with a version **identical to the default
except** `fx = m.Fx * ((m.crouch && input.down) ? 10 : 1)`. Rather than porting
a second copy of the whole function, `m_ground_control` now applies that
multiplier under `tech.isSlink`. Verified line-by-line that the two versions
match everywhere else first (`0.92`, `0.89`, `0.65`, the `+/-2` thresholds).

### cosmogonic myth — genuinely unportable

It calls `window.open(url)` on one of 12 Scratch/CodePen links, then closes the
tab after 5 minutes of wall-clock and spawns six power-ups. Browser-only.

### TWO OF MY OWN ASSERTIONS WERE WRONG

1. **"the printed block is an irregular ellipse"** — false. The JS rebuilds 4
   vertices at `r1*cos(a) / r2*sin(a)` starting from `PI/4`; with `len = 4`
   every angle lands on a 45 deg diagonal where `cos^2 = sin^2`, so **all four
   radii are equal whatever r1 and r2 are**. It is a rotated rectangle of
   varying aspect. Do the trigonometry before asserting a shape property.

2. **"tech_reset removes blockJump"** — false, and correctly so.
   `tech_reset` zeroes every `count` **before** calling the removes, so any
   `if (this.count)` guard is dead there. That is right for a fresh game
   (nothing to clean up); the guard exists for in-game tech loss. Test the real
   path by calling `remove()` with the tech still held.

### Index-matching, again

`t405_working_mass_remove` originally guarded on `techList[405].count`. **The
`t405_` prefix is a POOL ROW NUMBER, not a techList index.** Replaced with
`tech_findByName("working mass")`. This is the third time this project has been
bitten by assuming two orderings match.

---

## Turn 45 — closure-aware tech-pool measurement; 79 -> 83%

### THE CONTAINER RESET. The zip was the only surviving state.

`/home/claude/n-gon-c` was gone at the start of this turn. Restored by
unzipping `/mnt/user-data/outputs/n-gon-c.zip` — which rebuilt clean and
reported the exact 1734/1734 it shipped with. **The per-turn clean-room verify
is what made the tree recoverable.** Keep doing it.

### The 67 "missing" constants, classified

A cross-file closure and a hand-check turned 67 into a much smaller real
number:

| cause | count | verdict |
|---|---|---|
| effect delegates into player.c etc. (`slink`, 7 alone) | 7 | **TOOL BUG** — fixed |
| `cosmogonic myth` — `window.open` + 5-min wall clock | 7 | unportable |
| `aperture` — hex iris draw geometry (`0.8660254` = cos 30) | 7 | renderer |
| `descriptionFunction` HTML, HSL colours, CSS filters | ~20 | text/renderer |
| genuinely missing gameplay | 2 techs | **ported this turn** |

`tech_pool_audit.py` now unions `c_all_funcs` across player.c, bullet.c,
powerup.c, level.c, mob.c, spawn.c and simulation.c before walking the
closure — a tech effect that hands off to `m_ground_control` is no longer
reported as absent. That alone was 79 -> 81%.

The classification is printed by the tool itself, with an explicit
**"do NOT treat 83% as 17% of gameplay missing"** warning, so the next reader
does not have to redo the hand-check to know what the residue is.

### Ported: the two real gaps the classification surfaced

- **`martingale`** — a doubling stake. `1 + damage` multiplier; on loss it
  un-multiplies, and on a coin flip **doubles the stake and re-gives itself**,
  so the next loss is worth twice as much. Needed a per-row `damage` field.
- **`Monte Carlo method`** — dumps every held tech, then scatters
  `removeTotal + 1` tech power-ups within +/-30 of the player.

### TechDef gained a field safely

`isHealTech` had a comment saying it MUST stay last because the pool table uses
positional initialisers. That is true only for the positionally-initialised
members — the table stops before any trailing field. `damage` was added after
`isHealTech` with a comment recording exactly why that is safe, so the next
person does not have to re-derive it.

---

## Turn 46 — testChamber ported (99%); level.js 57 -> 58%

### testChamber

Three portal pairs, two lasers, two buttons, a door, and a **block-catcher**
mechanic: every 60 cycles, any block resting on either of two catcher slabs
under the vertical portals is deleted. The JS comment is candid —
"so much work to catch blocks caught at the bottom of the vertical portal".

Implemented as a controller field holding the two catcher **map indices**
(captured as `world.nMap - 1` right after each `map_rect`), the two button
indices and the door index.

Only one constant remains: `color.map = "#444"`, a renderer colour.

### THE EXTRACTOR DROPPED CALLS AGAIN — third consecutive map

Two real drops, both caught by the audit's missing list, not by review:

1. `spawn.secondaryBossChance(1925, -1250)` — no pattern matched it.
2. The **power-up position list is FOUR entries, shuffled, of which TWO are
   used**:
   ```js
   const powerUpPos = [ ...4 positions... ]
   powerUpPos.sort(() => Math.random() - 0.5)
   powerUps.chooseRandomPowerUp(powerUpPos[0].x, powerUpPos[0].y)
   powerUps.chooseRandomPowerUp(powerUpPos[1].x, powerUpPos[1].y)
   ```
   I had hardcoded the first two, which would always pick the same spots. Now
   a real Fisher-Yates over all four, with a test asserting slot 0 is hit
   roughly a third of the time rather than always.

**`sort(() => Math.random() - 0.5)` is a shuffle.** If a map builds an array
and sorts it with a random comparator, the subsequent indexed reads are NOT
fixed positions.

### FLAGGED: the laser gate

`customTopLayer` only calls `hazard.query()` when `!button.isUp`, so the two
lasers are button-gated. `level_laser` has no per-field enable in this port, so
the lasers are always live. Flagged at the site.

Maps done: 19 of 72.

---

## Turn 47 — bullet.js fidelity 74 -> 77%; three real defects

### The 74% was NOT the tech-pool blind spot

`project_audit.py` already unions functions project-wide and closes at depth 2
(`PROJECT_FUNCS`, "closures may cross files"). The cross-file fix that moved the
tech pool does not apply here — bullet.js's low methods were **real**.

### BUG: both special fire modes had invented conditions

| | JS gate | C had |
|---|---|---|
| `fireNotMove` | `speed < 2.5 && onGround && \|yOff - yOffGoal\| < 1` | `(onGround \|\| \|velocity\| < 1)` |
| `fireAlwaysFire` | `speed < 0.5 && onGround && \|yOff - yOffGoal\| < 1`, **no outOfAmmo branch** | no speed/ground/stance gate at all, plus an outOfAmmo call |

`fireNotMove` let you fire mid-crouch and while airborne-but-slow;
`fireAlwaysFire` fired unconditionally. Both now 100%.

The `|yOff - yOffGoal| < 1` term is the interesting one: it means **you cannot
fire while the crouch animation is still moving**, only once the stance has
settled. Easy to drop as noise; it is a real gate.

### BUG: giveGuns' ammoPacks default was lost

The JS signature is `giveGuns(gun = "random", ammoPacks = 22)`. C has no default
parameters, and three call sites passed `0` — so training levels and
`switchWorlds` handed out guns with **zero ammo**. `ammoPacks <= 0` now means 22.

`tech.isOneGun`'s `b.resetAllGuns()` was also a comment stub despite both
`tech.isOneGun` and `b_resetAllGuns` existing. Wired.

### A test that had been passing for the WRONG reason

`switchWorlds wiped all bullets` passed only because the re-granted guns got
zero ammo, so `b_respawnBots()` could never produce a bot. With the real default
a bot legitimately reappears. Re-baselined to assert **no player-fired bullets
survive**, which is what the wipe is actually for — bots are respawned by design
immediately afterwards.

**A green test can encode a bug. When a fix makes one fail, check whether the
test was asserting the defect.**

---

## Turn 48 — outOfAmmo + missileBot; bullet.js 77 -> 78%

### Two of the five targets were MEASUREMENT ARTIFACTS

Checked before touching either:

- **`AoEStunEffect` (25%)** — its three "missing" constants are the default
  parameter `cycles = 120 + 60 * Math.random()`. **Every JS call site passes
  cycles explicitly**, and so does every C call site, with matching values.
  Fully faithful.
- **`targetedBlock` (40%)** — same shape: `speed = 50 - min(20, mass*2)` and
  `range = 1600` are defaults that no caller uses. The one real caller passes
  `50 - min(25, mass*3)`, which the C matches exactly.

**A default parameter that no caller relies on is unreachable code.** The audit
cannot know that; it counts the constant either way. Check the call sites before
"fixing" a low score.

While verifying targetedBlock I also confirmed soundBot's waves DO reach the
`isPhononBlock` block-throw — `bot_waves_do` is the shared pool and already
carries it.

### BUG: outOfAmmo's health trade was a stub

`tech.isAmmoFromHealth` trades **0.02 max health** (or `0.02 * 2` max energy)
for **4 ammo power-ups** scattered within +/-25. The C had a comment saying it
"needs powerUps.spawn — powerup.c", but that has been available for many turns.
Now 100%.

### BUG: missileBot used bot_spawn's generic defaults

The JS builds it as `Bodies.rectangle(28, 11)` with its own material values.
The C took `bot_spawn`'s defaults for all of them:

| | JS | C had |
|---|---|---|
| frictionAir | 0.04 | 0.05 |
| restitution | 0.7 | `0.6 * (1 + 0.5*rnd)` |
| follow accel | 0.006 | `(isKeep ? 0.005 : 0.001) * (1 + 0.5*rnd)` |
| range | `70 + 3*totalBots` | `60*(1+0.3rnd) + 3*totalBots + !isKeep*100` |
| lookFrequency | `26 + ceil(6*rnd)` | `27 + floor(7*rnd)` |
| delay | 60 | `140 * b.fireCDscale` |

**`bot_spawn` is a convenience, not the spec.** Any bot whose JS body sets its
own material values must override them afterwards — check each one.

Also ported: `tech.missileCount` fires a **spread**, each missile pushed
sideways by `push * (i - (count-1)/2)` with
`push = perp(dir) * 0.015 * 0.85^count / sqrt(count)`. The C fired exactly one.
42% -> 89%.

---

## Turn 49 — the bot default-inheritance audit: 3 more defects

Diffed all 11 bot constructors' explicit JS options against `bot_spawn`'s
generic defaults. Three silently wrong:

| bot | field | JS | C had |
|---|---|---|---|
| dynamoBot | restitution | **0** | `0.6 * (1 + 0.5*rnd)` |
| dynamoBot | minDmgSpeed | **0** | 2 |
| orbitBot | frictionAir | **1** | 0.05 |
| orbitBot | restitution | **0** | `0.6 * (1 + 0.5*rnd)` |
| plasmaBot | lookFrequency | **flat 25** | `25 + floor(7*rnd)` |
| plasmaBot | acceleration | **0.009** | `(isKeep ? .005 : .001) * rnd` |

orbitBot's `frictionAir: 1` is the most consequential — it is a **sensor that
must not drift**, and 0.05 let it coast. plasmaBot's flat `lookFrequency` was
being jittered by a `+ floor(7*rnd())` that exists in several *other* bots and
was pattern-matched onto this one.

**Verified as CORRECT (no change):** nailBot, foamBot, soundBot genuinely take
`bot_spawn`'s defaults — their JS sets the same values. laserBot and boomBot
already override everything they need. Recording this so the audit is not
repeated.

### Method

```
for each bot: regex its JS body for friction/frictionAir/restitution/dmg/
              minDmgSpeed/lookFrequency/delay/range/acceleration/endCycle
              -> diff against bot_spawn's defaults
              -> anything that DIFFERS must be overridden in the C constructor
```

A false-positive note: normalising whitespace made `!isKeep` vs `(!isKeep)`
look like a mismatch on three bots' `range`. Compare expressions after
stripping parens, or read them.

### The general rule, now three turns old

**A shared constructor is a convenience, not the spec.** `bot_spawn`,
`fire_attributes` and `Body.create` all supply defaults that individual JS
call sites override. Every override must be transcribed; inheriting silently
produces gameplay that is wrong in a way no test notices.

---

## Turn 50 — the mob default-inheritance audit: 21 fields across 11 mobs

Same method as turn 49's bot audit, four times the surface. `mobs.spawn` gives
every mob `frictionAir 0.005`, `restitution 0.5`, `delay 60`, `density 0.001`,
`accelMag 0.001 * accelScale`. **93 of ~140 mob constructors override at least
one of those**, and 11 of the C's were silently inheriting instead:

| mob | fields fixed |
|---|---|
| bomb | frictionAir 0, restitution 1 |
| finalBoss | restitution 0 |
| hopsploder | frictionAir .01, restitution 0, accelMag .05, density .002 |
| hydraBoss2 | frictionAir 0.004 |
| roundwormBoss / roundwormBoss4 | delay `50 + floor(20*rnd)` |
| slasher5 | frictionAir 0.04 (parent slasher4's is 0.02) |
| snakeBody / tendrilBody | accelMag `0.0007 * accelScale` |
| sneakyStriker | delay 40 (overrides striker's) |
| spiderBoss2/3/4, wire* | verified CORRECT — set via shared builders |
| tendrilBoss3 | frictionAir 0.004 |
| trainBoss2 | delay 150 |

### Derived mobs must override AFTER the parent call

`slasher5` calls `spawn_slasher4` then adjusts; `sneakyStriker` calls
`spawn_striker`. Inserting the override before the parent call does nothing —
the parent overwrites it. Both needed the assignment placed after.

### A LATENT FLAKY TEST, exposed not caused

Patching the mobs shifted the RNG stream and `it spawns above the player`
started failing at -497. It was **already wrong**:

- `tech_meteor_fireBlock` asks for `m.position.y - 500 - 500*rnd()`;
- `spawn.bodyRect` places a rect by its **top-left corner**
  (`Bodies.rectangle(x + w/2, y + h/2, ...)` in both JS and C — faithful);
- so the body's CENTRE lands up to `h/2 = 35` lower, giving a reachable range
  of `[-1000, -465]`, not `< -500`.

The assertion held only because of where the RNG happened to sit. Verified
against the shipped zip (stable -518, passing) before concluding my change was
the trigger rather than the cause.

**When an unrelated change breaks a boundary assertion, check whether the
boundary was ever right.**

---

## Turn 51 — the gun audit: 8 wrong ammoPack values

`b.guns[]` is a 12-entry table. Seven `ammoPack` values were wrong and the
laser's was finite when it should be Infinity:

| gun | JS | C had |
|---|---|---|
| wave | 60 | 115 |
| missiles | 2.3 | 2.7 |
| spores | 1.22 | 2.4 |
| drones | 7.8 | 9 |
| foam | 12.6 | **6.6** |
| harpoon | 0.77 | 2 |
| mine | 0.77 | 2.9 |
| laser | **Infinity** | 6 |

`ammoPack` is the multiplier `giveGuns` applies per ammo pack, so every one of
these scaled the player's ammo economy wrongly — foam by ~2x too little,
harpoon and mine by ~3x too much. The laser is an energy weapon: a finite
ammoPack means it could run dry, which it must never do.

Correct already: nail gun 27, shotgun 1.6, super balls 4.05, grenades 3.2.

### fireAttributes was clean

`fireAttributes(dir, rotate)` gives `friction 0.5, frictionAir 0, dmg 0,
minDmgSpeed 10` and the C's `fire_attributes` matches exactly. The scan flagged
`setGrenadeMode` for five fields, but that method defines **five grenade
variants** (default / RPG / vacuum / RPG-vacuum / neutron) and the values belong
to individual variant bodies — all four C variants set their own, and the
dispatch including `grenade_rpg_vacuum` is complete. Attribution noise, not a
defect. Checked each before concluding.

### The shared-constructor audit family is now COMPLETE

| turn | family | candidates | real defects |
|---|---|---|---|
| 48 | missileBot alone | 1 | 6 fields |
| 49 | the other 10 bots | 10 | 6 fields / 3 bots |
| 50 | ~140 mob constructors | 93 overriding | 21 fields / 11 mobs |
| 51 | 12 guns | 12 | 8 values |

**41 wrong values in total, none of which moved a single percentage point** —
material values and table scalars are invisible to a constant-presence audit.
No further shared-constructor families remain; the technique is exhausted.

---

## Turn 52 — setFireCD, muzzleFlash, delayDrones, superBall; bullet.js 78 -> 79%

### Four real gaps, one artifact

- **`setFireCD`** was missing `if (m.fieldMode === 6) fireCDscale *= 0.8` —
  time dilation makes you fire faster, and the C had it as a "ports when fields
  are ported" comment long after fields landed. Now wired.
- **`muzzleFlash`** ignored its `radius = 30` default; C callers passing 0 got a
  zero-radius flash.
- **`delayDrones`** had both tech branches stubbed. `isDroneRadioactive` swaps
  the drone type; `isDroneGrab` upgrades the first `deliveryCount` drones —
  `Body.scale(2.25)` plus `3000 * droneCycleReduction * bulletsLastLonger`
  extra cycles. Needed two new `Bullet` fields (`isImproved`, `scale`), added
  at the struct END.
- **`superBall`** dropped the `* 1.33` on its density:
  `(0.0007 + 0.0007*isSlime + 0.0007*isBulletTeleport) * 1.33`. The JS comment
  says "33% more density and damage" — bullet damage scales with mass, so this
  was a flat 33% damage loss on every super ball.

**`superBall`'s other 15 "missing" constants are closure attribution** — its
variants (`collidePlayer`, `slime`, `teleport`, `beforeDmg`) are separate static
functions the audit cannot reach from `b_superBall`. The stun, foam spawn,
explosion and bounce boost are all present; verified by reading each before
concluding.

### NOT PORTED (flagged)

`tech.isGrabFireRate && m.ledgeCoyote !== 0` -> `*= 0.25`. This port has no
ledge-grab state at all (`m.ledgeCoyote` does not exist), so the condition can
never be evaluated. Flagged at the site rather than approximated.

---

## Turn 53 — mob.js: five real gaps; spawn 86 -> 89%

### Ported

- **`statusStun`** damped angular velocity only inside its `speed > 3` guard.
  The JS calls `setAngularVelocity(who.angularVelocity * 0.8)` **outside** it —
  a slow-moving mob still loses its spin.
- **`isMobFullHealthCloak`** — a `isDropPowerUp` mob at exactly `health === 1`
  takes **2.11x** damage. Absent entirely.
- **`isFarAwayDmg`** — `dmg *= 1 + sqrt(clamp(dist, 500, 3000)) * 0.0067`,
  rewarding long shots. Absent.
- **`isExplodeMob`** / **`nailsDeathMob`** on death — an explosion of
  `min(700, sqrt(mass+6) * (30+60*rnd))`, and `targetedNail` at
  `39 + 6*rnd` speed.
- **`tech.mineralDamage *= 1.08`** per power-up-dropping kill — it compounds,
  so missing it flattened a whole scaling tech.
- **`isRadioactive` death spread** — sum the dying mob's DoT stacks and pass
  them to the **nearest live unshielded mob within 500**, for
  `isLongRadiation ? 715392000 : 180` cycles. `tech.isLongRadiation` was being
  set and cleared but never read anywhere in mob.c.

### Verified as already present

`statusStun`'s per-tick `effect()` (memory scrambling, `velocity * 0.6`,
`mass * 0.0004` extra gravity) is fully ported in `status_effect_tick`. Its
"missing" constants are closure attribution — the tick is a separate function
the audit cannot reach from `mobs_statusStun`.

### THREE OF MY OWN ASSERTIONS WERE TOO WEAK OR WRONG

1. Two tests compared damage values that both rounded to `0.0000` at `%.4f` —
   they passed while measuring nothing. Raised the base damage and widened the
   printf precision until the numbers were visible.
2. The clamp test used 2500 vs 9000 and expected them to match. **2500 is
   BELOW the 3000 clamp**, so a larger result at 9000 was correct behaviour.
   Fixed to 4000 vs 9000, which both exceed it.

**If a test's printed values are all zeros or all identical, it is not testing
what you think.** Print with enough precision to see the number move before
trusting a pass.

---

## Turn 54 — spawn.js 69 -> 72%; a fabricated debris and a missing level-13 switch

**level.js was NOT in uploads this turn** (later uploads had replaced it), so
`unchartedCave` could not be ported. Did the next item on the list instead —
spawn.js, which was present.

### BUG: spawn_debris was fabricated

```
JS:  scatter `number` items along a WIDTH; 15% chance each is a POWER-UP,
     otherwise a bodyRect of size (18 + rnd*25) * (0.6 + rnd) per axis
C:   a POLAR scatter around a radius, size 10 + 30*rnd, no power-up branch
```

Nothing about it was right except the loop. 40+ call sites across level.js were
already passing `(x, y, width, number)` in JS order, so only the stale
declaration needed changing — the invented body was the whole defect.

### BUG: the `levelsCleared > 13` switch was missing from FOUR pickers

At level 14 n-gon abandons the ordered tier progression and draws from the flat
`fullPickList` / `randomBossList` instead. **None of the four C pickers had the
branch:**

- `setSpawnList` — the level's ambient mob pool
- `randomizeSpawnList` — subway's re-roll
- `randomMobByLevelsCleared`
- `randomLevelBoss`

So a level-30 run was still spawning level-13 content. `randomBossList` (30 live
entries; ~30 more are commented out in the JS and must NOT be ported) did not
exist in the C at all.

`randomLevelBoss` was also missing its easy-mode branch:
`if (difficultyMode > 1 || levelsCleared > 1) ... else spawnBossPowerUp(x, y)` —
the first easy level gives a boss POWER-UP, not a boss.

### Note for future map turns

`spawn.debris`'s third argument is a **width**, not a radius, and its fourth is
a **count**, not a chance. Any map ported before this turn that reasoned about
debris placement from the C signature was reasoning from a fabrication.

---

## Turn 55 — unchartedCave (100%); MAX_MAP_POLYS was silently truncating maps

### CAPACITY BUG: 104 of unchartedCave's 362 map rects were being DROPPED

`MAX_MAP_POLYS` was **256**. `map_rect` simply `return -1`'d past that — no
error, no warning. unchartedCave builds 362 rects, so a quarter of the level's
terrain never existed. A survey of every map found **`dungeon` needs 3082**.

Raised to **3200** (~1 MB, which matters on the 3DS target but far less than a
map with holes in it), and the overflow path now prints a one-shot
`MAP POLY OVERFLOW ... terrain is being DROPPED` to stderr. **Silent truncation
in a fixed-size pool is the worst failure mode this project has: it produces a
playable-looking level that is quietly wrong.** Worth auditing the other caps
(`MAX_BODIES`, `MAX_MOBS`, `MAX_POWERUPS`, `MAX_EPHEMERA`) the same way.

### unchartedCave — 100% (421/422)

360 map rects, 10 blocks, 21 mobs, no machinery. The single missing constant is
`document.body.style.backgroundColor`.

### The extractor now REPORTS what it did not match

After three consecutive maps with silently dropped calls, the extraction script
collects every line it neither matched nor explicitly skipped and prints them:

```
emitted 393 lines
UNMATCHED (each is a dropped call until proven otherwise): 0
```

Zero unmatched, and the audit then came back 100% — the two agreeing is the
signal that the extraction was complete. **Use this shape for every future map.**

It did surface a different mistake: the extractor had already emitted
`randomGroup` and `secondaryBossChance`, and appending them by hand duplicated
`secondaryBossChance`. Check the emitted body before adding anything manually.

### Another wrong assertion of mine

`CHECK(mobCount >= 21)` — but all 21 `randomMob` calls roll `spawnChance`, so a
realised count below 21 is correct. The assertion was asserting a bug.

Maps done: 20 of 72.

---

## Turn 56 — the capacity audit: MAX_MOBS was too small; every pool is now loud

### All six pools overflowed SILENTLY

`world.nBodies >= MAX_BODIES` -> `return 0`. `mobCount >= MAX_MOBS` ->
`return NULL`. Same for powerUps, ephemera, levelFields, bullets. Every one
dropped content with no signal — the exact failure mode that hid the map-poly
truncation for 54 turns.

Added `POOL_OVERFLOW_WARN(pool, cap)` in physics.h and wired it into all six
sites. It fires once per pool per run:

```
[pool] mobs OVERFLOW at cap 256 — content is being DROPPED
```

**It immediately found a real bug**: `level.satellite` at difficulty 5 exceeds
256 mobs on its own. `MAX_MOBS` raised 256 -> 512 (~700 KB).

### Measured peaks across all 20 ported maps (test [178])

| pool | peak | cap | worst map |
|---|---|---|---|
| map polys | 362 | 3200 | unchartedCave |
| bodies | 85 | 700 | shipwreck |
| mobs | 51 | 512 | crossfire |
| power-ups | 15 | 128 | |
| level fields | 19 | 64 | corridor |
| constraints | 2 | 256 | |
| ephemera | 2 | 48 | |

Plus forward guards asserting the caps survive **dungeon**, which is 19,156
lines and builds **3048 map rects + 208 blocks** — measured by brace-matching
its real declaration, after an earlier attempt mis-parsed and gave nonsense
(6902 blocks for a map with zero `bodyRect` calls).

### STATIC COUNTING OF MAP RESOURCES DOES NOT WORK

Two separate attempts to bound pools by grepping the JS gave wrong answers:
substring matches inside `level.custom` closures, and a brace matcher that
swallowed half the file. **Measure by loading the map and reading the counters**
— that is what test [178] does, and it is the only number to trust.

### KNOWN, NOT FIXED

One `ephemera OVERFLOW` still fires during the suite. The pool is fine (2/48 at
peak per [178]); dozens of earlier tests install interval ephemera that are
never ticked, so they stay `alive` and accumulate — `simulation_run_ephemera`
only splices out DEAD ones, which is correct and matches the JS. This is
**test-suite hygiene, not a port defect**. Left visible rather than silenced.

---

## Turn 57 — ruins ported (100%, 694/694); the self-checking extractor proved itself

930 map rects, 38 blocks, 42 pulsars, four movers, four hazard pools, two
bosses. `customTopLayer` is empty and the `.query()`/`.push()` calls are driven
by `level_run_fields()`, so there is no machinery to build.

### The unmatched report caught THREE classes of drop in one map

The extractor ran three times, each time reporting what it could not match:

| pass | unmatched | cause |
|---|---|---|
| 1 | 35 | trailing `//` comments, and **single-quoted** `'heal'` power-up names |
| 2 | 19 | more named `level.hazard`/`level.mover` bindings, two bosses |
| 3 | 2 | the `damageReduction` loop and `addResearchToLevel` — done by hand |

Without the report, all 35 would have vanished silently and the map would have
measured ~95% with no indication anything was missing. **Strip trailing comments
BEFORE matching, and accept both quote styles.**

The final 2 unmatched plus a 100% audit is the pair of signals that says the
extraction was complete.

### VxGoal is assigned AFTER construction in the JS

```js
mover1 = level.mover(4000, -1125, 975, 25);
mover1.VxGoal = 12;
mover1.push();
```
`level_mover` takes VxGoal as a parameter, so the extractor collects every
`<name>.VxGoal = <n>` first and folds it into the constructor call. Dropping
those lines as "assignments" would have left all four movers stationary.

### ruins armours its mobs

```js
for (i = 0; i < mob.length; i++) if (!mob[i].isBoss) mob[i].damageReduction = 0.13
```
Runs after all spawns. 53 mobs armoured, 2 bosses spared — asserted in the test.

Maps done: 21 of 72. Project logic-constant fidelity 85% -> 87%.

---

## Turn 58 — commandeer ported (96%); level.js 59 -> 60%

Three button/door pairs, an elevator, two portal pairs, five boosts, two
hazards, and a waterfall column. `arena` was inventoried and DECLINED: 114
assignments and 44 branches make it a state machine, not transcription.
`LaunchSite` is 424 lines of which 155 are ctx — deferred as low value.

### THE CLOSURES SIT IN THE MIDDLE OF THE CONSTRUCTION

`level.custom` starts at **line 38 of 602**, and the geometry continues AFTER
both closures close. Cutting the body at the first `level.custom` (as previous
turns did) yielded **2 emitted lines out of 146**.

Fix: brace-match each closure and BLANK IT OUT, leaving construction code from
both sides intact:

```python
def blank_closure(text, key):
    k = text.find(key); s = text.index('{', text.index('=>', k))
    ... brace-match to e ...
    return text[:k] + text[e+1:]
build = blank_closure(blank_closure(body, 'level.customTopLayer'), 'level.custom')
```

84 mapRects recovered. **Never assume `level.custom` is the tail of a map.**

### A COMMENTED-OUT THRESHOLD nearly became a real one

The audit flagged `960.2` as missing. It appears in:
```js
// if (player.position.x > 15900 && ... && player.position.y > -960.2) {   <- DEAD
   if (player.position.x > 15900 && ... && player.position.y > -1360.2) {  <- LIVE
```
The live waterfall gate is **-1360.2**, which is what was ported. Checking which
of two near-identical thresholds is commented out took one grep and would have
been a real behaviour bug to get backwards.

The other 12 missing constants are inside `spawn_mapVertex` path STRINGS
(present, tokenised differently) and one CSS colour.

### LevelField gained `f5`

commandeer needs three door + three button indices in one controller. Added
after `b2/b3`, past the positionally-initialised members.

Maps done: 22 of 72.

---

## Turn 59 — archipelago ported (98%); a real water/buoyancy system

### The scorer was rewritten to measure BRANCHING, not closures

Every map has `level.custom`, so counting `=> {` scored them all alike. The
scorer now uses `(let|var|const) declarations + if-count` as the state proxy,
with geometry count as the payoff. That surfaced `archipelago`: 422 lines, 153
map rects, state 25 — the best geometry-to-state ratio available.

It also correctly ranked `arena` (114 assignments, 44 branches) as a state
machine to decline.

### archipelago's water is REAL PHYSICS, not decoration

Three `water(x, y, w, h)` regions. Inside one:

```
if (velocity.y > 5)  force.y -= 0.95 * mass * g          // arrest a fast fall
slowY = vy > 0 ? max(0.8,  1 - 0.002*vy*vy)              // sinking
              : max(0.98, 1 - 0.001*|vy|)                // rising
velocity = (max(0.95, 1 - 0.036*|vx|) * vx, slowY * vy)
force.y -= (input.up ? 2 : 0.5) * mass * g               // swim / float
force.x += (left ? -1 : 1) * mass * 0.0016
```

Power-ups float with a depth-scaled term:
`buoyancy = 1 - 0.2 * clamp(min.y - pos.y + size, 0, diameter) / diameter`,
then `force.y -= buoyancy * 1.24 * mass * g` and `vy *= 0.97`.

Implemented as a `level_water` field on the existing `matter_bounds_overlaps`
primitive. Tests assert the 4x swim ratio (2.0 vs 0.5), the 0.8 sink damping,
the 0.97 power-up damping, and that none of it applies out of the water.

### Perlin noise is DECORATION — verified before skipping

`archipelago` defines a full Perlin generator (permutation table, fade, lerp,
grad). Every call site is a wave-surface `ctx.lineTo`. The physics never reads
it. All 6 remaining missing constants belong to it or the radial gradient.

**A big algorithm in a map body is not automatically gameplay.** Grep its call
sites before deciding the map is out of reach.

Maps done: 23 of 72. level.js 60 -> 61%; real conversion 73 -> 74%.

---

## Turn 60 — map ported (98%); house declined for raw Matter composites

### map — commandeer's sibling, with REAL differences

Same three button/door pairs, elevator, five boosts, two portal pairs. It would
have been easy to copy commandeer wholesale; three things actually differ:

- an **extra `slime` hazard** at (15900, -960, 400, 6000)
- exit y is **-84**, not -30
- the waterfall pushes the player down by **10**, not 2

All three are asserted in the tests, including the exit-y comparison naming
commandeer explicitly so a future copy-paste gets caught.

Its boss line is `spawn[[9 names][floor(rnd*5)]]` — only the FIRST FIVE are
reachable, the same dead-entry shape as fortress.

The 7 missing constants: four inside emitted `mapVertex` path strings, two CSS
colours, and `960.2` — the **commented-out** waterfall threshold again (live is
-1360.2). Second map in a row with that decoy.

### house DECLINED — raw Matter composites

`house` builds its rotor assembly from **16 `Matter.Bodies.rectangle` calls**,
3 `Body.create` composites, 4 `Composite.add` and a constraint. The extractor
reported 108 unmatched lines, which is exactly what that report is for. This
port has no composite-body constructor, so porting it would mean inventing one
or faking the assembly. Deferred with `arena`.

Its **latching button** is worth recording for when it is done:
`hasAlreadyBeenActivated` — once the button is pressed, all eight doors open
and STAY open; releasing never re-closes them. A one-way latch, unlike every
other button/door pair ported so far.

Maps done: 24 of 72. level.js 61 -> 62%; project fidelity 87 -> 88%.

---

## Turn 61 — gravitron ported (92%): a world that flips about y = 0

Six buttons, three anti-gravity columns, and a full level inversion.

### The flip

```
level.enter.y / level.exit.y negate
map = []            (torn down and rebuilt by buildMapOutline + buildNormalMap)
buttons = []        (rebuilt too)
every body / mob / powerUp / the player: y = -y
buttons disabled for 60 cycles while it animates
```
`level.isFlipped` toggles; `level.isFlipping` gates re-entry. Both are new
`Level` flags, as is `simulation.isInvertedVertical`.

The three anti-gravity columns (`x` in -3505..-3075, 0..425, or > 3575) push
bodies and power-ups AWAY from y = 0 at `1.04 * g * mass` — so the level is
playable upside down.

### THE GEOMETRY WAS NOT WHERE I LOOKED

`gravitron` has two map-builder functions AND top-level construction. I
extracted only the builders and measured **62%** with 40 missing constants.
The blocks and all 19 `randomMob` calls live at TOP LEVEL, outside both.
Adding them: 62% -> 92%.

**A map with named builder functions still has construction outside them.**
Blank the builders and the closures, then extract what remains — three
separate passes, not one.

### NOT PORTED (flagged)

`mobs.maxMobBody = 25` — the cap on how many bodies a mob may absorb. This port
has no such counter, so assigning it would set a value nothing reads.

### Two test bugs of mine

- `level_button` stores `size.x = width - 2`, so the six buttons are **124**
  wide, not the 126 passed in. My finder matched nothing and reported "0
  buttons placed" on a correct port.
- Clearing `b1` by hand to press a button does nothing — `button_do()` restores
  it every cycle. Stand the player on it. **Fourth occurrence of this trap.**

Maps done: 25 of 72. Real conversion 74 -> 75%.

---

## Turn 62 — run ported (94%): a scripted escape with a rotating climb course

Mobs are **unkillable** (`damageReduction = 0` forced every frame) and damped
to 0.97 velocity. Past x 8000 a climbing course begins; every 120 cycles its
five platforms are swept and the next group of five built, cycling 0 -> 1 -> 2
-> 0. `climbTime` and `endTime` latch at x 8000 / 9000.

`Poly` gained `isRemove` — the JS marks each climbing platform and sweeps only
those, leaving the 53 base rects untouched. A test asserts exactly that.

### THE MAP IS BUILT INSIDE level.custom

`run`'s entire construction sits in `if (!initialSpawn) { ... }` **inside the
custom closure** — it builds on the first frame, not at load. Blanking the
closure (the turn-58 technique) therefore removed the whole map. Had to extract
that block specifically.

**Three different maps, three different places the geometry hides**: after the
closures (commandeer), at top level outside named builders (gravitron), and
inside the closure itself (run). There is no single rule; count
`spawn.mapRect` in the JS body and don't stop until the emitted count matches.

### That count check caught three more drops

68 mapRect in the body, 15 in the climb groups -> 53 expected, 52 emitted. The
missing three: both `level.enter/exit` bumps (swallowed by the SKIP list, which
matches `level.exit` as a prefix) and one ordinary rect. `spawnRandomPowerUp`
was also absent from the patterns — 2 more, caught by the audit at 92%.

**A SKIP prefix list will silently eat real calls that begin with a skipped
token.** `level.exit.x = ...` and `spawn.mapRect(level.exit.x, ...)` both start
with the same string.

### NOT PORTED (flagged)

Six `setTimeout` inGameConsole lines ("You cannot kill them.", "Run.", "GET OUT
OF HERE.") — wall-clock narration, no gameplay effect. They are the only 5
constants still missing.

Maps done: 26 of 72.

---

## Turn 63 — LaunchSite ported (99%); the scorer now ranks by BLOCKERS

### Scoring change

The rescan ranks by `Matter.Bodies.* + Composite.add + Body.create +
Constraint.create` FIRST, then state, then geometry. That is the real gate —
`house` was declined for composites, not for complexity. Twelve maps score
0 blockers; `LaunchSite` had the best geometry-per-state among them.

### LaunchSite

A toggle arms a launch column: once pulled, standing in the shaft
(x 11500..11950, y 800..2700) cancels gravity and adds `0.012 * 4` of lift
unless the player holds DOWN. `leverTimer` eases from 0 to 1 at 0.0125/frame
and stops. All asserted, including that the shaft is inert before the pull.

### THE COUNT CHECK IS NOW EXPLICIT IN THE EXTRACTOR

```
mapRect   66/66 OK
mapVertex  2/2  OK
```

The extractor counts `spawn.mapRect` / `spawn.mapVertex` in the JS body and
compares against what it emitted. That passed first try here — but the AUDIT
still found 90%, because `spawn.randomGroup` (5 calls) and four
`spawn.randomSmallMob` calls were missing from the patterns entirely.

**Counting the shapes you know about cannot catch a shape you forgot.** The
count check and the audit are complementary: the first catches partial
extraction of a known call, the second catches an entire unknown call type.
90% -> 95% -> 99% across two rounds of that.

The `randomSmallMob` misses were all lines with NO trailing semicolon. Every
call-shape regex needs `\;?$`, not `;$`.

### Two test bugs of mine

- `level_toggle_is_on()` reads `f1`, not `b1`. Setting `b1` armed nothing and
  five assertions failed against a correct port.
- Both lift forces are negative (upward), so the shove is `held - full`, not
  `full - held`. The printed `-0.048` was the right magnitude with my sign
  backwards.

Maps done: 27 of 72.

---

## Turn 64 — factory ported (99%); initial DECLINED for localStorage

### initial declined — a NEW blocker class

`initial` (the tutorial) has **9 `localSettings` references** — browser
localStorage, read across sessions to decide how many power-ups to grant and
what console text to show. This port has no persistence layer at all.

Add `localSettings` / `build.isExperimentRun` to the blocker scan alongside
`Matter.Bodies.*` and `Composite.add`. Zero *Matter* blockers does not mean
portable.

`tunnel` was also passed over: 121 ctx calls and a `drawFlame` system, so most
of its 473 lines are rendering.

### factory — an assembly line

A block is extruded onto a conveyor every 90 cycles (free-running) or on a
160-cycle stop-go beat. Three lasers pulse off at phase 80, on at phase 0, and
**a block crossing a live laser is destroyed and replaced by a mob** picked from
a 20-name weighted list, flung at `(8+5rnd, -(14+10rnd))`. Two buttons swap the
upper movers' direction; a third button and 12 movers complete it.

### A LOOP VARIABLE IN THE EXTRACTED GEOMETRY

Two `spawn.mapRect(lasers[i].min.x - 55, ...)` calls sit inside
`for (let i = 0; i < lasers.length; i++)`. The extractor emitted them verbatim,
producing `map_rect(lasers[i].min.x ...)` in C — a compile error, which is the
good outcome. Rewritten as a real loop over the three laser field indices.

**The count check said 42/42 mapRect OK and it was still wrong** — the calls
were emitted, just not evaluable. Count checks verify quantity, not that the
arguments are constants.

### The audit found 9 more drops after that

`spawn.randomMob(x, y, chance)` and both boss calls have a third argument and
no trailing semicolon; my patterns required `(x, y)` exactly. 90% -> 99%.

### A test that masked a real behaviour

"the block is consumed" compared total body counts — but the same beat extrudes
a fresh block, so the count never falls. Rewritten to check no block remains
*at the laser position*.

Maps done: 28 of 72.

---

## Turn 65 — tunnel ported (72%); two maps declined for NEW blocker classes

### The blocker scan now catches three more classes

Added `localSettings`, `build.isExperimentRun`, `new Path2D`,
`createRadialGradient`. Only **8 maps** now score zero blockers, down from 12.

Two declined this turn for reasons the scan still could not see:

- **`intervals`** is a **music-theory ear-training quiz** — 20 questions over
  12-TET and 41-EDO interval tables, answered by standing in field zones. It
  needs Web Audio to play the tones. Not portable, and nothing in the blocker
  list would have flagged it.
- **`superNgonBros`** scored only 2 blockers (one `Constraint.create` +
  `Composite.add`, which `body_cons_pin_at` already handles) but defines a
  **custom `bowser` mob with its own `do()`** — inline mob code, same class as
  `trial`/`tlinat`.

**Add `.do = function` to the blocker scan.** It is the single most common
reason a low-scoring map is unportable.

### tunnel

Three latching buttons (two pay out ONCE each), a hazard that drains once the
main button is tapped and costs 0.001 energy per frame while stood in, and an
emergency teleport.

### THE TELEPORT WAS WRONG IN THREE WAYS

My first version used radius 1000, no `isDropPowerUp` filter, and no latch.
The JS is:

```js
(sqrt((mob.x-3600)^2 + (mob.y+3600)^2) < 20000) && mob.isDropPowerUp
&& !emergencyActivated
```

Radius **20000** is the whole level — so the real condition is "any live
scoring mob exists at all", not "a mob is camping nearby". Reading `20000` as a
proximity radius would have made the mechanic almost never fire. The audit
flagged it as a missing constant; that is how it was found.

`LevelField` gained `b4` for the latch.

### 72% is honest

The remaining 34 constants are the `drawFlame` particle system (12 call sites)
and its secret-reveal animation. Verified individually.

Maps done: 29 of 72.

---

## Turn 66 — superNgonBros ported (95%); the "inline custom mob" blocker WAS NOT ONE

### The infrastructure already existed

I planned this turn to BUILD per-mob `do()` support. It has been there since the
mob port: `Mob.doFn` (mob.c:175), called every cycle from the mob loop
(mob.c:1141). `mob_gravity`, `mob_seePlayerCheck`, `mob_check_status`,
`spawn_shield`, `spawn_grenade` and `spawn_bullet` all exist too.

**`superNgonBros` was never blocked.** Its 2 "blocker" hits were one
`Constraint.create` + `Composite.add` pinning a brick — which
`body_cons_pin_at` has handled since turn 38. Two turns of scan output ranked
it unportable on a keyword count alone.

**Check whether the primitive exists before scheduling a turn to build it.**
`trial`, `tlinat` and dojo's boss are probably in the same position.

### superNgonBros — two inline mobs

- **bowser**: 5 sides, own gravity 0.002, accelMag 0.05, friction/frictionStatic
  1. When aware AND resting it throws a grenade (50%) or a bullet, each with a
  scripted launch velocity. When unaware it hops on a drifting interval
  (`max(100, freq + (0.5-rnd)*100)`).
- **brick**: 4 sides, `isDropPowerUp` false, no health bar, density 999999, and
  a `do()` that sets `isStunned = true` every frame so it never acts.

### The count check caught 4 rects; the audit caught 47 more calls

`mapRect 143/147 *** SHORT ***` — the missing four were inside the `brick`
helper (one used the `firstElevatorY` variable, one was a genuine DUPLICATE the
JS emits twice and both must be kept).

Then the audit sat at 70%: **14 `brick()` calls and 33 `spawn.randomMob` calls
with a DECIMAL chance** (`0.1`, `0.4`) that my `[-\d.,\s]+` argument pattern
accepted but the `(x, y)`-only shape rejected. 70% -> 95%.

Maps done: 30 of 72.

---

## Turn 67 — trial (100%) and tlinat (76%); the recheck paid off

Both had been declined for "inline custom mobs". Neither needed anything.

### The recheck that should have come first

```
trial   this.X() calls: alwaysSeePlayer, attraction, checkStatus, death  -> ALL in C
tlinat  this.X() calls: attraction, checkStatus, distanceToPlayer2,
                        healthBar1, search, seePlayerCheckByDistance
        -> only distanceToPlayer2 missing (4 lines: dx*dx + dy*dy)
```

**Grep the custom mob's `this.X()` calls against the C before declaring a map
blocked.** That check takes one command and would have saved three turns of
deferral across trial, tlinat and superNgonBros.

### trial — 100% (46/46)

Six timed waves from a button press. Two custom mobs (`assassin`, `mercenary`)
that **die of old age**: `health = 1 - elapsed/lifespan`, then `death()`. The
JS uses `window.performance.now()`; ported as cycles at 60/s, so 15000 ms
becomes 900 cycles. `Mob` gained `aiTimer` to hold it.

### tlinat — 76%, and honest about why

The **boids flocking is complete**: cohesion 0.01, separation 0.0001,
alignment 0.04 over every mob within 300. Ghosters fade in by distance and only
become targetable past alpha 0.7.

**Its terrain is NOT ported.** tlinat generates the map procedurally from a
minified maze grid (`r[e][l]`, one mapRect per horizontal run). My extractor
emitted `map_rect(l, a, r, c)` — undefined variables, which the compiler
caught. Six such lines were removed and the generator FLAGGED; the map has only
its entrance/exit bumps. The 9 remaining constants all belong to it.

### Test isolation

Three assertions failed because `ghoster_do` runs `attraction` toward the
player as well as flocking, and the constructor randomises radius — so two
"identical" mobs are not comparable. Fixed by exposing `tlinat_boids_probe` and
pinning positions, testing the boids term ALONE.

Maps done: 32 of 72.

---

## Turn 68 — the full recheck: 15 maps have ZERO missing dependencies

Ran the `this.X()` / `spawn.X()` grep against the C for all 48 remaining maps:

```
miss geom lines  name              missing
   0  214  1579  stereoMadness     -
   0  124  1271  ace               -
   0   92   788  turbine           -
   0   87   475  house             -     <- declined turn 60 for "composites"
   0   62   351  yingYang          -
   0   52  1133  crimsonTowers     -
   0   41   268  superstructure    -
   ... 15 total with nothing missing
   1  119   734  grenades          localStorage
   1   61   520  intervals         WebAudio
```

**Only 5 of 48 have a genuine hard blocker** (localStorage x3, WebAudio x2).
The rest are transcription. Every "blocked" verdict from turns 58-65 was a
keyword count, not a dependency check.

### BUG FOUND: mobs silently clamped to 20 vertices

`stereoMadness` spawns a **40-gon coin**. `mobs_spawn` clamped `sides` to
`MAX_POLY_VERTS` (20) with no warning — changing the mob's **mass AND
inertia**, since both are computed from the vertex count.

Matter's `Bodies.polygon` has no upper limit. Fixed with a separate
`MAX_MOB_VERTS 40`: raising `MAX_POLY_VERTS` itself would have cost ~1 MB on
the 3200-entry map array for one mob shape.

### stereoMadness — 85%

A 105000-unit sprint. `hunter` chases with Infinite memory and sight, has a
one-shot 1.5x boost when the player uses field 3 or 9, and despawns past the
finish. **193 `spike()` calls** make the hazard field — a helper the extractor
had no pattern for, worth 31 percentage points on its own (54% -> 85%).

Maps done: 33 of 72.

---

## Turn 69 — turbine ported (89%); the extractor now DETECTS local helpers

### Helper detection, added before porting anything

```python
helpers = re.findall(r'(?:const|let|var|function)\s+(\w+)\s*=?\s*(?:function)?\s*\(', body)
calls   = {h: count of ^\s*h\( in body}
```

Run over the queue up front:

```
ace       mapRect 122  drawHead x9, vertexCollision x6, drawSeats x2
turbine   mapRect  92  none
house     mapRect  75  none
yingYang  mapRect  62  sniper x10, setNoseShape x2, core x1
```

`yingYang`'s `sniper` is called **10 times** — exactly the shape that cost 31
points on stereoMadness last turn. Now visible before the port starts rather
than after the audit disagrees.

### turbine — 89%

A wind-box level whose toggle lever lands in **one of three random places**,
each with its own approach staircase. Anything out of bounds is teleported
back — the player to (7000, 400), everything else to (6000, 400) with velocity
zeroed. A test rolls the level 60 times and confirms all three lever positions
occur.

### UPSTREAM BUG reproduced 1:1

```js
if (checkCounter = 1) {      // ASSIGNMENT, not ==
```
So the out-of-bounds sweep runs EVERY frame, not one frame in ten. The
`checkCounter` increment above it is dead. Ported as written, with the reason
in a comment — this is the third upstream bug kept faithfully (after the
`closed timelike curve` unreachable branch and fortress's dead boss entries).

### A test bug: world_clear() drops the MAP

Three assertions read `world.bodies[0]` after `world_clear()`, but the level's
own bodies are re-created by the map load and index 0 was one of them. Hold the
pointer `body_add_rect` returns instead.

Maps done: 34 of 72. `ace`, `house` and `yingYang` remain in the queue with
their helper counts already measured.

---

## Turn 70 — house ported (94%); the first map to pass BOTH counts first try

```
mapRect  75/75 OK
mapVertex 12/12 OK
```

First clean first pass. The helper detector from turn 69 confirmed `house` had
none, so the extraction had nothing hidden to miss.

### house — a LATCHING button

Pressing it opens the bedroom door, the attic door and all six shutters, and
they **stay open** — releasing never re-closes them. Every other button/door
pair in this port is momentary. The test presses once, releases, runs 20 frames
and asserts all eight are still open; that is the whole point of the map.

### PAREN-AWARE ARGUMENT SPLITTING

The audit still found 22 constants after the clean counts. Three causes:

1. `spawn.bodyRect(x, y, w, h, 1, spawn.propsDoor)` — a 6th argument. Ported
   with the first five and the props function FLAGGED.
2. `level.chain(2495, -2130, 0, true, 10)` — a call shape with no pattern.
3. **`spawn.bodyRect(1200 + 1475 * Math.random(), -350, ...)`** — splitting on
   `,` cut through `Math.random()`, producing `Math.random(` as an argument.

Fix for (3), now the standard:

```python
def split_args(txt):          # depth-aware: commas inside ( ) are not separators
    depth = 0
    for ch in txt: ...
```

**Never split call arguments on a bare comma.** Five bodyRects were mangled
into uncompilable C before this was fixed — caught by the compiler, but it
would have silently dropped them had the expression been simpler.

### NOT PORTED (flagged)

The two chairs: each is a `Body.create` weld of three
`Matter.Bodies.rectangle` parts. No compound-body constructor exists, and three
loose blocks would behave differently. Decorative furniture, not gameplay.

Maps done: 35 of 72.

---

## Turn 71 — yingYang ported (79%); the helper count check caught 5 dropped calls

```
mapRect  62/62 OK
sniper    5/10 *** SHORT ***
```

The helper-call count — added last turn — caught it immediately. The five
missing calls all used **nested** parens:

```js
sniper(-3050 + Math.floor(Math.random() * 100) - Math.floor(Math.random() * 100), ...)
```

My `(?:[^()]|\([^()]*\))*` pattern handles ONE level of nesting. `Math.floor(
Math.random() )` is two. Replaced with a real paren-matching scan:

```python
def call_args(text, name):    # walk from `name(` to its matching `)`
    for mm in re.finditer(r'(?<![\w.])'+name+r'\s*\(', text): ...
```

**A regex cannot match balanced parens.** Any call-shape extractor needs the
scan, not a nesting-depth guess. This is the second extraction bug in two turns
from the same root cause (turn 70's was splitting on a comma inside a call).

### yingYang

A pinned `core` boss: regenerates 0.001/frame, has an EVENT HORIZON pulsing
`radius*40 * (0.93 + 0.17*sin(cycle*0.011))` that drags the player inward, and
drops a boss power-up on death. Ten `sniper` mobs turn to face the player and
fire along their nose.

### THREE TEST BUGS, all from misreading engine conventions

1. **`seePlayerRecall` is a COUNTDOWN, not a boolean.** Setting it to `true`
   (= 1) let `mob_lost_player` decrement it to 0 before the aim code ran.
   Give it a real budget (600).
2. **`simulation.cycle = 20` does not reliably hit `cycle % seePlayerFreq`** —
   sweep a full period instead of assuming one frame lands on the beat.
3. **angle 0 and angle PI both give dot 0** in `cos(angle + PI/2) . fireDir` —
   both are "aligned", so neither produces torque. `PI/2` is the mis-aimed
   case. I asserted torque at PI and got a correct zero.

Maps done: 36 of 72. `ace` was not reached.

---

## Turn 72 — ace ported (82%); both counts clean on the FIRST pass

```
mapRect  122/122 OK
mapVertex  2/2   OK
```

The paren-matching scan from turn 71 and the depth-aware splitter from turn 70
both held. Second map running with no extraction bug.

### ace's mobs are VARIANTS, not the standard spawners

`ace.stabber` is NOT `spawn.stabber`. The level defines its own namespace:

| | accelMag | frictionAir | delay |
|---|---|---|---|
| ace.stabber | 0.0006*accelScale | (default) | — |
| ace.slasher2 | 0.0009*accelScale | 0.035 | 140*CDScale |
| ace.slasher3 | 0.0005*accelScale | 0.02 | 150*CDScale |

52 calls across four types. Reusing `spawn_stabber` would have looked right and
been wrong on every field. The tests assert each variant's distinguishing
constants specifically.

### The orbital swarm

`spawnOrbitals(who, radius, chance)` rings a host with
`floor(min(15, 3 + sqrt(difficulty)))` orbitals at even phases, orbiting at
`cos/sin(cycle * speed + phase)` and following the host's position + velocity.
Each hurts the player for `0.03 * dmgToPlayerByLevelsCleared()` on contact, and
**dies when its host does** — asserted directly.

The host reference is stored in the orbital's `aiTimer` as a mob INDEX (the
JS closes over the object; C has no closure).

### NOT PORTED (flagged)

- `vertexCollision(where, look, domain)` — a real ray-vs-vertex line-of-sight
  test for the boss's laser, but the boss that calls it is only partly ported.
- One `ace.stabber` call inside a generator loop whose arguments are local
  variables (`x + sideLength * Math.sin(i * angle)`).
- `ace.stabber`'s own `do()` — a spike-extending melee routine.

Maps done: 37 of 72.

---

## Turn 73 — superstructure (82%) + vats (88%); the extractor is now a TOOL

`tools/map_extract.py` replaces the throwaway script rewritten every turn. It
carries every lesson that cost a turn to learn:

- `call_args()` — paren-MATCHES each call. A regex cannot balance parens (t71).
- `split_args()` — depth-aware; a comma inside a nested call is not a
  separator (t70).
- `literal()` — refuses arguments referencing local variables, so loop bodies
  are SKIPPED AND REPORTED rather than emitted as uncompilable C (t64).
- `report()` — per-shape emitted-vs-present counts (t62).
- the unmatched/skipped list — counts catch partial extraction of a KNOWN
  shape; only this catches a shape with no pattern at all (t63).

Usage: `python3 tools/map_extract.py <mapName>` -> `/tmp/<mapName>.txt`.

Two maps landed in one turn, the first time that has happened.

### What the skip-report caught this turn

```
superstructure  spawn.mapVertex 11/13 SHORT   -> template literals, one COMMENTED OUT
vats            spawn.mapRect   35/36 SHORT   -> an i=1..4 loop
                spawn.bodyRect  35/36 SHORT   -> another, with W/H locals
                spawn.randomMob 15/16 SHORT   -> chance = Infinity
```

All four resolved by hand: `h = 128` substituted, both loops re-emitted as real
C loops with `W = 500, H = 20`, and `INFINITY` passed through.

### vats — a THREE-latch door

Green, yellow and red each latch independently once pressed; the door opens
only when **all three** are set, and stays open afterwards. The test walks
one-of-three and two-of-three before the third, asserting the door stays shut
at each stage — that ordering is the whole mechanic.

NOT PORTED: the green button also removes `cons[1]`, a constraint holding a vat
shut. No matching constraint exists here.

Maps done: 39 of 72.

---

## Turn 74 — diamagnetism (76%) + ngon (71%); 2/turn holds

Second consecutive two-map turn. `tools/map_extract.py` reported
`77/77`, `2/2`, `1/1` on diamagnetism with **zero** skips — the first map to
need no hand-repair at all.

### A "blocked" map that was not

`diamagnetism` scored 1 blocker for `localSettings`. Both uses are:

```js
if (localSettings.isHideHUD) localSettings.isHideHUD = false
```

A HUD preference with no gameplay effect. **Check WHAT the blocker does, not
that it appears** — this is the same lesson as turn 68, now applying to the
refined scan too. Only 4 zero-blocker maps under 520 lines were left before
this; there are effectively 5.

### diamagnetism — complementary doors

Pressing the button opens `door` AND closes `door2`; releasing does the
reverse. Not a latch, not a plain pair — the two doors are always in opposite
states. Three `forceField` zones lift the player 0.015 and refill energy to max
while the FIELD key is held, and nothing otherwise.

### A TEST THAT CONFLATED TWO SPAWNERS

`ngon`'s level boss only spawns above difficulty 3 — but
`spawn.secondaryBossChance` runs unconditionally and also produces a boss. My
assertion "has a boss" was true at every difficulty (12/12 both ways) and told
me nothing. Counting bosses instead of presence shows the real difference.

**When a test passes identically on both sides of the branch it is probing, it
is measuring something else.** Fourth occurrence of this shape.

Maps done: 41 of 72.

---

## Turn 75 — crimsonTowers ported (59%); a generator, and two DEAD chains

### A map built by a generator

`spawnTower(index, y)` emits 25 rects at `x = index - 1325`, called at ten
offsets: 500, 2500, 4500, 6500, 8500 and their negatives. The extractor
reported `mapRect 22/48 SHORT` with all 26 skips naming `x + ...` — exactly
what the non-literal guard is for. Ported as a real C function called ten
times, giving 272+ map polys from 47 emitted lines.

### The exit is read from the TERRAIN

```js
level.exit.y = map[272].position.y;
level.exit.x = map[272].position.x;
```
Not a literal — it is map poly 272's centre, resolved AFTER every rect is
built. Get the build order wrong and the exit lands at (0,0). A test asserts
both that it matches map[272] and that it is not the origin.

### TWO CHAINS I PORTED THAT DO NOT EXIST

```js
// spawnChain(-3000, -30000, -9500, -20400, 291);
// spawnChain(3000, -30000, 9500, -20400, 291);
```
Both COMMENTED OUT. My `call_args()` scan matches inside comments, so it
emitted 10 chains where the JS builds 8. Caught by chasing a "missing" constant
(`20400`) that turned out to be dead code — the same decoy as `map`'s 960.2 and
`fortress`'s dead boss entries.

**`call_args()` does not strip comments.** Filter commented lines before
scanning, or verify every call site's line individually.

### 59% is honest

The 63 remaining constants are the custom mob namespace (`slasher2`, `stabber`,
`orbital`, `shield`, ...) — the same shape as level.ace, where each type is
called exactly once. Flagged, not faked.

Maps done: 42 of 72.

---

## Turn 76 — spawn.js: nodeGroup, lineGroup and bullet were all FABRICATED

### Three invented implementations

| | C had | JS has |
|---|---|---|
| nodeGroup nodes | `4 + rnd*3` | `min(2 + ceil(rnd*(difficulty+2)), 8)` |
| nodeGroup radius | `100 + 50*rnd` | `sideLength = ceil(rnd*100) + 70` |
| lineGroup nodes | `3 + rnd*3` | `min(3 + ceil(rnd*diff + 2), 8)` — a DIFFERENT formula |
| lineGroup spacing | `90 + 40*rnd` | `i * radius + i * l`, l = ceil(rnd*80)+30 |
| bullet radius | 7 | 9 |
| bullet sides | 4 | 0 |
| bullet timeLeft | 240 | 220 |
| bullet restitution | 0.4 | 0.8 |
| bullet frictionAir | 0.005 | 0 |
| bullet g | 0.0008 | 0.001 |

None of the group members were even sized — `spawn_byName` drops the radius, so
every node spawned at its type's default. Added `spawn_byNameRadius`.

Also missing: `"random"` and `"randomList"` — nodeGroup/lineGroup accept both,
drawing from `fullPickList` and the level's `pickList` respectively. Added
`spawn_pickListName`.

The old C comment claimed the group constraints were "deferred". They are
**all commented out in the JS** — constrain2AdjacentMobs, constrainAllMobCombos
and groupShield alike. Nothing was deferred; the comment invented a plan.

### BUG: mob mass was NaN for any mob with sides < 3

```c
me->mass = 0.001 * 0.5 * sides * radius * radius * sin(2 * M_PI / sides);
```
`spawn.bullet` passes **sides = 0**, so `2*PI/0` is infinity and the mass NaN.
Matter's `Bodies.polygon` returns a CIRCLE below 3 sides; the C clamped the
vertex count to 3 but still fed `sides` to the area formula. Fixed to use
`PI*r^2` when sides < 3. `spawn.zombie` passes 0 too.

Only found because the corrected bullet made a test print `-nan`.

### TWO VACUOUS TESTS EXPOSED

- **"exploder damaged player on contact"** compared `m.health` before and after
  — but the preceding mob-bullet test already left the player at 0.00, so it
  asserted `0 < 0` and had never tested anything. Replaced.
- **"nodeGroup spawned a cluster (>= 4)"** was calibrated to the FABRICATED
  `4 + rnd*3`. The real formula gives 3 at difficulty 1, so the assertion
  encoded the bug it should have caught.

spawn.js 72% -> 74%.

---

## Turn 77 — six more spawn.js methods; ALL SIX were wrong

| method | was | is |
|---|---|---|
| ball | 8 sides r8, timeLeft 600, restitution 0.8, frictionAir 0.002, g 0.0006 | 7 sides r20, 660, **1.01**, 0, **no gravity at all** |
| grenade | 6 sides r15, fuse 120, restitution 0.4 | **4 sides r3**, `90 + ceil(60/accelScale)`, 0.8 |
| stinger | density 3x, accelMag 0.0012, restitution 0.2, no shield | 3.6x, `0.0022 + 0.0005*sqrt(accelScale)`, **1**, **shielded** |
| slicer | DELEGATED to spawn_slasher | its own 5-gon, cd = Infinity, growRate **1.1** not 8 |
| pitcher3 | delegated to spawn_pitcher, no shield | its own 3-gon, **shielded** |
| pitcher4 | r30+rnd*15, mass x2, lookTorque 0.000002 | **r20+rnd*10**, no mass mult, 0.0000017 |

**Delegation was the worst of it.** `slicer`, `pitcher3` and `pitcher4` each
called a base spawner and patched fields afterwards, silently inheriting the
base's sides, frictions, cd and delay. Three mobs whose physics came from a
different mob entirely.

`ball`'s restitution of **1.01** is the standout: above 1, so it gains energy
on every bounce. At 0.8 it would have died out instead of ricocheting forever.

### Ported additionally

- `grenade_onDeath` — a `pulseRadius = min(550, 250 + difficulty*3)` damage
  pulse that did not exist.
- `stinger` and `pitcher3` now spawn their shields.

### Test-count assertions had to be loosened

Adding stinger's shield changed exact mob counts in two level tests. Comparing
single randomised runs was already fragile; now averaged over 8.

spawn.js method fidelity 74% -> 76%.

---

## Turn 78 — the delegation audit: 8 spawners inherited the wrong mob's physics

```python
# every spawn_X body that calls another spawn_Y and then patches mob[mobCount-1]
for each void spawn_X(...) { ... }:
    calls   = other spawn_ functions in the body
    patches = 'mob[mobCount - 1]' in the body
    if calls and patches: SUSPECT
```

17 hits. Nine are legitimate (bosses genuinely built from segments —
centipedeBoss from softStinger, spiderBoss from stabber, and the JS does the
same). **Eight were wrong**: slasher2, slasher3, slasher4, hopperBaby,
hopMother, hopsploder, stingWinger, sneakyStriker — every one builds its own
`mobs.spawn` in the JS.

### THE SIDES BUG

```c
spawn_slasher(x, y, radius);        /* lays out a 5-gon's vertices */
Mob *me = &mob[mobCount - 1];
me->sides = 6;                      /* too late — nVerts is still 5 */
```

`mobs_spawn` builds `local[]` from `sides` at construction. Patching the field
afterwards changes the number but not the POLYGON, so slasher2/3 were 6-sided
mobs with 5-sided collision hulls. The test now asserts `sides == nVerts`.

### Other inherited defects

| | inherited | correct |
|---|---|---|
| slasher3 growRate | `swordRadiusMax * 0.02` = 16 | **1.15** (14x too fast) |
| slasher2/3/4 delay | flat 140/120/110 | `x * simulation.CDScale` |
| slasher2/3/4 accelMag | flat | `x * simulation.accelScale` |
| slasher2 swordRadiusMax | 320 | `320 + 3.6 * difficulty` |
| stingWinger sides | stinger's 7 | **14** |
| stingWinger restitution | stinger's 1 | **0.1** |
| slasher4, hopMother | no shield | **shielded** |

`slasher3` also had an invented `seeAtDistance2` the JS never sets.

### Flagged

`flapArc`, `wingLength`, `ellipticity`, `angleOff` — per-mob wing geometry.
The C wing code hard-codes `flapArc = 0.7` and has no such fields.

**Rule: a spawner must call `mobs_spawn` itself.** Delegating to another
spawner and patching afterwards silently inherits sides, frictions, cd, delay
and every field the JS does not restate — and the constant audit cannot see it,
because the constants are all present.

---

## Turn 79 — behaviour-function delegation; bullet.c is CLEAN

Extended the audit from constructors to `do` / `onHit` / `onDeath`:

```
BEHAVIOUR FUNCTIONS CALLING ANOTHER: 6
  hopMother_do      -> hopper_do        WRONG
  sneakyStriker_do  -> striker_do       WRONG
  wireFoot/Knee x4  -> wire_limb_do     legitimate (shared limb routine)
```

**bullet.c: 0 hits.** Neither its bullet behaviours nor its gun initialisers
delegate. The pattern is confined to spawn.c.

### sneakyStriker_do was `mob_cloak(self); striker_do(self);`

It shares NOTHING with striker. Its own routine:
- unlocks `damageReduction` from 0 to 1 on the first frame and clears
  stun/dot — it spawns damage-immune and gives that up immediately
- detects by **ray** (`Query.ray(map, ...)`), not by distance
- fades alpha in at `0.003 + 0.003/CDScale` when aware, out at 0.03
- becomes collidable with the player only past alpha 0.7

### hopMother_do dropped eggs on a 120-CYCLE TIMER

The JS calls `dropEgg()` inside the aware-hop branch — one egg per hop, not one
every 120 cycles. Its hop force also differs from hopper's (no `0.1 + rnd`
scale factor).

### Three more constructors from last turn's list

`hopperBaby` (g **0.01**, not hopper's 0.0032), `hopsploder` (delay a FLAT 100,
not CDScale-scaled), `slasher5` (density 9x not slasher4's 6.5x, frictionAir
0.04 not 0.02, and NO sword state machine — it has a `swords[]` array of
orbiting blades, FLAGGED).

### A test that asserted INHERITED state

`CHECK(slasher5 swordRadiusMax == 900)` — slasher5 has no `swordRadiusMax` in
the JS at all. The assertion was testing a field it only had because it was
wrongly delegating to slasher4.

### KNOWN ISSUE (documented, not hidden)

`hopMother_do`'s egg does not appear in the test harness even though the hop
branch runs and `spawn_hopEgg` works when called directly (probe asserts this).
`mobs_spawn` returns NULL there for a reason not yet identified. Left visible.

---

## Turn 80 — the "NULL" was slot reuse, and it hid a REAL bug

### Not a NULL, not a capacity problem

`mobs_spawn` reuses dead slots:

```c
for (int k = 0; k < mobCount; k++)
    if (!mob[k].alive && mob[k].removed) { i = k; break; }
```

So `mobCount` does not grow when a free slot exists. Turn 79's
`mobCount > before` was measuring the wrong thing; the egg spawned fine.

**mobCount is a HIGH-WATER MARK, not a live count.** 14 test sites use it as a
spawn oracle; they only mislead once something has died, which is exactly what
happens in real play. Counting `alive` mobs is the correct measure.

### DIVERGENCE FROM THE JS (deliberate, now documented)

mob.js SPLICES dead mobs out (`mob.splice(i, 1)`) — indices shift, the array
shrinks. This port keeps a fixed pool and reuses slots, because splicing a
512-entry array on every death is expensive on the 3DS target.

### That divergence was silently corrupting orbital references

C has no closures, so ace's orbitals store their host as a mob **index**. With
slot reuse, an unrelated mob spawning into a dead host's slot **inherits the
whole orbital ring** — the orbitals keep circling a stranger instead of dying.
A test proved it before the fix (`orbiting the stranger, not the original
host`).

Fixed with a per-slot **generation counter**, bumped on every respawn and
recorded by the referrer:

```c
long gen = me->generation + 1;   /* survive the memset */
memset(me, 0, sizeof *me);
me->generation = gen;
```

Applied to both index-based referrers: `ace_orbital_do` (level.c) and
`spawn_orbital`'s `orbitOwner` (spawn.c).

**Any index-based reference into a slot-reusing pool needs a generation.**
Worth checking `spawn_shield`'s `targetIdx` and `spawn_groupShield` next if
they ever store the index rather than using it immediately.

---

## Turn 81 — 27 spawn oracles converted, and MUTATION TESTING added

### The mechanical part

Added `live_mobs()` and converted every `int X = mobCount; ... CHECK(mobCount > X)`
pattern to compare live counts. 27 assertions across 12 sites.

Test [204] proves the difference directly: with a dead slot available, a real
spawn leaves `mobCount` UNCHANGED while `live_mobs()` sees it. The old form
would have passed vacuously.

### MUTATION TESTING — the real result of this turn

Converting the oracles was not enough. Disabling a spawner's body and checking
whether the suite notices:

```
spawn_hopEgg   disabled -> 0 failures  *** VACUOUS ***
spawn_bullet   disabled -> 8 failures  CAUGHT
spawn_shield   disabled -> 18 failures CAUGHT
```

`spawn_hopEgg` could be deleted entirely and the suite stayed green. The
assertion said `live > 1` — which counted hopMother's SHIELD, so it passed
with no egg at all. Rewritten to call `spawn_hopEgg` directly and assert its
sides, tier, g and timeLeft; disabling it now costs 4 failures.

**A green suite does not mean the code is exercised.** Two rounds of oracle
fixing (turn 76's exploder, this turn's egg) both came from assertions that
compared a value against itself in disguise. The cheap check is:

```
disable the function -> the suite MUST go red
```

### A test bug this exposed

`hopMother_do`'s aware branch needs line-of-sight, which the harness cannot
force — `mob_seePlayerCheck` clears `seePlayerRecall` first, so it takes the
UNAWARE branch, which also sets a cooldown. `cd > cycle` therefore never meant
"the aware branch ran". Guarded the egg assertion on the egg itself.

---

## Turn 82 — mutation sweep of all 176 spawners: 54 were VACUOUS

### The sweep

A full rebuild is 32s, so 176 mutations would be 90 minutes. Pre-compiling every
translation unit except spawn.c cuts a cycle to **3.5s**:

```
gcc -c src/{matter,engine,physics,player,level,simulation,bullet,tech,mob,powerup}.c -o /tmp/obj/
# then per mutation: recompile spawn.c only, relink, run
```

Result across 176 spawners, disabling each body in turn:

```
COVERED : 122
VACUOUS :  54   <- deleting these entirely leaves the suite GREEN
BROKEN  :   0
```

Most load-bearing: `spawn_byName` (29 failures), `spawn_bodyRect` (29),
`spawn_softBody` (25), `spawn_mapVertex` (20), `spawn_shield` (18).

### Coverage added

Tests for 11 of the vacuous ones. Five now catch their mutation
(`grower`, `launcher`, `boost`, `randomGroup`, `randomSmallMob`).

### SIX ARE STILL VACUOUS — and the reason matters

`starter`, `sneaker`, `bomb`, `ghoster`, `powerUpBoss`, `pulsarBoss` stay green
even with `if (1) return;` at the top AND a test asserting the mob's radius.
The tests call them and see a mob anyway, which means **something else supplies
one** — almost certainly `spawn_byName`'s tier-0 fallback (`spawn_starter`)
masking the absence. That fallback makes a whole class of spawner failures
invisible: a mob that fails to spawn is silently replaced by a starter.

Not chased further this turn. It is the next thing to look at.

### Two test bugs the new coverage exposed

- `spawn_randomSmallMob`'s `num` defaults to
  `max(min(round(rnd * difficulty * 0.2), 4), 0)` — often ZERO. Passing -1 to
  "get the default" spawns nothing.
- `spawnChance` is `rnd < chance + 0.35 * levelsCleared`, so **chance 0 still
  passes** once any level is cleared. A "never spawns" assertion needs
  `levelsCleared = 0`.

### Rule

`live_mobs() >= 1` is not a spawn assertion — a SHIELD companion satisfies it.
Assert the mob's own identity (radius, sides, tier).

---

## Turn 83 — a REAL boss bug, and my turn-82 sweep was measuring wrong

### BUG: four bosses were silently spawning as tier-0 STARTERS

`spawn_pickRandomBoss` called `spawn_byName`, which only searches the MOB
table. Four of `randomBossList`'s 30 names live only in `bossTable`:

```
cellBossCulture   growBossCulture   powerUpBossBaby   spawnerBossCulture
```

So past level 13, roughly **1 pick in 8 gave the player a starter instead of a
boss** — and nothing showed it, because `spawn_byName`'s fallback quietly
substituted one. Fixed: the picker uses `spawn_bossByName`, and both
dispatchers now try `bossTable` before giving up.

The fallback itself is now LOUD:

```
[spawn] UNKNOWN MOB NAME "x" — substituting a tier-0 starter.
```

once per name, to stderr. The suite runs clean apart from two deliberate test
probes.

### MY TURN-82 SWEEP WAS WRONG: 9 vacuous, not 54

It judged coverage by `grep -c FAIL`. A mutated build frequently **SEGFAULTS**
(exit 139) — grep then returns 0 and the spawner is reported untested when the
suite in fact noticed catastrophically. All six spawners I could not explain
last turn crash when disabled.

`tools/mutation_sweep.py` now judges by **exit code**:

```
exit 0   -> suite passed, mutation unnoticed -> VACUOUS
exit 1   -> assertions failed                -> covered
other    -> crashed / timed out              -> covered
```

Corrected result across 176 spawners:

```
covered 167  (123 assert-fail + 44 crash)
VACUOUS   9
```

The nine: `constraintPB`, `hopBullet`, `hopMotherBoss`, `laser`,
`mapVertexNow`, `randomHigherTierMob`, `randomizeSpawnList`, `setSpawnList`,
`wireKneeLeft`.

**A measurement tool needs its own sanity check.** I acted on 54 as though it
were real, wrote a turn of tests against it, and the number was inflated 6x by
a shell idiom. Judge process outcomes by exit status, not by grepping stdout.

---

## Turn 84 — grenades ported (93%); another "blocked" map that was not

`grenades` scored 1 blocker for `localSettings`. Both uses are the same
cosmetic HUD toggle as diamagnetism's:

```js
if (localSettings.isHideHUD) localSettings.isHideHUD = false
```

**Second time this exact line has blocked a map in the ranking.** The scan
should special-case it rather than counting it as a dependency.

Extraction was clean first pass: `117/117`, `2/2`, `1/1`, zero skips.

### grenades — a training level with GATED elevators

Two elevators, each switched by its own control (a toggle, a button), plus a
3-stage instruction counter. `LevelField.b2` now carries an elevator's `isOn`
and `b3` marks it as gated, so `elevator_do` returns early when a gated
elevator is switched off. Every other map leaves `b3` clear and is unchanged.

The button elevator is NOT a latch — stepping off switches it back off. A test
asserts exactly that, since every other button/door pair ported recently either
latched or was complementary.

### A test bug: hand-set state that the controller re-derives

`levelField[e2].b2 = true` did nothing — `grenades_custom_do` recomputes it
from the button every frame. Press the button instead. Same shape as the
turn-32 "press the button by moving the player onto it" trap, now in its fifth
appearance.

Maps done: 43 of 72.

---

## Turn 85 — testing ported (100%); soft and intervals DECLINED with reasons

### The HUD-line discount, applied

The scan now discounts `if (localSettings.isHideHUD) localSettings.isHideHUD = false`
before counting blockers. Re-ranking with that applied:

```
soft            REAL blockers: NONE          (but see below)
testing         REAL blockers: NONE
intervals       REAL blockers: WebAudio
initial         REAL blockers: localStorage x9   <- genuine, not the HUD line
setConstraints  REAL blockers: localStorage x1
```

`initial`'s nine uses are real cross-session persistence, so it stays blocked.
Only `grenades` and `diamagnetism` were mis-ranked by that line.

### testing — 100%

A mover and a transport that shuttles between x 2000 and 4000, running ONLY
while the button is held. `level_transport_stops` already existed for the
reversal. `spawn_blockDoor` existed too — the extractor's skip report flagged
its three loop-bodied calls and the helper turned out to be ported already.

A test runs 4000 cycles and confirms the car stays within 1998..4006 — it
really does reverse at both stops rather than running away.

### soft DECLINED — a CLOTH SIMULATION

`soft` scored zero blockers because its machinery uses no keyword the scan
looks for. It builds three cloths via `createCloth(x, y, radius, w, h, ...)`:
a grid of `Matter.Bodies.circle` bodies wired with `Constraint.create` in both
axes — 20x6, 31x4 and 36x3 bodies, several hundred constrained circles.

**Zero blockers is not the same as portable.** The scan counts named APIs; it
cannot see that a map's own helper builds a soft-body system out of them.
Check what a map's local helpers DO, not just what it calls.

### intervals DECLINED — audio all the way down

All three quiz chambers take the same `audioAvailable` flag; there is no
visual-only path. Confirmed by reading the call sites rather than assuming
from the `isAudio` branches.

Maps done: 44 of 72.

---

## Turn 86 — downpour ported (28%); the helper-aware scan changes the picture

### The scan now inspects what helpers BUILD

Added a deep check for machinery a map's own helper constructs, invisible to an
API-keyword count:

```
Matter.Bodies.circle    -> softbody       Constraint.create -> constraints
Matter.Bodies.rectangle -> compound       .do = function    -> inline-mob
AudioContext            -> WebAudio
```

Re-ranked, only THREE of 36 remaining maps are genuinely clean. The rest carry
real machinery:

```
clock     compound, constraints, inline-mob
soft      constraints, inline-mob, softbody
temple    invulnerableTrap, periodicSpawns, ...
biohazard spawnBeacon, spawnOrbs, compound, constraints
zenith    drawDurability, renderLight, ...
```

Turn 85 ranked `soft` as zero-blocker; it is a cloth simulation. The map queue
is much thinner than the old scan suggested.

### downpour — 28%, and honest about it

811 lines, of which 293 are ctx and most of the rest is an AUDIO layer:
rain/thunder/ambiance tracks volume-mixed by player distance, with a mute
toggle. The gameplay is small — a laser hazard switched by a button, a toggle
opening two doors and firing a one-shot mob spawn, five hazard slabs standing
in for ctx-drawn buildings, and 15-35 randomly placed drips.

28% is the honest figure: 220 of the missing constants are drawing and audio
coordinates.

### I FABRICATED THE EXIT POSITION

I wrote `level.exitPos = vec2(11000, -2500)` from context rather than reading
it. The JS says **13130.3, -370**. Caught only because `11000` appeared in the
audit's missing list. Read every scalar; do not infer one from nearby values.

### A test asserting something the JS does not do

`spawn.randomSmallMob(x, y)` with no count defaults `num` to
`max(min(round(rnd * difficulty * 0.2), 4), 0)` — **zero at low difficulty**.
Asserting "its three mobs spawn" was asserting a bug. Now checks the spawn runs
and that it scales with difficulty. Second time this default has caught me.

Maps done: 45 of 72.

---

## Turn 87 — body_add_compound: Matter.Body.create({parts}) ported

### 27 maps use it, not the 3 the ranking suggested

A survey of every `Body.create` site found it in **27 maps** — including 14
already ported, where the compounds were simply omitted:

```
start/nextLevel      x16 each      office/warehouse/sewers/labs/...  x15 each
perplex x12   islands x11   dripp x11   staircase x11   movers x8
dungeon x8    underpass x7   house x3   clock x3   arena/ngon/ace/zenith x1
```

Every site is the same shape: a few `Matter.Bodies.rectangle` parts welded
into one rigid body — chairs, ladders, signposts.

### The implementation

```c
PBody *body_add_compound(const CompoundPart *parts, int nParts, double density);
```

- **mass** = sum of the parts' masses (exact)
- **centre** = mass-weighted centroid (exact, matching Matter's `_total`)
- **inertia** = each part's own + m*d^2 about that centre — the PARALLEL AXIS
  theorem, exact
- **outline** = the convex hull of every part's corners (monotone chain)

Mass and inertia are summed from the parts, so they are right regardless of
shape. The hull is the approximation: for a genuinely CONCAVE weld it is wider
than the true outline, so such a body collides slightly early on its inner
corner. Recorded here rather than hidden — n-gon's welds are L and T shapes
where the hull is a close fit.

### house's chairs, flagged in turn 70, are now real

94% -> 97%. Tests assert the mass sum, the centroid shift toward a heavier
part, `own + m*d^2` to 1e-6, and that every part corner lies inside the hull.

Compounds carry ids from 1000000 so they are identifiable — the first test
tried `isNotHoldable && nVerts > 4` and matched 12 unrelated house blocks.

---

## Turn 88 — the backfill target did not exist; the survey was wrong

### Turn 87's "14 ported maps missing 15 welds each" was a MEASUREMENT ERROR

`tools/map_extract.py`'s `js_body()` brace-matcher fails on several level.js
methods — braces inside string and regex literals leave it unbalanced, so the
"body" runs to the end of the file:

```
start      "43882 lines"   (the file is 43978)
nextLevel  "42884"
final      "40006"
office     "31889"
staircase  "23075"
house        475   <- correct
ace         1271   <- correct
downpour     811   <- correct
```

Every `Body.create` counted for those five was somewhere else in the file. And
`start` / `nextLevel` are not maps at all — they are level-machinery methods
(`level.setConstraints()`, `level.levelsCleared++`).

**The turn-87 recommendation to "backfill 14 maps" was built on that number.**
Only `ace` genuinely needed a compound.

This is the same failure as turn 56 (`dungeon` mis-measured at 6902 blocks) and
turn 75 (`call_args` matching inside comments). Three times now a brace/regex
scanner has produced a confident wrong number that drove a turn's plan.
**Before acting on a body-size figure, sanity-check it against the file size.**

### ace's welded wall — ported

12 rectangles at density 0.05, restitution 1.05, isNotHoldable. Mass asserted
exact to 1e-6 against the summed part area (28406.2); hull is 10 verts.
ace 82%.

### Still genuinely missing compounds

`staircase` (11 live welds) and `final`/`office` cannot be measured until
`js_body()` is fixed — that is the prerequisite, not more map work.

---

## Turn 89 — js_body() fixed; the whole backlog was mis-ranked

### The tokenizer-aware matcher

`_scan_braces()` replaces the naive brace count. It skips the four places a
brace is not a brace: `'...'` `"..."` `` `...` `` (with `${}` holes recursed
into), `//` and `/* */` comments, and `/regex/` literals — the last detected by
what precedes them, since `/` is otherwise division.

Every one of level.js's **113 method bodies now balances**, none exceeding
2529 lines. Before:

```
start      43882 -> 294      final    40006 -> 110
nextLevel  42884 ->  98      office   31889 -> 203
staircase  23075 ->  87
```

### THREE TURNS OF PLANNING WERE BUILT ON THE OLD NUMBERS

- **dungeon is 2252 lines with 78 map rects — not 19,156 lines and 3048 rects.**
  Turn 56 raised `MAX_MAP_POLYS` from 256 to 3200 (~1 MB) sized on that
  fiction. The real worst case is unchartedCave's 362. *(Left at 3200 for now:
  shrinking it is a separate, verifiable change.)*
- Turn 87's "27 maps use Body.create, 14 already ported" — miscounted the same
  way; only `ace` needed one.
- "dungeon needs its own high-effort turn" has been in every next-steps table
  for 30 turns. It is a medium map.

### The re-ranked backlog is much better than believed

**Eleven zero-blocker maps with real geometry**, where the old scan showed
three:

```
islands 176 geom  subway 176  labs 165  interferometer 84  lock 60
perplex 57  dripp 57  movers 45  highrise 38  flocculation 37  sewers 36
```

### islands ported — 99%

176 map rects, 26 mob spawns, and a ONE-SHOT boss lottery: three swarm types
sized `min(difficulty/20, 6)`, `/9, 8`, `/6, 10`. The JS calls a fresh
`Math.random()` in each branch, so the split is 33 / 33.5 / 33.5 — not
33/17/50. Tests confirm all three types occur and that later frames spawn
nothing more.

The extractor also learned `Infinity` -> `INFINITY`; all 26 randomMob calls
use it and were being skipped.

Maps done: 46 of 72.

---

## Turn 90 — interferometer ported (94%); subway and labs are GENERATOR maps

### The queue was not what the geometry count suggested

```
subway  mapRect   2/156  *** SHORT ***   433 non-literal skips
labs    mapRect   3/116  *** SHORT ***   237 non-literal skips
interferometer    77/78  OK             1 skip (a COMMENT)
```

`subway` and `labs` build almost everything through `x`/`y`-offset room
generators, like crimsonTowers' spawnTower. Their "176 geom" is a count of
calls inside generator bodies, not placeable rects — each needs its generators
lifted into C functions first. Deferred, not declined.

### interferometer — a SECOND vertical-flip level

Two mirrored builders (`buildNormalMap` / `buildVerticalFLippedMap`), three
lasers, three rotor balances, two boosts, four flip buttons. Pressing one
mirrors the world about y = 0, tears down the map and rebuilds from the other
builder, then locks the buttons out for 120 cycles — the same machinery as
gravitron, which is why it went in cleanly.

The controller re-pushes ITSELF after a flip, since the rebuild resets
`levelFieldCount`.

### The extractor still matches inside comments

`map_rect(x, -y - h, w, h)` came from this line:

```js
let buildVerticalFLippedMap = function () { // flip Y with this -> spawn.mapRect(x, -y - h, w, h);
```

Caught by the compiler ('x' undeclared), as in turn 75. **`call_args()` needs a
comment filter**, not just the per-call `//` check the emit loop does — that
check only looks at the line START, and here the call is mid-line after code.

Maps done: 47 of 72.

---

## Turn 91 — call_args() comment mask; lock ported (97%)

### The comment fix

`_dead_mask()` builds a byte-per-character map of every index inside a comment,
string, template literal or regex, and `call_args()` skips any match landing in
one. The old per-call check only tested whether the LINE STARTED with `//`, so
a call sitting mid-line after code was still extracted:

```js
let build = function () { // flip Y -> spawn.mapRect(x, -y - h, w, h);
```

That produced uncompilable C twice (turns 75, 90) and was caught only because
the comment happened to name undefined variables. On interferometer the mask
drops 4 dead calls out of 78.

All three queued maps then extracted CLEAN on the first pass — `lock` 38/38 +
13/13 + 9/9 + 27/27, `perplex` 57/57, `dripp` 52/52, zero skips between them.

### lock — a slime-level puzzle

Two pools whose TOP EDGE gates four doors at different thresholds (1275, 1000,
1000, 2050). Each pool fills while its button is up and drains once pressed, at
`min(max(0.25, 4 - top/500), 4)` — so a full pool drains 16x faster than a
nearly empty one. Pressing a button also releases that side's mob wave, once.

Tests assert the drain curve at both ends (4.00 vs the 0.25 floor) and that the
waves latch.

### Two test bugs

- Doors are field indices 2..5, not 0..3 — a portal takes the first two slots.
  Index by width (25), not position.
- "the wave releases mobs" — its `randomMob` chances run from 1 down to 0 AND
  `spawnChance` gates on the live mob count, so a crowded level legitimately
  gains nothing. Assert the latch instead.

`perplex` and `dripp` are extracted and queued but not yet written.

Maps done: 48 of 72.

---

## Turn 92 — perplex (100%) and dripp (99%); two maps in one turn

Both extracted clean on the first pass, as they had last turn — the comment
mask and the tokenizer-aware `js_body` are holding.

### perplex — 100%

Two portals, a rotor, and a difficulty-gated boss at one of two positions. Its
`spawn.randomLevelBoss(x, y, [7 names])` passes an OPTIONS LIST, which still
has no C slot (flagged since turn 31) — the tier order picks instead.

### dripp — 99%

Two INDEPENDENT button/door pairs, six hazards (five of them thin "optical"
beams plus a slime pit), a toggle, an elevator, a portal, and four drips each
at a random x in 4100..5100 on its own period (100/207/133/157).

A test presses each button in turn and asserts the OTHER door does not move —
the two pairs are unrelated, unlike commandeer's three or vats' three-latch
gate.

### The recurring test error, fifth time

"the boss appears only above difficulty 3" failed with 23 bosses at difficulty
1. The level's own `randomMob` calls draw from a pool that includes bosses past
level 13, so *a boss exists* is true at every difficulty. Comparing COUNTS
(23 vs 47 over ten runs) measures the branch; comparing presence does not.

Maps done: 50 of 72.

---

## Turn 93 — THREE maps in one turn: movers (92%), highrise (99%), flocculation (90%)

All three extracted clean on the first pass; `sewers` was the only one of the
four queued that skipped anything (3 array-indexed rects, `xPos[0]`) and was
deferred.

### movers

Six stacked transports shuttling 5075..7875, each carrying a boost, plus two
boost staircases built by literal-bounded loops. An upstream quirk worth
noting: the speed factor is `(2 * i % 2 - 1)`, and `2 * i % 2` is ALWAYS 0 for
integer i — so every train starts in the same direction despite the expression
looking like an alternator. Ported as written.

### highrise — 99%

The same gated-elevator pattern as grenades: `b2` = isOn, `b3` = gated. Two
toggles, each driving one elevator. A test asserts toggle 1 moves only
elevator 1.

### flocculation — 90%

Three buttons; the first releases a ONE-SHOT wave of eleven mobs, a group and
a level boss. Four balances and two spinning rotors, two elevators up a slime
shaft.

### spawn.debris with the count omitted

`spawn.debris(-2325, -1825, 2400)` — three arguments, so `number` defaults to
`floor(2 + rnd*9)`. Passing 0 to the C lets it apply the same default; passing
nothing is a compile error, which is how it surfaced.

Maps done: 53 of 72. level.js 80 -> 83%.

---

## Turn 94 — sewers (92%) and office (93%); the "constraints" blocker was soft

### The rescan

Only three unported maps still have real geometry and zero blockers — `subway`
(164) and `labs` (159), both generator-built, and `sewers` (34). Four more
(`reservoir`, `furnace`, `office`, `warehouse`) scored a `constraints` blocker.

**That blocker was over-strict.** Their `Constraint.create` calls pin a body to
a STATIC MAP BODY, and `body_cons_pin_at` pins to a world point — equivalent
when the anchor never moves. `office` went in with no new primitive.

### sewers — a SHUFFLED level

```js
const xPos = [600, 1250, 2000];
xPos.sort(() => Math.random() - 0.5);
spawn.mapRect(xPos[0], -200, 300, 100);
spawn.mapRect(xPos[1], -250, 300, 300);
spawn.mapRect(xPos[2], -150, 300, 200);
```

The three platforms have DIFFERENT heights, so the shuffle genuinely changes
the route each load — this is the turn-32 lesson (a sort with a random
comparator is a shuffle, not a sort) appearing as real level content rather
than as a trap. Ported with Fisher-Yates; a test observed **6 distinct
layouts** over 30 loads and confirmed the x values always come from the same
three.

### office — two directions

80% normal, 20% reversed, with mirrored spawn, exit, button and door. Tested
over 40 loads: 31/9, both branches real.

### spawn.mapRect takes FOUR parameters

`spawn.mapRect(675, 1875, 325, 150, 0.5)` — the 5th argument is silently
ignored by the JS, since the signature is `mapRect(x, y, width, height)`.
Dropped it rather than inventing a meaning. Surfaced as a compile error.

Maps done: 55 of 72. Real conversion crosses 80%.

---

## Turn 95 — reservoir (84%), furnace (89%), warehouse (100%)

The `constraints` blocker was soft on all three, as it was on office: every
`Constraint.create` is `pointA` (a world point) + `bodyB`, which is exactly
`body_cons_pin_at`. Four maps had been ranked unportable for a primitive that
already existed.

### One thing genuinely was missing: an explicit rest length

Matter's `Constraint.create` accepts `length:`; when omitted it defaults to the
current gap, which is what `body_cons_pin_at` computes. `warehouse` passes
`length: 1` on two cables and `566` on a third — a hoist that REELS ITS LOAD
UP to the anchor versus one that hangs. Added `body_cons_set_length()`; the
solver already honoured `c->length`.

A test asserts none of the three fell back to the default, which is the
failure this would otherwise have produced silently: all three hanging.

### furnace's hinges use a pointB OFFSET

`pointB: { x: -350, y: -50 }` puts the hinge at the door's EDGE, so it swings.
A centre pin would have looked similar and behaved like a spinning plank. Its
THIRD constraint is fully commented out — not ported.

### warehouse at 100%

Its 24 rects, 2 vertices, 21 blocks and 16 mobs all extracted clean, and every
constant matched.

Maps done: 58 of 72. level.js 84 -> 86%.

---

## Turn 96 — clock ported (74%); the "inline-mob" blocker was soft too

### The rescan, with the constraint test refined

A `Constraint.create` only counts as a blocker when it pins body-to-BODY —
i.e. no `pointA`. With that fix, and with inline mobs checked against what the
C already has, only SIX maps carry real blockers:

```
intervals  WebAudio      soft       body-body-cons x6, softbody, inline-mob
initial    localStorage  biohazard  spawnBeacon, spawnOrbs, inline-mob
start      localStorage  zenith     drawDurability, renderLight, ...
```

`clock` scored one blocker — an inline mob whose three helpers
(`attraction`, `checkStatus`, `seePlayerByLookingAt`) ALL already exist. Same
shape as superNgonBros in turn 66. That is the fourth "blocker" class to prove
soft on inspection.

### clock's gear mob

A spinning gear the player rides. It accelerates by 0.001 a frame until
`|gearSpeed| >= 0.1`, then reverses — with a 1% chance per frame of reversing
early. `Mob` gained `gearRotation`, `gearSpeed`, `gearAccelerating` and
`gearAutoFind`.

An upstream quirk worth recording: the initial speed is
`round(-0.1 + rnd * 0.2)`, which rounds to **0** for virtually every draw — so
nearly every gear starts stationary despite looking randomised.

### NOT PORTED (flagged)

`getGearVertices()` re-shapes the mob's hull every frame to draw its teeth; the
C mob has a fixed hull and collides as its tooth-radius circle. Plus the three
background gears, the falling-gear animation, and the line-of-sight lighting
system — 327 ctx calls, which is why 74% is the honest figure.

Maps done: 59 of 72. Only subway, labs and dungeon still have real geometry.

---

## Turn 97 — labs ported (74%); subway DEFERRED with a reason

### Neither map has a named generator

The turn-96 plan assumed `subway` and `labs` had `spawnTower`-style helpers to
lift. They do not — both build geometry from closures over a moving `offset`.

**subway** shuffles a list of 10 STATIONS and builds them on demand as a
transport travels between them, tearing down and rebuilding as it goes
(`removeAll`). That is a streaming level system, not a map. Deferred — it needs
its own turn, and more of the turn than remained after labs.

**labs** is a ROOM-ASSEMBLY level: five option arrays holding eleven room
variants, one drawn per role (enter / exit / empty / loot / upDown), then four
shuffled into a 3x2 grid and placed at column offsets 0, 2100, 4200. Each room
became a C function taking (x, y) — 11 functions, 256 emitted calls.

The shuffle has a CONSTRAINT the port reproduces: it re-rolls while the
entrance and exit would share a floor (slots 0/2 and 1/3 are floor pairs).

### Four kinds of room-local value had to be resolved

- `Xoffset` / `Xoffset2` — per-room randoms, declared at each function's top
- `mobSpawnChance` — a const 0 (its real expression is commented out)
- `hexagon` / `hexagon150` / `hexagonHalf` — template literals built from
  `r = 150`; computed once and substituted as literal vertex strings
- `xPos` / `yPos` and loop-indexed calls — FLAGGED, not guessed

### A patching lesson

Inserting declarations by CHARACTER OFFSET corrupted two multi-line calls
(`spawn_    const double...`), and a plain `replace('hexagon', ...)` also hit
`hexagonHalf`. Regenerated the whole block from the extraction JSON instead of
patching further. **When a generated block needs fixing, regenerate it.**

Maps done: 60 of 72. level.js 87 -> 88%, real conversion 80..91%.

---

## Turn 98 — subway ported (70%): a streaming station level

### What it is

Two trains shuttle between stations; ARRIVING AT ONE TEARS DOWN THE MAP and
rebuilds it from the next station's builder. Ten builders exist, but
`totalStations = 3`, so a run visits only three — index 0 always first
(`stationList.unshift(0)`), then two drawn from a shuffle of 1..9.

Opening a station's gate advances the phase, and once `|stationNumber|` has
gone round the list, the exit opens.

### The extraction fought back

Every one of subway's 144 `mapRect` calls is `x + literal` — the station's
offset — so with `x` as a parameter the geometry is fully portable. Getting the
arms apart took four attempts:

```
depth-tracking over [ ] only        ->  0 arms
depth-tracking over all brackets    ->  2 arms
comma-split at depth 0              ->  424 fragments (128/144 rects)
split at each `() => {` marker      ->  55 spans, 141/144 rects  <- used
```

The 55 markers include nested closures; the 10 spans carrying geometry are the
real station builders. **When structural parsing keeps failing, split on the
source's own textual marker and verify by COUNT** — 141 of 144 is checkable,
"my parser found N arms" is not.

### Ported vs flagged

Ported: the two trains with their stops, the shuffled 3-station list, the
rebuild (`infrastructure`), the gate/exit bookkeeping (`checkGate`), and all
ten station layouts.

Flagged: `level.newLevelOrPhase()` (an unported level method, distinct from
level_nextLevel), the per-station draw closures, the soft-body bosses, and the
mid-travel teardown of distant mobs.

Maps done: 61 of 72. Every map with substantial geometry is now ported.

---

## Turn 99 — powerup.js: choose() and endDraft(), the two missing gameplay methods

### 24 unported methods, but only a few are gameplay

Classifying each by what it contains:

```
HTML/UI  cancelText, researchText, researchAndCancelText, showDraft,
         pauseEjectTech, endDraft*, choose*
draw     animatePowerUpGrab, drawCircle, drawDup
GAMEPLAY buildColumns, ejectGraphic, and the *Text one-liners
```

The `*Text` methods are draft-UI markup builders — genuinely not gameplay. But
`choose` was misfiled as HTML by a keyword count: it has 5 `innerHTML` calls
and **56 gameplay references**. Counting markup is not the same as reading what
a function does.

### choose() — powerup.c had none at all

Every draft pick was going through `chooseRandomPowerUp` instead. The real
method gives the gun / field / tech, and when `tech.isExtraGunTech` is set,
grants a BONUS tech drawn from the matching pool. A test confirms the bonus
(1 tech vs 0 without the flag).

FLAGGED: the JS narrows the gun-tech pool with `tech.requires.search(gunName)`;
this port has no `requires` string, so it draws from all allowed non-junk gun
techs — a WIDER pool than the JS.

### endDraft() — five cancel branches

`isCancelDuplication` (+0.08 duplication), `isCancelRerolls` (three delayed
spawns), `isCancelCouple`, `isCancelTech` (re-runs the draft once), and
`isAnsatz` (three free research when it has run out). Then unpause, clear
isChoosing, and 5 cycles of immunity.

FLAGGED: `isCancelTech` uses `requestAnimationFrame` to re-run the draft; this
port has no deferred-callback queue, and the JS returns early there — so the
unpause is skipped in both.

powerup.js 40 -> 46%. The remaining gap is draft UI and canvas.

---

## Turn 100 — simulation.js 24 -> 36%; the "mostly canvas" dismissal was wrong

Turn 24 wrote simulation.js off as canvas. Classifying its 36 unported methods
by what they actually contain:

```
lines  ctx html  game  name
  392   23   34   227  startGame                  <- gameplay, not UI
  255    1    2    83  clearMap
   24    0    0    14  timeSkip                   <- ZERO canvas
    6    0    0     7  nextGun / previousGun      <- ZERO canvas
   29    0    0     0  checkLineIntersection      <- pure geometry
```

Five had no canvas at all. That is the FIFTH keyword-based dismissal to prove
wrong (composites, constraints, generators, inline mobs, now "canvas").

### Ported

- **checkLineIntersection** — segment crossing with `onLine1`/`onLine2` flags.
  This is what the line-of-sight rays in ace, crimsonTowers and clock's
  lighting need; it was flagged as missing in three separate map turns.
- **timeSkip(cycles)** — runs the entire game loop N times with no rendering:
  gravity, engine update, ground/air control, move, level fields, mobs, hold,
  fire, bullet remove/do, ephemera. A test skips 60 cycles and confirms a body
  in mid-air falls 1200 units, so the physics really runs.
- **nextGun / previousGun / switchToGunInInventory** — inventory cycling with
  wraparound at both ends.

### A real asymmetry worth a test

`tech.isGunCycle` and `isGunChoice` LOCK OUT next/previous (they replace manual
switching) but do NOT block `switchToGunInInventory`. Asserted both ways.

### An include-order trap

simulation.c gets `tech.h` transitively through `bullet.c` at line 291, so any
function above that line cannot see `tech`. Moved the gun helpers to the end
of the file with an explicit include.

NOTE: the project REAL figure drops to 74..84% because the audit now counts 44
simulation.js methods where it previously counted 33 — a wider denominator,
not lost work.

---

## Turn 101 — startGame and clearMap, the two largest unported functions

### clearMap() — end-of-level bookkeeping

Run between levels. The substantive part is the MINE RECOVERY: every mine and
laser mine still on the map comes back as ammo, halved (rounding up) by
`tech.crouchAmmoCount` and clamped by `tech.ammoCap`. A dead player recovers
nothing. All four branches tested.

Also resets isVerticalFlipLevel, fallHeight to 3000, the fire cooldown, the
hole, and the draw list.

FLAGGED: `tech.isMutualism`'s per-drone heal, `isEndLevelPowerUp`,
`isHealAttract` and `isDronesTravel`. The first three need bullet flags this
port lacks (`isMutualismActive`, `isDrone`/`isSpore`/`isFlea`); the last two
use `requestAnimationFrame` to respawn over several frames.

### startGame(isBuildRun, isTrainingRun) — run initialisation

392 lines in the JS, of which most is HUD and DOM. The gameplay: clearMap,
spawn the player, populate levels, reset all tech and guns, re-pick each gun's
fire method, zero the bot count and power-up counters, clear the flip state,
reset the level counters, and start at **0.25 health**, airborne.

FLAGGED and named individually: `m.resetSkin`, `m.setFillColors`,
`m.definePlayerMass`, `seededShuffle(level.constraint)`,
`input.endKeySensing`, the three draft choiceLogs, `isRecentlyShown`,
`isTextLogOpen`, `onTitlePage`, `level.isProcedural`, `level.isLowHeal`,
`mobs.maxMobBody` and the HUD builders — none of which exist in this port.

### Two build traps, both repeats

- The turn-100 include-order trap again: anything above bullet.c's line-291
  `#include "tech.h"` cannot see `tech`. Both new functions went to the end of
  the file.
- bullet.c is `#include`d into more than one translation unit, so a
  non-static helper added there is a MULTIPLE DEFINITION at link time. Test
  probes belong in headless_test.c, not in an included .c.

simulation.js 36 -> 42%.

---

## Turn 102 — the three vertexCollision flags were STALE, but hid a real bug

### The flags were wrong about what vertexCollision is

Three map turns (72, 75, 96) flagged `vertexCollision` as the boss's aiming
ray. It is not. Both of its callers in level.js are **level.laser's** `query()`
and `motionQuery()` — and this port already implements both via
`query_ray_nearest`, which gives the same nearest-hit answer.

The turn-72 note guessed from proximity (it sits near the boss code) rather
than reading the call sites. Two later turns copied that guess forward.

### The bug underneath

The motionQuery trigger was:

```c
if (!m.isCloak && seg_hits_player(f->where, f->size)) f->f2 = 480;
```

`seg_hits_player` only asks whether the player lies on the segment — so the
laser **armed through walls**. The JS gets occlusion for free because
`vertexCollision` returns the nearest hit across map, bodies AND the player:
with a wall between, `best.who` is the wall, so the laser stays idle.

Fixed with `laser_blocked_before_player()`, now shared by the trigger and
`laser_burn` so the two agree. Tests assert a wall between blocks, a wall
BEHIND the player does not, and that the arm-then-charge-then-fire sequence
still runs.

### clock's lighting, checked properly

`generateIntersectMap()` precomputes map-edge intersections so shadows cast
cleanly. It is rendering, not gameplay — the flag was right, and now says why.

**A flag is a claim, and claims age.** Three turns carried a wrong one because
each trusted the last. Re-read the source when clearing a flag, not the note.

---

## Turn 103 — the flag audit: 115 flags, not ~40

A machine inventory of every `NOT PORTED` comment across src/:

```
level.c 71   simulation.c 12   spawn.c 10   tech.c 10
player.c 5   powerup.c 3      bullet.c 2   mob.c 2      = 115
```

Bucketed by stated reason:

```
ctx/render    35      no-such-field 12
localStorage   3      audio          1
other         64
```

Of the 64 "other", 8 name a symbol that now exists in the C. Checking those
by hand rather than by keyword found one real defect.

### THE OPTIONS LIST: 21 call sites, all silently ignored

```c
/* NOT PORTED: the `options` parameter (a caller-supplied boss-name list).
 * No C caller passes one; see the turn-31 flag. */
```

"No C caller passes one" was true in turn 31 and FALSE ever since. level.js has
**21 call sites** passing `spawn.randomLevelBoss(x, y, [names])` — perplex,
zenith, dungeon and eighteen others. Every one was getting the tier-order pick
instead of its own boss set.

Added `spawn_randomLevelBossFrom()` with the JS's exact structure: past level
13 the list is ignored; at difficultyMode > 1 or levelsCleared > 1 it picks
from the list; otherwise a boss POWER-UP. `perplex` is wired to its seven
names; the other 20 sites are in unported maps and will use it as they land.

### The other seven were sound

`level.custom` boost queries (already driven by level_run_fields),
`unFlipCameraVertical`, `endKeySensing`, `setFillColors`, `definePlayerMass`,
`newLevelOrPhase`, `expand` — each names something genuinely absent.

### Method

A flag's TEXT is a claim about the world at the time it was written. Claims
about what "no caller does" or "no field exists" expire as the port grows.
Grepping each flag's named symbol against current C is cheap and found in one
pass what three turns of reading had missed.

---

## Turn 104 — dungeon ported (65%), deferred since turn 56 on a bad number

Extraction was clean first pass: **76/76 rects, 4/4 vertices, zero skips**.
Turn 56 measured it at 3048 map polys and 19,156 lines and raised
MAX_MAP_POLYS to 3200 (~1 MB) on that basis. The real figures are 76 and 2252.
It is a medium map and always was.

The turn-103 plan also called it "one of the 21 options-list callers". It has
**no boss call at all** — a second wrong claim about the same map, from a grep
that matched the shared draft-UI block rather than dungeon's own body.

### The wrecking ball

Five welded blocks at density 0.05, restitution 1.05, hung from (-3825, -975)
at stiffness 0.2 / damping 0.1, spun at a fixed -0.5 angular velocity. Both
primitives it needs — `body_add_compound` (turn 87) and `body_cons_pin_at` —
already existed.

It is driven by ANTI-GRAVITY: the force flips sign either side of x = -3825,
which is what keeps it swinging rather than hanging. Tests assert both
directions (-2.400 up, +2.400 down).

### The immunity-ordering trap, fifth site

```c
m.immuneCycle = m.cycle + m.collisionImmuneCycles;   /* JS order */
m_take_damage(dmg);                                   /* ...swallowed */
```

This port's `m_take_damage` carries an immunity guard the JS does not, so the
JS's order means the hit never lands. Reordered, as the 14 spawn.c sites were.
The test caught it: immunity set, health unchanged.

### A vacuous assertion caught in the same turn

`victim->health < h0` read `1.000 -> 1.000` and PASSED, because a fresh mob
absorbs a flat 1 without the float moving visibly. Rewritten to run 40 cycles
and assert kill-or-wound; now reads 0.996.

FLAGGED: the 1000 ms setTimeout widening the ball's collision mask once it
settles — no timer queue in this port.

Maps done: 62 of 72.

---

## Turn 105 — pool caps measured, not guessed: 700 KB saved and a silent bug found

`tools/pool_measure.c` loads all **87 map builders, eight times each**, at
difficulty 5 and 60, and records the high-water marks:

```
MAX_MAP_POLYS      peak   936  (ruins)           cap was 3200 -> 1280
MAX_BODIES         peak   312  (crimsonTowers)   cap was  700 ->  512
MAX_MOBS           peak   250  (final)           cap      512 (kept)
MAX_LEVEL_FIELDS   peak    53  (downpour)        cap       64 (kept)
MAX_BODY_CONS      peak   320  (crimsonTowers)   cap was  256 ->  512
MAX_POLY_VERTS     peak     9                    cap       20 (kept: shipMode)
```

### THE CAP THAT WAS TOO SMALL

`MAX_BODY_CONS` measured **at exactly 256 — its own cap**, which is what a
saturated pool looks like. Raising it temporarily to 2048 showed the real need
is **320**: crimsonTowers had been silently losing 64 of its tower constraints
since turn 75, because all three `body_cons_*` functions returned quietly on a
full pool. They now use `POOL_OVERFLOW_WARN` like every other pool.

**A pool measured at its cap has not been measured.** That is the tell.

### Memory

```
Poly     328 B x1280 =  410 KB   (was x3200 = 1025 KB)
PBody    560 B x 512 =  280 KB   (was x 700 =  383 KB)
BodyCons  72 B x 512 =   36 KB   (was x 256 =   18 KB)
TOTAL             726 KB   (was 1426 KB)   saved 700 KB
```

On a 3DS with ~32 MB usable that is a real fraction of the budget, and it came
from deleting a guess: turn 56 sized MAX_MAP_POLYS at 3200 for a dungeon it
measured at 3048 rects. dungeon builds 76.

A stale test asserted the same 3048 figure and had to be corrected; it would
have blocked any future shrink.

---

## Turn 106 — the full footprint: .bss 4008 -> 3438 KB, and a THIRD saturated pool

### The static breakdown (nm --size-sort)

```
  1432 KB  mob            <- 57% of .bss; a Mob is 4584 B, the largest struct
   840 KB  matterPairs
   690 KB  world
   192 KB  bullet
    61 KB  b    44 KB m    36 KB bodyCons    15 KB drawQ
```

### Play-only pools need PLAY to measure

Map loads never fill bullets, power-ups or mob constraints. The harness now
runs **240 real cycles per map with every gun firing**:

```
MAX_BULLETS      peak   95 (corridor)     512 ->  192
MAX_POWERUPS     peak   20                128 ->   64
MAX_MOB_CONS     peak   89 (commandeer)   640 ->  192
MAX_DRAW_QUEUE   peak   19/frame          600 ->  128
MATTER_MAX_PAIRS peak 2464 (under fire)   512 -> 3072
MAX_MOBS         peak  250 (final)        512 ->  320
```

### MATTER_MAX_PAIRS was DROPPING COLLISION PAIRS

It measured at exactly 512 — its own cap, the same tell as `body_cons` last
turn. Raised temporarily to 8000, the real need is **2464**: the broadphase had
been silently discarding pairs under load, so collisions were being missed in
busy levels. Third saturated pool found this way.

### A harness artifact, caught

`drawQ` also measured at its cap — but only because the RENDERER clears it each
frame and the headless harness never did. Sampling within the frame and
clearing after gives 19. **Measure what the real loop does, not what the
harness happens to do**; the difference here was 8000 vs 19.

### Net

.bss **4008 -> 3438 KB** (-570 KB) even after giving matterPairs 700 KB more.
Trimming `mob` from 512 to 320 slots alone returned 860 KB. On a 3DS with
~32 MB usable, the build's static footprint is now ~3.4 MB.

---

## Turn 107 — status effects verified complete; struct shrink DEFERRED

### Priority change, on request

Shrinking `Mob` (4584 B) is 3DS memory work, not conversion work. Per the
standing instruction to reach 100% conversion — and to stay easy to re-sync
with newer n-gon releases — it is deferred. Note that shrinking the struct
would also make future re-syncs HARDER: packed types and unions diverge from
the JS field layout, which is exactly what makes a field-by-field diff cheap.

### The three "low" status scores were an audit artifact

```
statusDoT   20%   statusSlow  50%   statusStun  50%
```

Reading all three against mob.js: every mechanic is already ported —
`applySlow`'s isIceMaxHealthLoss / isIceKill / boss-quarter-duration, the
0.94 drag, the stun's memory branch and its 0.0004 extra gravity, the DoT's
30-cycle beat, `isRadStackDamage`, and the `startCycle + 29` that stops it
ticking on application.

The missing constants are DRAW values (`255`, `0.9`, `40`, `12`, `16`) plus
duplicates the audit counts once per occurrence. **A per-method percentage
counts constants, not behaviour** — three functions at 20-50% were at 100%
behaviourally, which is the mirror image of turn 82's vacuous-test problem.

15 tests now assert each branch: the exact 0.94 drag ratio, the speed-1 floor,
a boss's shortened duration, both stun branches selected by `memory`, the
29-cycle DoT silence, and that an invulnerable mob takes no DoT status at all.

### Current footprint (unchanged this turn)

.bss 3438 KB, of which mob 1432 KB.

---

## Turn 108 — the audit was wrong twice; both fixed, and now self-checked

Turn 107 found three status methods reporting 20-50% while 15 tests proved
them complete. Two distinct scorer bugs:

### 1. Line-based classification vs multi-line draw calls

```js
simulation.drawList.push({          // <- only THIS line matches DRAW_RE
    x: ..., y: ...,
    radius: Math.log(dmg + 1.1) * 30,
    color: "rgb(255, 255, 255)",
    time: simulation.drawTime * 3
});
```

`drawList` is in DRAW_RE, but the call spans six lines and the classifier ran
per line — so `30`, `255`, `0.9` and friends went into the LOGIC set and were
scored as missing gameplay. Now tracks bracket depth: once a draw or DOM call
opens, the whole block counts as draw until it closes.

statusDoT 20 -> 50%, statusSlow 50 -> 86%.

### 2. Hoisted closures are unreachable in the call graph

The JS pushes an `effect()` closure inside the status object; the C hoists
that body into one shared `status_effect_tick`, invoked by the per-cycle loop.
There is NO call edge from `mobs_statusDoT` to the dispatcher, so a depth-2
graph closure can never see it — the pusher scores as if its whole effect body
were missing.

Added an explicit `COMPANIONS` table (3 entries) rather than loosening the
closure depth, which would over-credit everything. Structural JS->C shape
changes should be listed and auditable, not hidden in a threshold.

All three now read 100%, matching the tests.

### tools/audit_selfcheck.py

The measuring instrument needed its own test. It asserts: the three verified
methods read 100%; lore.js (no C file at all) still reports 0 ported, so the
fix did not simply inflate everything; and every COMPANIONS target exists in
some .c, so no entry is silently dead. **433 methods scored, all invariants
hold.**

### Project figures, corrected

```
gameplay present  408/462 = 88%   (was 86%)
logic fidelity          88%       (was 86%)
REAL CONVERSION    77% .. 87%
```

The movement is the measurement improving, not work landing.

---

## Turn 109 — normalLoop ported; a THIRD audit bug found

### The audit's return-type whitelist

```python
CFUNC = r'(?:void|bool|int|...|TechDef|FinalMode)\s*\**\s*([a-zA-Z_]\w*)\s*\('
```

A hardcoded list. `simulation_checkLineIntersection` returns `LineHit`, so it
read **NOT PORTED for eight turns** while sitting compiled in the binary.
Replaced with an identifier-shaped match excluding control keywords. Third
scorer bug in two turns; the self-check still passes (435 methods).

### normalLoop — the canonical cycle ORDER

The C had timeSkip's loop since turn 100 but no equivalent of the real
per-frame path, so nothing owned the order. That order is load-bearing:

- `level.custom()` runs BEFORE `mobs.loop()`
- `b.fire()` runs BEFORE `bulletRemove` / `bulletDo`, so a bullet fired this
  cycle is stepped THIS cycle, not next

A test fires a grenade and confirms it has already moved 32 units by the next
loop — that ordering, not just "a bullet exists".

Draw calls the JS interleaves (wipe, mobs.draw, m.draw, drawMapPath,
bulletDraw, drawCircle, drawCursor) are omitted: this is the headless path and
a renderer hooks the same points.

### An assertion I could not make honestly

`if (!m.isTimeDilated) mobs_loop()` — I tried three ways to observe the gate
from outside (mob movement, a per-mob cycle counter, mob gravity). **Each
measured 0 on BOTH sides**: a mob with no doFn and no ground contact is inert
either way, so the test would have passed vacuously whichever branch ran.

Removed it and said so in the source, rather than keep the green tick. A test
that cannot distinguish the two branches is not evidence, which is the same
lesson as the turn-82 mutation sweep.

simulation.js 42 -> 50%.

---

## Turn 110 — the camera cluster: one real method, three that do NOTHING

Reading all five before writing any:

```js
flipCameraVertical()   { }              <- EMPTY
unFlipCameraVertical() { }              <- EMPTY
restoreCamera()        { ctx.restore(); }
setupCamera()          canvas.width2, m.transSmoothX  -- view transform
setZoom()              simulation.zoom = canvas.height / zoomScale
```

**gravitron (turn 61) and interferometer (turn 90) were both flagged for
calling `flipCameraVertical`. Its body is `{ }`.** Two map turns carried a
flag for a no-op, and simulation.c carried a third. All now recorded in place
so the next reader does not re-investigate.

### translatePlayerAndCamera — the one with real gameplay

It TELEPORTS the player and drags their bots along. The detail that matters:
a bot further than 1000 units (1e6 squared) is not translated but RE-PLACED
beside the player with zeroed velocity — without that, a bot stranded by a
long jump chases across the map forever.

`positionPrev` is synced on every move. This port's integrator derives
velocity from the position delta, so teleporting without it would fling the
player (and every bot) at the jump distance per cycle.

Tests cover: near bot carried by the exact delta, distant bot re-placed within
200 units with zeroed velocity, `isTranslateBots = false` leaving bots alone,
and a non-bot bullet never touched.

FLAGGED: the mouseInGame/m.angle recompute (needs a live cursor) and
tech.wire's requestAnimationFrame segment reset.

simulation.js 50 -> 54%.

---

## Turn 111 — powerup.js 53 -> 100% presence; the classifier counted mentions

### Eleven *Text methods were filed as gameplay

```
gunText          5 lines  html  5  game  4
junkTechText     6 lines  html  5  game  8   <- more "gameplay" refs than html
cancelText      18 lines  html 14  game 10
```

Every branch of every one returns an HTML string. They read as gameplay
because their CONDITIONS reference `tech.` and `level.` — `junkTechText`
mentions gameplay symbols more often than markup ones while being pure markup.

**What a method RETURNS classifies it better than what it mentions.** Added
`_returns_only_markup()`: if every `return` yields an HTML literal, it is dom
regardless of keyword counts.

Two builders accumulate into a local and return that, so the return site
carries no HTML. I tried widening the regex, it did not match, and rather than
keep tuning it I listed those two explicitly — the same choice as turn 108's
COMPANIONS. An explicit verified list beats a clever pattern that might catch
real accumulators elsewhere.

### A bug in my own fix

`classify()` returns `(logic, draw, kind)`. The early return gave a bare
`'dom'`, which unpacked as three characters and printed every reclassified
method's kind as **"m"**. Caught by reading the output, not by the suite.

### Self-check extended BOTH ways

- the eleven *Text methods must NOT read gameplay (the fix holds)
- `powerUps.choose` MUST stay gameplay (the fix does not over-reach)

That second guard matters: `choose` has 5 innerHTML calls and 56 gameplay
references, and was misfiled as HTML in turn 99. A markup rule that swallowed
it would hide the most important method in the file.

### Result

powerup.js: 16/16 gameplay methods present, fidelity 96-100%. Its only
remaining gap is `choose`'s `1000` — the localStorage techHistory cap, flagged
in turn 99 and genuinely unportable.

PROJECT presence 92%, REAL CONVERSION 80..90%.

---

## Turn 112 — simulation.js 54 -> 62%; nine of eleven gaps are not gameplay

Content audit of all eleven remaining methods:

```
                       lines  ctx  html  game
clearTimeouts              5    0     0     0    window.clearTimeout
constructCycle            14    3     0     0    level-editor overlay
outputMapString           16    0     2     0    dev clipboard tool
restoreCamera              2    1     0     0    one ctx.restore()
setZoom                    3    1     0     0    <- PORTED
setupCamera                9    4     0    13    <- PORTED
testingLoop               34    1     0    14    debug loop
textLog                    6    0     3     1    innerHTML log
updateTechHUD             13    0     3     9    innerHTML icons
flipCameraVertical         0    0     0     0    EMPTY (turn 110)
unFlipCameraVertical       0    0     0     0    EMPTY (turn 110)
```

`testingLoop` differs from `normalLoop` only by wireFrame/cons/testing draws
and a `console.log` probe — nothing to port. Each of the nine is now recorded
in simulation.c with the reason, so this list is not re-derived a fifth time.

### setupCamera is NOT presentation

Its first two lines set `m.pos` — **the aim origin every gun fires from and
every homing mob targets**. It was sitting unported behind a name that reads
like a view transform. Now called from `normalLoop` at the JS's position
(after `m.look()`), with a test that stales `m.pos` to 99999 and confirms one
loop refreshes it.

The camera terms came with it: `canvasW2/H2/H` added to Simulation, defaulting
to 0 so the mouse-lead term degenerates cleanly in headless. A test checks the
0.8 lead factor with a real half-width set.

### An empty method reads as "gameplay"

The classifier files a 0-line body as gameplay because there is no draw or DOM
evidence to say otherwise. Both camera-flip stubs will keep appearing in this
list; they are documented rather than special-cased, since a future n-gon
release could give them bodies.

simulation.js 54 -> 62%. PROJECT 81..90%.

---

## Turn 113 — lore.js opened for the first time: 2 of 17 keys are gameplay

Deferred at turn 1 as "text/dialog, port last" and never re-examined. What it
actually is, measured:

```
localSettings            36    localStorage run history
speechSynthesis          11    Web Speech API
SpeechSynthesisUtterance  6
simulation.inGameConsole 15
ctx.                      0    <- it draws NOTHING
297 dialogue closures
```

The conversation is SPOKEN through the Web Speech API with a five-region voice
library (us/uk/au/in/ca), and which chapter plays comes from
`localSettings.loreCount`. Neither exists in C, so the 297 closures have no
behaviour to reproduce — they would be 297 empty functions. **The turn-1
dismissal was right, which makes it the only one of six that was.**

### The two that ARE gameplay

- `setTechGoal()` — `max(1, floor(8 - 1.5 * difficultyMode))`. Harder modes
  need FEWER techs before the next chapter: mode 1 wants 6, mode 5 wants 1.
  Tested across all five modes plus the floor at an absurd mode 50.
- `nextSentence()` — the guard is the gameplay: `m.alive && !isCheating`, so a
  conversation cannot be advanced past a death. Tested in all four
  combinations.

`techCount` is declared in lore.js and **never read anywhere in n-gon**. Kept
in the struct for 1:1 shape, with a test asserting it stays 0.

### The self-check caught its own stale assumption

It asserted "lore.js reports 0 ported; it has no C file" — true when written in
turn 108, false the moment this turn landed. It failed loudly rather than
silently passing. Invariant sharpened to: lore.js must report EXACTLY 2, and
`testSpeechAPI`/`unlockTesting` must never read 100%.

That is the behaviour wanted from a self-check: it broke because the world
changed, not because the fix was wrong.

PROJECT presence 93%, REAL CONVERSION 81..91%.

---

## Turn 114 — stinger: FOUR defects in a mob I "rebuilt" in turn 77

Turn 77 rebuilt stinger's CONSTRUCTOR from a fabricated one and called it
done at 38%. The audit's 15 missing constants were not measurement error —
they were its `do()`, which I never read. Four real defects:

| | had | JS |
|---|---|---|
| turn rate | `0.00004 * inertia` | **`0.00002`** — twice as sharp |
| anti-alignment nudge | absent | `if (abs(diff) > 2.8) torque += 0.0002 * inertia * rnd` |
| frictionAir | constant 0.03 | **`0.11 + 0.09*sin(cycle*flapRate - PI/2)`** |
| the spike | fixed tip at r*2.2, 0.04 dmg | a **RAY** of `400 - 100*rnd`, **0.003** dmg, OCCLUDED |

The nudge is the one that changes how it plays: without it a stinger pointing
away from the player circles forever at a fixed offset, because the c > 0.4
steering alone has a stable wrong equilibrium. A test measures 4.48 total
torque when badly aimed against **exactly 0.0000** when aligned.

The oscillating frictionAir means the mob SURGES on each wingbeat rather than
cruising — measured swinging 0.020..0.200.

The spike ray is occluded by map and bodies (the JS gets this from
vertexCollision returning the nearest hit, same as turn 102's laser). Tested:
unobstructed damages, a wall between blocks, beyond 2000 never fires.

stinger 38 -> 75%. spawn.js 75 -> 76%, presence 97%.

**A constructor rebuilt is not a mob ported.** Turn 77 checked 20 constructor
fields against the JS and moved on; the behaviour lives in do().

---

## Turn 115 — three more do() bodies; the same blind spot as stinger

### ghoster: a 7-line stub against a 30-line JS body

The C called `mob_cloak()` and stopped. The real behaviour:

- a SPEED CAP: above 6 it is damped to 0.8x, so a ghoster flung by an
  explosion does not keep its momentum
- after **600 cycles** it switches from seeing by DISTANCE to ALWAYS seeing
  the player — it can never be lost late in a fight
- alpha fades IN at `0.011 * CDScale` but OUT at a flat **0.05**: asymmetric,
  so it vanishes five times faster than it appears (tested 0.050 vs 0.010)

### bigSucker: it SHRINKS, which the C never did

`if (seePlayer.recall) grow to 75 else shrink to 5`, at 1.008 and 0.986. The C
had `mob_grow()` plus a hardcoded `eventHorizon = radius * 8`, so it never
shrank and its pull radius ignored the JS's independent scaling. Growing also
DROPS its shield. Tested 40 -> 75 -> 56.6 across the three phases.

### slicer: wired to the WRONG do()

The C set `doFn = slasher_swordWaiting` — the shared sword machine — so slicer
inherited slasher's approach entirely. Its own do() has:

- accelMag that SWITCHES with range: 0.0015 inside 500, 0.0004 outside
- a **TELEPORT FLANK**: beyond 500 and off cooldown it rotates its offset from
  the player by `300 / |sub|` radians — a fixed ARC LENGTH, so the angle
  shrinks with distance — picks a side at random, and jumps if the path is
  clear. Tested: moves exactly 300 units, keeps its 2000 range.

`pitcher3` has no do() of its own; its 47% is constructor constants only.

### Flagged (no C primitive)

`collisionFilter.mask` per mob (isBadTarget carries only the targetability
half), `Matter.Body.scale` on a mob hull, and `removeConsBB`.

ghoster 44 -> 69%, bigSucker 46 -> 69%, slicer 45 -> 68%.

---

## Turn 116 — spawn.boost was the WRONG THING ENTIRELY

### boost: a pickup where a ramp belongs

```c
void spawn_boost(double x, double y, double height) {
    (void)height;                                   /* <- thrown away */
    powerups_directSpawn(x, y, PU_BOOST, false, 0, false);
}
```

The JS lays a map WEDGE and an upward query region with speed
`-1.21 * sqrt(|height|)`. The C spawned a collectable power-up and discarded
the height. Every level.js caller passes one, so every boost pad in the game
was a floating pickup instead of a launch pad.

A test asserted `powerUpCount > 0 || live_mobs() > 0` — "boost produces
something" — and passed on the wrong thing for as long as it existed.

### shield: gate, spin and stacking

- `spawn.allowShields` was DECLARED but never CHECKED; maps that clear it were
  still getting shielded mobs
- the random `Body.rotate(rnd * PI)` and `torqueMag` were missing, so two
  shields on one mob sat in perfect phase
- `shieldCount` did not exist: a mob can carry several shields and each
  records its own index

### A fix that broke six unrelated tests

I called `spawn_constraintBB(mobIdx, targetIdx, 0.4)` for the shield's
trailing constraint. **It takes BODY indices, not mob indices** — passing mob
indices corrupted unrelated bodies and broke six bullet tests that had nothing
to do with shields. Reverted and FLAGGED: this port has no mob-to-mob
constraint, and shield_do() follows the target directly.

### spawnChance's missing constants are both non-gaps

```js
if (Math.random() < 0.1 + mob.length) false   // DEAD: computes and discards
```

No `return` — it has no effect, and reproducing it would only burn an rng
draw. The other is `localSettings.isHideHUD`, a localStorage preference. Both
recorded in place rather than left as a bare percentage.

spawn.js presence 97%, fidelity 77%.

---

## Turn 117 — addHealth ignored the tech that turns healing OFF

### The three 0% methods were snake_case, not absent

`addHealth`, `doCrouch` and `undoCrouch` read 0% because the C names them
`m_add_health`, `m_do_crouch`, `m_undo_crouch` — the audit's camelCase matcher
misses a name that snakes ACROSS a word boundary it did not predict. Not a new
audit bug: `m_do_crouch` is a legitimate C name. But two of the three had real
defects behind the false zero.

### isEnergyHealth: the whole body is inside the gate

```js
addHealth(heal) {
    if (!tech.isEnergyHealth) {        // <- the ENTIRE method
        heal *= simulation.healScale * (level.isLowHeal ? 0.5 : 1)
        ...
    }
}
```

That tech swaps the health bar for the energy bar, so healing must do NOTHING.
The C applied it unconditionally — every pickup and every regen tech was
healing a build that is not supposed to have health at all.

### Crouch dropped `* player.scale` and both side guards

```js
if ((playerHead.position.y - player.position.y) < 0)          // the GUARD
    setPosition(playerHead, { y: ... + 9.1740767 * player.scale })
```

The C had the constants exact but applied them unscaled and unconditionally,
so a grown or shrunk player's head detached, and repeated calls re-snapped an
already-crouched head. Tested: scale 2 gives exactly twice the offset
(18.348 vs 9.174), and a head already on the target side is left alone.

player.js methods 80 -> 91% presence.

---

## Turn 118 — bullet.js: most low scores were CALLEE ATTRIBUTION, two were real

First method-by-method audit of bullet.js's 74 methods. Unlike spawn.js, most
low scores here are NOT gaps:

- `targetedNail` (43%) and `targetedBlock` (40%) are faithful line-for-line
  ports. Their missing constants live inside `b_nail`, which they call.
- `soundBot` (54%) is a ONE-LINE spawner delegating to `b.bot`; its 13
  "missing" constants are that shared body.

**A method that delegates inherits its callee's constants in the JS but not in
the audit.** That is the mirror of turn 108's hoisted-closure problem: there
the C hoisted what the JS nested, here the JS inlines what the C factors out.

### grapple: tech.isReel gave no energy back

```js
if (tech.isReel && this.blockDist > 15 && m.immuneCycle < m.cycle) {
    const regen = 0.00113 * Math.min(this.blockDist, 800) * level.isReducedRegen
    m.energy += regen
}
```

`blockDist` was not tracked at all, so isReel builds got NOTHING from
grappling — the tech's entire purpose. A full 800-unit haul is worth 0.904
energy, a 50-unit one 0.0565, and under 15 it does not fire. All four tested.

### A rounded constant is a wrong constant

```c
bullet_set_density(self, 2.2 * tech.harpoonDensity);   /* JS says 2.11 */
```

4% more damage on every full-health harpoon hit, and a test asserted the
rounded value, so it was locked in. Both corrected.

bullet.js presence 97%.

---

## Turn 119 — the callee-attribution premise was WRONG, and I built on it

### What turn 118 concluded, and why it was wrong

Turn 118 said targetedNail/targetedBlock/soundBot were "faithful ports scored
against constants that live in their callees", and recommended teaching the
audit JS-side callee attribution. That came from a bad probe: a raw
`_scan_block` on the method, which stopped at a **DEFAULT PARAMETER's** brace:

```js
soundBot(position = { x: player.position.x + 50 * (Math.random() - 0.5), ... }, isKeep = true) {
```

The probe read the default object as the whole body and reported "0 lines".
`js_methods` handles this correctly — it reads **11250 chars and 28 of
soundBot's own constants**. The method is not a one-line spawner and never was.

I implemented the JS-side closure anyway. Every score went DOWN, because
crediting JS callees adds constants without giving the C side matching reach.
Reverted, with the reason recorded in the source so it is not retried.

**A tool that already exists is more trustworthy than a fresh probe.** The
probe disagreed with js_methods and I believed the probe.

### soundBot's real defects, found once it was read properly

```
mob_damage(&mob[j], damage / sqrt(mob[j].radius));    // JS: pow(radius, 0.33)
mob[j].velocity = v_scale(mob[j].velocity, 0.95);     // JS: 0.98
```

A CUBE root, not a square root. On a radius-60 mob that is 0.2589 of base
damage against 0.1291 — the C **halved every wave hit on anything large**,
while barely changing a small one (1.31x), which is exactly why it went
unnoticed. And 0.95 is four times the slowdown per hit that 0.98 is.

Both now tested at both ends of the radius curve.

---

## Turn 120 — drone 71 -> 94%: two whole mechanics behind "ports with powerup.c"

### The power-up grab was a one-line comment

```c
/* power-up seek/eat ports with powerup.c */
```

The JS grabs any power-up within ~141 units (20000 squared) — but not one it
would waste. Three exclusions, all now ported:

- a heal at over **94% health**, unless isOverHeal or isDroneGrab
- a field under isSuperDeterminism
- ammo when the player cannot use it: no guns, isEnergyNoAmmo, or already over
  the 20-round cap

Plus a 30-cycle age gate, so a power-up the player JUST DROPPED is not
snatched straight back. Every branch tested.

### isDroneRespawn had a comment claiming it was handled

```c
self->doFn = drone_dying;      /* isDroneRespawn gated */
```

Nothing implemented it. A dying drone EATS a nearby holdable block to respawn
itself: range scales with the block's mass (`70 + 30 * mass`), line of sight
required, and it costs 0.04 energy so a swarm cannot respawn forever. Tested
in all three states — no tech, tech with energy, tech without.

**"ports with X" and "X gated" are the two comment shapes that hid whole
mechanics here.** Both read like decisions; neither was.

bullet.js fidelity 81 -> 82%, drone 71 -> 94%.

---

## Turn 121 — the sweep found my OWN regression from two turns ago

### The deferral-comment sweep

42 hits for `ports with | gated | handled in | lives in | comes from | done in`.
Most in headless_test.c are descriptive ("the gated elevator"). The real
signal was **13 "ports with X" claims** in bullet.c and mob.c.

Every one of the 11 symbols they name EXISTS NOW:

```
isSecondShot isMissileFast isPhononWave isMissileSide isSpawnBulletsOnDeath
isSporeFollow isDroneRadioactive isFoamPressure extraHarpoons isExponential
m.isCloak
```

"Ports with that tech" meant *when the flag is declared*. Every flag was
declared; none of the gated branches were ever written.

### mob.c: the cloaking field did nothing

```c
!query_ray_hits_map(...)
/* && !m.isCloak — cloak field ports with player fields */) {
```

LIVE in mob.js, commented out in the C — and `m.isCloak` has existed for 80+
turns. **Every mob using seePlayerCheck could see a cloaked player.** Fixed;
tested 0 vs 128 recall, cloaked vs not.

### TURN 119 FIXED THE WRONG FUNCTION

Chasing the second `sqrt` site revealed there are TWO wave systems with TWO
conventions, both already correct in C:

```
bot_waves_do         soundBot   bullet.js:5341  pow(radius, 0.33)  damp 0.98
wave_doLongitudinal  wave gun   bullet.js:6810  sqrt(radius)       damp 0.95
```

Turn 119 believed `wave_doLongitudinal` was soundBot's loop. Its Python fix
asserted on the damp line first, FAILED, and aborted before writing — so the
`sqrt -> pow` change never landed. I then applied only the damp change by
`sed`, turning a correct 0.95 into a wrong 0.98 in the wave gun.
**Reverted.** Had the full script succeeded, it would have broken the wave gun
twice over.

### Test [240] was vacuous

It computed `v_scale(v, 0.98)` and `pow(60, 0.33)` ITSELF and checked its own
arithmetic — it never called bullet.c, so it passed before, during and after a
change to the wrong function. Rewritten to drive a real soundBot. I then tried
to assert the exponent through a big/small damage ratio; it measured 0.055
against a predicted 0.44, because hit COUNT differs as well as per-hit damage.
Rather than tune that until it agreed with me, it is removed and the exponents
are recorded as verified-by-reading.

### Worklist: nine gated branches never written

bullet.c:600 isSecondShot, 2309 isMissileFast, 2659 isPhononWave, 2739
isMissileSide, 2981 isSpawnBulletsOnDeath, 3092 isSporeFollow, 3535
isDroneRadioactive, 3583 isFoamPressure, 3978 extraHarpoons, 4219
isExponential. Plus 3617 block-holding hand-off and 4345 tech-pool reroll.

---

## Turn 122 — bullet.c mutation sweep: 93 gameplay functions are never executed

### The tool corrupted the source, then got fixed

bullet.c is `#include`d by 12 units, but only bullet.c compiles its
implementation (the rest `#define BULLET_INTERFACE_ONLY`), so a body mutation
changes bullet.o alone and the turn-82 pre-compile trick applies.

**The first run was killed by the time limit mid-mutation and left
`if (1) return;` inside src/bullet.c.** The old design wrote the mutation into
the real file and restored it afterwards; anything that interrupts between
the two corrupts the tree. Caught by grepping for the marker before doing
anything else.

`tools/mutation_sweep.py` now compiles a COPY in /tmp with `-Isrc`, never
opens the real file for writing, and checkpoints after every mutation. The
source md5 (`1950d3b1...`) was checked after every batch and never changed
across all 234 mutations.

### Result

```
234 void functions  ->  covered 126 (111 assert-fail + 15 crash)
                        VACUOUS 108 = 93 gameplay + 15 trivial + 0 draw-only
```

**46% of bullet.c can be deleted with the suite still green**, against 9 of
176 for spawn.c. The largest untested:

```
harpoon_rail_do 59   drone_radio_do 55   wave_doLongitudinal 51   b_plasma 45
flea_do 44   isowave_fn 37   plasmabot_do 36   needle_do_base 29   ...
```

### This explains turn 119

`wave_doLongitudinal` was on the vacuous list. Turn 119 changed its damp from
0.95 to 0.98, and nothing noticed because **nothing ever called it**. The test
written that turn to "cover" it computed the arithmetic itself.

Test [243] drives the real gun path — `isLongitudinal` on, fire, run the gun's
do() — and measures the damp at 0.9500. Then the check that makes a test worth
having: reintroducing turn 119's exact change in a copy makes it FAIL at
0.9800. A test that has never been seen to fail has not been shown to work.

The other 92 are listed in `tools/bullet_vacuous_turn122.txt`.

---

## Turn 123 — two untested functions, two defects each, and two tests that lied

Taking the top of the turn-122 vacuous worklist, with one rule: **every new
test must be seen to FAIL on a copy with the defect reintroduced.** That rule
caught two of my own tests this turn.

### b_plasma — a FABRICATED damp line

```c
who->velocity = v_scale(who->velocity, v_mag(...) > 3 ? 0.4 : 0.7);
if (v_mag(who->velocity) > 2.5) who->velocity = v_scale(..., 0.75);   // not in JS
```

There is no `2.5` anywhere in bullet.js's plasma(). It damped every fast mob to
0.3 instead of 0.4, so the torch pinned mobs far harder than in n-gon. Also:
the muzzle offset dropped `* player.scale`, and the jitter used /5 and 4
segments where the JS uses /10 and 8. Test [244] pins 0.4 and 0.7 exactly; the
reinserted line fails it at 0.3000.

### flea_do — an invented fallback and a missing tech branch

At `Dy = 0` the JS divides by zero: `-0.06*Dx / sqrt(0)` is +/-Infinity, which
the clamp turns into a FULL-STRENGTH hop. The C invented a `/ 10` fallback — a
weak creep. And `tech.isSporeFollow`'s player-targeting (hop toward the player
when no mob is in view) was absent entirely.

### THE TWO TESTS THAT SURVIVED THEIR MUTANTS

My first [245] PASSED against both defects put back:

- **Mutant A** (the `/10` restored): the mob was 400 away, where `/10` gives
  Vx = 2.4 and ALSO saturates the 0.07 cap. I was measuring the clamp, not the
  formula. Fixed by moving the target to Dx = 8, where `/10` gives 0.048 and
  stays under it. Now fails at 0.003816.
- **Mutant B** (isSporeFollow deleted): a flea at rest hops LEFT three times in
  four, because `velocity.x > 0 ? 1 : -1` is -1 at zero. I had put the player
  on the left, so the random hop agreed with the answer I wanted — and my
  "33/40 left" was that bias, not steering. Fixed by putting the player on the
  right and requiring 20/20. Now fails at 2/20.

**Both tests read as correct and passed on correct code.** Only reintroducing
the defect showed they could not see it. Without the mutation check, both
would be green assertions guarding nothing.

bullet_vacuous_turn122.txt: 92 -> 90 remaining.

---

## Turn 124 — mob.c and player.c swept: bullet.c's 46% is NOT an outlier

`tools/mutation_sweep.py` now finds the implementation region by any
`#ifndef <X>_INTERFACE_ONLY` guard (it was hardcoded to bullet), or the whole
file for a standalone unit like player.c. Source md5s unchanged across every
mutation; no markers left in any file.

```
            vacuous   gameplay  trivial  unreferenced
spawn.c      9/176  =  5%        -        -        -        (turn 83)
player.c    16/85   = 19%       12        1        3
bullet.c   108/234  = 46%       93       15        0        (turn 122)
mob.c       26/50   = 52%       22        4        0
```

**mob.c is worse than bullet.c.** Half of the core mob behaviours — wing,
curl, springAttack, search, drift, hoverOverPlayer — can be deleted with the
suite green. spawn.c is the exception, and only because turns 76-116 wrote
spawner-by-spawner tests; nothing did the same for the shared mob AI.

player.c's 3 unreferenced functions are dead C code (nothing calls them), a
separate finding from untested.

### mob_search — faithful, just never run

Correct against mob.js line for line; untested. One recorded subtlety: the JS
targets `map[i].position` (a body's AREA centroid) and the C averages
vertices. Identical for rectangles, which is nearly every map piece; not for
irregular polygons. Test [246] fails 3/4 with the function disabled — the
fourth ("a tracking mob does not search") correctly passes, since it guards
the OPPOSITE defect.

### m_holding — the held block did not turn

52 lines, never run, because no test ever picks up a block. Its mechanics were
present except `Matter.Body.rotate(holdingTarget, 0.01 / mass)`: a held block
turns slowly, light ones faster. Added; `rotate()` moves angle AND anglePrev so
no spin is injected. Test [247] fails 5/5 with the function disabled and 2/5
with only the spin removed.

Worklists: tools/mob_vacuous_turn124.txt (21), player_vacuous_turn124.txt (11),
bullet_vacuous_turn122.txt (90).

---

## Turn 125 — six mob.c functions: four had defects, two were correct

| function | result |
|---|---|
| mob_wing | correct (ray tip `radius * 2.05` matches); only untested |
| mob_hoverOverPlayer | identical to the JS; only untested |
| mob_curl | **two defects** |
| mob_springAttack | **a whole missing branch** |
| mob_drift | **zeroed velocity on every blink** |
| mob_blink | **same defect, with a comment asserting the opposite** |

### mob_curl

The JS skips any item with `isNotHoldable` (static props must not orbit a
vortex), and damps MOB BULLETS by 0.97 against 0.95 for everything else, so
enemy shots keep more speed through the vortex. The C did neither. Rewritten
without its macro; tests pin 10.3 and 10.1 exactly.

### mob_springAttack's blind branch

When a spring mob cannot see the player, the JS turns it at lookTorque and
casts a 3000-unit ray along its facing every `seePlayerFreq * 4` cycles,
anchoring one of its two springs (a coin flip) to whatever map or body it hits.
That is how spring mobs crawl along walls. The C had no `else` at all.

I first passed `checkBodies = false`; the JS casts against `[map, body]`.
Caught by re-reading before testing.

### mob_drift and mob_blink: "translate: no velocity" is backwards

Both set `positionPrev = position` after teleporting, zeroing velocity.
mob_blink's comment justified it: `/* translate: no velocity */`. But
`Matter.Body.translate` moves positionPrev by the SAME delta, so velocity
SURVIVES — a blinking mob carries its momentum through the jump. Both fixed.

### The turn-119 failure mode, caught this time

My first drift fix aborted: its anchor string occurred TWICE (blink and drift
are near-identical), so the `count == 1` assertion refused the edit and nothing
was written. The build and tests then ran on unfixed code — and the new test
failed with "KEEPS its velocity (0.000)", measuring the unfixed defect. In
turn 119 the same abort went unnoticed because that turn's test was vacuous.
Here the test was real, so the abort was visible. Fixes are now anchored on
each function's own header.

Every change has a mutant that fails exactly its own assertion.
mob_vacuous_turn124.txt: 21 -> 15.

---

## Turn 126 — every tech's remove() checked against its effect(): 21 C bugs

### The probe

`tools/tech_probe.c` walks all 544 techs the way giveTech/removeTech do —
effect(), count++, remove(), count = 0 — and diffs the whole `tech` struct,
naming fields via a generated offset table (`src/tech_fields_gen.h`, 449
fields). 412 techs change state when taken; the question is which ones fail
to undo it.

First run: 32 left state behind. Every one was checked against tech.js:

```
C BUGS (generator dropped plain statements as "not translated")    20
  7 bots + Klemperer rosette  - `xBotCount -= this.count` + respawn
  8 junk refunders            - addJunkTechToPool's return was DISCARDED,
                                so remove() could never give the junk back
  railgun (harpoonDensity), diffraction grating + collimator
  (beamSplitter), nanoparticles
FAITHFUL (n-gon's own remove() leaves the same field)               11
  7 with an EMPTY JS remove(); brainstorming x2 and diffuse beam
  (fields JS remove never resets); infrared diode (JS sets #f02, not
  the #f00 default)
FLAGGED                                                              1
  heuristics fireRate - JS restores via a this.totalRate array
```

### Two worse defects found on the way

- **Majorana fermion's effect was ABELIAN GROUP's code** —
  `tech.isImmunityDamage = true`, copied from the function below it. Taking
  Majorana granted the 3x damage-while-immune bonus and none of its own
  behaviour. Now an empty, flagged stub: doing nothing is less wrong than
  doing another tech's thing. Its real effect (DOWN-press invulnerability
  ephemera) is unported.
- **Klemperer rosette built ONE orbit-bot, not three.** The JS loops 3 times;
  the generator kept the loop body once.

### A crash that grep called green

The first build of the fixes SEGFAULTED before the first check. `grep -c
FAIL` printed 0 — a crashed run has no FAIL lines. Cause: `tech_reset()` calls
every remove() at startup, and collimator's remove calls
`b.guns[11].chooseFireMethod` unconditionally, as the JS does; in C that
pointer is NULL until b_init(). Guarded. **Judge by exit code** (turn 83) —
now done for every run.

### An order-dependent test, caught

Test [250] found 14 leaks in the suite where the probe found 12. strange
attractor and martingale have remove() bodies gated on `m.alive` that
DELIBERATELY change state (removing strange attractor grants +0.11
duplication; martingale may re-give itself). The probe ran with m.alive
false, the suite had left it true. The test now PINS m.alive = true and the
RNG seed, documents both as faithful, and gives the same answer on repeat.

[250] fails if any tech outside a 14-entry documented list leaks, and if any
documented one stops leaking (so the list cannot rot). Reverting a bot fix, a
junk refund, or Klemperer's loop each fails it, naming tech and field.

### Sweeps this turn

```
level.c      36/271 = 13%        powerup.c  9/30 = 30%
simulation.c 11/32  = 34%        tech.c     107/120 SAMPLE = ~89% (83-95%)
```

tech.c's figure is a seeded sample of 120 of 1112 (`--sample`). Most of those
are one-line flag setters; [250] now exercises every effect/remove pair, so
the next tech.c sample should read far lower — worth re-running.

**Measured after [250] landed** — the SAME seeded 120-function tech.c sample:
107 -> 68 vacuous, i.e. ~89% -> ~57% (95% interval roughly 48-66%). One
table-driven test closed about a third of tech.c's gap. What remains is mostly
effect bodies whose state is outside the `tech` struct (m.*, b.*, spawned
power-ups), which [250] does not diff.

---

## Turn 127 — the remove() check widened to player and gun state: 16 more C bugs

`tools/tech_probe2.c` and test [251] diff `m` (130 fields) and `b` (11) across
every tech's effect()/remove() round trip, with field tables generated into
`src/mb_fields_gen.h`. 39 effects touch player or gun state; 31 left some
behind. Checked against tech.js, one by one:

```
C BUGS  16  — the generator dropped every m.* and b.guns[] statement, and
              every recompute call:
  m_set_max_health        tungsten carbide
  m_set_max_energy        overcharge, zero point energy, expansion
  m_setFieldRegen         time crystals
  chooseFireMethod        pulse (C cleared the flag TWICE, never re-picked)
  damageReduction /= k    nitinol 0.5, tessellation 0.6, Zenos 0.3,
                          quantum immortality 0.7
  gun ammo/pack restores  spin-statistics, irradiated drones, cavitation,
                          compound lens, ideal gas law
  others                  acoustic levitation, negative friction, posture,
                          spherical harmonics, mechatronics, heuristics
FAITHFUL 14 — n-gon's own remove() leaves the same fields
FLAGGED   1 — nitinol's jumpForce: JS remove() calls m.resetSkin(), unported
```

(Counts overlap: some techs had a bug fixed AND remain on the faithful list
for a field n-gon itself leaves.)

### n-gon is not symmetric, and the port must not "fix" that

- **ideal gas law**: effect `ammoPack *= 6`, remove `ammoPack /= 8`. An n-gon
  bug; kept 1:1 and documented as such in [251].
- **acoustic levitation**: the remove loops `count` times subtracting
  `120 * count` each pass — 120*count^2 total. Kept 1:1.
- **compound lens / spherical harmonics**: remove HARD-SETS 0.7854 and 1.6
  rather than restoring the 0.78 / 1 defaults.

### The random multipliers

mechatronics and heuristics roll a random multiplier per pickup and store it
in a JS array (`damageSoFar`, `totalRate`) that remove() divides back out.
The C threw the rolls away. A per-tech running PRODUCT carries the same
information and is now kept.

### A deviation I introduced and removed

I wrote spin-statistics' restore as `if (count > 0 && guns[SHOTGUN].have)`.
The JS matches guns BY NAME with no held check. Removed before testing.

### Order dependence, again

[251] found 14 leaks where the probe found 15: tungsten carbide heals through
m.addHealth, which clamps to maxHealth, so its visibility depended on health
left over by earlier tests. The test now pins `healScale = 1` and health at
half, and gives identical results across runs.

### A mutant that survived, correctly

Removing `m_setFieldRegen()` from time crystals looked uncaught — but the
regex had cut the EFFECT's call, not the remove's. Without its recompute the
effect never changes fieldRegen, so there is nothing to leak. Retargeted at
the remove's call, [251] catches it naming `m.fieldRegen`. Also caught:
tessellation, spin-statistics, pulse.

### Measurement

The seeded 120-function tech.c sample: 68 -> 65 vacuous. Small, because only
39 effects touch m/b at all. What remains changes state OUTSIDE all three
diffed structs — spawned power-ups, mobs, simulation/level — or nothing.

---

## Turn 128 — the blind spot: 86 tech effects that DO NOTHING

### Why [250]/[251] could not see them

Both tests ask "does remove() undo effect()?". An effect that does nothing
passes that trivially — there is nothing to undo. A tech could be completely
non-functional and both would stay green.

`tools/tech_inert_probe.c` asks the other question: after effect(), did
ANYTHING change across tech, m, b, simulation, level, powerUps, and the live
counts of power-ups, mobs, bodies, bullets, level fields and ephemera?

**101 of 544 C effects changed nothing. 86 of those have gameplay statements
in their JS effect** — about one tech in six was silently non-functional:
the power-up techs (research, ammo, heals, boost), the damage-multiplier junk
techs, and dozens more. The generator marked each skip "DOM/ctx/ephemera/
complex"; 301 functions carry that marker, and 191 of them skip something
gameplay-shaped.

### Fixed (13)

- `m.damageDone *= this.damage` family: dark patterns (1.3), strange loop,
  null hypothesis, arms trade, externality, ectomy (1.1), Hilbert space (3) —
  effect AND matching remove divide.
- power-up techs: research (8, +4 per pick), ammo and heals (10, +7), field
  coupling, energy. `this.value` lives on the JS tech object for the session
  and is not reset by a new run, so a per-tech static is the faithful copy.
- mass-energy equivalence: see below.

FLAGGED rather than guessed: `random` (its `damage: 0` is set somewhere my
block scan could not bound reliably) and `boost` (`spawnCount: 0`, likewise).

### Correcting turn 127

Turn 127 put mass-energy equivalence on [251]'s faithful list because "the JS
remove leaves health". That came from a TRUNCATED read. The full remove sets
`m.health = max(min(maxHealth, energy), 0.1)`. Ported, and [251]'s documented
reason rewritten.

### Test [252], a ratchet

Listing ~70 known-broken techs as "documented exceptions" would bless them.
Instead [252] asserts every turn-128 fix does something, and that the inert
count never rises above 81. Porting an effect lowers it; breaking one fails.
Emptying dark patterns, research or Hilbert space each fails BOTH checks.

### Order dependence, a third time — and a real question

[252] saw 89 inert in the suite against 81 standalone. Cause: earlier tests
leave the EPHEMERA pool at its cap of 48, so spawnDelay's push fails and the
power-up techs look inert. The push warns loudly on overflow, so it is not
silent — but turn 106's pool measurement never covered ephemera, and whether
REAL PLAY reaches 48 is unmeasured.

Worklist: tools/tech_inert_turn128.txt (66).

---

## Turn 129 — 12 more tech effects ported; the checking instruments corrected twice

### tools/tech_js.py — exact per-tech extraction

Brace-matching from the `{` that opens a tech's object bounds it exactly.
Turn 128's forward scan ran 3257 lines past `random`'s end. random and boost
now resolve to 38- and 39-line objects.

### Ported (12 were empty in the C)

random, boost, polariton, ionization energy, interest, Unified Field Theory,
robotics, manufacturing, circular symmetry, re-research, return, marginal
utility. Plus reinforcement learning's REMOVE, which was missing.

**random and boost are draft-screen slot machines.** Their values are
re-rolled by a setTimeout loop in descriptionFunction every 333/100 ms while
the draft is open; the player gets whatever was showing on click. This port
has no draft screen, so the value stayed at its declared 0 — and `random`'s
effect would have ZEROED the player's damage. One draw from the same
distribution at pickup is the faithful translation; documented as such.

**n-gon quirk kept:** Unified Field Theory's remove is guarded by
`this.count > 1`, and maxCount is 1 — so n-gon NEVER undoes the frequency
doubling. Ported 1:1.

### Four I claimed empty were not

sintering, stun, placebo and reinforcement learning's EFFECTS were already
ported; they read inert only because a fresh reset holds no gun, no mob, no
tech, or (placebo) the 7% roll missed. A sintering mutant failing an OLDER
test exposed it. My "this effect was EMPTY" comments on them were false and
are corrected. stun did change: it now skips dead mob slots — the JS mob array
holds only live mobs, the C one keeps dead slots.
**Before calling an inert effect empty, read its previous C body.**

### Instrument fix 1: techList[].frequency is state

Unified Field Theory and reinforcement learning change ONLY tech frequencies,
which neither [252] nor the probe diffed. Both now do.

### Instrument fix 2: one seed for 544 techs is fragile

[250]/[251]/[252] seeded the RNG once for the whole loop, so each tech's
random outcome depended on how many draws EARLIER techs made. Porting
robotics/manufacturing (random bots) flipped martingale's coin. Now reseeded
per tech: a tech's randomness depends only on itself.

### Instrument fix 3: byte-compare is wrong for doubles

Reseeding exposed heuristics "leaking" fireRate: `x / r * r` landed one ULP
from x — and JS does the identical IEEE ops. `src/fields_gen.h` now carries a
per-field `isDouble` flag; doubles compare with a 1e-12 relative tolerance,
pointers and ints stay exact (a tolerance on reinterpreted pointers would HIDE
real changes, since nearby addresses differ by a tiny relative amount).

**This dissolved turn 127's nitinol flag.** Its "jumpForce leak" was one ULP:
n-gon's setMovement does not depend on isNitinol, so there was never anything
for resetSkin to undo. Removed from [251].

### Also fixed in my own work this turn

- a CHECK inside placebo's 2000-draw loop inflated the suite to 4710 checks;
  now counts violations and asserts once
- "return" read inert in the suite only: startGame's test left
  simulation.clearNow true; now pinned false

Inert ratchet: 81 -> 69. Worklist: tools/tech_inert_turn129.txt (54
gameplay-shaped, 16 browser-only; some are state-dependent, not missing).

---

## Turn 130 — the 54 sorted; an integer-division bug; 7 more effects ported

### Sorted by the C body, not the name

Of the 54 "gameplay-shaped" inert effects: **40 had an empty C body** (truly
missing), **14 had code** and read inert only because a fresh reset holds no
gun, mob or tech. Checking the C body first is what turn 129 lacked.

### ad hoc: `1 / 6` is 0 in C

```c
if (trnd() < 1 / 6)   /* integer division: 0 — never true */
```

The whole cascade (1/6, 1/5, 1/4, 1/3, 1/2) was dead, so ad hoc gave ONLY
research — never a gun, tech, field, heal or ammo. A tree-wide sweep for
integer-literal division found no other live case (the rest are comments,
strings, a whole-number cycle macro, or already double via M_PI). [254] checks
all six outcomes land near 1/6 — the JS cascade makes them exactly equal —
and reverting the fix reproduces the bug precisely: 3000 of 3000 research.

### Ported (7)

harvest, swap meet, discount, probability, Born rule, zeitgeist,
level.nextLevel(). discount GIVES three junk techs and its JS remove is empty,
so it joins [250]'s documented list.

**n-gon quirk kept:** probability filters with `!tech.tech.isLore` — a
property of the ARRAY, always undefined — so lore techs are never excluded.

### Deferred, with reasons

- `research.expend(n)` — needs changeRerolls plus isResearchDamage and
  isResearchHeal, none of which exist in the C. A proper sub-port, not a line.
  Blocks UAV swarm, indistinguishable particle, quintessence.
- `bounce` — physics hard-codes player restitution to 0.
- `wall jump` — the jump sensor's size is not a field.
- `what the block?` — m.throwBlock is not a swappable hook.

### The worklist, sorted (tools/tech_inert_turn130.txt)

```
14  state-dependent (C has code)       24  browser/render only
 8  need a missing primitive            4  deferred (setInterval/rAF)
 2  faithfully inert at reset          12  NOT YET CLASSIFIED
```

The 12 unclassified were filed browser-only by turn 129's regex and have not
been read yet — labelled as such rather than guessed.

Inert ratchet: 69 -> 64.

---

## Turn 131 — research.expend / changeRerolls ported; convertBotsTo was destroying bots

### The machinery

`powerups_research_changeRerolls(amount)` and `powerups_research_expend(n)`
are now in powerup.c, 1:1. The C had neither: every site edited
`researchCount` directly, so the techs that hook research changes never fired:

- **peer review** — x1.02 damage per research SPENT
- **clinical peer review** — a heal per research spent
- **frequentist** — 47% refund of each research spent (measured 469/1000)
- **perturbation theory** — ejects itself once research exceeds 1

All five flags ALREADY EXISTED in tech.h and were set by their techs; nothing
ever acted on them. The research pickup, both death-avoid sites, salvo,
manufacturing, Klemperer rosette and black hole now go through the functions.

### Two invented clamps removed

salvo and black hole clamped research at 0. expend never goes below 0 anyway;
changeRerolls has NO floor — in n-gon, black hole leaves 1 research at -3.
The first test called changeRerolls directly, and a mutant restoring black
hole's clamp SURVIVED it. [255] now calls black hole itself.

### b.convertBotsTo was DESTROYING the player's bots

```c
b_zeroBotCount(); b_clearPermanentBots();
/* tech-pool reroll (tech.tech[] / giveTech) ports with tech.c */
```

It wiped every bot and converted NONE — the "ports with" deferral shape from
turn 121, missed because it lives in bullet.c, not tech.c. Found by the UAV
swarm test reading missile 0, nail 0. Ported 1:1: remove each held bot tech
counting copies, clear, give the target tech that many times, run its effect
for each remaining permanent bot.

### Three claims of mine corrected this turn

1. **"isResearchDamage / isResearchHeal don't exist in tech.h"** (turn 130) —
   wrong. That grep was piped through `head -3` and I read the truncation as
   absence.
2. **"powerUps.ejectTech is not in this port"** (written this turn) — wrong.
   The grep allowed only void/int return types; it returns bool. isRerollHaste
   is now ported.
3. **"indistinguishable particle waits on research.expend"** (turn 130) —
   wrong name (it is "particles") and wrong dependency (it does not use
   expend). Ported anyway.

**A grep that finds nothing is a claim about the grep.** Two of three
mistakes were absence claims from over-narrow searches.

### Also caught in my own tests

- frequentist read 64/1000: the power-up pool caps at 64 and my loop reset it
  above 100, never reached
- the research pickup test called powerups_onPickUp (bookkeeping) instead of
  powerups_pickup_effect (the dispatcher)

### Still deferred

tech.isRerollBots (fabrication) and quintessence — requestAnimationFrame loops.

---

## Turn 132 — every deferral note in src/, checked against current code

38 notes across 8 files (bullet 16, powerup 7, spawn 5, mob 4, player 3,
engine/level/tech 1). Full status: tools/deferral_notes_turn132.txt.

### The pattern that matters

Ten notes say "ports with that tech". **All ten techs are ported and set their
flag** — so the player can pick the tech, and the gun branch it should enable
is simply absent. salvo, liquid-propellant, sympathetic resonance, AIM-9
Sidewinder, necrophage, flagella, irradiated drones, pressure vessel, smelting,
exponential growth.

### Fixed

- **irradiated drones** — the drone gun IGNORED the flag and kept firing
  ordinary drones, though b_droneRadioactive existed. Ported 1:1 including the
  far longer cooldowns (25 vs 3 standing, 45 vs 4 crouched).
- **flagella** — a spore that searched and found nothing now seeks the player.
  This needed a THIRD lockedOn state: the JS starts `undefined` and a failed
  search sets `null`; follow fires only on `=== null`. The C used -1 for both,
  so a new spore would chase the player before ever looking. -2 now means "not
  yet looked". Mutant restoring -1: a fresh spore points straight at the
  player (cos 1.000).

### Two of my own claims this turn were wrong — caught BEFORE editing

1. "Every new worm homes on mob[0]" — the line-number lookup returned two
   matches (prototype and definition), the shell errored on them, and I read
   the wrong region. b_worm does set lockedOn. The empty automated scan was
   right and my manual reading was wrong.
2. "The final boss's motionLaser is gated off" — it was switched ON in an
   earlier turn; only the comment above the #define still said otherwise.

### Also caught in a test

"Before searching, a spore does not chase the player" was first asserted as
force.x ~ 0 — but the wiggle has an x part too. Then as a y:x ratio above 5,
which read 4.0 because the wiggle angle depends on each spore's random offset.
The behaviour is defined by DIRECTION: cosine to the player is 0.241 before a
search and 0.9996 after.

### Deferred with a specific reason

isExponential needs a count of map bodies a drone's POLYGON overlaps
(`Matter.Query.collides(this, map).length > 1`); physics.c has only point,
ray and rect queries, and a circle or bounds stand-in would be an
approximation, not a port. The note now says exactly that instead of "ports
with that tech".

---

## Turn 133 — four tech branches ported; five more defects found beside them

### The four

- **salvo** (isSecondShot): fires every OTHER held gun with ammo, spends
  ammo the same way, keeps the LONGEST resulting cooldown, switches back. The
  note said it "ports with simulation.switchGun" — which has existed since
  turn 100.
- **AIM-9 Sidewinder** (isMissileSide): one missile each side, single shot
  and volley.
- **necrophage** (isSpawnBulletsOnDeath): when foam's host dies it bursts
  into 1-2 smaller foam aimed at live mobs within 1000.
- **pressure vessel** (isFoamPressure): firing stores charge; releasing the
  trigger bursts it out 0.75 per shot every other cycle, then a cooldown.

### Five defects found reading the code around them

1. **Cavitation had never done anything.** Its tech wrote `.knockBack`
   through b_guns_setKnockBack; the foam gun READ `.aux1` — and
   chooseFireMethod reset aux1 to 0.0005 on every call, which the JS never
   does. Measured now: 2.2x the recoil (expected 2x, 0.001/0.0005).
2. **Railgun on 2x-ammo levels.** The JS spends a second round when
   `name !== "harpoon" || tech.isRailGun`; the C kept only the name half.
3. **isAmmoFoamSize** — foam's `+12` radius under 300 ammo was missing.
4. **Foam muzzle** dropped `* player.scale` (as crouch did, turn 117).
5. **The missile volley.** Three differences: the first missile flew
   IMMEDIATELY (the JS rAF loop fires on count % 6, i.e. the 6th frame);
   direction and push were recomputed from current aim on every launch (the JS
   fixes them at trigger time); and the queue decremented ONCE per launch
   where Sidewinder launches two — a mutant restoring that fires 6 missiles
   for a 3-missile volley.

### The mutation check caught its own tooling

Two of eleven mutants never ran: the DELAY anchor `m.cycle + 6` also appears
in missiles_do, the uniqueness assertion refused it, and the script stopped
before writing either file. The loop then printed nothing for them — which
reads like a pass. Re-anchored on unique text, both are caught. **A mutant
that produced no output has not been checked.**

Remaining "ports with that tech" notes in bullet.c: see
tools/deferral_notes_turn132.txt (liquid-propellant, sympathetic resonance,
smelting, exponential growth).

---

## Turn 134 — powerup.c: two INVENTED effects, a duplication roll that ignored most techs

### Casimir.random — the hook seven pickups end with

`tech.isCasimirRandom` was set when picked and never read. Each call now
either drops energy to 0.001 (25%) or, below max, sets it to 4x max. Added at
the end of Casimir, coupling (twice), boost, research, heal and ammo.

### Two effects the C had MADE UP

- **Casimir**: the C did `energy = min(maxEnergy, energy + 0.4)` — in n-gon
  nowhere. The JS raises MAXIMUM energy by 0.1 x largerHeals via
  healMaxEnergyBonus, adds the same to current energy unclamped, and with
  isCasimirHealth raises max health too.
- **ammo**: the C gave `ceil((r+r)*0.5 + ammoPack)` — additive and near
  CONSTANT (~28 for the nail gun). n-gon gives `ceil((r+r)*ammoPack*coupling)`
  (2..53 over 400 draws), with ammoCap as a fixed REFILL, isScarcity's 14
  extra rolls for an empty gun, isAmmoForGun feeding only the held gun at
  double, and the coupling bonus for the standard and pilot-wave fields.
  Every ammo pickup in the game gave amounts n-gon never gives.

### The duplication roll

powerups_spawn rolled against the RAW `tech.duplication`. The JS calls
duplicationChance(), which also sums stimulated emission, power-up vanish,
duplicateChance, field duplication, mass production and more — all ignored at
spawn. tech_duplicationChance() already existed and was correct; it just was
not called. Measured with stimulated emission alone: 393/2000 (~20%).

### Also ported

Grand Unified Theory (a gun or field becomes 8 couplings; a coupling
becomes 2), isDupEnergy, over-heal (excess healing -> max health), heal
overflow (> 0.2 comes back as a smaller orb; the JS defers one frame, noted),
and heal brake — an ephemera capping the speed of mobs APPROACHING the player
(1, or 3 shielded). Ephemera gained a `double dcount`: the JS count is
fractional (`0.5 * count + 1020`) and a long would truncate it.

### My tests, caught by their mutants

- The heal-overflow check compared power-up counts, but pickup REMOVES the
  picked orb — so "no overflow" and "replaced" both read 1 -> 1. Now checks
  the survivor is a new, smaller orb (size 40, not 60).
- The ammo check asked only `ammoPack < max <= 2*ammoPack`. The invented
  near-constant formula (28) passed it. A formula is identified by its
  SPREAD: now both tails must show.
- Three mutants printed nothing yet were caught all along (exit 1): my
  extraction range stopped at the next line starting `[`, and inGameConsole
  prints `[console] ...` lines. **Check exit codes; a range over prose can
  truncate the evidence.**

### Deferred, with reasons

pseudoscience lives in research.use — the draft RE-ROLL, not ported. Lie
group's mergedList is declared as one double. dupExplode needs
isPowerUpsVanish's per-frame expiry.

### Found for next turn

The boss power-up spawn carries a note for four more techs — all four are
ported and set their flag: isAddRemoveMaxHealth, isResearchReality, isBanish,
isCouplingNoHit.

---

## Turn 135 — the boss drop: four techs and the final-level guard

`powerups_spawnBossPowerUp` runs at every boss death — 34 call sites across
spawn.c and level.c. Two gaps closed:

- **The final level.** n-gon wraps the entire drop in
  `if (level.levels[level.onLevel] !== "final")`. The C dropped everywhere.
  A mutant removing the guard drops 24 power-ups on the final level with three
  of these techs held, where n-gon drops none.
- **Four techs** that are ported and set their flag, but whose drop was a
  "port with those techs" note:
  - isAddRemoveMaxHealth — +1 tech, +2 research, +3 heals
  - isResearchReality — +6 research (delayed)
  - isBanish — +4 research, or +2 above difficulty mode 2
  - isCouplingNoHit — +9 couplings (delayed)

[259] checks each count exactly, draining the delayed spawns through the
ephemera pool, and both isBanish branches. Every mutant fails exactly its own
check (swapping isBanish's 2 and 4 fails both branch checks).

powerup.c has three deferral notes left, each with a named blocker: Lie
group's mergedList, powerUpStorage across levels, and dupExplode.

---

## Turn 136 — the tech draft, the re-roll, pseudoscience — and four harness defects

### The draft was never ported

effect_tech / effect_gun / effect_field skipped the draft and granted a random
pick ("draft UI pending"). The draft is real game logic behind its UI, and
the tech draft is now ported 1:1 (powerups_techDraft): a frequency-weighted
pool (ceil(frequency) entries — checked in Node), choice count from
extraChoices / pilot wave / cancel / determinism / fewerChoices, banish, the
recently-shown drop, retain, junk cards, and the bot / mass-production /
gun-or-field extra cards. n-gon QUIRK kept: removeOption decrements the
no-duplicates count once per REMOVED ENTRY, not per tech.

Deliberately separate: `powerups_draft_autoPick()` is the stand-in for the
player's CLICK — labelled as not n-gon logic; a draft screen replaces it. The
re-roll (`powerups_research_use`) re-deals WITHOUT picking — if dealing and
picking were one step a re-roll would grant a second tech. pseudoscience's
first two re-rolls add junk instead of costing research.

### n-gon's seeded generator, checked against Node

`Math.hash` (Math.imul, `>>>`) and `Math.seededRandom` (LCG 9301/49297/
233280) ported with exact int32/uint32 semantics. Four hashes — two NEGATIVE
— and a six-value sequence match values produced by Node 22 itself: the first
piece of this port verified against n-gon's runtime rather than a reading of
its source. The draft picks with it; the same seed deals the same draft.

### Four defects in the tooling, found this turn

1. **The Makefile ignored headers.** A header-only edit left a STALE binary
   ("Nothing to be done") — so a broken TechDef layout (fields inserted
   mid-struct, shifting all 544 positional rows) first built "clean". Headers
   are prerequisites now, and the recipe compiles only `.c` files. Shipped
   zips were always clean-room built, so no shipped state was affected.
2. **Stack corruption.** `query_ray_nearest` writes Vec2 edge endpoints; five
   call sites declared them `int` — one line, `Vec2 hit; int e1, e2, kind,
   idx;`, which I wrote in turn 102 and copied into turns 114 and 125. Every
   call wrote 12 bytes past each variable. Invisible under `-w`; found by a
   note in a warning-enabled build. All five fixed; zero mismatches remain.
3. **Test pollution by swap meet.** [250]-[252] call every tech's effect;
   swap meet flips isJunk on ALL techs, and tech_reset() reads isJunk rather
   than restoring it (as n-gon's resetAllTech does). Every later test ran with
   539 techs at frequency 0 — and within those loops, every tech after swap
   meet was measured on a corrupted pool. They now snapshot and restore the
   whole tech table per tech. The ratchet held at 64 on the clean pool.
4. **A non-discriminating check.** "Recently-shown techs are not dealt again"
   passed with the mechanism DELETED: with ~222 eligible techs a fresh deal of
   3 almost never repeats anyway. Rebuilt on a pool of exactly 6, where the
   next draft must deal exactly the other 3.

Next: the gun and field drafts.

---

## Turn 137 — the gun and field drafts; the suite now counts its own checks

### Both drafts, 1:1

All three power-up drafts now deal like n-gon; only the player's click is a
stand-in (powerups_draft_autoPick). Differences that matter:

|                 | gun                              | field                          |
|-----------------|----------------------------------|--------------------------------|
| options         | every UNHELD gun                 | fields 1..10 except the current |
| clamp           | min(total, options) — CAN be 0   | max(1, min(total, options))    |
| opens when      | options, or NOT superdeterminism | options, or an extra bot card  |
| bot card filter | no recently-shown check          | no recently-shown check        |

The recently-shown drop in both is `if (options.length - 1 < total) break` —
it never leaves fewer than `total` options. The old field pick could install
field 0 or the CURRENT field; the JS offers neither. startGame now clears
isRecentlyShown on guns, fields and tech (flagged "draft UI" in turn 101).

One edge handled but UNREACHABLE today: a field draft with no options still
draws `Math.seededRandom(0, 0)`, advancing the seed. With 11 fields there are
always at least 9 options, so it cannot happen in current n-gon.

### Two weak checks, caught by mutants

- The field recently-shown check drew 2 of 10 — with the mechanism deleted it
  passes ~62% of the time, and the mutant survived. Now: a 4-card deal from 9,
  where chance alone gives no repeats ~4% of the time.
- The gun draft had no recently-shown check at all. Now: 4 unheld guns, so
  the next deal must be EXACTLY the other 2.

### The check count was measured badly

CHECK prints to stdout, block-buffered into a pipe; warnings go to
unbuffered stderr. Under `2>&1` a stderr write could split a PASS line, and
the total — measured by grepping PASS/FAIL lines — moved by one. Turn 136's
"2917" was very likely 2918; earlier turns' counts may be off by one or two
the same way. Fixed both ways: stdout is line-buffered, and the suite counts
its own checks and prints `CHECKS RUN: N`. That number is the one reported
from now on.

---

## Turn 138 — built once with warnings on: 590 warnings, three real bugs, one confirmed larger gap

First full build with `-Wall -Wextra` read end to end (590 warnings from one
translation unit). Categorized before touching anything:

```
544  missing initializer  -- benign: two new bool fields added turn 136
                              landed mid-struct-array; trailing fields
                              zero-init correctly (isRecentlyShown/
                              isMassProduction both want false as default)
 10  format mismatch      -- REAL (see below)
  8  fabs(long)           -- benign: long->double is exact at game magnitudes
  6  incompatible pointer -- REAL (see below)
  1  array-bounds         -- REAL (see below)
 11  unused function      -- 9 benign leftovers, 2 REAL wiring bugs,
                              1 REAL missing implementation (flagged, not fixed)
 10  misc (unused var, unused label, misleading-indentation)  -- benign
```

### Fixed

1. **Memory corruption.** Six calls in test [236] (turn 115) passed a `Mob *`
   to `grapple_force_return_probe(Bullet *self)`, which writes
   `self->doFn = grapple_return` at Bullet's doFn OFFSET (1000) into an
   object that is actually a Mob. That offset lands inside `Mob.nVerts` (an
   int, unrelated to anything the test reads) — harmless THIS time, but a
   `Bullet*` write through a `Mob*` is real corruption regardless of what it
   happens to hit. All six removed; suite count and result unchanged (2933),
   confirming nothing depended on the corrupted value.
2. **Five UB format strings.** `%f`/`%d` against `long` fields
   (`invulnerableCount`, `Ephemera.i2`) is undefined behavior in a varargs
   call — the boolean CHECK result was computed separately and unaffected,
   but a FAILING one of these would have printed garbage. Fixed to `%ld`.
3. **An unguarded stack array.** `spawn_centipedeBoss`'s `idxOf[2][32]` is
   fixed-size; `gridX`/`gridY` are runtime parameters with no check against
   that capacity. Every current caller passes safe values, so this was never
   live, but nothing stopped a future caller overflowing the stack. Clamped.
4. **hopMother never laid an egg.** `hopMother_do` (a correct, dedicated
   implementation reading `delay`/`randomHopFrequency`/`randomHopCD` —
   exactly the fields the constructor sets) sat unused; the constructor wired
   the generic `hopper_do` instead. Comment above it even said "Rebuilt" —
   a past turn wrote the real function and wired the wrong one.
5. **hopsploder never exploded on hit.** `hopsploder_onHit` (mob_explode at
   3x mass) was never assigned to `me->onHit` at all — not mis-wired, simply
   missing. Both confirmed by reading the JS pattern (delay/frequency fields
   match hopMother_do exactly) before fixing, not by assumption.

Both fixes are covered by [262]. A first attempt to write the hopMother fix
was silently discarded: a Python script asserted on TWO edits in sequence,
the second assertion failed on a wrong guess at surrounding text (an em-dash
where I'd typed `--`), and the exception fired before the file was ever
written — so the first, correct edit was lost along with the second. Caught
by re-testing rather than trusting the "success" of the first assert.

### Investigated, found benign

`blinkBoss_do` (6-line stub) vs `blinkBossReal_do` (20 lines, live): the live
one is the correct, complete implementation. Same for `spawnerBoss_do` vs
`spawnerBossReal_do` — but see below, BOTH turned out wrong. `build_chain` /
`chainHead_do` (labelled for centipedeBoss/roundwormBoss/tendrilBoss/
tubeWormBoss) are dead: those bosses build their worm shape via a changing
polygon outline (`vertexCount`/`buildRing`), not linked chain segments — a
different, valid technique, not a missing one.

### Found, NOT fixed — flagged for next turn

**Neither `spawnerBoss_do` nor `spawnerBossReal_do` matches spawn.js.** Read
directly from spawn.js (lines 2154-2251): the real mob starts ASLEEP (checks
status only), switches PERMANENTLY to an awake behavior on first sighting the
player, wakes every sibling sharing its spawnID at that moment, and while
awake runs `alwaysSeePlayer` (not the distance-gated `seePlayerCheck` both C
candidates use) plus a repel/attract clustering force between siblings within
40/240 units. Its `onDeath` counts surviving siblings by spawnID and drops
the boss reward only from the LAST one; both C candidates use the generic
`boss_onDeath`. Both C versions instead invented a "periodically spawn more
mobs while alive" behavior that does not exist anywhere in n-gon's
spawnerBoss — that spawn call is real, but lives in `onDeath` under a
different mechanic entirely (`tech.deathSpawns`). This is not a case of a
correct implementation existing unused; the correct implementation has not
been written. Full JS read and recorded above for the next turn to port from
directly.

---

## Turn 139 — spawnerBoss ported for real: asleep/awake, sibling wake, clustering, last-cell death

Read the full function fresh from the current spawn.js upload (lines
2154-2251) rather than trusting last turn's transcript, to be certain nothing
was missed. It matched exactly.

### What was wrong before

Both prior C candidates (`spawnerBoss_do`, unused, and `spawnerBossReal_do`,
live) invented a "spawn more mobs periodically while alive" behavior that
exists NOWHERE in n-gon's spawnerBoss. That spawn call is real, but it lives
in `onDeath` under `tech.deathSpawns` — an entirely different mechanic.

### What it actually does, now ported

- **Starts ASLEEP.** `doFn = spawnerBoss_do` only calls checkStatus and
  watches for `seePlayerRecall`.
- **Wakes PERMANENTLY on first sighting**, and at that instant sets
  `seePlayerRecall = 1` on every sibling sharing its spawnID (stored in the
  existing `buffID` field — no new field needed).
- **Awake (`spawnerBoss_doAwake`)**: `alwaysSeePlayer` (not the
  distance-gated `seePlayerCheck` both old candidates used), `checkStatus`,
  `attraction`, and every `seePlayerFreq` cycles a repel force under 40 units
  or an attract force beyond 240 against OTHER awake siblings — a plain
  neighbour (not `isSpawnBoss`) contributes nothing to this term, though
  `attraction()` itself still pulls toward it as it does toward anything.
- **onDeath**: counts surviving siblings by buffID; only the LAST one drops
  the boss power-up and adjusts `tech.deathSpawnsFromBoss`; every other cell
  suppresses its own body/power-up drop. Then an UNCONDITIONAL death-spawn
  burst, `min(12, spawns * ceil(rnd * difficulty * spawns))` — a mutant
  removing the cap spawned 319 mobs.

**n-gon quirk kept 1:1**: the death-spawn velocity sets `y` from
`this.velocity.x` a second time, not `.y`. Confirmed character-for-character
against the upload before deciding to keep rather than "fix" it.

`spawnerBossReal_do` (the wrong live version) removed outright rather than
left as a second orphan next to the new correct one.

16 new tests, each checked against a mutant that breaks exactly the behavior
it guards: the awake switch, sibling wake-up, sibling-only force filtering,
last-cell death gating, and the spawn cap. All fail as expected; source
unchanged afterward.

Suite: 2938 -> 2954.

## Turn 140: liquid-propellant, sympathetic resonance, and time dilation

**Liquid-propellant** (`tech.isMissileFast`, bullet.js:2200 and :2313). The C
note mentioned only the second explosion, but the tech is two ephemera. The
**thrust** ephemera (`missile_thrust_fn`, 40 cycles) multiplies the missile's
velocity by 0.7 every frame for 37 cycles, braking it nearly to rest, then on
the last three locks on (`tryToLockOn` at count 2) and pushes 0.07*mass toward
the target, or along the heading. The **second blast** (`missile_secondBlast_fn`,
35 cycles) explodes at count 15, twenty cycles after the missile ends, at
1.7x (isMissile2ndExplode) or 0.8x its size.
The JS ephemera holds the bullet OBJECT, which lives on detached after removal,
so `!this.who` never fires and its pushes land on nothing. C bullets are
removed with an ordered memmove, so a LATER bullet shifts into the missile's
slot. The ephemera therefore finds its missile by unique id (`bullet_by_id`)
and ends when it's gone; test [264] catches index-based lookup.

**Sympathetic resonance** (`tech.isPhononWave`, bullet.js:6730 and :6812). Of four JS
sites, isoWave360Solo and soundBot were already ported; both wave-gun variants
(one C function, `wave_doLongitudinal`) were missing. A struck mob emits a new
wave one level deeper; the gun cooldown is 8*(1+depth). The directional wave
aims at the nearest other live, targetable mob within `end - 30*depth`, else a
random angle, with halfArc 0.27.
JS writes `position: mob[j].position`, a reference to the position object
Matter mutates in place, so the wave FOLLOWS its mob and freezes once the mob is
gone. `Wave.followMob/followGen` reproduce that using the slot's `generation`
counter, so a reused slot isn't followed. `wave_fire360` memsets its wave, so
it must set followMob = -1 explicitly, or it would follow mob 0.
Found on the way: both variants end at `end - 30*resonanceCount` (bullet.js
:6768 and :6867). The C applied that only to the 360 wave; invisible until now,
because resonanceCount was always 0.

**Time dilation was never real.** n-gon has no `simulation.isTimeDilated` (0
hits in every JS file; `m.isTimeDilated` has 67). The C read that stub in ten
places: the main loop's mobs_loop and b_bulletDo gates (x4), gravity, the
cluster, starburst and fire-flower ephemera, the wave gun and the isoWave. It
was only ever set false, so the time-dilation field froze nothing. All ten now
read `m.isTimeDilated`, and the stub field is deleted. physics.c also wrapped
mob-player contact in the gate; engine.js:314 gates only bullet-vs-mob damage,
so the gate was split.

Process note: the first attempt at the liquid-propellant edit failed its third
assertion and wrote nothing, because the b_missile tail also ends
grenade_vacuum. Multi-edit scripts now check every anchor before writing any.

## Turn 141: C-only fields, Higgs mechanism, hydraBoss, removeConsBB

**C-only field sweep** (`tools/c_only_fields.py`). Lists every field read on
n-gon's global objects (simulation, m, tech, b, level, powerUps) that never
appears in the JS. 50 hits; most flatten nested JS objects (`m.hole.isOn` ->
`m.holeIsOn`, `powerUps.boost.endCycle` -> `powerUps.boostEndCycle`). Real
problems:
- `tech.isFloatFire` (never set): the fire-method selector. See Higgs below.
- `tech.isSlug`, `extraMaxEnergy`, `m.harmonicRadius2`, `m.fieldMeterColorHue`:
  declared, never used. `tech.isFloatFire` is deleted; the rest are harmless.
- `level.isVerticalFlipLevel`: written, never read. `level.fallLeft/Right` and
  `tech.isSlink` still need checking against the JS (next turn).

**Higgs mechanism was inverted.** bullet.js:9 selects `b.fireFloat` for
`tech.isFireMoveLock`: fire anywhere, and holding fire pins you in place
(velocity (0, -55*mass*g), force cleared). The C selected `b_fireNotMove`, the
JS's commented-out branch (fire only while still, grounded and settled). The
tech's text reads "you can't move while firing"; the port made it "you can't
fire while moving". Test [169]'s fireNotMove block is now labelled as a unit
test of that still-defined function; test [265] covers Higgs.

**hydraBoss rewritten 1:1** (spawn.js:5715). The C built fixed straight arms at
spawn (arm count from difficulty, 22-unit steps, radius 10, stiffness 0.05) and
never grew more, and an older invented `hydraBoss_onDeath` sat unused. The JS
boss grows a NEW arm each time a health quarter's 60-cycle invulnerability
ends: `floor(29 - 20*health)` nodes curling 0.3 rad per node with spacing
24*0.9^i, radius 14, a flutter head at the tip, first two nodes tied to the core,
stiffness 0.08. An arm whose head dies dies whole; the core's death kills every
arm mob. `targets` and `tendrilHeads` live in `hydraState` as (slot,
generation) pairs.

**mob[mob.length - 1] is not mob[mobCount - 1].** JS appends every new mob.
C's `mobs_spawn` reuses dead slots, so "the mob just spawned" can be anywhere.
`mobs_lastSpawnIdx` now records it. 127 other `mobCount - 1` sites and 7
`spawn_constrain2AdjacentMobs` callers still assume appending. They're correct
at level start (no dead slots), and wrong for anything spawned mid-fight.
Planned fix: a ring buffer of recent spawn slots, so "k-th most recent" means
what the JS means.

**removeConsBB ported into mob_death** (mob.js:1206, :1492). JS death() deletes
every mob-to-mob link touching the dying mob and sets a SHIELD partner's do()
to death. The C kept the links and skipped them while an end was dead. Once a
slot was reused, the link revived onto an unrelated mob. With the fix removed,
test [266] segfaults.
Also: death randomizes power-ups only if `tech.collidePowerUps &&
this.isDropPowerUp`; the C dropped the second half.

## Turn 142: mob[mob.length - k] under slot reuse

JS appends every new mob and splices a mob out once it's removed, so
`mob[mob.length - k]` is the k-th most recent spawn still in the array. C's
`mobs_spawn` reuses freed slots, so `mobCount - k` named whatever sat in the top
slots. That's correct only when nothing has been freed, i.e. at level start.

**Spawn history** (mob.c): a 1024-entry ring of (slot, generation) in spawn
order. `mob_recent(k)` walks back past entries whose slot was removed or reused
and returns the JS answer (or -1). `mob_spawnMark()` / `mob_spawnedSince(mark,
j)` replace the "save mobCount, scan upward" pattern. `mob_arrayLength()` is JS
`mob.length`. `mobs_reset` clears the history, since generations restart.

**Routed**: 133 `mobCount - E` lines (spawn.c 116, level.c 14, mob.c 1, tech.c 2)
and 37 multi-line `if (mobCount)` guards around them; the two loops over ALL
mobs (mob.c, tech.c) are correctly unchanged. `spawn_constrain2AdjacentMobs`
and `spawn_constrainAllMobCombos` now match the JS line for line.
Per-site: centipedeBoss (`mobCount <= base` returned early whenever a cell reused
a slot, so mid-fight it built ONE mob of sixteen); orbitals (`orbBase + j`);
four grid bosses (caterpillar, myriapods, larva, mayfly: IDX macros are now
`meArray[r*cols+c]`, valid because each cell spawner makes exactly one mob and
shields are off); zombie (`mob.length > 1`); dojo boss index.
Test [267] builds centipede and caterpillar on a crowded array with freed slots
and requires the links, mapped back to spawn order, to equal a fresh build.

**Reconstructions found, not yet rewritten** (routed only, behaviour unchanged):
- roundwormBoss / roundwormBoss4 rings. The JS links constrain2AdjacentMobs(num-1,
  loop) and ties `this` to four specific nodes; the C ties every node to the
  mob below the group.
- dojo TacticalBoss (level.js:35656): a custom 10-gon with modes and a
  learning minion spawner. The C runs a random level boss instead.

**Dead invented code deleted**: build_chain, chainHead_do, powerUpBoss_onDamage,
blinkBoss_do, orbitalBoss_do, spawn_targetedBlockThrow, spawn_laserMineDrop.
None exists in the JS, and nothing called them. `level.c subway_checkGate`
(a labelled partial port, also uncalled) was kept for the subway rewrite.

## Turns 143–144: mobs fell through the map (shared pair id); pair pruning

**Every mob had id 0** except snake heads. The engine keys each mob's map
contact pair by (-2, mob id), so all mobs shared ONE MPair: each frame only
the last mob to touch the map was resolved, and the rest fell through.
Measured with three mobs dropped onto one floor: two fell (y ~ 1150, still
falling), one landed. No test had two mobs on the map at once. Fix: mobs_spawn
assigns `me->id = ++mobs_nextId` (one counter, as Matter's Common.nextId);
snake heads' mob_next_id uses the same counter.

**Pairs were never pruned.** matter_pairs_begin marked pairs inactive and
nothing removed them, so the table only grew; at MATTER_MAX_PAIRS (2464)
matter_pair_for returned NULL and new contacts were dropped. The shared id
had hidden this. Matter 0.18 Pairs.update splices every pair not confirmed this
step (unless one body is static and the other asleep; n-gon sleeps neither),
right after the detector. `matter_pairs_prune()` does that, keeping list order,
which is the solver order.

Test [268]: three mobs rest together; one pair per resting mob; ids unique
including snake heads; pairs of departed mobs pruned; 300 mobs landing and
leaving keep the table at peak 1; prune keeps confirmed pairs in order with
their state. The first churn check dropped its mobs from too high, so none
touched the floor (peak 0) and it couldn't tell pruning from none. Fixed to
spawn overlapping the floor and to require all 300 contacts.

## Roundworm reading (turn 143, for the rewrite)
- roundwormBoss (spawn.js:2864): 7-gon, radius 20, vertices rotated by PI;
  its sword is defined but the `this.sword()` call is COMMENTED OUT
  (:3047-3049), so it never swings. It steers toward fireDir, and a tip ray
  of length 350-70*rand hits the player for 0.003*damageScale (vertexCollision
  over map, body and, unless cloaked, playerBody and playerHead). frictionAir is
  0 at spawn and set to 0.11 in do().
- onDamage at each quarter: 90-cycle invulnerability, accelMag = -|accelMag|,
  and every ring node (isSoftBoss && same softID) dies without dropping. When
  invulnerability ends: accelMag = |accelMag|, and a new ring of
  segmentNumber + 30 - floor(30*threshold) nodes at radius ringRadius +
  floor(200 - 200*threshold). While invulnerable, velocity *= 0.5.
- ring(num, r): num-1 softBody nodes around a centre r toward the player,
  each invulnerable, dr 0, mask player|bullet|body (no map), velocity 30 in
  a random direction; constrain2AdjacentMobs(num-1, 1, loop); `this` tied to
  mob[len-1], [len-2], [len-num+1], [len-num+2].
- onDeath: every ring node dies without dropping, then the boss power-up.
- roundwormBoss4 (:3173): 5-gon, radius 22, not rotated, dr 0.1, accelMag
  0.002, invulnerability 120 without thrust reversal; do() uses attraction()
  and swings its sword when the player is within 500, in sight, and not
  immune; while invulnerable, velocity *= 0.93 and delay++. Ring grows by
  +40 nodes / +266 radius.
- Needed primitives: per-mob collisionMask (4 gates: engine and fallback map
  contact, mob-player, bullet-mob; also finishes the ghoster/snakeBody/
  spawnerBoss notes), vertexCollision including m_torso_poly/m_head_poly, a
  Mob.sword function pointer, and the rotation (negate local[]).

## Turn 145: per-mob collisionFilter (mask + category)

`Mob.collisionMask` / `Mob.collisionCategory`, default `MOB_DEFAULT_MASK`
(player|map|body|bullet|mob) and `CAT_MOB`, as mobs.spawn. Matter collides a
pair iff (A.mask & B.category) && (B.mask & A.category). Gates:
- mob vs map, engine.c and the physics.c fallback: `MOB_HITS_MAP`, using the
  map's fixed mask (level.js:1467: no mobShield, so shields never touch map);
- mob vs player: `MOB_HITS_PLAYER`, using the player's DEFAULT mask
  (player.js:34). player.js changes the player's mask at 12 sites; not ported;
- bullet vs mob: the mob's mask only. bullet.js sets bullet masks at 22 sites
  (the other half of this pair); not ported.
- mob-body and mob-mob pairs don't exist in the C engine; bits are stored.
Before this, nothing had a mask: shields, orbitals, mines, dark matter, the
train and snake bosses all dealt contact damage and hit walls.

`tools/mask_sites.py`: all 89 JS assignments; 76 on mobs. Ported: 58
spawn-time sites (47 automatically after each `if (!me) return;`, the rest by
hand: WIMP, snakeBoss, shield, wire parts, pulsar/quasar) plus categories
(mobBullet, mobShield, body, 0), ghoster's reveal/hide switches and the final
boss's boulder. pulsarBoss/quasarBoss had `(void)isNonCollide;`: the
parameter was discarded; it now selects bullet|player.

NOT ported, with reasons:
- sneakBoss, sneaker, sneakyStriker, sniper, mortar runtime masks (10 sites):
  their cloaking is a reconstruction. `mob_cloak` cites "spawn.js cloak()",
  which doesn't exist; each JS mob has its own inline logic, and sneakBoss_do
  has no cloaking at all. Rewrite batch.
- mantisBoss babies (3 sites): the C keeps its strikers in a local array, so
  onDeath can't release them as the JS does. Needs a persistent babyList.
- finalBoss orbitalNoVelocity (1 site) and hallucinationMob (1): not ported.
- roundworm rings (2): with the roundworm rewrite.

Harness: 24 `(Mob){...}` literals now carry the default mask and category.
Test [269]: the first player-contact checks compared health, but a tier-0 mob
in that state has damageScale 0, so they passed or failed regardless of the
mask. They now test the pair itself (the pass sets m.immuneCycle).

## Turn 146: the player's collision mask (tech.isIntangible)

`m.collisionMask`: default body|map|mob|mobBullet|mobShield (player.js:34),
set in m_spawn and restored in m_setHoldDefaults (:3498). The metamaterial
cloak with tech.isIntangible (:6438) sets it to `map` only while cloaked and
back to the default otherwise. Each frame while cloaked it drains energy for every
mob in Query.region(mob, player.bounds): 0.004 + 0.0005*difficultyMode unless
unblockable, plus 0.015 + 0.001*difficultyMode for a shield, each only while
energy > 0. `m_bounds` is Matter's compound bounds: torso, head (moves on
crouch), jump sensor and head sensor. MOB_HITS_PLAYER now reads m.collisionMask,
so an intangible player has no pair with mobs, mob-bullets or shields.
Before this, the tech set its flag and nothing else. Test [270].

Of player.js's 12 mask sites, 3 are the player's own (above). The held block
(`m.holdingTarget`, `that`: 7 sites) is a block and already has a mask in C.
The bots' masks while intangible (:6380/:6391) are bullet-side: next.

FOUND, not fixed: the C has NO player-versus-block collision. The player only
senses blocks under its feet (query_rect_body_index for standingOnBody). In
n-gon, blocks push the player and the player pushes blocks.

## Turns 147–148: bullet collisionFilter

`Bullet.collisionMask` / `collisionCategory`. Default in bullet_next =
fireAttributes (bullet.js:338): category bullet, mask
map|body|mob|mobBullet|mobShield. Gates:
- bullet vs map (engine.c detector and physics.c fallback): `BULLET_HITS_MAP`,
  two-sided against the map's fixed mask (so category 0 never meets the map);
- bullet vs mob (damage pass): two-sided, mob.mask & bullet.category AND
  bullet.mask & mob.category.
The C has no bullet-block or bullet-bullet pairs; those bits are stored.

`noMapCollide` is GONE. It was a one-bit stand-in at 14 sites; each now sets
its JS filter: neutron grenade, grapple retract, harpoon, dynamoBot and
orbitBot mask 0; mine, extruder and transverse wave category 0 + mask 0; foam
mob|mobBullet; the needle's two branches (body|mobShield or mobShield, minus
mobShield under isShieldPierce); the spore pod mask 0 on contact and `map`
each frame while stuck to a live mob (sporangium_stuck, :7220; the C had "no
map" for every stick); foam's retarget category bullet, mask mob (:4366).

NEEDLES DOUBLE-HIT. A needle's mask has no `mob` because it damages through
its own do(); the C only dropped map, so the collision pass hit it as well.
Test [271] shows it: at speed 40 inside a mob, n-gon's mask leaves the mob at
1.0, and the old effective mask takes it to 0.019. The first version of that
pair set positionPrev = position, so speed 0 < minDmgSpeed and the pass skipped
BOTH runs; neither check could fail. (isNotCollisionsDmg is a real engine.js
flag, on foam, extruder, dynamo and orbit bots, not needles.)

Harness: probes sporangium_stuck_probe / foam_do_probe (bullet.c statics).
Two old tests read noMapCollide; they now read the mask.

Not yet: the bot literals (mask includes bullet only while
b.totalBots() < 50), the intangible bots (player.js:6380/6391: no mob while
cloaked), grapple/harpoon isShieldPierce literals, foam's attach
(category body, mask null), and the power-up and held-block masks.

## Turn 149: bot collisionFilters

- The seven bot literals (bullet.js:5042 nailBot, 5102 missile, 5189 foam,
  5262 sound, 5428 laser, 5606 boom, 5688 plasma): mask includes cat.bullet
  (bots collide with each other) only while b.totalBots() < 50. totalBots
  counts the bot TECHS, so when the literal is evaluated doesn't matter.
  BOT_MASK_SELF / BOT_MASK_NOSELF, defined right after struct Bullet so
  player.c sees them.
- Drones and radioactive drones always self-collide (:3520, :3796).
- tech.isIntangible cloak (player.js:6380): every NON-orbit bot takes
  map|bullet|mobBullet|mobShield (no body, no mob), so bots pass through mobs
  and deal no collision damage. Decloak (:6391) restores the full mask ALWAYS
  with cat.bullet, whatever the <50 rule gave the bot at creation (quirk).
- respawnBots (:4837) while cloaked + intangible gives EVERY bot the
  intangible mask, orbit bots included (their own mask is 0, so after a
  respawn they collide with the map): kept as n-gon has it.
Test [272]: 11 checks, including the effect at speed 40 inside a mob
(intangible 1.0 vs normal 0.64).

Environment note: the container reset mid-turn and wiped /home/claude and
/tmp. The tree was restored from the packaged zip and the work reapplied.
The zip is now re-packaged as a checkpoint after each verified step.

## Turn 150: block and power-up filters enforced; grapple, harpoon, foam

- Blocks had category/mask fields that NOTHING read. engine.c now enforces
  block-map (`BODY_HITS_MAP`, against the map's fixed mask) and block-block
  (`BODIES_COLLIDE`, two-sided). The default mask is now bodyRect's
  (spawn.js:15447): player|map|body|bullet|mob|mobBullet. The C lacked
  bullet and mobBullet, so a THROWN block (category bullet) would have passed
  through every block once masks were enforced.
- The held block (0/0) now really passes through walls and blocks.
- Power-ups gained collisionCategory/collisionMask (powerup.js:2094:
  powerUp, map|powerUp); powerups_physics gates map and power-up pairs. A
  harpoon-caught power-up is 0/0 (bullet.js:2094) and restored on drop
  (:1979). `isGrabbed` IS a JS property and stays alongside.
- Grapple (bullet.js:1452): NO map bit. It latches onto terrain in its own
  code; the C grapple had the default mask and bounced off walls. Both
  grapple and harpoon (:1890) drop mobShield under isShieldPierce.
- Foam that sticks: category body, mask null (Matter: nothing) (:4279).
- level.c's vanishing platform is category MAP (level.js:2205) with its
  mask, restored per :2300 (the C restored its own default, including map).
- Process: the first attempt validated and wrote file by file, so physics.c
  and mob.c were written before engine.c's check failed. Restored from the
  turn snapshot; the rerun checked every file before writing any.

FOUND, not fixed (next): engine.c's block loop skips a static block as `a`
and pairs a dynamic block only with LATER bodies, so a dynamic block never
collides with a static block created before it. Matter pairs everything
except static-static.
NOT PORTED: the grapple catching power-ups (bullet.js:1722) and blocks
(:1634, pickUpTarget): the C grapple has neither.

## Turn 151: static blocks pair as Matter pairs them

engine.c's block loop skipped a static body as `a` and paired a dynamic `a`
only with LATER bodies, so a dynamic block never met a static block created
before it and fell straight through it. Matter's Detector pairs every two
bodies unless BOTH are static (or sleeping; n-gon sleeps nothing). Now every
alive body is an `a`; a pair is skipped only when both are static; a static
`a` still never checks the map (map pieces are static). The resolver already
treats static bodies as infinite mass (inverse mass and inertia 0, and its
static adjustment), so no other change was needed.
Test [274]: a box rests on a static ledge created BEFORE it (-249.9; it used to
fall to the floor), the ledge doesn't move, the after-order still works, masks
still apply, and static-static and static-map never pair.

## Turn 153: tech names and descriptions checked against tech.js

tools/gen_tech_ref.py reads the tech list straight from tech.js (544 entries
open with `name:` at exactly 8 spaces; the 4 at 16 are nested objects) and
writes src/js_tech_ref.h. The table's order was already identical to n-gon's.
Fixed in tech.c, by row position:
- 7 NAMES had the trailing `, //comment` captured into the string (Banach
  space, ternary, von Neumann probe, beta radiation, cherenkov radiation,
  frame-dragging, metamaterial absorber), so name lookups failed for them.
- 39 DESCRIPTIONS: 34 empty (the old extractor failed on single quotes in
  HTML, e.g. class='color-bot'), 3 ran past the string into the next fields
  (spherical harmonics, inertial mass, inertial confinement: ended in
  "', isFieldTech: true, maxCount"), 2 truncated at 100 chars (Fourier
  analysis, beforeunload).
The conversion rule (tags stripped, <br> removed, entities decoded,
whitespace collapsed as a browser renders it) was validated first: it
reproduces all 184 correct existing descriptions exactly.
Test [275]: all 544 names and all 223 plain-string descriptions equal the JS.
Left for the UI phase: 131 template/function descriptions are dynamic in
n-gon; the C rows hold static text for them. <br> is removed, which runs words
together ("energyand") exactly as the old table did; the renderer should
decide the line-break convention and regenerate all descriptions then.

## Turn 154: player-versus-block collision — design (no code yet)

n-gon's player is a Matter compound body (player.js:19: parts playerBody,
playerHead, jumpSensor, headSensor; inertia Infinity; friction 0.002;
frictionAir 0.001; restitution 0; Body.setMass(player, m.mass = 5)).
Engine.update integrates it with every other body, then resolves ALL its
contacts, map and blocks together, with the Matter solver. engine.js adds
NO block-to-player damage; its player code is the jump sensor's landing
(hard landing, fall damage, m.standingOn), which fires for blocks as well as
the map.

The C player is outside the engine: m_physics_step integrates it and pushes it
out of the map by the full overlap, zeroing inward velocity. There's no
player-block pair at all (only a rectangle query for standingOnBody).

REJECTED: adding player-block pairs to the Matter solver while keeping the
custom map solve. The body would be resolved two ways in one frame; Matter's
block push can shove the player back into a wall the custom solve already
cleared.

PLAN (one coherent change, next turn):
1. MB_PLAYER in matter.h/mview: pos/posPrev/velocity/positionImpulse/
   totalContacts from m; angle fixed 0; inverseInertia 0 (inertia Infinity);
   mass m.mass; friction 0.002; frictionStatic Matter default; restitution 0.
2. Integrate the player where mobs are integrated (just before
   engine_matter_step), Body.update-style, instead of inside m_physics_step.
3. Detector: torso and head as separate PARTS (Matter pairs per part, ids
   distinct per part, parent = player) against the map and every block,
   two-sided masks (player: CAT_PLAYER + m.collisionMask). Sensors produce
   no response.
4. Remove the custom map solve; run the jump/head sensor queries after the
   solve, including blocks for the landing logic.
5. Tests: existing player-map tests are the regression net (feet resting at
   y=0 must hold); new: walking pushes a light block, a heavy block stops
   the player, standing on a block, landing on a block fires enter(), an
   intangible player passes through blocks (mask). Mutation-check each.

## Turn 155: the player is a Matter body (map and blocks, one solver)

- MB_PLAYER in matter.h/mview: m.position/positionPrev/velocity/
  positionImpulse/totalContacts; angle fixed (inertia Infinity, player.js:20);
  friction 0.002, frictionStatic Matter's default 0.5, restitution 0,
  mass m.mass. matter_postSolvePosition corrects the player with every body.
- m_body_update (Body.update) runs inside engine_update, next to
  mobs_physics, BEFORE the detector. impactVy keeps the pre-solve velocity
  (collisionStart fires before the resolver in Matter 0.18).
- Detector: each PART (playerBody -11, playerHead -10) pairs with EVERY map
  piece it overlaps (the mob loop still `break`s after the first; noted for
  the mob phase) and with every block, masks two-sided (m.collisionMask with
  block/map categories). The part is bodyA (the player spawns before any
  level geometry); the normal is oriented by the parts' area-weighted
  centroids, as Collision.collides does.
- The custom map solve in m_physics_step is GONE; m_physics_step keeps only
  the sensor queries, at the point Matter's events fire.
Regression net: every existing player-map test passed unchanged. Two tests
needed their SETUP fixed, not their checks: [136] dropped a block onto the
player's spawn point (it now lands on the player, as in n-gon); the
mob-bullet check counted bullets alive at the final instant (passed with 1,
flipped to 0 when the player's motion changed; it now counts the peak, 2).
Test [276]: standing on a static block (exactly 100 higher on a 100-tall
block), intangible falls through, walking pushes a light block.

## Turn 156: clean-room verify; the player's position correction mutation-checked

- The turn-155 zip, unpacked fresh: builds with no errors, 3116 checks, 0 FAIL.
- Mutant: post_solve_one(MREF_PLAYER) removed (position impulses computed
  but never applied) -> 48 failures; the player sinks (feet at 217 instead
  of 0), and the jump, air-control and [276] checks all fail.
- New check in [276]: the player rests slop-deep, feet overlapping the floor
  by exactly Body.slop 0.05, Matter's signature (as [136] shows for blocks).
  The old custom solve rested them at exactly 0.
- FEET_Y moved to player.h (one definition, used by the test).

## Turn 157: mobs pair with map pieces, blocks, mobs and the player (Matter)

The detector's mob section now builds every pair Matter would, masks
two-sided (n-gon never sets collisionFilter.group; no mob is a sensor):
- mob-map with EVERY overlapping piece (the old loop `break`-ed after the
  first and keyed all mob-map pairs (-2, id));
- mob-block (block = bodyA, built before mobs), mob-mob (lower id = bodyA),
  and mob-player-part (the part = bodyA): none existed before.
- one generic builder, pair_from_mtv, in Matter's convention: the normal is
  oriented by the two positions, supports come from B's vertices relative to
  A's position (_findSupports(bodyA, bodyB, normal, 1)). The old mob-map code
  took supports from the mob's own vertices with direction -1.
- Mob-involved pair keys add 1e9 to the mob id: block and mob ids come from
  separate counters in C and could otherwise collide.
- mob_player_collision_pass (engine.js's damage and kick) is unchanged;
  Matter adds the physical push on top, as in n-gon.
Test fixes (setup only): the anglePrev invariant test spawned a mob on the
player's spawn point (contacts legitimately change anglePrev), and [268]
looked for the old (-2, id) keys.
Test [277]: mob on a static block, masks, overlapping mobs pushed apart
(dx 20 -> 53.8), a mob pushing a block, a heavy mob physically pushing an
immune player, and a mob across a map seam pairing with both pieces.
Mutants caught: no mob-block, no mob-mob, no player-mob pairs. The
restored-`break` mutant did NOT run (its anchor matched twice); the seam
check covers it, unconfirmed by mutation.

## Turn 158: bullets pair with map pieces, blocks, bullets and mobs

- The first-map-piece mutant (turn 157), re-anchored uniquely: CAUGHT by the
  seam check (1 pair instead of 2). All four turn-157 mutants now confirmed.
- engine.c's bullet section now builds every pair Matter would, masks
  two-sided: each overlapping map piece (the `break` is gone), blocks
  (bodyA = block), other bullets (lower id = bodyA), and the PHYSICAL half
  of bullet-mob hits (bodyA = mob; the damage pass stays as engine.js's
  event). Bullet ids in pair keys add 2e9. Mask-0 bullets never pair
  (includes both JS sensor bullets, dynamo- and orbit-bot).
- onWallHit is dead in n-gon (no bullet defines it; b.onCollision is never
  registered) and has no assigner in C either: left as is.
- All 3125 existing checks pass with the change.
- Test [278] is PENDING (tools/t278_pending.c). Seam, both mask controls
  and the no-bullet-bit control pass. Three checks failed and need a
  proper look before shipping:
  * bullet-bullet: nails are 25x2 bars; placed 3 apart they overlap 22 in x
    but 2 in y, so Matter separates them VERTICALLY. The check measured x.
  * bullet-mob: the pair forms and is active (2 contacts), but a nail has
    mass 0.05 vs a mob ~2.3, so the mob takes ~2% of the correction.
    UNEXPLAINED: with the nail's mass set to 5 the mob still didn't move.
  * bullet-block: the block moved 5.7 (0 when masked), below the check's 20.
- FOUND: engine.js's block-hits-mob damage (classType body, speed > 9:
  tech.blockDamage, stun, foundPlayer) is not in the C collision handling;
  mob-block pairs exist since turn 157, so it can be ported now.

## Turn 159: [278] finished; why the heavy nail didn't push the mob

The probe showed the pair active with 2 contacts and inverse mass 1.2 (1/5 +
1/1: masses read correctly), but the normal was (0,-1) with depth 2.0. A
nail is a 25x2 bar; driven into the middle of a body its 2-unit THICKNESS is
the smallest overlap, so SAT (Matter's and the C's) separates VERTICALLY,
by the nail's thickness. No horizontal push at any mass: correct Matter
behaviour, and why n-gon's nails do their damage through collision events.
The checks were rewritten to measure what they mean:
- block and mob: the bullet approaches at 1/cycle so each contact is
  shallow along x; the block moves 41.1 and the mob 31.0, masked controls 0;
- bullet-bullet: two overlapping nails separate along y (dy 0.50 -> 1.95).
- between a run and its masked control, positionImpulse (Matter's warm-start
  correction) is reset too; leaving it caused 0.02 of drift.
Mutants, all caught by their own check: no bullet-block, no bullet-bullet,
no physical bullet-mob, bullet map first-piece-only (`break`).

## Turn 160: block-hits-mob damage (engine.js:333) — prepared, not applied

tools/turn160_port.py + tools/turn160_engine_block.c hold the complete,
validated port. The turn's run stopped before writing (an exact-string
lookup for mob_foundPlayer's definition didn't match; now a pattern).
Findings recorded:
- collisionChecks runs on collisionStart ONLY (engine.js:377): once per NEW
  pair. MPair gains isStart (set at creation, cleared each step; pruning
  makes that exactly Matter's collisionStart set).
- CHECK NEXT: mob_player_collision_pass and bullet_mob_collision_pass run
  on every overlapping frame; in n-gon both branches are collisionStart-only
  (the player one is also gated by immuneCycle; the bullet one isn't).
- JS memory = Infinity appears 14 times; the C used 1e9 (10) and 1e8 (3)
  stand-ins (13: one site unaccounted). JS has no finite 1e8/1e9 memory.
  The port introduces MOB_MEMORY_INFINITY for all 13; find the 14th.
- b.targetedNail's JS default speed is 40 + 10*random; the C call at
  bullet.c:1682 passes a fixed 40 (and damage 1): check against its JS site.
- engine_onCollisionStart was declared and called at Matter's point but
  never assigned.

## Turns 160-161: engine.js block-hits-mob damage (collisionStart, :333)

APPLIED (turn 161). engine_collisionStart is attached to the hook Matter calls
after Pairs.update and before the resolver (it was declared but never
assigned). It runs the mob + BODY branch for NEW pairs only (MPair.isStart,
set at creation, cleared each step; pruning makes that Matter's
collisionStart set): obj.speed > 9, relative speed > 11, dmg = blockDamage *
v * mass * fling 2.5 * restitution 2.5 * (field 0 or 8: 1 + 0.05*coupling);
shielded 0.7; irradiated DoT 0.62 (715392000 or 180 cycles) and dmg 0.5;
isBlockPowerUps 50% drop on a kill; stun 60 + 60*sqrt(dmg/sqrt(mass)) unless
memory = Infinity (truncation ends on the same integer cycle); foundPlayer
within 1000 when not cloaked; fragments 4 nails per block, once
(PBody.hasFragmented). JS default nail speed 40 + 10*random.
Along the way:
- mob.js foundPlayer is mob.c's mob_found_player (locatePlayer +
  alertNearByMobs). spawn.c had a static stand-in that set the fields
  directly, used by sliceSpiderLeg (whose JS calls this.foundPlayer());
  deleted, sliceSpiderLeg now calls the real one.
- MOB_MEMORY_INFINITY (LONG_MAX) replaces the two C stand-ins for JS
  memory = Infinity (1e9 x10, 1e8 x3; JS has no finite 1e8/1e9 memory).
  JS has 14 Infinity sites, C 13: one still to find.
- engine.c includes powerup.c with POWERUP_INTERFACE_ONLY (as player.c does)
  and has its own Math.random (the shared rand() formula).
Test [279]: 9 checks. Mutants: every-active-pair (not just new), speed
threshold, Infinity-memory stun, fragments latch: all caught. The speed
mutant first SURVIVED: the speed-5 case also failed `v > 11`; the check now
uses a block at 8 meeting a mob at relative speed 14, and asserts the pair.
STILL TO CHECK: mob_player_collision_pass and bullet_mob_collision_pass run
on every overlapping frame; in n-gon both are collisionStart-only.

## Turn 162: start-only timing (pending) and the 14th Infinity site

- The "14th Infinity site" is softFlutter: spawn.js:3544 sets memory =
  Infinity, then :3553 sets 240 in the same straight-line spawn code. 240
  takes effect; the C's 240 was RIGHT. I briefly "fixed" it to Infinity and
  reverted; a comment now records why. n-gon has 13 effective Infinity mobs,
  and the C has all 13.
- engine.js runs collisionChecks (player, bullet and body branches) on
  collisionStart ONLY (:377). The C ran the player and bullet branches every
  frame of overlap (a mob pressed against you re-hit after each 30-cycle
  immunity; bullets re-damaged while touching).
- PENDING in tools/turn162_pending.patch (apply with `patch -p0`, paths
  relative to the repo root's parent):
  * both branches dispatched per NEW pair in engine_collisionStart, before
    the resolver (pre-solve velocities, as Matter);
  * bullet branch 1:1: crits x4 on stunned mobs (the C had `*= 1`),
    foundPlayer (the C called locatePlayer), isLessDamageReduction (missing);
  * player branch moved unchanged; its JS tech effects are still missing:
    isRewindAvoidDeath, isCollisionRealitySwitch, isPiezo, isConchoidal,
    isHarpoonDefense, isStimulatedEmission, isAnnihilation;
  * harness: hand-built (Mob){...} mobs get mobs_spawn's polygon (8 sides) and
    a unique id; they had nVerts 0, so they could never form a Matter pair.
  * BLOCKER: test [19]'s "vacuum pulls nearby block" fails with the change
    (|v| = 0). Not the leftover iceIX mob (removing it didn't help). Probe
    the grenade's flight and suck phase against the pre-change build.

## Turn 163: collisionStart-only timing APPLIED (player and bullet branches)

- tools/turn162_pending.patch applied: both branches dispatch per NEW pair in
  engine_collisionStart, before the resolver; the per-frame passes and
  bullet_touches_mob are gone. Bullet branch 1:1 (crits x4 on stunned mobs,
  foundPlayer, isLessDamageReduction).
- The test-[19] blocker, found by probing the same point in both builds: the
  vacuum grenade launched 225 further left (x -4494 vs -4269), so at the suck
  phase it was 703 from the block, out of range. The iceIX target mob, now a
  real polygon with n-gon's contact rules (physical push, one kick per
  contact START), had shoved the player differently during the earlier
  145 cycles. Correct behaviour; the vacuum check had inherited the player's
  position. Setup fix: the player starts 500 left of the block (where the
  grenade launched before). Block |v| 6.53.
- Test [280] (5 checks): a held mob hits once, with no second hit after
  immunity lapses (5/5 frames still touching); a held bullet damages once;
  crit x4; damageReduction 0.5 -> 0.525. The first held-contact counter
  counted pairs (torso and head both touch: 10/5); it now counts frames.
- Mutants, all caught by their own check: player pairs every frame (immunity
  moves to 1065: the old re-hit), bullet pairs every frame, crits x1,
  isLessDamageReduction removed.
- STILL MISSING from the player branch: isRewindAvoidDeath (CPT, early
  return), isCollisionRealitySwitch, isPiezo, isConchoidal,
  isHarpoonDefense, isStimulatedEmission, isAnnihilation. Untested here:
  foundPlayer's alertNearByMobs on a bullet hit.

## Turn 164: the player-hit branch, 1:1 (engine.js :205-:262)

collide_mob_player now follows the JS line by line, in order: damage and
foundPlayer; CPT reversal (isRewindAvoidDeath, energy > 0.85*min(1,max),
dmg > 0.01) takes damage and RETURNS before everything else; the reality
switch (m_switchWorlds: the JS "Hilbert space" argument is unused, commented
out in player.js); piezo +20.48*isReducedRegen; conchoidal damageDone /=
conchoidalDamage, reset to 1; isCouplingNoHit -3 coupling (an 8th effect the
turn-163 list missed); harpoon defense (10 + 3*extraHarpoons harpoons, mass
0.75 * the large-harpoon factor, thrust default 0.1, drain 0 each);
stimulated emission ejectTech('random'); onHit; immunity; the two-way kick;
annihilation (not shield/shielded/boss, drops power-ups, energy > 0.08,
dr > 0: energy -0.08, immunity cancelled, death). Display-only calls are
marked where they occur (trails, inGameConsole, energyGenGraphic, ephemera).
Test [281]: 11 checks, including a damage-scale precondition (a plain tier-0
test mob deals 0) and a bullet hit alerting a nearby mob.
Mutants: one per effect plus the alert, all caught by their own check.

## Turn 165: phase C begins — hallucinationMob, blockGroup, blockGroupMob

Ported 1:1 (spawn.js:1577-1693): hallucinationMob (uncollidable, mass x0.01
via setDensity, placed 1200 + 3000r^2 from the player, dies when any bullet's
or the player's bounds overlap its own, respawns on death; matchMob and the
health bar are display), blockGroup (spawns ceil(num): `i < num` with a
non-integer num) and blockGroupMob (gravity, grouping pull between groupers
within range but outside (8r)^2, wakes sleepy groupers; the loop walks every
mob not yet REMOVED, no alive check). Mob gained groupingRangeMax/Min,
groupingStrength, isGrouper. Test [282]: 10 checks.
AUDIT CORRECTIONS:
- blockGroup and blockGroupMob are DEAD in n-gon: nothing calls blockGroup.
  Turn 152 counted blockGroupMob as a missing mob without checking callers.
- n-gon has a LEVEL CONSTRAINT system (level.js:728, 21 entries: "half fire
  rate", "exploding blocks", "hallucinations", "reduced healing", "no
  health bar", "spawn wimps", "taking damage heals mobs", ...). The C has
  none of it, and turn 152 missed it. hallucinationMob's only live caller is
  the "hallucinations" constraint, so it's unreachable until that exists.
- slasherSpiderLeg (spiderBoss4's legs 1-4; the C builds all six as
  sliceSpiderLeg) needs the faithful vertexCollision ray (map, body,
  [playerBody, playerHead]) first; the C's mob_laserSpear treats the player as
  a 38-unit circle.

## Turn 166: vertexCollision, the player's real head, slasherSpiderLeg

- vertexCollision (index.js:84) 1:1 in spawn.c: domains in order [map, body,
  [playerBody, playerHead]]; each polygon's edges j -> j+1 then the closing
  edge vertices[0] -> vertices[len]; simulation_checkLineIntersection; strict
  `<` (earlier domains win ties). The JS alive filter only concerns mob
  domains. Probe vc_probe for the harness.
- The player's HEAD is n-gon's hexagon ("16 -82 2 -66 2 -37 43 -37 43 -66 30 -82"
  through Bodies.fromVertices: centred on its area centroid (22.556476,
  -57.223757)). The C had a 41x45 rectangle (area 1845 vs 1629; no chamfered
  corners; centre 2.28 higher), used by every head contact since turn 155.
  The suite passed unchanged.
- slasherSpiderLeg (spawn.js:6262) 1:1: tier 4, rotated, density x2.2, the
  sword stages (waiting: nearest vertex, laserAngle, torque; grow: x1.05 to
  900, retract; laserSpear through vertexCollision: a player hit retracts
  the sword and adds 60 cycles of immunity).
- The spear first did NO damage: JS stamps immunity then calls takeDamage,
  and the C's m_take_damage keeps a documented immunity guard (JS has none).
  Reordered per the port's convention (damage, then stamp; 14 spawn.c sites
  do this). Equivalent unless takeDamage itself sets immuneCycle (the CPT
  rewind). Removing the guard properly means auditing every caller: noted.
- spiderBoss4 (spawn.js:5468, 136 lines: onDamage, do, onDeath, ring()
  building legs 0/5 slice tier 3, the rest slasher tier 4) is a FULL
  REWRITE, not a leg swap: the C's generic spider_build reproduces none of
  that structure. Planned with the other reconstructions.
Test [283]: 10 checks. Mutants: closing edge, nearest-hit, head rectangle,
+60 immunity, retract on hit, and the JS order (stamp first): all caught.

## Turn 167: spiderBoss4 1:1 (spawn.js:5468)

The user's uploaded index.js is byte-identical to the reference, so the
turn-166 vertexCollision port stands.
spiderBoss4 had been built by the generic spider_build: density x3, inertia
mass*r^2/2, legs 100 apart all sliceSpiderLeg radius 22, no leg tiers, no
health thresholds. Now its own function, from the JS: core r55 "#446" tier 4,
normal density, dr 0.2, two springs (0.00004 / 0.0005, length 100 + 1.5r),
lookTorque, g, seePlayerFreq 70; ring(): 10 legs 115 apart around a point
40 from the core (random direction), legs 0 and 5 sliceSpiderLeg r19 tier 3,
the rest slasherSpiderLeg r14 tier 4, none bosses or droppers, a 0.02 loop,
each tied to the core at 0.02 / 0.03; a NEW ring at every quarter of health
(invulnerable 60, dr 0); onDeath kills every id in `targets` (core + all
legs ever grown; C mob ids are unique since turn 143) and drops the boss
power-up; groupShield once at spawn (ids resolved to slots).
Quirk kept: ring() turns spawn.allowShields off and never back on.
Test [284]: 7 checks. Mutants: no ring at threshold, all-slice legs (the old
C), death sparing legs, shields restored in ring(): all caught. (My first
shield mutant saved the flag without restoring it, so it was identical to
the real code and survived; the corrected mutant fails.)
STILL TO CHECK: spiderBoss2 and spiderBoss3 still use spider_build.

## Turn 168: spiderBoss2 and spiderBoss3 1:1; spider_build removed

Both were built by the generic spider_build (legs of one kind, joints
0.02/0.03, inertia mass*r^2/2, no tiers). From the JS (spawn.js:5275, :5368):
- shared: legs built ONCE around (x, y) (no rings, no health thresholds),
  springs computed from the ORIGINAL radius, then `radius` reassigned to the
  leg radius; spiderBoss4's death (every target id dies, boss power-up);
  do() = boss4's minus the invulnerability countdown.
- spiderBoss2: tier 2, density x3, dr 0.047, springs 0.00002, see 90; 6
  sliceSpiderLeg r22, 100 apart, NO tier set; joints 0.1 / damping 0.3;
  shield radius 100 + 22 + 30 = 152. The 4th argument in
  sliceSpiderLeg(x, y, radius, 12) is ignored (3 parameters).
- spiderBoss3: tier 3, density x2.5, dr 0.12, springs 0.00006, see 70; 10 legs
  r14, 125 apart: 0 and 5 sliceSpiderLeg (tier 3), the rest sniperSpiderLeg
  (own tier); none drop; joints 0.05 / damping 0.9; shield 125 + 14 + 50 - 35.
spider_build and spider_do removed (unused). spiderBoss (the first one, :5179)
has its own C function and still uses spiderBoss_onDeath: to verify next.
Test [285]: 10 checks. My first spiderBoss2 expectation said the legs DROP
power-ups (spiderBoss2 doesn't clear isDropPowerUp); wrong: sliceSpiderLeg
sets it false itself. The C was right; the check now says so.
Mutants: boss2 joints 0.02 (old C), boss3 all sniper (old C), boss3 density,
springs from the leg radius: all caught.

## Turn 169: spiderBoss (spawn.js:5179) 1:1; stabber's spikeMax

spiderBoss shares spiderBoss2's structure (6 legs 100 apart, leg radius 22
after the radius reassignment, built once, see 90). The C version was close
but:
- set the core's inertia to an invented mass*r^2/2 (setDensity 0.0025 scales
  the polygon's own inertia: ratio 2.5, not 0.75);
- scaled the legs' mass x3 but not their inertia;
- never killed the legs on death; its comment said they "die with the core
  (they share the targets group via constraints)", which nothing does;
- spawned stabbers with 7 spikes: the JS passes spikeMax 12.
Now built on spiderBoss23_core (frictionAir 0.002), stabber legs with
dr 0.15 and no drops, a 0.02 undamped loop, core links 0.02 / 0.03, shield
100 + 22 + 30 - 25, and spiderBoss4's death (all target ids die).
stabber(x, y, radius, spikeMax = 7): spikeMax sets the attack range
(radius * spikeMax) and the spike's maximum length. The C hard-coded 7 inside
stabber_do; it's now Mob.spikeMax (default 7 via spawn_stabber,
spawn_stabber_ex for callers that pass it).
The old spiderBoss, spiderBoss_do and spiderBoss_onDeath are replaced.
Test [286]: 7 checks, including the range: a player 200 away is inside 22*12
and outside 22*7. Mutants: the old core inertia, unscaled leg inertia,
spikeMax 7 always, legs surviving: all caught.

## Turn 170: roundwormBoss and roundwormBoss4 1:1 (spawn.js:2864, :3173)

Both C versions were reconstructions (ring nodes tied to "the mob below the
group" at 0.02, body-contact damage instead of the tip laser, a ring that
outlived the boss, invulnerability 60, no ring destruction or regrowth,
swords on every ring segment, frictionAir 0.11 at spawn). Rewritten from the
JS, with the turn-143 reading in this guide:
- shared roundworm_ring(num, r): num-1 softBody nodes (the boss's base
  radius: 14 / 16) on a circle of radius r centred r toward player.position,
  invulnerable, dr 0, mask player|bullet|body, flung at 30; a
  constrain2AdjacentMobs(num-1, 1, loop, 0); the core tied (1, 0) to
  mob[len-1], [len-2], [len-num+1], [len-num+2].
- shared ring kill (no drops, onDeath cleared) at every quarter of health and
  on death (then the boss power-up).
- roundwormBoss: 7-gon r20, its shape rotated by PI (local verts negated,
  angle unchanged), density x2, dr 0.07, accel 0.004, frictionAir 0 at spawn
  and 0.11 in do(); steering (re-aim every seePlayerFreq, a random nudge past
  2.8 rad, turn past 0.4); the tip ray (350 - 70r, vertexCollision, no
  player while cloaked) drains 0.003 x damageScale per frame with NO
  immunity stamp; thrust reverses while invulnerable (90); regrow +30/+200.
  Its sword is defined in the JS but the call is commented out: not ported.
- roundwormBoss4: 5-gon r22, dr 0.1, accel 0.002, attraction; the sword is
  armed within 500 (not slashing, player not immune, no map between);
  swordWaiting runs once (cd = cycle + 74, the FARTHEST vertex, angular
  velocity 0, torque 0.0003*inertia), swordGrow (velocity x0.98, x1.1 to 580,
  then back to NO sword); the spear is slasherSpiderLeg's. Invulnerability
  120 (velocity x0.93, delay++), no thrust reversal; regrow +40/+266.
  cd = Infinity (LONG_MAX) is set but never read.
Four old checks encoded the reconstruction (segmentNumber kept in
vertexCount; frictionAir 0.11 at spawn; swords on ring segments); rewritten to
n-gon's behaviour. Test [287]: 10 checks. Mutants: no ring kill, no thrust
reversal, ray seeing a cloaked player, nearest vertex, regrow size, nodes
hitting the map: all caught (the vertex mutant needed a scoped anchor: the
same line appears in another boss).

## Turn 171: sneaker and sneakBoss 1:1; seePlayerByHistory ignored cloaking

- sneaker (spawn.js:12191) and sneakBoss (:12089) rewritten from the JS. The
  sneaker used the invented mob_cloak; sneakBoss had no cloak at all. Alpha
  fades in while the mob remembers the player, out otherwise; above 0.7 it
  reveals (mask + cat.player, isBadTarget false), at 0 it cloaks. Below 10%
  health it vanishes onto m.history (sneaker: absolute slot floor(599 *
  (0.3..0.7)); sneakBoss: (cycle - floor(599*(0.66..0.86))) % 600, 3 times,
  forgets the player, spawns 2 sneakers). Next frame: dr restored, stun and
  dot cleared. sneakBoss: dr 0.04 cloaked / 0.4 revealed, attraction only
  above alpha 0.8, death spawns 2 sneakers + the boss power-up.
  Quirks kept: both spawn at alpha 1 and REVEAL on frame one (sneakBoss's dr
  0.17 is overwritten by 0.4). JS edge: sneakBoss's history index is
  negative before cycle ~520 (n-gon would throw); the C wraps.
- BUG FIXED (shared): mob_seePlayerByHistory had neither of mob.js's
  `!m.isCloak` checks, so all 22 spawn.c users saw and tracked a cloaked
  player. Found because the faithful sneakBoss must lose a cloaked player.
- STILL TO DO: sneakyStriker's C do() has no strike and no vanish (the
  "rebuilt" version stops after the reveal) and lacks its mask switches;
  sniper and mortar still use mob_cloak.
Test [288]: 14 checks (history filled with (i, -i) to pin the teleport slot;
the player cloaked to make the boss lose it: n-gon mobs see without a
distance limit and the test world has no walls). Mutants: both cloak checks,
the reveal mask, the dr quirk, the vanish's sneakers, status clearing: all
caught.

## Turn 172: sneakyStriker 1:1 (spawn.js:12270)

The earlier "rebuild" stopped after the reveal: no strike, no vanish, no
mask switches, the history walk NOT PORTED. Rewritten from the JS:
- spawn: 7-gon r35 "transparent", tier 4, density x4.5, accel 0.0008, hidden
  mask, memory 180, delay 40, cd 0, strikeRange 500.
- onDamage: EVERY hit sets cd = cycle + delay; below 10% health (once, not
  stunned or slowed) the sneaker-style vanish onto an absolute history slot.
- detection (every seePlayerFreq): ray + !m.isCloak -> foundPlayer; lost ->
  lostPlayer and, unless cloaked, a 20-step history walk (lock on; cd =
  cycle + 0.7*delay if it was Infinity); nothing visible -> cd = Infinity.
- sneaker's alpha cloak (sneaker_cloak, the same masks); revealed, off
  cooldown and > 250 beyond its edge: jump min(dist - 2*(10 + r), 500)
  toward seePlayer.position (Body.translate), then velocity x0.4.
Test [289]: 10 checks (jumps of exactly 500 / 310 / 0 for 900 / 400 / 280).
Mutants: the 500 cap, the 250 threshold, damage resetting cd, the reveal
mask, cd = Infinity when lost, the 0.7: caught. EQUIVALENT mutant: dropping
translate's positionPrev shift survives because setVelocity rewrites
positionPrev in the same step, in the JS as in the C; kept for literalness.

## Turn 173: sniper, mortar, a timer queue, mob_cloak removal — PENDING

tools/turn173_pending.patch (apply with `patch -p0` from the repo root) holds:
- sniper (spawn.js:12706) and mortar (:13324) 1:1: the growing NOSE (vertex 1
  = radius*(1 + noseLength) ahead: local[1] = (mag, 0)), aim / turn / fire
  when lined up and the nose > 1.5 (sniper: a sniperBullet at 20-40 + jitter;
  mortar: 3 grenades, fuse clamp(dist/speed, 40, 240)), recoil, their own
  alpha (+0.01/-0.03, reveal above 0.95, hide at 0 without resetting alpha),
  spawn.shield's DEFAULT chance. Mortar's death: setTimeout(200 ms) -> 3
  grenades in a ring at speed 6, fuse 170*CDScale (the old C had no death).
- simulation_setTimeout / runTimeouts / clearTimeouts: the C had NO timer
  queue (22 setTimeout calls in spawn.js). 1000/60 ms per main cycle;
  captured args. n-gon clears timers ONLY in splashReturn (they survive level
  changes); the C has no splashReturn yet, so clearTimeouts has no caller.
- spawn_shield's default chance reads simulation.difficulty (the C read
  difficultyMode, a different variable).
- mob_cloak deleted (no live callers once sniper/mortar are ported).
BLOCKER: with the patch, superngon's bowser no longer throws in its test
(16 -> 16). Isolated: old code passes, new code fails, with either loop
form. bowser's rolls use level_rnd (a separate stream from the shield's
srnd), so an RNG shift is NOT the explanation. Probe next: superngon's
spawn list (does it spawn snipers/mortars? shields now roll), bowser's
grounding (superngon_isTouching), and spawn_bullet / spawn_grenade success.
APPLIED this turn (valid with the old code, suite passing):
- the bowser test's loop compared mobCount (a high-water mark) with a LIVE
  count; it now compares live counts;
- randomSmallMob's count excludes shields (in n-gon a sniper/mortar spawn can
  bring a default-chance shield).
FOUND: n-gon has 85 spawn.shield calls (47 default chance, 31 with 1, 7
other); the C has 31. The 26 C calls with chance 1 likely match the JS
explicit-1 calls; most DEFAULT-chance shield calls were never ported, so the
C's ordinary mobs never get their random shields. Needs a site-by-site audit.

## Turn 174: turn-173 patch APPLIED; the bowser blocker explained

- tools/turn173_pending.patch applied (sniper and mortar 1:1, the setTimeout
  queue, spawn_shield's default chance reading simulation.difficulty,
  mob_cloak deleted).
- Why bowser stopped throwing, from a probe in both builds: its
  seePlayerFreq is random at spawn (the SPAWN stream). Sniper and mortar now
  roll their default shield chance, which shifts that stream, so bowser drew
  50 instead of 41. The test runs at cycle 100; 100 % 50 == 0, so the
  see-check ran, found no line of sight and dropped recall 1 -> 0. With 41
  the check was skipped. Turn 173 wrongly ruled out an RNG shift by looking
  only at bowser's own rolls (level_rnd). The test now pins seePlayerFreq: it
  checks the throw GIVEN awareness.
- Test [290]: 11 checks (the nose vertex, a lined-up shot with recoil, the
  0.95 reveal, hiding without resetting alpha, mortar's 3 grenades, its death
  grenades at 200 ms, timer order and clearing, the shield chance: 97 of 500
  at 0.2). Mutants (8): all caught.

## Turn 175: the spawn.shield audit (tools/shield_audit.py) — fixes PENDING

tools/shield_audit.py maps every LIVE n-gon spawn.shield call (71: 14 of the
85 matches are commented out) to the C by owning spawner, compares the
chance, and reports what the JS does AFTER each call (random draws or spawns
there mean the call can't simply go at the end of the C spawner).
Findings: the C had 31 calls.
- 13 C calls passed chance 1 where n-gon uses the DEFAULT chance (a few %):
  hopsploder, hopperBaby, hopMother, pitcher3, stinger, stingWinger,
  beetleBoss, pentaLaserBoss, slasher4, slasher5, superngon's bowser, the
  trial assassin. These mobs were ALWAYS shielded.
- 39 JS calls had no C counterpart: 28 ordinary default-chance spawners with
  nothing after the call; finalBoss x2, pulsarBoss, quasarBoss (chance 1)
  and laserLayer (default) with random draws/spawns AFTER the call, so they
  need mid-function placement; the trial mercenary; spiker (never called in
  n-gon); biohazard x2 and zenith (levels not ported); dojo x2.
tools/turn175_pending.patch (apply with `patch -p0`) holds: the 12 chance
fixes (1 -> 0), the trial assassin's fix and the mercenary's missing call
(both before `damageReduction = 0`, as in the JS), and the 27 ordinary
calls appended to their spawners (each verified inside its function; a
first attempt placed them all BEFORE the function and was redone).
BLOCKER: 14 existing checks fail with the patch, listed in
tools/turn175_failing_checks.txt. Five assert the invented "always shielded"
behaviour; the rest are counts that now include n-gon's random shields.
Rewrite them like the randomSmallMob / bowser checks (count non-shield
mobs; test the chance, not a guaranteed shield).

## Turn 176: the shield patch APPLIED; 14 checks rewritten

- tools/turn175_pending.patch applied: 13 chance fixes (1 -> the default),
  the trial mercenary's call, 27 ordinary default-chance calls.
- The 14 failing checks, rewritten to n-gon's behaviour:
  * eight asserted a GUARANTEED shield (beetleBoss, slasher4 x2, the trial
    assassin, stinger, pitcher3, hopMother, slasher5): now shield_rate3()
    spawns the mob 200 times at difficulty 36 (default chance exactly 0.2)
    and expects 20..62 shields (binomial mean 40). Observed 30..51. The old
    always-shielded C gives 200. beetleBoss's check runs BEFORE its
    srand(456) so the rest of that test keeps its random sequence; the first
    attempt ran it mid-test and its mobs_reset() crashed the next checks.
  * four counted mobs (shotGun's hoppers, black hole cluster's suckers,
    mobs!, nodeGroup's cap): now count NON-shield mobs (live_nonshield()).
  * nanoparticles and reincarnation: shields off for the check (it's about
    something else; n-gon's `allowShields && random < chance` short-circuits,
    so no roll is skipped or added). A shielded mob is correctly NOT slowed.
- Test [291]: 7 checks (six newly shielded spawners at the default rate, and
  allowShields false -> none).
- Mutants (function-scoped: several fixed sites share identical text):
  beetleBoss / hopMother / shooter back to 1 (200 of 200), striker's call
  removed (0 of 200), x4 always (147), the allowShields gate removed: all
  caught.
STILL OPEN from the audit: finalBoss x2, pulsarBoss, quasarBoss (chance 1)
and laserLayer (default) need mid-function placement; dojo x2; biohazard
and zenith come with their levels.

## Turn 177: the mid-function shield calls; quasarBoss wasn't a boss

- finalBoss x2 (spawn.js:911, :1018): ALREADY in the C, in
  mode_oscillation_enter / mode_antigravity_enter (the audit matches by
  spawner name and missed them). Those C enters also set fields the JS
  enter() doesn't (whereX = 3000; cycle2 = 0, rectX = -150): check in the
  finalBoss review.
- pulsarBoss (:8516): shield (1) placed BEFORE spawnOrbitals, as in the JS.
  The C passed mob_recent(1) as the orbitals' host; with the shield spawned
  first that would have been the SHIELD. Now the boss's own slot.
- quasarBoss (:8652-8653): shield (1) and the ORBITALS the C never spawned.
  In the same JS block: dr 0.3 (the C had an invented 0.33; an old check
  encoded it), startingDamageReduction, isInvulnerable, invulnerableCount.
  BUG: the C never set isBoss (spawn.js:8628). A runtime probe of the 9 boss
  spawners a text scan flagged showed the rest set it through helpers;
  roundworm's 20 isBoss mobs are right (n-gon's softBody sets isBoss).
  Still to review: its invented inertia (mass*r^2/2) and showHealthBar.
- laserLayer (:8964): default chance, right after accelMag.
- dojo x2 (level.js:35738 at 0.75, :35759 at 1) belong to the dojo boss's
  mode-switching AI, a known reconstruction: they come with its rewrite.
- pulsarBoss and laserLayer scale mass but not inertia for setDensity: noted.
Test [292]: 4 checks. Mutants (6): all caught.

## Turn 178: finalBoss review (spawn.js:490-1420, 930 lines)

Findings, JS against C:
- 13 LIVE modes in the JS (motionLaser, ring, boulders, mobs, hoppers,
  seekers, mines, orbiters, laser, black hole, oscillation, slow zone,
  antigravity). The C had 11 of them plus "__", which is COMMENTED OUT in the
  JS (:533). "__" removed. NOT YET PORTED: "black hole" (eventHorizon,
  eventHorizonRadius 1700, eventHorizonCycle) and "slow zone" (waveCycle,
  whereX, width 1200, cycleDuration 150, zone, isMovingRight,
  playerSlowTime); orbitalNoVelocity (:721, used by the orbiters mode).
- me.mode.sort(() => Math.random() - 0.5) (:539): the C never shuffled.
  Ported AS V8 RUNS IT (Torque TimSort, arrays < 64: CountAndMakeRun with
  run reversal, then BinaryInsertionSort; one Math.random per comparison),
  not as a uniform shuffle. Verified against REAL V8 (node 22, V8 12.4) with
  a scripted Park-Miller Math.random: 2000 of 2000 orderings identical at
  n = 11; 20 real-V8 orderings (n = 11 and 13) are baked into test [293].
- exit() is NEVER called anywhere in finalBoss: every exit() is dead. The C's
  enter-time resets (whereX = 3000; cycle2 = 0, rectX = -150) had no JS
  counterpart; removed. The initial values live in the mode objects.
- hoppers spawnRate: JS max(90, 480 - 16dm); the C had max(20, 90 - 5dm).
- oscillation whereX and antigravity rectX depend on isHorizontalFlipped
  (-3000 / -5400); the C ignored the flip.
- The core (onDamage thresholds, the invulnerable phase, damage reduction
  decay) matched on review; per-mode do() bodies still to be checked line by
  line against the JS.
Test [293]: 6 checks. Mutants (5): run reversal, insertion order, the spawner
not shuffling (a check added for exactly this), the hoppers formula, the
flip: all caught.

## Turn 179: finalBoss black hole, slow zone, orbitalNoVelocity; the real vertices

- black hole (spawn.js:843): horizon = max(0, 1700 sin(0.007 k)); inside it
  (not immune) energy -0.018/frame, below 0.05 energy 0.0003 x damageScale;
  pull 0.0017 x mass toward the boss (x1.7 sideways when grounded);
  me.curl(horizon) with mag -10; enter() resets the cycle (a real reset).
- slow zone (:915): every 150 cycles the zone steps (1, 0, -1, -2, -1, 0, ...),
  whereX = (flip ? -3000 : 3000) + 1200 zone; in the last 55% a player
  inside gets 180 slow cycles and 0.0001 x damageScale; slowed velocity
  x max(0.05, 1 - 0.01 max(10, t)), y max(0.2, 1 - 0.0025 t).
- orbitalNoVelocity (:1210) and the orbiters mode (:782): the C's orbiters
  spawned SEEKERS with a perpendicular velocity (invented). Now: an orbital
  placed ON its circle each cycle (setPosition), mobBullet / mask bullet,
  unstable, and on touching ANY of the player's four parts (Query.collides
  against the compound body: m_part_polys, new) it deals 0.13 x ITS
  damageScale (no tier: 0.5 x levelsCleared, as in mob.js), 30 immunity,
  and dies. Orbiters use mob_arrayLength() (JS mob.length), not mobCount.
- The table is in JS order (the V8 shuffle depends on it): ..., laser,
  black hole, oscillation, slow zone, antigravity. 13 live modes.
- final_vertex used an assumed hexagon starting at angle 0; Matter's start at
  theta/2. Now the body's real vertices (me.vertices[index % 6]).
- Two old checks: one assumed the FIXED order ("totalModes = 7: through
  mines"), now all 13 active, counted live; a sneak fade check depended on a
  random seePlayerFreq (the bowser pattern), now pinned.
Test [294]: 7 checks. Mutants: drain, pull direction, zone bounce, slow floor:
caught. The orbital-mask mutant did NOT run (ambiguous anchor; the harness
only scopes non-static functions); test [294] checks that mask directly.
NOT DONE this turn: the line-by-line check of the other 11 modes' do().

## Turn 180: finalBoss mode bodies, line by line (first pass)

Checked against the JS: motionLaser, ring, boulders (the mode), mobs,
hoppers, seekers, and the core's invulnerable phase. Fixed:
- me.mobType / me.spawnMobs (spawn.js:582-596) did not exist; the C used
  invented spawn_randomMob calls in their place, in the invulnerable phase
  (3 random mobs) and the mobs mode. Now: a tier roll (1..4) and a mobType
  from spawn.tier, 4 + floor(9r) mobs from the vertices (30 inside, +-25
  jitter, no shields, tier undefined, isFinalBossMob, flung along the perp
  at 10 plus the boss's velocity); the initial tier-4 mobType at spawn.
- The invulnerable phase entered the next mode at 600 regardless; n-gon
  waits until no isFinalBossMob is left. An old check encoded the shortcut;
  now it checks both halves. NOT YET PORTED here: setTimeout(pushAway,
  1000) and level.newLevelOrPhase().
- mobs mode: `!this.isInvulnerable` tests the MODE object (always true); the
  C tested the boss. Index 0 re-rolls a tier-4 mobType.
- hoppers mode was invented (one hopBullet at the boss); now 6 from the
  vertices (perp x -18 plus the boss's velocity, density 0.002) and one at
  (600 - 100r, -225), mirrored when flipped.
- seekers: inertia scaled with the density; frictionAir 0.01 (also set by
  seeker itself, so that mutant is EQUIVALENT; kept for literalness).
- all spawning modes cap on mob_arrayLength() (JS mob.length), not mobCount.
- motionLaser: JS level.laser() returns an object only the mode's do() runs,
  so the lasers stop with the boss; the C made them level fields that kept
  firing. level_laser now returns its index; the mode detaches and steps
  its 7 lasers. (level.laser's motionQuery itself still uses its own
  segment test, not vertexCollision: noted.)
- ring: the garbled immunity/damage block rewritten (same behaviour); its
  enter() reset removed (JS enter() is empty).
STILL TO CHECK: me.boulder's body, mines, laser, oscillation, antigravity;
pushAway; level.newLevelOrPhase.
Test [295]: 5 checks. Mutants: 6 run, 5 caught, 1 equivalent (above).

## Turn 181: finalBoss finished (mode bodies), boulder, pushAway

- me.boulder (spawn.js:1139): the C spawned a CIRCLE r 30+40r at density 0.01
  with no lifetime, spin, launch, onHit or explosion. Now: 6-gon r
  floor(50 + 50r), density 0.003 (mass and inertia), timeLeft 300, g 0.0005,
  air 0.005, friction 1/1, restitution 0, mobBullet mask, spin toward the
  player, angular velocity 0.1(1 + 0.3r), velocity (0, 10); onHit ends it;
  onDeath explodes (0.05 and knockback to the player, power-ups and blocks
  within 500); do: spin, gravity, timeLimit.
- me.pushAway (:1123) did not exist: every block, bullet, power-up and the
  player, 0.13 x mass away in x and 0.05 x mass up; scheduled with
  setTimeout(1000) after each new mode (the turn-174 queue). `this` is the
  boss object: a slot reused within the second uses its last position.
- mines (:722): the flipped branch was missing; the UNFLIPPED random mine used
  the flipped formula (-5350 + 4550r; correct: 800 + 4550r); mines never fell
  or landed (now: pulled down 0.03 x mass until fallHeight, then set onto it,
  isOnGround); enter() resets bombCycle (exit() is dead: no detonation).
- laser (:799): the C fired ONE aimed ray every 60 cycles plus a shove
  (invented). Now six beams from the vertices at angle + (2k+1)PI/6 every
  cycle, me.lasers (:1244): 7000 through vertexCollision (no player while
  cloaked), +60 immunity, damage 0 before cycle 60, scaled to 120, then full.
- antigravity (:968): the C only pushed blocks up once. Now the cycle-420
  impulse (blocks 0.05, power-ups 0.07, bullets 0.05, mobs 0.15, player 0.04)
  and afterwards gravity cancelled for blocks, power-ups and the player, with
  block velocity x0.98 and the player's x0.985.
- oscillation matched (the C moves the pin's x, the JS constraint pointA.x).
STILL OPEN for finalBoss: level.newLevelOrPhase() (the level-tech system).
Test [296]: 12 checks. Mutants (6): all caught; the beam-angle mutant first
SURVIVED because the laser check only reached the fade-in branch; a
full-power check (fadeCycle > 120) was added and catches it.

## Turn 182: the dojo TacticalBoss 1:1 (level.js:35659-35830)

The C spawned a random level boss steered by a level field (FLAGGED since
turn 142). Now the JS boss: a yellow 10-gon r100 at (500, -500), isBoss, dr
0.1 (0.2 overwritten); its do() REPLACES the mob update. Modes hide / spawn /
strike / recharge; at each switch a 0.75 shield roll while unshielded
(level.js:35738) and a guaranteed shield entering recharge (:35759); goals:
hide = the point furthest from M (not x 1150), strike = M, spawn = home base;
the player leaving the arena forces hide; force 0.04 (x2 striking) toward the
first hop via applyForce; the stab is applyForce(boss, player.position,
(0, 5)), so it also spins the boss (torque 5 x dx). The learning spawner:
weights over hopper / stabber / springer / striker / sneaker / grower (the
JS `|| !mC` quirk kept), a minion's onHit +1, its death -0.3 after calling
its old onDeath; mob[mob.length - 1] may be the minion's shield, as in n-gon.
Math.random here is level.js's (level_rnd); spawn.shield is spawn.js's.
- boss.onHit ends with `oldOnHit.call(boss)` and mob.js has `onHit:
  undefined`: a TypeError, every contact. modeSwitch = -1 still happens; the
  rest of engine.js's handler (immunity, kick, annihilation) doesn't
  (Mob.onHitThrows). The browser also drops the rest of that frame: not
  modelled.
- The pathfinder (pf_search) was already faithful; pathPoints had 9 entries:
  the left porthole (-150, -250) was missing.
- The EXIT: the JS sets (51500, -1875) in the level body and (2560, -90) only
  INSIDE boss.onDeath. The C (and an old check, which read the second pair as
  straight-line code) had the exit reachable from the start.
- Two old checks silently skipped (guarded by the removed controller; one was
  `|| true`); replaced by checks of the real boss.
STILL NOT PORTED: dojo's level.custom (elevators, slime, zigzag, vanishes,
the rotor steered by rightSchwoofState, the smoofes' lift, the right-schwoof
toggle gated by dojo_rightSchwoofLive).
Test [297]: 9 checks. Mutants (6): all caught; the recharge-shield mutant first
SURVIVED (the 0.75 switch roll also lands then); the check now marks the boss
shielded so only recharge's shield can appear.

## Turn 183: the density audit (tools/density_audit.py)

Matter's Body.setDensity -> setMass scales mass AND inertia by the same ratio
(inertia / (mass/6) * (newMass/6)); Body.scale scales the VERTICES and
RECOMPUTES inertia (setInertia(4 * Vertices.inertia(vertices, mass))).
tools/density_audit.py checks every C `mass *=` for its inertia partner and
flags invented inertia formulas. Before: 122 sites, 188 problems; almost
every mob/boss followed its density with an invented
`inertia = mass * r^2 * 0.5` (or `mass * 9 * 0.5`, `mass * 110 * 110 * 0.5`,
...), or left inertia unscaled. Spot checks confirmed the C mass factors are
the JS density ratios (hopper 0.0015 -> 1.5, sucker 15, exploder 1.3, ...).
- setDensity / setMass sites (99): inertia *= the same factor (77 invented
  formulas replaced, 20 lines inserted); slashBoss (no density call) and
  powerUpBossBaby (setDensity 0.001: a no-op) had invented formulas with no
  density change: removed, the polygon's own inertia stands.
- Body.scale sites on MOBS (10: cellBoss split/shrink, laserScanBoss and
  kingSnakeBoss growth/shrink, bounceBoss, sprayBoss, tetherBoss x2,
  blockMob): the C scaled radius and mass only, so the COLLISION SHAPE never
  changed size. mob_scale_body(who, s): vertices x s, mass x s^2, inertia
  recomputed from the polygon. Squared factors mapped back to s (1.0201 ->
  1.01, 0.9801 -> 0.99, 0.88^2 -> 0.88, 1.04^2 -> 1.04, scale^2 -> scale).
- Body.scale sites on BULLETS (iceIX, drones, neutron grenade): vertices were
  already scaled; inertia now recomputed.
After: 113 sites, 0 problems. All 3292 prior checks passed unchanged (no
test had locked in the invented inertia).
Test [298]: 6 checks (mass and inertia ratios equal: 1.5, 15, 5, 0.01; the
polygon inertia for slashBoss; Body.scale = x s^4). Mutants (6): all caught;
the invented formula gave hopper 0.487x the polygon inertia vs n-gon's 1.5x.
NOT CHECKED here: whether each JS Body.scale site's trigger conditions match
(only the scaling arithmetic was fixed).

## Turn 184: mantisBoss 1:1 (spawn.js:6594), babies included

The C mantis shared the spider spring routine and a "reactor" with health
thresholds; the JS mantisBoss has NO onDamage. From the JS:
- core: 5-gon r35 "#6ba", tier 3, density 1.5, dr 0.14, two springs
  (0.00003 / 0.0002), seePlayerFreq 31, isSpawnBossPowerUp (default true).
- invulnerability on a TIMER (no thresholds): vulnerable for 240 + 5d,
  invulnerable for 110 (dr 0), shared with every live baby; at the switch the
  current dr becomes startingDamageReduction if nonzero.
- steering: player in view -> alternate springTarget / springTarget2 700
  toward it (every 2 x seePlayerFreq / every seePlayerFreq), the active
  spring's length -200; otherwise torque = lookTorque x inertia and every
  seePlayerFreq a map-only vertexCollision 3000 ahead sets springTarget.
- babies: three strikers (r 20; the JS 4th argument 12 is ignored), 80
  apart (the C had 100), isBoss, mask bullet|player, still DROP power-ups
  (the C turned that off), delay 60 + 55 CDScale + 0..19, strikeRange 400,
  dr NaN (JS: `this.startingDamageReduction * 0.8` with `this` = the spawn
  object; overwritten at the first invulnerability), a ring of 0.01 / 0.1
  constraints plus one to the core each.
- the babies' onHit: cd reset; 3 passes over the guns, each finite gun with
  ammo losing ceil((r + r) x ammoPack) (the C had ceil(ammo x 0.05 + 1));
  if any was removed, 3 ammo power-ups drop.
- onDeath: removeCons, boss power-up, live babies vulnerable at the
  starting dr and collidable with map and blocks.
One old check asserted the invented reactor; it now asserts no onDamage.
Test [299]: 8 checks. Mutants (6): all caught; the ammo-formula mutant first
SURVIVED (the old formula's 18 fell inside the check's range); an ammoPack-0
case (the JS removes nothing but still drops 3 power-ups) catches it.

## Turn 185: verify bosses (1/2): launcherBoss, grenadierBoss, shooterBoss; mob_vertex

- mob_vertex (19 callers) assumed a regular polygon whose first vertex is at
  angle 0; Matter's start at theta/2, and rotated, nosed or rescaled bodies
  differ further. Now the body's real vertices (mob_world_poly).
- spawnOrbitals' JS default chance is Math.min(0.25 + d*0.005): ONE argument,
  so no cap. The C passed an invented 0.8 (launcherBoss).
- launcherBoss (spawn.js:12989): density 0.0022 + 0.00015 sqrt(d) (the C: a
  fixed 2.2), accelMag x accelScale, fireFreq floor(330 CDScale), friction /
  frictionStatic 0, spin setAngularVelocity 0.11 (the C 0.14 without
  anglePrev), seekers r8 (C 10) flung along the perp at 10 plus the boss's
  velocity (C: no velocity).
- grenadierBoss (:13116): the C reused the grenadier's nose-and-fire do();
  the boss never fires by itself. onDamage throws a grenade at the player
  (3 sqrt(accelScale) + 4r plus the boss's velocity), grenadeLimiter +60 up
  to 240, decaying 1/frame; onDeath: setTimeout(200) ring of 6 at 2.25
  accelScale, fuse 170 CDScale; density 0.004 + 0.00015 sqrt(d); dr 0.27
  (C 0.25).
- shooterBoss (:12548): BUG: boss_init scaled mass x10 and the next line by
  the density ratio again (~100x heavy). Now once. Vertices turned by PI;
  its own fire logic (fireDir arc, threshold 0.1, volley of
  ceil(2 + 0.07d) bullets, spread sqrt(len) + 4) instead of mob_fire;
  orbitals via setTimeout(100), 3 + 0.5 sqrt(d) rings at radius + 40 + 10i
  (the C: one ring at 160, chance 0.6). The TETHER stays an approximation.
- FOUND (systemic): Mob pins (isPinned / pinX / pinY / pinStiffness) are
  SET at 3 sites (incl. finalBoss) but NEVER APPLIED; and mob_apply_springs
  is force-based where Matter's Constraint.solve is positional. A faithful
  point-constraint port is needed (springs, pins, shooterBoss's tether).
- Two old checks: `showHealthBar` (not an n-gon property) replaced by spawn
  facts; a volley count read slots >= mobCount (a reused slot sat below).
Test [300]: 8 checks. Mutants (6): all caught.
STILL TO VERIFY: laserBoss, snakeBoss, growBoss, then the laserLayer pair,
powerUpBossBaby, hopEgg, bomb, hydraBoss2, tendrilBoss.

## Turn 186: Matter.Constraint for mobs, 1:1 (matter_min.js)

Read from matter_min.js: Constraint.solve (positional: u = pointA - pointB,
g = (d - length)/d with d >= _minLength 1e-6, stiffness x timeScale when < 1,
h = u g stiffness shared by inverseMass / massTotal, moving `position` and
recording constraintImpulse; damping moves positionPrev along the normal by
damping x (n . relative velocity); torque from cross(point, h)), solveAll
(constraints with a missing/static side FIRST, then body-body), preSolveAll
(re-apply constraintImpulse), postSolveAll (x _warming 0.4), and their place in
Engine.update: before collisions AND again after the position solve, each
constraintIterations times (n-gon: 1). create(): length = the distance at
creation, stiffness || (length > 0 ? 1 : 0.7), damping || 0.
The C had: force-based springs (mob_apply_springs), pins SET but never
APPLIED, and mob-mob links solved once per frame in mobs_loop with no warming.
Now: Mob.constraintImpulse; mob_constraints_preSolveAll / solveAll /
postSolveAll run in both engine passes; springs (cons, cons2), pins and
consBB all go through them. All mob constraints have pointB = (0, 0): torque 0.
Tethers: pulsarBoss, quasarBoss, shieldingBoss and shooterBoss create theirs
by setTimeout(2000) at the boss's position THEN, length 0 (pulsar/quasar
0.0001 / 0.3, shielding 0.0001 / 1, shooter 0.00004 / 0.2; the delays read from
the JS). The C pinned pulsar and quasar at spawn, never tethered shielding,
and faked shooter's with a force. constraintPB pins a BLOCK (body[i]) in the
JS; the C pinned mob[i]: now body_cons_pin.
Two old checks asserted the pin at spawn; now: none at spawn, a length-0 pin
2000 ms later. All other 3312 checks passed unchanged.
Test [301]: 7 checks against Matter's arithmetic (50 / -50, warmed -20,
damping +2, timeScale, 37.5 / 87.5, both passes -> 15 exactly, a tether
holding in the engine). Mutants (6): all caught; the second-pass mutant first
SURVIVED; the hand-worked one-step check (15 vs 30) catches it.
STILL OPEN: block constraints (body_cons_solve) have no constraintImpulse
warming; constraints run per mob in slot order (Matter: creation order).

## Turn 187: verify bosses (2/2 part): growBoss and laserBoss 1:1

- growBoss (spawn.js:3909): the C called an invented mob_grow, used
  seePlayerCheck (JS: alwaysSeePlayer), never set isBuffBoss/buffCount or dr
  0.2, and dropped a boss power-up from EVERY cell. Now: a cell's death buffs
  every surviving cell of the culture (accelMag +0.000024, Body.scale 1.135 via
  mob_scale_body: radius AND vertices); only the last cell drops the boss
  power-up, the others leave no body and spawn a random power-up; the
  separation step ASSIGNS this.force (the last match wins, overwriting
  attraction()).
- growBossCulture: nodes = 12 + min(10, 0.25d) is NOT an integer; the JS
  loop runs ceil(nodes) times and sideLength uses it unrounded (the C
  truncated it); constrain2AdjacentMobs gets ceil(nodes).
- laserBoss (:9651): the C fired its 3 beams from vertexAngle0..2, set ONCE
  to the spawn position and never updated; kept firing while stunned; set
  the angle without anglePrev; signed the rotation by difficulty (JS:
  level.levelsCleared > 8, times the horizontal flip); orbitals at chance 1
  (JS default); and replaced the tether (setTimeout 2000, stiffness 1,
  damping 1) with frictionAir. Now 1:1: beams from the real vertices via
  vertexCollision (7000; no player while cloaked; damage then +30
  immunity), rotation stops while a slow status is present.
- vertexCollision moved earlier in spawn.c (laserBoss precedes slasher).
- staircase's old "> 8 mobs" held only thanks to the invented orbital
  chance; it now counts the climb's own mobs (randomMob x10, spawnChance).
Test [302]: 8 checks. Mutants (6): 5 caught. OPEN: the beam-origin mutant
(K3, firing beam 1 from the spawn point) SURVIVES even at radius 150; most
likely another beam (vertex 0 or 2) also crosses the player there, so the
check doesn't isolate beam 1. Next: test each beam in isolation.
STILL TO VERIFY: snakeBoss (276 lines), then the laserLayer pair,
powerUpBossBaby, hopEgg, bomb, hydraBoss2, tendrilBoss.

## Turn 188: laserBoss beam test fixed; snakeBoss VERIFIED (rewrite next)

- laserBoss: each beam is RADIAL (vertex k sits at angle + pi/3 / + pi / - pi/3,
  the beam directions), so a beam from the spawn point lies on the same line
  while the boss sits there: no player position can tell the origins apart.
  The check now moves the boss 400 off its spawn point first; the beam-origin
  mutant (K3) is now CAUGHT. (In play the old C bug only showed once the boss
  had moved; its rigid tether makes that rare.)
- snakeBoss (spawn.js:7936, 276 lines) compared line by line. The C is a
  RECONSTRUCTION. Findings, all to fix in the rewrite:
  * shape: JS sides 0 -> Bodies.circle (15 vertices at r 15); C 8 sides.
  * redMode / blueMode: ONE Body.scale step per mode entry (1.01 if r < 25 /
    0.96 if r > 14): their requestAnimationFrame loops requeue only when
    JumpDistance === 20 / 37, and it is only ever 0, 13 or 30. The C scaled
    the radius only, and every frame (do() re-entered the mode each cycle).
  * trail damage: Matter.Query.ray([player], h[i], h[i+1], 10) (a 10-wide
    rectangle by SAT against every player part, sensors included:
    m_part_polys), 0.15 x damageScale, +60 immunity, then the whole history
    collapses onto the head. C: an invented point-segment distance, 0.04,
    no extra immunity, no collapse.
  * blink every delay = 3 + 2 CDScale (doubled when slowed/stunned),
    regardless of awareness: chase the nearest map-visible power-up within
    3000 (eat within JumpDistance + 2r: store its name, heal 0.25, history
    +4 if < 200), else the visible uncloaked player (seePlayer.yes,
    locatePlayer), else (recall) lostPlayer and the last position if cloaked
    or a 55-step m.history lock-on, else stop. move(): force 0, translate by
    JumpDistance, velocity and angular velocity 0, history push (newest at
    the END) + shift (oldest out), then EAT every non-invulnerable,
    holdable block within 150 (removed, heal 0.25).
  * history: starts as 20 points, grows by 9 on each threshold and 4 per
    power-up while < 200 (C: 64-entry array, pushed at the front).
  * onDamage thresholds 0.75/0.5/0.25 -> invulnerable 200, blueMode; ends ->
    redMode. setDensity 0.06, frictions 0, mask bullet|map, memory 900.
  * onDeath: boss power-up, then each eaten power-up by name, one per
    animation frame, from a random tail segment (+-12.5), while powerUp
    count < 300. C: random power-ups along the tail.
  * spawn: a 30-cycle ephemera snapping the history onto the head.

## Turn 189: snakeBoss rewritten 1:1; Bodies.circle in mobs_spawn

- mobs_spawn: Matter's Bodies.polygon returns Bodies.circle for sides < 3:
  sides = ceil(max(10, min(25, radius))), made even (r15 -> 16, r30 -> 26,
  r9 -> 10, r11 -> 12), then a polygon with that many sides; mass = the
  POLYGON's area. The C laid out a TRIANGLE with a PI r^2 mass: every circular
  mob (spawn.bullet's default sides 0, zombies, snakeBoss, ...) had the wrong
  shape, mass and inertia. All prior checks passed with the fix.
- snakeBoss (spawn.js:7936), from the turn-188 findings: a 16-vertex circle
  head; history in its own table (20 points, newest LAST: push + shift while
  moving, +9 per threshold and +4 per eaten power-up while < 200); the tail
  as Matter.Query.ray([player], h[i], h[i+1], 10): a 10-wide rectangle by
  SAT against the four player parts (zero-length segments never collide, as
  Matter's degenerate rectangle has zero-length axes), 0.15 x damageScale,
  +60 immunity, then the history collapses onto the head; a blink every
  3 + 2 CDScale (doubled when slowed/stunned): power-ups, then the visible
  uncloaked player, then the last position / 55-step history, else stop;
  move() eats holdable, vulnerable blocks within 150 (JS body.splice(i, 1)
  WITHOUT i-- skips the next block: kept), heals 0.25; redMode / blueMode set
  JumpDistance 13 / 30 and scale ONCE on the next frame (their rAF loops
  never requeue); onDeath: boss power-up, then each eaten power-up by name,
  one per frame (rAF via the timer queue), from random tail segments, while
  powerUp count < 300; the 30-cycle spawn ephemera. Snake slots are reclaimed
  once their snake is gone (kept while its death sequence runs).
- Old checks read the C's trailLen and asserted the trail grows as it moves
  (the reconstruction); now: 20 points, unchanged while moving, +9 at a
  threshold.
Test [303]: 9 checks. Mutants (7): all caught.

## Turn 190: verify (3 of 7): bomb, hopEgg, powerUpBossBaby rewritten 1:1

- spawn_bullet_ex(where, tier, radius, sides): JS bullet(x, y, tier,
  radius = 9, sides = 0); spawn_bullet keeps the default circle.
- bomb (spawn.js:12655): the C's do() saw, chased and attracted like a mob,
  and its death sprayed a ring of 5. JS: do = gravity + timeLimit only;
  setDensity 0.00005, timeLeft 140 + floor(30r), g 0.001, leaveBody /
  isDropPowerUp false, isBadTarget, isMobBullet; death: 3 FIVE-sided bullets
  r/3: mob[len-1] = 8 x rotate((1,1), 2 PI r) (speed 8 sqrt 2), mob[len-2]
  likewise, mob[len-3] = -8 x normalise(v1 + v2).
- hopEgg (:4437): the C egg was invented (8 sides r12, gravity, hatching a
  HOPPER after 240..359, tier 3, signature (x, y, radius)). JS: (x, y, tier),
  10 sides r 9 + floor(3r), density 0.0001, frictionAir 1, dr 2, mask
  bullet|body, a mine, isUnstable, isInvulnerable (only blocks the block /
  ice-9 interactions), hatchTimer 440 + floor(120r) -> hopBullet; touching
  any player part (Query.collides, unless cloaked + intangible, or immune)
  starts the countDown ceil(4r); then death, damage within explodeRange
  (210 + 140r; 0.01 x scale, x0.2 with radioactive resistance), energy -0.1,
  and every mine within range + 50 starts exploding.
- hopMother.dropEgg (:4397): mob cap 360 (x0.5 with isHideHUD: not in the C),
  finds the ground (30 px down, map or block), egg 10 above, the mother's
  tier (the C: a fixed radius 12 at +0.3r).
- powerUpBossBaby (:3982): the C dropped a boss power-up on EVERY death, split
  while > 1 vertices at radius x0.8, and had no invulnerability, onHit or
  held power-ups. JS: at 9 vertices a boss power-up + heal + 2 ammo, else
  foundPlayer (uncloaked); dr 0.21 after 30 + d invulnerable cycles; onHit:
  ejectTech -> accelMag and density x1.4; do: holds the FIRST min(powerUps,
  vertices) power-ups on its vertices (mask 0, setPosition, setVelocity 0),
  seePlayerByHistory(50); death: leaveBody false; while > 3 vertices no drop
  and a child with vertices - 1 at the DEFAULT radius 60 and the parent's
  velocity; all power-up masks back to map|powerUp.
- Old checks encoded the invented egg (8-gon tier 3, g 0.002, timeLeft
  240..360): now the JS values.
Test [304]: 11 checks. Mutants (6): all caught; three first SURVIVED (hatch
counted mobs, a hopper counts the same; the baby's death never counted
power-ups; the bomb's attraction aimed at its own position) and the checks
were strengthened.
STILL TO VERIFY: laserLayer, laserLayerBoss, hydraBoss2, tendrilBoss.

## Turn 191: verify (6 of 7): laserLayer, laserLayerBoss, tendrilBoss 1:1

- vertexCollision block moved near the top of spawn.c (above spawn_bullet)
  with vertex_collision_mapOnly and a new vertex_collision_bodyPlayer
  ([body, [playerBody, playerHead]], or [body] when cloaked: NOT the map).
- laserLayer (spawn.js:8951): the C's do() was invented (a 900-long beam
  toward the player every 180, a distance burn 0.004 every 10). Now: the
  square turned by PI with vertices 0 and 2 pushed to 2r IN PLACE (mass and
  inertia stay the square's), Body.rotate random (anglePrev moves too: the C
  set only angle, a phantom spin), density 1.4; addLaser every laserDelay
  (150 + floor(120r)): map-only rays 6000 each way at angle + PI/4, missing
  ends at seeRange, ordered top to bottom, velocity and spin x0.05, cap
  laserLimit (1, or 2 at difficultyMode >= 3), drift goal refresh; fireLaser:
  vertexCollision on blocks + player, fade +0.01 until > 0.99, then a hit
  does 0.03 x damageScale + normal immunity and splice(i, 1) WITHOUT i--
  (the next beam is skipped: kept). `this.distanceToPlayer < 1000` compares a
  METHOD (mob.js:326) with a number: always false, so the jump-away never
  runs. drift toward the player (accelMag) or driftGoal (0.00002); torque =
  lookTorque x inertia x 0.6.
- laserLayerBoss (:9100): the C swept instant damaging rays and misused
  targetingTime / fireDir.x for laserLimit / fireDelay. Now: the same shape;
  density 0.03, dr 0.36; thresholds -> invulnerable 90, laserDelay 130; two
  beams per cycle (through m.pos at angle + 3PI/4 and through itself at
  angle + PI/4); fade +0.007, and the cap is applied only as a beam finishes
  fading (fade = 1, shift past laserLimit 2..4, then BREAK); drift 0.00001,
  torque x0.9 inside drift. Laser arrays widened to 8 (the JS array is
  unbounded).
- tendrilBoss (:5604): the C ring was invented (3 arms of r16 strikers +
  a dodger, 0.04 / 0.1 links), do() added seePlayerCheck and the reactor,
  death left the tendrils alive. Now: each ring (at spawn and each
  threshold) is 7 dodgers in a row (x + 1.5r + 40i) and 7 strikers in a
  column (y + 1.5r + 40i), r12 tier 1, no drops, the first two of each
  attached to the boss (0.02 / 0.03) and chained by constrain2AdjacentMobs;
  `targets` (the boss and every tendril, by id) die with the boss; do() has
  NO seePlayerCheck and NO gravity (g is set but unused).
Test [305]: 11 checks. Mutants (7): all caught.
STILL TO VERIFY: hydraBoss2 (275 lines).

## Turn 192: verify (7 of 7): hydraBoss2 + tendrilBody 1:1. The list is done.

- hydraBoss2 (spawn.js:5851): only lines 1-140 are live; 141-275 are a
  commented-out older version (sneakyStrikers): not ported. The C built 3
  random arms at every threshold (invented), used the reactor, accelMag
  0.0002 (JS 0.0006), and the generic boss death. Now: seePlayerFreq =
  floor(30 + 20r) then 70 (the discarded draw kept); friction 0, frictionAir
  0.004, lookTorque 0.0000008, dr 0.045, density 0.002; onDamage only starts
  60 invulnerable cycles; ring(0.3) grows when that ENDS (and at spawn):
  floor(9 + 20 - 20 health) mobs, angle += 0.3, d = i x spacing (24, x0.9
  after each), from position + (1.2 x spawn radius, 0); the last is a
  sliceSpiderLeg r14 (the head), the rest tendrilBody; frictionAir 0, tier 1;
  the first two attached to the boss (0.08, damping 0) and
  constrain2AdjacentMobs(tendrils, 0.08). do(): a tendril whose head is dead
  dies whole; death kills every target.
- QUIRK: spawn.tendrilBody(x, y, mobRadius) passes 3 arguments to
  tendrilBody(x, y, tier, radius = 10): 14 lands in TIER and the radius is
  10 (the tier is then reset to 1). The bodies are r10; only the head is r14.
- tendrilBody (:6126): the C set accelMag 0.0007 accelScale (never set in the
  JS: mobs.spawn's default stands) and isBadTarget on the MOB; the JS line is
  `m.isBadTarget = true`, the PLAYER (a slip for `me`), so the segments stay
  ordinary targets. Three old checks relied on those (one identified segments
  by isBadTarget): updated.
- A slip in this turn's edit deleted spawn_tendrilBody (the one-line
  tendrilBody_do before it made the brace search end at the next function);
  caught by the linker, restored with the intended changes.
Test [306]: 5 checks. Mutants (6): all caught.
THE "TO VERIFY" MOB LIST (turn 152) IS COMPLETE.

## Turn 193: the level-constraint system 1:1 (level.js:526-1052, index.js:24)

- level.constraint: 21 entries (the 22nd, "no pause while choosing", is
  commented out), each effect()/remove() ported: half fire rate, exploding
  blocks, hallucinations, reduced healing, no health bar, reduced energy
  regen, lower max health, spawn wimps, low damage after power ups, taking
  damage heals mobs, death heals mobs, more shielded mobs, higher JUNK
  chance, fewer choices, power ups in stasis, some mobs respawn, no
  duplication, double ammo cost, lower max energy, slow bots, blurry choices.
- seededShuffle(level.constraint) (index.js:24, Math.seededRandom) runs in
  simulation.startGame BEFORE populateLevels resets Math.seed; the array is
  shuffled IN PLACE, so the order carries over between games (lcOrder is
  persistent). Checked against a reference computed from the JS formula.
- setConstraints: removes all, then (not final/null/initial, not training,
  player alive, levelsCleared) one at difficultyMode > 4 and a second at
  > 6, walking constraintIndex (wrapping) through the shuffled order.
- exploding blocks: an ephemera (until the level changes) that marks blocks
  touching the player's PARENT body (Matter.Query.collides(player, body):
  the hull of all four parts, Andrew's monotone chain as in Vertices.hull)
  with a 120 timer (paused while time-dilated); at 0 the block is dropped if
  held, removed (body.splice without i--: the next block is skipped that
  frame), and explodes the next frame if still on that level. spawn wimps:
  an ephemera spawning a WIMP at the entrance every 720 after 3000 while
  "spawn wimps" is a current description. hallucinations / slow bots: their
  requestAnimationFrame via the timer queue.
- BUG FIXED: powerups_directSpawn DROPPED power-ups while isNextLevelPowerUps
  ("ports with levels"); the JS stores them in powerUps.powerUpStorage. Now
  stored, and released by remove() one per 10 cycles near the player.
- Readers that were "NOT PORTED: no such flag": level.isLowHeal (player.js:600,
  heal x0.5; reset in startGame, simulation.js:918), level.isMobDeathHeal
  (mob.js:1245, +0.33 within sqrt(500000)), level.isMobRespawn (mob.js:1291,
  0.25 -> randomMobByLevelsCleared 1000 ms later); sucker's
  `if (level.isMobShields) spawn.shield(me, x, y)` (spawn.js:5045) added.
- NOT WIRED: setConstraints' caller is level.start() (and the difficulty
  menu), part of the unported game flow (index.js / simulation.js, phase
  G): the C has no level progression yet. level_setConstraints() is public;
  hallucinationMob is reachable through it once level.start exists.
- newLevelOrPhase (level.js:392) is the per-level TECH routine, not part of
  the constraints: still NOT PORTED (next).
Test [307]: 15 checks. Mutants (8): all caught; the "second constraint at
mode > 5" mutant first SURVIVED (mode 5 can't tell); a mode-6 check added.

## Turn 194: level.newLevelOrPhase (level.js:392) 1:1; its call sites wired

- level_newLevelOrPhase(): cancelTechCount / tokamakHealCount reset; buffedGun
  advances and wraps, switching to it under isGunCycle / isGunChoice when a
  gun is active; isSwitchReality (not on level 0): the console's
  `${Math.random()}` still DRAWS, m.switchWorlds() (the "many-worlds"
  argument is unused: player.js:346), a tech at the player +50 / -50r;
  isHealLowHealth: spawnDelay("heal", floor(5 x missing health or energy), 8);
  interestRate: ceil(rate x research) and ceil(rate x coupling / 3), rate
  x1/5 on "final" (unless onLevel is the last, lore, entry); interestRateGuns:
  ceil(sum of finite ammo/ammoPack x rate / guns / 2) ammo; isEjectOld: the
  loop meant to find the OLDEST tech overwrites index on every match, so it
  ejects the LAST qualifying one (kept), m.damageDone x1.1^count.
- finalBoss (spawn.js:562): called after the new mode's enter() and
  totalModes++, inside the C's mode guard (past the last mode the JS throws
  on undefined.enter(), so nothing after it runs either). Two placeholder
  comments removed. The boss's do() runs only once damaged (health < 1).
- subway (level.js:4256/4259): checkGate called it via no-op stand-ins
  (`subwayStationNumber = subwayStationNumber`). Now the real calls. BUG FIXED
  in checkGate: the JS acts only on the frame the button is PRESSED
  (`if (isUp) { query(); if (!isUp) ... }`); the C acted whenever it was UP,
  every frame, without querying. level_button_query() exposes button.query().
  NOTE: subway's level.custom, which runs checkGate each frame, is not yet
  ported (a level gap), so the gates are only reachable by tests for now.
- level.start() (game flow) is the third caller: not yet ported.
Test [308]: 9 checks. Mutants (7): all caught; two first SURVIVED (x1/4 vs
x1/5 and a missing /2 rounded to the same integer); the inputs were changed
to values that separate them.

## Turn 195: level.start, the exit, nextLevel, clearNow: real level progression

- index.js's frame (simulation_main_cycle): cycle++, m.cycle++, then
  `if (clearNow) { clearNow = false; clearMap(); level.start(); }`. The C set
  clearNow (nextLevel, startGame, a tech) but NOTHING consumed it: no map
  ever changed. Now consumed.
- level_buildByName (level[name]()): a table of the 74 C builders for the 82
  names the playlist can hold (playable, community, training, initial,
  final, reactor, subway). NOT PORTED: initial, arena, biohazard, intervals,
  soft, temple, underpass, zenith. An unported name FAILS LOUDLY; no map is
  substituted (n-gon has all 82). NOTE: underpass() and cantilever() are
  separate JS levels; the C's comment calling cantilever "underpass" was wrong.
- level_start (level.js:97): setConstraints; level 0 builds walk (training)
  or initial (`if (true)`: the construct-mode else is dead code); later
  levels setSpawnList + the playlist map; respawnBots, resetHistory,
  fieldCDcycle = cycle + 15, isDeathTechTriggered; quantum Zeno (isNoDeath:
  0.01 health for a research, heal 16 after 800 ms, a time-stop ephemera
  whose colour still draws Math.random(); else death next frame);
  isDeathAvoidedThisLevel; forever drones (endCycle Infinity); dark matter;
  WIMPs (their default x/y draw spawn.js's stream; 7 research each); the
  plasma ball fires; field 8's position; blockDupCount; newLevelOrPhase.
  NOT PORTED (their systems don't exist in the C): eigenstate (m.eigen), the
  wire, the digital pet report, localSettings (runCount, entanglement), the
  isDecoupling marker, field 8's collider. Display: canvas/camera/zoom/paths.
- level.exit.drawAndCheck (:1342): every one of the 82 playlist levels calls
  it in custom(), so it runs from level_run_fields: in the door box (x..x+100,
  y-250..y+35), vy < 0.15, not flipping: +3 (0.5 below 0 health), else -3;
  past 100: nextLevel. The training/play prompt needs
  localSettings.isTrainingNotAttempted and a menu: not modelled (behaves as a
  returning player).
- nextLevel: the training finale's setTimeout(6000) (pause, exit back on,
  world cleared; splashReturn NOT PORTED). An older test drove training past
  the end and leaked that pause into later tests: it now checks the finale
  and cleans up.
- spawn_rnd(): spawn.js's stream for callers outside spawn.c.
Test [309]: 9 checks; hallucinationMob is now reachable in real play.
Mutants (6): all caught.

## Turn 196: level.initial (level.js:3705) 1:1; map friction fixed engine-wide

- level_initial(): level 0 gets initialPowerUps, the difficulty power-up at
  (-60, -950), the five wire mobs (unless cheating / ship mode; build's
  experiment mode is not in the C) and the floor-hole lid; a later visit
  schedules 60 sneakers (2000 + 500 i ms, while "initial" is current). 24 map
  rects on level 0 (23 later), the exit (2800, -335), spawn (460, -100),
  zoom 1600, three exit-step blocks, the instructions power-up next frame.
  custom(): every 30 cycles power-ups above y -1000 get a random x force
  (0.01 (r - 0.5) mass); cheating removes the instructions power-up. NOT
  modelled: the wire lighting / run-count drawing; localSettings
  (levelsClearedLastGame = 0: no returning-player bonus). Registered in the
  level dispatch: a fresh game now starts at level 0.
- MAP FRICTION (engine-wide): spawn.mapRect is a plain Bodies.rectangle, so
  Matter's defaults apply (friction 0.1, frictionStatic 0.5; addToWorld only
  sets the filter and isStatic). The C gave EVERY map contact friction 1.0.
  Pair friction is min(A, B), so it changed nothing for the player (0.002),
  but blocks and mobs with friction above 0.1 had too much grip on the map.
  Now each map Poly carries its friction (set in its one creation helper);
  map pairs use a new MB_MAP ref (static, like MB_NONE) so the solver reads
  the piece's values; initial's two roof slabs set 0 / 0. All 3398 prior
  checks passed unchanged.
- power-ups: PU_INSTRUCTIONS added (size 130; its effect stops the player;
  the instructions menu and its pause are NOT PORTED with the menus: a pause
  without the menu's "continue" would never end). PU_DIFFICULTY's size was a
  stub (15): now 80 / difficultyMode^1.5.
- [309]'s "unported name fails" check now uses arena.
Test [310]: 11 checks. Mutants (7): all caught; the MB_MAP-ref mutant first
SURVIVED (the fallback 0.1 equalled the ground's 0.1); the check now uses a
0.05 piece.
Level builders: 75 of 82; NOT PORTED: arena, biohazard, intervals, soft,
temple, underpass, zenith.

## Turn 197: the seven community maps, investigated (none ported yet)

Sizes (live lines): temple 1482, biohazard 849, underpass 2224, arena 1658,
soft 518, zenith 1322, intervals 520. Blockers found:
- PHYSICS-ONLY BODIES: soft (3), arena (3), zenith, underpass, biohazard (1
  each) Composite.add bodies to the world WITHOUT pushing them into n-gon's
  body[] array. Everything that iterates body[] ignores them (block gravity,
  the field's grab, vertexCollision(..., body), explosions, block-eating).
  The C keeps every block in world.bodies, and its game systems iterate that
  list: 75 loops (~16 physics core: engine/matter/physics; ~59 game logic:
  level 31, player 10, spawn 8, bullet 5, mob 2, tech 1, simulation 1).
  NEEDED FIRST: a PBody flag (not in body[]) and an audit of each game-logic
  loop against its JS counterpart (body[] -> skip; Composite.allBodies ->
  include).
- soft (level.js:37637): a portal pair; three pinned cloths (createCloth:
  circles r (w+h)/4 = 25, links 0.06 / 0.001 right and down; DIAGONAL links
  0.02 are created but NEVER added to the world, only to the array; stayStill
  pins length 0 at stiffness 0.001, x100 on edge columns, which can exceed 1;
  clothOptions frictionAir 0.005; soft.gravity adds mass x simulation.g each
  frame because the nodes aren't in body[]); breaker / destroyer (random
  link / pin removal) and annihilate, triggered at x > 425 then y > 1300 (the
  latter after setTimeout 1000); lasers from a 7-point mapVertex's vertices
  0-5 on sin periods 50/51/52, damage 0.5 / dmgToPlayerByLevelsCleared + 60
  immunity; a 6-sided laserBoss variant firing from every vertex on
  sin(2 PI cycle / (50 + i)) > 0, rotation sign WITHOUT the horizontal flip;
  11 pulsars; bouncyBody = the last debris piece, restitution 0.9.
- intervals (level.js:41422): a WebAudio + mouse quiz (12-tone and 41-EDO
  intervals, 20 questions per chamber, three techs and the exit door for a
  perfect score). The logic is portable; PLAYING it needs in-world text,
  mouse-picked buttons and audio, which the C does not have yet (menus/UI).
- temple: no blocker (no physics-only bodies, mouse or audio), but large
  (four custom mobs).
PLAN: (1) the physics-only flag + the 75-loop audit; (2) soft, zenith;
(3) temple; (4) underpass, biohazard, arena; (5) intervals with the UI work.

## Turn 198: physics-only bodies (PBody.isNotBodyArray) and the loop audit

n-gon keeps two lists: the Matter world (everything that collides) and its
own body[] array (the blocks the game knows). Some community maps
Composite.add bodies to the world WITHOUT pushing them into body[] (soft's
cloth nodes, ...). Every n-gon system that iterates body[] ignores them,
including GRAVITY: simulation.gravity() is addGravity(body, g) over body[]
(engine.js:16 turns Matter's own gravity off), which is why soft adds its own.
The ONLY JS loops over the whole world are the training-finale and finalBoss
"remove every body" cleanups (world_clear does that in full) and wireFrame()
(debug drawing).
Rule: the physics core INCLUDES them (Matter integrates, detects, solves and
constrains every world body; n-gon's collision events also see them: they
carry classType "body"); every game-logic loop and every body[] query SKIPS.
Audit of all 77 C sites over world.bodies:
- physics core, include (9): engine.c bodies_update, detector_collisions x5,
  engine_matter_step (clear forces); matter.c post-solve; physics.c's
  integrate loop.
- skip (53): simulation_gravity; b_explosion (reverse loop); the queries
  (query_point_body_index, query_ray_hits_body x2, query_rect_body_index,
  matter_query_region_bodies, query_mob_touches_body,
  vertex_collision_js / _bodyPlayer); level fields (wind, boost, mover,
  hazard, fizzler, vanish, button, portal, corridor mover, factory, hold,
  gravitron, turbine, interferometer, testChamber, towers, training recycle,
  transport, flips, lc_explode); player (field grab m_lookForBlock,
  negative mass x2, pilot wave, wormhole, time stop / wake); bullets
  (drones, harpoon rail, neutron, vacuum); mobs and bosses (curl, block
  boss, launch pusher, pushAway, snake, sucker boss x2); tech blockJump;
  block lifetimes.
- not iterations (15): 5 bounds checks (standingOnBody etc.: standing comes
  from collision pairs, which include them, as in n-gon) and 10 array
  compactions on removal.
INDEX-DEPENDENT logic must use n-gon's body[] index: hazard's lift
max(1.04, 1.09 - 0.01 i) counts body[] members only.
NEW LOOPS over world.bodies must be classified the same way.
Test [311]: 7 checks. Mutants (6): all caught; the hazard-index mutant first
SURVIVED (untested); a check with a physics-only body ahead of the block now
catches it.

## Turn 199: Bodies.fromVertices placement fixed engine-wide (soft deferred)

- Matter.Bodies.fromVertices(x, y, path) puts the shape's AREA-WEIGHTED
  CENTROID (Vertices.centre) at (x, y): a single part is Body.create'd at
  {x, y} (its vertices recentred on their centroid), a decomposed one gets
  Body.setPosition(compound, {x, y}). Convex paths are first
  Vertices.clockwiseSort'ed (by angle around the vertex mean). The C placed
  the PATH ORIGIN at (x, y), unsorted: 218 of level.js's 280 live vertex
  shapes have their centroid off the origin (180 by more than 20 px), so they
  sat in the wrong place in most ported maps. Fixed for spawn.mapVertex,
  mapVertexNow, bodyVertex and bodyVertex_opts (matter_fromVertices_local).
- spawn_bodyAddPoly kept the INERTIA of its 1x1 placeholder rect: now
  4 * Vertices.inertia(local, mass), as Body.setVertices does.
- CONCAVE paths: n-gon loads poly-decomp (index.html: decomp.min.js), so
  Matter decomposes them (makeCCW, removeDuplicatePoints, quickDecomp) and
  the compound's vertices come from setParts' hull. NOT PORTED (the library
  isn't in the uploads): 2 shapes, LaunchSite's self-intersecting
  "0 0 -500 600 100 0 -400 600" (level.js:34565) and soft's 7-point laser
  emitter (level.js:38098); they keep the old placement and are reported on
  stderr. soft's lasers index that emitter's vertices 0-5, so soft waits for
  poly-decomp (upload lib/decomp.min.js).
- All 3415 prior checks passed with the fix.
Test [312]: 2 checks against a Matter-computed reference (soft's first path:
v0 at (900, 376.19), the C had (1000, 100)). Mutants (4): all caught.

## Turn 200: concave hull fallback; Matter.Constraint for blocks (soft next)

CORRECTION to turn 199: n-gon does NOT load poly-decomp (index.html:344
has `<!-- <script src='lib/decomp.min.js'></script> -->` commented out). With
no decomp, Matter's Bodies.fromVertices does `g = isConvex ? clockwiseSort(g)
: hull(g)`: ONE part either way, centred on its centroid. Concave paths now
use Vertices.hull (sort by x then y; lower chain forward, upper backward,
popping while cross3 <= 0; upper.pop(), lower.pop(); upper.concat(lower)).
LaunchSite's self-crossing shape and soft's 7-point laser emitter are fixed:
the emitter's vertices 0-5 are (200,300) (0,500) (-200,300) (-200,-300)
(0,-500) (200,-300) around its centroid (path (0,-300)). Nothing is blocked.

BLOCK CONSTRAINTS rewritten to Matter's Constraint.solve (as the mob ones,
turn 186). The old body_cons_solve: no warm start (constraintImpulse,
_warming 0.4), skipped links < 1e-6 (Matter clamps to _minLength), never
scaled stiffness < 1 by timeScale, ignored the TORQUE of an offset pin
(cross(pointA, h) / (iM + iI) x iI), inverted the body-body damping, and
solved in creation order (Matter: constraints with a missing or static side
first). PBody.constraintImpulse(+Angle); body_cons_preSolveAll / solveAll /
postSolveAll run with the mob ones in both engine passes; body_cons_remove
marks a constraint dead without shifting indices.
BUG FIXED: body_cons_add / body_cons_pin reused a slot after body_cons_clear
WITHOUT clearing pointB, so a new pin could inherit a previous level's
attachment offset (and torque). Slots are now cleared on allocation.
Limits raised: MAX_BODY_CONS 512 -> 2048 (soft needs ~956), MAX_POLY_VERTS
20 -> 32 (its cloth nodes are 26-gon circles).
All 3417 prior checks passed with the new solver.
Test [313]: 10 checks against hand-worked Matter values (pin 50 / -50, warm
-20, damping +2, links 37.5 / 87.5, the pin-before-link order 100 / 200,
Matter's torque, both passes 15, removal, both hulls). Mutants (6): all
caught; the solve-order mutant first SURVIVED (untested); the order check
now catches it. One engine test inherited timeScale 1.1 from an earlier
test: harmless here (the stale-pointB bug was the real cause), now explicit.

## Turn 201: level.soft (level.js:37637) 1:1

- three cloths (createCloth with stayStill, constrictionStrength 0.001):
  (-100,0) 20x6, (-2000,2375) 31x4, (-3950,125) 36x3 nodes; each node a
  Bodies.circle r25 (a 26-gon), Matter's friction 0.1 / 0.5, frictionAir
  0.005, mask player|body|bullet|mob|mobBullet (NO map), PHYSICS-ONLY
  (isNotBodyArray: Composite.add, not body[]); links right and down 0.06 /
  0.001 (length = the gap), interleaved per node as in the JS; the diagonal
  0.02 links are pushed to the cloth's array but never added to the world
  (kept as -1 entries so breaker's random picks match); pins at node +
  (25, 25), length 0, stiffness 0.001, x100 on the first/last column.
  Counts: 404/393/317 link entries, 120/124/108 pins.
- custom (runs before customTopLayer, so its field is pushed FIRST, then the
  portals, then the top layer): x > 425 -> breaker(cloth0, 0.7) +
  destroyer(cloth0); y > 1300 -> setTimeout(1000): breaker(clothArray[0], 1),
  annihilate, splice. customTopLayer: portal queries, the emitter lasers on
  sin(2 PI cycle / 50, 51, 52) > 0 for vertex pairs (0,3) (1,4) (2,5) of the
  concave emitter's Matter hull, then soft.gravity (mass x g) on every cloth.
- lasers: vertexCollision over map, body[] and the player (unless cloaked),
  7000 long; a hit does m.takeDamage(0.5 / dmgToPlayerByLevelsCleared()) and
  +60 immunity. dmgToPlayerByLevelsCleared = 0.5 x levelsCleared, so at 0 the
  JS divides by 0 (m.takeDamage's 0.4 x maxHealth cap then applies); soft is a
  community map, so levelsCleared > 0 in play.
- laserBoss (soft's own): 6 sides r30, tether after 2000 ms (1 / 1),
  frictionAir 0.03, orbitals at r + 50 + 200r (default chance), density 0.03,
  dr 0.25, boss power-up; rotation sign from levelsCleared only (no flip);
  do(): a Math.random() draw for the flashing fill, then (unless stunned)
  rotate unless slowed, and fire from every vertex i on
  sin(2 PI cycle / (50 + i)) > 0.
- map: 32 rects + 2 bumps, the entrance at (-350, 0), exit (1075, 20), zoom
  1800, a 1250x50 block, 5 debris piles (the last debris piece: restitution
  0.9), 2 vertex shapes, 12 pulsars, research, a tech power-up (mask map |
  body | powerUp), the "hard" block (mask + powerUp).
- spawn_tetherLater / spawn_laserHitsPlayer: public wrappers for level.c.
Test [314]: 11 checks. Mutants (7): all caught.
Level builders: 76 of 82. NOT PORTED: arena, biohazard, intervals, temple,
underpass, zenith.

## Turn 202: zenith, stage 1 of 3 (the apostle's brain); NOT yet in the dispatch

zenith (level.js:38573, 1356 lines) is a map PLUS a neural-network boss:
- trainedApostleBrain: two trained 8 -> 12 -> 2 tanh networks ("defensive"
  at spawn, "insane" from half health). think(brain, mob, player, prevTarget,
  hitRecently): inputs dx/1500, dy/1500, min(1, dist/1500), angle/PI,
  (Date.now() % 2000)/1000 - 1, prevDx/1500, prevDy/1500, hitRecently; the
  target is mob + output x 1500. The boss's decisions depend on the WALL
  CLOCK.
- PORTED (src/zenith.c, generated from the JS data with every digit):
  both weight sets, zenith_think(), simulation_dateNow() (CLOCK_REALTIME ms,
  with a test override). Verified against n-gon's OWN think() + weights run
  under Node 22 (Date.now fixed): 4 cases, both brains, max error 4.5e-13.
STILL TO PORT (zenith stays out of levelBuilders until all of it is done):
- stage 2, engine: the apostle's spear is 7 BULLETS (handle, pommel, four
  prongs, a small prong; their do() emptied) joined by Body.create({parts})
  into a COMPOUND body, held by two constraints whose anchors are LIVE
  references (pointA: me.position follows the boss; constraint2.pointA is
  reassigned to me.mouseCoords, the brain's target, every frame). Needs
  compound bullets and constraints acting on bullets.
- stage 3, the boss and the level: apostleBoss (tier 5, density 0.2,
  shield, 2 orbital rings, invulnerability phases, damageThreshold 0.3,
  second phase at health 0.5, the spear's collision damage, upgrades
  eye/heart/arc/shock, spin, onDamage, onDeath with nested setTimeouts and a
  mapRectNow, a helper object with its own do()), the map (116 rects, a
  boost, 24 randomMobs, a level boss, a secondary boss chance), cL (the
  scripted teleport to the arena at (-4650, -14925)), custom and
  customTopLayer.
Test [315]: 3 checks. Mutants (4): all caught (one weight changed in its
6th significant digit moves the output by 6e-3).

## Turn 203: zenith stage 2a (the spear as a Matter compound; live anchors)

- What the spear IS in n-gon: 7 plain Matter bodies (Bodies.rectangle /
  fromVertices with propsIsNotHoldable: no classType, no endCycle) pushed into
  bullet[] with do() emptied, so n-gon's bullet loops never expire or
  process them; their PARENT, Body.create({parts}), is Composite.add'ed (in the
  world, not in body[]: physics-only). Matter filters on the parent: category
  body, mask mobBullet | cat.powerup | body | player | bullet, where
  `cat.powerup` is a typo for cat.powerUp (undefined -> 0): no power-ups, no
  map, no mobs.
- Matter's compound rules, read from matter_min.js: _totalProperties sums
  part masses, areas and INERTIAS (no parallel-axis term) and takes the
  mass-weighted centre. Body.scale, per part: scale the vertices, area,
  mass = parent density x area, inertia = 4 x Vertices.inertia of the vertices
  relative to the part's position BEFORE it is moved (the position is updated
  afterwards); the parent gets the summed area and inertia.
- src/zenith.c: MCompound / MPart with mcomp_rectangle, mcomp_fromVertices,
  mcomp_create, mcomp_setAngle, mcomp_setPosition, mcomp_scale, and
  zenith_spearGeometry (createSpear's exact steps). Verified against Matter
  itself run under Node 22: parent mass 21.5, inertia 4129510.6728, all 25
  part vertices to 5.7e-14.
- NOTE: the older body_add_compound (turn 87, the chairs) uses the
  parallel-axis theorem and collides with the parts' HULL; Matter does
  neither. To be fixed with the compound engine support below.
- Block constraints: anchorMob / anchorGen, a LIVE pointA (`pointA:
  me.position`) read at solve time; body_cons_set_anchorMob.
STILL TO DO for zenith stage 2 (2b): a compound PBody in the engine (per-part
collision with the parent receiving the response; integration of the parent
with the parts following rigidly), the spear's 7 inert bullet[] mirrors, and
then stage 3 (the boss and the map).
Tests [316] (3 checks vs Node), [317] (2 checks). Mutants (5): all caught;
the Body.create inertia mutant first SURVIVED (scale overwrites it in the
spear); a direct two-part check catches it.

## Turn 204: Matter compounds in the engine (zenith stage 2b, part 1); the chairs

- Matter collides each PART of a compound (Detector loops parts 1..n) and
  the PARENT receives the response; the parent's own vertices (the parts'
  hull) only bound it. PBody.compoundShape points to compoundShapes[] (the
  parts in the parent's frame at angle 0). body_part_polys() returns one
  polygon per part (one for a simple body); all six detector sites (block-map,
  block-block, player, mob, bullet, and build_collision's supports) loop over
  parts, with a pair key per part (body_part_key). Bodies are still ordered
  by the parent's id.
- MIRRORS: n-gon sometimes pushes a compound's PARTS into body[] (the house
  chairs). PBody.mirrorOf / mirrorPart: a body[] entry for one part; game
  logic sees it (its own vertices), physics skips it (integration, detection,
  post-solve, the legacy path), and body_sync_mirrors() moves it with its
  parent at the end of each engine step.
- body_add_mcompound(MCompound, partsInBodyArray): the parent from the exact
  Matter build (turn 203); Body.create's defaults (friction 0.1 / 0.5,
  frictionAir 0.01, restitution 0, filter category 1 mask all); with
  partsInBodyArray the parent is physics-only (no gravity).
- THE CHAIRS (level.js:13236): three density-0.0005 rectangles each; parent
  in the world only (so the chairs do NOT fall: n-gon's gravity is body[]-
  only), parts in body[] (isNotHoldable); category 1 until setTimeout(1000)
  sets body / body|player|bullet|mob|mobBullet|map. The C had a hull-colliding
  weld with parallel-axis inertia, in body[] with gravity. Verified against
  Matter under Node: centre (4551.98, -237.50), mass 4.89375, inertia
  41711.45.
- STILL USING the old body_add_compound (hull + parallel axis): ace's welded
  wall (level.c ~10635, 12 parts) and a 5-part ball (level.c ~14545): to
  convert after checking their JS. NOT YET: the spear's 7 inert bullet[]
  entries (they exist only while the spear does; built with the boss in
  stage 3). Pre-existing simplification noted: every map piece shares one pair
  key (0, block) with a block.
All 3446 prior checks passed with the per-part detector.
Test [318]: 6 checks. Mutants (4): all caught.

## Turn 205: ace's wasd and dungeon's wrecking ball as Matter compounds

- Matter's Pair.update takes friction (min) and restitution (max) from the
  pair's PARENTS. A part's own restitution has no physical effect. Both JS
  compounds set restitution 1.05 on PARTS; their parents are plain
  Body.create (restitution 0). The C put 1.05 on the parent (bouncier than
  n-gon).
- dungeon's wrecking ball (level.js:24829): 5 rectangles at density 0.05,
  parts in body[] (isNotHoldable), parent in the world only (so no gravity:
  a pendulum), a point constraint at (-3825, -975) 0.2 / 0.1, and the
  setTimeout(1000) filter (body; body|player|bullet|mobBullet|mob, no map)
  that was NOT PORTED for want of a timer queue. Matter (Node): mass 1000,
  inertia 4166666.67.
- ace's wasd (level.js ace): a DRIVABLE vehicle, not just a wall. 12
  rectangles at density 0.05 (isNotHoldable on all but the first), parts in
  body[], parent in the world only; setTimeout(100): category MAP, mask
  body|player|bullet|mobBullet|mob|map. Matter (Node): mass 28406.25, inertia
  8478828125. ace's level.custom (NOT PORTED until now) is ported:
  wasd.force.y += g x mass (its own gravity); with input.down, touching wasd
  (Query.collides tests the compound's HULL) and isDestroyed: force.x +=
  75 cos(m.angle), the player moves with it; a touching non-boss mob takes
  damage(1, bypassShield); the two doors open while the player is above
  y 25.
- FOUND: isDestroyed is set by ace.slash's onDeath; the C ace_slash is a
  STAND-IN (it calls ace_slasher2). Until ace.slash (a spring-legged boss) is
  ported, aceIsDestroyed stays false, which matches n-gon until that boss
  dies (riding and the mob damage cannot happen before it).
- The old body_add_compound (hull + parallel-axis inertia) has no callers
  left. A second wrecking ball at level.js:27604 belongs to underpass (not yet
  ported).
- Old checks encoded the hull welds and the parents' 1.05: rewritten.
Test [319]: 6 checks. Mutants (5): all caught.

## Turn 206: zenith stage 3, the apostle boss and the map; zenith REGISTERED

- level.zenith: spawn (0, -50), exit (5288, 145), 115 map rects (generated
  from the JS), a boost (2250, PI/2), 24 randomMob(..., Infinity), a random
  level boss (the full list), secondaryBossChance, research, then the apostle.
  custom: cL, a second "exit" box at (-7800, 470) whose exitCount (+3 / +0.5
  dead, -3 outside) past 100 does translatePlayerAndCamera(-4650, -14925)
  into the arena; the screen filter is display.
- apostleBoss: 6 sides r50, tier 5, isBoss, density 0.2, dr 0.14, see 1.5e7,
  hover (elevation / x offset / accelMag / lookTorque from level.js's
  Math.random), a shield, two counter-rotating orbital rings
  (floor(min(15, 3 + sqrt(difficulty))) each). do(): every 600 cycles (160
  below half health) invulnerable +100 and stopped, with a burst + SPIN if it
  remembers the player; seePlayerCheckByDistance, checkStatus, invulnerable(),
  gun.do() BEFORE the phase switch (so the second phase's effects start the
  next frame), the second phase at health < 0.5 (the "insane" brain, spearArc
  9, eye/heart/shock: drawing only), then hover + the brain (think, whose
  target re-aims constraint2). onDamage: 30% of the original health since the
  last invulnerability -> +240. onDeath: boss power-up, on zenith the exit
  moves to (375, -15338) with a mapRectNow, the spear goes.
- the spear: created on the first gun.do() (`if (me.seePlayer)` tests an
  object, always true; the removal branch on !seePlayer is dead), a
  physics-only compound (turn 203/204), mask mobBullet|body|player|bullet
  (`cat.powerup` typo), constraint1 pointA = me.position (LIVE), constraint2
  pointA = me.mouseCoords (re-aimed every frame), stiffness 0.1, damping
  1.815e-7, length 0, pointB +-100 along the boss's angle (rotating with the
  spear). collision(): the spear's HULL vs the player: m.takeDamage(
  sqrt(sqrt(speed)) / 200) every frame, no immunity. spearArc: within 1030,
  player velocity x0.95; arc x 0.1 > rnd -> 0.0004 damage and the lightning's
  24 Math.random() draws.
- its 7 parts in bullet[]: inert in n-gon's bullet logic, but bullet.length
  counts them: bulletInertParts (+7 / -7) is added at the 9 C sites that read
  bullet.length (foam mines x2, spawn-on-death x2, the two endCycle
  formulas, followDelay, drone-on-damage, isDamageFromBulletCount). (iceIX's
  bullet.length < 200 cap has no C counterpart yet.)
- the "zen" ephemera: once the player has been past x < -7500, while the boss
  lives on zenith, inside the region and !(cycle & 300) (BITWISE), a player
  whose head is not clear is put at (-4575, -15175).
- zenith is in levelBuilders. NOT PORTED: arena, biohazard, intervals,
  temple, underpass.
Test [320]: 10 checks. Mutants (5): all caught; the second-phase mutant first
SURVIVED (the check didn't look at the arc); the arc now checked on the next
frame (gun.do runs before the phase switch, as in the JS).

## Turn 207: ace.slash investigated; NO code change (findings for the next turn)

- ace.shield is a NO-OP: it tests `this.allowShields`, and `this` is the
  `ace` object, which never defines allowShields (slash sets
  spawn.allowShields, a different property). The && short-circuits, so there
  is no Math.random() draw and no shield; its mob.unshift is dead code too.
  All four JS calls (slasher2, slasher3, stabber, slash) do nothing; the C ace
  mobs correctly call no shield. ace.groupShield has no guard and matches
  spawn.groupShield (colour and health bar aside): spawn_groupShield is right.
- SYSTEMIC: n-gon's spawn.shield does mob.unshift(me) (spawn.js:14861): every
  shield moves to the FRONT of the mob array, shifting the iteration order
  (first-match loops, processing and draw order). spawn_shield doesn't. The C
  references mobs by stable slot, so this needs an iteration-order layer,
  not a storage shift. Its own item.
- spawn.stabber in C has four bugs: accelMag 0.0006 without x accelScale;
  delay 360 without x CDScale; Body.rotate(me, PI x 0.1) set the angle only
  (Matter moves anglePrev too, so the C stabber starts SPINNING at 0.314
  rad/frame); no onDeath (the spike clamps to 4 x radius; the mob's vertices
  become its leaveBody block).
- MADE-UP MECHANISM: the C stabber's spike is an explicit damage SEGMENT. In
  n-gon the spike is the mob's own vertex moved outward (isVerticesChange), so
  it collides physically and hurts through normal mob contact. A faithful
  port needs vertex mutation on C mobs, and Matter's quirk with it: mutating
  body.vertices does not update body.axes, so SAT uses the OLD edge normals
  with the new vertices (the C recomputes axes per test). To resolve first.
- ace.stabber = spawn.stabber minus tier 2, with ace.shield (no-op), no health
  bar, and isInvulnerable on while spiking (decided from the state BEFORE the
  frame: on the frame the spike starts it is still vulnerable), damage
  reduction 0 when invulnerable else 1.
- ace.slash (to port after the stabber): 6 sides r80, random rotation,
  nodeBalance / nodes2 orbitals with subNodes sub-orbitals (ace.orbital),
  ace.spawnOrbitals(chance 1) rings, density 0.0005, dr 0.1, mask
  bullet|player|body|map, two spring legs (0.00014 / 0.0005, length
  100 + 1.5r: the C hasSprings mechanism), harmField per vertex within the
  breathing laserRange (550 x (1 + 0.2 sin(0.008 cycle))), the sword cycle
  (waiting -> grow -> slash, three laser blades), six ace.stabber(22, 12)
  nodes (density 0.003, dr 0.12, isBoss) ringed (0.02) and spoked (0.02 /
  0.03), a group shield; onDeath sets isDestroyed (unlocks wasd).

## Turn 208: the real stabber (vertex-mutating mobs, Matter's stale axes) + Bodies.polygon rounding

- Matter, read from the source: Body.update translates/rotates body.vertices
  as they are, so a vertex moved in place stays moved, rigidly; the SAT
  (Collision.collides) projects onto body.axes, set by Axes.fromVertices at
  creation and rotated with the body but NOT recomputed when vertices are
  mutated. A spiked stabber therefore collides as its current vertices along
  its ORIGINAL hexagon's normals. Matter under Node, a r30 hexagon with vertex
  2 spiked to 7r, 27x27 grid of 10x10 blocks: 34 contacts (a fresh-axes SAT
  gives 25: 9 phantom contacts are real in n-gon).
- Mob.axesLocal (Axes.fromVertices: normal per edge, keyed by gradient
  toFixed(3); a later edge with the same key overwrites, the first position
  is kept) and poly_collide_ax / poly_collide_mobs: the stored axes are used
  for isVerticesChange mobs at all five detector sites (mob-map, mob-block,
  mob-mob, player-mob, bullet-mob).
- Bodies.polygon builds a PATH STRING with toFixed(3): every mob's vertices
  are rounded to 3 decimals, then centred on their centroid; area, mass and
  inertia come from those. The C used exact cos/sin and the analytic area
  (~2e-4 per vertex; a hexagon got 4 axes instead of 3). mobs_spawn now
  follows Matter (js_toFixed3: ties to the larger). Six old checks asserted
  the analytic values; they now use Matter's own (Node) numbers.
- spawn.stabber, rewritten from the JS. The C drew a separate damage
  SEGMENT with an invented damage rule; the spike is now the mob's own vertex
  (position + normalise(vertex - position) x radius x spikeLength, with the
  CLOSURE radius in do() and this.radius in onDeath). Bugs fixed: accelMag x
  accelScale, delay x CDScale, Body.rotate(PI x 0.1) now moves anglePrev too
  (the C stabbers SPUN at 0.314 rad/frame), setAngularVelocity semantics
  (anglePrev = angle - v), the trigger range from the closure radius,
  this.radius reset on retract, and the missing onDeath (the spike clamps to
  4 x radius; the shape becomes the leftover body).
- ace.stabber (spawn_stabber_ace): no tier 2, no health bar, ace.shield (a
  no-op), invulnerable while the spike is out (decided from the state before
  the frame), damage reduction 0 / 1. The C ace_stabber stand-in is replaced.
Test [321]: 5 checks (vs Matter under Node). Mutants (5): all caught (the
onDeath mutant first crashed the suite; the check now guards the call).

## Turn 209: ace.slash 1:1 on the real stabber (wasd unlocked)

- ace_slash_r replaces the stand-in (ace_slasher2): 6 sides r80, a random
  Body.rotate (angle AND anglePrev), nodeBalance / nodes2 =
  min(15, floor(2 + 4 nb + 0.75 sqrt(d))), dr 0.1, frictionAir 0.02, see 1e6,
  accelMag 0.0004 + 0.00015 accelScale, density 0.0005 (BEFORE torqueMagnitude
  = +-0.00024 x inertia), mask bullet|player|body|map, memory Infinity,
  delay 70 + 70 CDScale, sword to 1100 + 20d growing by max x (0.005 +
  0.0003d), damage 0.07 x dmgToPlayerByLevelsCleared, ace.shield (no-op);
  an orbital ring + subNodes sub-orbitals per node (indexes in the JS's
  reversed mob.length - 1 - i order), spawnOrbitals rings with chance 1
  (loop bound 3 + 0.5 sqrt(d), non-integer); two legs via hasSprings
  (0.00014 / 0.0005, length 100 + 1.5r). do(): harmField per vertex with
  LAST frame's laserRange (0.0003 x dmgToPlayer, energy -0.003), then
  seePlayerByHistory(40), springAttack, checkStatus, the sword (waiting ->
  grow -> slash, three blades from the farthest vertex and its neighbours,
  the neighbours' angles through the JS's degrees round-trip), then
  laserRange = 550 x (1 + 0.2 sin(0.008 cycle)). onDeath: isDestroyed
  (unlocks wasd), removeCons (the springs only, not consBB), boss power-up.
  Six ace.stabber(22, 12) nodes (density x3, dr 0.12, isBoss) with
  spawn.allowShields off, constrain2AdjacentMobs(6, 0.02, loop) = 12 links
  (5 + 4 + 3), 6 spokes (0.02 / 0.03), a group shield of radius 127.
- ace.spawnOrbitals: an explicit chance; the default Math.min(0.25 + 0.005d)
  takes ONE value, so it is not capped at 1 (the C had fmin(.., 1)).
- Mob.isSlashBoss (read at level.js:33080).
- A statistical check (ngon's second boss over 12 random builds) flipped
  when earlier tests changed their draws; both sets are now seeded alike.
Test [322]: 6 checks. Mutants (5): all caught.

## Turn 210: temple, stage 1 of 3 (the engine hooks it needs); NOT yet in the dispatch

temple (level.js:16033, 1597 lines): three rooms, four custom bosses
(secondRoomSuckerBoss, secondRoomPlacerBoss, secondRoomObstacle, a 230-line
thirdRoomBoss) + mobGrenade, an altar object system (Objects.*), handlers
(RoomTransitionHandler, LogicHandler, WaveHandler, DrawHandler), its own PRNG
(RNG(x)), and overrides of m.death and level.nextLevel.
PORTED this turn (generic engine hooks):
- MICROTASKS: Promise.resolve().then(fn) runs after the current synchronous
  task (the frame, or startGame) and before the next frame; tasks queued by a
  task run in the same flush. simulation_queueMicrotask / runMicrotasks,
  flushed at the end of simulation_main_cycle and of startGame (NOT inside
  level_start: in JS the caller's remaining code runs first). temple's
  microtask runs after the WHOLE level.start (incl. its WIMPs): marks every
  non-dark-matter mob isWIMP, relocateWIMPs(0, -10030), removes every research
  power-up, then sets the real exit (1500, -30).
- m.death: ONE dispatch point, m_death() with m_deathOverride (temple
  replaces it; with tech.isImmortal it switches worlds, returns you to the
  entrance and consumes the immortality). The four C death sites go through
  it. JS m.death() calls NOT yet ported: startGame's NaN check, the hazard's
  energy-as-health death (level.js:2932), and three tech effects
  (tech.js:14550, 14586, 14623).
- level.nextLevel: level_nextLevelOverride (temple and one other level
  reassign it; the override restores the original and calls it).
STILL TO PORT, stage 2: the framework: Rect/isInBound/bounds (out of bounds:
0.1 x difficultyMode damage + trapPlayer to the entrance), relocateWIMPs,
trapPlayer, relocateTo, templePlayer state, RoomTransitionHandler (room0..3,
end; room 3's "Nooooooooooo" scramble draws Math.random length/1.6 times
plus one per non-space hit, though display), LogicHandler (its own exit:
exitCount +8 down / +2, per-stage transitions), WaveHandler, the slime pit's
own logic (drain 0.003 / 0.0014 radioactive, damage 0.00015 with
rewind-avoid-death suspended, buoyancy 0.3g, damping 0.98, power-up
buoyancy), room 2 -> 3 replacing every non-WIMP mob (mob.replace), the map.
Stage 3: the bosses and the altar Objects, then register.
Test [323]: 4 checks. Mutants (4): all caught.

## Turn 211: temple stage 2 groundwork (the stage itself continues next turn)

Read and resolved (ready to port): custom() runs LogicHandler (bounds,
room0..3, exit), then RoomTransitionHandler (room0..3, end), the drawing,
then ONLY IF drawExit the standard exit check (+3, box exit.y-250..+35,
vy < 0.15). temple's own exit (box -150..-40, vy < 0.1) tests exitCount +
(down ? 8 : 2) > 100 first: rooms 1-2 start their transition and zero
exitCount; room 3 sets 99 - delta (the standard check never passes 100) and
end() calls nextLevel 30 cycles later. isInBound uses player.bounds min/max
(the four parts' box); out of bounds: 0.1 x difficultyMode damage + trap at
the entrance. trapPlayer moves bots (botType) to player + 100(RNG(i)-0.5),
RNG reads Math.seed (math_seed). relocateTo: setPosToSpawn, trapPlayer, the
first dark-matter mob, m_reset_history. Room 2's slime pit and room 3's pits
have NO automatic query (room 3's: queried while the player is in room 3).
Rotors: level.spinner(900 / 2700, -13700, 200, 30), w = (w +- 0.01) x 0.9.
PORTED: level.isExitCheckInCustom (verified: test [324]), Mob.isWIMP,
mob_replace_pub, level_hazard_query (NOT YET VERIFIED: a pool hazard did not
hurt in a minimal test; investigate before temple relies on it).

## Turn 212: why the pool "didn't hurt" (test error) + hazards use BOUNDS overlap (systemic fix)

- The turn-211 failure was the TEST, not the C: every hazard mode scales
  damage by dmgToPlayerByLevelsCleared() = 0.5 x levelsCleared (0 in the
  test), and the pool hits only every 5th cycle and drains 0.02 ENERGY first,
  hurting only when energy <= 0.02 (as the JS). level_hazard_query is now
  verified (test [325]).
- SYSTEMIC FIX: the JS hazard tests are all Matter.Query.region(bodies,
  hazard) = Bounds.overlaps(body.bounds, hazard), inclusive, with
  height > 0: the player (optical, pool, heat), power-ups (pool buoyancy) and
  blocks (heat lift). The C tested the CENTRE point, strictly, so a player
  half inside a pool, beam or heat zone was untouched. Now: the player's
  bounds over its four parts (player.bounds), a block's world polygon (the
  parent hull for a compound), a power-up's Bodies.circle polygon (even
  sides, toFixed(3) vertices; unrotated: C power-ups carry no angle). All
  prior checks passed with it.
- PROCESS RULE (found this turn): a mutant that fails to BUILD leaves the
  previous binary, which then "passes". Delete ngon_headless before each
  mutant build and check the build result. (This turn's first P1 run was
  invalid for that reason; rerun cleanly, it is caught.)
Temple stage 2 itself (framework, rooms, transitions, room 1 waves, slime
pit, map) is unchanged from the turn-211 plan: next turn.
Test [325]: 3 checks. Mutants (2): both caught.

## Turn 213: temple, stage 2 of 3 (framework, rooms, transitions, room 1 waves, slime pit, map)

level_temple() (NOT in levelBuilders until stage 3):
- state templePlayer (room1.cycles STARTS AT 300, so the `=== 0` starting
  power-ups never spawn, as the JS); bounds (4 rects) tested with
  player.bounds' min/max corners (inclusive); RNG(x) with Math.seed
  (math_seed); trapPlayer (player + every bot via RNG), relocateTo
  (setPosToSpawn, trap, the first dark-matter mob, m_reset_history),
  relocateWIMPs (+-150 random per axis, level.js's Math.random).
- custom(): LogicHandler (bounds -> 0.1 x difficultyMode + trap at the
  entrance; room0 wall (mapRectNow) + trap at (1000, min(y, -75)); room 1
  waves; room 2 slime pit; room 3 rotors (w = (w +- 0.01) x 0.9 from the
  stored angularVelocity) and pits; temple's exit), then
  RoomTransitionHandler (room0 -> (50, -2050) at frame 180; room1 -> stage 2
  (0, -7050) at 180; room2 -> stage 3 (50, -13150) at 180, replacing every
  non-WIMP mob and spawning 7 x wimpCount research; room3's scramble = 16
  Math.random draws; end -> nextLevel 30 cycles after clearedCycle), then
  room 3's pit queries while the player is in room 3, then (if drawExit) the
  standard exit check (level.isExitCheckInCustom).
- the room 2 slime pit's own logic: drain 0.003 (0.0014 radioactive, not
  under energy-health), damage 0.00015 with tech.isRewindAvoidDeath suspended
  and restored, energy-health regen converted to damage, buoyancy 0.3 g, vy
  x0.98; power-ups: buoyancy x1.14, vy x0.96.
- room 3 pits (pool, 0.004) grow between transition frames 1320-1570
  (width = 2 frame - 2640, height 300, pit2 anchored at x 3700) and collapse
  with the ending; the rotors are level.spinner(900 / 2700, -13700, 200, 30).
- overrides: m.death (immortal: switchWorlds, back to the entrance,
  immortality consumed; else restore and die) and level.nextLevel (restore,
  then the original); the build microtask (WIMPs, research removed, exit
  (1500, -30)).
- the map: generated from the JS (56 statements: boxes, rects, debris,
  diamonds, bodyRects, the slime pit).
- Mob.isWIMP added (turn 211's edit had not landed).
STAGE 3 hooks (NULL until then): Objects.altar.logic, room2Initiator,
room2Lightning, room2GeneratedPath, WaveHandler.room2 / room3 (+ the four
bosses), Objects.altar.drawBottom/drawTop.
Test [326]: 10 checks. Mutants (4): all caught (build-checked).

## Turn 214: temple stage 3a (Objects, room 2's bosses and waves); 3b next

- Objects.altar.logic: active within 240 of (2300, -2200) with
  |angle(m.pos + (0, 40), altar) - PI/2| < 1, angle(a, b) = atan2(b.y - a.y,
  a.x - b.x) (x reversed; equivalent here, since |(PI - t) - PI/2| = |t - PI/2|);
  cycle % 600 >= 300: energy +0.005, else -0.006 and at <= 0.01 a 0.002 hit.
- room2Initiator: +1 per frame within 120 of (0, -9050); cap 3 x 90 + 180 =
  450 (waves need > 450). LogicHandler.room2 runs it BEFORE the wave check.
- room2Lightning: two beams ((-1400, -10400)-(1400, -8500) and the mirror);
  temple's Equation (a x + b y + c = 0) and Rect.hasLine against
  player.bounds; inside the spawn bounds once room 2's waves have started:
  +0.003 in the heal half of 360 cycles, else -0.003 (if not immune).
- room2GeneratedPath: 8 platforms (mapRectNow) at readyPathCycle + 180.
- secondRoomSuckerBoss (12 sides r25, density 0.012, dr 0.25, mask
  player|bullet, memory 1600, sees at 5e6 ignoring cloak via locatePlayer
  ONLY (no alert)); dark: drain 0.003 / 0.00015 x dmgToPlayer under 0.1
  energy and a pull 0.0005 (x1.7 on the ground) within a 500 x (1 + 0.2 sin)
  horizon; light: every 30th cycle in range, vy -10, -0.03 energy, 0.005 x
  dmgToPlayer. secondRoomPlacerBoss (3 / 4 sides r70, density 0.006): an
  obstacle every 90 (dark) / 240 cycles. secondRoomObstacle: dark (mask
  player|bullet, dr 0.5) never expires (its do() has no timeLimit); light
  (mask 0, isBadTarget, infinite inertia): bounds-collision builds
  attackCycle to 10, then 0.003 x dmgToPlayer EVERY frame (no immunity), and
  timeLimit (1200). Boss drops: ammo, 50% ammo, 70% a heal of size 30 x
  healScale^0.25 x sqrt(largerHeals) x sqrt(0.1 + 0.5 rnd).
- powerups_spawn_sized: powerUps.spawn's 5th argument is SIZE; kept unless a
  substitution (ammo -> boost, heal -> Casimir) resets it.
- WaveHandler.room2: past the cap, every 720 room-2 cycles up to 2160, three
  bosses (sucker or placer by floor(2 rnd)) at x -600 / 600 (isOdd) and 0
  (!isOdd); the exit at 2400 (readyPathCycle).
Mob fields: isDark, isObstacle (read again in room 3), attack counters.
STAGE 3b: thirdRoomBoss + mobGrenade + WaveHandler.room3, then register.
Test [327]: 14 checks. Mutants: Q5 caught at once; Q2-Q4 first SURVIVED (no
checks for the dark obstacle's lifetime, the absent alert, the exact cap),
now caught; Q1 equivalent (see above).

## Turn 215: temple stage 3b; temple REGISTERED (78 of 82 builders)

- mobGrenade(...args) -> spawn.grenade(x, y, TIER, lifeSpan, pulseRadius, size):
  temple's arguments SHIFT. periodicSpawns' (x, y, undefined, P, 10) gives
  tier undefined and lifeSpan P = min(700, 300 + 4d); invulnerableTrap's
  (x, y, 30, radius) gives TIER 30 and lifeSpan radius. temple's own pulse
  radius is args[3]; its onDeath (0.02 x dmgToPlayer within it, then
  immunity) and do (timeLimit) replace spawn.grenade's; dr 0.
- spawn.seeker(x, y, TIER = 1, radius = 8, sides = 6): temple's
  seeker(x, y, 15 (0.7 + 0.5 rnd), 7) gives a non-integer TIER and radius 7.
- Mob.tierKind (0 table tier, 1 undefined, 2 truthy non-table): damageScale
  falls back to dmgToPlayerByLevelsCleared for 1 and 2 (as the JS: the
  lookup is undefined, falsy); damage TAKEN: `if (this.tier && ...) dmg *=
  table[tier]` gives NaN for kind 2 (implemented).
- thirdRoomBoss (6 sides r60, pinned at its spawn (1 / 1), density 0.08, dr
  0.25, mask player|bullet|body): health thresholds 0.75 / 0.5 / 0.25 (held at
  threshold - 0.01) start an invulnerable trap (after 90 cycles, four
  cross-room tier-30 grenades every spawnDelay for spawnCycles waves);
  horizon (900, pull 0.001, drain 0.004, every 90 cycles vy -20 + damage);
  ring (300 / 400 / 500 breathing radii, 0.4 / radius, gated on
  m.immuneCycle < SIMULATION.cycle); periodicSpawns (3 seekers / 180, 6
  grenades / 300, a 3-focuser group / 600 above difficulty 10 at the
  closure's spawn x, y). onDeath: 8 passes of damage(Infinity, bypass) on
  every other mob, a tech and a boss power-up, the ending starts.
- WaveHandler.room3: at transition frame 540, the boss + 3 heals at the spawn.
FOUND, PENDING (two checks held back from [328] until fixed):
- SYSTEMIC: the C m_take_damage returns while m.immuneCycle >= m.cycle; the
  JS takeDamage has NO immunity gate (only the rewind short-circuit). Damage
  the JS applies can be swallowed (e.g. ring's simulation.cycle gate). Needs
  an audit of every C caller against the JS's own immunity checks.
- the C kills a NaN-health mob (mob.c: `|| isnan(health)`); the JS death
  condition (likely health < threshold, false for NaN) is to be confirmed:
  in n-gon, tier-30 grenades and temple's seekers may be unkillable by damage.
Test [328]: 8 checks.

## Turn 216: the player-damage audit (immunity gate removed); n-gon's mob death rule; temple tested

- n-gon's mob death rule (mob.js damage): `if ((this.health < 0.01 ||
  isNaN(this.health)) && this.alive) this.death()`: a NaN-health mob DIES.
  The C (mob.c) already matched; the turn-215 suspicion was wrong. temple's
  tier-30 grenades and non-integer-tier seekers die on their first hit.
- REMOVED the C m_take_damage immunity gate (`if (m.immuneCycle >= m.cycle)
  return;`): the JS takeDamage has none (only the rewind short-circuit). Audit
  of all 73 C call sites: 61 carry their own immuneCycle check; of the 12
  without one nearby, 5 are guarded further up or in an inverted form
  (explosion, mob collision, laser burn, the room 2 slime pit, the ship) and 7
  match JS sites that apply damage with NO immunity check (the apostle's spear
  contact and arc, temple's bounds, the light obstacle, the tech-damage
  pickup, the final boss's boulder and slow zone): the gate was swallowing
  their damage. OPEN: whether any of the 61 guarded C sites check immunity
  where the JS does NOT (the reverse direction) is not yet audited.
- BUG FIXED: the C explosion hurt the player `harm` (0.05 / 0.067); the JS is
  harm x spawn.dmgToPlayerByLevelsCleared() (0.5 x levels cleared).
- Old checks rewritten: the grenade test ran at levelsCleared 0 (damage 0 in
  n-gon), and one asserted the gate itself.
- temple's held-back checks restored: the tier-30 NaN death and ring()'s
  simulation.cycle gate.
Test [329]: 1 check; [328]: +2. Mutants (6): all caught (build-checked); the
NaN mutant first SURVIVED (a light grenade dies either way), now tested on a
heavy mob with a small hit; D6 rerun cleanly after a concurrent rebuild.

## Turn 217: biohazard stage 1a (barrel mob, cutscene, custom); a -0 axis-key fix

Sizes: underpass 2530 lines (608 drawing, 15 mobs.spawn, 78 rects), arena
1806 (4 Body.create, 6 Composite.add), biohazard 1148 (cages + ropes, a genetic
boss system). Each is ported in stages and registered only when complete.
biohazard, ported (NOT yet in levelBuilders):
- barrelMob: mobs.spawn(4 sides, 75) then me.vertices = Bodies.rectangle(75,
  127.5).vertices: the 4-gon's body (rounded mass 11.249996356, its stored
  axes) with rectangle vertices (verified against Matter under Node: vertices,
  axes, a 225-cell collision grid). Mask player|map|body|mob|bullet, gravity
  simulation.g, no body, no power-ups, a random Body.rotate. do(): above speed
  5, a map contact (Query.collides: stored axes) sets health -= speed / 250
  DIRECTLY (no damage(), no death check). onDeath: 10 shells (b.fireAttributes
  17x4, spread 1.3 or 0.4 holding down, endCycle 2 x (7 or 10 + 4 rnd),
  explode at their end, 150 +- 20; end on hitting a mob), then
  ~~(5 rnd difficulty / 10) ammo, each with a 30% heal.
- simulation.cutscene: the camera's own lerp (0.02) through 3 stops and the
  live m.pos, 10 frames' stay within 100 px each; it ends when the stops run
  out or the field is pressed. Its END gates the barrels: game logic.
- custom(): the player loses a quarter of gravity; the cutscene poll; a
  Math.random() drawn EVERY frame (the && tests it first) and, if > 0.999 with
  the boss on and the cutscene running, a barrel at one of 5 x positions;
  bossInit once the toggle is on.
FIX: Axes.fromVertices keys gradients with toFixed(3); JS (-0).toFixed(3) is
"0.000" (only x < 0 gets a sign), C printed "-0.000", splitting one axis
into two (the 4-gon had 3 axes, Matter 2). Exact -0 is now normalised.
STILL TO PORT (biohazard): the map (21 rects, a trapezoid map piece, debris),
the boosts / toggle / drips, platform shadows (display), the 14 cages (a 50%
chance each, a random mob type, a throwaway radius-probe mob left
alive = false, a rope Composite, the "starter" cage holding the boss), and
the genetic boss system (genomes, mutation, cost, energy beacons /
transfer balls, genetic seekers, geneticBoss, anotherBoss).
Test [330]: 8 checks. Mutants (4): all caught (build-checked).

## Turn 218: biohazard stage 1b (map, boosts, lever, drips, 14 cages + ropes); mob ropes with an offset pointB

- MOB CONSTRAINTS, offset pointB: mob_point_constraint_off rotates the local
  pointB with the mob and applies Matter's torque cross(pointB, force) /
  (iM + iI) x iI to the angle and constraintImpulseAngle; the pin uses
  Mob.pinOffset. Verified against Matter's Constraint.solveAll under Node:
  position and angle to 1e-9.
- level_biohazard (NOT yet in levelBuilders): custom first (the exit step, a
  quarter of gravity off the player, the cutscene, the barrels), then 4 boosts
  and the lever (level.toggle), round(5 + 20 rnd) drips at rndInRange(-2000,
  4800) with periods 200 + 500 rnd; the map: 20 rects + the entrance bump,
  34 platformShadow rects (their shadows: display, no randomness), a
  Bodies.trapezoid(1400, -2193, 250, 100, 0.5) pushed into map[] (addToWorld
  makes every map[] body static with the map filter; centred on its
  centroid, no sort; verified against Matter), 5 debris piles; then the cages'
  draw step (customTopLayer).
- cage(x, y, maxChain, ...): a 50% roll unless the boss's; a random
  fullPickList type; chainLength = max / 5 + max x rnd; a throwaway mob only to
  read the radius, left alive = false; the prisoner (do() emptied) and a
  4-sided cage (gravity) linked by constrain2AdjacentMobs(2, 0.05); the
  prisoner's position "cloned" (position only, not positionPrev); both
  infinite health, isBadTarget, mask player|map|bullet; the rope: pointA
  (x, y), pointB where the centre-to-anchor line crosses the cage's outline
  (simulation.checkLineIntersection, strict), stiffness max(0.0005 -
  chain / 1e7, 1e-8), length chainLength. Per frame: damageTick -1; damage
  adds ~~(50 dmg) (5 dmg for the boss's); past 2000: an explosion of
  10 x radius and both alive = false (no death(), no onDeath); for the boss
  cage, geneticBoss (stage 2 hook). Once the lever is on, the boss cage
  damages every living mob by 1 per frame (and itself per mob, then 5).
STAGE 2: the genetic boss system (genomes, mutation, cost, energy beacons /
transfer balls, genetic seekers, geneticBoss, anotherBoss), then register.
Test [331]: 5 checks (2 vs Node). Mutants (4): all caught (build-checked).

## Turn 219: biohazard stage 2a (genomes, transfer ball, beacon, genetic seeker); 2b next

- generateGenome / mutateGenome / calculateGenomeCost: draw order follows the
  object literals (density, size, speed, 4 colours, vertexCount, then x, y
  per vertex offset; mutation adds the grown-vertex index + 2 draws, or pops);
  colours wrap with JS % (keeps the sign); Math.round(tinyChange(1)) rounds
  halves up. VERIFIED by running level.js's own functions under Node with
  Math.random replaced by an LCG (in doubles, as JS computes it) and feeding the
  C the same sequence: 31 genomes (with a colour wrap) and the cost match to
  the bit.
- energyTransferBall: 12 sides, 20 + 20 charge, mask player|map, life
  200 - 100 charge; end() may run up to 3 times a frame (map, life, boss are
  separate ifs): each call draws twice (drawList time, the 5% bomb), takes one
  from boss.activeBalls and calls death() again (mob.js death() has NO guard);
  touching the boss gives it charge x 0.8 energy (cap 1) and boss.spawnOrbs()
  (stage 2b hook); it accelerates by normalise(target - origin) every frame;
  onDamage = end.
- energyBeacon: 3 sides r50, density 0.0066 + 0.0002 sqrt(d), dies with the
  boss, spins at 0.01, drains 0.012 player energy (not immune, energy > 0.1)
  within 500, regains 0.0015 d / 4; above 0.5 energy, with the boss below 1,
  at most 5 balls out and in clear sight, charges 100 frames and launches a
  ball at where the boss WAS. onDeath: an explosion of energy x r x 15, the
  boss -0.025 energy and stunned 70 + ~~(100 / d) (~~Infinity = 0).
  (beacons.splice(indexOf(this), 1) removes the LAST beacon when this one is
  not in the list: in the boss's list, stage 2b.)
- geneticSeeker: sides / size / vertex offsets from its genome (mutated
  vertices: stored axes), density -> 0.00001 (inertia scales by the overall
  ratio), score 30 (-0.05 a frame, -0.5 on the map, +1 near a bullet or the
  aimed mouse, silent death below 0 or 2000 from the boss), onHit +50 + 2 mass
  and explode, onDeath +10000 / distance unless it hit, 3% ammo, its genome and
  score into boss.deadOrbs.
- Mob fields: energyG, activeBalls, bioLife, chargeTicks, score, chargeEnergy,
  bossPos, hitPlayer, bioParent (+generation), bioGenome.
STAGE 2b (geneticBoss, then register): MAX_BEACONS = round(3 + rnd d / 3);
8 sides r130, a shield at chance Infinity, density 0.0088 + 0.0002 sqrt(d),
fireFreq 30, ionizeFreq 20, laserRange 4r, energy 1, dr 0.25; spawnBeacon
(a random vertex, 60 ahead, velocity 5 outward); spawnOrbs: angular velocity
0.11, the vertices "sorted" with dist2 as the comparator (always >= 0: V8's
sort leaves them in order, verified under Node), deadOrbs merged into
fittestOrbs (each replaces the first entry it beats, cost x 500), fittest
sorted by score, one mutated best genome per vertex (cost x 2, else a fresh
genome if affordable); fittestOrbs LOADED FROM and SAVED TO
localStorage.genome (persists across sessions: the C needs a persistent
key-value store); onDeath: boss power-up and 2 x ~~(5 rnd d / 10) ammo, save,
bossInit = false. The rest of its do() (lines ~930-1040) still to read.
Test [332]: 4 checks. Mutants (4): all caught (build-checked); the colour-wrap
mutant first SURVIVED (6 mutations never wrapped); 30 mutations include one.

## Turn 220: biohazard stage 2b (geneticBoss, localStorage); biohazard REGISTERED (79 of 82)

- storage.c: localStorage for the C port: a small key-value store, in memory,
  loaded from / saved to a file (storage_setPath; default
  ngon_localStorage.txt; NULL = memory only). JSON.stringify(fittestOrbs) is
  reproduced with %.17g (exact double round-trip) and null for non-finite
  values (read back as 0, as JS arithmetic treats null).
- geneticBoss: MAX_BEACONS = round(3 + rnd d / 3) drawn FIRST; 8 sides r130;
  fittestOrbs from localStorage.genome, else three fresh genomes; energy 1,
  dr 0.25, a shield at chance Infinity, fireFreq 30 (the
  floor(330 CDScale / d) is overwritten), ionize every 20, laserRange 4r,
  density 0.0088 + 0.0002 sqrt(d), ceil(2 + rnd d / 5) beacons. do():
  seePlayerCheck, checkStatus, attraction, repulsion, harmZone; TWO draws
  every frame (> 0.99; > 0.95 && energy > 0.25); a beacon when there are
  none, or on the bigger chance below MAX (-0.1 energy) or the regular one;
  spawnOrbs every 30 cycles while it remembers you (energy > 0.15); energy
  -0.003 above 1 else +0.001; ionize: each non-bot bullet within 4r joins the
  list (again if listed); per entry: break at energy <= 0, out of range ->
  splice (and the next entry is SKIPPED, as the JS's splice + continue), the
  10th frame ends the bullet, else energy -= mass / 25 (a removed bullet is a
  stale object frozen at its last position); a new shield (-0.25) when none
  and energy > 0.5. spawnBeacon: a random vertex, 60 ahead, velocity boss +
  5 outward. spawnOrbs: angular velocity 0.11, the vertices in order (V8's
  sort with the always->=0 dist2 comparator keeps them), deadOrbs popped
  into fittest (each replaces the first it beats by score - 500 cost), a
  stable sort by score, a mutated best genome per vertex (cost x 2; if
  unaffordable a fresh genome, which costs NOTHING if affordable), velocity
  boss + perp x -10. onDeath: boss power-up, 2 x ~~(5 rnd d / 10) ammo with
  30% heals, SAVE to localStorage, bossInit = false. A beacon's death
  splices it from the list (indexOf -1 removes the LAST).
- anotherBoss: historyBoss under the duplicate-mobs tech.
- KNOWN DEVIATION (systemic, scheduled): Mob.memory and seePlayerRecall are
  long in the C, double in the JS; the boss's memory 420 / 69 x 42 =
  255.65... truncates to 255 (its forgetting can differ by one countdown
  step).
Test [333]: 7 checks. Mutation tests for this stage: next turn. (One check
first failed because a reused mob slot fell outside the counted range: a test
error; the C spawned all 8 seekers.)
NOT PORTED (no C builder yet): arena, intervals, underpass.

## Turn 221: the genetic boss mutation-tested; arena scoped; Matter Events.on (arena stage 1)

- geneticBoss mutants (5): all caught; the ionize mutant (ending a bullet on
  its 9th frame) first SURVIVED: the check now tests both sides of the
  boundary (still alive after 9 frames, ended on the 10th).
- ARENA SCOPE (level.js:35831, 1806 lines, two authors):
  * "genisis" (lines 1-680): a second PLAYER-LIKE body, a compound
    (body, head, jump / head / body sensors) with copies of n-gon's player
    physics (setMovement, move, crouch / undoCrouch, checkHeadClear, jump,
    groundControl, airControl, legs (drawing), damage / health, rebirth), its
    own ground checks from collision events. g.spawn() runs at BUILD; g.move()
    every frame from custom.
  * Events.on(engine, collisionStart / collisionActive / collisionEnd)
    registered at build: Matter NEVER removes them, so they persist after the
    level and ACCUMULATE on every visit, referring to that visit's genisis.
  * a "sword" GUN (~340 lines) pushed into b.guns (global: it stays in the
    game after the level; de-duplicated by name), lifesteal on genisis
    (m.takeDamage(-0.0142)); if the player has 'size-weight illusion' (a sword
    mod) the gun is not added and genisis dies at once.
  * Richard0820's level (lines 1052+): two doors, a floating sword pickup
    (setPosition each frame, collides with the player -> b.giveGuns("sword"),
    doors open), the exit, a lift zone, particles (display).
  Engine pieces needed: (1) Matter-style events [DONE this turn]; (2) a
  second player-like body with the player physics; (3) a runtime-extensible
  gun list.
- engine_events_on(type, fn, ctx): collisionStart (after Pairs.update),
  collisionActive and collisionEnd (after the velocity solve), each after
  n-gon's own engine.js handler, in registration order, never removed.
  collisionEnd = the pairs Pairs.update removed this step (captured in
  matter_pairs_prune; n-gon never sleeps bodies, so start = the new pairs).
Test [334]: 3 checks (+1 in [333]). Mutants (2): both caught (build-checked).

## Turn 222: arena stage 2 groundwork (genisis spec; part offsets; a growable registry). Sensor parts: NOT done

- genisis, read: its body is the player's (the same body / head vertex paths)
  plus 3 SENSOR parts (jump, head, body), a compound with infinite inertia,
  category mob, its own mass. An ephemera drives it: health +1 a frame (max
  1000), aim at the player's predicted position, controls from the aim angle
  (right |a| < 72 deg, left |a| > 108 deg, down 54-126 deg), g.move, its own
  gravity. The ephemera's do() calls Events.on THREE TIMES EVERY FRAME, so
  listeners accumulate without bound. genisisOnGroundCheck is idempotent
  (numTouching reset each call), but GenisisCollisionChecks' bullet branch
  calls g.damage (health -= dmg, NO immunity stamp) once PER LISTENER: bullet
  damage to genisis grows linearly with the frames spent in arena (an n-gon
  quirk to keep). The mob branch does stamp g.immuneCycle.
- PORTED: compound_set_part_offset (Body.setPosition on a part: only that
  part's vertices move; the parent is not updated); the event registry is now
  growable (realloc), since arena adds 3 listeners a frame; CompoundShape
  gains a per-part sensor[] flag.
- NOT DONE (first item next turn): sensor PAIRS. Matter: pair.isSensor =
  partA.isSensor || partB.isSensor, and sensor pairs get no response. A first
  attempt (a one-shot flag set at each detector site, consumed by
  matter_pair_update) flagged a pair with the SOLID part as a sensor; it was
  reverted rather than shipped. The C solvers already skip isSensor pairs;
  nothing sets the flag yet.
Test [335]: 2 checks (the sensor checks held back).

## Turn 223: sensor parts FIXED and verified; genisis's body (arena stage 2a)

- ROOT CAUSE of turn 222's failure: CompoundShape.sensor[] (added in turn 222)
  was never cleared by body_add_mcompound; the compound table is reused, so
  sensor[0] held a stale byte (48). Reading that through a bool is undefined
  behaviour: the compiler passed the raw 48 through `||`, flagging a SOLID
  part as a sensor. Fixed by clearing each compound shape on creation.
- Sensor pairs wired at all five detector sites (block-map, block-block,
  player-block, mob-block, bullet-block): pair.isSensor = partA.isSensor ||
  partB.isSensor (Matter), via a one-shot flag consumed by matter_pair_update;
  the solvers already skip sensor pairs.
- genisis (arena_genisisSpawn): the player's body / head vertex paths
  (Bodies.fromVertices) + jump / head / body sensor rectangles, Body.create
  with inertia Infinity (it stays infinite through setMass), friction 0.002,
  frictionAir 0.001, category mob, mask body|map|mob|mobBullet|mobShield|
  player|bullet, mass 5, physics-only, placed at (7875, -2530). VERIFIED
  against Matter under Node: all 25 part vertices (worst error 0), sensor
  flags, mass, inertia.
- genisis's controller, read (stage 2b next): setMovement() is NEVER called,
  so Fx 0.016 / jumpForce 0.64 / FxAir 0.032; checkHeadClear queries the
  PLAYER's headSensor (not genisis's); move() records history; groundControl
  (crouch / jump / run with 1.5x below speed 2 / 0.92 stopping friction) and
  airControl (coyote jump within 5 cycles, a 0.94 rise damper, FxAir below
  125 / mass^2) by onGround; the ephemera: health +1 a frame (max 1000), aim
  at the player's predicted position, controls from the aim angle, jump when
  its hull touches a block or its head / body sensor touches the map (no
  onGround check; standingOn may be undefined -> the JS throws), back to the
  exit below fallHeight, its own gravity, and 3 Events.on EVERY frame.
Tests [335] (+2 restored), [336] (1). Mutants (2): both caught (S1 reproduces
the original failure exactly).

## Turn 224: arena stage 2b: genisis's controller, ephemera and per-frame listeners

- Per-visit state (GenState, never freed): the listeners close over THAT
  visit's state, as the JS closures over g / genisis; old ones find no pairs.
  Once its body leaves the world (ephemera survive level changes), it runs
  on a detached copy (a removed Matter body: no engine updates).
- Ephemera, per frame: the death branch first (b.explosion(g.pos, 200 rnd)
  and a 1000 ms timer EVERY frame: the first one drops a boss power-up, all
  remove the ephemera and "genisisScythe"); health +1 (max 1000) while >= 0,
  else death; aim at the player's predicted position (time = distance / 60);
  move() (its history is never read: not stored), lookDefault() (the angle),
  drawDefault()'s yOff smoothing (state), its own gravity; controls from the
  angle; a jump when its hull touches a body[] block, its HEAD part touches
  the map, or (its body sensor touches the map and not down); ground / air
  control by onGround; back to the exit below fallHeight; dead: mask
  map|body, at (0, 0). Then Events.on x3 (start: ground check + collision
  checks; active: ground check; end: off-ground check).
- Ground checks: standingOn = the jump sensor's other side; enter() unless it
  is a living mob; hard landings (momentum > 130) crouch and set hardLandCD;
  falling damage to the PLAYER (tech.isFallingDamage) as the JS.
- Collision checks (the pair side must be genisis's body or head part): a
  bullet does sqrt(|0.000025 sqrt(mass + sqrt(|v|) 0.0000125)|) with NO
  immunity stamp, so once PER LISTENER (verified: 120 listeners -> exactly
  120 x the single hit); a mob (only mobs whose mask includes mob) does
  max(0.025 sqrt(mass), 0.05), onHit, stamps immunity, bounces both by 8;
  the CPT / annihilation / piezo branches read g.energy, never set
  (undefined), so they never apply; the reality-switch tech would make the
  JS throw (g.switchWorlds is undefined): NOT reproduced.
- jump() with standingOn undefined makes the JS throw; the C records it
  (threw) and skips the jump. KNOWN DEVIATION.
- Observed (n-gon's rules): with the player below, genisis presses down;
  doCrouch() drops its head part into the floor, the head-touches-map rule
  fires, and it HOPS. The test now checks that.
Test [337]: 4 checks (two first failed on TEST setups: a platform it ran off,
and the death branch starting the frame AFTER health drops).

## Turn 225: genisis mutation-tested; a growable b.guns (arena stage 3a)

- genisis mutants (4): all caught. With an immunity stamp on bullet damage,
  120 listeners deal exactly ONE hit: the missing stamp is what multiplies.
- b.guns is GROWABLE: MAX_GUNS 16 capacity, b.gunCount = b.guns.length
  (12 at startup); every site that read GUN_COUNT now reads the live count
  (gun loops, bounds, inventoryLen comparisons, random gun picks, power-up gun
  choices, tech gun picks). b_init sets it after its memset and runs once at
  startup in the game, so a gun pushed at runtime PERSISTS across runs, as the
  JS b.guns (never rebuilt; de-duplicated by name).
- b_pushGun(g): b.guns.push(e) then the filter keeping the FIRST entry of each
  name: a later visit's sword is DROPPED and the first visit's stays (its
  closure: the FIRST visit's genisis; its lifesteal never hits a later one).
  b_gunIndexByName(name): for b.giveGuns("sword").
- The mod gate: a tech named 'size-weight illusion' exists only with the
  sword mod; vanilla n-gon (and the C) never has it, so the sword is added.
- PROCESS: one checkpoint this turn zipped a tree that did NOT build (the guard
  only counted FAIL lines, and a failed build prints none); fixed within the
  turn, and the checkpoint guard now requires a built binary, exit 0, a
  CHECKS RUN line and zero FAILs. Also: helpers appended after bullet.c's
  BULLET_INTERFACE_ONLY guard compiled twice (the unity build).
NEXT: the sword gun itself (level.js arena ~lines 700-1035), then the level.
Test [338]: 3 checks. Mutants (2): see below.

## Turn 226: arena stage 3b (part 1): the sword's compound, verified; its behaviour next

- MAX_COMPOUND_PARTS 8 -> 24 (the sword has 17 parts; body_part_key already
  scales by it, so pair keys stay unique). mcomp_rotatePart (Body.rotate on a
  part, about its own position).
- arena_swordBuild(x, y, angle) = createAndSwingSword's body: handle 20x150,
  15 blade darts (concave 4-point: Matter's HULL fallback, no poly-decomp ->
  3 vertices each), rotated -/+ sin(i pi/270 15), mirrored in x when aiming
  left, the pommel LAST (pushed onto bladeSegments), Body.create, setPosition
  (the centre of mass to the player), then Body.scale(-1, 1) about the player
  in BOTH branches. VERIFIED against Matter under Node, both facings: 17 parts,
  mass 18.6, inertia 135181.24, 8 hull vertices (worst 8.5e-13).
- THE SWORD GUN, read (to port next):
  * fire() is empty; do(): cycle++ while the sword exists; normalFire.
  * holding fire with health >= 0.11 (energy with the energy-health tech):
    health -= 0.001 a frame DIRECTLY (energy -0.004); creates the sword when
    none and the ACTIVE gun is "sword" (this.angle = m.angle at creation).
  * each frame with the sword: the handle = the LAST bullet named "handle";
    angular velocity -/+ pi x 0.1 by the CREATION side; the first frame adds
    a Constraint from the LIVE player.position (pointA reassigned each frame)
    to pointB (-/+9 by the CURRENT side, handle.y - sword.y), stiffness 0.1,
    damping 0.001815, length 0. Category bullet, mask mobBullet|powerup|mob;
    every part sits in bullet[] (bullet.length counts 17 inert parts).
  * release (or health < 0.11): angular velocity 0, player force x0.01, the
    sword, its parts and the constraint removed; fireCDcycle = m.cycle + 10
    on release, 0 when health runs out.
  * collision(): Query.collides(sword, [mob]) tests the PARENT HULL: the first
    mob hit takes damage(sqrt(sword.speed), bypassing shields), and the player
    gains 0.01 x (dmg - mob.health BEFORE the hit) below max (can be
    NEGATIVE), else health = max; then the hull vs genisis (the FIRST visit's,
    as the closure): m.takeDamage(-0.0142).
  * mod-only branches (isStabSword, sizeIllusion, infinityEdge, soundSword)
    are false in vanilla.
Test [339]: 2 checks.

## Turn 227: arena stage 3c: the sword gun's behaviour

- Block constraints gain anchorPlayer: pointA = player.position, read at solve
  time (the JS passes the live object and reassigns it each frame).
- The sword gun (fire() empty; do() runs only for the ACTIVE gun, as
  bullet.js): cycle++ while the sword exists; holding fire with health >= 0.11
  (energy with the energy-health tech) costs health 0.001 a frame DIRECTLY;
  creates the sword when none exists and the active gun is "sword" (angle =
  m.angle at creation); each frame: spin -/+ pi x 0.1 by the CREATION side;
  the first frame adds the rope (pointB -/+9 by the CURRENT side, the handle
  part's y offset; stiffness 0.1, damping 0.001815, length 0), the 17 parts
  counted in bullet.length; release: spin 0, player force x0.01, removed,
  fireCDcycle = cycle + 10; health below 0.11: removed, fireCDcycle = 0.
- collision(): the PARENT HULL vs each living mob: the first hit takes
  sqrt(speed) (shield bypassed), the player gains 0.01 x (dmg - the mob's
  health BEFORE the hit) below max health (NEGATIVE when dmg < its health),
  else health = max; the hull vs the FIRST visit's genisis (its detached body
  once gone): m.takeDamage(-0.0142).
- arena_swordGunPush(gen): only the first push keeps its state and genisis.
- Mod-only branches (stab, size illusion, infinity edge, sound sword) are
  false in vanilla and not ported.
Test [340]: 10 checks. Mutants (5): all caught (build-checked); the
"overwrite the captured genisis" mutant first SURVIVED (the second-push check
compared only the index); a discriminating check now places each visit's
genisis on the blade.

## Turn 228: arena stage 4 written but NOT merged; two findings

The work is saved as n-gon-c-WIP-arena-NOT-PASSING.zip (outputs); this tree
stays at turn 227's verified state.
- WRITTEN (in the WIP): level_arena in JS order (genisis's body, the sword
  push, the pedestal sword = createSword's mirrored build + Body.rotate(pi +
  pi/15), 2 doors closing, spawn / exit / bumps / zoom 2000, 5 heals, 200
  particles); custom() in JS order: the particle system (it DRAWS
  Math.random: 2 per particle at build, 2 per particle per frame, 3 per reset;
  each particle moves TWICE a frame), the isOwned scan, the floating pedestal,
  the pickup ((collides(sword hull, player PARENT hull) && index <= 0) ||
  isOwned: give "sword", open both doors), arena's OWN exit check
  (isExitCheckInCustom), the lift zone (player.force.y -= 0.03), and on a
  proper exit (onLevel changed && clearNow) removeGun + b.guns.splice of the
  sword; the genisis ephemera pushed after custom; the map (4 rects, 2
  staircases, 3 rects); b_spliceGun; registration.
- BLOCKER 1: with arena registered, the -O2 suite segfaults right after the
  exit-check tests; under AddressSanitizer (-O1) it does NOT, so it is likely
  an uninitialised read. Find it first (try -O2 -g with UBSan / valgrind).
- BLOCKER 2 (systemic, pre-existing): spawn.c's boss tier tables do NOT match
  spawn.bossTier. n-gon: T0 EMPTY, T1 15 (snakeBoss, dragonFlyBoss,
  slashBoss, revolutionBoss, streamBoss, launcherBoss, ...), T2 13
  (powerUpBossBaby, ...), T3 14 (powerUpBoss, ...), T4 9 (stagBeetleBoss,
  ...); fixed order, never shuffled; bossTierIndex never reset. The C rows
  differ, and tier 1 reused tier 0's 17-entry row with length 19 (an
  out-of-bounds read ASan caught). All 51 names are spawnable in the C. The
  WIP has the exact tables; 12 existing checks encoded the old rows and must
  be re-derived from n-gon.

## Turn 229: arena MERGED and REGISTERED (80 of 82)

- level_arena in JS order (see turn 228) is in, and in levelBuilders. NOT
  PORTED: intervals, underpass.
- The turn-228 crash: genisis's ephemera outlives its level (n-gon's
  ephemera survive level changes). The C's detached copy still held a
  compoundShape index into the shared table (reused by the next level) and a
  standingOn pointer into the old level's arrays, so a stale crouch could
  WRITE another body's shape and a stale jump push a new-level object. In the
  JS these are stale objects (frozen geometry; forces that go nowhere). Now a
  detached genisis advances only its own state (health, death, aim, yOff) and
  still registers 3 listeners a frame; the geometry / force steps are skipped
  (gen_attached). Test [342] pins the dangerous state (standing crouched when
  the level changes) and checks a new compound in genisis's old shape slot is
  untouched.
- UBSan: mob recall with memory = LONG_MAX (Infinity) overflowed (UB);
  now saturated (Infinity + x = Infinity).
- The turn-228 "pickup crash" was a TEST error: the lift zone sits UNDER the
  floating sword (it carries you up to it, by design), so the lift check
  picked the sword up and the next step dereferenced NULL.
- The exit check: nextLevel() only bumps onLevel and sets clearNow (the map is
  rebuilt by the main loop), so the sword's removal is tested by
  onLevel / clearNow, as the JS condition reads.
- STILL OPEN: spawn.c's boss tier tables (see turn 228): the next task.
Tests [341] 6 checks, [342] 2 checks. Mutants (5): all caught (build-checked);
the detached-guard mutant first SURVIVED twice (genisis was mid-hop, then
already crouched, at the level change); the final test pins the state.

## Turns 230-231: n-gon's boss tables and options; spawn chances; factory; 12 maps registered

- spawn.bossTier copied EXACTLY (T0 empty, 15 / 13 / 14 / 9; fixed order;
  bossTierIndex never reset). The C's rows were different, and one was read
  past its end. randomBossList already matched (30, same order).
- Levels now pass their boss OPTIONS to randomLevelBoss (the C had
  spawn_randomLevelBossFrom but almost never used it): basement x2, house,
  coliseum, crossfire, vats, run, commandeer, clock (randomBossList minus
  shieldingBoss, evaluated with n-gon's list), LaunchSite x2, zenith,
  turbine, perplex (already), corridor, ngon. Fixed with them:
  * turbine never drew bossPlace (Math.round(rnd), before the switch option)
    and used two contradictory fixed positions;
  * ngon had 3 extra boss calls, drew abc only above difficulty 3, bypassed
    randomLevelBoss with spawn_byName, and put the laser boss at x -1500
    (n-gon: -350);
  * run's anotherBoss spawned a boss every time (n-gon: only under the
    duplicate-mobs tech, historyBoss), and its main call ignored
    difficulty > 5;
  * corridor used a fixed location (n-gon: 1 of 4 at random, tiered option
    lists, a 50/50 trainBoss / trainBoss2 for the secondary);
  * spawn_secondaryBossChanceFrom: the two ammo drops now use
    powerUps.spawn's default moving = TRUE (the C passed false).
- C argument evaluation order is unspecified (JS: left to right): random
  arguments now go through locals in JS order where touched. A full audit
  remains OPEN.
- randomMob / randomGroup: the C's "chance <= 0 means default 1" sentinel is
  GONE. n-gon passes explicit 0 / negative chances (rare spawns): 436
  randomMob and 19 randomGroup calls; labs' mobSpawnChance = 0 was spawning
  at 1. Callers that omit the argument in the JS now pass 1 (91 rewritten);
  207 C non-positive chances checked against n-gon by coordinates (206
  agree; the 207th is dead code in n-gon's testing level, removed with its
  commented-out bodyRect). cantilever's 1e30 is INFINITY.
- spawnChance's dead `if (Math.random() < 0.1 + mob.length) false` DRAW is
  now made (the C skipped it, shifting every later random outcome).
- factory: the secondary zone (7 mobs, a random group the C lacked, the level
  boss, the secondary boss, starting power-ups, research) spawned at BUILD in
  the C; n-gon spawns it in custom on button1's first press (isPowerLeft
  false, movers VxGoal 0, force -0.0005). button1 is queried ONLY from custom
  while up (as the JS), so it stays down and the zone opens once.
- REGISTERED 12 ported-but-unreachable maps: HVAC, diamagnetism, dungeon,
  factory, grenades, harpoon, interferometer, mine, movers, reservoir,
  testing, null. 92 registered; NOT PORTED: intervals, underpass (template /
  trainingTemplate are developer templates, in no playlist).
- OPEN, found this turn: downpour (its 4 door-toggle spawns are at BUILD in
  the C; 6 build-time spawns missing), LaunchSite (the elevator's runtime
  spawn missing), tunnel (the build-time mobList2 loop and the runtime
  emergency spawns missing), subway's stations (144 spawns, the scheduled
  per-frame item), factory's left / right buttons (the JS queries them in
  custom with block checks; the C differs).
Tests [343] 4, [344] 3, [345] 3 (+ rings, quantum leap counts made
stream-independent). Mutants: boss B1-B6, chances / factory C1-C4: all
caught (build-checked); B4-B6 and C3 first survived, and their tests were
made discriminating.

## Turns 232-233: downpour's missing build; tether bosses' tethers; LaunchSite, tunnel, office, house; factory's buttons

- downpour was registered and tested but PARTIAL: 7 of n-gon's 107 geometry
  statements and none of its build spawns. Generated from level.js: 78 rects,
  5 mapVertex, 8 bodyRects (random sizes through locals; one with
  properties = 1, so Matter's friction 0.1 / frictionAir 0.01), the 15%
  tether boss or level boss, the mobs / groups / debris, research. Also: the
  door-toggle spawns ran at BUILD (now only in custom, once); the drips drew
  amount before whereToDrip, used a wrong second range, and drew whereToDrip
  once (n-gon: per drip); the flashcycle draw was missing; a -3402.0 typo.
  customTopLayer's every-frame spawn.mapRect(6250, 200, 150, 12) only grows
  map[] with non-physical duplicates: not reproduced.
- tetherBoss / tetherBoss4 had NO tether: Constraint.create({ pointA, bodyB:
  me, stiffness 0.00012 / 0.00006 }) with Matter's default length (the
  distance at creation); the orbitals come from setTimeout(100) with their
  radius drawn in the callback; mob_removeCons clears the pin (removeCons
  drops cons[] constraints). All six level calls pass n-gon's anchors;
  office (50% tether, else the level boss; else a boss power-up at
  (2800, -1400)) and house (gated on difficulty > 3, 16% tether) had lost
  their branches.
- LaunchSite: the elevator toggle's six arrivals (3 small mobs, a mob, 2
  groups) were missing.
- tunnel had NO build spawns: mobList1 (hopper / sneaker / striker; index,
  type, then radius draws), "laser" taken out of spawn.pickList while
  mobList2 fills under 16 log10(d + 1), the three groupList scripts in random
  order, laser restored, shieldingBoss, one draw for shooter / launcher
  (above difficulty 5 the boss, radius 100, NO boss power-up:
  spawn_shooterBossEx / spawn_launcherBossEx). The camping teleport latched
  emergencyActivated in the C; n-gon's teleport does not (only the exploder
  emergency does).
- factory's left / right buttons: queried ONLY from custom, one per frame
  (left if up, else right). Left: movers +7, right flips up, every block on
  the right removed except one at body[0] (`if (index)`). Right: movers -7,
  left flips up, list[0] flagged isRemoveMeNow and the search from body[1]
  removes list[0] from the world and splices the FLAGGED body (a block at
  body[0] is flagged, never removed).
- STILL OPEN: tunnel's secret-room sequence (secretAnimTrans2, buttonThird,
  the exploder emergency), house's propsDoor bodyRect, subway's stations
  (tetherBoss4's caller), and a sweep of every level's geometry count against
  n-gon (downpour shows "registered and tested" did not mean complete).
Tests [346] 11 checks; downpour / tunnel tests made independent of build
spawns. Mutants D1-D8: all caught (build-checked).

## Turn 234: the level sweep (see AUDIT_LEVELS.md)

Every registered level compared with level.js call by call. Fixed: gauntlet's
placeholder spawns; the pacifist branch (mobs.mobDeaths is never assigned in
n-gon, so it is always false; the C counted deaths); 23 missing
addResearchToLevel calls; biohazard / downpour / interferometer / testChamber
/ stronghold (Bodies.circle: 16 vertices from Matter, the propsDoor door) /
tunnel / matterWave / superBall gaps. Found partial: yingYang, trial's waves,
subway's stations; to check: diamagnetism, labs, flipHorizontal, the
field-object counts. Tests that encoded the old content were rewritten
(gauntlet's demo block, final's pacifist swarm, the grenade test isolated
from gauntlet's now-real mobs). Test [347] 5 checks; mutants E1-E4 caught.

## Turn 235: yingYang rebuilt from level.js

The C yingYang had an INVENTED sniper (4 sides, radius 30, black,
seePlayerFreq 20), a core without its pin or mask, the exit at (-5525, 1975)
(n-gon: (-275, 2900)), the portal's second end at (525, -1000) / 1.5 pi
(n-gon: (525, 2625) / -pi), an extra setMobTypeSpawnOrder, random sniper
positions drawn inside argument lists, and no stairs, debris, sneakers,
ghosters, starting power-ups, research or lock logic; its note called the
nose reshaping "ctx only" (it moves vertex 1: collision geometry).
- spawn_yyCore: radius 9 + (100 + ceil(rnd 25)) / 8, 6 sides, pinned at its
  spawn point (Constraint: length 0, stiffness 1, damping 1), horizon 40r,
  see (horizon + 400)^2, mask player|bullet, memory Infinity, boss, density
  1, no tier; do: regen 0.001 below full (with the drawList colour's DRAW),
  curl(1000, -10), repelBullets, seePlayerCheckByDistance, checkStatus;
  inside the breathing horizon (0.93 + 0.17 sin(cycle 0.011)): energy -0.005
  (not immune), 0.0001 x dmgToPlayer below 0.1 energy, and a force along
  atan2(player - core): it PUSHES the player AWAY (1.8x on the ground); the
  old C pulled. onDeath: `destroyed` (opens the lock) and a boss power-up.
- spawn_yySniper: spawn.sniper with yingYang's numbers: no tier, no density,
  NO shield, memory 30, fireFreq 0.005 + 0.002 rnd + 0.0005 d, accelMag
  0.0005, torque 0.0001 I, bullet speed 10 + 8 accelScale (no draw), recoil
  0.005; the nose / cloak logic shared (nose_*).
- the level in JS order: custom (pushed before the door, so isClosing is set
  before the door's openClose, as inside n-gon's custom), the lock door
  (speed 1), the portal, spawn / exit / zoom, the 62 map pieces (= level.js),
  2 staircases (stepRight 250: truthy), 7 debris, 2 sneakers, 5 random and 5
  fixed snipers (draws through locals), 10 + d ghosters, the core, starting
  power-ups, research.
Old tests that encoded the invented level were rewritten. Test [348] 6
checks; mutants F1-F4 caught (F3, a shield on the sniper, through the exact
draw count: mobs.spawn's 3 + radius + fireFreq).

## Turn 236: trial rebuilt; diamagnetism's mobs

- trial (its C existed as trial_* but was wrong): pool waves now pick
  fullPickList NAMES (spawn[pick]), all picks drawn before the positions, the
  JS loop bounds on fractional counts (`i < 2.3` = 3) for mobs and ammo; the
  assassin / mercenary: onDamage (+1 angular velocity), lifespans in
  performance.now() milliseconds (simulation_performanceNow: the setTimeout
  emulation's clock, so ages and timers agree); the button starts it once,
  closes the door and schedules 7 setTimeouts (3, 13, 23, 39, 49, 59, 86 s);
  the 86 s wave: randomLevelBoss(700, -1000), the LAST live mob's onDeath
  wrapped (door open, 2 techs, then the old onDeath; no mob -> the JS throws,
  so no secondary), secondaryBossChance(3500, -1000). The C had opened the
  door at 86 s with no boss, and forced the door open every frame. The build:
  4 entrance blocks, 5 rubble (x, w, h draws in order), research; no extra
  setMobTypeSpawnOrder.
- diamagnetism: its 37 mobs added (9 snipers, 7 stabbers, 5 hoppers, a
  mantisBoss, 4 pulsarBosses of radius 1 (then x 1.5 inside pulsarBoss), 2
  spinners, 6 pulsars, 3 focusers); no setMobTypeSpawnOrder. Still partial:
  see AUDIT_LEVELS.md.
Tests [349] 6, [350] 1 checks; old trial tests moved to milliseconds;
mutants G1-G3 caught.

## Turn 237: diamagnetism completed

- The challenge setup, in level.js order: m.addHealth(Infinity) (it CLAMPS
  to maxHealth: a full heal, not infinite health; nothing without the
  energy-health tech), a random gun of 7 (one draw) with infinite ammo,
  m.setField(2), fieldRegen 0.
- level.custom's order in one control field pushed FIRST: the portall's two
  queries, the 3 force fields, the start-strip field energy rule, the button
  (queried here) and both doors' isClosing (the doors' own fields then run
  openClose, as inside custom), the 6 back zones, the 6 checkpoints, and
  "while immune (just hit): energy full, setPosition to the checkpoint".
- Zones use Matter.Query.region([player], zone): the player's BOUNDS (its
  parent hull), not its centre (the old C force fields tested the centre).
- back zones (alternate(-50, -9050, 425, 100), 6, alternating x, 1600 apart)
  stop the player and send it to level.enter as it was (75, -9555).
- portall = level.portal minus: the entry immunity (here immunity means "hit"
  and would respawn the player), the forever-drones branch; plus: every bot
  bullet comes through to +-125 (2 draws) and stops, heal-attract only within
  1000, block removal ignores isInvulnerable, no exit-velocity rotation. A
  portal field flag (b2) selects it.
- Doors use speed 1 (n-gon's default; the C passed 0); door2 starts closing.
Test [351] 5 checks; old door tests find the control field by probe;
mutants H1-H4 caught.

## Turn 238: labs (assembly, outlines, closures, enter room); V8's random sort

- Labs was map-light: of 11 room variants the C had geometry fragments and
  a few mobs; no lasers, toggles, spinners, buttons, movers, portals, loot,
  bosses or per-room closures. This turn makes 1:1: the assembly (five
  variant draws, ["exit","loot","enter","empty"] sorted and re-sorted while
  enter and exit share a floor, the columns sorted, door sides per column,
  no extra setMobTypeSpawnOrder, zoom 1700, research), outline() (the C's
  else branch used the up-down wall), outlineUpDown() (missing: two doors,
  two width draws), and enter 0 (spawn, toggle on, the 50/50 shelf + laser,
  3 more lasers, Xoffset then Xoffset2 (the C drew them reversed and skipped
  the shelf draw), the top-layer closure: toggle on -> lasers 1+2 when
  cycle % 120 > 60, else 3+4).
- doCustom / doCustomTopLayer: rooms push closures into two lists; two
  dispatcher fields at the end run them as level.custom and
  level.customTopLayer do.
- `array.sort(() => Math.random() - 0.5)` is NOT a uniform shuffle: V8 runs
  TimSort (one forced run below 64: CountAndMakeRun, then
  BinaryInsertionSort), one draw per comparison. level_v8SortRandom
  reproduces it; test [352] checks order AND draw count against Node's own
  sort for 200 draw sequences (lengths 3, 4, 5, 7). The C's Fisher-Yates
  shuffles must be replaced wherever n-gon sorts randomly.
Tests [352] 1, [353] 3 checks; mutants I1-I3 caught.

## Turn 239: labs exit and empty rooms; level.spinner; per-piece map masks

- level.spinner rebuilt: the old C pinned it by resetting its position in a
  field and ignored its filter and frictions. Now: a body[] rectangle centred
  at (x + w/2, y + h/2), mask player|body|bullet|powerUp|mob|mobBullet (NOT
  the map), not holdable, friction 1 / frictionStatic 1 / restitution 0, its
  frictionAir, setAngle -> setAngularVelocity -> setDensity, and a real
  Matter pin (body_cons_pin, stiffness 1, damping 1, length 0). vents' calls
  now pass n-gon's defaults (frictionAir 0.001; the C passed 0).
- Map pieces carry their own collisionFilter.mask (Poly.hasMask / mask;
  zeroed = the default), honoured in the 8 collision loops (physics.c 4,
  engine.c 4); Matter's Query.* ignore filters, so the query loops do not.
  map_add_poly resets it (a reused slot kept a level's mask otherwise).
- exit 0-1: the exit position (the C never set it), the spinners with their
  argument draws through locals, set A's driven last block, and the mobs
  spawned on FIRST ENTRY by the room's doCustom (the C spawned at build).
- empty 0-2, each branch as n-gon writes it: starting power-ups (empty 1's
  flipped branch is NOT mirrored in n-gon: kept), the edge-triggered button
  (isReadyToFire): b.pulse(90, 0 or pi, ...), six fired blocks (x draw, then
  bodyRect's width / height / chance draws; isAboutToBeRemoved; removed by
  setTimeout(1000)), the bulletDoor (mask 0 while pressed; on release n-gon's
  list WITHOUT power-ups, so they pass through it ever after) and the held
  gun's region pushes; the mobs and the extra-large pick (pick, then radius).
Tests [354] 5 checks; the two old spinner tests rewritten to the constraint;
mutants J1-J4 caught.

## Turn 240: labs loot room; references to removed power-ups

- loot 0: 6 ledges, a 50/50 upper or lower chamber with a tech power-up
  (moving false) whose holdPosition is where it spawned; powerUp1 is
  powerUp[powerUp.length - 1] (a duplicate if a duplication tech fired).
  Its doCustom, while `powerUp1.velocity.y !== 0`: within 300 px and not
  immune: below 0.02 energy a push away, else energy -0.01 and the player's
  velocity x 0.45 / y 0.98; the electricity's DRAWS (outside: an angle; then
  6 x / y pairs); setPosition(holdPosition + 4 rnd, 4 rnd) and velocity 0.
  Once it is gone: 2 mobs and 3 groups by chamber, once.
- n-gon's "is it still there" test is a hack: in the world, gravity leaves
  velocity.y non-zero after each engine step; a spliced-out object keeps the
  velocity it had at removal, so the zone runs ONE more frame on the stale
  object (zeroing it) and the mobs come the frame after. The C compacted its
  power-up array and lost the object; powerups_remove now keeps the last 16
  removed power-ups, and by-id references (powerups_refGet / refHold) read
  and write them like a JS reference to a removed object.
Tests [355] 4 checks (draw counts 15 / 14, the hold, the hack's frames);
mutants K1-K3 caught.

## Turn 240 (continued): level.rotor rebuilt

- n-gon's rotor is a passive pinned body unless a level calls who.rotate().
  Most rotors are "balance" platforms that never do; only sewers' rotor and
  flocculation's rotor1 / rotor2 are driven (sewers from custom,
  flocculation from customTopLayer). The old C torqued EVERY rotor every
  frame (defaulting to 0.0005) with the WRONG SIGN, and pinned by resetting
  the position in a field.
- Now: a body[] rectangle with a real Matter pin (body_cons_pin, stiffness
  1, damping 1), mask player|body|bullet|powerUp|mob|mobBullet (no map), not
  holdable, friction 1 / 1, restitution 0, setAngle -> setAngularVelocity ->
  setDensity, PBody.rotationForce stored. level_rotor_rotate(idx) is
  who.rotate(): Body.applyForce at (pos + 100, pos + 100) with (F m, 0), so
  force += (F m, 0) and torque += offset.x f.y - offset.y f.x = -100 F m;
  under m.isTimeDilated it zeroes the angular velocity instead.
- A rotor is no longer a level field: house's and perplex's field counts
  drop by one (tests updated).
Mutants L1 (the old sign) and L2 (a map-colliding rotor) caught.

## Turn 241: labs' four tall (up-down) rooms

- In n-gon these rooms place ONLY a button (plus rooms 2-3's ledge vertices)
  at build. A doCustomTopLayer closure queries the button while it is up;
  the first press builds the room at runtime (addMapToLevelInProgress: the
  new map pieces become static map collision with the default mask) and the
  button is never queried again, so it stays down and the room is built
  once. The old C built geometry fragments at level build, with no movers,
  portals, bosses or hopper family.
- room 0 ("mover"): 13 rects, 4 movers (rampSpeed 8, the 3rd and 4th
  negative), 2 portals (right / right, left / left), a doCustom pushed at
  runtime (runs from the NEXT frame: n-gon's dispatch caches the length;
  the C dispatchers now do too) querying both portals' halves then
  mover1..4.push(); 3 bodies, 7 mobs, the level boss, the secondary.
- room 1 ("hopBoss2"): 15 rects, 3 ammo (moving), hopMotherBoss when
  difficultyMode > 1 or levelsCleared > 1, else a boss power-up at the
  ABSOLUTE (2800, -1400) (n-gon's slip, kept); 8 hopBullets (x draw in the
  argument; tier undefined -> tierKind 1), 4 hoppers, 4 hopMothers.
- rooms 2-3: hexagon platforms from template strings
  `${r * Math.cos(5.236)} ...`; the strings are evaluated by Node from
  level.js and embedded (JS number-to-string is the shortest round-trip, so
  the parsed vertices are the exact doubles; the old C had 75.0016 for
  75.0015905388445). Room 2: a 50/50 layout with its own mobs, 2 groups
  (chance: the default 1), the boss, the secondary. Room 3: three hexagon
  sizes (300, 150, the 4-vertex 350 half), 12 mobs, the boss, the secondary.
- Code generated from level.js's lines by a translator that fails on any
  line it does not recognise; the special lines are written by hand.
Tests [356] 4 checks.

## Turn 242: sewers and flocculation rebuilt from level.js

Both were wrong in the C: sewers had a 1000-tall hazard (n-gon: 150),
Fisher-Yates instead of V8's sort for xPos and the xPos platforms NOT built,
secondaryBossChance twice, 2 of 6 rotors at flipped coordinates with no flip,
and no button logic; flocculation had no customTopLayer (elevators, hazard,
exit door), its three rotated rects axis-aligned, no flip branch, 2 of 6
rotors, and elevators driven by move() instead of moveOnTouch().
- Built from n-gon's lines by the fail-on-unknown translator; n-gon's
  randomSmallMob(x, y, 0.1) passes 0.1 as NUM (size and chance default): kept.
- Mirroring, as n-gon: the hazard's x is chosen BEFORE the flip (flipHorizontal
  does not flip hazards); level.flipHorizontal() runs after the build; then
  the mirrored rotors (6 per branch; "12" in the audit counted both
  branches), buttons mirrored by min.x = -min.x - 126, max.x = -max.x + 126
  (128 wide afterwards), drips' x negated, elevators' holdX negated,
  flocculation's hazard shifted -840.
- The flipped branch REPLACES level.custom with one that also calls
  rotor.rotate(), but not customTopLayer: the driven rotors rotate TWICE per
  frame when flipped (kept). Flocculation's flipped wave uses its own mob list.
- Fields queried only from the closures, in n-gon's order: drips (their
  reset draw), buttons (flocculation's only while up: the "latch"), the
  hazard (query, then level: sewers' button1.isUp; flocculation's three-button
  condition with drainRate max(1, 4 - min.y / 800)), the exit door
  (isClosing = hazard.min.y < 2900, then openClose), the elevators.
- elevator.moveOnTouch() (new; the C had only move()): at the bottom the
  platform is pinned, its gravity cancelled, and rises only when
  Query.collides(this, [player]); setPosition keeps the velocity. NOTE:
  level_elevator returns the BODY index; the field is levelFieldCount - 1.
- map_setAngleLast: Body.setAngle on the last map piece (rotation about its
  area centroid), for flocculation's three -pi/4 rects.
Tests [357] 3 checks; old sewers / flocculation tests rewritten to the probes.

## Turn 243: the remaining rotors (and what the audit got wrong)

Checked line by line, the audit's rotor counts were partly wrong:
- interferometer has 6 rotors in n-gon (3 in buildNormalMap, 3 in
  buildVerticalFLippedMap), not 7. The C had 6, but its flipped map's were the
  normal map's with y negated; n-gon's are (-1250, -1755 - 25),
  (-750, -1755 - 25) and (-250, -1675 - 32) with width 500: fixed.
- basement's rotor is COMMENTED OUT in n-gon: nothing to port.
- lock: 2 passive balance rotors inside `if (Math.random() < 1) {`, always
  taken but a DRAW; a second such block follows. The C had neither the draws
  nor the rotors: both added, in n-gon's order. Lock has no flip branch.
- vats: 1 driven rotor (rotate() in custom) — but the C vats is a partial port
  (see AUDIT_LEVELS.md), so the rotor waits for the vats rebuild.
Tests [358] 2 checks; mutants O1-O2.

## Turn 244: vats rebuilt from level.js

The C vats lacked topSlime, the driven rotor, both portals, the drips, the
block door, the chains, the hanging body and its constraints, the four hanging
platforms, the cover's setMass, the timed block spawns, the slime rescue and
shrinking, the exit-door boss check and the hazard levels. Rebuilt from n-gon's
lines (the fail-on-unknown translator plus hand-written special lines, with the
item stream asserted to line up), in n-gon's statement order, quirks kept:
- the green button: Composite.remove(cons[1]) then cons.splice(1, 2). cons[0]
  is the top chain's first pin, cons[1] / cons[2] the bottom chain's first /
  last pins: only the FIRST pin leaves the world (the chain drops at one end);
  cons[2] leaves the array but keeps pinning.
- the exit-door check `isBoss && 525 < x < 3200 && -2500 < y < 100` is JS
  chained comparison, always true: ANY live boss keeps the exit door closed.
- both portals are one-way: only portal[2] / portal2[2] (end A) are queried.
- the hanging platforms add their two constraints to the world in REVERSE
  ([cons[len - 1], cons[len - 2]]): the right one is solved first.
- randomGroup(-1200, -1300, -0.3): a negative chance, used literally.
New Matter helpers, checked against Matter under Node (worst 2.3e-13):
Bodies.polygon (toFixed(3) path, Vertices.centre, density x area,
4 x Vertices.inertia, Matter's RAW defaults: friction 0.1, frictionStatic 0.5,
frictionAir 0.01), Body.scale (density kept, mass and inertia recomputed),
Body.setMass (inertia scales with the mass).
Tests [359] 5 checks; the old latch tests rewritten to n-gon's g / y / r.

## Turn 245: where n-gon decides to mirror; the seeded run; flipHorizontal

- n-gon decides once per run, in level.populateLevels: Math.seed =
  Math.abs(Math.hash(Math.initialSeed)); training -> no flip; else
  isHorizontalFlipped = Math.seededRandom() < 0.5; then seededShuffle of the
  playable levels, 9 kept, "reactor" spliced in at 6, one of three picks
  (Math.random), initial / subway / final. Math.initialSeed starts as
  String(floor(Date.now() % 100000)) (index.js) and splashReturn carries
  Math.seed forward (math_splashReturnSeed, ready for when splashReturn is
  ported).
- The C used a file-local RNG ("the exact ordering for a given seed differs")
  and never seeded per run. Now it uses n-gon's generator (simulation.c's
  math_hash / math_seededRandom, plus seededShuffle); test [360] matches
  n-gon's own code under Node for three seeds: flip, all 11 shuffled
  positions, and the seed state after.
- level_flipHorizontal: n-gon does NOT touch isHorizontalFlipped; the C
  toggled it, so a flipped level unflipped the NEXT one in the run (the run
  alternated). Removed. It also negates pointB.x of every constraint (missing).
- Levels with flip logic, compared use by use: aerie, corridor, final,
  flocculation, pavilion, rooftops, satellite, sewers, skyscrapers,
  testChamber, towers (its `isHorizontalFlipped && Math.random() < 0.33`
  short-circuit) match. Fixed: furnace (no flipHorizontal; only spawn / exit
  swap, and the C always took the flipped values), gauntlet (flip + spawn
  were missing). STILL MISSING their flip branches: highrise, office,
  reservoir, warehouse. Line 2335 (`x *= -1` before a return) is dead code.
Tests [360] 3, [361] 3 checks.

## Turn 246: office's mirror and hinged door; what the other three really need

- office: the flip branch (flipHorizontal, the spawn by isReverse — true in
  the 20% branch — and the button mirrored to 128 wide; the replacement custom
  has the same button / door logic). Doors live in body[] and door_do moves
  only y, so a flipped door stays mirrored. The hinged door (was "NOT PORTED"):
  map[] gets Bodies.polygon(725, -1700, 0, 15) (16 vertices, from Node), the
  door gets spawn.propsDoor and isNotHoldable, and the consBB (bodyA the door,
  pointA (0, -90); bodyB the static circle; stiffness 1) is body_cons_pin_at
  with pointB (0, -90) and the default length.
- reservoir, warehouse and highrise are PARTIAL PORTS beyond their flip
  branches (see AUDIT_LEVELS.md); a flip branch alone would be built on the
  wrong level. Each needs a rebuild from level.js, as vats had.
Tests [362] 2 checks; mutants R1-R2.

## Turn 247: reservoir rebuilt from level.js, both versions

The C reservoir had no spinners, waterfall or slime filling, and put the boost
at the flipped x unconditionally. Rebuilt from n-gon's lines (fail-on-unknown
translator for the shared build, both branches by hand):
- shared: the random rock shapes (two 33% / 50% / else chains), mobs with their
  negative chances, randomSmallMob with its defaults, the slime
  hazard(-2000, -5000, 4000, 6060) reshaped to height 60 at y 1060 (max 6060),
  two elevators, riseRate = 0.30 + min(1, 0.005 difficulty).
- unflipped: a spinner by draw (10%: angle pi/2; else 25%: a spinner re-shaped
  into the r = 250 hexagon; else a hanging platform on two constraints,
  stiffness 0.002, damping 0.01, length 1800, the RIGHT one added first), a
  second spinner re-shaped into the r = 200 hexagon half the time, boost at 800.
- flipped: three pieces, flipHorizontal, the elevators' holdX negated, a fixed
  spinner, boost at -900, spawn (500, 850).
- customTopLayer (both): boost, elevator1 / 2 move, slime query, then the
  waterfall: once 316+ px from the entrance it fills; while height < 5500 it
  draws width and smoothX (2 draws a frame), x = smoothX - 1985 (unflipped) or
  1857 - smoothX (flipped), pushes the player down when inside it and
  `player.position.y < slime.height` (a y against a height: n-gon's, kept),
  then levelRise(riseRate).
New: level_hazard_levelRise (hazard.levelRise); body_setVerticesMatter
(Body.setVertices: density kept, re-centred on Vertices.centre, mass and
inertia recomputed), exact against Matter under Node.
Tests [363] 3 checks.

## Turn 248: warehouse rebuilt; spawn props over Matter's defaults

- spawn.bodyRect(x, y, w, h, chance, properties): `properties` DEFAULTS to
  { friction: 0.05, frictionAir: 0.001 } only when omitted; a props object
  REPLACES it, so every unlisted field takes Matter's default (friction 0.1,
  frictionStatic 0.5, frictionAir 0.01, restitution 0, density 0.001).
  spawn_bodyRectProps + SpawnProps reproduce it (propsFriction, propsHoist
  (inertia Infinity), propsSlide (density 0.002: mass x2, frictionAir 0.01),
  propsIsNotHoldable). Earlier ports had set only isNotHoldable over the
  bodyRect defaults: fixed for vats' cover and four platforms and reservoir's
  hanging platform (vats' hanging body sets the flag after a default
  bodyRect, so it keeps the bodyRect defaults).
- warehouse (the C built three elevators unconditionally plus pieces of the
  other option, with no draw): Math.random() < 0.5 chooses three elevators
  (n-gon's default friction { up: 0.01, down: 0.2 }; moved by custom) or
  three hoists (propsSlide / propsHoist bodies, soft constraints 0.0003 /
  0.0003 / 0.0008 with length 1 / 1 / 566; their custom only draws); the
  elevator option's ramp vertex is chosen by the flip. Flipped: flipHorizontal,
  spawn (-25, -55), the elevators' holdX negated.
Tests [364] 4 checks.

## Turn 249: highrise rebuilt; level.elevator made n-gon's

- level.elevator (every level): n-gon's body is Bodies.rectangle with NO
  density option (0.001; the C used 0.01, 10x the mass), mask
  player|body|bullet|mob|mobBullet (no map), inertia Infinity, isNotHoldable,
  friction 1, frictionStatic 1, restitution 0. isUp / isOn start undefined:
  isAtTop only chooses the starting position (the C set isUp = isAtTop).
  move()'s clamps use Matter.Body.setPosition, which keeps the velocity
  (positionPrev moves too); the C moved pos only, inventing velocity.
  addConstraint() = Constraint { pointA: its position now, bodyB: it,
  stiffness 0.01, damping 0.3 } (field f5); removeConstraint() removes it.
- highrise (the C used level_elevator's BODY index as a field index, emulated
  the lock by not moving the elevator (so a locked one fell), set friction.down
  where n-gon sets frictionAir, built elevator1 at the bottom, no flip, no
  fallMode): both elevators locked at build; customTopLayer, per elevator:
  query its toggle; off and isOn -> isOn false, frictionAir 0.2, addConstraint;
  on and !isOn -> isOn true, isUp false, removeConstraint, frictionAir 0.2;
  move() while on. Both versions' closures are identical (diffed). Flipped:
  flipHorizontal, spawn (300, -700), each elevator holdX = -holdX,
  removeConstraint, addConstraint (the lock re-made at the mirrored position).
  level.fallMode = "start" (was NOT PORTED).
- A test edit replaced the FIRST of two identical code blocks (grenades') and
  silently dropped 125 checks; caught by the check count, redone with the
  nearest-before anchor. Watch the total after every test edit.
Tests [365] 3 checks; the old highrise toggle test rewritten.

## Turn 250: the remaining props sets; object-count gaps

- Props (over Matter's defaults, spawn_bodyRectProps; SPAWN_PROPS_DOOR
  added): satellite's two doors and skyscrapers' door (propsFriction),
  stronghold's two weights (propsSlide) and hoist (propsHoist), basement's
  hoist (propsHoist), house's door and vents' door (propsDoor). n-gon gives
  the hoist ropes explicit lengths (stronghold 200, basement 120); the C had
  taken the distance at creation.
- house: n-gon builds the door with the kitchen's map, between the two
  "porte cuisine" rects and the second copy of the first (its line 13386):
  map[] gets Bodies.polygon(4050, -675, 0, 15) (16 vertices, from Node), the
  door (propsDoor, not holdable) is hinged to it by a consBB at (0, -130). The
  C placed an unhinged door after the bosses (its chance draw moved past the
  boss rolls).
- vents: the door's mask is player|body|mob|mobBullet|bullet (no map).
- islands: its chain (14 links) was missing; its ending was wrong: the C
  spawned the difficulty > 1 group and boss UNCONDITIONALLY too, lacked the
  boss pack (33% bounceBoss x min(d/20, 6) / else 50% sprayBoss x min(d/9, 8)
  / else mineBoss x min(d/6, 10), radius 50, no boss power-up; fractional
  bounds loop once even at d = 1), lacked fallHeight = -15000, and put
  research / heal before the difficulty block.
- ace: its two unattached chains (13 links; 200 links) were missing.
- Tests made deterministic: perplex's boss comparison (60 seeded streams per
  difficulty, was 10 unseeded), warehouse's hoist test (seeds until the hoist
  option).
Tests [366] 4 checks.

## Turn 251: turbine rebuilt from level.js

The C turbine (160 lines for n-gon's 789) lacked the 160 randList draws, the
door and its connector, almost all of custom, and four spawns; it had an extra
setMobTypeSpawnOrder and a doubled directSpawn, and built the lever's
staircase after research. Rebuilt with the fail-on-unknown translator (setup
from line 2: a first attempt started at 13 and dropped the randList draws; the
draw-order test caught it):
- build order: randList1..4 (160 Math.random draws, only drawn but drawn),
  directSpawn (a non-duplicated power-up: 12 sides, no draw), bossPlace, the
  switch option (draw 162) choosing the lever (2600 / 850 / 4350) and its
  staircase (0 / 4 / 6 rects), fizzler, boost, toggle, mover, spawn / exit,
  the door (propsDoor, not holdable, mask without the map) with a pin
  (stiffness 1) and the connector (stiffness 0.5), the map, the staircase,
  debris, mobs (pulsar, stabber, two grenadiers were missing),
  secondaryBossChance THEN randomLevelBoss (27 options), research.
- custom, in order: the counter, two player warps (setPosition keeps the
  velocity); `if (checkCounter = 1)` is an ASSIGNMENT, so the entity reset
  (bodies, power-ups, mobs left of -2000 or above -3000 -> (6000, 400), zero
  velocity) runs EVERY frame; mover.push; the connector's pointA ((520, -537),
  or (500, -537 + windBoxTransition) in state 2); boost; the wind box (state 1:
  leftward band; state 2: band plus updraft, and FIVE draws a frame); the
  updraft at 4000-4480; the toggle query LAST (so state 2 starts the next
  frame), the transition +10 while < 263 (ends at 270).
- customTopLayer: fizzlers.query().
Tests [367] 4 checks; the old map-count test now derives the staircase.

## Turn 252: stereoMadness rebuilt; hazard kinds fixed everywhere; m.airControl

- HAZARDS (systemic): n-gon has ONE hazard object with three query methods and
  each level picks one: query() = the pool (0.02 energy every 5th cycle, damage
  only without energy, slows the player), opticalQuery(), heatQuery(). The C
  fixes the kind at creation, and HAZARD_OPTICAL = 0, so the 56 hazards created
  with mode 0 were optical lasers (health damage + immunity) instead of pools.
  Every C hazard now takes the kind of n-gon's query for that variable: 10
  optical (factory's 3 lasers, dripp's 5, commandeer's hazard2, downpour's
  laser), 3 heat (furnace), the other 48 pools (from level.js, by coordinates).
- m.airControl: stereoMadness's customTopLayer REASSIGNS it every frame (ship
  flight in its two ranges: input.up -> force.y -= 0.02, plus force.x += 0.0045;
  elsewhere its own copy of the default: yOffWhen.stand > 23, a fixed
  lastOnGroundCycle + 5, `else if` for right); n-gon never restores it, so the
  last assignment lasts the session (m.shipMode() also assigns it).
  m_airControlKind in player.c (0 default / shipMode, 2 ship, 3 copy).
- stereoMadness: spawn (0, -150) and exit (133150, -260) (the C had -50 /
  105000); 14 slime pits and 5 drips; custom in order: the -3000 push, the
  fall reset, the pits (slimePit5 queried TWICE), the drips' draws, six rescue
  zones (teleport, bots with 2 draws each, damage and energy), the end zone
  (to (132577, -300), min(3, totalCoin) techs once). Mob types per level.js:
  hunter (mask player|bullet, memory Infinity, onHit: 10 spawns(tier 1) with 3
  draws each; its boost == 1 branch never fires: boost is 10), coin (category
  0, shielded, density 0.0045, damageReduction 0.35, onDeath totalCoin++, a do
  that heals below 0.7 or dies), spike (mask player|mob|bullet, density 50, a
  Constraint with stiffness 0, which Matter's create turns into 0.7 for length
  0 (checked in Node), a do that regenerates with a draw and re-sets its
  angle, onHit: 0.01 damage and no collisions for setTimeout(1000)); the C's
  spike had invented isBadTarget.
Tests [368] 9, [369] 1 checks; old pool and stereo tests updated.

## Turn 253: angled boosts, corner blocks, button bases, archipelago, substructure

- level.boost(x, y, speed, angle): when angle !== Math.PI / 2 n-gon builds a
  different object: a trapezoid map piece ("80 40 -80 40 -50 -40 50 -40",
  Bodies.fromVertices at (x + 50, y + 35), rotated by -angle + pi/2; addToWorld
  turns it into a static map piece) whose query() casts Matter.Query.ray
  (length 100, width 100, along -angle) and launches the FIRST hit of body /
  mob / bullet / powerUp (array order; mobs with isDarkMatter are not pushed),
  then the player (buttonCD_jump = hardLandCD = 0), at 1.21 sqrt|speed|. The C
  ignored the angle: every angled boost (superstructure, dungeon, the 1.2..2.7
  ones, interferometer's -pi/2 pair) was a straight boost. 33 calls passed 0 as
  "default": now M_PI / 2.
- spawn.boost calls level.addQueryRegion, which is DEFINED NOWHERE in n-gon
  (the call throws; nothing calls spawn.boost): the C's launch region (with a
  doubled sqrt) was invented; spawn_boost lays only its wedge.
- level.button's isSpawnBase defaults to TRUE: 57 C calls passed false (no
  base ramp) where n-gon used the default; all set true.
- superstructure: 4 boosts (3 angled) and 5 spawn.bodyRectCorner map pieces
  (shapes checked against Matter under Node) at n-gon's places.
- archipelago: its button (-3200, -375, 125), and custom's button.query(),
  queryRemove(), queryPlayer() in that order (a landing block is centred and
  never removed: queryRemove needs isUp === true).
- substructure: a 20-gon centre (from Node) and 10 MOTION lasers (the C had 9
  static ones: all three random -400 lasers, none of the two orbiting lasers,
  one 2375 laser); laser 5's oscillation is drawn (0.33 / 0.5 / else) right
  after it, the final -400 laser after lasers 6-9; customTopLayer: oscillate()
  on the first 7, then motionQuery() on all.
Tests [370] 5 checks; old boost / substructure / archipelago tests updated.

## Turn 254: gravitron's vertical flip; translatePlayerAndCamera keeps velocity

- simulation.translatePlayerAndCamera is Matter.Body.setPosition: it KEEPS
  the player's velocity (positionPrev moves too). The C set positionPrev =
  where (velocity zeroed) for every caller.
- gravitron (the C flipped at once, ALWAYS rebuilt buildNormalMap, wiped its
  own control field with the buttons so the level's custom stopped after the
  first flip, negated velocities, read buttons with query() not queryPlayer(),
  and lacked the normal map's two setAngle(pi/4) squares):
  * custom: for each button, if isUp && !level.isFlipping: queryPlayer(); if
    now pressed: isFlipping, then simulation.flipCameraVertical(60, flipMap)
    (or unFlipCameraVertical(60, normalMap) when isFlipped). The camera loop
    runs passFunction on the frame where count > floor(60 / 2) (frame 31),
    only while m.alive, only if isInvertedVertical is not already in the
    target state, and sets it.
  * flipMap: isFlipped = true, flipAndRemove, outline, buildVerticalFLippedMap
    (ported LITERALLY: it is not a mechanical mirror, e.g. (-2575, -1087) not
    -1090, some vertex strings rewritten, some unchanged); normalMap: the same
    with buildNormalMap.
  * flipAndRemove (level_verticalFlipAndRemove): enter / exit y negated, the
    map and buttons removed (the control field now sits at index 0 and
    stays), translatePlayerAndCamera(-y, false), setPosition(-y) on body,
    powerUp, bullet, mob (velocities kept), the wormhole ends (field 9) or
    fieldPosition / fieldAngle (field 2), m.history, mobs stunned 1 cycle with
    their trails and spring targets flipped. Not in this port: tech.wire
    segments, mob laserArray endpoints; isRotor (gravitron has none).
  * interferometer has the same mechanism (its flipAndRemove also clears its
    balance / lasers / boost arrays and translates bots): its C flip has the
    same velocity negation; to move onto level_verticalFlipAndRemove.
Tests [371] 3 checks; the old gravitron flip test now advances to frame 31.

## Turn 255: ace rebuilt

- The `ace` object: shield is a no-op (this.allowShields is undefined on ace,
  so && short-circuits BEFORE its Math.random()); groupShield differs from
  spawn.groupShield only in colours and showHealthBar (display), so
  spawn_groupShield is right; orbitals, stabber and the slash boss (draw order,
  six-node ring with `radius = 22` reassigned, constrain2AdjacentMobs, spokes,
  groupShield) were already 1:1 (turns 183-209) and were re-checked.
- slasher2 / slasher3 had their stats but NO do: they never attacked. Now:
  * slasher2: checkStatus, seePlayerByHistory(15), attraction, sword();
    waiting: recall && cd < cycle && dist2 < 200000 && no map ray && no body
    ray to playerPosRandomY() (a draw each, only if reached) -> laserAngle
    -pi/6, grow, accelMag 0; grow: six swords at the vertices (+ k pi/3),
    radius += rate, past max or stunned -> slash; slash: six swords, torque +=
    torqueMagnitude, after 100 spins or stunned -> waiting, radius 0, accelMag
    0.001 accelScale, cd = cycle + delay.
  * slasher3: attraction only while waiting; dist2 < swordRadiusMax^2; the
    vertex NEAREST the player; laserAngle = v / 6 * 2 pi + pi / 6; radius =
    radius / 2; velocity x0.5; torque = 0.00002 inertia by the cross sign;
    grow: three spears (the side ones aimed at the main tip, through n-gon's
    degree round trip), velocity x0.9, radius x1.08 then x1/1.08 past max or
    on touching the player, back to waiting below the initial radius.
- custom: b.pulse(30, 0, { x: -2500, y: 37.5 }) EVERY frame (a ray to the
  right, three radius-165 explosions on a hit) was missing.
- The build regenerated from level.js 853-1050: the C had an extra
  setMobTypeSpawnOrder, no exit bump, no hopper, the chains moved up and the
  slashers grouped instead of alternating (each draws a radius and a
  rotation). The "ace.* call in a generator loop" note was stale.
- cd / delay are long in the C (JS doubles): equivalent while only compared
  as cd < cycle with integer cycles.
- spawn.c's spawn.slasher looks approximate (a "within 30 of the blade" test,
  no body ray, its own sweep): to audit against spawn.js.
Tests [372] 4 checks.

## Turn 256: interferometer rebuilt on the shared vertical flip; lasers use vertexCollision

- interferometer (the C flipped at once, negated velocities, wiped every field,
  had the two builders' buttons swapped and the flipped builder's boosts
  misplaced, ran the lasers every frame, had no custom elevator, no balance
  torques, never removed old rotors, no first-flip secondaryBossChance, an
  always-on exit and an extra setMobTypeSpawnOrder). Now, from level.js:
  * setup; the elevator (Bodies.rectangle(800, 500, 200, 50): density 0.1,
    inertia Infinity, frictionAir 1, friction 1 / 1, restitution 0, mask
    without the map, in body[]) and its own move(): cancels its gravity; the
    branch by level.isFlipped (forces and setPosition clamps at -/+ maxHeight
    -1580 and minHeight 90); then setVelocity(0, vy * 0.01) and
    setPosition(1712, y); the three builders LITERAL (generated): buttons[0]
    (queryPlayer, starts down) and buttons[1] (query, starts up), the
    flipAnimationCycles + 30 = 150-count ephemera that raises buttons[0] and
    clears isFlipping, 3 lasers, 3 balance rotors, 2 boosts, the enter / exit
    bumps with each builder's offsets; the blocks, mobs, starting power-ups,
    boss and research.
  * custom: boost[i].query(), elevator.move(), buttons[1].query(); buttons[0]
    (isUp && !isFlipping) queryPlayer -> isFlipping and (un)flipCameraVertical
    (120): the rebuild on frame 61 (count > floor(120 / 2)); flipMap's first
    run also calls spawn.secondaryBossChance(700, 1100) (its other spawns are
    commented out); level.exit.drawAndCheck() ONLY while flipped
    (level.isExitCheckInCustom).
  * customTopLayer: lasers[i].query() only while buttons[1].isUp; balance:
    torque 0.0002 inertia while cycle % 90 < 15, else angularVelocity x0.1
    when floor(10 (angle % (pi / 2))) === 0.
  * flipAndRemove: rotors out of body[] and, with removeAll(balance), out of
    the world (body and pin dead); balance / buttons / lasers / boost = [];
    the two control fields (0, 1) stay; then level_verticalFlipAndRemove(true)
    (bots translated).
- level.laser query() / motionQuery(): n-gon's vertexCollision (the NEAREST
  crossing over map, body and, unless cloaked, the player's own body / head,
  with checkLineIntersection's strict 0 < t < 1). The C used a closed-interval
  ray (a wall touching the origin blocked the laser), measured to the player's
  centre, and took the damage before the immunity stamp. Now
  spawn_laserHitsPlayer, stamp, then damage, for every level.
Tests [373] 5 checks; the old interferometer test follows n-gon's timing.

## Turn 257: interferometer's elevator check; spawn.slasher 1:1

- The elevator check from turn 256 failed on the real code: level fields run
  without a physics step, so the elevator sat at exactly y = minHeight (90),
  where `y > minHeight` does not clamp; the code was right, the precondition
  (y < 90) was not. Now y <= 90; mutant AB4 caught.
- spawn.slasher (spawn.js 11439) was approximate. Now 1:1:
  * draws: the radius (default), mobs.spawn's own three (seePlayerFreq,
    lookRange, lookTorque), Body.rotate(2 pi rnd), the torque sign (> 0.5),
    then spawn.shield's (if allowed);
  * accelMag 0.0008 accelScale, friction 0, delay 120 CDScale, swordRadiusMax
    350 + 5 difficulty, grow rate max (0.018 + 0.0006 difficulty);
  * waiting: recall, cd, dist2 < 200000, no map ray AND no body ray to
    playerPosRandomY() (a draw each, only if reached) -> the FARTHEST vertex,
    laserAngle v / 5 * 2 pi + 0.6283, grow, accelMag 0;
  * slash: torque += torqueMagnitude for 60 spins (or stunned), then radius
    0, accelMag 0.001 accelScale, cd = cycle + delay (the C swept laserAngle
    by 0.16 for 40 spins);
  * laserSword: vertexCollision over [map, body, [playerBody, playerHead]]
    with NO cloak check (unlike ace's swords and the level lasers), stamp +60
    then damage (the C: "within 30 of the segment", no +60, damage first).
- vertexCollision domains differ by spawner: some spawn.js swords / lasers
  include the player unconditionally ([map, body, [playerBody, playerHead]]
  at spawn.js 3142, 3415, 3868, 6348, 6563 and slasher), others only when not
  cloaked. Each C port must use the matching domain.
Tests [374] 3 checks.

## Turn 258: the beam / sword enemies' vertexCollision domains

n-gon's beams use different domains; the C must use each one's own:
- unconditional player ([map, body, [playerBody, playerHead]], hits a CLOAKED
  player): roundwormBoss's laserSpear (dead code: me.sword never becomes
  swordWaiting), roundwormBoss4, softSlicer, slasherSpiderLeg, sliceSpiderLeg
  (all the same laserSpear), slicer, slashBoss (laserSword), slasher (turn
  257), spawn.js slasher2 / 3 / 4 / 5, spiker;
- revolutionBoss: [map, [playerBody, playerHead]] (no body, no cloak check);
- cloak-aware ([map, body] when cloaked): finalBoss, roundwormBoss's laser,
  softStinger, stinger, stingWinger, stagBeetleBoss, laserTargetingBoss,
  laser, quadLaser, pentaLaserBoss, laserBaby, laserBoss, trainBoss2, the
  level lasers, ace's swords;
- laserBombingBoss: [map] when cloaked, else [map, player] (no body);
  laserLayer(Boss): [body] / [body, player] (no map).
Fixed this turn: mob_laserSpear (softSlicer, sliceSpiderLeg; slashBoss too
until its rebuild) is n-gon's laserSpear: the unconditional domain, a player
hit RETRACTS the spear (growRate = 1 / initial) even while immune, then the
stamp (+60) and the damage (the C's was "within 38 of the line", retracted
only on damage, no +60, damage first). slasherSpiderLeg's copy now stamps
first: the C's takeDamage immunity guard was removed in turn 216, and the
death prevention's immuneCycle = cycle + 300 was being overwritten by a
damage-first stamp.
Tests [375] 2 checks.

## Turn 259: laserTargetingBoss, laserBombingBoss, pentaLaserBoss rebuilt

Shared fixes: me.vertices = Matter.Vertices.rotate(me.vertices, Math.PI,
me.position) turns the POLYGON 180 degrees but not the angle
(mob_rotateVerticesPi on the local vertices; the axes are left as Matter
leaves them); Matter.Body.rotate moves anglePrev with angle (mob_bodyRotate);
vertex_collision_mapPlayer ([map, player] / [map]); spawn_grenade_ex
(lifeSpan, pulseRadius, size).
- laserTargetingBoss: while cycle % 100 > 50, a beam along this.angle (8000,
  cloak-aware [map, body, player]) does 0.006 damageScale EVERY frame with no
  immunity stamp. The orbitals loop's bound 2 + 0.3 sqrt(difficulty) is
  fractional (3 calls from difficulty 1; the C's (int) made 2). The C fired
  once per 100 cycles at angle + pi / 2 for 0.12 and lacked frictionStatic.
- laserBombingBoss: the beam is a TARGETING sight over [map, player] (no body;
  [map] when cloaked): on the player targetingCount++, past targetingTime
  (60 - min(58, 3 difficulty)) it drops 10 and throws grenade(vertices[1],
  tier, dist / speed, min(550, 250 + 3 difficulty), size 6) at speed
  min(55, 5 + 20 accelScale); off the player it counts down. spawnOrbitals at
  its DEFAULT chance Math.min(0.25 + 0.005 difficulty) (one argument: the
  value), after the radius draw. The C fired a damaging ray and passed chance 1.
- pentaLaserBoss: do: torque = lookTorque inertia 0.1, seePlayerCheck; while
  cycle % 140 > 70 five beams at angle + (i + 3) 1.25 (cloak-aware; a hit
  stamps +30 then 0.05 damageScale); onDamage: thresholds of 1/7, 60
  invulnerable cycles and a laserBaby in colors[colorIndex++] ("#f00", the
  default, past the list); the scatter uses the spawn radius; a baby's
  velocity.y is velocity.x + jitter (n-gon's); every draw through locals (C
  argument order is unspecified). The C fired once per 140 cycles at
  i 2 pi / 5 for 0.11, used 120 cycles and no threshold baby.
Tests [376] 5 checks.

## Turn 260: revolutionBoss, historyBoss, slashBoss rebuilt; laser_ray_damage retired

- revolutionBoss: bendFactor is drawn BEFORE mobs.spawn (its three draws),
  then Body.rotate(2 pi rnd); each frame, from VERTEX i, a laserSword of
  length |swordRadiusMax sin(laserAngle + 2 pi i / len)| (when positive) at
  bend + angle + (i + 0.5) / sides 2 pi, over [map, [playerBody, playerHead]]
  (no body, no cloak check), stamp WITHOUT +60 then the damage. The C fired
  the shared ray from the centre and lacked the rotation draw.
- historyBoss: no laser in n-gon. A circle (mobs.spawn with 0 sides: Matter
  makes 26 vertices for radius 30). Asleep, do schedules a setTimeout(2000) on
  EVERY frame the wake test passes (recall, or cycle % seePlayerFreq == 0,
  dist2 < 2e6 and not cloaked); each wakes it (do = awake) and repositions
  it. Awake: within laserRange (350) and not immune it drains 0.004 energy
  (0.0004 damageScale damage without energy); unless stunned / slowed,
  followDelay (a double: 600 - floor(90 rnd), -0.15 a frame to delayLimit)
  picks m.history[(cycle - floor(followDelay)) % 600] and setPosition keeps
  the velocity (y - yOff + 24.2859). A negative index throws in n-gon; here
  the reposition is skipped. The C had a timed laser, a force chase, a 12-gon.
- slashBoss: rotation draw, torque 0.00024 inertia (the C used mass r^2 / 2),
  delay 150, the sword from vertex 1 (radius 50, drawn even while waiting),
  0.07 damageScale (the C 0.03), growth max (0.005 + 0.0003 difficulty);
  waiting needs !m.isCloak and clear map / body rays, then it stops, turns
  invulnerable (damageReduction 0, frictionAir 1) and grows; 80 spins of
  torque then the reset. Its laserSword: [map, body, player], no cloak check,
  stamp +60 then damage.
- laser_ray_damage (the shared "within 38 of a 7000 ray" approximation) has no
  callers left and is removed.
Tests [377] 4 checks.

## Turn 261: the three approximate ray tests; Body.rotate keeps anglePrev

- Matter.Body.rotate(me, r) moves angle AND anglePrev (the angular velocity
  is kept). 13 spawners (flutter, laser, pulsar, quadLaser, softStinger,
  hopMotherBoss, laserScanBoss, bounceBoss, timeBoss, pulsarBoss, quasarBoss,
  defendingBoss, softFlutter) set only `angle` from the draw, so each began
  with an angular velocity of up to 2 pi a frame. Now angle += r;
  anglePrev += r.
- spawn.laser: Vertices.rotate(me.vertices, Math.PI) (local negated; the
  triangle's axes only flip sign), accelMag 0.0001 * accelScale (missing);
  the beam is vertexCollision(position, 8000 along this.angle, [map, body,
  player unless cloaked]) (was "within 30 of the beam, before the first wall",
  cloak ignored); 0.006 damageScale every other player cycle, no stamp.
- spawn.quadLaser: its do was invented. Now: torque lookTorque inertia 0.2,
  seePlayerCheck, cycle++ only with recall, firing while cycle % interval >
  0.7 interval, four beams at angle + (i + 2.5) 1.57 out to 8000 by
  vertexCollision, 0.003 damageScale each, every frame, no stamp; the vertex
  flip by pi. (accelMag 0.0003: no accelScale in n-gon.)
- laserScanBoss.onDamage: the four rays are vertexCollision(..., [map]) (a
  miss leaves best.x / y null -> 0 in JS arithmetic; vertex_collision_mapOnly
  starts at (0, 0)); the two level.laser it pushes to this.lasers were
  missing, and its do motionQuery()s them after checkStatus (Mob.scanLasers;
  level_laser_detach / level_laser_step).
Tests [378] 5 checks.

## Turn 262: the immunity stamp's order, site by site

m.takeDamage has no immunity check, but its death prevention (energy-as-health
with isDeathAvoid) raises immuneCycle to cycle + 300; a stamp written AFTER the
damage overwrote that with cycle + collisionImmuneCycles. The 21 C sites that
damaged first were each checked against n-gon:
- 18 stamp first in n-gon, now reordered: hazard opticalQuery, dungeon,
  soft lasers, temple grenade (level.js); pulsar, laserLayer, orbital,
  snakeBoss, laserBoss, laserLayerBoss, conductorBoss, kingSnakeBoss,
  tubeWormBoss, pulsarBoss, quasarBoss, finalBoss ring / orbitals / lasers
  (spawn.js; the ring and lasers use guarded stamps, so only their order
  changed). The stale "C convention" comments came from a guard in
  m_take_damage removed in turn 216.
- 2 damage first in n-gon too, kept: the generator level's falling damage, the
  ship's collideMob.
- 1 has no stamp in n-gon: the stinger's sting (removed).
- The ship's collideMob (player.js shipMode) also: cap 0.3 x damageScale (the C
  had 0.4, unscaled), the CPT reversal returns right after takeDamage,
  isStimulatedEmission ejects a tech, annihilation needs isDropPowerUp and
  energy > 0.08.
- The stinger, from its wingbeat on, 1:1: the wing colour draws Math.random()
  three times a frame; its two mob.wing calls (hurt every 10th cycle, push)
  were missing; the sting is vertexCollision (was "within 40 of the ray").
Tests [379] 2, [380] 1 checks.

## Turn 263: spawn.js slasher2 / 3 / 4 rebuilt; orbital, softStinger, stingWinger; domains checked

- spawn.slasher2 / slasher3 / slasher4: the C installed slasher_swordWaiting (a
  STAGE) as their whole do, so these tier 2-4 mobs never checked status, saw,
  moved or attacked (the stages the wait set were never called). Ported 1:1:
  * slasher2 (6 sides, tier 2): TWO opposite swords (vertices 0 and 3), +=
    growth to 320 + 3.6 difficulty, slash torque for 100 spins.
  * slasher3 (6 sides, tier 3, density 0.0012): ONE spear from the vertex
    nearest the player, x1.15 growth to 800 + 6 difficulty, velocity x0.5 on
    the trigger and x0.9 while growing.
  * slasher4 (5 sides: the C had 6; tier 4, density 0.0065, NO rotation draw):
    three spears (the nearest vertex and its neighbours at -/+0.2), x1.05 to
    600, damage 0.06, velocity x0.7 / x0.98, seePlayerByHistory(25) (25 is a
    history depth: the C had set seePlayerFreq = 25; it keeps mobs.spawn's
    floor(30 + 30 rnd)).
  * all: vertexCollision with the player included even when cloaked; the stamp
    (+60) before the damage. (These differ from ace's slasher2 / 3.)
- orbital: Matter.Query.collides(this, [player]) = SAT against the player's
  parts, and !(m.isCloak && tech.isIntangible) (the C: "within radius + 25 of
  the centre", no cloak check); setPosition keeps the velocity.
- softStinger: the sting is vertexCollision, cloak-aware (was "within 30").
- stingWinger: its own do (the C ran the stinger's): four wings by the VELOCITY
  angle (angleOff 0.4, flapArc 0.25, wingLength 100, ellipticity 0.2, dmg
  0.002), frictionAir 0.08 + ..., the colour's three draws, the sting within
  3000 at 450 - 50 rnd for 0.005, and every 30 cycles a drawn shaft (a draw).
- Verified against n-gon, no change: laserBoss (cloak-aware), laserLayer and
  laserLayerBoss ([body] + player unless cloaked, deliberately no map).
- spawn.spiker is dead code in n-gon (defined, never called or listed).
Tests [381] 4 checks; old slasher4 tests corrected (5-gon; seePlayerFreq).

## Turn 264: laserBaby, slicer, slasher5, stagBeetleBoss; trainBoss2 scoped

- laserBaby: its own code (the C ran laserTargetingBoss_do with invented stats:
  radius 20, damageReduction 0.1, accelMag 0.0004, frictionAir 0.02, an EXTRA
  lookTorque draw over mobs.spawn's, no density, no vertex flip). n-gon:
  radius 23, Vertices.rotate(pi), accelMag 0.00015 accelScale, laserInterval
  120, density 0.003, no shield, no rotation; do: lookTorque inertia 0.3,
  seePlayerCheck, attraction; while cycle % 120 > 60 a vertexCollision beam
  (cloak-aware) for 0.003 damageScale EVERY frame, no stamp.
- slicer: this.sword starts as a no-op and becomes swordWaiting only within
  500 (not slashing, the player not immune, a clear map ray to m.pos);
  swordWaiting picks the FARTHEST vertex, cd = cycle + 74, stops the spin and
  torques 0.0003 inertia by the cross sign; swordGrow's laserSpear includes the
  player even when cloaked; the flank tries FOUR rotations (r, -r, -r/2, r/2),
  setPosition keeps the velocity, then velocity = rotate(velocity, r) x 0.7
  always; onDamage (cd = cycle + 2 delay) and onHit (accelMag 0.0004, velocity
  x -0.9) were missing. (The C called slasher's shared waiting stage every
  frame, tried one rotation, zeroed the velocity.)
- slasher5: its two spears were missing (vertex 0 / cycle 262 and vertex 4 /
  cycle 52; long = 350 sin(cycle 0.007), wrap below 1; length max(10, long);
  the player included even when cloaked; stamp +60 first). radius 45 (the C
  had 40); seePlayerByHistory(40) is a depth (the C had set seePlayerFreq).
- stagBeetleBoss: rebuilt (the C's onDamage, recovery and chase were invented;
  no wings, no sting; isReactorBoss and a certain shield that n-gon does not
  have; no vertex flip; a generic onDeath; beetleBoss's flutter babies). Now:
  pushAway over body / bullet / powerUp / player by mass; babies as a per-frame
  ephemera (every max(3, floor(15 - len / 2)) cycles: a stinger of radius
  floor(7 + 8 rnd), no shield, density 0.01, velocity 10 + 10 rnd at the
  player, setAngle, alertNearByMobs; the boss's last position after death);
  onDeath (boss power-up, babies); onDamage at quarters (40 cycles, frictionAir
  0, wings 0, flapRate + 0.1, accelMag x1.2); do: thrust along the angle,
  steering, two wings (dmg 0.02), else the wings shrink; the sting every frame
  within 3000 (500 - 50 rnd, 0.004, a shaft draw every 10 cycles).
- trainBoss2: the C's do is 32 lines with NO laser (n-gon: vertexCollision,
  cloak-aware, stamp +30, 0.06 damageScale): to rebuild.
Tests [382] 6 checks; old stagBeetleBoss tests corrected (no shield, not a
reactor boss).

## Turn 265: trainBoss2 and beetleBoss rebuilt; freezeGrenade's parameters

- trainBoss2: the C ran the FIRST train boss's code (ammo grenades at the
  player, mines), no lasers, other numbers, radius 55, the shared track in
  another order. Now 1:1: its own 81-point track (from (-3200, 925)), placed on
  track[0]; mobs.spawn with 0 sides (Matter's circle); density 0.015, dr 1,
  frictionAir 1, mask bullet; onDamage at quarters (45 + 6 mode cycles, mines
  explode, ammo 15 + 6 mode + levels); do: force to the track point (next one
  within 20), sight (accelMag 0.03 near / 0.1 far), unless stunned a heading
  smoothed 0.9 / 0.1 from track[i - 3] to track[i + 3] (reset when the window
  wraps) and 8 track points each firing two lasers at right angles of length
  0.4 ceil(1300 - distance) when > 10 (vertexCollision, cloak-aware, +30
  stamp, 0.06 damageScale); while invulnerable, every max(12, 150 - 11 mode -
  3 levels) cycles six freezeGrenade(x, y, null, 40, 80 + 20 mode) along the
  track (below 360 live mobs: isHideHUD false); checkStatus last.
- freezeGrenade(x, y, tier, lifeSpan = 90, pulseRadius = 230 + 10 tier):
  spawn_freezeGrenadeEx; the death pulse uses the stored pulseRadius (the C
  always used 230 + 10 tier).
- beetleBoss: rebuilt like stagBeetleBoss (turn 264): its babies are flutters
  (density 0.002 -> 0.01), no sting, wings 0.006, threshold 0.4 / turn
  0.00003 inertia, onDamage 90 + floor(30 rnd) cycles (a draw), flapRate +
  0.13, accelMag x1.4, recovery wingGoal 250; the vertex flip and the rotation
  draw (before the shield's) restored; isReactorBoss removed (n-gon does not
  set it). The invented mob_pushAway / mob_babies are gone.
Tests [383] 3 checks; old beetleBoss tests corrected.

## Turn 266: trainBoss (the first) and spawn.mine against n-gon

- trainBoss: its 81-point track already matched n-gon exactly. The rest was
  approximate: no sight logic (accelMag 0.023 near / 0.1 far, foundPlayer /
  lostPlayer), mines every 30 cycles when OUT OF AMMO (n-gon: every 12 cycles
  WHILE INVULNERABLE, below 360 live mobs, past 5 levels), bounce bullets at a
  fixed 15 (n-gon: 8 + floor(4 rnd) + difficultyMode toward m.pos, rotated
  0.12 (rnd - 0.5), plus 0.4 x its velocity), both branches run (n-gon: if /
  else if), checkStatus first (n-gon: last), not placed on track[0], no
  onDeath bullets. Now 1:1. onDeath: boss power-up; its mine loop compares
  with this.explodeRange, which the train boss never sets (`< undefined` is
  false: no mine explodes, so no loop); past 6 levels, 20 bounce bullets at
  rotate(normalise(velocity) (-5 - 10 rnd), 0.5 (rnd - 0.5)).
- spawn.mine: contact is Matter.Query.collides with the player's parts and
  !(m.isCloak && tech.isIntangible) (the C: "within radius + 30"); on the
  countdown this.death() comes FIRST, then the blast (tech.isRadioactiveResistance:
  x0.2 on the damage and the 0.2 energy, missing in the C), then the chain.
- spawn.bounceBullet: checked, matches.
Tests [384] 5 checks; the old trainBoss track test steps two frames (it now
starts ON track[0]).

## Turn 267: the mob sweep; hopsploder / hopper; accelMag x accelScale

- Sweep of all 114 spawn.js spawners against spawn.c (C spawner, the do it
  installs, the C call graph's size against n-gon's logic, NOT PORTED notes):
  every spawner has a C counterpart; one runs another mob's do (hopsploder ->
  hopper_do); low C / JS ratios are LEADS (n-gon's counts include drawing
  records), ranked in AUDIT_LEVELS.md.
- hopsploder: its own do = hopper's plus spawn.grenade(x, y + radius, tier,
  30, 350, 6) on each chasing hop (spawn_grenade_ex); spawn.js sets NO onHit
  (the C's "explode when hit", wired in turn 138 because an unused function
  existed, was invented and is gone); its onDeath is all commented out.
- hopper / hopperBaby / hopsploder jump only on Matter.Query.collides(this,
  map) || Matter.Query.collides(this, body): SAT against map pieces AND bodies
  (mob_collidesMapOrBody; the C tested "within radius + 3 of a map edge").
- accelMag x simulation.accelScale was missing in grower, grenadier, seeker,
  spawns, freezer; bomb and mantisBoss set no accelMag at all (mobs.spawn's
  default 0.001 accelScale stood; n-gon: 0.0009 / 0.0005 x accelScale).
Tests [385] 2 checks; the old hopsploder onHit test now checks n-gon's grenade.

## Turn 268: the three "top suspects"; exact Query.collides for mobs; two corrections

- CORRECTION (turn 267's sweep): its spawner ranges ran to the next spawner
  with an (x, y) / (who) signature, swallowing every method declared otherwise,
  so laserBoss (405 -> 71 real logic lines), hopMotherBoss (282 -> 30) and
  historyBoss (322 -> 75) were never short. Re-ranked with the next method of
  any signature and drawing records excluded (AUDIT_LEVELS.md).
- laserBoss: matches n-gon in every gameplay statement (tether after 2000 ms,
  orbitals, density, the rotation, three 7000 beams by vertexCollision with
  the +30 stamp first). historyBoss: the turn-260 rebuild matches.
- hopMotherBoss: `for (i = 0, len = 1 + 0.05 difficulty; i < len; ...)` has a
  fractional bound (2 hop bullets at difficulty 10); the C truncated it to 1.
  (n-gon never sets its tier, so this.tier is undefined; the C sets 1: left.)
- query_mob_touches_map / query_mob_touches_body (Matter.Query.collides(this,
  map / body) for hopBullet, hopMotherBoss, sniperBullet): SAT of the mob
  against map pieces / body[] (the C: "any map vertex within radius + 40",
  "any body centre within radius + 60").
- CORRECTION (turns 251-266): n-gon's Math.random is UNSEEDED, so a draw made
  only for drawing (135 such lines in spawn.js: flashing colours, dashes, line
  widths) cannot change the distribution of any gameplay outcome; skipping or
  adding one only changes WHICH independent uniform feeds the next decision.
  Earlier notes that missing colour draws "shift every later roll" overstated
  it: those dummy draws are harmless but unnecessary, and no more are added.
  Draw ORDER matters only for the seeded generator (Math.seededRandom).
Tests [386] 2 checks.

## Turn 269: the stamp order re-verified (no change needed)

Requested again ("the 23 sites"); done in turn 262. A fresh scan of the whole
C tree (including turns 263-268's new code): 33 damage sites stamp FIRST,
exactly 2 damage first, and both are n-gon's own order, re-read this turn:
level.js 36312 (isFallingDamage: takeDamage, then a guarded stamp) and
player.js 7697-7709 (shipMode collideMob: takeDamage, then a guarded stamp).
A guarded stamp (`if (immuneCycle < cycle + collisionImmuneCycles)`) cannot
cut the death prevention's +300. Tests [379] / [380] still guard the order.

## Turn 270: kingSnakeBoss rebuilt; the spider bosses checked

- kingSnakeBoss (the C was largely invented: a 12-gon that grew / shrank all
  the time and switched modes by size, hopped by adding velocity, hurt by
  "within radius + 30" for 0.05, no eating, no trail ray, no release, plus a
  seePlayerByHistory and reactor tick n-gon does not have). Now 1:1:
  * mobs.spawn with 0 sides (Matter's circle: 26 vertices at radius 35);
    density 0.08; dr 0.4; history of 20 points (x + i, y) in a KingSnakeState
    slot (up to 256 points; the 64-point Mob.trail could not hold the
    unshifts); a 30-cycle ephemera resets every point to its position.
  * redMode / blueMode: JumpDistance 12 / 33 and ONE scale step next frame
    (x1.01 if radius < 25 / x0.96 if radius > 14): their loops re-schedule only
    when JumpDistance === 20 / 37, which it never is.
  * do: while the player is not immune, Matter.Query.ray([player], h[i],
    h[i + 1], 10) over the trail: +60 stamp, 0.15 damageScale, the trail
    collapses onto it. Every delay cycles (twice the delay if slowed or
    stunned) a blink: move() translates JumpDistance toward the target
    (velocity and spin then zeroed), pushes / shifts the history, eats bodies
    within 150 (not invulnerable, not unholdable: removed, +0.25 health;
    body.splice without i-- SKIPS the next body); the target is the nearest
    power-up in view within 3000 (eaten if within JumpDistance + 2 radius:
    stored, health 1, history + 4), else the player in view, else its
    seePlayer position (cloaked) or the first clear m.history point.
  * onDamage at quarters (170 cycles, dr 0, history + 10, blueMode); recovery
    redMode; onDeath: boss power-up, then each stored power-up over frames at
    a random history point (25 jitter).
  * State slots are matched by mob index and generation; a new spawn clears
    any stale state with its index and generation (generations restart after
    mobs_reset).
- spiderBoss / 2 / 3: their shared core (turn 169) matches n-gon (do: gravity,
  searchSpring, checkStatus, springAttack); the sweep's ratio was the spring
  constraints' object literals.
Tests [387] 4 checks; the old king snake size test now follows n-gon.

## Turn 271: the soft grid bosses; blockBoss and blockMob's host

- centipedeBoss / caterpillarBoss / larvaBoss / mayflyBoss share one n-gon
  template, now one C builder (spawn_softGridBoss): shields off while
  spawning; the head (softStinger / softSlicer with its accelMag, mayfly's
  sword 400 / 1.09), mayfly's softFlutter wings (cols gridX - 6 and 3, dr
  0.18), softBody (each boss's dr; mayfly density 0.0002); past col 2
  isInvulnerable with damageReductionMemory and dr 0, else fill #fff; tier
  and col on every cell; per cell the six constraints in order (right,
  bottom, bottom-right, bottom-left, right 2, bottom 2); mayfly sets every
  cell on a ring. The C caterpillar / larva / mayfly set no col / tier /
  invulnerability, so the soft mobs' onDeath chain (unlock col + 1..3) could
  not work there, and had 4 of the 6 constraints; mayfly's body dr was 0.15
  (n-gon 0.12) without the density, and it had no ring; the C centipede
  (otherwise right) did not switch shields off.
- spawn.blockMob(x, y, host, growCycles, isIce): a host gives the radius
  min(70, |v0 - v1| + |v1 - v2| / 2) (only the second side is halved) and,
  under 150 x 150, its exact vertices (setVertices); no host: 1.25 + 3.5 rnd;
  growCycles is taken as given (blockBoss passes 0). spawn_blockMobHost.
- blockBoss: this.target (player / a block / null), retargeting every 30
  cycles (the player when far and target-less, else the nearest block in
  view); blocks within 700 (holdable, not invulnerable) become host-shaped
  necro blockMobs (body.splice without i-- skips the next); every 90 cycles,
  while necro mobs number under 20 rnd rnd, up to 3 rnd more (each shrinking it
  x0.99, +0.001 dr, torque 0.000035 inertia, placed at the closure radius +
  200 rnd). The C chased only the player and turned only the first block in
  range into a generic blockMob.
- Not done (to do): myriapodsBoss (several centipedes at `where` points, body
  segments with their own onDeath counting the soft-boss pieces); pitcher4.
Tests [388] 3 checks.

## Turn 272: myriapodsBoss, pitcher4, iceBlockBoss, panpsychism

- myriapodsBoss(where, radius = 18, gridX = 14, gridY = 2): one shared softID; at
  EACH point a soft centipede (softSlicer head accelMag 0.0013; softBody cells
  with their own Math.random() softID, dr 0.09, not invulnerable, and an
  onDeath that only clears isSoftBoss: its count is unused and the rest is
  commented out); tier 3, col, the six constraints. spawn_myriapodsBossAt. By
  name with (x, y), `where` is a number and n-gon builds nothing (kept). Its
  only n-gon caller is a subway station (stations are still to port).
- pitcher4: the C installed pitcher_do (the one-ball pitcher's stage runner)
  without a stage, so it never acted. Now its own look / spin / onDeath:
  three balls (spawn.ball(x, y, 12, 960): spawn_ballEx gives ball its time
  parameter), revolutions counted as the vertex angle crosses fireDir, ball i
  thrown past i + 1 revolutions at 23 + floor(18 rnd) with 6 (rnd - 0.5)
  jitter and recoil, back to look past 3 with cd = cycle + 120 CDScale;
  onDeath expires held balls and leaves a boost each.
- iceBlockBoss: rebuilt (the C had an aura on the boss, a random-angle calve,
  no minions, no absorbing / targeting, and a plain onDeath): if invulnerable
  (recovery scatters 10 ice blockMobs toward the player, +0.001 dr each) else
  every 30 cycles: every 210 a freeze field ephemera (fixed where made, radius
  120 x0.99 a frame, slows the player 0.7 / 0.94 with 0.00023 damage, bullets
  0.95 / 0.97; removeEphemera does not return), then blockBoss's 30-cycle
  section with ice blockMobs (blockBoss_tick30, shared).
- panpsychism (junk tech): setInterval 6000 ms (tech_interval 360): over body[]
  backwards each holdable block becomes a host-shaped blockMob (growCycles 0),
  dropping power-ups unless its block isAboutToBeRemoved (the C effect was
  empty).
Tests [389] 3 checks + 1 myriapod check; old myriapod / iceBlockBoss tests
follow n-gon.

## Turn 273: the nine "several accelMag" enemies; tendrilBoss3 rebuilt

- With correct function boundaries (turn 268's fix) the nine reduce to one
  real mismatch. zombie (0.003), hopMotherBoss (0.05), bigSucker (0.00014),
  sneakyStriker (0.0008) and slashBoss (0.0006 / 0 in swordWaiting / 0.001
  accelScale in swordSlash) match; historyBoss, laserBoss and sniperBullet set
  none in n-gon or the C (mobs.spawn's default). The "several assignments"
  were turn 267's range bug.
- tendrilBoss3 (rebuilt): setup accelMag 0.0004 (the C 0.0002), friction 0,
  lookTorque 0.0000008, seePlayerFreq floor(30 + 20 rnd) then 70; ring(): a
  9-hopMother tendril then a 9-flutter tendril of radius 12 (the C: hopMothers
  only, radius 0.4 r), each tendril's first two attached to the boss (0.02,
  damping 0.03) and the rest chained by constrain2AdjacentMobs(9, 0.02, false)
  (the C tied every hopMother to the core at 0.04); every spawned mob joins
  `targets` (tb3Owner); onDamage at quarters: 90 cycles (the C 60) and another
  ring(); do counts invulnerability down ONCE (the C also ran reactor_tick,
  which counted it again: 60 lasted 30); onDeath: removeCons, kill every
  target, boss power-up (the C: a generic onDeath that left the tendrils).
  The other seven reactor_tick callers use it as their only countdown.
- mantisBoss's accelMag fix (turn 267) now has a test.
Tests [390] 4 checks.

## Turn 274: re-estimated per-file accuracy (measured; tools/measure_port.py)

Method: (1) gameplay-method presence: n-gon methods with a C function of the
same name (underscores ignored), drawing / UI split out; (2) admitted gaps:
tech "not translated" stubs, tech hooks n-gon's gameplay reads that the C
never reads outside tech.c, NOT PORTED markers; (3) audit history (spawn.js was
swept in turns 262-273). Behavioural accuracy = presence discounted by the
measured gaps and by what the audits found; UI / drawing is NOT counted (a
headless-first port; the 3DS phase renders).

| file | presence (gameplay) | measured gaps | accuracy (was, turn 256) |
| engine.js | (no methods) | not re-measured | 97 (97) |
| mob.js | 42 / 44 | facePlayer, turnToFacePlayer | 92 (90) |
| powerup.js | 14 / 16 | pauseEjectTech, showDraft; 8 NOT PORTED; choice UI 1 / 20 | 85 (93) |
| spawn.js | 114 / 114 spawners | swept 262-273: ~25 mobs were badly wrong (the old 96 was optimistic); 10 NOT PORTED | 94 (96) |
| bullet.js | 53 / 54; 12 / 12 guns | onCollision; 3 NOT PORTED | 90 (90) |
| tech.js | 543 / 543 slots | effect stubs 34 empty + 79 partial; remove 22 + 134; allowed 86 partial; 17 hooks absent, 76 never read by C gameplay | 75 (90) |
| player.js | 44 / 48; 11 / 11 fields | resetSkin, setFillColors, storeTech, throwBlockDefault | 88 (88) |
| level.js | 123 / 129 | intervals, underpass, the two templates, constraintPopUp, unPause; subway stations; 50 NOT PORTED | 92 (94) |
| simulation.js | 19 / 25 | construct mode, wipe, trails, textLog; 11 NOT PORTED | 58 (59) |
| lore.js | bookkeeping only | no dialogue or conversation flow ported | 12 (50) |
| index.js | 3 / 8 (cycle, seededShuffle, vertexCollision) | settings, menus, build mode | 35 (50) |
| PROJECT (line-weighted) | | | 86 (88) |

The two large corrections: tech.js (90 -> 75: about a fifth of tech effects
are stubs and about a fifth of the gameplay hooks are dead) and lore.js (50 ->
12: only the bookkeeping exists).

## Turn 275: the 34 empty tech effects (triaged); 8 ported; panpsychism's interval fixed

Triage of the 34 effect() stubs with no code (tools/measure_port.py):
- ported (gameplay): applied science (over frames, per inventory gun, one random
  allowed / non-junk / non-bad / below-max gun tech whose `requires` names that
  gun and not after " not "), counterfactual (powerUps.tech.effect() two frames
  later), quintessence (while research remains, one research a frame -> 3
  coupling via spawnDelay; remove refunds), and the gameplay junk: spinor
  (m.look: angle ((x + y) / 100 + pi) % pi * 2 - pi), energy investment (every
  10 s all energy taken, twice returned 5 s later), panopticon (every 1 s
  unshielded drop-power-up mobs locate the player), wall jump (jump sensor
  36 -> 80 wide; m.jumpSensorW replaces the constant).
- empty in n-gon too: "what the block?", "undefined".
- waiting on other work: Lie group (needs tech.Casimir, one of the absent
  hooks), archetype / aberration (need localSettings.techHistory: offered only
  after 200 stored choices).
- display / browser / external only (no gameplay): palantír, motion sickness
  (camera only), mouth, all-stars, true colors, not a bug, encryption,
  aerodynamics, pop-ups, performance, pitch, blur, hue-rotate, brightness,
  umbra, lighter, n-gone, prism, cosmogonic myth, planetesimals; tinker / NFT
  (localSettings writes; tinker's isJunkExperiment goes with persistence).
- BUG FIX: turn 272's panpsychism passed a void(void) tick to tech_interval,
  whose callback must take the Ephemera and check tech_interval_due: it ran
  EVERY frame (a compiler warning said so). Its test called the tick directly.
Tests [391] 8 checks. The 76 settings the C never acts on: not started.

## Turn 276: the 76 dead tech hooks, batch 1: mob.death() rebuilt

The 76 (75: one was tech.tech itself) are mostly one condition each in a
gameplay function; mob.js's death() and damage() hold 16. mob_death is now
n-gon's death() in order:
- added: isSoonZombie (5 unpaused frames, then spawn.zombie; stops if the
  player dies), iceIXOnDeath (slowed mobs: 2 sqrt(min(mass, 25)) x stacks
  iceIX), deathSpawns / deathSpawnsFromBoss (min(12, s ceil(rnd difficulty s))
  spawns; velocity.y = this.velocity.x + jitter: n-gon's slip, kept), healSpawn,
  isVerlet (timePlayerSkip 30 / 60 next frame; isBarycenter's orbit bot),
  isEnergyLoss, isRemineralize / isDemineralize (with the 0.9^seconds decay),
  sporesOnDeath (flea / worm / spore), isConchoidal, isBotSpawnerReset,
  botSpawner, isMobDeathImmunity, isAddRemoveMaxHealth, cloakDuplication, and
  the isShieldAmmo branch for a dying shield.
- fixed: isExplodeMob / nailsDeathMob ran for EVERY mob (n-gon: only power-up
  droppers); mineralDamage *= 1.08 ran on every kill (n-gon: isDemineralize
  only, after the decay); radiation went to mob[0] (n-gon's `if
  (closestIndex)` skips index 0: kept).
- not ported: isChitin (needs tech.wire.segments: the wire tech), isVerlet's
  trailing simulation.loop() (an extra frame from an rAF callback; the C frame
  loop is not re-entrant).
- the death now makes n-gon's unconditional draws (`Math.random() <
  tech.sporesOnDeath`, `< tech.botSpawner`), so the old harvest test's exact
  ammo count (which caught a random drop) became >= 2.
Tests [392] 6 checks; the old mineral test follows n-gon.

## Turn 277: mob.damage(); startGame's "checks"; isQuantumEraser; tools in the repo

- The container was reset between turns (/home/claude/n-gon-c was gone); the
  tree was restored from the packaged zip (verified at the end of turn 276).
  The mutant runner and the reader now live in tools/ (mutant.py,
  rd_spawn.sh) instead of /tmp.
- mob.damage(): isMobLowHealth (x3 below 0.25, droppers only) and isNegAura (x8
  within fieldDrawRadius + 2 radius + 20 of m.pos, field 3, health < 0.6) were
  missing; isFarAwayDmg used sqrt(d) from m.pos (n-gon: sqrt(max(500, min(3000,
  distanceToPlayer())) - 500), from player.position: no bonus at 500, the C
  gave +15%); energySiphon was missing; isChatter is display only.
- startGame's "checks" ephemera (simulation_checks): the C ran only its fall
  check, EVERY frame. Now once a second: the overfill drain (x
  tech.overfillDrain, 0.7 after the resets; cap 1e6), the fall check, death on
  a NaN position, for 5 s after a kill isEnergyRecovery / isHealthRecovery;
  every 7 s: the stuck check (240 cycles behind the map -> the entrance),
  isZeno (5% of health / energy), cyclicImmunity, and fallen bodies (rescued if
  invulnerable, else removed), power-ups (rescued: by the fall bounds, else to
  the exit +- 15), mobs (a boss in "position" mode rescued, else death()) -
  none of which the C had.
- clearMap: isQuantumEraser (0.44 x live droppers; a frame later that many
  spawnDelay(random of heal / ammo / heal / ammo / research / coupling /
  boost / tech / gun / field, 1)).
Tests [393] 6 checks.

## Turn 278: the player hooks, batch 1: throwing blocks; perfect diamagnetism's push

- m.throwBlockDefault (player.js:3789) rebuilt: charging (the drop when energy
  runs out; isTokamak's isTokamakFly hover; isGroupThrow's levitation / pull);
  release: isTokamak consumes a charged, vulnerable block (energy 0.25
  sqrt(mass) min(5, charge), a pulse, isTokamakHeal up to 5 sized heals or a
  Casimir; isGroupThrow pulses away every other holdable nearby block, from
  i > 0 as n-gon); otherwise the throw: bullet category with mobShield, the
  "solid" timer (back to a body once 100 away AND no longer m.holdingTarget,
  which the throw does not clear: the C never restored it and cleared the
  target), the map-overlap slowdown, throwCycle, n-gon's recoil (speed /
  (crouch ? 30 : 10) sqrt(mass) in x, / 30 in y; the C used speed mass /
  playerMass / 2), isStaticBlock, isAddBlockMass (x1.04 every 20 ms),
  isGroupThrow's launch. Not ported: isEntanglement and the eigenstate branch
  (need m.eigen).
- m.perfectPush(isFree) (player.js:4928) rebuilt: deflectDmg's plain damage and
  the block-radiation DoT were missing, as were bulletsToBlocks, stunField, the
  unstable-mob death and the player knock-back; the mob's velocity is SET
  (the C applied an invented force); isPerfectBrake's free redirect. The field
  now drains fieldRegen and sets fieldAngle while the button is held, pushes
  NOT free then (the C: free), pushes free on release (the C: never), and caps
  mobs heading at the player (isPerfectBrake). Not ported: the isThrowBlocks /
  down section (player.js:5154-5204).
- Waiting on other work: isCoyote / isGrabEnergy (the skins: m.resetSkin and the
  mech skin's ledge grab, not ported), isEntanglement / isEigenstate /
  isNormalMode (m.eigen), isDamageCooldownTime (a leg colour: display).
Tests [394] 5 checks; the old push test reads the velocity.

## Turn 279: the wormhole field rebuilt; the alternate-reality flags; isAltRealitySpawn

- Wormhole (m.fieldUpgrades[9].hold, player.js:6851): the C marked hole 1 on one
  press and hole 2 on the next. Now n-gon's: while the button is held, aim at the
  mouse (isWormHolePause freezes mobs / bodies, steps the cycle back, freezes the
  player); ready when energy > drain ((isFreeWormHole ? 0.02 : 0.16) +
  manifoldCost), a clear line to just past the mouse (or isWormholeMapIgnore)
  and no map in a 40-wide vertical ray at the mouse. On release: drain, teleport
  (translatePlayerAndCamera with isWormholeMapIgnore, else setPosition), kick
  normalise(sub) 15 and -5 in y, +5 immunity, bots scattered round the player,
  the hole from the old m.pos to the new position (angle, unit = perp),
  isWormholeDamage (a 100-wide mob ray: DoT 1 for 420, stun 360),
  isNewWormHoleDamage (manifoldCost +0.08 and damageDone x1.5 for 300 cycles).
  While open: one power-up a frame (fieldRange x0.8; the C used every one) and
  one block a frame; consuming a block: coupling energy needs coupling > 0 only
  at hole 1 (n-gon's asymmetry), the worms fly at rotate(unit, pi / 2) x -10 =
  10 along the hole (the C: sideways), and it is marked dead (the C shifted the
  body array, renumbering every later body); isWormHoleBullets (bullets through
  the mirrored offset, once each: Bullet.isInHole; mobs pushed off both mouths).
  n-gon's wormhole has no block-holding branch. Not ported: the down x3, up,
  down key pattern (an input event handler).
- isAltRealityTech: the pool table's trailing members are never positionally
  initialised, so the five alternate-reality techs (Hilbert space, Banach space,
  quantum immortality, many-worlds, Psi(t) collapse) were not flagged and
  m.switchWorlds erased them; now set by name with the heal techs
  (isNonRefundable: no n-gon tech sets it).
- isAltRealitySpawn (m.switchWorlds): 5 power-ups and five of n-gon's seven
  random spawns (spore, worm, flea, drone, ice IX, missile, super ball).
- Deferred to the weapon batch: the grappling hook (the C's is invented: a
  raycast pull; n-gon fires b.harpoon bullets, not in the C) with
  isHookDefense; isLaserField / isLaserLens (need b.laser, not in the C).
  isExtruder: the extruder variant of the plasma torch's hold is missing
  (b_extruder exists but nothing calls it).
Tests [395] 6 checks; the old swallow test reads the block's alive flag.

## Turn 280: b.laser completed; the grappling hook field; laser field; the lens

- CORRECTION (turn 279): b.laser, b.grapple and b.harpoon DO exist in bullet.c
  (their definitions span lines, which my search missed). The harpoon is
  substantially ported; b.grapple is partial (about 118 C lines against 300);
  the grappling hook FIELD never called b.grapple.
- b.laser: added tech.laserCrit (iridescence: an unshielded mob hit square-on,
  dot > 0.999 - 0.5 / radius, x(1 + laserCrit) for the rest of the beam), the
  block push (isLaserPush on a body), tech.isLaserGrabPowerUp (a power-up nearer
  than the struck mob / map / block, as Matter's near-circle; heal / ammo /
  age > 30 conditions; +0.8 energy), applyForce's torque at the hit point;
  fixed the reflection ping-pong break (compares the struck object, kind and
  index; the C compared the index alone and never broke on mobs).
- The grappling hook field (player.js:7369): the C's was invented (a 900 ray
  whose hit point pulled the player). Now n-gon's: holding the button fires
  b.grapple from 40 ahead (15 / 20 cycle cooldowns, -0.02 energy), caps the
  player's speed at 100, grabs power-ups; released: isHookDefense (a visible
  vulnerable mob within 300: -0.1 energy, a harpoon at it and 5 more round the
  circle, each drain 0). Not ported: the up-up-down-down key pattern.
- m.pushMass: isLaserField (12 rotating lasers for 20 + floor(maxEnergy 30
  0.0018 / laserDrain) cycles, x2.5 laserDamage, x lensDamage with the lens),
  the field emitter's coupling iceIX spray and bulletsToBlocks (all "marked").
- The laser gun's lens (bullet.js:7935; the C had none): lensAngle turns 0.03 a
  frame, lensDamage = lensDamageOn inside the arc (isInsideArc), else 1;
  chooseFireMethod sets do = lens with isLaserLens; the pulse do calls lens()
  only with it (the C called stuckOn every frame) and multiplies by lensDamage;
  the lens tech's remove now re-runs chooseFireMethod (an untranslated stub).
- The laser gun's beam-splitter / collimator / history / wide-beam modes are
  still missing (weapon batch: their lensDamage now exists).
Tests [396] 7 checks.

## Turn 281: the laser gun's fire modes

The C laser gun had only fireLaser and the plain pulse. Now bullet.js:7965-8234:
- chooseFireMethod in n-gon's order: do = lens / stuckOn; pulse (do = the
  history pulse with historyLaser, else the plain pulse); else collimator, beam
  splitter, history, wide beam, plain.
- fireLaser: r = 20 player.scale, x lensDamage (was missing).
- fireSplit: 1 + beamSplitter beams diverging 0.35 (0.15 crouched), 3000 long.
- fireSplitCollimator: 1 + beamSplitter beams from points sweeping round the
  player (sin(cycle 0.037 + phase i), x0.4 crouched, r = 30), parallel to the
  aim.
- fireWideBeam: a thick centre beam from the eye plus wideLaser - 1 pairs offset
  +-7.5 i, each only if the eye sees its start (map and body rays); x0.7, no
  reflections, push 0.3.
- fireHistory: the beam plus historyLaser echoes from m.history[(cycle - i
  ceil(23 - historyLaser)) % 600] (yOff offset + 2 i), x0.7, thick. A negative
  index (n-gon throws on undefined.yOff) is skipped.
- the pulse: beamSplitter fires 1 + beamSplitter pulses of the plain charge (no
  1.8, no lens); the history pulse (spacing ceil(30 - 2 historyLaser)) fires
  1.65 charge lensDamage from each history point.
- diffuse beam's and delayed-choice's removes were untranslated stubs that
  skipped chooseFireMethod (the leak test caught both); ported.
Tests [397] 4 + [398] 2 checks.

## Turn 282: b.grapple rebuilt (bullet.js:1408)

- The body: the 5-vertex hook (vertices[2] catches, vertices[0] anchors the
  rope), not an 80 x 4 rectangle; launched at the player's velocity (the C used
  an invented formula); drawStringControlMagnitude / Flip's two draws kept.
- Flying (button held): grabBlocks (a holdable block in contact, judged by
  blocks[0]'s mass < 40 as n-gon: retract, then with hookNails on a vulnerable
  block 3 x hookNails targeted + 13 nails and the block destroyed, else caught,
  blockDist = its distance from the player NOW) and grabPowerUp (the harpoon's,
  then m.grabPowerUp); released: retract. Hitting the map (SAT, not a point):
  back off 20 along the angle, and only if still embedded attach (hookNails 1 x
  + 4, sleep, endCycle + 5).
- Attached: grabPowerUp; the rope from vertices[0]; down = slow pull + 3 g,
  up = -1 g, slow when out of energy; drag 1 - 30 / clamp(dist, 100, 700) - 0.1
  (speed > 66) (the C: velocity.y > 0); pull 0.0004 clamp(dist, 15, slow ? 70 :
  200) (the C: x mass, 100..700, x0.3 slow); drain beyond 500.
- Retract: attached false, density 0.0005, mask 0, the same random spin, a kick
  of min(5, max(caught mass, 0.5)) x (crouch ? 0.1 : 0.2) (the C: always 0.5),
  no invented minDmgSpeed.
- Return: the kick is normalise(v - player v) x 0.0002 (the C did not
  normalise); within 100, isReel pays 0.00113 min(blockDist, 800) ONLY when
  carrying a block, then the hand-off: the player holds it, combined momentum
  (player mv + 15 blockMass along the grapple) / (defaultMass + blockMass),
  definePlayerMass, the block's collisions off (the C: "ports with
  block-holding"); otherwise drain, the return force, grab power-ups / blocks.
- beforeDmg: isShieldPierce restores the shield a frame later (the C left it
  off), hookNails 1 x + 4, the isHarpoonPowerUp (1.8) / isHarpoonFullHealth
  (2.11) density boosts, retract. onEnd: a caught power-up is collected.
- hookNails' targetedNail uses n-gon's default speed 40 + 10 rnd (the C: 40).
Tests [399] 5 checks; the old reel tests now carry a block (n-gon only pays then)
and catch a real one for blockDist.

## Turn 283: the weapon hooks: the shotgun's bullet types, the nail gun's variants, small hooks

- The shotgun's fire (bullet.js:6248): the C fired only spray(16). Now coolDown
  (with isShotgunImmune: floor(60 / 47 fireCDscale) immunity crouched /
  standing), spray(num) with n-gon's FRACTIONAL counts (the C cast them), and
  chooseBulletType: isLaserShot (an ephemera of 150 bulletsLastLonger
  max(1, rifling) cycles firing a thick 0.23 laser from where it was fired,
  plus beamSplitter's alternating spreads), isRivets (a 56 x 25 rivet: density
  0.005, gravity, turning to face its velocity with torque turnMag = 0.04
  bulletSize^3.75 as angular velocity over Matter's inertia, incendiary end,
  fragments / incendiary / crit on a hit; plus spray(12)), isNailShot (17
  rifling nails), isSporeFlea (fleas with setDamage), isSporeWorm, isIceShot,
  isFoamShot, isNeedles; and shotgunExtraShots (a frame loop: every ceil(7
  fireCDscale) frames another coolDown and volley).
- The nail gun's chooseFireMethod: fireRecoilRivets / fireRivets / fireNeedles
  (the C had none): a 5 x 1 rivet (2.75 dmg or irradiated, density 0.002, torque
  0.002 mass to face its velocity, nail crit / crit / irradiation / fragments,
  incendiary wall blast), the recoil ramp, the knock-backs; needles: one, then a
  burst on odd frames (5 crouched, 3 standing), paused with the game.
- iceEnergy (iceIX: 10 ms later, only if the mob died), isNeedleIce (and the
  needle sticking in walls, which the C lacked), isExponential (drones: shrink
  x0.9 with more than one map contact, else grow x1.03, in growScale), and
  isTargeting (a missile steers at the mouse with down held).
- Waiting: isZombieMobs / isSporeGrowth (the spores gun's sticky pod: the C has
  no sticking code), the radioactive drone's isExponential (no radioactive
  drone in the C).
Tests [400] 11 checks.

## Turn 284: the sporangium and the radioactive drone

- CORRECTION (turn 283): both exist in bullet.c (sporangium_*, keyed by
  stuckKind / stuckIdx, and b_droneRadioactive); my search used n-gon's names
  (stuckTo, radioRadius). Both were partial.
- The sporangium (bullet.js:7181): sticks by Matter.Query.collides (SAT) to a
  mob first (in mob order), then a block, then the map (the C: mob distance, a
  body point test); the offset is kept in the host's frame (rotated by -angle,
  re-applied with its current angle; 0 for isVerticesChange mobs) (the C:
  unrotated); mask stays 0 while the mob lives (the C set it to map every
  frame), and only when it dies does it become map with gravity 0.0006; a block
  is followed even if gone (n-gon does not check); isNonStick blocks
  (level.vanish; the dojo's, with the dojo's loop) make it grow but fall
  (PBody.isNonStick); isZombieMobs; grow: isSporeGrowth (every 40 cycles a
  spore / every 80 a flea or worm, shrink x0.96, x0.9 on a live mob), else
  x1.01 / x1.03 on a live mob to 30; onEnd: spore colony's random payload (8
  kinds, with n-gon's count-as-2 rules), spores use the host's velocity even
  if it died; the pod is n-gon's 20-gon (the C had 12).
- The radioactive drone (bullet.js:3775): per-drone THRUST +- 0.00025, the
  launch velocity (the C ignored speed), the player's damage x
  dmgToPlayerByLevelsCleared, n-gon's dmg *= 0.25 carried to later mobs (kept),
  isExponential (x1.03 always, with its radius; the C's note described the
  plain drone), power-up gathering (with a mob locked: take one within ~141;
  without: take one in reach or lock onto the nearest visible), isDroneGrab's
  improvement (x2.25, +1000 cycles, x1.25 radius), the isDroneRespawn onEnd.
- delayDrones' fractional count runs ceil() times (the C truncated it: a mass-1
  block made no drone); the plain drone's respawn passed deliveryCount 1
  (n-gon: the default 0); its removal still shifts the body array (to fix).
- The plain drone's power-up code lacks the lock-onto-power-up branch and uses
  0.94 (to check against bullet.js:3566).
Tests [401] 6 checks; the old spore check now follows n-gon (mask 0 on a live mob).

## Turn 285: the choice screen's content; pauseEjectTech; the drone's power-ups; descriptions fixed

- The ordinary drone: eatPowerUp = onPickUp + effect() + remove (the C skipped
  effect(): a heal / ammo / research a drone collected did nothing) and
  isDroneGrab's improvement (x2.25, +3000 droneCycleReduction cycles); the
  branch with no mob locked (take one in reach, else lock onto the nearest
  power-up past the map, and home on it); isDroneTeleport (blink up to 350,
  velocity max(20, 1.5 speed)). The 0.94 heal threshold was already right.
- powerUps.pauseEjectTech(index) (paradigm shift): eject and banish a held tech
  for pauseEjectTech x 0.01 health / energy, the cost doubling; if that would
  kill, paradigm shift itself is ejected. powerups_pauseEjectTech.
- showDraft's gameplay (isChoosing, pause unless isNoPause) was already in
  draft_open. The screen's content: powerups_draftCardText (techText's "name
  (count + 1x)" and description; fieldText's name and description, from
  src/field_text.h generated by tools/gen_field_ref.py, the molecular
  assembler's text by molecularMode; gunText's name), powerups_draftCancelKind
  and powerups_draftResearchKind (cancelText / researchText's choices).
- DESCRIPTIONS: tools/gen_tech_ref.py stripped <br> to nothing, gluing the words
  of 192 of the 279 plain descriptions ("phonon wavesyou can jump"); a browser
  renders <br> as a line break, so both the table and js_tech_ref.h now carry
  "\n"; cordyceps' empty description filled.
- Not ported: the guns' descriptionFunction() texts and the 181 dynamic tech
  descriptions (their table text is ""); the choice screen's rendering (3DS).
Tests [402] 8 checks.

## Turn 286: the skin system (m.resetSkin, m.skin.*), the mech ledge grab

- m.resetSkin (player.js:1037): isAutoZoom, hardLandCDScale 1, yOffWhen 70 /
  49 / 22, isAltSkin false, coyoteCycles 5 + 120 isCoyote, hardLanding 130,
  squirrelFx / squirrelJump 1, velocitySmooth 0, setMovement deferred one frame
  (requestAnimationFrame: a pending flag + ephemera; m_skinFlushDeferredMovement
  is the test's "next frame"), b.setFireCD; the drawing (m.color,
  setFillColors, m.draw = defaultDraw) is display. m.skin is an id for the
  renderer; m.skinFn the gameplay part of the skin's m.draw, run each frame
  where n-gon calls m.draw() (before m.hold()).
- m_skinApply: the movement parameters of egg, mech, strokeGap, energy,
  tungsten, dilate, dilate2, cat (and yOffWhen for favicon); the rest draw only.
  The mech skin's draw: the ledge grab (left / right sensors at +-25, 50-95
  below; x velocity 0, 0.65 vertical, undo gravity, ledgeCoyote +-20 counting
  down, ledgeJump with -1.1 jumpForce and a sideways push under a ceiling ray),
  isGrabEnergy (0.0068 per frame while grabbing) and isGrabFireRate (its
  drawLeg's setFireCD; b.setFireCD's x0.25 while ledgeCoyote != 0, FLAGGED until
  now).
- The 19 techs' skin calls (dropped as untranslated): effects call their skin,
  removes call resetSkin under n-gon's conditions (this.count, m.alive for
  Hilbert space, isFireMoveLock for Higgs), acoustic levitation re-applies mech
  / strokeGap; rhythm and wall jump never reset (n-gon; rhythm documented in
  the leak test).
- NOT PORTED: scaleInvariance / scaleInvariance2 (they rescale the player's
  body: needs player-body scaling), eigenstate (m.eigen): their techs keep the
  C's scale bookkeeping; the skin sets its id only.
Tests [403] 5 checks.

## Turn 287: player resizing and the scale-invariance skins

- The player's parts are size-aware: m.geomScale is the accumulated
  Matter.Body.scale (about player.position); the torso, the head's shape, both
  sensors and the jump-sensor ground check scale with it; m_bodyScale(f) also
  scales the head's offset (the head part's position); mass is kept (n-gon's
  setMass(mass)). m.scale stays n-gon's tracked player.scale number.
- torsoDeform: playerBody.vertices[3] / [6] (the C torso's 2 / 5, the hip
  corners) y -= 20 at x2 "to walk over bumps"; it persists through every later
  scale and resetSkin, as in n-gon; bijection's remove gives +40 back.
- m.skin.scaleInvariance (x2, x3 damage; down: x0.5, x0.7 damage taken, damage
  / 3; down again: the room check, 200 tall / 100 wide rays against map and
  blocks, teleports out of walls, then x2 a frame later) and scaleInvariance2
  (x3 / x0.5, x0.5 damage taken, damage x6 / / 6, 300 / 120). isDown resets
  when down is released. Both techs' effect / remove rebuilt with their body
  scaling and skins (the C kept only the damage bookkeeping, and its tests
  expected scale 1 where n-gon ends at 0.5 through scaleInvariance2).
Tests [404] 4 checks; [100]'s three scale checks follow n-gon.

## Turn 288: eigenstate (m.eigen) and m.death

- m.skin.eigenstate / m.eigen (player.js:2024): the eigen block (Bodies.polygon
  0 sides r 30 = a 25-sided circle; friction 0.9 / 1 / 0.001, restitution 0.4,
  invulnerable; mass from its area, inertia by the C's convention); two states
  with saved health / energy; reset (hold the block unless wormhole / pilot
  wave, collisions off, definePlayerMass); swap (save, step to the next live
  state, translate to the block - 30, take its velocity, load health / energy,
  +10 immunity, remove the block only if position.x is truthy, rebuild it held
  or with the old velocity; the second state++ when a state is dead and a held
  new block keeping its collisions are n-gon's); the count (+2 to 61 within
  900, else -1); isNormalMode's 360 waves from the block and you every 60
  cycles; damageAdjustments x4 (already read m.eigenCount). The swap's trigger
  is a keydown listener (down x3, each within 35 cycles): the C logs key-down
  edges of up / down / left / right / field each frame.
- level.start's other-state health check and the new level's m.eigen.reset(false).
- m.death (player.js:461; the C only cleared m.alive): eigenstate's first death
  swaps and ejects the tech; tech.isImmortal (setMaxHealth, health 1, unflip,
  clearNow, switchWorlds, immortality off after 6 s); the game over (alive
  false, paused, health 0, ephemera cleared). Display / storage / splash and
  storeTech (entanglement) are not gameplay.
- The headless suite now clears simulation.paused at each section header: a
  death pauses, as n-gon's game over does, which leaked into later sections.
- Not ported: the throw code's m.eigen branches (entanglement's homing, the
  tokamak swap, player.js:3935-4050).
Tests [405] 5 checks; eigenstate documented in the leak test (its remove keeps
the block held, as n-gon).

## Turn 289: entanglement, the tokamak eigen case, the plasma torch rebuilt

- tech.isEntanglement (player.js:3935): a charged throw of the eigen block homes
  for 300 cycles on the mob nearest where it will be in 50 frames (map ray,
  not bad / invulnerable), THRUST 0.005 + 0.0006 speed, gravity cancelled,
  velocity x(0.94 - 0.002 speed); n-gon's unthrottled waves are kept (6
  isoWave360Solo a frame within 500; on contact or the target's death a 5-cycle
  burst of 8 a call, 6 calls) and its missing returns (endCheck,
  removeEphemera).
- The tokamak eigenstate swap (player.js:4050) is UNREACHABLE in n-gon (inside
  the !isInvulnerable branch; the eigen block is invulnerable): ported 1:1 as
  dead code, marked.
- The plasma torch (player.js:5619): its three holds rebuilt. The C's was an
  invented damage cone (n-gon: b.plasma()), lacked lookForBlock / throwBlock /
  pickUp, had no extruder hold (b_extruder was never called), and reordered
  the plasma ball's branch. Now n-gon's plasma ball hold (charge, the
  slow-fall, fire on release), the extruder hold (isExtruderOn,
  wasExtruderOn / canExtruderFire) and the plain hold (b.plasma).
Tests [406] 5 checks.

## Turn 290: the last gameplay tech hooks (level.start, brainstorm, vanishing duplicates)

- level.start (level.js:365-382): isAusterity (no guns: damage x1.4), isAmalgam
  (remove the last gun for 3 random bots), zeitgeist (eject the tech picked in
  the pause menu: tech.zeitgeistRemoveName holds its index + 1, set by
  tech_setZeitgeistRemove for the menu's <select>). Not ported: the digital pet
  (its tamagotchi ephemera).
- tech.isBrainstorm (powerup.js:1595): the open tech draft is re-dealt every
  brainStormDelay ms, -0.25 energy each, up to 20, until the choice closes or
  energy is short; requestAnimationFrame there, powerups_frame(timestampMs)
  here (the platform loop calls it every frame, paused or not).
- setPowerUpMode's do(): dupExplode each frame when power-ups are drawn as
  duplicates (duplicationChance > 0, isAnthropicTech, isGUT) and
  isPowerUpsVanish; n-gon removes one a frame (the C kept going). The
  electricity's Math.random draws (display) are not consumed: for the random
  audit. isPowerUpsVanish's 3-sided duplicates are display (the C's power-ups
  are circles).
- Left as non-gameplay: isDamageCooldownTime (a leg colour), isExitPrompt (a
  UI prompt), isRerollDamage (a testing-mode cheat key).
Tests [407] 5 checks.

## Turn 291: the generator's dropped gameplay statements, batch 1

- The fifth "unused" setting was a tool artefact: n-gon's tech.tech (the tech
  list, techList in the C). tools/measure_port.py excludes it; 4 hooks remain,
  all non-gameplay.
- tools/stub_gaps.py lists, for every "not translated" stub, n-gon's gameplay
  statements with no evidence in the C: 179 of 249 partial stubs, 396
  statements. The worst: about twenty damage upgrades never multiplied
  m.damageDone (the base of every damage calculation), so they added no damage;
  bot upgrades did not spawn their bot; fire-rate / energy / health changes did
  not recompute (setFireCD, setMaxEnergy, setMaxHealth); research costs and
  refunds were skipped.
- tools/port_stub_gaps.py ports the repeated patterns (damage x / / this.damage
  with each tech's own damage value, setFireCD, setMaxEnergy, setFieldRegen,
  setMaxHealth, research changeRerolls / expend, the nine bots with n-gon's
  default position drawn x then y, convertBotsTo, set(Bot)TechFrequency) in
  three shapes (top-level, `if (cond) stmt`, an all-missing `if (cond) {}`):
  54 stubs, 77 statements. Every n-gon effect / remove that changes
  m.damageDone now does in the C (mass-energy equivalence's is commented out in
  n-gon).
- By hand: ergodicity (x1.7, and the heals growing back on remove), conchoidal
  (divide before the reset), Occam's razor (stores its damage for the remove;
  the removal loop's fractional bound, 3 of 5 not 2; its random-comparator
  sort can't be reproduced exactly: for the random audit).
- Left: 128 stubs need hand porting (the gun-upgrade family, cache, aperture,
  open-source, ersatz, dark matter, inductive charging, decoherence, ...).
Tests [408] 4 checks.

## Turn 292: the gun upgrades' dropped statements (batch 2)

Rebuilt 1:1 (43 effect / remove functions): rivet gun, pneumatic actuator,
rotary cannon, autocannon, super ball, isotropic, pressure vessel, output
coupler (their gun's chooseFireMethod, after the flag, under n-gon's guards;
super ball's remove clears the flag before testing it, so never refreshes:
kept), needle gun (nail ammo and pack / 3, x3 back), ice crystal nucleation
(infinite nail ammo, recordedAmmo restored, Infinity -> 0), frequency
(infinite wave ammo, savedAmmo restored), phonon (wave pack / 6, ammo or
savedAmmo ceil / 6), launch system / missile guidance / precision bombing
(ammo and pack x 1.3 / 1.5 / 1.4, ceil), standardization (drone pack x2),
rebar / maul (harpoon ammo -30 clamped, +30 back), smelting (removeAmmo =
(isRailGun ? 5 : 1)(2 + 2 count), stored for the remove), exponential growth
(research cost 2 / refund), neutronium (setMovement), additive manufacturing
(drop the target). Gun gains recordedAmmo / savedAmmo / hasSavedAmmo. The foam
gun's initial do is foam_doStream (empty, as chooseFireMethod leaves it).
Six removes are documented in the leak test as n-gon's own asymmetries (super
ball, frequency, precision bombing's ceil round trip, rebar / maul / smelting's
clamp). Tests [409] 5 checks.

## Turn 293: the other upgrades' dropped statements (batch 3)

Ported (with n-gon's guards): cache (powerUps.ammo.effect(), via
powerups_ammoEffect), reaction inhibitor (setMobSpawnHealth; n-gon's clamp loop
tests mob.health, the array, so it is a no-op), open-source / technical
intelligence (bot / gun tech frequency x3 / x2 and back), dark matter
(spawn.darkMatter at the player), Majorana fermion (its ephemera removed by
name), Maxwell's demon / replication / dark patterns (the junk-tech pool:
dark patterns' effect also lacked its 0.15), inductive charging
(m_regenEnergy's crouch variant while isCrouchRegen), adiabatic healing (heals
resized on remove), decoherence (unbanish under isBanish: the C cleared the
flag first), the setPowerUpMode calls, null hypothesis / arms trade /
externality / ectomy (the delayed spawns, frequency 0), UAV, pair production,
plasma-bot, plasma jet, Lorentz transformation, holographic principle /
invariant / affine connection (refunds; invariant's wakeCheck), spinor (the
default look back), extruder / plasma ball (the field re-set).
CAUGHT AND FIXED within the turn: the analyser lists statements without their
enclosing block, and my first port dropped seven guards (arms trade spawned 2
guns on EVERY tech reset, since resetAllTech calls every remove; vacuum
fluctuation refunded 2 research each reset; ...). The eight removes are now
rebuilt whole from n-gon's text. A zero-padded index (techList[097]) was
caught by the compiler; no other padded index exists.
Not ported: archetype / aberration (tech history), chitin / mycelium / fiber
optics / world line (tech.wire), the junk / display ones (encryption,
pop-ups, blur, hue-rotate, brightness, not a bug, planetesimals, tamagotchi,
cosmogonic myth, aperture's HUD, palantír / motion sickness cameras), optical
amplifier / strange loop / assimilation / ersatz / Lie group (next).
The leak tests now clear queued spawns and research after they run. Tests
[410] 5 checks; pair production and plasma-bot documented as n-gon's leaks.

## Turn 294: the last five upgrades; tech.mergedList and the merged Casimir

- assimilation: n-gon converts every bot to ONE random type (same total, old
  bots ended). The generator flattened its array of seven closures into code
  that ran all seven: each pick-up added one of every bot count. Rebuilt.
- ersatz: all guns lost (inventory, have, ammo but Infinity, active gun none),
  every bot duplicated (b.<x>Bot() count times, then count x2); the C only
  doubled the counters.
- optical amplifier: a frame later, up to 3 random allowed laser techs from
  n-gon's 16 names; none -> eject itself once unpaused and alive. The C set
  isStuckOn at once (n-gon: only when something was given).
- strange loop's remove: a frame later a random isRemoveBenefit tech you do not
  hold (TechDef.isRemoveBenefit, 7 techs, set by name).
- Lie group / tech.mergedList: tech_mergedList[4] (the generated double stays
  unused); a merged type spawns as a Casimir (directSpawn); the Casimir's size
  is 13 + 6 x merged (the C: 14) and its colour #ff0 (the C: #fca); picking it
  up replays each merged effect, one every 10 cycles on (m.cycle + cycleStart)
  as n-gon, via powerups_effectOnly (the effect switch split out of
  pickup_effect).
- The first leak test's "assimilation" entry is pruned (it now converts none
  where there are none, as n-gon).
Tests [411] 7 checks.

## Turn 295: the 86 allowed() the generator left as `return true;`

All 86 "not translated" allowed() returned true, so every one of those techs
was always eligible: the skin techs (tungsten carbide, nitinol, scale
invariance, Higgs, Verlet, Hilbert space, mass-energy, depolarization,
eigenstate, CPT, Sleipnir, diegesis, pareidolia, 🐱...) could be offered over
another skin (!m.isAltSkin), bijection with no scale, the research-cost techs
with no research, generalist / cargo / ice crystal nucleation without their
guns. tools/port_allowed.py translated 73 (this.count, b.inventory.length,
b.guns.length, powerUps.research.count, player.scale, haveGunCheck's default
needActive = true, b.* / tech.* method calls to b_ / tech_); 13 by hand:
build.isExperimentSelection is false (no experiment mode), localSettings at
their defaults (isHideHUD, isJunkExperiment false), archetype / aberration
false (no tech history), the three wormhole techs' cost.
Tests [412] 5 checks.

## Turn 296: the random sorts and seeded shuffles, all sites

n-gon has 14 random-order sites. Plain Math.random draw order does not matter
(independent uniforms); these do: `arr.sort(() => Math.random() - 0.5)` (V8's
TimSort: level_v8SortRandom, verified against Node in turn 238) and the seeded
generator (seededShuffle / Math.seededRandom). Status:
- already right: the level list (seededShuffle + flip), level.constraint,
  the draft's seeded picks, level.js's xPos / rooms (x2) / columns, finalBoss's
  me.mode (its own V8 sort).
- FIXED, Fisher-Yates -> V8 sort: subway's stationList, testChamber's
  powerUpPos (an index permutation: the comparator ignores values), Pareto
  efficiency's options, Occam's razor's pool.
- FIXED, spawn.setMobTypeSpawnOrder (spawn.js:58): the C sampled WITH
  replacement from the unseeded generator (a run could repeat a mob type; seeded
  runs did not get n-gon's types), had only the easier branch, and never
  shuffled the boss tiers (its note said "never shuffled"). Now n-gon's:
  seededShuffle each tier and boss tier IN PLACE (the order carries into the
  next run, so one seed twice in a session differs, as n-gon), the first
  3/4/4/2 after a starter, or 3/3/4/4 above difficulty mode 3, tier 4's boss
  tier unshuffled in the easier branch.
- skipped: true colors (a junk tech's display colours).
Tests: [413] 3 checks; [343] compares the boss tiers as sets; the trial test
finds any live boss and kills every mob (n-gon hooks the door onto
mob[mob.length - 1] after randomLevelBoss, which can be a minion).

## Turn 297: the undefined vs 0 / false sweep

n-gon's explicit tests (=== / !== undefined, typeof, ??, == null: 72, 54 outside
UI), the C's "0 means the default" parameters (150), and n-gon's numeric
`x || default` (none in gameplay):
- FIXED: the mine refund (simulation.js:1188) counts a mine unless it is an
  armed sentry (`shots !== undefined`); the C tested the bots' fire counter,
  always 0 on a mine, so it counted armed sentries too: Bullet.hasSentryShots.
- FIXED: a spore's lockedOn starts NOT YET LOOKED (-2: n-gon creates it
  undefined, and `=== null` is false until its first search; the worm already
  did this), and spore_do lacked the isSporeFollow branch altogether (follow
  the player past 100, else gravity).
- Checked, equivalent: tech.proportionality (resetAllTech sets 1; never 0 or
  null in play), marginal utility's gun (-1 = undefined, kept across picks),
  the activeGun / index / target null checks (-1 or VC_NONE sentinels),
  savedAmmo (hasSavedAmmo, turn 292), junkChance, the scale skins' ?? fallbacks
  (turn 287). Of the 150 C default-on-0 parameters only spawn.blockMob has
  n-gon callers passing 0 (blockBoss, panpsychism): both use
  spawn_blockMobHost, which takes 0 as given.
- Rendering only: level.clock's isNotCloaked == null (its line-of-sight
  lighting) and finalGearRot.
- Not exhaustive: unset properties used in arithmetic or comparisons (NaN /
  false in JS, 0 in the C) were not swept generally.
Tests [414] 1 check.

## Turn 298: the trial test's flake, a repeatable suite, the sentry-mine test

- The trial test failed now and then since turn 296: its boss comes from the
  shuffled boss tiers. NGON_TRIALDIAG=1 runs the trial once per boss (via the
  test-only spawn_forceLevelBoss): 4 of 51 fail, centipedeBoss, larvaBoss,
  roundwormBoss and roundwormBoss4, and the C matches n-gon for all four:
  roundwormBoss's death sets its segments' onDeath to () => {} before killing
  them, and softBody does the same to the last cells, wiping the hook that
  level.trial puts on mob[mob.length - 1] (the last segment / cell). In n-gon
  too, the trial door never opens and its 2 techs never drop with these
  bosses. The test now forces snakeBoss, plus a check that roundwormBoss keeps
  the door closed.
- The suite's other variation: level.c seeds from the wall clock when no
  initial seed is set (n-gon's Date.now at page load). The suite now sets a
  fixed initial seed first; two runs differ only in the one line that prints
  the real clock on purpose.
- Test [415]: clearMap refunds an unarmed mine but not an armed sentry at 0
  shots. 3894 checks.

## Turn 299: community maps; level.intervals; subway measured

- Two of n-gon's 44 community levels had no C builder: underpass and intervals
  (every playable / community / training level else is registered). The C also
  had no community-maps setting: simulation.isCommunityMaps (localSettings
  default false) now adds level.communityLevels to the pool before the seeded
  shuffle and turns mirroring off; training pushes "diamagnetism" AFTER copying
  its list, so it appears from the next training run (and once more each).
- level.intervals (level.js:41422) ported: 61 map rects, 15 randomMob (capped by
  spawnChance's 5 ln(levelsCleared + 1)), the level boss, the door, and three
  in-world ear-training quizzes (note names / 12-TET / 41-TET, 20 questions,
  all right or restart; answer = release the field with the cursor on an
  option; n-gon's own Fisher-Yates). Kept: onClick's buttons sit 50 above the
  drawn ones; the exit door is open until all three pass, then closes, with 3
  delayed techs. Sound: level_playNote (a platform hook; level_audioAvailable
  false headless, as n-gon without audio).
- NOT YET: underpass (1695 logic lines), subway's stations (n-gon 144
  randomMob, the C 72; portals 11, boosts 11, doorMaps 8, movers 6, the
  centipede / caterpillar / larva bosses: 0 in the C). tools/level_calls.py
  compares a level's spawn./level./powerUps. calls (the C's map_rect is not
  matched to spawn.mapRect).
Tests [416] 4, [417] 2. 3900 checks.

## Turn 300: the subway runtime; level.doorMap; buttons see the whole player

- level.subway's runtime (level.js:4173-5412) was largely missing (its own note:
  "level.custom ... not yet ported"): the player never moved between stations.
  Now 1:1: the setup (spawn at +-450, -300 not 0, -50; zoom 1400 not 2000; the
  exit at 0, -9000; gates opened -1 not 0; the station list keeps the LAST two
  of the V8-sorted 1..9, the C kept the first two), level.custom (past
  0.55 x 9000 from the current station: the next is built), infrastructure()
  (the pickList's two new mob types, the map and the station's level fields
  cleared, power-ups 3000+ away and mobs 2000+ away removed, the station
  rebuilt, the other train repositioned with its stops and debris, the station
  marked cleared; the first call uses isInProgress false), checkGate (the
  button is queried only while up, so it stays down; opening advances the
  phase; a full lap opens the exit), station 0 (the exit when open, the map
  gates, the 10 starting power-ups).
- level.doorMap: n-gon's is a MAP piece moved only when its owner calls
  openClose, closing only while no player, under 2 blocks and no mob touch it.
  The C's stand-in made a level_door (a body run every frame); only the subway
  uses doorMap, so it is replaced.
- level.button: Query.region([player], this) tests the player's compound
  bounds; the C tested a 30 x 30 square round its centre, so a player STANDING
  on a floor button never pressed it. Fixed for every level.
- STILL: stations 1-9 are the generator's flattened output (both random mob
  branches spawned, no "cleared" guard, no soft boss, no portals / boosts /
  movers / drips, no station customs): next.
Tests [418] 3; two old tests updated (the doorMap stand-in; zoom 2000). 3903.

## Turn 301: the subway's stations 1-9, generated 1:1

tools/gen_subway.py translates n-gon's station text (level.js:4330-5330): the
geometry, the mob branches (`if (Math.random() < 0.5) {...} else {...}`), the
`!stationsCleared` guard, the softBoss / mobPlacement choice arrays (a switch on
floor(n random) at the pick), the tier loops (tier, sword mobs'
damageReduction, bosses' accelMag), and the devices in order (portals, map
doors, boosts with their angles, the slime hazard, drips, movers, elevators,
the rotation of the last map piece, the zoom). The C's stations were the old
generator's flattened output: BOTH mob branches spawned (18 for 9), no cleared
guard (a revisit refilled the station), no soft boss, no tiers, no devices.
By hand: station 2's doors on simulation.cycle % 240, station 3's slime
rising / falling (level_hazard_level at 1.5, reversing at the top / bottom),
station 4's portal 1 with query(true) (isRemoveBlocks: portal_do now removes a
non-invulnerable block on first touch, via the field's b3), station 9's
elevators' moveOnTouch (n-gon's switch back up is commented out: they only go
down). Kept: station 8's first myriapods point is { x: -650 } with no x +.
Portals, boosts, drips, movers and the hazard run as level fields (n-gon
queries them from stationCustom / TopLayer each frame).
Tests [419] 5 checks; spawn_randomMobCalls counts randomMob for the tests.
3908 checks.

## Turn 302: level.underpass, the skeleton

underpass (level.js:27595-30124) is a custom boss fight: ~2000 of its lines are
its own mobs (restoreBoss ~1200, laserEM x3, sniper x2, wire x5, plus their
bullets; restoreBoss is also put on spawn for a later map). Ported now, 1:1: the
map (78 rects, 4 vertices), the door (open once the key is set), the elevator,
the slime pit, the boost, the swinging "dong" (a TRUE 5-part compound via
body_add_mcompound with the parts in body[], pinned at -3825, -975 with
stiffness 0.2, damping 0.1; Matter's default filter, map included, for its
first second, then cat.body without the map; the parent's restitution 0, the
base part's 1.05 being per part), its damage (player 0.05 x
dmgToPlayerByLevelsCleared with collision immunity; the first mob it touches 1,
bypassing shields), the updraft column (blocks, bullets, power-ups, mobs, the
player; the dong's parts get n-gon's force but Matter integrates the parent, so
the C skips the dong), the sticky key (mob.length <= 5) moving the exit to
2775, -650, and customTopLayer's gameplay (the dong's half-gravity flip at
x -3825 and its -0.5 spin, the door).
NOT registered yet: without its mobs the key is set at once (an open exit),
so a community run must not draw it. Next: the mobs.
Found on the way: body_add_compound makes a convex HULL of the parts (one
polygon); the true compound is body_add_mcompound. It has no other callers.
Tests [420] 5 checks. 3913.

## Turn 303: underpass's mobs, part 1 (wire, sniper, laserEM); seePlayerFreq 0

- wire (level.js:28145): a 2-unit invisible circle mob (map-only collisions, no
  power-up, a bad target, unblockable) held at a random offset (pinOffset) from
  mob[0], the boss, until the boss drops below y -1600; then it falls (g 0.0003).
- sniper (28598): 8 sides, density 0.01, seePlayerCheck / attraction /
  repulsion / search, regen 0.0005, an exploding sniperBullet every 30 cycles
  while it remembers the player (recall -10, velocity + fireDir x (10 + 8
  accelScale)); its search target a random map piece's centre.
- laserEM (28692): the same body; while it remembers the player, a laser
  sword of 500 x random toward it, tested against the map and the player only
  (no blocks), recall -3 a frame, swordDamage 0.025 x dmgToPlayerByLevelsCleared
  with collision immunity (immuneCycle < cycle, strict).
- Spawned in n-gon's order: laserEM / sniper x5 at x + floor(rnd 200) -
  floor(rnd 200), then 5 wires. restoreBoss (mob[0] in n-gon) is part 2, with
  underpass's own projectiles (ball, normalBullet, foamBullet, orbital,
  missile, railBullet, grenade), which only it fires.
- FOUND: both mobs set seePlayerFreq = 0. n-gon's !(cycle % 0) is !NaN, true:
  they check every frame. C's integer % 0 TRAPPED (SIGFPE): the game would
  have crashed. mob_everyFreq at all 8 sites (mutant BN1: exit -8).
Tests [421] 4 checks. 3917.

## Turn 304: underpass's restoreBoss, part 1 (the mirror of the player's field)

restoreBoss (level.js:28860-30069) mirrors the player's loadout. Ported, 1:1:
the constructor (8 sides, accelMag 0.0006, density m.maxHealth / (difficulty < 5
? 0.5 : difficulty / difficultyMode), seePlayerFreq 0, swordDamage, repulsion
500000, no power-up; its octagon "rotated by PI" is unchanged), spawned first so
it is mob[0] (the wires follow it), and do() whole: the block mask off inside
x -11500..10510; recall dropped when the map blocks the sight line; the field
reactions (field emitter / standing wave: pushM, with deflectDmg's halving and
damage; perfect diamagnetism: the player's and bullets' speed capped toward it;
plasma torch: the laser sword; wormhole: teleportAway every 17 cycles, away, or
toward when unseen; negative mass: damageReduction 0.5, accelMag 0.0012, a dive
attack at a random interval; time dilation: timeAttack, a 45-cycle
timePlayerSkip on the next frame; cloaking: locatePlayer); the standard
behaviours, the speed cap at 10, the wall / block and two bullet dodges (rays
from mob[0]), regen, energy. Kept: do() sets damageReduction 0 while the PLAYER
is immune, then overwrites it from its own immuneCycle in the same frame, so
the 0 never counts.
NOT YET (part 2): harmonic3Phase, pilotWave, gun() with the 7 projectiles,
laserMine / seeker / drop, onHit, the orbitals for the player's bots. Underpass
stays unregistered until then.
Tests [422] 5 checks; [421] updated (11 mobs; the sniper search skips the boss).
3922.

## Turn 305: restoreBoss, part 2 (gun, the projectiles, its mobs, orbitals)

gun() (level.js:29774) mirrors the player's gun (b.activeGun), 10 of its 12
branches ported 1:1: nail gun (a normalBullet every 20 cycles, aimed ahead of
the player, at 0.009 x its mass), shotgun (12 every 90; n-gon's `if`, not
`else if`, after the nail gun), super balls (3 balls, spread 0.13, speed 33),
missiles / grenades / spores (drop) every 30, foam every cycle, mines
(laserMine) every 100, each at velocity + fireDir x (10 + 8 accelScale +
rnd 20 - rnd 20); drones (bullets within 500 pushed away by 1500 m g /
(0.05 d)); harpoon (c += 0.02 a frame, a railBullet once c > 1: the 51st call,
since 50 x 0.02 is 1.0000000000000004 in IEEE doubles).
The projectiles: ball (bounces, g 0.0012), normalBullet and railBullet (their
collision outline reshaped once: vertex 1 at 10 x radius away from the boss;
vertices 2, 4, 0 at 300 / 400 / 400 toward the player; walls slow them 0.69,
the 0.013 contact damage), foamBullet (grows to 50, shrinks in walls, sticks to
and drags the player, 0.00003 a frame), missile (history homing, explodes on
hit), grenade (explodes on hit; a 0.015 pulse on death within min(550, 250 +
3 difficulty)); the boss's lasers (7000 ray: map, blocks, player; 0.0011 a call
without setting immunity); laserMine (9 laser calls a frame: n-gon calls all
three per vertex; and it assigns the BOSS's onHit = death, so the boss dies on
its next hit after firing one); drop (sticks to the player; 5 seekers on
death); seeker (explodes x20 on hit); orbital (one per player bot round the
boss, the 0.013 contact).
NOT YET (part 3): the wave branch (doLongitudinal), the laser branch (pulse),
railGun()'s charge, harmonic3Phase, pilotWave. Underpass stays unregistered:
with the wave gun, laser, standing wave or pilot wave the boss would skip that
attack.
Tests [423] 7 checks. 3929.

## Turn 306: restoreBoss, part 3; underpass registered; two crash classes fixed

- The wave branch (doLongitudinal, level.js:29535): a wave every frame (static
  pool, n-gon's splice order kept); each frame a 50-wide Query.ray rectangle on
  each wave's chord: the player (one hit, parts included) is jostled, slowed
  0.95 and hurt 0.0005 x dmgToPlayerByLevelsCleared; up to 30 blocks jostled
  (isPhononBlock: targetedBlock at 50 - min(25, 3 mass), range 1600, and
  torque); radius += 1.8 waveBeamSpeed until end = 1100 bulletsLastLonger
  0.93^waveReflections, then removed (reflection 0).
- The laser branch: c += 0.01 (energy -0.01; n-gon's `energy < 1 || > 0.5` is
  always true), pulse(c x 100) once c > 1: the 101st call (100 x 0.01 is
  1.0000000000000007). pulse: a 5000 ray to the player against blocks, the
  player, the map; three b.explosions of 5.5 x charge at the hit.
- harmonic3Phase (pushM and bullets pushed, -0.0012 energy each, harmonics 2's
  three ranges) and pilotWave (the curl field on the player: velocity x 0.94 +
  curl x 0.06 - 5 along the sight line, anti-gravity 0.8 g). railGun() and the
  pulse's charge > 50 block are drawing only.
- underpass is REGISTERED. level.dungeon (unlisted in n-gon) has its own,
  DIFFERENT copies of laserEM / restoreBoss (77 / 263 lines differ) and the C's
  dungeon spawns none of them: an open gap, recorded.
- CRASH CLASS 1, % 0: mob_search's `cycle % (seePlayerFreq * 15)` and 29
  `% self->seePlayerFreq` in spawn.c's templates trapped for a frequency of 0
  (JS: !NaN, every frame): mob_everyFreq / js_every everywhere. Found with
  -fsanitize=integer-divide-by-zero. (153 variable-modulo sites exist; the
  rest divide by vertex counts or constants; lookFrequency's 15 to audit.)
- CRASH CLASS 2, a stack overrun: mobs hold up to MAX_MOB_VERTS 40 vertices but
  a Poly held MAX_POLY_VERTS 32, so mob_world_poly overran the stack for any
  33-40-sided mob (the ball's 70 and the drop's 90 sides cap at 40). Poly now
  holds 40. (The 70 / 90-gons capped at 40 is an older approximation.)
- Test [425] soaks underpass: 1440 real frames (simulation_normalLoop), every
  gun mirrored, 6 fields, no trap and no NaN / Infinity.
Tests [424] 5, [425] 1. 3935.

## Turn 307: the dojo's level.custom (level.js:35381-35830)

- level.custom, 1:1: rightSchwoof.isUp = false then (while rightSchwoofLive)
  its query, so a press after an up frame toggles rightSchwoofState (n-gon's
  buttonWasDown is set by isUp; once the boss dies the query stops and one stale
  toggle can fire, kept); pathPoints[0] = the player; slime.levelRise(0.2); the
  zigzag's query (no spin, a spring of -(y - 812) x 0.002); the three
  vanishes; the rotor at +-PI/45 by whether the player is above it, unless
  rightSchwoofState; the four smoofes (the obstruction blocks) lift a player
  touching them by 0.015.
- The dojo's OWN vanish ("normal vanishes don't work well on my map"): a
  static map-category, non-stick block; touched, it shrinks 3 a frame (width
  and height together, re-centred as Body.setVertices); at width 0 it is
  restored but collides with nothing (mask undefined) for 100 cycles, then
  returns unless the player is inside (hiddenCycle 50). The C used level.vanish.
- Setup fixes: 4 randomSmallMob (the C: 1), the 2 grenadiers (the C: none),
  slime.maxHeight 600, leftRotor.frictionAir 0.01, the zigzag's options
  (cat.body with the map in its mask, restitution 1, no friction, not holdable,
  non-stick) and its starting push of 0.1. (level_hazard / elevator / rotor
  already take 0 as n-gon's defaults.)
- The whole suite (3942) runs clean under
  -fsanitize=integer-divide-by-zero,float-divide-by-zero.
Tests [426] 7 checks (one a 600-frame soak); mutant BO1 caught.

## Turn 308: n-gon's live descriptions (templates, descriptionFunction()s, guns)

- tools/gen_tech_desc.py -> src/tech_desc_gen.c (included at the end of tech.c
  with tech_desc_rt.c): the 142 template descriptions (their only ${} is
  powerUps.orb.X(n), drawn as icons in n-gon: kept as {orb:kind:n} markers for
  the renderer) and 122 single-return descriptionFunction()s (110 techs, all
  12 guns) as C functions over the live state: literal text as the browser
  renders it, `this.count` and the tech's numeric properties, tech / m / b /
  simulation / level fields, string ternaries, harpoonName() and the spore /
  mine nameString().
- JS number formatting: String(x) is the shortest round-trip form;
  x.toFixed(n) rounds a tie to the LARGER candidate from the exact decimal
  expansion (2.5 -> "3", 0.125 -> "0.13"; printf rounds to even) and writes
  "-" for any x < 0 ("-0"); `A * B.toFixed(n)` binds toFixed to B alone (a
  string coerced back: 0.5 x "27" = 13.5).
- VERIFIED IN NODE: tools/check_tech_desc.js evaluates n-gon's own templates
  against the C's dumped state (NGON_TD_DUMP, three states: defaults, all on x
  1.5, random): 366 of 366 identical. js_toFixedStr against Node's toFixed on
  1915 values x 0..4 digits: identical.
- The choice cards use them: tech_description() for techs, gun_description()
  for guns (the C showed a gun's name only).
- LEFT: 69 descriptions by hand (multi-statement functions, methods such as
  m.couplingDescription, powerUps.boost, isSel's <select> menus: UI).
Tests [427] 4 checks. 3946.

## Turn 309: the live descriptions, round two (Node-verified 498 / 498)

- The translator now maps m.defense(), b.totalBots(), tech.duplicationChance(),
  tech.haveGunCheck(...), bullet / powerUp .length, powerUps.research.count,
  powerUps.boost.damage / duration, player.speed (|velocity|), a ** b, orbs
  whose count is an expression, this.removeAmmo(), Math.initialSeed, and
  tech.wire ? A : B as B (no wire system: n-gon's tech.wire is undefined); it
  ports m.couplingDescription(n) and powerUps.Casimir.descriptionFunction().
- Multi-statement bodies: string variables (let text = `...`; text += ...;
  return text), numeric constants and reassignments, if / else blocks,
  conditional strings, `...` + name returns, ternaries and + chains whose parts
  are templates / strings / orbs, multi-line templates.
- Side effects n-gon performs when it BUILDS a card are kept:
  remineralization / demineralization decay tech.mineralDamage and
  mineralDamageReduction (each in turn, so the second sees the first's), and by
  hand: marginal utility re-picks its gun while count === 0 (the effect uses
  that gun), mobs! picks its mob type (shared with the effect).
- Two generator bugs found by the Node check and fixed: the tech literal's
  count: 0 had overwritten this.count (also frequency / maxCount); and the HTML
  conversion: a browser collapses RAW whitespace, newlines included, to one
  space (only <br> breaks a line) and hides spaces at a break; an expression
  inside a stripped tag is dropped with it (the whole template is converted with
  sentinels). Both the generator and the checker now render that way.
- Coverage: 142 templates + 166 generated + 2 hand = 310 live descriptions;
  the Node check (three states, bodies run in order on one mutable state, n-gon's
  own couplingDescription / Casimir code) matches 498 of 498 exactly.
- LEFT: 5 with <select> menus (UI: with the pause menu), 4 animated JUNK cards
  (random re-rolls its damage while the choice is open: gameplay, with the frame
  hook), NFT (localSettings.personalSeeds), and by hand: ternary (23), heuristics (56), mechatronics (57), proportional (59), perimeter defense (94), ergodicity (150), adiabatic healing (152), dividend (160), quintessence (198), Lie group (203), Occams razor (230), capacitor bank (350), smelting (360).
Tests [428] 4 checks. 3950.

## Turn 310: the last hand-ported descriptions; "random"'s re-roll loops

- By hand in td_hand (tech.c), each replayed against n-gon's own body in Node:
  ternary (activeGun's ammo % 3, Infinity % 3 being NaN), heuristics /
  mechatronics (the product of the rolls so far: the C keeps the product, the
  same number), proportional (its slider is UI), perimeter defense, ergodicity /
  adiabatic healing (healGiveMaxEnergy, tech.Casimir), dividend (finite ammo
  ratios only), quintessence (researchUsed held, else research.count; > 15 as
  "N {orb}"), Lie group (the merged list's orbs), Occam's razor (its live
  this.damage once held), capacitor bank (every ternary renders the same
  word: a constant), smelting (removeAmmo, harpoonName).
- "random": each card build starts ANOTHER 333 ms setTimeout loop that, while
  choosing (and alive), rolls this.damage = 1 + floor(27 rnd) x 0.01 and the
  card's text; the effect multiplies by the last roll (0 if none has fired:
  damage x 0, and the remove divides by it; documented in the leak test). Its
  first card reads this.text before any roll: "undefined". Real time comes from
  powerups_frame (it runs while paused for a choice, as requestAnimationFrame).
  The C had rolled in the effect (mutant BP1 caught). A renderer must build a
  card's description ONCE per card, as n-gon, not every frame: each build is
  another loop.
- Node check: 537 of 537 exact (179 descriptions x 3 states, the hand ports'
  state from the C dump).
- "boost" is gameplay too (CORRECTED within the turn: the first draft of these
  notes said otherwise): each card build adds a loop with its own count = 9999
  rnd, ticking every 100 ms while choosing (count += 4.5, spawnCount =
  floor(100 |waves|), shown 3-digit); the effect spawns this.spawnCount boosts
  (0 until a tick). The C had rolled one count in the effect.
- FOUND by boost's check: MAX_POWERUPS was 64, but n-gon's spawnDelay stops only
  at 200 power-ups (and other spawns not at all): anything past 64 on the map
  was silently dropped. Now 512.
- LEFT: the 5 with <select> menus (with the pause menu); "rule 30" / "rule 90"
  (DOM animation, no effect at all); NFT (localSettings.personalSeeds).
Tests [429] 5 checks (random and boost). 3955.

## Turn 311: every object pool against n-gon's real numbers

n-gon's arrays are unbounded; its own guards show their expected sizes:
bullet.length < 400 (foam mines), < 250 / 200 / 180 / 150; mob.length < 360
(the spawner bosses), < 300; powerUp.length < 300 / 200; body.length < 200.
- POOL_OVERFLOW_WARN now also counts every drop (poolDrops), and every pool
  that dropped SILENTLY warns too: gun waves, the boss's waves, mob
  constraints, map polygons, compound shapes, the draw list / queue,
  microtasks, timeouts (setTimeout fell through when its 128 slots were busy).
- NGON_POOL_STRESS=1 (outside the suite): all 94 registered levels with a
  heavy loadout (18 bots, the level's gun firing every frame, foam mines /
  spore growth / nail shot), plus a foam-mine run and a 300-mob + 6-mantis
  flood; samples every pool's high-water mark each frame.
- Found: bullets FULL at 192, mobs FULL at 320 (both under n-gon's own
  guards), ephemera (48) and level fields (64) overflowing in the ORDINARY
  suite (ephemera carry gameplay: spawnDelay, tech timers), the draw list full
  at 128. 183,471 items dropped in the first stress run. (Last turn's check
  missed the suite's warnings: it searched "overflow" in lower case.)
- New sizes (was -> now; stress peak): bullets 192 -> 1024 (222); mobs 320 ->
  768 (336); bodies 512 -> 1024 (374); map polygons 1280 -> 2048 (936);
  ephemera 48 -> 512 (3); draw list 128 -> 16384 (7381 alive at once: worth a
  look with the renderer); draw queue 128 -> 2048 (211 a frame); level fields
  64 -> 256 (46); timeouts 128 -> 512 (61); mob constraints 192 -> 1024 (42);
  body constraints 2048 -> 4096 (956). About 9 MB more static memory; no
  function copies a whole pool onto the stack.
- After: 0 drops in the stress run; test [430] requires 0 gameplay drops over
  the whole suite. The draw queue is render-only and frame-scoped
  (simulation_main_cycle clears it; unit tests that skip main_cycle fill it), so
  it has its own counter.
3956 checks.

## Turn 312: the pause menu's model (the key, the controls' actions)

The pause menu (index.js build.pauseGrid / generatePauseLeft / Right) is mostly a
display: the renderer's. Its gameplay, ported 1:1 for the renderer to call:
- pause_keyPressed(nowMs) (index.js:1390): only when input.isPauseKeyReady (a
  REAL-time 300 ms setTimeout, so it runs while paused) and alive (experiment
  mode is off); while choosing only the grid; paused -> unpaused; else paused.
  unPauseGrid saves localSettings details / HUD: UI. pauseGrid's
  simulation.lastLogTime only times the console's fade: display.
- tech.inputHTML (tech.js:332): tech_inputRifling (0.5..1.5) / Inverse
  (0.5..3, then setFireCD and setMaxEnergy) / Proportionality (0.5..3), each
  snapped as an <input type=range> (min + k step, clamped, Number of its text);
  tech_inputReserve / Preserve (spend one stored ammo / heal near the player);
  tech_inputFieldTheory (setField, keeping the energy); tech_inputShotgunShell /
  Prototypes (remove the current one with isLost = false, give the chosen one;
  prototypes also clears every bot-upgrade flag "to fix a bug I don't
  understand"); tech_inputNanoparticles; tech_inputZeitgeist (by name).
- A held tech card's click: powerUps.pauseEjectTech(i) (turn 285), which checks
  isPauseEjectTech itself; the card's highlight is visual.
- isLost: descriptions now read techList[i].isLost (removeTech marks it unless
  isLost = false; giveTech clears it); the Node check's random state marks 281
  lost: still 537 of 537.
Tests [431] 6 checks. 3962.

## Turn 313: localSettings, difficultyMode's string type, setDamageAndDefense, the return to the title

- difficultyMode is a STRING in n-gon after the difficulty slider (powerup.js:728:
  .value) or a load from localSettings (whose default is '2', a string; a fresh
  install keeps simulation's number 2 until then, so from the SECOND launch on
  it is a string); a constraint click (= i), training and walk set numbers.
  With a string, `=== 1` is false (spawnChance's easy-mode cap of 2 mobs,
  setDamageAndDefense's easy bonus, level.js:518 / 3678) and `x + mode`
  concatenates (buttonbutton's train: 8 + "4" = 84; the train boss's bullets:
  "104", ~10x faster). simulation.difficultyModeIsString and js_plusDifficulty
  carry it; the six sites follow n-gon.
- powerUps.difficulty.setDamageAndDefense (powerup.js:607) was NEVER run in the C
  (both multipliers stayed 1: no difficulty changed damage). Now from
  resetAllTech (every run), walk, and the difficulty controls: above 5 0.5x damage
  / 2x taken; the NUMBER 1 2x / 0.5x (the slider's "1": neither, as n-gon).
- localSettings (index.js:1924-2030): every field of n-gon's defaults but the
  nested ones (key bindings, techHistory, personalSeeds, entanglement: next),
  saved as JSON under "localSettings" (difficultyMode keeps its JSON type); the
  restore branch fills each missing field as n-gon and saves where it saves (the
  lore reset once); the defaults branch's new object has no isEmpty (undefined,
  as n-gon). isHideHUD is GAMEPLAY, not only HUD: it halves spawnChance's mob
  count, the spawners' 360 caps and spawnDelay's 200 caps (the C had it off).
- simulation.splashReturn (simulation.js:726): the next run's seed, timeouts
  cleared, onTitlePage. Death: levelsClearedLastGame saved (unless cheating),
  then 5000 ms later the world cleared and the title; the training finale's
  6000 ms timer returns to the title too.
- NOT YET: m.storeTech and the entanglement power-up; the final boss's ending
  sequence (its frame-counted loop, the 6000 ms return, difficultyCompleted).
- Two tests now clear pending timers in their setup: an earlier death's 5000 ms
  timer (as n-gon's) cleared their world mid-test.
Tests [432] 5 checks. 3967.

## Turn 314: entanglement (a run carried into the next), the lore tech, the final boss's ending

- m.storeTech (player.js:540) at death (unless cheating): localSettings.entanglement =
  { fieldIndex, gunIndexes (the inventory), techIndexes (the NAMES of held,
  refundable tech), position, levelName, isHorizontalFlipped }, saved as nested
  JSON. level.start (level.js:296) on that level spawns the entanglement
  power-up (new: PU_ENTANGLEMENT, size 40, #fff) there (x mirrored if the flip
  differs). Its effect: a draft (DRAFT_ENTANGLEMENT) of the field (if not 0 and
  not the current), the guns not held, each tech found by name (DC_INCOHERENT,
  shown and not choosable, if maxed or not allowed); an "entanglement" button
  (endDraft("entanglement", true): powerups_draftEntanglementButton) and no
  research; then the record is used up and saved (mutant BQ1 caught).
- The lore tech "undefined" (tech.js:14764) was EMPTY in the C: lore never
  counted. Now: past the 5 lore chapters, droppable non-boss mobs become
  starters with a random power-up; 1 ms later lore.techCount++, and at the goal
  frequency 0 / "null is open at level.final()", else frequency + 2 x techGoal /
  "N more required"; remove resets the count and maxCount = techGoal.
- The final boss's death (spawn.js:1271), which the C left as a stub: health < 0:
  m.death twice ("quantum Zeno") and no win; difficultyCompleted[difficultyMode]
  saved (unless cheating); the block it leaves (its outline, up 3, its spin,
  scaled 1.05 every 20 ms below mass 200); unlockExit (5500 / -5600 mirrored,
  y -330, the exit's wall removed). Lore complete: 4000 ms later the exit
  unlocked and "null" appended. Otherwise the ending loop: 1260 frames counted
  while not paused and not on the title, then 6000 ms later the run ends at the
  title; difficulty above 6 unlocks the exit instead (no ending).
Tests [433] 6 checks. 3973.

## Turn 315: experiment mode, the tech history, archetype / aberration, NFT's seeds, the key bindings

- build (index.js:728-1157): build_choosePowerUp (a gun click adds, again removes:
  its ammo emptied unless infinite, no active gun when none left; a field click
  sets it, the assembler's again cycles molecularMode 0..3; a tech click gives it
  below maxCount, else removes it unless instant); build_techSelectable
  (updateExperimentText's clickable rule: not junk unless isJunkExperiment, not
  lore, and allowed / isAllowed / held; its removeTech sits where count is 0
  and never runs); build_reset (startGame(true) paused, no guns,
  resetAllTech); build_startExperiment (the first gun active, bullets cleared;
  any non-lore tech, gun or field makes the run cheating, which wipes lore;
  with none, power-ups from tech are removed). The grid, its text and sorting
  are the renderer's; a shared build URL is the browser's. gun.count is
  write-only in n-gon (dropped). The !build.isExperimentSelection rules
  (counterfactual, undefined, random, boost) and level.js's !isExperimentRun
  now read the real flags.
- localSettings.techHistory: powerUps.choose records each chosen tech's NAME
  (unless cheating / switching worlds), the last 1000. archetype / aberration,
  disallowed and EMPTY in the C, are real: past 200 choices, the history sorted
  by frequency (ties in first-appearance order: V8's sort is stable; mutant BR1
  caught), the top 16 / 22 not held (held ones widen the window) get 4x / 0
  frequency; 4 research / 2 tech (and aberration zeroes archetype).
  tech.isArchetype is never set in n-gon (always true).
- NFT: buys Math.initialSeed into localSettings.personalSeeds, listed in its
  description. input.key: setDefault's keyboard codes, saved once setKeys sets
  localSettings.key (restored only when it has fullscreen), as data.
Tests [434] 7 checks. 3980.

## Turn 316: the null level's conversation (lore.js): the runtime, chapters 0 and 1

- lore.c REWRITTEN: the earlier file said the conversation had "no behaviour to
  reproduce"; its sentences spawn bosses, give power-ups, kill the player, take
  input choices (crouch / jump), splice new sentences in and change
  localSettings.loreCount. The runtime: chapters as spliceable arrays of
  sentences; lore.anand / miriam .text (only on the lore level: popped from
  level.levels, so level.levels[level.onLevel] is undefined) logs the line for
  the renderer's console (loreLog) and, with no speech synthesiser (a 3DS:
  lore.isSpeech false), the next sentence 2000 ms later; nextSentence only while
  alive and not cheating (past the end n-gon throws: it stops); unlockTesting
  (loreCount at least 1, saved).
- level.null (level.js:3552): levels.pop(); loreCount capped at the last
  chapter (repeated); unless cheating, lore.conversation[loreCount][0]() and
  loreCount++ (saved). Its level.custom is drawing only.
- Chapter 0 (first meeting; testing unlocked) and chapter 1 (the crouch test:
  requestAnimationFrame loops waiting for input.down, as ephemera) ported 1:1;
  their lines checked against lore.js in Node: 11 / 11 and 18 / 18, in order.
- NOT YET: chapters 2-4 (184 / 141 / 127 lines: up / down choices, spliced
  sentences, boss and mob spawns, power-ups, m.death, setInterval, isHuman):
  they are empty and level.null says so on stderr.
Tests [435] 4 checks. 3984.

## Turn 317: lore chapters 2-6 (the whole conversation), checked line by line against n-gon running in Node

- CORRECTION: lore.conversation has 7 chapters, not 5. The extraction used in
  turns 314 and 316 tracked quotes inside // comments ("don't") and lost the
  last two; read from lore.js loaded in Node: 12 19 36 35 20 48 24 sentences.
  LORE_CHAPTERS is 7; level.null's loreCount cap and the lore tech's reward
  threshold (both "5 - 1") now use it.
- tools/gen_lore.js translates n-gon's own sentence functions (lore.js loaded in
  Node): lines, delayed lines, colour resets, isHuman branches: 143 sentences.
  Its first version collapsed whitespace INSIDE strings ("get ready.  It's"):
  found by the trace check, now string-aware. 20 sentences by hand: the yes / no
  choices (the reply, then splice(sentence + 1, 1, follow-up): the follow-up
  replaces the waiting sentence; the change lasts the session), the mob waves
  (setInterval 7000 / 500 ms: a re-arming timeout), the slime and bullet clear,
  "are you a human?" (saves localSettings.isHuman), geolocation (none on a 3DS:
  "The exact coordinates are blocked."), loreCount -- / ++, the power-up gifts,
  the four boss waves (each waits for no live mob or 3600 + 900 x mob.length
  frames), the wall-in (three map rects at 1000 ms, springers at 1-4 s, the
  player centred at 1500 ms), m.death at 6000 ms unless isImmortal, and chapter 6
  (mobs.mobDeaths is never assigned in n-gon: "you killed undefined mobs",
  loreCount--, then death).
- VERIFIED: NGON_LORE_TRACE plays all 7 chapters in C; tools/check_lore.js runs
  n-gon's own conversation on a virtual clock with the same inputs: with every
  answer YES 160 / 160 lines identical, with every answer NO 169 / 169, in order.
Tests [436] 4 checks. 3988.

## Turn 318: mutation sweep of turns 300-317; the draw-effect peak explained; two bots fixed

- 22 mutants (tools/mutants_turn318.tsv; tools/mutant_fast.py builds at -O0: 18 s
  each on this one-core machine): 13 caught at once; 9 SURVIVED, each a coverage
  gap, not a port bug: the dong's damage amount, a 40-vertex mob's outline
  (turn 306's guard truncates silently), a drifting slider step (1.2), isHideHUD's
  halving, the choice's step back, the waves' live-mob wait, lore's
  lore-level-only guard, storeTech's flip, the final boss's quantum-Zeno guard.
  Test [437] closes all nine; rerun: 22 of 22 caught. (BS17 needed the line
  AFTER the follow-up: without sentence-- the splice replaces the next sentence,
  so the follow-up still plays but a line is lost.)
- The 7,381 draw effects alive at once (turn 311) are n-gon's own load, not long
  lifetimes (max 33 frames left, mean 11.7): 1,704 are b.pulse's particles
  (floor(mag x 0.0005 x min(200, charge)) per shot, up to 500, lasting
  floor(9 + 25 rnd rnd): identical to n-gon), 950 the orbital bots' per-frame
  flashes (one per overlapping mob, every frame: as n-gon), 111 hit flashes.
- FOUND while comparing: the orbital and dynamo bots called locatePlayer where
  n-gon calls q[i].foundPlayer() (which also sets seePlayerYes and alerts nearby
  mobs), and found mobs by centre distance + radius where n-gon uses
  Matter.Query.region (the mob's vertex AABB overlapping the bot's square,
  inclusive). Both fixed; the stress peak is now 6,223.
Tests [437] 10 checks. 3998.
