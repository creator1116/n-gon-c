# n-gon release vs the C port

ledger (what the C was ported from): /home/claude/n-gon-c/reference/ngon-baseline
release: /home/claude/n-gon-c/reference/ngon-latest

| kind | units | unchanged | changed | new | removed |
|---|---|---|---|---|---|
| b | 104 | 24 | 34 | 46 | 4 |
| engine | 5 | 0 | 3 | 2 | 0 |
| gun | 17 | 0 | 12 | 5 | 0 |
| index | 84 | 20 | 40 | 24 | 3 |
| level | 354 | 35 | 70 | 249 | 30 |
| localLevel | 79 | 0 | 0 | 79 | 0 |
| lore | 15 | 8 | 4 | 3 | 0 |
| m | 77 | 23 | 35 | 19 | 0 |
| matter | 49 | 0 | 0 | 49 | 0 |
| mob | 75 | 28 | 20 | 27 | 0 |
| mobs | 11 | 3 | 5 | 3 | 0 |
| powerUps | 48 | 8 | 31 | 9 | 0 |
| save | 28 | 0 | 0 | 28 | 0 |
| simulation | 48 | 28 | 15 | 5 | 1 |
| spawn | 174 | 30 | 111 | 33 | 0 |
| tech | 588 | 318 | 220 | 50 | 6 |
| techDesc | 588 | 116 | 422 | 50 | 6 |

## CHANGED since ported (1022)

### level:initialPowerUps  (8575 lines; C: levelinitialPowerUps())
```diff
@@ -1,0 +2,5 @@
+const isLorePortals = localSettings.loreCount === 6
+if (isLorePortals) {
+m.setField("portal")
+powerUps.isFieldSpawned = true
+}
@@ -5,4 +10,8 @@
-if (localSettings.loreCount === 6) {
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2170, "field", false);
-} else {
-powerUps.spawnStartingPowerUps(2095 + 20 * (Math.random() - 0.5), -2200);
+if (!isLorePortals) powerUps.spawnStartingPowerUps(2095 + 20 * (Math.random() - 0.5), -2200);
+if (!simulation.difficultyOptions.isFewerAmmoHeal) {
+powerUps.spawn(2095, -2300, "heal", false);
+powerUps.spawn(2095, -2100, "heal", false);
+if (simulation.difficultyMode <= 2) {
+powerUps.spawn(2095, -2400, "heal", false);
+powerUps.spawn(2095, -2550, "ammo", false);
+powerUps.spawn(2095, -2120, "research", false);
@@ -11,14 +20,6 @@
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2600, "ammo", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2550, "ammo", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2400, "heal", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2350, "heal", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2350, "heal", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2100, "research", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2060, "research", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2120, "research", false);
-powerUps.spawn(2095 + 20 * (Math.random() - 0.5), -2075, "research", false);
-} else if (simulation.difficultyMode > 4) {
... (8549 more)
```

### m:setField  (2742 lines; C: msetField())
```diff
@@ -6,0 +7 @@
+m.fieldUpgrades[11].clear()
@@ -17,0 +19 @@
+m.fieldUpgrades[m.fieldMode].onExit?.()
@@ -22 +24,3 @@
-simulation.inGameConsole(`<div class="circle-grid field"></div> <span class='color-var'>m</span>.setField("<strong class='color-text'>${m.fieldUpgrades[m.field
+b.setFireCD()
+b.setFireMethod()
+simulation.inGameConsole(`${powerUps.orb.field()} <span class='color-var'>m</span>.setField("<strong class='color-text'>${m.fieldUpgrades[m.fieldMode].name}</s
@@ -27 +31 @@
-if (m.fieldMode === 5) simulation.inGameConsole(`m<span class='color-symbol'>.</span>energy <span class='color-symbol'>+=</span> 0.05 &nbsp; &nbsp; <em style="
+if (m.fieldMode === 5) simulation.inGameConsole(`m<span class='color-symbol'>.</span>fieldUpgrades<span class='color-symbol'>[5].</span>isHighPower <span class
@@ -29 +33 @@
-if (m.fieldMode === 7) simulation.inGameConsole(`<strong>4.5</strong><span class='color-symbol'>→</span><strong>6x</strong> <strong class='color-cloaked'>declo
+if (m.fieldMode === 7) simulation.inGameConsole(`<strong>4</strong><span class='color-symbol'>→</span><strong>5.5x</strong> <strong class='color-cloaked' data-
@@ -31,0 +36 @@
+if (m.fieldMode === 11) simulation.inGameConsole(`portals<span class='color-symbol'>.</span>isViewOn <span class='color-symbol'>=</span> ${m.fieldUpgrades[11].
@@ -38,2 +43,4 @@
-description: `<em>initial field</em><br>use <strong class='color-f'>energy</strong> to <strong>deflect</strong> mobs and <strong>throw</strong> <strong class='
-<br><strong>6</strong> <strong class='color-f'>energy</strong> per second`,
+descriptionFunction() {
+return `<em>initial field</em><br>use <strong class='energy' data-help='energy'>energy</strong> to <strong>deflect</strong> mobs and <strong>throw</strong> <st
+<br><strong>6</strong> <strong class='energy' data-help='energy'>energy</strong> per second`
+},
@@ -65,3 +72,5 @@
-description: `<strong>3</strong> oscillating <strong>shields</strong> are permanently active
-<br><strong>+150</strong> max <strong class='color-f'>energy</strong>
-<br><strong>6</strong> <strong class='color-f'>energy</strong> per second<em style ="float: right; font-family: monospace;font-size:1rem;color:#fff;">←←↓→→↓</e
+descriptionFunction() {
+return `<strong>3</strong> oscillating <strong>shields</strong> are permanently active
... (2878 more)
```

### level:crimsonTowers  (1532 lines; C: levelcrimsonTowers())
```diff
@@ -2,9 +2,23 @@
-simulation.inGameConsole(`crimsonTowers by Richard0820. Thank you desboot for the video: <a href="https://www.youtube.com/watch?v=hkdY0mDF2SY&feature=youtu.be&
-const ace = {
-spawnOrbitals(who, radius, chance = Math.min(0.25 + simulation.difficulty * 0.005)) {
-if (Math.random() < chance) {
-const len = Math.floor(Math.min(15, 3 + Math.sqrt(simulation.difficulty)))
-const speed = (0.003 + 0.004 * Math.random() + 0.002 * Math.sqrt(simulation.difficulty)) * ((Math.random() < 0.5) ? 1 : -1)
-const offSet = 6.28 * Math.random()
-for (let i = 0; i < len; i++) ace.orbital(who, radius, i / len * 2 * Math.PI + offSet, speed)
-}
+simulation.inGameConsole(`Crimson Towers by Destiny`)
+level.setPosToSpawn(0, -50);
+level.exit.x = -10829;
+level.exit.y = -5780;
+color.map = "#666666";
+color.bullet = "white";
+spawn.mapRect(level.enter.x, level.enter.y + 20, 100, 20);
+spawn.mapRect(level.exit.x, level.exit.y + 20, 100, 20);
+spawn.mapRect(0, 0, 1, 1);
+level.defaultZoom = 1800;
+simulation.zoomTransition(level.defaultZoom);
+document.body.style.backgroundColor = "#000";
+const spiderGroup = Matter.Body.nextGroup(true);
+function createShard(x, y, angle, length = 40) {
+const verts = [
+{ x: -10, y: 0 },
+{ x: 0, y: -10 },
+{ x: 10, y: 0 },
+{ x: 0, y: length }
+];
... (1518 more)
```

### lore:unlockTesting  (1069 lines; C: loreunlockTesting())
```diff
@@ -10,1069 +9,0 @@
-anand: {
-color: "#e0c",
-voice: undefined,
-text: function (say) {
-if (level.levels[level.onLevel] === undefined) {
-simulation.inGameConsole(`input.audio(<span style="color:#888; font-size: 70%;">${(Date.now() / 1000).toFixed(0)} s</span>)<span class='color-symbol'>:</span> 
-lore.talkingColor = this.color
-if (lore.isSpeech) {
-const utterance = new SpeechSynthesisUtterance(say);
-utterance.volume = 0.8;
-const library = {
-'in': { lang: 'en-IN', names: ['Neerja', 'Prabhat', 'Google India English', 'Rishi', 'Veena'] },
-};
-const config = library['in'];
-let selectedVoice = null;
-for (let name of config.names) {
-selectedVoice = speechHandler.voices.find(v => v.name.includes(name));
-if (selectedVoice) break;
-}
-utterance.voice = selectedVoice || speechHandler.voices.find(v => v.lang.startsWith(config.lang));
-const startTime = Date.now();
-speechSynthesis.speak(utterance);
-utterance.onerror = () => {
-lore.isSpeech = false
-setTimeout(() => { lore.nextSentence(); }, 2000);
-}
-speechFrozen = setTimeout(() => {
-console.log('speech frozen')
-lore.isSpeech = false
... (1040 more)
```

### b:orbitBot  (834 lines; C: borbitBot())
```diff
@@ -11,0 +12 @@
+dmgScale: 1 / b.slowBotScale(isKeep),
@@ -38,0 +40 @@
+let q
@@ -54 +56 @@
-const dmg = 0.4 * (this.isUpgraded ? 4.5 : 1) * (tech.isCrit ? 4 : 1)
+const dmg = 0.4 * (this.isUpgraded ? 4.5 : 1) * (tech.isCrit ? 4 : 1) * this.dmgScale
@@ -92 +94 @@
-return `use compressed air to rapidly drive <strong>nails</strong><br><em>fire rate</em> <strong>increases</strong> the longer you fire<br><strong>${0.5 * this
+return `use compressed air to rapidly drive <strong>nails</strong><br><span class='color-fire-rate' data-help='fire-rate'>fire rate</span> <strong>increases</s
@@ -97,0 +100 @@
+recordedAmmoPack: 0,
@@ -102 +105,3 @@
-if (tech.nailRecoil) {
+if (tech.isNeedles) {
+this.fire = this.fireNeedles
+} else if (tech.nailRecoil) {
@@ -110,2 +114,0 @@
-} else if (tech.isNeedles) {
-this.fire = this.fireNeedles
@@ -119,0 +123,11 @@
+iceFreezeTime() {
+return 120 + tech.iceIXFreezeTime - 150
+},
+payIceEnergy(cost) {
+if (m.energy < cost) {
+m.fireCDcycle = m.cycle + 60;
+return false
+}
+m.energy -= cost
... (941 more)
```

### simulation:testingOutput  (795 lines; C: none found)
```diff
@@ -7,39 +7,92 @@
-getIntersection(v1, v1End, domain) {
-const intersections = simulation.sight.getIntersections(v1, v1End, domain);
-var best = { x: v1End.x, y: v1End.y, dist: (v1End.x - v1.x) ** 2 + (v1End.y - v1.y) ** 2 }
-for (const intersection of intersections) {
-const dist = (intersection.x - v1.x) ** 2 + (intersection.y - v1.y) ** 2;
-if (dist < best.dist) best = { x: intersection.x, y: intersection.y, dist: dist }
-}
-best.dist = Math.sqrt(best.dist)
-return best;
-},
-getIntersections(v1, v1End, domain) {
-function segmentsBboxOverlap(p1, p2, q1, q2) {
-const pMinX = p1.x < p2.x ? p1.x : p2.x;
-const pMaxX = p1.x > p2.x ? p1.x : p2.x;
-const pMinY = p1.y < p2.y ? p1.y : p2.y;
-const pMaxY = p1.y > p2.y ? p1.y : p2.y;
-const qMinX = q1.x < q2.x ? q1.x : q2.x;
-const qMaxX = q1.x > q2.x ? q1.x : q2.x;
-const qMinY = q1.y < q2.y ? q1.y : q2.y;
-const qMaxY = q1.y > q2.y ? q1.y : q2.y;
-return !(pMaxX < qMinX || qMaxX < pMinX || pMaxY < qMinY || qMaxY < pMinY);
-}
-const intersections = [];
-for (const obj of domain) {
-for (let i = 0; i < obj.vertices.length - 1; i++) {
-const a = obj.vertices[i];
-const b = obj.vertices[i + 1];
-if (!segmentsBboxOverlap(v1, v1End, a, b)) continue;
-let results = simulation.checkLineIntersection(v1, v1End, a, b);
... (793 more)
```

### powerUps:animatePowerUpGrab  (634 lines; C: none found)
```diff
@@ -42,0 +43 @@
+saveGame.rewind()
@@ -62 +63,2 @@
-<strong>macOS:</strong> Cmd + Option + J Cmd + Shift + J Option + Cmd + C </pre></div><div class="choose-grid-module" id="exit" style="text-align: center;font-
+<strong>macOS:</strong> Cmd + Option + J Cmd + Shift + J Option + Cmd + C
+<strong>in-game:</strong> press ${input.key.pause.replace(/^Key/, "")} to pause, then open the console menu on the left</pre></div><div class="choose-grid-modu
@@ -73,6 +75 @@
-if (document.fullscreenElement) {
-document.body.addEventListener('mousedown', mouseMove.pointerUnlock, { once: true });
-document.exitPointerLock();
-mouseMove.isPointerLocked = false
-mouseMove.reset()
-}
+mouseMove.unlock()
@@ -87 +84,15 @@
-load(name) {
+async load(name) {
+if (name && !level.maps[name] && !level.localMaps[name]) {
+try {
+await level.loadMoreLevels()
+} catch (error) {
+return console.error(error)
+}
+}
+if (name && level.localMaps[name]) {
+try {
+await levelData.loadProgram()
+} catch (error) {
+return console.error(error)
+}
... (634 more)
```

### mobs:spawn  (633 lines; C: mobsspawn())
```diff
@@ -88,0 +89,13 @@
+healthBar5() {
+const h = this.radius * 0.33;
+const w = this.radius * 3.6;
+const x = this.position.x - w / 2;
+const y = this.position.y - this.radius * 1.1 - h;
+ctx.fillStyle = "rgba(100, 100, 100, 0.3)";
+ctx.fillRect(x, y, w, h);
+ctx.fillStyle = spawn.tier5Color;
+ctx.fillRect(x, y, w * this.health, h);
+ctx.lineWidth = 0.114 * this.radius;
+ctx.strokeStyle = "#000";
+ctx.strokeRect(x, y, w, h);
+},
@@ -102,0 +116,5 @@
+isOffScreen() {
+const scale = simulation.zoom / simulation.edgeZoomOutSmooth
+return Math.abs(this.position.x - canvas.width2 + m.transX) > canvas.width2 / scale + this.radius ||
+Math.abs(this.position.y - canvas.height2 + m.transY) > canvas.height2 / scale + this.radius
+},
@@ -111,0 +130,3 @@
+},
+playerTarget() {
+return m.isCloak ? this.seePlayer.position : player.position
@@ -151 +172 @@
-if (Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 && !m.isCloak) {
+if (!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) && !m.isCloak) {
@@ -158 +179 @@
-if (Matter.Query.ray(map, this.position, history.position).length === 0) {
+if (!Matter.Query.rayAny(map, this.position, history.position)) {
... (655 more)
```

### level:stereoMadness  (547 lines; C: levelstereoMadness())
```diff
@@ -2 +2 @@
-simulation.inGameConsole(`<strong>stereoMadness</strong> by <span class='color-var'>Richard0820</span>`);
+simulation.inGameConsole(`<strong>stereoMadness</strong> by <span class='color-var'>Destiny</span>`);
@@ -4,34 +3,0 @@
-const hunter = function (x, y, radius = 30) {
-mobs.spawn(x, y, 6, radius, "black");
-let me = mob[mob.length - 1];
-me.stroke = "transparent";
-me.collisionFilter.mask = cat.player | cat.bullet;
-me.accelMag = 0.0006 * Math.min(simulation.difficulty + 1, 4);
-me.showHealthBar = false;
-me.isUnblockable = true;
-me.isShielded = true;
-me.memory = Infinity;
-me.seeAtDistance2 = Infinity;
-Matter.Body.setDensity(me, 1)
-simulation.inGameConsole(`<b style="color: #3498DB;">Ω:</b><em style="color: #141414;"><b> Intruder Detected</b></em>`);
-me.boost = 10;
-me.do = function () {
-if (me.boost == 1 && m.fieldMode == 3 || m.fieldMode == 9 && me.boost == 1) {
-me.accelMag *= 1.5;
-me.boost--;
-}
-this.attraction();
-this.checkStatus();
-this.repelBullets();
-this.locatePlayer();
-this.alwaysSeePlayer()
-if (player.position.x > 105000) {
-this.death()
... (537 more)
```

### gun:wave  (413 lines; C: b.guns "wave")
```diff
@@ -2,28 +2,20 @@
-descriptionFunction() {
-return `emit <strong>wave packets</strong> that propagate in <strong>solids</strong><br>waves <strong class='color-s'>slow</strong> mobs<br><strong>${0.5 * thi
-},
-ammo: 0,
-ammoPack: 60,
-defaultAmmoPack: 60,
-have: false,
-wavePacketCycle: 0,
-delay: 40,
-phononWaveCD: 0,
-waves: [],
-chooseFireMethod() {
-this.waves = [];
-if (tech.isLongitudinal) {
-if (tech.is360Longitudinal) {
-this.fire = this.fire360Longitudinal
-this.do = this.do360Longitudinal
-} else {
-this.fire = this.fireLongitudinal
-this.do = this.doLongitudinal
-}
-} else {
-this.fire = this.fireTransverse
-this.do = this.doTransverse
-}
-},
-do() { },
-do360Longitudinal() {
+isProjectile: true,
... (397 more)
```

### b:delayDrones  (379 lines; C: bdelayDrones())
```diff
@@ -2,4 +2,6 @@
-let respawnDrones = () => {
-if (droneCount > 0) {
-requestAnimationFrame(respawnDrones);
-if (!simulation.paused && !simulation.isChoosing && m.alive) {
+const onLevel = level.onLevel
+simulation.ephemera.push({
+do() {
+if (droneCount <= 0 || onLevel !== level.onLevel) {
+simulation.removeEphemera(this)
+} else if (!simulation.isChoosing && m.alive) {
@@ -23,2 +25 @@
-}
-requestAnimationFrame(respawnDrones);
+})
@@ -39 +40 @@
-lookFrequency: 55 + Math.floor(10 * Math.random()),
+lookFrequency: Math.floor((55 + 10 * Math.random()) / (tech.isDroneFastLook ? 1.5 : 1)),
@@ -67,0 +69,35 @@
+if (tech.isDroneRespawn) b.droneReprint(this, 0.04, 0.4, 1)
+},
+doRespawning() {
+const scale = 0.995;
+Matter.Body.scale(this, scale, scale);
+if (this.bodyTarget) {
+this.force = Vector.mult(Vector.normalise(Vector.sub(this.position, this.bodyTarget.position)), -this.mass * THRUST)
+} else {
+this.force.y += this.mass * 0.0012;
+}
+},
... (362 more)
```

### spawn:tendrilBoss3  (376 lines; C: spawntendrilBoss3())
```diff
@@ -2 +1,0 @@
-let targets = []
@@ -7 +5,0 @@
-me.isBoss = true;
@@ -9,16 +6,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.onDamage = function () {
-if (this.health < this.nextHealthThreshold && this.alive) {
-this.health = this.nextHealthThreshold - 0.01
-this.nextHealthThreshold = Math.floor(this.health * 4) / 4
-this.invulnerableCount = 90
-this.isInvulnerable = true
-this.damageReduction = 0
-this.ring()
-}
-};
-targets.push(me)
-me.friction = 0;
@@ -26,69 +8,2 @@
-me.lookTorque = 0.0000008;
-me.accelMag = 0.0004
-me.seePlayerFreq = Math.floor((30 + 20 * Math.random()));
-me.seePlayerFreq = 70
-me.do = function () {
-if (this.seePlayer.recall) this.healthBar3()
-this.seePlayerCheck();
-this.attraction();
... (351 more)
```

### simulation:splashReturn  (372 lines; C: simulationsplashReturn())
```diff
@@ -2,6 +2,2 @@
-if (document.fullscreenElement) {
-document.body.addEventListener('mousedown', mouseMove.pointerUnlock, { once: true })
-document.exitPointerLock();
-mouseMove.isPointerLocked = false
-mouseMove.reset()
-}
+levelEditor.close()
+mouseMove.unlock()
@@ -11,0 +8 @@
+titlePage.queueStart()
@@ -12,0 +10 @@
+detectDisplayFps()
@@ -25,0 +24,4 @@
+saveGame.updateContinueButton()
+document.getElementById("continue-button").style.opacity = "0";
+levelEditor.updateSplashButton()
+document.getElementById("level-editor-splash-button").style.opacity = "0";
@@ -28,0 +31 @@
+document.body.classList.remove("pause-open")
@@ -38,0 +42,2 @@
+document.getElementById("continue-button").style.opacity = "1";
+document.getElementById("level-editor-splash-button").style.opacity = "1";
@@ -44,0 +50,355 @@
+async startGame(isBuildRun = false, isTrainingRun = false) {
+let i, len
+if (simulation.isStartingGame) return
+simulation.isStartingGame = true
+if (localSettings.isAutoFullscreen && !document.fullscreenElement) {
+document.documentElement.requestFullscreen().catch(err => console.error('Error attempting to enable fullscreen:', err));
... (349 more)
```

### b:setGrenadeMode  (370 lines; C: bsetGrenadeMode())
```diff
@@ -2 +2,2 @@
-grenadeDefault = function (where = {
+let i, knock, len
+const grenadeDefault = function (where = {
@@ -15 +16 @@
-speed = m.crouch ? 43 : 32
+const speed = m.crouch ? 43 : 32
@@ -25,0 +27,50 @@
+if (tech.grenadeBounces) {
+bullet[me].restitution = 1;
+bullet[me].bouncesLeft = tech.grenadeBounces
+bullet[me].isTouching = false
+bullet[me].hitMob = null
+bullet[me].beforeDmg = function (who) {
+if (this.bouncesLeft > 0) {
+this.hitMob = who
+} else {
+this.endCycle = 0;
+}
+};
+bullet[me].bounce = function (away) {
+this.bouncesLeft--
+b.explosion(this.position, 0.8 * this.explodeRad)
+const speed = Vector.dot(this.velocity, away)
+const along = Vector.sub(this.velocity, Vector.mult(away, speed))
+Matter.Body.setVelocity(this, Vector.add(along, Vector.mult(away, Math.min(Math.max(0, speed) + 13, 26))));
+this.endCycle = simulation.cycle + (this.bouncesLeft ? 300 : 180)
+}
+const baseDo = bullet[me].do
+bullet[me].do = function () {
... (368 more)
```

### level:setPosToSpawn  (359 lines; C: levelsetPosToSpawn())
```diff
@@ -37,6 +37,167 @@
-drawAndCheck() {
-if (
-player.position.x > level.exit.x &&
-player.position.x < level.exit.x + 100 &&
-player.position.y > level.exit.y - 250 &&
-player.position.y < level.exit.y + 35 &&
+isDrawPending: false,
+isInverted: false,
+reflection: null,
+mirrorOpacity: 1,
+bottomOffset: 20,
+chargeThreshold: 176,
+fill: "rgba(0,180,180,0.2)",
+ripple: null,
+buildRipple(bottomOffset) {
+const spacing = 6;
+const bezier = (a, b, c, d, t) => {
+const u = 1 - t;
+return u * u * u * a + 3 * u * u * t * b + 3 * u * t * t * c + t * t * t * d;
+};
+const dense = [{ x: 0, y: bottomOffset }];
+for (let i = 0; i <= 60; i++) dense.push({ x: bezier(0, 0, 50, 50, i / 60), y: bezier(-80, -148, -148, -148, i / 60) });
+const lengths = [0];
+for (let i = 1; i < dense.length; i++) lengths.push(lengths[i - 1] + Math.hypot(dense[i].x - dense[i - 1].x, dense[i].y - dense[i - 1].y));
+const halfLength = lengths[lengths.length - 1];
+const segments = Math.max(2, Math.round(halfLength / spacing));
+const half = [];
+for (let k = 0, j = 1; k <= segments; k++) {
+const target = halfLength * k / segments;
... (347 more)
```

### spawn:laserBoss  (335 lines; C: spawnlaserBoss())
```diff
@@ -4,9 +4 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: { x: me.position.x, y: me.position.y },
-bodyB: me,
-stiffness: 1,
-damping: 1
-});
-Composite.add(engine.world, me.constraint);
-}, 2000);
+spawn.fixInPlace(me, 1, 1, 120)
@@ -22 +14 @@
-me.rotateVelocity = Math.min(0.0045, 0.0015 * simulation.accelScale * simulation.accelScale) * (level.levelsCleared > 8 ? 1 : -1) * (simulation.isHorizontalFli
+me.rotateVelocity = Math.min(0.0045, 0.0015 * simulation.accelScale * simulation.accelScale) * (level.levelsCleared > 8 ? 1 : -1) * (simulation.isHorizontalFli
@@ -27,8 +19 @@
-let slowed = false
-for (let i = 0; i < this.status.length; i++) {
-if (this.status[i].type === "slow") {
-slowed = true
-break
-}
-}
-if (!slowed) {
+if (!this.isSlowed) {
@@ -53,0 +39 @@
+let best
@@ -88 +74 @@
-me.accelMag = 0.0006 * simulation.accelScale;
+me.accelMag = 0.0006 * simulation.accelScale * spawn.fasterMobs(1.2);
@@ -89,0 +76 @@
... (328 more)
```

### b:grapple  (299 lines; C: bgrapple())
```diff
@@ -1 +1 @@
-grapple(where, angle = m.angle) {
+grapple(where, angle = m.angle, isSlack = false) {
@@ -35 +35 @@
-dmg: 7,
+dmg: 11.2,
@@ -37,0 +38 @@
+isGrapple: true,
@@ -38,0 +40,3 @@
+isLocked: false,
+isSlack,
+ropeLength: 0,
@@ -41,0 +46,7 @@
+anchor: null,
+bends: [],
+maxBends: localSettings.isHideHUD ? 15 : 30,
+bendLength: 0,
+lastPlayerPos: null,
+lastHookPos: null,
+lastTip: null,
@@ -53,0 +65,2 @@
+const isLive = tech.isGroundWire && (m.onGround || this.attached) && m.energy >= 0.1
+if (isLive) this.shockWire(where)
@@ -59,3 +72,3 @@
-if (this.attached) {
-const controlPoint = Vector.add(where, Vector.mult(sub, -0.5))
-ctx.quadraticCurveTo(controlPoint.x, controlPoint.y, this.vertices[0].x, this.vertices[0].y)
+if (this.attached || this.bends.length) {
+for (let i = this.bends.length - 1; i > -1; i--) ctx.lineTo(this.bends[i].x, this.bends[i].y)
+ctx.lineTo(this.vertices[0].x, this.vertices[0].y)
... (299 more)
```

### level:button  (299 lines; C: levelbutton())
```diff
@@ -4 +4,3 @@
-spawn.mapVertex(x + 65, y - 3, "100 -10 -100 -10 -70 10 70 10");
+const bottom = Matter.Bodies.fromVertices(x + 65, y - 3, Vertices.fromPath("100 -10 -100 -10 -70 10 70 10")).bounds.max.y
+spawn.mapVertex(x + 65, y - 3, "103 -12 -103 -12 -70 10 70 10");
+Matter.Body.translate(map[map.length - 1], { x: 0, y: bottom - map[map.length - 1].bounds.max.y })
@@ -6 +8,3 @@
-spawn.mapVertex(x + 65, y + 2, "100 10 -100 10 -70 -10 70 -10");
+const top = Matter.Bodies.fromVertices(x + 65, y + 2, Vertices.fromPath("100 10 -100 10 -70 -10 70 -10")).bounds.min.y
+spawn.mapVertex(x + 65, y + 2, "103 12 -103 12 -70 -10 70 -10");
+Matter.Body.translate(map[map.length - 1], { x: 0, y: top - map[map.length - 1].bounds.min.y })
@@ -12 +16,2 @@
-if (isInvertedVertical) {
+const top = isInvertedVertical ? y - 1 : y - 11
+const drawOffset = isInvertedVertical ? { up: 0, down: -12 } : { up: -10, down: -3 }
@@ -15,8 +20,2 @@
-min: {
-x: x + 2,
-y: y - 1
-},
-max: {
-x: x + width,
-y: y
-},
+min: { x: x + 2, y: top },
+max: { x: x + width, y: top + 1 },
@@ -24,0 +24,6 @@
+snapBlock(list) {
+if (list[0].bounds.max.x - list[0].bounds.min.x < 150 && list[0].bounds.max.y - list[0].bounds.min.y < 150) {
+Matter.Body.setPosition(list[0], { x: this.min.x + width / 2, y: list[0].position.y })
+}
... (283 more)
```

### m:resetSkin  (288 lines; C: mresetSkin())
```diff
@@ -1,0 +2,4 @@
+if (m.skin.isPolarDefense) {
+m.damageReduction /= 0.4
+m.skin.isPolarDefense = false
+}
@@ -8 +12 @@
-m.coyoteCycles = 5 + 120 * tech.isCoyote
+m.coyoteCycles = 8 + 120 * tech.isCoyote
@@ -217,0 +222 @@
+let wasGrabbing = false
@@ -226 +231 @@
-if (Matter.Query.ray(map, { x: m.pos.x - sensorWidth, y: m.pos.y - 25 }, { x: m.pos.x + sensorWidth, y: m.pos.y - 25 }).length) {
+if (Matter.Query.rayAny(map, { x: m.pos.x - sensorWidth, y: m.pos.y - 25 }, { x: m.pos.x + sensorWidth, y: m.pos.y - 25 })) {
@@ -239 +244 @@
-Matter.Query.ray(map, { x: m.pos.x - sensorWidth, y: m.pos.y + 50 }, { x: m.pos.x - sensorWidth, y: m.pos.y + 95 }).length
+Matter.Query.rayAny(map, { x: m.pos.x - sensorWidth, y: m.pos.y + 50 }, { x: m.pos.x - sensorWidth, y: m.pos.y + 95 })
@@ -254 +259 @@
-Matter.Query.ray(map, { x: m.pos.x + sensorWidth, y: m.pos.y + 50 }, { x: m.pos.x + sensorWidth, y: m.pos.y + 95 }).length
+Matter.Query.rayAny(map, { x: m.pos.x + sensorWidth, y: m.pos.y + 50 }, { x: m.pos.x + sensorWidth, y: m.pos.y + 95 })
@@ -307 +312 @@
-m.energy += 0.0068 * level.isReducedRegen * tech.isGrabEnergy
+m.addEnergy(0.0068 * level.isReducedRegen * tech.isGrabEnergy)
@@ -308,0 +314,4 @@
+}
+if ((m.ledgeCoyote !== 0) !== wasGrabbing) {
+wasGrabbing = !wasGrabbing
+if (tech.isGrabFireRate) b.setFireCD()
@@ -340,2 +349 @@
-if (tech.isGrabFireRate) {
-if (m.ledgeCoyote !== 0) {
... (278 more)
```

### spawn:roundwormBoss  (259 lines; C: spawnroundwormBoss())
```diff
@@ -2 +1,0 @@
-const sides = 5
@@ -9,3 +7,0 @@
-me.softID = Math.random();
-me.isBoss = true;
-me.isSoftBoss = false;
@@ -13 +8,0 @@
-me.isBoss = true;
@@ -15,75 +10,4 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.accelMag = 0.004;
-me.frictionStatic = 0;
-me.friction = 0;
-me.frictionAir = 0;
-me.restitution = 1
-me.segmentNumber = 20
-me.ringRadius = 100
-me.ring = function (num, ringRadius) {
-const stiffness = 1;
-const damping = 0;
-spawn.allowShields = false;
-const dx = player.position.x - this.position.x;
-const dy = player.position.y - this.position.y;
-const angleToPlayer = Math.atan2(dy, dx);
-const centerX = this.position.x + ringRadius * Math.cos(angleToPlayer);
-const centerY = this.position.y + ringRadius * Math.sin(angleToPlayer);
-const headAngleOnCircle = angleToPlayer + Math.PI;
... (237 more)
```

### spawn:snakeBoss  (239 lines; C: spawnsnakeBoss())
```diff
@@ -5,2 +4,0 @@
-me.stroke = "transparent";
-me.isUnblockable = true;
@@ -8 +5,0 @@
-me.isBoss = true;
@@ -10,233 +7,3 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.history = []
-for (let i = 0; i < 20; i++) {
-me.history.push({ x: me.position.x + i, y: me.position.y })
-}
-me.frictionStatic = 0;
-me.friction = 0;
-me.memory = 900;
-me.seePlayerFreq = 41
-me.delay = 3 + 2 * simulation.CDScale;
-me.nextBlinkCycle = me.delay;
-me.JumpDistance = 0
-me.collisionFilter.mask = cat.bullet | cat.map
-me.powerUpNames = []
-me.redMode = function () {
-this.color = `rgba(255,0,200,`
-this.fill = this.color + '1)'
-this.JumpDistance = 13
-let cycle = () => {
-if (this.radius < 25) {
-if (m.alive && this.JumpDistance === 20) requestAnimationFrame(cycle);
... (212 more)
```

### spawn:kingSnakeBoss  (238 lines; C: spawnkingSnakeBoss())
```diff
@@ -5,2 +4,0 @@
-me.stroke = "transparent";
-me.isUnblockable = true;
@@ -8 +5,0 @@
-me.isBoss = true;
@@ -10,232 +7,3 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.history = []
-for (let i = 0; i < 20; i++) {
-me.history.push({ x: me.position.x + i, y: me.position.y })
-}
-me.frictionStatic = 0;
-me.friction = 0;
-me.memory = 900;
-me.seePlayerFreq = 41
-me.delay = 3 + 2 * simulation.CDScale;
-me.nextBlinkCycle = me.delay;
-me.JumpDistance = 0
-me.collisionFilter.mask = cat.bullet | cat.map
-me.powerUpNames = []
-me.redMode = function () {
-this.color = `rgba(255,255,0,`
-this.fill = this.color + '1)'
-this.JumpDistance = 12
-let cycle = () => {
-if (this.radius < 25) {
-if (m.alive && this.JumpDistance === 20) requestAnimationFrame(cycle);
... (211 more)
```

### b:dynamoBot  (208 lines; C: bdynamoBot())
```diff
@@ -27 +27,3 @@
-do() {
+energyScale: 1 / b.slowBotScale(isKeep),
+do() {
+let q
@@ -32 +34 @@
-m.energy += 0.12 * level.isReducedRegen
+m.addEnergy(0.12 * this.energyScale * level.isReducedRegen)
@@ -35 +37 @@
-m.energy += 0.04 * level.isReducedRegen
+m.addEnergy(0.04 * this.energyScale * level.isReducedRegen)
@@ -92 +94 @@
-delay: Math.floor((tech.isNailBotUpgrade ? 22 : 85) + 10 * isKeep),
+delay: Math.floor(((tech.isNailBotUpgrade ? 22 : 85) + 10 * isKeep) * b.slowBotScale(isKeep)),
@@ -99 +101 @@
-mask: b.totalBots() < 50 ? cat.map | cat.body | cat.bullet | cat.mob | cat.mobBullet | cat.mobShield : cat.map | cat.body | cat.mob | cat.mobBullet | cat.mobSh
+mask: b.totalBots() < 30 ? cat.map | cat.body | cat.bullet | cat.mob | cat.mobBullet | cat.mobShield : cat.map | cat.mob | cat.mobBullet | cat.mobShield
@@ -116,2 +118,2 @@
-Matter.Query.ray(map, this.position, mob[i].position).length === 0 &&
-Matter.Query.ray(body, this.position, mob[i].position).length === 0 &&
+!Matter.Query.rayAny(map, this.position, mob[i].position) &&
+!Matter.Query.rayAny(body, this.position, mob[i].position) &&
@@ -159 +161 @@
-mask: b.totalBots() < 50 ? (cat.map | cat.body | cat.bullet | cat.mob | cat.mobBullet | cat.mobShield) : (cat.map | cat.body | cat.mob | cat.mobBullet | cat.mo
+mask: b.totalBots() < 30 ? (cat.map | cat.body | cat.bullet | cat.mob | cat.mobBullet | cat.mobShield) : (cat.map | cat.mob | cat.mobBullet | cat.mobShield)
@@ -176 +178 @@
-Matter.Query.ray(map, this.position, mob[i].position).length === 0 &&
+!Matter.Query.rayAny(map, this.position, mob[i].position) &&
@@ -188,0 +191 @@
+const bot = this
... (221 more)
```

### spawn:tendrilBody  (199 lines; C: spawntendrilBody())
```diff
@@ -1 +1 @@
-tendrilBody(x, y, tier, radius = 10) {
+tendrilBody(x, y, radius = 10) {
@@ -4 +3,0 @@
-me.tier = tier
@@ -9 +8 @@
-m.isBadTarget = true;
+me.isBadTarget = true;
@@ -16,0 +16,194 @@
+slasherSpiderLeg(x, y, radius = 33 + Math.ceil(Math.random() * 30)) {
+const sides = 6
+mobs.spawn(x, y, sides, radius, "rgb(95, 61, 188)");
+let me = mob[mob.length - 1];
+me.tier = 4
+Matter.Body.rotate(me, 2 * Math.PI * Math.random());
+Matter.Body.setDensity(me, 0.0022);
+me.accelMag = 0.0007 * spawn.fasterBoss(1.2)
+me.frictionStatic = 0;
+me.friction = 0;
+me.frictionAir = 0.02;
+me.delay = 180 * spawn.fasterBoss(0.6)
+me.cd = 0;
+me.cycle = 0;
+me.swordVertex = 1
+me.swordRadiusInitial = radius / 2;
+me.swordRadius = me.swordRadiusInitial;
+me.swordRadiusMax = 900
+me.swordRadiusGrowRateInitial = 1.05
+me.swordRadiusGrowRate = me.swordRadiusGrowRateInitial
+me.isSlashing = false;
... (173 more)
```

### spawn:roundwormBoss4  (198 lines; C: spawnroundwormBoss4())
```diff
@@ -2 +1,0 @@
-const sides = 5
@@ -4 +3 @@
-mobs.spawn(x, y, sides, radius + 6, "rgba(182, 99, 124, 1)");
+mobs.spawn(x, y, 5, radius + 6, "rgba(182, 99, 124, 1)");
@@ -7,3 +5,0 @@
-me.softID = Math.random();
-me.isBoss = true;
-me.isSoftBoss = false;
@@ -11 +6,0 @@
-me.isBoss = true;
@@ -13,91 +8,3 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.accelMag = 0.002;
-me.frictionStatic = 0;
-me.friction = 0;
-me.frictionAir = 0;
-me.restitution = 1
-me.segmentNumber = 20
-me.ringRadius = 100
-me.ring = function (num, ringRadius) {
-const stiffness = 1;
-const damping = 0;
-spawn.allowShields = false;
-const dx = player.position.x - this.position.x;
-const dy = player.position.y - this.position.y;
-const angleToPlayer = Math.atan2(dy, dx);
... (178 more)
```

### gun:shotgun  (188 lines; C: b.guns "shotgun")
```diff
@@ -3 +3 @@
-return `fire a wide <strong>burst</strong> of short range <strong>pellets</strong><br>has a slow <strong><em>fire rate</em></strong><br><strong>${0.5 * this.am
+return `fire a wide <strong>burst</strong> of short range <strong>pellets</strong><br>has a slow <strong><span class='color-fire-rate' data-help='fire-rate'>fi
@@ -10,0 +11 @@
+const isTimedShot = tech.isShotgunTiming && m.cycle > m.fireCDcycle && m.cycle - m.fireCDcycle <= 12;
@@ -12,0 +14 @@
+m.fireCDcycle = m.cycle + b.shotgunCooldown();
@@ -15 +16,0 @@
-m.fireCDcycle = m.cycle + Math.floor((73 + 36 * tech.shotgunExtraShots) * b.fireCDscale)
@@ -19 +19,0 @@
-m.fireCDcycle = m.cycle + Math.floor((56 + 28 * tech.shotgunExtraShots) * b.fireCDscale)
@@ -24 +24,2 @@
-if (tech.isShotgunReversed) {
+if (tech.isFireMoveLock) {
+} else if (tech.isShotgunReversed) {
@@ -28 +28,0 @@
-m.fireCDcycle -= 0.66 * (56 * b.fireCDscale)
@@ -38 +38 @@
-spread *= 0.15 * tech.riflingSpread
+spread *= 0.15
@@ -56 +56 @@
-b.explosion(this.position, 180 * (tech.isShotgunReversed ? 1.4 : 1) + (Math.random() - 0.5) * 30);
+b.explosion(this.position, (180 + (Math.random() - 0.5) * 30) * (tech.isShotgunReversed ? 1.5 : 1));
@@ -91 +91,42 @@
-if (tech.isLaserShot) {
+if (tech.isLaserShot && tech.isIncendiary) {
+simulation.ephemera.push({
+count: 150 * tech.bulletsLastLonger * Math.max(1, tech.rifling),
+cycle: 0,
+where: { x: m.pos.x + 15 * Math.cos(m.angle), y: m.pos.y + 15 * Math.sin(m.angle) },
... (195 more)
```

### level:inGameText  (185 lines; C: none found)
```diff
@@ -20 +19,0 @@
-constraintDescription2: "",
@@ -23 +22,55 @@
-description: "half fire rate",
+description: "blocks attack",
+effect() {
+this.remove();
+this.blockAttackEffect = {
+name: "blocks attack",
+nextCycle: 0,
+do() {
+if (!m.alive || m.isTimeDilated || simulation.cycle < this.nextCycle) return;
+this.nextCycle = simulation.cycle + 30;
+if (!body.length) return;
+const attached = new Set();
+for (const constraint of Matter.Composite.allConstraints(engine.world)) {
+if (constraint.bodyA) attached.add(constraint.bodyA);
+if (constraint.bodyB) attached.add(constraint.bodyB);
+}
+for (let i = body.length - 1; i >= 0; i--) {
+const block = body[i];
+if (block.isNotHoldable || block.isInvulnerable || block.isImmutable || block.isStatic || attached.has(block)) continue;
+if (block === m.holdingTarget) m.drop();
+Matter.Composite.remove(engine.world, block);
+spawn.blockMob(block.position.x, block.position.y, block, 0, simulation.difficultyOptions.isStrongerConstraints);
+body.splice(i, 1);
+}
+}
+};
+simulation.ephemera.push(this.blockAttackEffect);
... (176 more)
```

### spawn:finalBoss  (175 lines; C: spawnfinalBoss())
```diff
@@ -5,9 +5 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: { x: me.position.x, y: me.position.y },
-bodyB: me,
-stiffness: 1,
-damping: 1
-});
-Composite.add(engine.world, me.constraint);
-}, 1000);
+spawn.fixInPlace(me, 1, 1, 60)
@@ -28 +19,0 @@
-console.log(me.isDropPowerUp)
@@ -39,0 +31 @@
+this.higherTierWave = [120, 300, 540][Math.floor(Math.random() * 3)]
@@ -43 +35 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -48 +40,2 @@
-for (let i = 0, len = Math.floor(4 + 9 * Math.random()); i < len; i++) me.spawnMobs(i)
+const higherTierMob = this.invulnerableCount === this.higherTierWave && spawn.higherTierMobPick()
+for (let i = 0, len = Math.floor(4 + 9 * Math.random()); i < len; i++) me.spawnMobs(i, (i === 0 && higherTierMob) || me.mobType)
@@ -59 +52 @@
-setTimeout(() => { this.pushAway(); }, 1000);
+spawn.afterDelay(60, () => { if (this.alive) this.pushAway(0.13, 0.05, Infinity) });
@@ -83 +76 @@
-me.spawnMobs = function (index = 0) {
+me.spawnMobs = function (index = 0, mobType = me.mobType) {
@@ -88 +81 @@
-spawn[me.mobType](where.x + 50 * (Math.random() - 0.5), where.y + 50 * (Math.random() - 0.5));
... (177 more)
```

### simulation:clearMap  (170 lines; C: simulationclearMap())
```diff
@@ -1,0 +2,6 @@
+let len
+level.disableExit = false;
+level.exit.reflection = null;
+level.exit.ripple = null;
+level.exit.isInverted = false;
+level.exit.bottomOffset = 20;
@@ -7,46 +12,0 @@
-if (m.alive) {
-if (tech.isLongitudinal) b.guns[3].waves = [];
-if (b.guns[10].have) {
-let count = 0;
-for (i = 0, len = bullet.length; i < len; i++) {
-if (
-(bullet[i].bulletType === "mine" && (!tech.isMineSentry || bullet[i].shots === undefined)) ||
-bullet[i].bulletType === "laser mine") {
-count++
-}
-}
-if (tech.crouchAmmoCount) count = Math.ceil(count / 2)
-b.guns[10].ammo += count
-if (tech.ammoCap) b.guns[10].ammo = Math.min(tech.ammoCap, b.guns[10].ammo)
-simulation.updateGunHUD();
-}
-if (tech.isMutualism && !tech.isEnergyHealth) {
-for (let i = 0; i < bullet.length; i++) {
-if (bullet[i].isMutualismActive) {
-if (tech.isMutualism && this.isMutualismActive) {
-if (tech.isEnergyHealth) {
-m.energy += 0.01 + 0.01 * ((bullet[i].isSpore || bullet[i].isFlea) ? 0 : 1)
... (151 more)
```

### level:downpour  (170 lines; C: leveldownpour())
```diff
@@ -1,0 +2,2 @@
+level.announceText(130, 20, true)
+level.announceMobTypes()
@@ -2,0 +5 @@
+simulation.inGameConsole(`<em>
@@ -12,0 +16,7 @@
+SECOND UPDATE:
+Sound now defaults to Off
+Added toggle for rain
+Reduced lag maybe? (I spent almost 10 minutes with all objects enabled on negative mass and other no noticeable frame rate drop, all while on low power mode)
+Rain/flowing water now stops if m is time dilated
+Replaced the laser button with a toggle to prevent soft locks
+Increased the number of enemies
@@ -16 +26 @@
-const laserbutton = level.button(5485, -2510)
+const lasertoggle = level.toggle(5485, -2510)
@@ -19,0 +30 @@
+const raintoggle = level.toggle(400, 0)
@@ -24 +35 @@
-const portal = level.portal({ x: 4886.4, y: 1050.7 }, 2 * Math.PI, { x: 7686, y: -2121 }, 2 * Math.PI)
+const portal = level.portal({ x: 4886.4, y: 1050.7 }, 2 * Math.PI, { x: 7686, y: -2121 }, 2 * Math.PI, level.portalExit.launch, level.portalExit.launch)
@@ -32,0 +44,3 @@
+let introSoundPlayed = false;
+let frozenRainSeed = 0;
+let startUnMuted = false;
@@ -68 +81,0 @@
-chemicalLove.play();
@@ -77,4 +90,8 @@
-thunder1.volume = 0.25;
-thunder2.volume = 0.25;
... (178 more)
```

### level:soft  (167 lines; C: levelsoft())
```diff
@@ -2,2 +2,2 @@
-simulation.inGameConsole(`<img src="https://raw.githubusercontent.com/Whyisthisnotavalable/image-yy/main/Hotpot-removed.png" width="100" height="100" style="ba
-simulation.inGameConsole(`<strong>soft</strong> by <span class='color-var'>Richard0820</span>`);
+let best, results
+simulation.inGameConsole(`<strong>soft</strong> by <span class='color-var'>Destiny</span>`);
@@ -12 +12 @@
-}, Math.PI / 2))
+}, Math.PI / 2, level.portalExit.launch, level.portalExit.launch))
@@ -21,0 +22 @@
+const group = Matter.Body.nextGroup(true);
@@ -26 +27,2 @@
-const rect = Matter.Bodies.circle(posX, posY, (bodyWidth + bodyHeight) / 4, options);
+const particleRadius = bodyWidth * 0.75;
+const rect = Matter.Bodies.circle(posX, posY, particleRadius, options);
@@ -28,0 +31 @@
+rect.collisionFilter.group = group;
@@ -29,0 +33 @@
+Matter.Body.setInertia(rect, Infinity);
@@ -43 +47 @@
-damping: 0.001
+damping: 0.05
@@ -54 +58 @@
-damping: 0.001
+damping: 0.05
@@ -68,2 +72,4 @@
-stiffness: 0.02
-});
+stiffness: 0.02,
+damping: 0.05
+});
... (152 more)
```

### spawn:slashBoss  (160 lines; C: spawnslashBoss())
```diff
@@ -12 +12 @@
-me.accelMag = 0.0006
+me.accelMag = 0.0006 * spawn.fasterBoss(1.2)
@@ -18 +18 @@
-me.delay = 150;
+me.delay = 150 * spawn.fasterBoss(0.6);
@@ -44,4 +44,3 @@
-this.distanceToPlayer2() < seeDistance2 &&
-!m.isCloak &&
-Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 &&
-Matter.Query.ray(body, this.position, this.playerPosRandomY()).length === 0
+Vector.magnitudeSquared(Vector.sub(this.playerTarget(), this.position)) < seeDistance2 &&
+!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) &&
+!Matter.Query.rayAny(body, this.position, this.playerPosRandomY())
@@ -67,8 +66 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
+this.drawPhaseOutline()
@@ -83 +75 @@
-this.accelMag = 0.001 * simulation.accelScale;
+this.accelMag = 0.001 * simulation.accelScale * spawn.fasterBoss(1.2);
@@ -89,8 +81 @@
-ctx.beginPath();
-let vertices = this.vertices;
... (154 more)
```

### spawn:iceBlockBoss  (148 lines; C: spawniceBlockBoss())
```diff
@@ -2,2 +1,0 @@
-const activeBeams = [];
-const beamTotalDuration = 60
@@ -15,10 +13,2 @@
-me.accelMag = 0.00025;
-me.onDeath = function () {
-powerUps.spawnBossPowerUp(this.position.x, this.position.y);
-for (const who of mob) {
-if (who.isNecroMob) {
-who.leaveBody = true
-who.damage(Infinity)
-}
-}
-}
+me.accelMag = 0.00025 * spawn.fasterBoss(1.2);
+spawn.blockBossSetup(me, radius, true)
@@ -34 +23,0 @@
-me.target = player;
@@ -38,6 +27,2 @@
-if (this.target) {
-const force = Vector.mult(Vector.normalise(Vector.sub(this.target.position, this.position)), this.accelMag * this.mass)
-this.force.x += force.x;
-this.force.y += force.y;
-}
-if (this.isInvulnerable) {
+this.chaseTarget()
+if (this.isPhaseInvulnerable) {
@@ -46,0 +32 @@
+this.startingDamageReduction += 0.01
@@ -48,8 +34 @@
... (126 more)
```

### level:portal  (147 lines; C: levelportal())
```diff
@@ -1 +1 @@
-portal(centerA, angleA, centerB, angleB) {
+portal(centerA, angleA, centerB, angleB, exitA, exitB) {
@@ -7 +7,27 @@
-draw = function () {
+const makeExit = (unit, exit) => {
+const isStraight = Math.abs(unit.x) < 1e-6 || Math.abs(unit.y) < 1e-6
+return level.portalExitSettings(unit, exit, isStraight ? 0.5 * mapWidth : 0)
+}
+const isTouching = (portal, who) => Matter.Bounds.overlaps(portal.bounds, who.bounds) && Matter.Query.collides(portal, [who]).length > 0
+const exitVelocity = (who, from, to) => level.portalExitVelocity(who.velocity, from, to)
+const halfSize = (who, axis) => {
+const extent = level.portalExtent(who, axis)
+return 0.5 * (extent.max - extent.min)
+}
+const exitPosition = (who, to) => {
+if (halfSize(who, Vector.perp(to.unit)) > 0.5 * height + 5) {
+return Vector.add(to.portal.position, Vector.mult(to.unit, halfSize(who, to.unit) + 5))
+}
+return Vector.sub(to.portal.position, Vector.mult(to.unit, to.exit.depth))
+}
+const bulletExit = { measure: "into", scale: 1, min: 0, max: Infinity, boost: 0, keepSlide: true }
+const isTouchingSoon = (portal, who) => {
+if (!Matter.Bounds.overlaps(portal.bounds, who.bounds)) return false
+if (Matter.Query.collides(portal, [who]).length > 0) return true
+for (let i = 0; i < who.vertices.length; i++) {
+if (Matter.Vertices.contains(portal.vertices, { x: who.vertices[i].x + who.velocity.x, y: who.vertices[i].y + who.velocity.y })) return true
+}
+return false
+}
... (137 more)
```

### spawn:pulsar  (140 lines; C: spawnpulsar())
```diff
@@ -14 +14 @@
-me.fireDelay = Math.max(75, 140 - simulation.difficulty * 0.5)
+me.fireDelay = Math.max(75, 140 - simulation.difficulty * 0.5) * (simulation.difficultyOptions.isFasterMobs ? 0.5 : 1)
@@ -26 +26 @@
-Matter.Query.ray(map, this.fireTarget, this.position).length || Matter.Query.ray(body, this.fireTarget, this.position).length ||
+Matter.Query.rayAny(map, this.fireTarget, this.position) || Matter.Query.rayAny(body, this.fireTarget, this.position) ||
@@ -35,0 +36 @@
+let unit
@@ -48 +49 @@
-if (Matter.Query.ray([player], this.fireTarget, this.position).length) {
+if (Matter.Query.rayAny([player], this.fireTarget, this.position)) {
@@ -117,133 +117,0 @@
-laserLayer(x, y, radius = 18 + Math.floor(6 * Math.random())) {
-mobs.spawn(x, y, 4, radius, "#f09");
-let me = mob[mob.length - 1];
-me.tier = 3
-me.vertices = Matter.Vertices.rotate(me.vertices, Math.PI, me.position);
-for (let i = 0; i < 4; i += 2) {
-let spike = Vector.mult(Vector.normalise(Vector.sub(me.vertices[i], me.position)), radius * 2)
-me.vertices[i].x = me.position.x + spike.x
-me.vertices[i].y = me.position.y + spike.y
-}
-Matter.Body.rotate(me, Math.random() * Math.PI * 2);
-Matter.Body.setDensity(me, 0.0014);
-me.accelMag = 0.0005;
-spawn.shield(me, x, y);
-me.laserArray = []
-me.laserLimit = simulation.difficultyMode < 3 ? 1 : 2
-me.fireDelay = 75
-me.cycle = 0
... (115 more)
```

### spawn:stagBeetleBoss  (137 lines; C: spawnstagBeetleBoss())
```diff
@@ -17 +17,2 @@
-me.accelMag = 0.0014
+const speed = spawn.fasterBoss(1.2)
+me.accelMag = 0.0014 * speed
@@ -25,48 +25,0 @@
-me.pushAway = function (magX = 0.13, magY = 0.05) {
-for (let i = 0, len = body.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(body[i].position, this.position)) < 4000000) {
-body[i].force.x += magX * body[i].mass * (body[i].position.x > this.position.x ? 1 : -1)
-body[i].force.y -= magY * body[i].mass
-}
-}
-for (let i = 0, len = bullet.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(bullet[i].position, this.position)) < 4000000) {
-bullet[i].force.x += magX * bullet[i].mass * (bullet[i].position.x > this.position.x ? 1 : -1)
-bullet[i].force.y -= magY * bullet[i].mass
-}
-}
-for (let i = 0, len = powerUp.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(powerUp[i].position, this.position)) < 4000000) {
-powerUp[i].force.x += magX * powerUp[i].mass * (powerUp[i].position.x > this.position.x ? 1 : -1)
-powerUp[i].force.y -= magY * powerUp[i].mass
-}
-}
-if (Vector.magnitudeSquared(Vector.sub(player.position, this.position)) < 4000000) {
-player.force.x += magX * player.mass * (player.position.x > this.position.x ? 1 : -1)
-player.force.y -= magY * player.mass
-}
-}
-me.babies = function (len) {
... (118 more)
```

### m:throwBlockDefault  (132 lines; C: none found)
```diff
@@ -13 +13,2 @@
-const len = m.holdingTarget.vertices.length - 1;
+const vertices = m.holdingTarget.throwChargeVertices || m.holdingTarget.vertices;
+const len = vertices.length - 1;
@@ -18,2 +19,2 @@
-ctx.lineTo(m.holdingTarget.vertices[len].x, m.holdingTarget.vertices[len].y);
-ctx.lineTo(m.holdingTarget.vertices[0].x, m.holdingTarget.vertices[0].y);
+ctx.lineTo(vertices[len].x, vertices[len].y);
+ctx.lineTo(vertices[0].x, vertices[0].y);
@@ -24,2 +25,2 @@
-ctx.lineTo(m.holdingTarget.vertices[i].x, m.holdingTarget.vertices[i].y);
-ctx.lineTo(m.holdingTarget.vertices[i + 1].x, m.holdingTarget.vertices[i + 1].y);
+ctx.lineTo(vertices[i].x, vertices[i].y);
+ctx.lineTo(vertices[i + 1].x, vertices[i + 1].y);
@@ -50,41 +51,3 @@
-if (tech.isGroupThrow) {
-const range = 810000
-for (let i = 0; i < body.length; i++) {
-const sub = Vector.sub(m.pos, body[i].position)
-const dist2 = Vector.magnitudeSquared(sub)
-if (dist2 < range) {
-body[i].force.y -= body[i].mass * (simulation.g * 1.01);
-if (dist2 > 40000) {
-const f = Vector.mult(Vector.normalise(sub), 0.0008 * body[i].mass)
-body[i].force.x += f.x
-body[i].force.y += f.y
-Matter.Body.setVelocity(body[i], { x: 0.96 * body[i].velocity.x, y: 0.96 * body[i].velocity.y });
-}
-}
-}
... (121 more)
```

### b:harpoon  (131 lines; C: bharpoon())
```diff
@@ -4,59 +4 @@
-let shape
-if (tech.isRebar || tech.isMaul) {
-const long = tech.isMaul ? 32 : 65
-const tall = tech.isMaul ? 25 : 5
-shape = [{
-x: -long * harpoonSize,
-y: tall * harpoonSize,
-index: 0,
-isInternal: false
-}, {
-x: -long * harpoonSize * 1.05,
-y: 0,
-index: 1,
-isInternal: false
-}, {
-x: -long * harpoonSize,
-y: -tall * harpoonSize,
-index: 2,
-isInternal: false
-}, {
-x: long * harpoonSize,
-y: -tall * harpoonSize,
-index: 3,
-isInternal: false
-}, {
-x: long * harpoonSize * 1.05,
-y: 0,
-index: 4,
-isInternal: false
... (115 more)
```

### mob:death  (131 lines; C: mobdeath())
```diff
@@ -25,0 +26,5 @@
+if (m.alive && level.isMobDeathFreeze && !this.isFreezeAuraOnDeath) {
+requestAnimationFrame(() => {
+spawn.freezeGrenade(this.position.x, this.position.y, this.tier, 55, (simulation.difficultyOptions.isStrongerConstraints) ? 333 : 200)
+});
+}
@@ -30 +35 @@
-mob[i].health += 0.33
+mob[i].health += (simulation.difficultyOptions.isStrongerConstraints) ? 0.6 : 0.3
@@ -58,3 +62,0 @@
-if (tech.iceIXOnDeath && this.isSlowed) {
-for (let i = 0, len = 2 * Math.sqrt(Math.min(this.mass, 25)) * tech.iceIXOnDeath; i < len; i++) b.iceIX(3, Math.random() * 2 * Math.PI, this.position)
-}
@@ -68 +70 @@
-y: this.velocity.x + (Math.random() - 0.5) * 10
+y: this.velocity.y + (Math.random() - 0.5) * 10
@@ -72 +74 @@
-if (level.isMobRespawn && !this.isBoss && 0.25 > Math.random()) {
+if (level.isMobRespawn && !this.isBoss && (simulation.difficultyOptions.isStrongerConstraints ? 0.4 : 0.25) > Math.random()) {
@@ -98,52 +100 @@
-if (tech.healSpawn && Math.random() < tech.healSpawn) {
-powerUps.spawn(this.position.x + 20 * (Math.random() - 0.5), this.position.y + 20 * (Math.random() - 0.5), "heal");
-simulation.drawList.push({
-x: this.position.x,
-y: this.position.y,
-radius: 50,
-color: "#0eb",
-time: 12
-});
-simulation.drawList.push({
... (112 more)
```

### engine:collisionChecks  (126 lines; C: none found)
```diff
@@ -4,8 +4,13 @@
-for (let k = 0; k < mob.length; k++) {
-if (mob[k].alive) {
-if (pairs[i].bodyA === mob[k]) {
-collideMob(pairs[i].bodyB);
-break;
-} else if (pairs[i].bodyB === mob[k]) {
-collideMob(pairs[i].bodyA);
-break;
+const pair = pairs[i]
+const bodyA = pair.bodyA.parent && pair.bodyA.parent.mob ? pair.bodyA.parent : pair.bodyA
+const bodyB = pair.bodyB.parent && pair.bodyB.parent.mob ? pair.bodyB.parent : pair.bodyB
+let who
+let obj
+if (bodyA.mob && bodyA.alive) {
+who = bodyA
+obj = bodyB
+} else if (bodyB.mob && bodyB.alive) {
+who = bodyB
+obj = bodyA
+} else {
+continue
@@ -13 +18,8 @@
-function collideMob(obj) {
+if (who.passesSlowBlocks && obj.classType === "body" && obj.speed <= 9 && !obj.isStatic && !obj.isNotHoldable) {
+pair.isSensor = true
+continue
+}
+collideMob(who, obj, pair)
+}
... (122 more)
```

### index:generatePauseLeft  (120 lines; C: none found)
```diff
@@ -3,9 +3,9 @@
-if (tech.nailBotCount) botText += `<br><strong class='color-bot no-box'>nail-bots ${tech.nailBotCount}</strong>`
-if (tech.orbitBotCount) botText += `<br><strong class='color-bot no-box'>orbital-bots ${tech.orbitBotCount}</strong>`
-if (tech.boomBotCount) botText += `<br><strong class='color-bot no-box'>boom-bots ${tech.boomBotCount}</strong>`
-if (tech.laserBotCount) botText += `<br><strong class='color-bot no-box'>laser-bots ${tech.laserBotCount}</strong>`
-if (tech.foamBotCount) botText += `<br><strong class='color-bot no-box'>foam-bots ${tech.foamBotCount}</strong>`
-if (tech.soundBotCount) botText += `<br><strong class='color-bot no-box'>sound-bots ${tech.soundBotCount}</strong>`
-if (tech.dynamoBotCount) botText += `<br><strong class='color-bot no-box'>dynamo-bots ${tech.dynamoBotCount}</strong>`
-if (tech.plasmaBotCount) botText += `<br><strong class='color-bot no-box'>plasma-bots ${tech.plasmaBotCount}</strong>`
-if (tech.missileBotCount) botText += `<br><strong class='color-bot no-box'>missile-bots ${tech.missileBotCount}</strong>`
+if (tech.nailBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>nail-bots ${tech.nailBotCount}</strong>`
+if (tech.orbitBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>orbital-bots ${tech.orbitBotCount}</strong>`
+if (tech.boomBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>boom-bots ${tech.boomBotCount}</strong>`
+if (tech.laserBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>laser-bots ${tech.laserBotCount}</strong>`
+if (tech.foamBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>foam-bots ${tech.foamBotCount}</strong>`
+if (tech.soundBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>sound-bots ${tech.soundBotCount}</strong>`
+if (tech.dynamoBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>dynamo-bots ${tech.dynamoBotCount}</strong>`
+if (tech.plasmaBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>plasma-bots ${tech.plasmaBotCount}</strong>`
+if (tech.missileBotCount) botText += `<br><strong class='color-bot no-box' data-help='bot'>missile-bots ${tech.missileBotCount}</strong>`
@@ -18,2 +18,2 @@
-function cleanText(text) {
-return text.replace('Key', '').replace('Digit', '')
+function keyCap(key) {
+return `<strong class="key-input-train">${key.replace('Key', '').replace('Digit', '')}</strong>`
@@ -21,12 +21,4 @@
-let fullscreenWarning = document.fullscreenElement ? `<div><span style="font-size:1.25em;font-weight: 600; float: left;">FULLSCREEN</span> <em style="float: ri
-let text = `<div class="pause-grid-module" style="padding: 8px;">
-<span class="color-paused" style="font-size:1.0em; float: left;">PAUSED</span>
-<em style="float: right;color:#ccc;">press ${input.key.pause} to resume</em>
-<br>
... (104 more)
```

### spawn:hydraBoss2  (118 lines; C: spawnhydraBoss2())
```diff
@@ -2 +1,0 @@
-let targets = []
@@ -7 +5,0 @@
-me.isBoss = true;
@@ -9,16 +6,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.tendrilHeads = []
-me.onDamage = function () {
-if (this.health < this.nextHealthThreshold && this.alive) {
-this.health = this.nextHealthThreshold - 0.01
-this.nextHealthThreshold = Math.floor(this.health * 4) / 4
-this.invulnerableCount = 60
-this.isInvulnerable = true
-this.damageReduction = 0
-}
-};
-targets.push(me)
-me.friction = 0;
@@ -26,95 +8 @@
-me.lookTorque = 0.0000008;
-me.accelMag = 0.0006
-me.seePlayerFreq = Math.floor((30 + 20 * Math.random()));
-me.seePlayerFreq = 70
-me.do = function () {
-if (this.seePlayer.recall) this.healthBar2()
-this.seePlayerCheck();
-this.attraction();
... (93 more)
```

### spawn:hydraBoss  (117 lines; C: spawnhydraBoss())
```diff
@@ -2 +1,0 @@
-let targets = []
@@ -7 +5,0 @@
-me.isBoss = true;
@@ -9,16 +6,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.tendrilHeads = []
-me.onDamage = function () {
-if (this.health < this.nextHealthThreshold && this.alive) {
-this.health = this.nextHealthThreshold - 0.01
-this.nextHealthThreshold = Math.floor(this.health * 4) / 4
-this.invulnerableCount = 60
-this.isInvulnerable = true
-this.damageReduction = 0
-}
-};
-targets.push(me)
-me.friction = 0;
@@ -26,94 +8 @@
-me.lookTorque = 0.0000008;
-me.accelMag = 0.0006
-me.seePlayerFreq = Math.floor((30 + 20 * Math.random()));
-me.seePlayerFreq = 70
-me.do = function () {
-if (this.seePlayer.recall) this.healthBar1()
-this.seePlayerCheck();
-this.attraction();
... (92 more)
```

### index:if#5  (114 lines; C: if())
```diff
@@ -1,8 +1,4 @@
-if (simulation.testing) {
-if (event.key === "X") m.death();
-switch (event.key.toLowerCase()) {
-case "-":
-simulation.zoomTransition(simulation.zoomScale / 0.9)
-break;
-case "=":
-simulation.zoomTransition(simulation.zoomScale * 0.9)
+if (b.inventory.length > 1 && !simulation.testing && !(tech.isGunChoice || tech.isGunCycle)) {
+switch (event.code) {
+case "Digit1":
+simulation.switchToGunInInventory(0);
@@ -10,2 +6,2 @@
-case "`":
-powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "research");
+case "Digit2":
+simulation.switchToGunInInventory(1);
@@ -13,2 +9,2 @@
-case "1":
-powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "heal");
+case "Digit3":
+simulation.switchToGunInInventory(2);
@@ -16,2 +12,2 @@
-case "2":
-powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "ammo");
+case "Digit4":
+simulation.switchToGunInInventory(3);
@@ -19,2 +15,2 @@
-case "3":
... (97 more)
```

### index:if#6  (114 lines; C: if())
```diff
@@ -1,2 +1,110 @@
-if (document.hidden && document.fullscreenElement) {
-document.exitFullscreen();
+if (simulation.testing) {
+if (event.key === "X") m.death();
+switch (event.key.toLowerCase()) {
+case "-":
+simulation.zoomTransition(simulation.zoomScale / 0.9)
+break;
+case "=":
+simulation.zoomTransition(simulation.zoomScale * 0.9)
+break
+case "`":
+powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "research");
+break
+case "1":
+powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "heal");
+break
+case "2":
+powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "ammo");
+break
+case "3":
+powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "gun");
+break
+case "4":
+powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "field");
+break
+case "5":
+powerUps.directSpawn(simulation.mouseInGame.x, simulation.mouseInGame.y, "tech");
+break
... (86 more)
```

### gun:nail gun  (113 lines; C: b.guns "nail gun")
```diff
@@ -3 +3 @@
-return `use compressed air to rapidly drive <strong>nails</strong><br><em>fire rate</em> <strong>increases</strong> the longer you fire<br><strong>${0.5 * this
+return `use compressed air to rapidly drive <strong>nails</strong><br><span class='color-fire-rate' data-help='fire-rate'>fire rate</span> <strong>increases</s
@@ -8,0 +9 @@
+recordedAmmoPack: 0,
@@ -13 +14,3 @@
-if (tech.nailRecoil) {
+if (tech.isNeedles) {
+this.fire = this.fireNeedles
+} else if (tech.nailRecoil) {
@@ -21,2 +23,0 @@
-} else if (tech.isNeedles) {
-this.fire = this.fireNeedles
@@ -30,0 +32,11 @@
+iceFreezeTime() {
+return 120 + tech.iceIXFreezeTime - 150
+},
+payIceEnergy(cost) {
+if (m.energy < cost) {
+m.fireCDcycle = m.cycle + 60;
+return false
+}
+m.energy -= cost
+return true
+},
@@ -36 +48 @@
-this.baseFire(m.angle + (Math.random() - 0.5) * (m.crouch ? 0.04 : 0.13) / CD, 45 + 6 * Math.random())
+if (!this.baseFire(m.angle + (Math.random() - 0.5) * (m.crouch ? 0.04 : 0.13) / CD, 45 + 6 * Math.random())) return
@@ -68,29 +80,6 @@
-if (m.crouch) {
... (100 more)
```

### spawn:defendingBoss  (112 lines; C: spawndefendingBoss())
```diff
@@ -5,12 +5 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: {
-x: me.position.x,
-y: me.position.y
-},
-bodyB: me,
-stiffness: 0.0001,
-damping: 1
-});
-Composite.add(engine.world, me.constraint);
-}, 2000);
+spawn.fixInPlace(me, 0.0001, 1, 120)
@@ -20 +9 @@
-me.maxCycles = 120;
+me.maxCycles = 120 * spawn.fasterBoss(0.6);
@@ -26,0 +16 @@
+spawn.shieldCycleSetup(me)
@@ -40,24 +29,0 @@
-me.pushAway = function (magX = 0.13, magY = 0.05) {
-for (let i = 0, len = body.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(body[i].position, this.position)) < 4000000) {
-body[i].force.x += magX * body[i].mass * (body[i].position.x > this.position.x ? 1 : -1)
-body[i].force.y -= magY * body[i].mass
-}
-}
-for (let i = 0, len = bullet.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(bullet[i].position, this.position)) < 4000000) {
-bullet[i].force.x += magX * bullet[i].mass * (bullet[i].position.x > this.position.x ? 1 : -1)
... (89 more)
```

### powerUps:incoherentTechText  (112 lines; C: none found)
```diff
@@ -1 +1 @@
-incoherentTechText(choose, click) {
+incoherentTechText() {
@@ -19 +19,3 @@
-if (options.length > 0 || !tech.isSuperDeterminism) {
+const ammoTech = tech.tech.findIndex(t => t.name === "ammo")
+const isAmmoChoice = options.length === 0 && ammoTech > -1 && tech.tech[ammoTech].count < tech.tech[ammoTech].maxCount
+if (options.length > 0 || isAmmoChoice || !tech.isSuperDeterminism) {
@@ -25,0 +28 @@
+totalChoices = Math.max(totalChoices, 1)
@@ -48,14 +51,2 @@
-if (tech.isExtraBotOption) {
-const botTech = []
-for (let i = 0, len = tech.tech.length; i < len; i++) {
-if (tech.tech[i].isBotTech && tech.tech[i].count < tech.tech[i].maxCount && tech.tech[i].allowed()) botTech.push(i)
-}
-if (botTech.length > 0) {
-const choose = botTech[Math.floor(Math.random() * botTech.length)];
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-text += `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="powerUps.choose('tech',${c
-<div class="card-text">
-<div class="grid-title"><span style = "font-size: 150%;font-family: 'Courier New', monospace;">⭓▸●■</span> &nbsp; ${tech.tech[choose].name} ${techCountText}</d
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
-}
-}
+if (isAmmoChoice) text += powerUps.instantTechText(ammoTech, `powerUps.choose('tech',${ammoTech})`)
+text += powerUps.extraBotChoice()
@@ -79 +70 @@
-if (i !== m.fieldMode) options.push(i);
+if (i !== m.fieldMode && !m.fieldUpgrades[i].isLoreField) options.push(i);
... (98 more)
```

### spawn:mayflyBoss  (104 lines; C: spawnmayflyBoss())
```diff
@@ -2 +1,0 @@
-const meArray = [];
@@ -5,10 +4 @@
-const stiffness = 0.6;
-const stiffnessDiagonal = 0.15;
-const stiffnessBending = 0.3;
-const damping = 0;
-if (flipHead) x += spacing * gridX
-spawn.allowShields = false;
-for (let row = 0; row < gridY; row++) {
-for (let col = 0; col < gridX; col++) {
-const spawnX = x + col * spacing * (flipHead ? -1 : 1);
-const spawnY = y + row * spacing * (flipHead ? -1 : 1);
+const meArray = spawn.softBossGrid(x, y, gridX, gridY, spacing, flipHead, 2, (col, x, y) => {
@@ -16 +6 @@
-spawn.softSlicer(spawnX, spawnY, radius, softID);
+spawn.softSlicer(x, y, radius, softID);
@@ -19 +9 @@
-mob[mob.length - 1].accelMag = 0.0008;
+mob[mob.length - 1].accelMag = 0.0008 * spawn.fasterBoss(1.2);
@@ -21 +11 @@
-spawn.softFlutter(spawnX, spawnY, radius, softID);
+spawn.softFlutter(x, y, radius, softID);
@@ -24 +14 @@
-spawn.softBody(spawnX, spawnY, radius, softID);
+spawn.softBody(x, y, radius, softID);
@@ -28,78 +18 @@
-if (col > 2) {
-mob[mob.length - 1].isInvulnerable = true
-mob[mob.length - 1].damageReductionMemory = mob[mob.length - 1].damageReduction
... (83 more)
```

### gun:harpoon  (102 lines; C: b.guns "harpoon")
```diff
@@ -3 +3,5 @@
-return `throw a <strong>harpoon</strong> that uses <strong class='color-f'>energy</strong> to <strong>retract</strong><br><strong>harpoons</strong> refund <str
+let menu = ""
+if (this.modes().length > 1 && simulation.paused && !simulation.isChoosing && !build.isExperimentSelection) {
+menu = `<select aria-label="harpoon mode" onclick="event.stopPropagation()" onchange="tech.inputHTML.harpoonMode(this.value)" style="float: right;">${this.mode
+}
+return `${this.mode === "sweep" ? "swing" : "throw"} a <strong>harpoon</strong> that uses <strong class='energy' data-help='energy'>energy</strong> to <strong>
@@ -15 +19,2 @@
-if (tech.isRailGun) {
+if (!this.modes().includes(this.mode)) this.mode = this.modes()[0]
+if (this.mode === "railgun") {
@@ -17,0 +23,3 @@
+} else if (this.mode === "sweep") {
+this.do = () => { }
+this.fire = this.swingFire
@@ -21,0 +30,42 @@
+},
+mode: "stab",
+railAmmoRemainder: 0,
+onAmmoReset() {
+this.railAmmoRemainder = 0
+},
+modes() {
+const modes = ["stab"]
+if (tech.isRailEnergy) modes.push("sweep")
+if (tech.isRailGun) modes.push("railgun")
+return modes
+},
+setMode(mode) {
+const modes = this.modes()
... (87 more)
```

### spawn:softSlicer  (102 lines; C: spawnsoftSlicer())
```diff
@@ -29,20 +29 @@
-me.onDeath = function () {
-this.isSoftBoss = false;
-let count = 0
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) count++
-}
-if (count < 3) {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) {
-mob[i].onDeath = () => { }
-mob[i].isDropPowerUp = false
-mob[i].death()
-}
-}
-powerUps.spawnBossPowerUp(this.position.x, this.position.y)
-} else {
-this.isDropPowerUp = false;
-powerUps.spawnRandomPowerUp(this.position.x, this.position.y)
-}
-}
+me.onDeath = function () { spawn.softSegmentDeath(this, true) }
@@ -54,2 +35,3 @@
-if (this.distanceToPlayer() < 500) {
-if (!this.isSlashing && m.immuneCycle < m.cycle && Matter.Query.ray(map, this.position, m.pos).length === 0) this.sword = this.swordWaiting
+const target = this.playerTarget()
+if ((!m.isCloak || this.seePlayer.recall) && Vector.magnitude(Vector.sub(target, this.position)) < 500) {
+if (!this.isSlashing && m.immuneCycle < m.cycle && !Matter.Query.rayAny(map, this.position, target)) this.sword = this.swordWaiting
@@ -60,9 +42,2 @@
-if (this.isInvulnerable) {
... (78 more)
```

### spawn:centipedeBoss  (98 lines; C: spawncentipedeBoss())
```diff
@@ -2 +1,0 @@
-const meArray = [];
@@ -4,11 +3 @@
-const spacing = 24 + radius
-const stiffness = 0.2;
-const stiffnessDiagonal = 0.05;
-const stiffnessBending = 0.1;
-const damping = 0;
-if (flipHead) x += spacing * gridX
-spawn.allowShields = false;
-for (let row = 0; row < gridY; row++) {
-for (let col = 0; col < gridX; col++) {
-const spawnX = x + col * spacing * (flipHead ? -1 : 1);
-const spawnY = y + row * spacing * (flipHead ? -1 : 1);
+spawn.softBossGrid(x, y, gridX, gridY, 24 + radius, flipHead, 1, (col, x, y) => {
@@ -16,2 +5,2 @@
-spawn.softStinger(spawnX, spawnY, radius, softID);
-mob[mob.length - 1].accelMag = 0.005
+spawn.softStinger(x, y, radius, softID);
+mob[mob.length - 1].accelMag = 0.005 * spawn.fasterBoss(1.2)
@@ -19 +8 @@
-spawn.softBody(spawnX, spawnY, radius, softID);
+spawn.softBody(x, y, radius, softID);
@@ -21,78 +10 @@
-if (col > 2) {
-mob[mob.length - 1].isInvulnerable = true
-mob[mob.length - 1].damageReductionMemory = mob[mob.length - 1].damageReduction
-mob[mob.length - 1].damageReduction = 0
-} else {
-mob[mob.length - 1].fill = '#fff'
... (73 more)
```

### spawn:caterpillarBoss  (98 lines; C: spawncaterpillarBoss())
```diff
@@ -2 +1,0 @@
-const meArray = [];
@@ -4,11 +3 @@
-const spacing = 40
-const stiffness = 0.2;
-const stiffnessDiagonal = 0.05;
-const stiffnessBending = 0.1;
-const damping = 0;
-if (flipHead) x += spacing * gridX
-spawn.allowShields = false;
-for (let row = 0; row < gridY; row++) {
-for (let col = 0; col < gridX; col++) {
-const spawnX = x + col * spacing * (flipHead ? -1 : 1);
-const spawnY = y + row * spacing * (flipHead ? -1 : 1);
+spawn.softBossGrid(x, y, gridX, gridY, 40, flipHead, 2, (col, x, y) => {
@@ -16,2 +5,2 @@
-spawn.softSlicer(spawnX, spawnY, radius, softID);
-mob[mob.length - 1].accelMag = 0.0013;
+spawn.softSlicer(x, y, radius, softID);
+mob[mob.length - 1].accelMag = 0.0013 * spawn.fasterBoss(1.2);
@@ -19 +8 @@
-spawn.softBody(spawnX, spawnY, radius, softID);
+spawn.softBody(x, y, radius, softID);
@@ -22,78 +11 @@
-if (col > 2) {
-mob[mob.length - 1].isInvulnerable = true
-mob[mob.length - 1].damageReductionMemory = mob[mob.length - 1].damageReduction
-mob[mob.length - 1].damageReduction = 0
-} else {
-mob[mob.length - 1].fill = '#fff'
... (73 more)
```

### spawn:larvaBoss  (98 lines; C: spawnlarvaBoss())
```diff
@@ -2 +1,0 @@
-const meArray = [];
@@ -4,11 +3 @@
-const spacing = 25
-const stiffness = 0.2;
-const stiffnessDiagonal = 0.05;
-const stiffnessBending = 0.1;
-const damping = 0;
-if (flipHead) x += spacing * gridX
-spawn.allowShields = false;
-for (let row = 0; row < gridY; row++) {
-for (let col = 0; col < gridX; col++) {
-const spawnX = x + col * spacing * (flipHead ? -1 : 1);
-const spawnY = y + row * spacing * (flipHead ? -1 : 1);
+spawn.softBossGrid(x, y, gridX, gridY, 25, flipHead, 3, (col, x, y) => {
@@ -16,2 +5,2 @@
-spawn.softStinger(spawnX, spawnY, radius, softID);
-mob[mob.length - 1].accelMag = 0.0025
+spawn.softStinger(x, y, radius, softID);
+mob[mob.length - 1].accelMag = 0.0025 * spawn.fasterBoss(1.2)
@@ -19 +8 @@
-spawn.softBody(spawnX, spawnY, radius, softID);
+spawn.softBody(x, y, radius, softID);
@@ -22,78 +11 @@
-if (col > 2) {
-mob[mob.length - 1].isInvulnerable = true
-mob[mob.length - 1].damageReductionMemory = mob[mob.length - 1].damageReduction
-mob[mob.length - 1].damageReduction = 0
-} else {
-mob[mob.length - 1].fill = '#fff'
... (73 more)
```

### b:mine  (96 lines; C: bmine())
```diff
@@ -21,0 +22,14 @@
+childScale: 1,
+onEnlarge(scale) {
+this.childScale = scale
+},
+fireChildren(fire) {
+if (this.childScale === 1) return fire()
+const start = bullet.length
+const bubbleStart = b.bubbles().length
+const result = fire()
+for (let i = start; i < bullet.length; i++) b.enlarge(bullet[i], this.childScale)
+const bubbles = b.bubbles()
+for (let i = bubbleStart; i < bubbles.length; i++) bubbles[i].radius *= this.childScale
+return result
+},
@@ -25 +39,2 @@
-if (tech.isFoamMine && bullet.length < 400) {
+if (tech.isFoamMine) {
+if (b.shotCount() > 399) return
@@ -29 +44 @@
-b.foam(this.position, Vector.rotate(velocity, this.angle + 1.57 + 3 * (Math.random() - 0.5)), radius)
+this.fireChildren(() => b.foam(this.position, Vector.rotate(velocity, this.angle + 1.57 + 3 * (Math.random() - 0.5)), radius))
@@ -30,0 +46,3 @@
+const where = { x: this.position.x, y: this.position.y }
+const onLevel = level.onLevel
+const mine = this
@@ -32,3 +50,5 @@
-let cycle = () => {
-if (count < 50) {
-if (!simulation.paused && !simulation.isChoosing) {
... (88 more)
```

### spawn:blockBoss  (91 lines; C: spawnblockBoss())
```diff
@@ -2,2 +1,0 @@
-const activeBeams = [];
-const beamTotalDuration = 60
@@ -11,11 +9,2 @@
-me.accelMag = 0.0002;
-me.onDeath = function () {
-powerUps.spawnBossPowerUp(this.position.x, this.position.y);
-for (const who of mob) {
-if (who.isNecroMob) {
-who.leaveBody = true
-who.damage(Infinity)
-}
-}
-}
-me.target = player;
+me.accelMag = 0.0002 * spawn.fasterBoss(1.2);
+spawn.blockBossSetup(me, radius, false)
@@ -25,73 +14,3 @@
-if (this.target) {
-const force = Vector.mult(Vector.normalise(Vector.sub(this.target.position, this.position)), this.accelMag * this.mass)
-this.force.x += force.x;
-this.force.y += force.y;
-}
-if (!(simulation.cycle % 30)) {
-for (let i = 0; i < body.length; i++) {
-if (Vector.magnitude(Vector.sub(this.position, body[i].position)) < 700 && !body[i].isNotHoldable && !body[i].isInvulnerable) {
-Matter.Composite.remove(engine.world, body[i]);
-this.target = null
-spawn.blockMob(body[i].position.x, body[i].position.y, body[i], 0);
-body.splice(i, 1);
... (64 more)
```

### spawn:historyBoss  (90 lines; C: spawnhistoryBoss())
```diff
@@ -84 +84 @@
-if (this.followDelay > this.delayLimit) this.followDelay -= 0.15;
+if (this.followDelay > this.delayLimit) this.followDelay -= 0.15 * spawn.fasterBoss(1.2);
@@ -90,2 +90,4 @@
-if (this.seePlayer.recall || (!(simulation.cycle % this.seePlayerFreq) && this.distanceToPlayer2() < this.seeAtDistance2 && !m.isCloak)) {
-setTimeout(() => {
+if (!this.isWaking && (this.seePlayer.recall || (!(simulation.cycle % this.seePlayerFreq) && this.distanceToPlayer2() < this.seeAtDistance2 && !m.isCloak))) {
+this.isWaking = true
+spawn.afterDelay(120, () => {
+if (!this.alive) return
@@ -96,6 +98 @@
-if (!this.isStunned && !this.isSlowed) {
-if (this.followDelay > this.delayLimit) this.followDelay -= 0.15;
-let history = m.history[(simulation.cycle - Math.floor(this.followDelay)) % 600]
-Matter.Body.setPosition(this, { x: history.position.x, y: history.position.y - history.yOff + 24.2859 })
-}
-}, 2000);
+})
@@ -114,0 +112 @@
+me.zapDelay = Math.round(20 * spawn.fasterMobs(0.6))
@@ -137,3 +135,3 @@
-if (m.immuneCycle < m.cycle) {
-m.takeDamage(0.0003 * this.damageScale());
-if (m.energy > 0.1) m.energy -= 0.003
+if (!(m.cycle % this.zapDelay) && m.immuneCycle < m.cycle) {
+m.takeDamage(0.006 * this.damageScale());
+if (m.energy > 0.1) m.energy -= 0.06
@@ -171,0 +170,68 @@
+focuser5(x, y, radius = 30 + Math.ceil(Math.random() * 10)) {
+radius = Math.ceil(radius * 0.7);
... (66 more)
```

### spawn:beetleBoss  (89 lines; C: spawnbeetleBoss())
```diff
@@ -17 +17,2 @@
-me.accelMag = 0.00045 + 0.0005 * Math.sqrt(simulation.accelScale);
+const speed = spawn.fasterBoss(1.2)
+me.accelMag = (0.00045 + 0.0005 * Math.sqrt(simulation.accelScale)) * speed;
@@ -26,48 +26,0 @@
-me.pushAway = function (magX = 0.13, magY = 0.05) {
-for (let i = 0, len = body.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(body[i].position, this.position)) < 4000000) {
-body[i].force.x += magX * body[i].mass * (body[i].position.x > this.position.x ? 1 : -1)
-body[i].force.y -= magY * body[i].mass
-}
-}
-for (let i = 0, len = bullet.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(bullet[i].position, this.position)) < 4000000) {
-bullet[i].force.x += magX * bullet[i].mass * (bullet[i].position.x > this.position.x ? 1 : -1)
-bullet[i].force.y -= magY * bullet[i].mass
-}
-}
-for (let i = 0, len = powerUp.length; i < len; ++i) {
-if (Vector.magnitudeSquared(Vector.sub(powerUp[i].position, this.position)) < 4000000) {
-powerUp[i].force.x += magX * powerUp[i].mass * (powerUp[i].position.x > this.position.x ? 1 : -1)
-powerUp[i].force.y -= magY * powerUp[i].mass
-}
-}
-if (Vector.magnitudeSquared(Vector.sub(player.position, this.position)) < 4000000) {
-player.force.x += magX * player.mass * (player.position.x > this.position.x ? 1 : -1)
-player.force.y -= magY * player.mass
-}
-}
-me.babies = function (len) {
... (67 more)
```

### spawn:tendrilBoss  (88 lines; C: spawntendrilBoss())
```diff
@@ -2 +1,0 @@
-let targets = []
@@ -7 +5,0 @@
-me.isBoss = true;
@@ -9,16 +6,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
-me.nextHealthThreshold = 0.75
-me.invulnerableCount = 0
-me.onDamage = function () {
-if (this.health < this.nextHealthThreshold && this.alive) {
-this.health = this.nextHealthThreshold - 0.01
-this.nextHealthThreshold = Math.floor(this.health * 4) / 4
-this.invulnerableCount = 60
-this.isInvulnerable = true
-this.damageReduction = 0
-this.ring()
-}
-};
-targets.push(me)
-me.friction = 0;
@@ -26,68 +8,2 @@
-me.lookTorque = 0.0000008;
-me.g = 0.0002;
-me.accelMag = 0.0002
-me.seePlayerFreq = 70
-me.do = function () {
-if (this.seePlayer.recall) this.healthBar2()
-this.attraction();
-this.checkStatus();
... (62 more)
```

### spawn:softStinger  (86 lines; C: spawnsoftStinger())
```diff
@@ -23,20 +23,2 @@
-me.onDeath = function () {
-this.isSoftBoss = false;
-let count = 0
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) count++
-}
-if (count < 3) {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) {
-mob[i].onDeath = () => { }
-mob[i].isDropPowerUp = false
-mob[i].death()
-}
-}
-powerUps.spawnBossPowerUp(this.position.x, this.position.y)
-} else {
-this.isDropPowerUp = false;
-powerUps.spawnRandomPowerUp(this.position.x, this.position.y)
-}
-}
+me.turnScale = spawn.fasterBoss(1.2)
+me.onDeath = function () { spawn.softSegmentDeath(this, true) }
@@ -51,8 +33,3 @@
-this.force.x += Math.cos(this.angle) * this.accelMag * this.mass
-this.force.y += Math.sin(this.angle) * this.accelMag * this.mass
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-const mod = (a, n) => a - Math.floor(a / n) * n
-const sub = Vector.sub(m.pos, this.position)
... (59 more)
```

### spawn:freezer  (85 lines; C: spawnfreezer())
```diff
@@ -11 +11 @@
-me.fireFreq = 0.0055 + Math.random() * 0.0015;
+me.fireFreq = (0.0055 + Math.random() * 0.0015) / spawn.fasterMobs(0.6);
@@ -17,0 +18 @@
+me.isFreezeAuraOnDeath = true
@@ -19,3 +20,2 @@
-setTimeout(() => {
-spawn.freezeGrenade(this.position.x, this.position.y, this.tier);
-}, 200);
+const where = { x: this.position.x, y: this.position.y }
+spawn.afterDelay(12, () => spawn.freezeGrenade(where.x, where.y, this.tier))
@@ -28,20 +28 @@
-const setNoseShape = () => {
-const mag = this.radius + this.radius * this.noseLength;
-this.vertices[1].x = this.position.x + Math.cos(this.angle) * mag;
-this.vertices[1].y = this.position.y + Math.sin(this.angle) * mag;
-};
-if (this.seePlayer.recall) {
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-}
-const angle = this.angle + Math.PI / 2;
-const dot = Vector.dot({
-x: Math.cos(angle),
-y: Math.sin(angle)
-}, this.fireDir)
-const threshold = 0.03;
-if (dot > threshold) {
-this.torque += 0.000004 * this.inertia;
-} else if (dot < -threshold) {
... (67 more)
```

### spawn:myriapodsBoss  (80 lines; C: spawnmyriapodsBoss())
```diff
@@ -4,4 +3,0 @@
-const stiffness = 0.2;
-const stiffnessDiagonal = 0.05;
-const stiffnessBending = 0.1;
-const damping = 0;
@@ -17 +13 @@
-mob[mob.length - 1].accelMag = 0.0013;
+mob[mob.length - 1].accelMag = 0.0013 * spawn.fasterBoss(1.2);
@@ -22,7 +18 @@
-mob[mob.length - 1].onDeath = function () {
-this.isSoftBoss = false;
-let count = 0
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) count++
-}
-}
+mob[mob.length - 1].onDeath = function () { }
@@ -35,65 +25 @@
-for (let row = 0; row < gridY; row++) {
-for (let col = 0; col < gridX; col++) {
-const currentIndex = row * gridX + col;
-if (col < gridX - 1) {
-const rightIndex = currentIndex + 1;
-consBB[consBB.length] = Constraint.create({
-bodyA: meArray[currentIndex],
-bodyB: meArray[rightIndex],
-stiffness: stiffness,
-damping: damping
-});
-Composite.add(engine.world, consBB[consBB.length - 1]);
... (54 more)
```

### spawn:hopsploder  (80 lines; C: spawnhopsploder())
```diff
@@ -12 +12 @@
-me.delay = 100
+me.delay = 100 * spawn.fasterMobs(0.5)
@@ -17,2 +16,0 @@
-me.onDeath = function () {
-};
@@ -24,19 +22 @@
-if (this.seePlayer.recall) {
-if (this.cd < simulation.cycle && (Matter.Query.collides(this, map).length || Matter.Query.collides(this, body).length)) {
-this.cd = simulation.cycle + this.delay;
-const forceMag = (this.accelMag + this.accelMag * Math.random()) * this.mass;
-const angle = Math.atan2(this.seePlayer.position.y - this.position.y, this.seePlayer.position.x - this.position.x);
-this.force.x += forceMag * Math.cos(angle);
-this.force.y += forceMag * Math.sin(angle) - (Math.random() * 0.06 + 0.1) * this.mass;
-spawn.grenade(this.position.x, this.position.y + radius, this.tier, 30, 350, 6);
-}
-} else {
-if (this.randomHopCD < simulation.cycle && (Matter.Query.collides(this, map).length || Matter.Query.collides(this, body).length)) {
-this.randomHopCD = simulation.cycle + this.randomHopFrequency;
-this.randomHopFrequency = Math.max(100, this.randomHopFrequency + (0.5 - Math.random()) * 200);
-const forceMag = (this.accelMag + this.accelMag * Math.random()) * this.mass * (0.1 + Math.random() * 0.3);
-const angle = -Math.PI / 2 + (Math.random() - 0.5) * Math.PI;
-this.force.x += forceMag * Math.cos(angle);
-this.force.y += forceMag * Math.sin(angle) - 0.07 * this.mass;
-}
-}
+this.hop(() => spawn.grenade(this.position.x, this.position.y + radius, this.tier, 30, 350, 6))
@@ -56 +36 @@
-me.delay = 120 * simulation.CDScale;
+me.delay = 100 * spawn.fasterMobs(0.5);
... (62 more)
```

### b:isoWave360Solo  (79 lines; C: bisoWave360Solo())
```diff
@@ -1 +1,9 @@
-isoWave360Solo(where, end = 500 * Math.sqrt(tech.bulletsLastLonger), speed = 1.6 * tech.waveBeamSpeed, cd = 0) {
+isoWave360Solo(where, end = 60 * Math.sqrt(tech.bulletsLastLonger), speed = tech.waveBeamSpeed, isStun = false) {
+let reflectCount = tech.waveReflections
+if (tech.waveReflections > 1) end *= 0.8
+if (tech.isBulletTeleport) {
+const angle = 6 * Math.sin(simulation.cycle * 0.00434) + 2 * Math.sin(simulation.cycle * 0.00711)
+const r = Math.min(8 * end, 500) * Math.sin(simulation.cycle * 0.0073) + 70 * Math.sin(simulation.cycle * 0.0277)
+const unit = Vector.rotate({ x: 1, y: 0 }, angle)
+where = Vector.add(where, Vector.mult(unit, r))
+}
@@ -2,0 +11,2 @@
+name: "wave",
+isProjectile: true,
@@ -5 +14,0 @@
-resonanceCount: 0,
@@ -7 +16 @@
-phononWaveCD: cd,
+count: 0,
@@ -9,3 +17,0 @@
-if (!m.isTimeDilated && m.cycle % 2) {
-ctx.strokeStyle = "rgb(0,20,20)"
-ctx.lineWidth = 2 * tech.wavePacketDamage
@@ -13,0 +20 @@
+if (!m.isTimeDilated) {
@@ -15,3 +22,4 @@
-if (!mob[j].isShielded) {
-const dist = Vector.magnitude(Vector.sub(this.position, mob[j].position))
-const r = mob[j].radius + 30
+const who = mob[j]
... (66 more)
```

### spawn:hopMotherBoss  (77 lines; C: spawnhopMotherBoss())
```diff
@@ -12 +12 @@
-me.delay = 130 + 40 * simulation.CDScale;
+me.delay = (130 + 40 * simulation.CDScale) * spawn.fasterBoss(0.5);
@@ -25,2 +25,2 @@
-this.force.x += (0.02 + 0.06 * Math.random()) * this.mass * (player.position.x > this.position.x ? 1 : -1);
-this.force.y -= (0.08 + 0.08 * Math.random()) * this.mass
+this.force.x += (0.02 + 0.06 * Math.random()) * this.mass * (this.playerTarget().x > this.position.x ? 1 : -1);
+this.force.y -= (0.08 + 0.08 * Math.random()) * this.mass * Math.sqrt(spawn.fasterBoss(1.3))
@@ -68 +68,56 @@
-this.force = Vector.mult(this.burstDir, this.mass * 0.25);
+this.force = Vector.mult(this.burstDir, this.mass * 0.25 * spawn.fasterMobs(1.2));
+}
+}
+},
+spinner5(x, y, radius = 40 + Math.ceil(Math.random() * 25)) {
+mobs.spawn(x, y, 5, radius, spawn.tier5Color);
+let me = mob[mob.length - 1];
+me.tier = 5
+spawn.tier5Mob(me, 2)
+Matter.Body.setDensity(me, 0.002);
+me.cd = 0;
+me.burstDir = { x: 0, y: 0 };
+me.burstsLeft = 0;
+me.frictionAir = 0.022;
+me.lookTorque = 0.0000021;
+me.restitution = 0;
+spawn.shield(me, x, y);
+me.look = function () {
+if (this.seePlayer.recall) this.healthBar5()
+this.seePlayerByLookingAt();
... (53 more)
```

### spawn:shieldingBoss  (75 lines; C: spawnshieldingBoss())
```diff
@@ -5,12 +5 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: {
-x: me.position.x,
-y: me.position.y
-},
-bodyB: me,
-stiffness: 0.0001,
-damping: 1
-});
-Composite.add(engine.world, me.constraint);
-}, 2000);
+spawn.fixInPlace(me, 0.0001, 1, 120)
@@ -19 +8 @@
-me.maxCycles = 140;
+me.maxCycles = 140 * spawn.fasterBoss(0.6);
@@ -25,0 +15 @@
+spawn.shieldCycleSetup(me)
@@ -41,58 +31 @@
-if (!this.isShielded) {
-ctx.beginPath();
-ctx.moveTo(this.vertices[0].x, this.vertices[0].y);
-for (let i = 0; i < this.vertices.length; i++) {
-ctx.lineTo(this.vertices[i].x, this.vertices[i].y);
-}
-ctx.lineTo(this.vertices[0].x, this.vertices[0].y);
-ctx.moveTo(this.vertices[1].x, this.vertices[1].y);
-for (let i = 0; i < 3; i++) {
-ctx.lineTo(this.position.x, this.position.y);
... (49 more)
```

### powerUps:ejectGraphic  (74 lines; C: none found)
```diff
@@ -34,2 +34,2 @@
-if (num === 1) return `<div class="research-circle"></div> `
-let text = '<span style="position:relative;">'
+if (num === 1) return `<div class="research-circle" data-help="orb-research"></div> `
+let text = '<span data-help="orb-research" style="position:relative;">'
@@ -49 +49 @@
-return `<div class="energy-circle"></div>`
+return `<div class="energy-circle" data-help="orb-energy"></div>`
@@ -51 +51 @@
-let text = '<span style="position:relative;">'
+let text = '<span data-help="orb-energy" style="position:relative;">'
@@ -61,2 +61,2 @@
-if (num === 1) return `<div class="heal-circle"></div>`
-let text = '<span style="position:relative;">'
+if (num === 1) return `<div class="heal-circle" data-help="orb-heal"></div>`
+let text = '<span data-help="orb-heal" style="position:relative;">'
@@ -72 +72 @@
-return `<div class="circle-grid tech tooltip" style="width: 1.32em; height: 1.32em;"><span class="tooltiptext color-m">tech</span></div>`
+return `<div class="circle-grid tech" data-help="orb-tech" style="width: 1.32em; height: 1.32em;"></div>`
@@ -75 +75 @@
-return `<div class="circle-grid field tooltip"><span class="tooltiptext color-f">field</span></div>`
+return `<div class="circle-grid field" data-help="orb-field"></div>`
@@ -78 +78 @@
-return `<div class="circle-grid gun tooltip"><span class="tooltiptext color-g">gun</span></div>`
+return `<div class="circle-grid gun" data-help="orb-gun"></div>`
@@ -81,2 +81,2 @@
-return `<div class="circle-grid tech tooltip" style="position:relative; top:-0.05em; left:0.55em;opacity:0.8;margin-left:-0.55em;"><span class="tooltiptext"><s
-<div class="circle-grid gun tooltip" style="position:relative; top:-0.05em; left:-0.55em; opacity:0.65;margin-right:-0.55em;"><span class="tooltiptext"><span c
+return `<span data-help="orb-gun-tech"><div class="circle-grid tech" style="position:relative; top:-0.05em; left:0.55em;opacity:0.8;margin-left:-0.55em;"></div
+<div class="circle-grid gun" style="position:relative; top:-0.05em; left:-0.55em; opacity:0.65;margin-right:-0.55em;"></div></span>`
... (62 more)
```

### powerUps:randomize  (71 lines; C: powerupsrandomize())
```diff
@@ -2,2 +2,13 @@
-const len = Math.min(10, powerUp.length)
-for (let i = 0; i < len; i++) {
+const smallNames = ["heal", "research", "ammo", "coupling", "boost", "Casimir", "qubit"]
+const bigNames = ["tech", "gun", "field"]
+const eligible = []
+for (let i = 0; i < powerUp.length; i++) {
+if (tech.isPowerUpsVanish && powerUp[i].isDuplicated) continue
+if (smallNames.includes(powerUp[i].name) || bigNames.includes(powerUp[i].name)) eligible.push(i)
+}
+const chosen = []
+while (chosen.length < 10 && eligible.length) chosen.push(eligible.splice(Math.floor(Math.random() * eligible.length), 1)[0])
+chosen.sort((a, b) => a - b)
+const bigIndexes = chosen.filter(i => bigNames.includes(powerUp[i].name))
+const smallIndexes = chosen.filter(i => smallNames.includes(powerUp[i].name))
+for (const i of chosen) {
@@ -9,9 +20,18 @@
-let options = [powerUps.healGiveMaxEnergy ? "Casimir" : "heal", "research", tech.isBoostReplaceAmmo ? "boost" : "ammo"]
-if (m.coupling) options.push("coupling")
-if (tech.isBoostPowerUps) options.push("boost")
-if (tech.isCasimir) options.push("Casimir")
-let bigIndexes = []
-let smallIndexes = []
-for (let i = 0; i < powerUp.length; i++) {
-if (powerUp[i].name === "tech" || powerUp[i].name === "gun" || powerUp[i].name === "field") {
-bigIndexes.push(i)
+const options = [powerUps.healGiveMaxEnergy ? "Casimir" : "heal"]
+if (!tech.isSuperDeterminism) options.push("research")
+if (!tech.isBoostReplaceAmmo) options.push("ammo")
+if (m.coupling || tech.isBoostReplaceAmmo) options.push("coupling")
... (47 more)
```

### spawn:bigSucker  (70 lines; C: spawnbigSucker())
```diff
@@ -8 +8 @@
-me.accelMag = 0.00014
+me.accelMag = 0.00014 * spawn.fasterMobs(1.2)
@@ -36,32 +36 @@
-const eventHorizon = this.eventHorizon
-ctx.beginPath();
-ctx.arc(this.position.x, this.position.y, eventHorizon * 0.25, 0, 2 * Math.PI);
-ctx.fillStyle = "rgba(0,0,0,0.7)";
-ctx.fill();
-ctx.beginPath();
-ctx.arc(this.position.x, this.position.y, eventHorizon * 0.55, 0, 2 * Math.PI);
-ctx.fillStyle = "rgba(0,0,0,0.4)";
-ctx.fill();
-ctx.beginPath();
-ctx.arc(this.position.x, this.position.y, eventHorizon, 0, 2 * Math.PI);
-ctx.fillStyle = "rgba(0,0,0,0.08)";
-ctx.fill();
-if (Vector.magnitude(Vector.sub(this.position, player.position)) < eventHorizon) {
-if (m.immuneCycle < m.cycle) {
-if (m.energy > 0) m.energy -= 0.005
-if (m.energy < 0.1 && !(m.cycle % 5)) m.takeDamage(0.0005 * this.damageScale());
-}
-const angle = Math.atan2(player.position.y - this.position.y, player.position.x - this.position.x);
-player.force.x -= 0.00125 * player.mass * Math.cos(angle) * (m.onGround ? 1.8 : 1);
-player.force.y -= 0.0001 * player.mass * Math.sin(angle);
-ctx.beginPath();
-ctx.moveTo(this.position.x, this.position.y);
-ctx.lineTo(m.pos.x, m.pos.y);
-ctx.lineWidth = Math.min(60, this.radius * 2);
-ctx.strokeStyle = "rgba(0,0,0,0.5)";
... (44 more)
```

### spawn:mantisBoss  (70 lines; C: spawnmantisBoss())
```diff
@@ -12,26 +12,2 @@
-me.seePlayerFreq = 31;
-const springStiffness = 0.00003;
-const springDampening = 0.0002;
-me.springTarget = { x: me.position.x, y: me.position.y };
-const len = cons.length;
-cons[len] = Constraint.create({
-pointA: me.springTarget,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len].length = 100 + 1.5 * radius;
-me.cons = cons[len];
-me.springTarget2 = { x: me.position.x, y: me.position.y };
-const len2 = cons.length;
-cons[len2] = Constraint.create({
-pointA: me.springTarget2,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening,
-length: 0
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len2].length = 100 + 1.5 * radius;
-me.cons2 = cons[len2];
+me.seePlayerFreq = Math.floor(31 / spawn.fasterBoss(1.2));
+spawn.springLegs(me, radius, 0.00003 * spawn.fasterBoss(1.2) ** 2, 0.0002)
@@ -38,0 +15 @@
... (54 more)
```

### spawn:setMobTypeSpawnOrder  (69 lines; C: spawnsetMobTypeSpawnOrder())
```diff
@@ -6,7 +6,4 @@
-if (simulation.difficultyMode > 3) {
-let tier = 1
-seededShuffle(spawn.tier[tier])
-seededShuffle(spawn.bossTier[tier])
-for (let i = 0; i < 3; i++) {
-spawn.mobTypeSpawnOrder.push(spawn.tier[tier][i])
-spawn.mobTierSpawnOrder.push(tier)
+const options = simulation.difficultyOptions;
+for (let tier = 1; tier <= 4; tier++) {
+seededShuffle(spawn.tier[tier]);
+seededShuffle(spawn.bossTier[tier]);
@@ -14,51 +11,7 @@
-tier++
-seededShuffle(spawn.tier[tier])
-seededShuffle(spawn.bossTier[tier])
-for (let i = 0; i < 3; i++) {
-spawn.mobTypeSpawnOrder.push(spawn.tier[tier][i])
-spawn.mobTierSpawnOrder.push(tier)
-}
-tier++
-seededShuffle(spawn.tier[tier])
-seededShuffle(spawn.bossTier[tier])
-for (let i = 0; i < 4; i++) {
-spawn.mobTypeSpawnOrder.push(spawn.tier[tier][i])
-spawn.mobTierSpawnOrder.push(tier)
-}
-tier++
-seededShuffle(spawn.tier[tier])
-seededShuffle(spawn.bossTier[tier])
... (41 more)
```

### spawn:sneakyStriker  (66 lines; C: spawnsneakyStriker())
```diff
@@ -6 +6 @@
-me.accelMag = 0.0008
+me.accelMag = 0.0008 * spawn.fasterMobs(1.2)
@@ -16 +16 @@
-me.delay = 40;
+me.delay = 40 * spawn.fasterMobs(0.6);
@@ -21,8 +21 @@
-if (!this.isVanished && this.health < 0.1 && !this.isStunned && !this.isSlowed) {
-this.health = 1;
-this.isVanished = true
-this.cloak();
-Matter.Body.setPosition(this, m.history[Math.floor((m.history.length - 1) * (0.3 + 0.4 * Math.random()))].position)
-Matter.Body.setVelocity(this, { x: 0, y: 0 });
-this.damageReduction = 0
-}
+this.sneakVanish()
@@ -30,8 +22,0 @@
-me.cloak = function () {
-if (this.isNotCloaked) {
-this.alpha = 0;
-this.isNotCloaked = false;
-this.isBadTarget = true;
-this.collisionFilter.mask = cat.map | cat.body | cat.bullet | cat.mob
-}
-}
@@ -39,8 +24 @@
-if (this.damageReduction === 0) {
-this.damageReduction = 1
-let i = this.status.length
-while (i--) {
... (48 more)
```

### m:switchWorlds  (66 lines; C: mswitchWorlds())
```diff
@@ -3,0 +4,21 @@
+const keep = tech.nonDemolition
+powerUps.boost.endCycle = 0
+simulation.isTextLogOpen = false;
+if (keep) {
+for (const t of tech.tech.slice()) {
+if (t.count > 0 && (t.isLore || (!t.isAltRealityTech && !tech.isNonDemolitionKept(t)))) {
+if (!t.isLore && !t.isNonRefundable) totalTech += t.count
+t.remove()
+if (!t.isInstant) tech.totalCount -= t.count
+t.count = 0
+if (tech.zeitgeistRemoveName === t.name) tech.zeitgeistRemoveName = null
+}
+}
+lore.techCount = 0
+if (keep !== "tech") {
+tech.duplication = 0
+tech.pauseEjectTech = 2
+powerUps.retainList = []
+powerUps.setPowerUpMode()
+}
+} else {
@@ -14,2 +34,0 @@
-powerUps.boost.endCycle = 0
-simulation.isTextLogOpen = false;
@@ -18,4 +37,5 @@
-for (let i = 0; i < bullet.length; ++i) Matter.Composite.remove(engine.world, bullet[i]);
-bullet = [];
-powerUps.research.count = Math.floor(powerUps.research.count * (0.5 + 1.5 * Math.random()))
-m.coupling = Math.floor(m.coupling * (0.5 + 1.5 * Math.random()))
... (46 more)
```

### mobs:statusDoT  (62 lines; C: mobsstatusDoT())
```diff
@@ -1,2 +1,41 @@
-statusDoT(who, tickDamage, cycles = 180) {
-if (!who.isShielded && who.alive && who.damageReduction > 0) {
+statusDoT(who, tickDamage, cycles = 180, isBypassShield = false) {
+if ((!who.isShielded || isBypassShield) && !who.isInvulnerable && who.alive && who.damageReduction > 0) {
+if (who.status.length >= 20) {
+let dotCount = 0;
+let lastDot = null;
+let mergedDot = null;
+for (let i = 0; i < who.status.length; i++) {
+const status = who.status[i];
+if (status.type === "dot" && !!status.isBypassShield === !!isBypassShield) {
+dotCount++;
+lastDot = status;
+if (status.stacks > 1) mergedDot = status;
+}
+}
+if (dotCount >= 20) {
+const dot = mergedDot || lastDot;
+const incomingTicks = Math.max(0, Math.floor((cycles - 28) / 30) + 1);
+if (incomingTicks === 0) return;
+const incomingStart = simulation.cycle + 29;
+const incomingEnd = incomingStart + 30 * (incomingTicks - 1);
+let nextTick = dot.startCycle + 30 * Math.max(0, Math.ceil((simulation.cycle - dot.startCycle) / 30));
+if (nextTick === dot.lastTickCycle) nextTick += 30;
+const remainingTicks = Math.max(0, Math.floor((dot.endCycle + 1 - nextTick) / 30) + 1);
+const remainingDamage = remainingTicks > 0 ? dot.dmg * remainingTicks : 0;
+const incomingDamage = tickDamage * incomingTicks;
+const totalDamage = remainingDamage + incomingDamage;
+const oldStacks = remainingTicks > 0 ? dot.stacks : 0;
... (38 more)
```

### level:laser  (62 lines; C: levellaser())
```diff
@@ -6,0 +7,31 @@
+isArc: false,
+arcHitWidth: 24,
+hitsPlayer(best) {
+if (best.who === playerBody || best.who === playerHead) return true
+if (!this.isArc || m.isCloak) return false
+return Matter.Query.rayAny([player], this.position, best.dist2 === Infinity ? this.look : best, this.arcHitWidth)
+},
+hitSpot(best) {
+return best.who === playerBody || best.who === playerHead ? best : player.position
+},
+drawArc(end) {
+const dx = end.x - this.position.x
+const dy = end.y - this.position.y
+const length = Math.hypot(dx, dy)
+if (!length) return
+const segments = Math.max(2, Math.min(24, Math.round(length / 28)))
+ctx.beginPath()
+ctx.moveTo(this.position.x, this.position.y)
+for (let i = 1; i < segments; i++) {
+const jump = (Math.random() - 0.5) * 16 / length
+ctx.lineTo(this.position.x + dx * i / segments - dy * jump, this.position.y + dy * i / segments + dx * jump)
+}
+ctx.lineTo(end.x, end.y)
+ctx.strokeStyle = this.color
+ctx.globalAlpha = 0.3
+ctx.lineWidth = 7
+ctx.stroke()
+ctx.globalAlpha = 1
+ctx.lineWidth = 2.5
... (42 more)
```

### gun:foam  (60 lines; C: b.guns "foam")
```diff
@@ -3 +3 @@
-return `spray bubbly <strong>foam</strong> that <strong>sticks</strong> to mobs<br><strong class='color-s'>slows</strong> mobs and does <strong class='color-d'
+return `spray bubbly <strong data-help='foam'>foam</strong> that <strong>sticks</strong> to mobs<br><strong class='color-s' data-help='slow'>slows</strong> mob
@@ -43,8 +43,5 @@
-fireStream() {
-const spread = (m.crouch ?
-0.04 * (Math.random() - 0.5) + 0.09 * Math.sin(m.cycle * 0.12) :
-0.23 * (Math.random() - 0.5) + 0.15 * Math.sin(m.cycle * 0.12)
-)
-const radius = 5 + 8 * Math.random() + (tech.isAmmoFoamSize && this.ammo < 300) * 12
-const SPEED = (m.crouch ? 1.2 : 1) * Math.max(2, 14 - radius * 0.25)
-const dir = m.angle + 0.15 * (Math.random() - 0.5)
+sprayBubble(spread, speedFromRadius) {
+if (tech.isLaminarFoam) spread = 0
+const radius = (tech.isLaminarFoam ? 9 : 5 + 8 * Math.random()) + (tech.isAmmoFoamSize && this.ammo < 300) * 12
+const SPEED = speedFromRadius(radius) * (tech.isLaminarFoam ? 2 : 1)
+const dir = m.angle + (tech.isLaminarFoam ? 0 : 0.15 * (Math.random() - 0.5))
@@ -57 +54,5 @@
-b.foam(position, Vector.rotate(velocity, spread), radius)
+const foam = b.foam(position, Vector.rotate(velocity, spread), radius)
+if (tech.isLaminarFoam) {
+foam.isLaminar = true
+foam.scale = Math.pow(foam.scale, 1 / 1.3)
+}
@@ -58,0 +60,7 @@
+},
+fireStream() {
+const spread = (m.crouch ?
+0.04 * (Math.random() - 0.5) + 0.09 * Math.sin(m.cycle * 0.12) :
+0.23 * (Math.random() - 0.5) + 0.15 * Math.sin(m.cycle * 0.12)
... (36 more)
```

### spawn:sneakBoss  (59 lines; C: spawnsneakBoss())
```diff
@@ -8 +8 @@
-me.accelMag = 0.0017 * Math.sqrt(simulation.accelScale);
+me.accelMag = 0.0017 * Math.sqrt(simulation.accelScale) * spawn.fasterBoss(1.2);
@@ -102 +102 @@
-me.accelMag = 0.001 * Math.sqrt(simulation.accelScale);
+me.accelMag = 0.001 * Math.sqrt(simulation.accelScale) * spawn.fasterMobs(1.2);
@@ -112,18 +112 @@
-me.onDamage = function () {
-if (!this.isVanished && this.health < 0.1 && !this.isStunned && !this.isSlowed) {
-this.health = 1;
-this.isVanished = true
-this.cloak();
-Matter.Body.setPosition(this, m.history[Math.floor((m.history.length - 1) * (0.3 + 0.4 * Math.random()))].position)
-Matter.Body.setVelocity(this, { x: 0, y: 0 });
-this.damageReduction = 0
-}
-};
-me.cloak = function () {
-if (this.isNotCloaked) {
-this.alpha = 0;
-this.isNotCloaked = false;
-this.isBadTarget = true;
-this.collisionFilter.mask = cat.map | cat.body | cat.bullet | cat.mob
-}
-}
+me.onDamage = function () { this.sneakVanish() };
@@ -131,8 +114 @@
-if (this.damageReduction === 0) {
-this.damageReduction = 1
-let i = this.status.length
... (34 more)
```

### level:mover  (59 lines; C: levelmover())
```diff
@@ -17 +17 @@
-force: force,
+pushForce: force,
@@ -19,44 +19 @@
-if (!m.isTimeDilated) {
-const touchingPlayer = Matter.Query.collides(this, [jumpSensor])
-if (touchingPlayer.length) {
-m.moverX = this.VxGoal
-if ((this.VxGoal > 0 && player.velocity.x < this.VxGoal) || (this.VxGoal < 0 && player.velocity.x > this.VxGoal)) {
-player.force.x += this.force * player.mass
-}
-m.Vx = player.velocity.x - this.VxGoal
-}
-let pushBlock = (who) => {
-if (!who.isMover && !who.isDarkMatter) {
-if ((this.VxGoal > 0 && who.velocity.x < this.VxGoal) || (this.VxGoal < 0 && who.velocity.x > this.VxGoal)) {
-who.force.x += this.force * who.mass
-}
-const stoppingFriction = 0.5
-Matter.Body.setVelocity(who, { x: this.VxGoal * (1 - stoppingFriction) + who.velocity.x * stoppingFriction, y: who.velocity.y });
-Matter.Body.setAngularVelocity(who, who.angularVelocity * 0.9)
-}
-}
-const blocks = Matter.Query.collides(this, body)
-for (let i = 0; i < blocks.length; i++) {
-pushBlock(blocks[i].bodyA)
-pushBlock(blocks[i].bodyB)
-}
-const mobTargets = Matter.Query.collides(this, mob)
-for (let i = 0; i < mobTargets.length; i++) {
... (32 more)
```

### gun:laser  (58 lines; C: b.guns "laser")
```diff
@@ -3 +3 @@
-return `emit a <strong>beam</strong> of collimated coherent <strong class='color-laser'>light</strong><br>reflects off map, <strong class='color-block'>blocks<
+return `emit a <strong>beam</strong> of collimated coherent <strong class='color-laser' data-help='laser'>light</strong><br>reflects off map, <strong class='bl
@@ -59,2 +59,3 @@
-if (m.energy > drain && this.charge < 50 * m.maxEnergy) {
-m.energy -= drain
+const energyCost = 0.8 * drain
+if (m.energy > energyCost && this.charge < 50 * m.maxEnergy) {
+m.energy -= energyCost
@@ -110 +111 @@
-for (let i = 0; i < 1 + tech.beamSplitter; i++) b.pulse(this.charge, angle + i * divergence)
+for (let i = 0; i < 1 + tech.beamSplitter; i++) b.pulse(this.charge * this.lensDamage, angle + i * divergence)
@@ -132 +133 @@
-fireLaser() {
+payLaserEnergy() {
@@ -134,2 +135 @@
-if (m.energy < drain) {
-} else {
+if (m.energy < drain) return false
@@ -137,0 +138,4 @@
+return true
+},
+fireLaser() {
+if (!this.payLaserEnergy()) return
@@ -144,3 +148 @@
-}
-},
-firePulse() { },
+},
@@ -148,6 +150,2 @@
... (46 more)
```

### level:elevator  (58 lines; C: levelelevator())
```diff
@@ -19,31 +19 @@
-move() {
-if (!m.isTimeDilated) {
-if (this.isUp) {
-this.force.y -= force * this.mass
-if (this.position.y < maxHeight) {
-this.isUp = false
-this.frictionAir = friction.down
-Matter.Body.setPosition(this, { x: this.holdX, y: maxHeight });
-Matter.Body.setVelocity(this, { x: 0, y: 0 });
-}
-} else if (this.position.y + 10 * this.velocity.y > y) {
-Matter.Body.setVelocity(this, {
-x: 0,
-y: this.velocity.y * 0.7
-});
-if (this.position.y + this.velocity.y > y) {
-this.isUp = true
-this.frictionAir = friction.up
-}
-}
-Matter.Body.setVelocity(this, { x: 0, y: this.velocity.y });
-}
-if (this.position.y < maxHeight) {
-Matter.Body.setPosition(this, { x: this.holdX, y: maxHeight });
-} else if (this.position.y > y) {
-Matter.Body.setPosition(this, { x: this.holdX, y: y });
-}
-Matter.Body.setPosition(this, { x: this.holdX, y: this.position.y });
-},
... (35 more)
```

### index:if#21  (57 lines; C: if())
```diff
@@ -1,4 +1,3 @@
-if (value === 'max') {
-simulation.fpsCapDefault = 999999999;
-} else {
-simulation.fpsCapDefault = Number(value)
+if (localSettings.difficultyCompleted === undefined) {
+localSettings.difficultyCompleted = [null, false, false, false, false, false, false, false]
+localStorage.setItem("localSettings", JSON.stringify(localSettings));
@@ -6,49 +5 @@
-localSettings.fpsCapDefault = value
-if (localSettings.isAllowed) localStorage.setItem("localSettings", JSON.stringify(localSettings));
-});
-document.getElementById("banned").addEventListener("input", () => {
-localSettings.banList = document.getElementById("banned").value
-if (localSettings.isAllowed) localStorage.setItem("localSettings", JSON.stringify(localSettings));
-});
-document.getElementById("community-maps").addEventListener("input", () => {
-simulation.isCommunityMaps = document.getElementById("community-maps").checked
-localSettings.isCommunityMaps = simulation.isCommunityMaps
-if (localSettings.isAllowed) localStorage.setItem("localSettings", JSON.stringify(localSettings));
-});
-document.getElementById("updates").addEventListener("toggle", function () {
-function loadJSON(path, success, error) {
-var xhr = new XMLHttpRequest();
-xhr.onreadystatechange = function () {
-if (xhr.readyState === XMLHttpRequest.DONE) {
-if (xhr.status === 200) {
-if (success)
-success(JSON.parse(xhr.responseText));
-} else {
... (29 more)
```

### b:pulse  (55 lines; C: bpulse())
```diff
@@ -1 +1,12 @@
-pulse(charge, angle = m.angle, where = m.pos) {
+pulse(charge, angle = m.angle, where = m.pos, isDiffuseRay = false) {
+if (tech.isWideLaser && !isDiffuseRay) {
+charge *= 0.46
+const across = { x: -Math.sin(angle), y: Math.cos(angle) };
+for (let i = 0; i < 10; i++) {
+const origin = Vector.add(where, Vector.mult(across, (i - 4.5) * 25));
+if (!Matter.Query.rayAny(map, where, origin) && !Matter.Query.rayAny(body, where, origin)) {
+b.pulse(charge, angle, origin, true);
+}
+}
+return;
+}
@@ -32,2 +43,26 @@
-b.explosion(path[1], explosionRadius)
-const off = explosionRadius * 1.2
+const impactRadius = () => {
+const last = path.length - 1;
+return tech.laserCrit && best.who.alive && !best.who.shield && best.who.damageReduction &&
+Vector.dot(Vector.normalise(Vector.sub(best.who.position, path[last])), Vector.normalise(Vector.sub(path[last], path[last - 1]))) > 0.999 - 0.5 / best.who.radi
+? explosionRadius * 2 : explosionRadius;
+};
+const impactRadii = [impactRadius()];
+for (let i = 0; i < (tech.isWideLaser ? 0 : Math.max(0, tech.laserReflections - 2)); i++) {
+const last = path.length - 1;
+const normal = Vector.perp(Vector.normalise(Vector.sub(best.v1, best.v2)));
+const incoming = Vector.normalise(Vector.sub(path[last], path[last - 1]));
+const reflected = Vector.sub(incoming, Vector.mult(normal, 2 * Vector.dot(incoming, normal)));
+const end = Vector.add(path[last], Vector.mult(reflected, range));
... (29 more)
```

### spawn:stinger  (54 lines; C: spawnstinger())
```diff
@@ -9 +9,2 @@
-me.accelMag = 0.0022 + 0.0005 * Math.sqrt(simulation.accelScale);
+const speed = spawn.fasterMobs(1.2)
+me.accelMag = (0.0022 + 0.0005 * Math.sqrt(simulation.accelScale)) * speed;
@@ -24,18 +25 @@
-this.force.x += Math.cos(this.angle) * this.accelMag * this.mass
-this.force.y += Math.sin(this.angle) * this.accelMag * this.mass
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-const mod = (a, n) => a - Math.floor(a / n) * n
-const sub = Vector.sub(m.pos, this.position)
-const diff = mod(Math.atan2(sub.y, sub.x) - this.angle + Math.PI, 2 * Math.PI) - Math.PI
-if (Math.abs(diff) > 2.8) this.torque += 0.0002 * this.inertia * Math.random();
-}
-const angle = this.angle + Math.PI / 2;
-c = Math.cos(angle) * this.fireDir.x + Math.sin(angle) * this.fireDir.y;
-const threshold = 0.4;
-const turn = 0.00002 * this.inertia
-if (c > threshold) {
-this.torque += turn;
-} else if (c < -threshold) {
-this.torque -= turn;
-}
+this.flyTowardPlayer(0.00002 * speed)
@@ -48,31 +32 @@
-if (this.distanceToPlayer() < 2000) {
-best = {
-x: null,
-y: null,
-dist2: Infinity,
... (27 more)
```

### spawn:spiderBoss4  (53 lines; C: spawnspiderBoss4())
```diff
@@ -9,2 +8,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
@@ -12 +9,0 @@
-me.invulnerableCount = 0
@@ -17,3 +14 @@
-this.invulnerableCount = 60
-this.isInvulnerable = true
-this.damageReduction = 0
+mobs.statusInvincible(this, 60)
@@ -28,29 +23,2 @@
-me.seePlayerFreq = 70
-const springStiffness = 0.00004;
-const springDampening = 0.0005;
-me.springTarget = { x: me.position.x, y: me.position.y };
-const len = cons.length;
-cons[len] = Constraint.create({
-pointA: me.springTarget,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len].length = 100 + 1.5 * radius;
-me.cons = cons[len];
-me.springTarget2 = {
-x: me.position.x,
-y: me.position.y
-};
-const len2 = cons.length;
... (28 more)
```

### spawn:pentaLaserBoss  (52 lines; C: spawnpentaLaserBoss())
```diff
@@ -8,2 +7,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
@@ -11 +8,0 @@
-me.invulnerableCount = 0
@@ -14 +11 @@
-me.accelMag = 0.0005
+me.accelMag = 0.0005 * spawn.fasterBoss(1.3)
@@ -16,0 +14 @@
+me.cycleSpeed = spawn.fasterBoss(1.5)
@@ -18,0 +17 @@
+const colors = ['#FF0000', '#FF7F00', '#FFFF00', '#00FF00', '#0000FF', '#8B00FF']
@@ -21,8 +19,0 @@
-const colors = [
-'#FF0000',
-'#FF7F00',
-'#FFFF00',
-'#00FF00',
-'#0000FF',
-'#8B00FF'
-];
@@ -31 +22 @@
-Matter.Body.setVelocity(mob[mob.length - 1], { x: this.velocity.x + (Math.random() - 0.5) * 15, y: this.velocity.x + (Math.random() - 0.5) * 15 });
+Matter.Body.setVelocity(mob[mob.length - 1], { x: this.velocity.x + (Math.random() - 0.5) * 15, y: this.velocity.y + (Math.random() - 0.5) * 15 });
@@ -39,11 +30 @@
-this.invulnerableCount = 60
-this.isInvulnerable = true
-this.damageReduction = 0
-const colors = [
-'#FF0000',
... (35 more)
```

### level:start  (52 lines; C: levelstart())
```diff
@@ -1,0 +2,4 @@
+saveGame.autosave()
+spawn.randomMobPositions.length = 0
+spawn.isHigherTierMobSpawned = false
+level.surfacePortals.length = 0
@@ -3 +7,3 @@
-if (level.levelsCleared === 0) {
+if (levelEditor.isActive) {
+levelEditor.startLevel()
+} else if (level.levelsCleared === 0) {
@@ -5 +11 @@
-level[simulation.isTraining ? "walk" : "initial"]()
+level.load(simulation.isTraining ? "walk" : "initial")
@@ -8,4 +14,5 @@
-level.levelsCleared = 2
-level.updateDifficulty()
-m.setField(9)
-m.maxHealth = m.health = 2000
+level.levelsCleared = 13
+powerUps.research.changeRerolls(100000)
+m.setField(5)
+m.maxHealth = m.health = 100
+m.maxEnergy = m.energy = 10
@@ -13,10 +20,12 @@
-b.giveGuns(3)
-b.giveGuns(7)
-b.giveGuns(11)
-b.guns[b.inventory[0]].ammo = 10000
-for (let i = 0; i < 1; ++i) tech.giveTech("affine connection")
-for (let i = 0; i < 1; ++i) tech.giveTech("manifold")
... (32 more)
```

### spawn:stingWinger  (51 lines; C: spawnstingWinger())
```diff
@@ -8 +8,2 @@
-me.accelMag = 0.0017
+const speed = spawn.fasterMobs(1.2)
+me.accelMag = 0.0017 * speed
@@ -26,18 +27 @@
-this.force.x += Math.cos(this.angle) * this.accelMag * this.mass
-this.force.y += Math.sin(this.angle) * this.accelMag * this.mass
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-const mod = (a, n) => a - Math.floor(a / n) * n
-const sub = Vector.sub(m.pos, this.position)
-const diff = mod(Math.atan2(sub.y, sub.x) - this.angle + Math.PI, 2 * Math.PI) - Math.PI
-if (Math.abs(diff) > 2.8) this.torque += 0.0002 * this.inertia * Math.random();
-}
-const angle = this.angle + Math.PI / 2;
-c = Math.cos(angle) * this.fireDir.x + Math.sin(angle) * this.fireDir.y;
-const threshold = 0.4;
-const turn = 0.00002 * this.inertia
-if (c > threshold) {
-this.torque += turn;
-} else if (c < -threshold) {
-this.torque -= turn;
-}
+this.flyTowardPlayer(0.00002 * speed)
@@ -53,28 +37 @@
-best = {
-x: null,
-y: null,
-dist2: Infinity,
-who: null,
... (24 more)
```

### index:if#4  (51 lines; C: if())
```diff
@@ -1,38 +1,11 @@
-if (b.inventory.length > 1 && !simulation.testing && !(tech.isGunChoice || tech.isGunCycle)) {
-switch (event.code) {
-case "Digit1":
-simulation.switchToGunInInventory(0);
-break
-case "Digit2":
-simulation.switchToGunInInventory(1);
-break
-case "Digit3":
-simulation.switchToGunInInventory(2);
-break
-case "Digit4":
-simulation.switchToGunInInventory(3);
-break
-case "Digit5":
-simulation.switchToGunInInventory(4);
-break
-case "Digit6":
-simulation.switchToGunInInventory(5);
-break
-case "Digit7":
-simulation.switchToGunInInventory(6);
-break
-case "Digit8":
-simulation.switchToGunInInventory(7);
-break
-case "Digit9":
-simulation.switchToGunInInventory(8);
-break
... (23 more)
```

### index:for  (50 lines; C: for())
```diff
@@ -3,0 +4,3 @@
+const bounds = domain[i].bounds;
+if (rayMaxX < bounds.min.x || bounds.max.x < rayMinX || rayMaxY < bounds.min.y || bounds.max.y < rayMinY) continue;
+if (domain[i].mob && !domain[i].alive) continue;
@@ -7,4 +10,13 @@
-results = simulation.checkLineIntersection(v1, v1End, vertices[j], vertices[j + 1]);
-if (results.onLine1 && results.onLine2) {
-const dx = v1.x - results.x;
-const dy = v1.y - results.y;
+const edgeX = vertices[j + 1].x - vertices[j].x;
+const edgeY = vertices[j + 1].y - vertices[j].y;
+const denominator = edgeY * rayX - edgeX * rayY;
+if (denominator !== 0) {
+const offsetY = v1.y - vertices[j].y;
+const offsetX = v1.x - vertices[j].x;
+const a = (edgeX * offsetY - edgeY * offsetX) / denominator;
+const b = (rayX * offsetY - rayY * offsetX) / denominator;
+if (!(a > 0 && a < 1 && b > 0 && b < 1)) continue;
+const x = v1.x + a * rayX;
+const y = v1.y + a * rayY;
+const dx = v1.x - x;
+const dy = v1.y - y;
@@ -12 +24 @@
-if (dist2 < best.dist2 && (!domain[i].mob || domain[i].alive)) {
+if (dist2 >= minHitDistance2 && dist2 < best.dist2) {
@@ -14,2 +26,2 @@
-x: results.x,
-y: results.y,
+x: x,
+y: y,
... (28 more)
```

### index:if#1  (50 lines; C: if())
```diff
@@ -1,49 +1 @@
-if (Object.keys(set).length !== 0) {
-openExperimentMenu();
-for (const property in set) {
-set[property] = set[property].replace(/%20/g, " ")
-set[property] = set[property].replace(/%27/g, "'")
-set[property] = set[property].replace(/%CE%A8/g, "Ψ")
-if (property === "field") {
-let found = false
-let index
-for (let i = 0; i < m.fieldUpgrades.length; i++) {
-if (set[property] === m.fieldUpgrades[i].name) {
-index = i;
-found = true;
-break;
-}
-}
-if (found) build.choosePowerUp(index, 'field')
-}
-if (property.substring(0, 3) === "gun") {
-let found = false
-let index
-for (let i = 0; i < b.guns.length; i++) {
-if (set[property] === b.guns[i].name) {
-index = i;
-found = true;
-break;
-}
-}
-if (found) build.choosePowerUp(index, 'gun')
... (21 more)
```

### spawn:snakeSpitBoss  (49 lines; C: spawnsnakeSpitBoss())
```diff
@@ -9 +9,2 @@
-me.accelMag = 0.0001 + 0.0004 * Math.sqrt(simulation.accelScale)
+me.accelMag = (0.0001 + 0.0004 * Math.sqrt(simulation.accelScale)) * spawn.fasterBoss(1.2)
+me.restTime = 150 * spawn.fasterBoss(0.6)
@@ -38 +39 @@
-} else if (this.cycle > 150) {
+} else if (this.cycle > this.restTime) {
@@ -51 +52 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -62,41 +63 @@
-angle -= 0.07
-let previousTailID = 0
-const nodes = Math.min(10 + Math.ceil(0.6 * simulation.difficulty), 60)
-for (let i = 0; i < nodes; ++i) {
-angle -= 0.1
-spawn.snakeBody(x + tailRadius * Math.cos(angle), y + tailRadius * Math.sin(angle), this.tier, i === 0 ? 25 : 20);
-if (i < 4) mob[mob.length - 1].snakeHeadID = me.id
-mob[mob.length - 1].previousTailID = previousTailID
-previousTailID = mob[mob.length - 1].id
-}
-const damping = 1
-const stiffness = 1
-this.constrain2AdjacentMobs(nodes, stiffness, false, damping);
-for (let i = mob.length - 1, len = i - nodes; i > len; i--) {
-if (i % 2) {
-mob[i].fill = "#778"
-} else {
-mob[i].fill = color1
-}
... (23 more)
```

### m:bulletsToBlocks  (49 lines; C: mbulletsToBlocks())
```diff
@@ -51,0 +52 @@
+if (tech.isLaserLens) b.guns[11].lens()
@@ -55 +55,0 @@
-b.guns[11].lens()
@@ -67,2 +67,2 @@
-if (!who.isInvulnerable && (m.coupling && m.fieldMode === 0) && bullet.length < 200) {
-for (let i = 0; i < m.coupling; i++) {
+if (!who.isInvulnerable && (m.coupling && m.fieldMode === 0) && b.shotCount() < 200) {
+for (let i = 0, len = Math.ceil(0.02 * m.coupling); i < len; i++) {
@@ -80,29 +80 @@
-Matter.Body.setVelocity(who, { x: 0.5 * who.velocity.x, y: 0.5 * who.velocity.y });
-if (who.isShielded) {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].id === who.shieldID) mob[i].damage(tech.deflectDmg * (tech.isBlockRadiation ? 6 : 2), true)
-}
-} else if (tech.isBlockRadiation) {
-if (who.isMobBullet) {
-who.damage(tech.deflectDmg * 3, true)
-} else {
-mobs.statusDoT(who, tech.deflectDmg * 0.42, 180)
-}
-} else {
-who.damage(tech.deflectDmg, true)
-}
-const step = 40
-ctx.beginPath();
-for (let i = 0, len = 0.5 * tech.deflectDmg; i < len; i++) {
-let x = m.pos.x - 20 * unit.x;
-let y = m.pos.y - 20 * unit.y;
-ctx.moveTo(x, y);
... (25 more)
```

### b:explosion  (49 lines; C: bexplosion())
```diff
@@ -1 +1 @@
-explosion(where, radius, color = "rgba(255,25,0,0.6)", reducedKnock = 1) {
+explosion(where, radius, color = "rgba(255,25,0,0.6)", reducedKnock = 1, isKnockbackOnly = false) {
@@ -13 +13 @@
-if (tech.isExplodeRadio) {
+if (tech.isExplodeRadio && !isKnockbackOnly) {
@@ -28 +28 @@
-m.takeDamage(tech.radioactiveDamage * 0.03 * (tech.isRadioactiveResistance ? 0.2 : 1) * spawn.dmgToPlayerByLevelsCleared());
+m.takeDamage((tech.isLaserPush ? 0.1 : 1) * tech.radioactiveDamage * 0.03 * (tech.isRadioactiveResistance ? 0.2 : 1) * spawn.dmgToPlayerByLevelsCleared());
@@ -37,3 +37,4 @@
-if (mob[i].shield) dmg *= 2.5
-if (Matter.Query.ray(map, mob[i].position, where).length > 0) dmg *= 0.5
-mobs.statusDoT(mob[i], dmg * damageScaler * 0.25, 240)
+let mobDmg = dmg
+if (mob[i].shield) mobDmg *= 2.5
+if (Matter.Query.rayAny(map, mob[i].position, where)) mobDmg *= 0.5
+mobs.statusDoT(mob[i], mobDmg * damageScaler * 0.25, 240)
@@ -47 +48 @@
-simulation.drawList.push({
+if (!isKnockbackOnly) simulation.drawList.push({
@@ -66 +67 @@
-m.energy -= 0.05
+if (!isKnockbackOnly) m.energy -= 0.05
@@ -71 +72 @@
-m.takeDamage(harm * spawn.dmgToPlayerByLevelsCleared());
+if (!isKnockbackOnly) m.takeDamage(harm * (tech.isLaserPush ? 0.1 : 1) * spawn.dmgToPlayerByLevelsCleared());
@@ -90 +91 @@
-if (tech.isBlockExplode && !body[i].isInvulnerable) {
+if (!isKnockbackOnly && tech.isBlockExplode && !body[i].isInvulnerable && !body[i].isImmutable) {
@@ -98,3 +99,12 @@
... (31 more)
```

### index:switch#1  (49 lines; C: none found)
```diff
@@ -12,0 +13 @@
+if (!event.repeat) input.upPressCycle = m.cycle
@@ -34,0 +36 @@
+if (document.getElementById("pause-grid-left").style.display === "none") {
@@ -35,0 +38,3 @@
+} else {
+build.unPauseGrid()
+}
@@ -42,5 +47 @@
-if (document.fullscreenElement && !simulation.onTitlePage && !build.isExperimentSelection && !simulation.isChoosing) {
-canvas.requestPointerLock();
-mouseMove.isPointerLocked = true
-mouseMove.reset()
-}
+mouseMove.lock()
@@ -52,5 +53 @@
-if (document.fullscreenElement) {
-document.exitPointerLock();
-mouseMove.isPointerLocked = false
-mouseMove.reset()
-}
+mouseMove.unlock()
@@ -60,7 +57,3 @@
-case input.key.fullscreen:
-const hasPointerLock = () => {
-return 'pointerLockElement' in document ||
-'mozPointerLockElement' in document ||
-'webkitPointerLockElement' in document;
-};
-if (document.activeElement !== document.getElementById('sort-input') && hasPointerLock()) {
... (32 more)
```

### spawn:slasher5  (48 lines; C: spawnslasher5())
```diff
@@ -7 +7 @@
-me.accelMag = 0.0006
+me.accelMag = 0.0006 * spawn.fasterMobs(1.2)
@@ -13,0 +14 @@
+const loopSpeed = 1 / spawn.fasterMobs(0.6)
@@ -27 +28 @@
-this.swords[i].cycle++
+this.swords[i].cycle += loopSpeed
@@ -38,0 +40 @@
+let best
@@ -125,3 +127,3 @@
-this.distanceToPlayer2() < seeDistance2 &&
-Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 &&
-Matter.Query.ray(body, this.position, this.playerPosRandomY()).length === 0
+Vector.magnitudeSquared(Vector.sub(this.playerTarget(), this.position)) < seeDistance2 &&
+!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) &&
+!Matter.Query.rayAny(body, this.position, this.playerPosRandomY())
@@ -131 +133 @@
-const D = Vector.magnitudeSquared(Vector.sub({ x: this.vertices[i].x, y: this.vertices[i].y }, m.pos))
+const D = Vector.magnitudeSquared(Vector.sub({ x: this.vertices[i].x, y: this.vertices[i].y }, this.playerTarget()))
@@ -143 +145 @@
-const playerVector = Vector.sub(this.position, m.pos)
+const playerVector = Vector.sub(this.position, this.playerTarget())
@@ -162,31 +164 @@
-me.laserSpear = function (where, angle) {
-best = { x: null, y: null, dist2: Infinity, who: null, v1: null, v2: null };
-const look = { x: where.x + this.swordRadius * Math.cos(angle), y: where.y + this.swordRadius * Math.sin(angle) };
-best = vertexCollision(where, look, [map, body, [playerBody, playerHead]]);
-if (best.who && (best.who === playerBody || best.who === playerHead)) {
-this.swordRadiusGrowRate = 1 / this.swordRadiusGrowRateInitial
... (26 more)
```

### b:superBall  (48 lines; C: bsuperBall())
```diff
@@ -5 +5 @@
-gravity *= 6
+gravity *= 4
@@ -42 +42 @@
-this.force.y += this.mass * 0.001;
+this.force.y += this.mass * gravity;
@@ -60,0 +61,34 @@
+if (tech.isBallCleave) {
+bullet[me].cleaveCheck = function () {
+const hits = Matter.Query.collides(this, body)
+for (let i = 0; i < hits.length; i++) {
+const who = (hits[i].bodyA === this ? hits[i].bodyB : hits[i].bodyA).parent
+const index = body.indexOf(who)
+if (
+(who.collisionFilter.mask & this.collisionFilter.category) && index !== -1 && !(who.cleaveCycle > simulation.cycle) &&
+!who.isNotHoldable && !who.isInvulnerable && !who.isImmutable && !who.isStatic
+) {
+const balls = (where, mass) => {
+let num = Math.min(5, Math.max(1, Math.floor(Math.sqrt(mass / 0.9) + 0.001)))
+if (tech.oneSuperBall) num = Math.max(1, Math.round(num / 3))
+if (b.shotCount() < 300) b.targetedBall(where, num)
+}
+if (who.isCleaved) {
+if (who === m.holdingTarget) m.drop()
+Matter.Composite.remove(engine.world, who);
+body.splice(index, 1);
+balls(who.position, who.mass)
+} else if (b.cleaveBlock(who, this.position)) {
+balls(this.position, who.mass)
+}
... (25 more)
```

### spawn:slasher4  (46 lines; C: spawnslasher4())
```diff
@@ -7 +7 @@
-me.accelMag = 0.0004 * simulation.accelScale;
+me.accelMag = 0.0004 * simulation.accelScale * spawn.fasterMobs(1.2);
@@ -11 +11 @@
-me.delay = 110 * simulation.CDScale;
+me.delay = 110 * simulation.CDScale * spawn.fasterMobs(0.6);
@@ -37,3 +37,3 @@
-this.distanceToPlayer2() < seeDistance2 &&
-Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 &&
-Matter.Query.ray(body, this.position, this.playerPosRandomY()).length === 0
+Vector.magnitudeSquared(Vector.sub(this.playerTarget(), this.position)) < seeDistance2 &&
+!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) &&
+!Matter.Query.rayAny(body, this.position, this.playerPosRandomY())
@@ -43 +43 @@
-const D = Vector.magnitudeSquared(Vector.sub({ x: this.vertices[i].x, y: this.vertices[i].y }, m.pos))
+const D = Vector.magnitudeSquared(Vector.sub({ x: this.vertices[i].x, y: this.vertices[i].y }, this.playerTarget()))
@@ -55 +55 @@
-const playerVector = Vector.sub(this.position, m.pos)
+const playerVector = Vector.sub(this.position, this.playerTarget())
@@ -78,31 +78 @@
-me.laserSpear = function (where, angle) {
-best = { x: null, y: null, dist2: Infinity, who: null, v1: null, v2: null };
-const look = { x: where.x + this.swordRadius * Math.cos(angle), y: where.y + this.swordRadius * Math.sin(angle) };
-best = vertexCollision(where, look, [map, body, [playerBody, playerHead]]);
-if (best.who && (best.who === playerBody || best.who === playerHead)) {
-this.swordRadiusGrowRate = 1 / this.swordRadiusGrowRateInitial
-if (m.immuneCycle < m.cycle) {
-m.immuneCycle = m.cycle + m.collisionImmuneCycles + 60;
-m.takeDamage(this.swordDamage);
-simulation.drawList.push({
... (22 more)
```

### level:wind  (46 lines; C: levelwind())
```diff
@@ -7,0 +8 @@
+isFloat: isFloat,
@@ -11,2 +12 @@
-let hit = Matter.Query.ray([player], this.a, this.b, height)
-if (hit.length) {
+if (Matter.Query.rayAny([player], this.a, this.b, height)) {
@@ -15 +15,2 @@
-if (isFloat && player.velocity.y < 0.01) player.force.y -= 1.02 * player.mass * simulation.g
+if (this.isFloat) player.force.y -= 1.05 * player.mass * simulation.g
+if (player.speed > 30) Matter.Body.setVelocity(player, Vector.mult(player.velocity, 0.97));
@@ -17 +18 @@
-hit = Matter.Query.ray(body, this.a, this.b, height)
+let hit = Matter.Query.ray(body, this.a, this.b, height)
@@ -21,5 +22,2 @@
-}
-hit = Matter.Query.ray(bullet, this.a, this.b, height)
-for (let i = 0; i < hit.length; i++) {
-hit[i].body.force.x += this.velocity.x * hit[i].body.mass * 0.5
-hit[i].body.force.y += this.velocity.y * hit[i].body.mass * 0.5
+if (this.isFloat) hit[i].body.force.y -= 1.05 * hit[i].body.mass * simulation.g
+if (hit[i].body.speed > 30) Matter.Body.setVelocity(hit[i].body, Vector.mult(hit[i].body.velocity, 0.97));
@@ -34,2 +32,6 @@
-hit[i].body.force.x += this.velocity.x * hit[i].body.mass * 0.5
-hit[i].body.force.y += this.velocity.y * hit[i].body.mass * 0.5
+hit[i].body.force.x += this.velocity.x * hit[i].body.mass * 1
+hit[i].body.force.y += this.velocity.y * hit[i].body.mass * 1
+if (this.isFloat) {
+hit[i].body.force.y -= 1.08 * hit[i].body.mass * simulation.g
+hit[i].body.force.x += 0.001 * (Math.random() - 0.5) * hit[i].body.mass
+}
... (24 more)
```

### powerUps:spawn  (45 lines; C: powerupsspawn())
```diff
@@ -4 +4,2 @@
-name = 'boost'
+const items = ["coupling", "boost", "Casimir", "research", "heal", "qubit"]
+name = items[Math.floor(Math.random() * items.length)]
@@ -11,11 +12 @@
-if (tech.isGUT) {
-if (name === "field" || name === "gun") {
-size = powerUps["coupling"].size()
-powerUps.directSpawn(x - 10, y + 10, "coupling", moving, size, true)
-powerUps.directSpawn(x + 10, y + 10, "coupling", moving, size, true)
-powerUps.directSpawn(x - 10, y - 10, "coupling", moving, size, true)
-powerUps.directSpawn(x + 10, y - 10, "coupling", moving, size, true)
-powerUps.directSpawn(x, y, "coupling", moving, size, true)
-powerUps.directSpawn(x + 5, y + 20, "coupling", moving, size, true)
-powerUps.directSpawn(x, y - 20, "coupling", moving, size, true)
-powerUps.directSpawn(x - 20, y, "coupling", moving, size, true)
+const onDuplicate = () => {
@@ -24 +15 @@
-for (let i = 0; i < 3; i++)simulation.energyGenGraphic()
+for (let i = 0; i < 3; i++) simulation.energyGenGraphic()
@@ -26 +17,7 @@
-} else if (name === "coupling") {
+}
+if (tech.isGUT && (name === "field" || name === "gun")) {
+size = powerUps.coupling.size()
+const spots = [[-10, 10], [10, 10], [-10, -10], [10, -10], [0, 0], [5, 20], [0, -20], [-20, 0]]
+for (const [dx, dy] of spots) powerUps.directSpawn(x + dx, y + dy, "coupling", moving, size, true)
+onDuplicate()
+} else if (tech.isGUT && name === "coupling") {
@@ -29,4 +26 @@
... (21 more)
```

### index:reset#1  (45 lines; C: techreset())
```diff
@@ -2,7 +2,13 @@
-input.fire = false
-input.field = false
-input.up = false
-input.down = false
-input.left = false
-input.fire = false
-input.right = false
+if (simulation.isInvertedVertical) {
+if (mouseMove.isPointerLocked) {
+mouseMove.active = mouseMove.invertedPointerLocked
+} else {
+mouseMove.active = mouseMove.inverted
+}
+} else {
+if (mouseMove.isPointerLocked) {
+mouseMove.active = mouseMove.pointerLocked
+} else {
+mouseMove.active = mouseMove.default
+}
+}
@@ -10,13 +16,12 @@
-key: {
-fire: "KeyF",
-field: "Space",
-up: "KeyW",
-down: "KeyS",
-left: "KeyA",
-right: "KeyD",
-pause: "KeyP",
... (17 more)
```

### spawn:tetherBoss4  (44 lines; C: spawntetherBoss4())
```diff
@@ -13 +13 @@
-me.accelMag = 0.005
+me.accelMag = 0.005 * spawn.fasterBoss(1.2)
@@ -23 +23 @@
-setTimeout(() => { spawn.spawnOrbitals(me, radius + 50 + 200 * Math.random()) }, 100);
+spawn.afterDelay(6, () => { if (me.alive) spawn.spawnOrbitals(me, radius + 50 + 200 * Math.random()) });
@@ -27 +27 @@
-me.babies(0.05 * simulation.difficulty + 1)
+me.spawnBabies(0.05 * simulation.difficulty + 1, "flutter", 9)
@@ -29,25 +28,0 @@
-me.babies = function (len) {
-const delay = Math.max(3, Math.floor(15 - len / 2))
-let i = 0
-let spawnFlutters = () => {
-if (i < len) {
-if (!(simulation.cycle % delay) && !simulation.paused && !simulation.isChoosing && m.alive) {
-const unit = Vector.normalise(Vector.sub(player.position, this.position))
-const velocity = Vector.mult(unit, 10 + 10 * Math.random())
-const where = Vector.add(this.position, Vector.mult(unit, radius * 1.2))
-spawn.allowShields = false
-spawn.flutter(where.x, where.y, Math.floor(9 + 8 * Math.random()))
-const who = mob[mob.length - 1]
-who.tier = 4
-Matter.Body.setDensity(who, 0.002);
-Matter.Body.setVelocity(who, velocity);
-Matter.Body.setAngle(who, Math.atan2(velocity.y, velocity.x))
-this.alertNearByMobs();
-spawn.allowShields = true
-i++
-}
... (21 more)
```

### powerUps:choose  (44 lines; C: powerupschoose())
```diff
@@ -10,28 +10 @@
-if (tech.isExtraGunTech && b.inventory.length) {
-const gunIndex = b.inventory.length - 1
-const gunTechPool = []
-for (let j = 0, len = tech.tech.length; j < len; j++) {
-const originalActiveGunIndex = b.activeGun
-b.activeGun = b.inventory[gunIndex]
-if (tech.tech[j].isGunTech && tech.tech[j].allowed() && !tech.tech[j].isJunk && !tech.tech[j].isBadRandomOption && tech.tech[j].count < tech.tech[j].maxCount) 
-const regex = tech.tech[j].requires.search(b.guns[b.inventory[gunIndex]].name)
-const not = tech.tech[j].requires.search(' not ')
-if (regex !== -1 && (not === -1 || not > regex)) gunTechPool.push(j)
-}
-b.activeGun = originalActiveGunIndex
-if (!b.guns[b.activeGun].have) {
-if (b.inventory.length === 0) {
-b.activeGun = null
-} else {
-b.activeGun = b.inventory[0]
-}
-b.inventoryGun = 0;
-}
-}
-if (gunTechPool.length) {
-const index = Math.floor(Math.random() * gunTechPool.length)
-simulation.inGameConsole(`<span class='color-var'>tech</span>.giveTech("<strong class='color-text'>${tech.tech[gunTechPool[index]].name}</strong>")`, 360)
-tech.giveTech(gunTechPool[index])
-simulation.boldActiveGunHUD();
-}
-}
+if (tech.isExtraGunTech && b.inventory.length) tech.giveRandomGunTech(b.inventory[b.inventory.length - 1])
... (18 more)
```

### tech:scale invariance  (43 lines; C: techList "scale invariance")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin)
@@ -11,0 +12 @@
+tech.isScaleInvariance = true
@@ -13,13 +13,0 @@
-if (tech.isBijection) {
-if (player.scale === 0.5) {
-m.damageReduction /= 0.7
-} else if (player.scale === 2) {
-m.damageDone /= 3
-}
-const mass = player.mass
-Matter.Body.scale(player, 1 / player.scale, 1 / player.scale);
-Matter.Body.setMass(player, mass);
-Matter.Body.setInertia(player, Infinity);
-player.scale = 1
-m.skin.scaleInvariance2();
-}
@@ -29,22 +17 @@
-if (tech.isBijection) {
-if (player.scale === 0.5) {
-m.damageReduction /= 0.5
-} else if (player.scale === 3) {
-m.damageDone /= 6
-}
-} else {
-if (player.scale === 0.5) {
... (18 more)
```

### spawn:randomMobByLevelsCleared  (43 lines; C: spawnrandomMobByLevelsCleared())
```diff
@@ -1,4 +1,4 @@
-randomMobByLevelsCleared(x, y) {
-if (level.levelsCleared > 13) {
-const pick = spawn.fullPickList[Math.floor(Math.random() * spawn.fullPickList.length)]
-spawn[pick](x, y);
+randomMobByLevelsCleared(x, y, theme = "", tier = spawn.mobTierSpawnOrder[Math.min(level.levelsCleared, 13)]) {
+let pickFrom
+if (level.levelsCleared > 13 && simulation.difficultyOptions.isMobTier23) {
+pickFrom = spawn.fullPickList
@@ -6,2 +6,6 @@
-const t = spawn.mobTierSpawnOrder[level.levelsCleared]
-const pickFrom = spawn.tier[t]
+pickFrom = spawn.tier[tier]
+}
+if (theme) {
+const themed = pickFrom.filter(name => name.includes(theme))
+if (themed.length) pickFrom = themed
+}
@@ -10 +13,0 @@
-}
@@ -12,26 +14,0 @@
-/* spawn chance rework
-how to randomize the order of the mobs spawned in the level
-combine chance to spawn with level cap
-max mobs code:
-mobs.length < 3*Math.log(level.levelsCleared)+simulation.difficultyMode
-spawn chance code: (ignores chance parameter)
-Math.random() < 1/math.sqrt(mob.length) + 0.05*simulation.difficultyMode
-scales with
-simulation.difficultyMode 1-7
... (17 more)
```

### spawn:fabricatorBoss  (43 lines; C: spawnfabricatorBoss())
```diff
@@ -8,2 +7,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
@@ -11,3 +9,2 @@
-me.invulnerableCount = 0
-me.accelMag = 0.0003;
-me.fireFreq = 240
+me.accelMag = 0.0003 * spawn.fasterBoss(1.2);
+me.fireFreq = Math.floor(240 * spawn.fasterBoss(0.6))
@@ -20 +17 @@
-me.onDeath = function () {
+me.grenadeRing = function () {
@@ -23,2 +19,0 @@
-const who = mob[mob.length - 1]
-const speed = 7;
@@ -26 +21 @@
-Matter.Body.setVelocity(who, { x: speed * Math.cos(angle), y: speed * Math.sin(angle) });
+Matter.Body.setVelocity(mob[mob.length - 1], { x: 7 * Math.cos(angle), y: 7 * Math.sin(angle) });
@@ -27,0 +23,3 @@
+}
+me.onDeath = function () {
+this.grenadeRing()
@@ -34,10 +32,2 @@
-this.invulnerableCount = 60 + simulation.difficultyMode * 10
-this.isInvulnerable = true
-this.damageReduction = 0
-for (let i = 0, len = 6; i < len; i++) {
-spawn.grenade(this.position.x, this.position.y, this.tier);
-const who = mob[mob.length - 1]
-const speed = 7;
... (21 more)
```

### spawn:tetherBoss  (43 lines; C: spawntetherBoss())
```diff
@@ -12 +12 @@
-me.accelMag = 0.0012 + 0.0013 * simulation.accelScale;
+me.accelMag = (0.0012 + 0.0013 * simulation.accelScale) * spawn.fasterBoss(1.2);
@@ -22 +22 @@
-setTimeout(() => { spawn.spawnOrbitals(me, radius + 50 + 200 * Math.random()) }, 100);
+spawn.afterDelay(6, () => { if (me.alive) spawn.spawnOrbitals(me, radius + 50 + 200 * Math.random()) });
@@ -26 +26 @@
-me.babies(0.05 * simulation.difficulty + 1)
+me.spawnBabies(0.05 * simulation.difficulty + 1, "flutter", 9)
@@ -28,24 +27,0 @@
-me.babies = function (len) {
-const delay = Math.max(3, Math.floor(15 - len / 2))
-let i = 0
-let spawnFlutters = () => {
-if (i < len) {
-if (!(simulation.cycle % delay) && !simulation.paused && !simulation.isChoosing && m.alive) {
-const unit = Vector.normalise(Vector.sub(player.position, this.position))
-const velocity = Vector.mult(unit, 10 + 10 * Math.random())
-const where = Vector.add(this.position, Vector.mult(unit, radius * 1.2))
-spawn.allowShields = false
-spawn.flutter(where.x, where.y, Math.floor(9 + 8 * Math.random()))
-const who = mob[mob.length - 1]
-Matter.Body.setDensity(who, 0.01);
-Matter.Body.setVelocity(who, velocity);
-Matter.Body.setAngle(who, Math.atan2(velocity.y, velocity.x))
-this.alertNearByMobs();
-spawn.allowShields = true
-i++
-}
-requestAnimationFrame(spawnFlutters);
... (20 more)
```

### tech:applied science  (41 lines; C: techList "applied science")
```diff
@@ -12,40 +12 @@
-const delay = 30
-let i = (b.inventory.length) * delay
-let gunIndex = -1
-let cycle = () => {
-if (i > 0) {
-if (m.alive) requestAnimationFrame(cycle);
-if (!simulation.paused && !simulation.isChoosing) {
-i--
-if (!(i % delay)) {
-gunIndex++
-const gunTechPool = []
-for (let j = 0, len = tech.tech.length; j < len; j++) {
-const originalActiveGunIndex = b.activeGun
-b.activeGun = b.inventory[gunIndex]
-if (tech.tech[j].isGunTech && tech.tech[j].allowed() && !tech.tech[j].isJunk && !tech.tech[j].isBadRandomOption && tech.tech[j].count < tech.tech[j].maxCount) 
-const regex = tech.tech[j].requires.search(b.guns[b.inventory[gunIndex]].name)
-const not = tech.tech[j].requires.search(' not ')
-if (regex !== -1 && (not === -1 || not > regex)) gunTechPool.push(j)
-}
-b.activeGun = originalActiveGunIndex
-if (!b.guns[b.activeGun].have) {
-if (b.inventory.length === 0) {
-b.activeGun = null
-} else {
-b.activeGun = b.inventory[0]
-}
-b.inventoryGun = 0;
-}
-}
... (12 more)
```

### spawn:dragonFlyBoss  (41 lines; C: spawndragonFlyBoss())
```diff
@@ -12 +12 @@
-me.accelMag = 0.00055
+me.accelMag = 0.00055 * spawn.fasterBoss(1.2)
@@ -32 +32 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -52,7 +52 @@
-angle -= 0.07
-let previousTailID = 0
-const nodes = Math.min(10 + Math.ceil(0.6 * simulation.difficulty), 60)
-for (let i = 0; i < nodes; ++i) {
-angle -= 0.1
-spawn.snakeBody(x + tailRadius * Math.cos(angle), y + tailRadius * Math.sin(angle), this.tier, i === 0 ? 25 : 20);
-const who = mob[mob.length - 1]
+spawn.snakeTail(me, x, y, angle, tailRadius, (who, i) => {
@@ -61 +54,0 @@
-if (i < 4) who.snakeHeadID = me.id
@@ -63,27 +56 @@
-who.previousTailID = previousTailID
-previousTailID = who.id
-}
-const damping = 1
-const stiffness = 1
-this.constrain2AdjacentMobs(nodes, stiffness, false, damping);
-consBB[consBB.length] = Constraint.create({
-bodyA: mob[mob.length - nodes],
-bodyB: mob[mob.length - 1 - nodes],
-stiffness: stiffness,
-damping: damping
-});
... (16 more)
```

### index:reset  (41 lines; C: techreset())
```diff
@@ -2,20 +2,8 @@
-build.isExperimentSelection = true;
-build.isExperimentRun = true;
-simulation.startGame(true);
-build.isExperimentSelection = true;
-build.isExperimentRun = true;
-simulation.paused = true;
-powerUps.totalUsed = 0
-b.inventory = [];
-for (let i = 0, len = b.guns.length; i < len; ++i) {
-b.guns[i].count = 0;
-b.guns[i].have = false;
-if (b.guns[i].ammo != Infinity) b.guns[i].ammo = 0;
-}
-b.activeGun = null;
-b.inventoryGun = 0;
-simulation.makeGunHUD();
-tech.resetAllTech();
-build.populateGrid();
-document.getElementById("field-0").classList.add("build-field-selected");
-document.getElementById("experiment-grid").style.display = "grid"
+input.fire = false
+input.field = false
+input.up = false
+input.upPressCycle = -Infinity
+input.down = false
+input.left = false
+input.fire = false
+input.right = false
@@ -22,0 +11,13 @@
... (13 more)
```

### tech:bijection  (40 lines; C: techList "bijection")
```diff
@@ -8 +8 @@
-return player.scale !== 1
+return tech.isScaleInvariance
@@ -13,11 +13 @@
-if (player.scale === 0.5) {
-m.damageReduction /= 0.7
-} else if (player.scale === 2) {
-m.damageDone /= 3
-}
-const mass = player.mass
-Matter.Body.scale(player, 1 / player.scale, 1 / player.scale);
-Matter.Body.setMass(player, mass);
-Matter.Body.setInertia(player, Infinity);
-player.scale = 1
-m.skin.scaleInvariance2();
+if (tech.isScaleInvariance) m.skin.scaleInvariance()
@@ -27,25 +17 @@
-if (this.count) {
-if (player.scale === 0.5) {
-m.damageReduction /= 0.5
-} else if (player.scale === 3) {
-m.damageDone /= 6
-}
-const mass = player.mass
-Matter.Body.scale(player, 2 / player.scale, 2 / player.scale);
-Matter.Body.setMass(player, mass);
-Matter.Body.setInertia(player, Infinity);
-player.scale = 2
-playerBody.vertices[6].y += 40
-playerBody.vertices[3].y += 40
... (13 more)
```

### spawn:softBody  (40 lines; C: spawnsoftBody())
```diff
@@ -29,28 +29 @@
-me.onDeath = function () {
-this.isSoftBoss = false;
-let count = 0
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) count++
-}
-if (count < 3) {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) {
-mob[i].onDeath = () => { }
-mob[i].isDropPowerUp = false
-mob[i].death()
-}
-}
-powerUps.spawnBossPowerUp(this.position.x, this.position.y)
-}
-requestAnimationFrame(() => {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID && (mob[i].col === this.col + 1 || mob[i].col === this.col + 2 || mob[i].col === this.col + 3)) {
-mob[i].isInvulnerable = false
-mob[i].damageReduction = mob[i].damageReductionMemory
-}
-if (mob[i].isSoftBoss && mob[i].softID === this.softID && mob[i].col === this.col - 1) {
-mob[i].isDecay = true
-}
-}
-})
-}
+me.onDeath = function () { spawn.softSegmentDeath(this) }
... (12 more)
```

### spawn:softFlutter  (40 lines; C: spawnsoftFlutter())
```diff
@@ -30,28 +30 @@
-me.onDeath = function () {
-this.isSoftBoss = false;
-let count = 0
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) count++
-}
-if (count < 3) {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID) {
-mob[i].onDeath = () => { }
-mob[i].isDropPowerUp = false
-mob[i].death()
-}
-}
-powerUps.spawnBossPowerUp(this.position.x, this.position.y)
-}
-requestAnimationFrame(() => {
-for (let i = 0, len = mob.length; i < len; i++) {
-if (mob[i].isSoftBoss && mob[i].softID === this.softID && (mob[i].col === this.col + 1 || mob[i].col === this.col + 2 || mob[i].col === this.col + 2)) {
-mob[i].isInvulnerable = false
-mob[i].damageReduction = mob[i].damageReductionMemory
-}
-if (mob[i].isSoftBoss && mob[i].softID === this.softID && mob[i].col === this.col - 1) {
-mob[i].isDecay = true
-}
-}
-})
-}
+me.onDeath = function () { spawn.softSegmentDeath(this) }
... (12 more)
```

### spawn:quasarBoss  (40 lines; C: spawnquasarBoss())
```diff
@@ -6,9 +6 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: { x: me.position.x, y: me.position.y },
-bodyB: me,
-stiffness: 0.0001,
-damping: 0.3
-});
-Composite.add(engine.world, me.constraint);
-}, 2000);
+spawn.fixInPlace(me, 0.0001, 0.3, 120)
@@ -24 +16 @@
-me.fireDelay = 110
+me.fireDelay = 110 * spawn.fasterBoss(0.5)
@@ -28,2 +19,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
@@ -31 +20,0 @@
-me.invulnerableCount = 0
@@ -41,3 +30 @@
-this.invulnerableCount = 90
-this.isInvulnerable = true
-this.damageReduction = 0
+mobs.statusInvincible(this, 90)
@@ -50,0 +38 @@
+let unit
@@ -53,15 +40,0 @@
-if (this.isInvulnerable) {
-this.invulnerableCount--
-if (this.invulnerableCount < 0) {
... (20 more)
```

### b:foam  (40 lines; C: bfoam())
```diff
@@ -1,0 +2 @@
+if (tech.isFoamBubble) return b.bubble(position, velocity, radius)
@@ -29,0 +31 @@
+isLaminar: false,
@@ -32,0 +35 @@
+if (this.isLaminar) b.laminarPush(who, this.velocity)
@@ -35,2 +38,4 @@
-} else if (Matter.Query.collides(this, [who]).length > 0) {
-const normal = Matter.Query.collides(this, [who])[0].normal
+} else {
+const collisions = Matter.Query.collides(this, [who])
+if (collisions.length > 0) {
+const normal = collisions[0].normal
@@ -39,0 +45 @@
+}
@@ -58 +64 @@
-if (Math.random() < 0.3) b.isoWave360Solo(this.position, 400 * Math.sqrt(tech.bulletsLastLonger), tech.waveBeamSpeed)
+if (Math.random() < 0.3) b.isoWave360Solo(this.position, 50 * Math.sqrt(tech.bulletsLastLonger))
@@ -62 +68 @@
-if (m.immuneCycle < m.cycle) m.energy += 0.13
+m.addEnergy(0.13)
@@ -66,0 +73 @@
+isProjectile: true,
@@ -94,2 +101,3 @@
-Matter.Body.scale(this, this.scale, this.scale);
-this.radius *= this.scale;
+const SCALE = tech.isFoamAdhesive ? Math.sqrt(this.scale) : this.scale;
+Matter.Body.scale(this, SCALE, SCALE);
+this.radius *= SCALE;
@@ -98,0 +107 @@
... (30 more)
```

### spawn:blockMob  (39 lines; C: spawnblockMob())
```diff
@@ -5 +5 @@
-const sideLength = Vector.magnitude(Vector.sub(host.vertices[0], host.vertices[1])) + Vector.magnitude(Vector.sub(host.vertices[1], host.vertices[2])) / 2
+const sideLength = (Vector.magnitude(Vector.sub(host.vertices[0], host.vertices[1])) + Vector.magnitude(Vector.sub(host.vertices[1], host.vertices[2]))) / 2
@@ -15 +15 @@
-me.accelMag = 0.0003 * Math.sqrt(simulation.accelScale);
+me.accelMag = 0.0003 * Math.sqrt(simulation.accelScale) * spawn.fasterMobs(1.2);
@@ -21,34 +21 @@
-if (isIce) {
-simulation.ephemera.push({
-count: 200,
-position: {
-x: this.position.x,
-y: this.position.y
-},
-level: level.levelsCleared,
-radius: 130,
-do() {
-this.count--
-if (this.count < 0 || this.level !== level.levelsCleared) simulation.removeEphemera(this);
-this.radius *= 0.99
-if (Vector.magnitude(Vector.sub(player.position, this.position)) < this.radius + 40) {
-Matter.Body.setVelocity(player, { x: 0.7 * player.velocity.x, y: 0.94 * player.velocity.y });
-ctx.beginPath();
-ctx.arc(m.pos.x, m.pos.y, 34, 0, 2 * Math.PI);
-ctx.strokeStyle = `rgba(0,0,255,0.2)`;
-ctx.lineWidth = 8
-ctx.stroke();
-if (m.immuneCycle < m.cycle) m.takeDamage(0.00023 * spawn.dmgToPlayerByLevelsCleared());
-}
-for (let i = 0; i < bullet.length; i++) {
... (12 more)
```

### index:if#20  (39 lines; C: if())
```diff
@@ -1,2 +1,2 @@
-if (localSettings.techHistory === undefined) {
-localSettings.techHistory = []
+if (!["youtube", "spotify", "apple"].includes(localSettings.musicService)) {
+localSettings.musicService = "youtube"
@@ -5,35 +4,0 @@
-} else {
-console.log('setting default localSettings')
-const isAllowed = localSettings.isAllowed
-localSettings = {
-banList: "",
-isAllowed: isAllowed,
-personalSeeds: [],
-isJunkExperiment: false,
-isCommunityMaps: false,
-difficultyMode: '2',
-difficultyCompleted: [null, false, false, false, false, false, false, false],
-fpsCapDefault: 'max',
-runCount: 0,
-isTrainingNotAttempted: true,
-levelsClearedLastGame: 0,
-loreCount: 0,
-isLoreDoesNotNeedReset: false,
-isHuman: false,
-key: undefined,
-isHideHUD: false,
-showDmgNumbers: false,
-pauseMenuDetailsOpen: [true, false, false, true],
-techHistory: [],
-};
... (11 more)
```

### level:doorMap  (38 lines; C: leveldoorMap())
```diff
@@ -21 +21 @@
-Matter.Query.collides(this, body).length < 2 &&
+Matter.Query.collides(this, body).length === 0 &&
@@ -24,8 +24,2 @@
-const position = {
-x: this.position.x,
-y: this.position.y + speed
-}
-Matter.Body.setPosition(this, position)
-if (isSetPaths) {
-simulation.draw.setPaths()
-simulation.draw.lineOfSightPrecalculation()
+this.moveTo(Math.min(y, this.position.y + speed))
+if (isSetPaths) simulation.draw.requestMapPathRebuild()
@@ -34,11 +28,3 @@
-}
-} else {
-if (this.position.y > y - distance) {
-const position = {
-x: this.position.x,
-y: this.position.y - speed
-}
-Matter.Body.setPosition(this, position)
-if (isSetPaths) {
-simulation.draw.setPaths()
-simulation.draw.lineOfSightPrecalculation()
+} else if (this.position.y > y - distance) {
+this.moveTo(Math.max(y - distance, this.position.y - speed))
+if (isSetPaths) simulation.draw.requestMapPathRebuild()
@@ -46,0 +33,7 @@
... (14 more)
```

### level:transport  (38 lines; C: leveltransport())
```diff
@@ -17 +17 @@
-force: force,
+pushForce: force,
@@ -21,23 +21 @@
-const touchingPlayer = Matter.Query.collides(this, [jumpSensor])
-if (touchingPlayer.length) {
-m.moverX = this.VxGoal
-if ((this.VxGoal > 0 && player.velocity.x < this.VxGoal) || (this.VxGoal < 0 && player.velocity.x > this.VxGoal)) {
-player.force.x += this.force * player.mass
-}
-m.Vx = player.velocity.x - this.VxGoal
-}
-let pushBlock = (who) => {
-if (!who.isMover) {
-if ((this.VxGoal > 0 && who.velocity.x < this.VxGoal) || (this.VxGoal < 0 && who.velocity.x > this.VxGoal)) {
-who.force.x += this.force * who.mass
-}
-const stoppingFriction = 0.5
-Matter.Body.setVelocity(who, { x: this.VxGoal * (1 - stoppingFriction) + who.velocity.x * stoppingFriction, y: who.velocity.y });
-Matter.Body.setAngularVelocity(who, who.angularVelocity * 0.8)
-}
-}
-const blocks = Matter.Query.collides(this, body)
-for (let i = 0; i < blocks.length; i++) {
-pushBlock(blocks[i].bodyA)
-pushBlock(blocks[i].bodyB)
-}
+level.pushRiders(this, 0.8)
@@ -58,2 +36,2 @@
-this.force = Math.abs(this.force)
... (14 more)
```

### spawn:laserLayerBoss  (37 lines; C: spawnlaserLayerBoss())
```diff
@@ -12 +12,2 @@
-me.accelMag = 0.0001 * simulation.accelScale;
+me.accelMag = 0.0001 * simulation.accelScale * spawn.fasterBoss(1.3);
+me.cycleSpeed = spawn.fasterBoss(1.5)
@@ -19,2 +19,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
@@ -22 +20,0 @@
-me.invulnerableCount = 0
@@ -27,3 +25 @@
-this.invulnerableCount = 90
-this.isInvulnerable = true
-this.damageReduction = 0
+mobs.statusInvincible(this, 90)
@@ -76,0 +73 @@
+const rayWalls = tech.isRay && m.fieldMode === 2 ? m.fieldUpgrades[2].rayWalls() : []
@@ -78 +75 @@
-let best = vertexCollision(this.laserArray[i].a, this.laserArray[i].b, m.isCloak ? [body] : [body, [playerBody, playerHead]]);
+let best = vertexCollision(this.laserArray[i].a, this.laserArray[i].b, m.isCloak ? [body, rayWalls] : [body, rayWalls, [playerBody, playerHead]]);
@@ -92 +89,2 @@
-if (this.distanceToPlayer < 1000) {
+i--
+if (this.distanceToPlayer() < 1000) {
@@ -98 +96 @@
-} else if (best.who && best.who.classType === "body") {
+} else if (best.who && (best.who.classType === "body" || best.who.isRay)) {
@@ -118 +116 @@
-this.laserArray[i].fade += 0.007
+this.laserArray[i].fade += 0.007 * this.cycleSpeed
@@ -151 +149 @@
... (18 more)
```

### spawn:grenadier  (37 lines; C: spawngrenadier())
```diff
@@ -10 +10 @@
-me.fireFreq = 0.0055 + Math.random() * 0.0015;
+me.fireFreq = (0.0055 + Math.random() * 0.0015) / spawn.fasterMobs(0.6);
@@ -17,2 +16,0 @@
-me.onDeath = function () {
-}
@@ -24,20 +22 @@
-const setNoseShape = () => {
-const mag = this.radius + this.radius * this.noseLength;
-this.vertices[1].x = this.position.x + Math.cos(this.angle) * mag;
-this.vertices[1].y = this.position.y + Math.sin(this.angle) * mag;
-};
-if (this.seePlayer.recall) {
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-}
-const angle = this.angle + Math.PI / 2;
-const dot = Vector.dot({
-x: Math.cos(angle),
-y: Math.sin(angle)
-}, this.fireDir)
-const threshold = 0.03;
-if (dot > threshold) {
-this.torque += 0.000004 * this.inertia;
-} else if (dot < -threshold) {
-this.torque -= 0.000004 * this.inertia;
-} else if (this.noseLength > 1.5 && dot > -0.2 && dot < 0.2) {
+this.aimNose(() => {
@@ -51,10 +30,2 @@
-this.noseLength = 0;
... (11 more)
```

### powerUps:setPowerUpMode  (37 lines; C: powerupssetPowerUpMode())
```diff
@@ -2,4 +2,4 @@
-if (tech.duplicationChance() > 0 || tech.isAnthropicTech || tech.isGUT) {
-powerUps.draw = powerUps.drawDup
-if (tech.isPowerUpsVanish) {
-if (tech.isHealAttract) {
+const isDuplication = tech.duplicationChance() > 0 || tech.isAnthropicTech || tech.isGUT || tech.isPortalDuplicate
+const isExplode = isDuplication && tech.isPowerUpsVanish
+const isAttract = tech.isHealAttract
+powerUps.draw = isDuplication ? powerUps.drawDup : powerUps.drawCircle
@@ -7 +7 @@
-powerUps.dupExplode();
+if (isExplode) powerUps.dupExplode();
@@ -9,26 +9 @@
-powerUps.attractHeal();
-}
-} else {
-powerUps.do = () => {
-powerUps.dupExplode();
-powerUps.draw();
-}
-}
-} else if (tech.isHealAttract) {
-powerUps.do = () => {
-powerUps.draw();
-powerUps.attractHeal();
-}
-} else {
-powerUps.do = () => powerUps.draw();
-}
-} else {
... (10 more)
```

### m:grabPowerUp  (34 lines; C: mgrabPowerUp())
```diff
@@ -3,33 +3 @@
-for (let i = 0, len = powerUp.length; i < len; ++i) {
-if (powerUp[i].cycle < 10 || (tech.isEnergyNoAmmo && powerUp[i].name === "ammo")) continue
-const dxP = m.pos.x - powerUp[i].position.x;
-const dyP = m.pos.y - powerUp[i].position.y;
-const dist2 = dxP * dxP + dyP * dyP + 10;
-if (
-dist2 < m.grabPowerUpRange2 &&
-(m.lookingAt(powerUp[i]) || dist2 < 10000) &&
-Matter.Query.ray(map, powerUp[i].position, m.pos).length === 0
-) {
-if (!tech.isHealAttract || powerUp[i].name !== "heal") {
-powerUp[i].force.x += 0.04 * (dxP / Math.sqrt(dist2)) * powerUp[i].mass;
-powerUp[i].force.y += 0.04 * (dyP / Math.sqrt(dist2)) * powerUp[i].mass - powerUp[i].mass * simulation.g;
-Matter.Body.setVelocity(powerUp[i], { x: powerUp[i].velocity.x * 0.11, y: powerUp[i].velocity.y * 0.11 });
-}
-if (
-dist2 < 5000 &&
-!simulation.isChoosing &&
-!simulation.paused &&
-(powerUp[i].name !== "heal" || m.maxHealth - m.health > 0.01 || tech.isOverHeal)
-) {
-powerUps.onPickUp(powerUp[i]);
-Matter.Body.setVelocity(player, {
-x: player.velocity.x + powerUp[i].velocity.x / player.mass * 4 * powerUp[i].mass,
-y: player.velocity.y + powerUp[i].velocity.y / player.mass * 4 * powerUp[i].mass
-});
-powerUp[i].effect();
-Matter.Composite.remove(engine.world, powerUp[i]);
-powerUp.splice(i, 1);
... (5 more)
```

### mob:fire  (34 lines; C: mobfire())
```diff
@@ -2,21 +2 @@
-const setNoseShape = () => {
-const mag = this.radius + this.radius * this.noseLength;
-this.vertices[1].x = this.position.x + Math.cos(this.angle) * mag;
-this.vertices[1].y = this.position.y + Math.sin(this.angle) * mag;
-};
-if (this.seePlayer.recall) {
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-this.fireDir.y -= Math.abs(this.seePlayer.position.x - this.position.x) / 2500;
-}
-const angle = this.angle + Math.PI / 2;
-const dot = Vector.dot({
-x: Math.cos(angle),
-y: Math.sin(angle)
-}, this.fireDir)
-const threshold = 0.1;
-if (dot > threshold) {
-this.torque += 0.000004 * this.inertia;
-} else if (dot < -threshold) {
-this.torque -= 0.000004 * this.inertia;
-} else if (this.noseLength > 1.5 && dot > -0.2 && dot < 0.2) {
+this.aimNose(() => {
@@ -29,10 +9,2 @@
-this.noseLength = 0;
-this.force.x -= 0.005 * this.fireDir.x * this.mass;
-this.force.y -= 0.005 * this.fireDir.y * this.mass;
-}
-if (this.noseLength < 1.5) this.noseLength += this.fireFreq;
-setNoseShape();
... (6 more)
```

### spawn:freezeGrenade  (33 lines; C: spawnfreezeGrenade())
```diff
@@ -19,32 +19 @@
-simulation.ephemera.push({
-count: 260 + 10 * tier,
-position: {
-x: me.position.x,
-y: me.position.y,
-},
-level: level.levelsCleared,
-radius: pulseRadius,
-do() {
-this.count--
-if (this.count < 0 || this.level !== level.levelsCleared) simulation.removeEphemera(this);
-this.radius *= 0.99
-if (Vector.magnitude(Vector.sub(player.position, this.position)) < this.radius + 40) {
-Matter.Body.setVelocity(player, { x: 0.7 * player.velocity.x, y: 0.94 * player.velocity.y });
-ctx.beginPath();
-ctx.arc(m.pos.x, m.pos.y, 34, 0, 2 * Math.PI);
-ctx.strokeStyle = `rgba(0,0,255,0.2)`;
-ctx.lineWidth = 8
-ctx.stroke();
-if (m.immuneCycle < m.cycle) m.takeDamage(0.00023 * spawn.dmgToPlayerByLevelsCleared());
-}
-for (let i = 0; i < bullet.length; i++) {
-if (Vector.magnitude(Vector.sub(bullet[i].position, this.position)) < this.radius + 40) {
-Matter.Body.setVelocity(bullet[i], { x: 0.95 * bullet[i].velocity.x, y: 0.97 * bullet[i].velocity.y });
-}
-}
-ctx.beginPath();
-ctx.arc(this.position.x, this.position.y, this.radius, 0, 2 * Math.PI);
-ctx.fillStyle = `rgba(0,0,255,${0.2 + 0.1 * Math.random()})`;
... (4 more)
```

### level:populateLevels  (32 lines; C: levelpopulateLevels())
```diff
@@ -2,19 +2 @@
-if (document.getElementById("banned").value) {
-const banList = document.getElementById("banned").value.replace(/,/g, ' ').replace(/\s\s+/g, ' ').replace(/[^\w\s]/g, '')
-const remove = banList.split(" ");
-for (let i = 0; i < remove.length; i++) {
-const index = level.communityLevels.indexOf(remove[i])
-if (index !== -1) {
-level.communityLevels.splice(index, 1);
-requestAnimationFrame(() => { simulation.inGameConsole(`banned level: <strong style="color: '#f00';">${remove[i]}</strong>`); });
-}
-}
-for (let i = 0; i < remove.length; i++) {
-if (level.playableLevels.length + level.communityLevels.length * simulation.isCommunityMaps < 10) break
-const index = level.playableLevels.indexOf(remove[i])
-if (index !== -1) {
-level.playableLevels.splice(index, 1);
-requestAnimationFrame(() => { simulation.inGameConsole(`banned level: <strong style="color: '#f00';">${remove[i]}</strong>`); });
-}
-}
-}
+let pick
@@ -30,3 +12,2 @@
-level.levels = level.playableLevels.slice(0)
-if (simulation.isCommunityMaps) {
-level.levels = level.levels.concat(level.communityLevels)
+const pool = level.randomLevelPool()
+if (pool.some(name => !level.playableLevels.includes(name))) {
@@ -37 +18,6 @@
-level.levels = seededShuffle(level.levels);
+level.levels = seededShuffle(pool.slice(0));
... (5 more)
```

### spawn:spiderBoss  (31 lines; C: spawnspiderBoss())
```diff
@@ -14,29 +14,2 @@
-me.seePlayerFreq = 90
-const springStiffness = 0.00006;
-const springDampening = 0.0005;
-me.springTarget = { x: me.position.x, y: me.position.y };
-const len = cons.length;
-cons[len] = Constraint.create({
-pointA: me.springTarget,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len].length = 100 + 1.5 * radius;
-me.cons = cons[len];
-me.springTarget2 = {
-x: me.position.x,
-y: me.position.y
-};
-const len2 = cons.length;
-cons[len2] = Constraint.create({
-pointA: me.springTarget2,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening,
-length: 0
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len2].length = 100 + 1.5 * radius;
-me.cons2 = cons[len2];
... (2 more)
```

### spawn:spiderBoss2  (31 lines; C: spawnspiderBoss2())
```diff
@@ -14,29 +14,2 @@
-me.seePlayerFreq = 90
-const springStiffness = 0.00002;
-const springDampening = 0.0005;
-me.springTarget = { x: me.position.x, y: me.position.y };
-const len = cons.length;
-cons[len] = Constraint.create({
-pointA: me.springTarget,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len].length = 100 + 1.5 * radius;
-me.cons = cons[len];
-me.springTarget2 = {
-x: me.position.x,
-y: me.position.y
-};
-const len2 = cons.length;
-cons[len2] = Constraint.create({
-pointA: me.springTarget2,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening,
-length: 0
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len2].length = 100 + 1.5 * radius;
-me.cons2 = cons[len2];
... (2 more)
```

### spawn:spiderBoss3  (31 lines; C: spawnspiderBoss3())
```diff
@@ -14,29 +14,2 @@
-me.seePlayerFreq = 70
-const springStiffness = 0.00006;
-const springDampening = 0.0005;
-me.springTarget = { x: me.position.x, y: me.position.y };
-const len = cons.length;
-cons[len] = Constraint.create({
-pointA: me.springTarget,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len].length = 100 + 1.5 * radius;
-me.cons = cons[len];
-me.springTarget2 = {
-x: me.position.x,
-y: me.position.y
-};
-const len2 = cons.length;
-cons[len2] = Constraint.create({
-pointA: me.springTarget2,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening,
-length: 0
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len2].length = 100 + 1.5 * radius;
-me.cons2 = cons[len2];
... (2 more)
```

### m:grabPowerUpEasy  (31 lines; C: mgrabPowerUpEasy())
```diff
@@ -2,29 +2 @@
-for (let i = 0, len = powerUp.length; i < len; ++i) {
-if (powerUp[i].cycle < 10 || (tech.isEnergyNoAmmo && powerUp[i].name === "ammo")) continue
-const dxP = m.pos.x - powerUp[i].position.x;
-const dyP = m.pos.y - powerUp[i].position.y;
-const dist2 = dxP * dxP + dyP * dyP + 10;
-if (dist2 < m.grabPowerUpRange2 && Matter.Query.ray(map, powerUp[i].position, m.pos).length === 0) {
-if (!tech.isHealAttract || powerUp[i].name !== "heal") {
-powerUp[i].force.x += 0.05 * (dxP / Math.sqrt(dist2)) * powerUp[i].mass;
-powerUp[i].force.y += 0.05 * (dyP / Math.sqrt(dist2)) * powerUp[i].mass - powerUp[i].mass * simulation.g;
-Matter.Body.setVelocity(powerUp[i], { x: powerUp[i].velocity.x * 0.11, y: powerUp[i].velocity.y * 0.11 });
-}
-if (
-dist2 < 20000 &&
-!simulation.isChoosing &&
-(powerUp[i].name !== "heal" || m.maxHealth - m.health > 0.01 || tech.isOverHeal)
-&& !simulation.paused
-) {
-powerUps.onPickUp(powerUp[i]);
-Matter.Body.setVelocity(player, {
-x: player.velocity.x + powerUp[i].velocity.x / player.mass * 4 * powerUp[i].mass,
-y: player.velocity.y + powerUp[i].velocity.y / player.mass * 4 * powerUp[i].mass
-});
-powerUp[i].effect();
-Matter.Composite.remove(engine.world, powerUp[i]);
-powerUp.splice(i, 1);
-return;
-}
-}
-}
... (3 more)
```

### spawn:mineBoss  (30 lines; C: spawnmineBoss())
```diff
@@ -4,0 +5,2 @@
+me.speedScale = spawn.fasterBoss(1.2)
+me.mineRate = Math.round(15 * spawn.fasterBoss(0.6))
@@ -8,2 +9,0 @@
-me.startingDamageReduction = me.damageReduction
-me.isInvulnerable = false
@@ -11 +10,0 @@
-me.invulnerableCount = 0
@@ -25,3 +24 @@
-this.invulnerableCount = 60 + simulation.difficulty * 1.5
-this.isInvulnerable = true
-this.damageReduction = 0
+mobs.statusInvincible(this, 60 + simulation.difficulty * 1.5)
@@ -52 +49 @@
-if (Math.abs(this.velocity.y) < 10) {
+if (Math.abs(this.velocity.y) < 10 * this.speedScale) {
@@ -55 +52 @@
-if (Math.abs(this.velocity.x) < 7) {
+if (Math.abs(this.velocity.x) < 7 * this.speedScale) {
@@ -59,15 +55,0 @@
-if (this.isInvulnerable) {
-this.invulnerableCount--
-if (this.invulnerableCount < 0) {
-this.isInvulnerable = false
-this.damageReduction = this.startingDamageReduction
-}
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
... (8 more)
```

### spawn:trainBoss2  (30 lines; C: spawntrainBoss2())
```diff
@@ -13 +13,2 @@
-me.accelMag = 0.03
+me.speedScale = spawn.fasterBoss(1.2)
+me.accelMag = 0.03 * me.speedScale
@@ -147,2 +148,2 @@
-me.accelMag = 0.03
-if ((Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0) && !m.isCloak) this.foundPlayer();
+me.accelMag = 0.03 * this.speedScale
+if ((!Matter.Query.rayAny(map, this.position, this.playerPosRandomY())) && !m.isCloak) this.foundPlayer();
@@ -154,8 +155 @@
-let slowed = false
-for (let i = 0; i < this.status.length; i++) {
-if (this.status[i].type === "slow") {
-slowed = true
-break
-}
-}
-if (!slowed) {
+if (!this.isSlowed) {
@@ -200 +194 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -206,9 +200,2 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
... (6 more)
```

### spawn:grower  (29 lines; C: spawngrower())
```diff
@@ -7 +7 @@
-me.accelMag = 0.00045 * simulation.accelScale;
+me.accelMag = 0.00045 * simulation.accelScale * spawn.fasterMobs(1.2);
@@ -25,25 +25,2 @@
-me.seePlayerFreq = Math.floor((40 + 25 * Math.random()));
-const springStiffness = 0.00014;
-const springDampening = 0.0005;
-me.springTarget = { x: me.position.x, y: me.position.y };
-const len = cons.length;
-cons[len] = Constraint.create({
-pointA: me.springTarget,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len].length = 100 + 1.5 * radius;
-me.cons = cons[len];
-me.springTarget2 = { x: me.position.x, y: me.position.y };
-const len2 = cons.length;
-cons[len2] = Constraint.create({
-pointA: me.springTarget2,
-bodyB: me,
-stiffness: springStiffness,
-damping: springDampening
-});
-Composite.add(engine.world, cons[cons.length - 1]);
-cons[len2].length = 100 + 1.5 * radius;
-me.cons2 = cons[len2];
+me.seePlayerFreq = Math.floor((40 + 25 * Math.random()) / spawn.fasterMobs(1.2));
... (1 more)
```

### m:throwSelf  (29 lines; C: mthrowSelf())
```diff
@@ -32 +32 @@
-const speed = (tech.isPrinter ? 5 + 80 * charge * Math.min(0.85, 0.8 / Math.pow(m.holdingTarget.mass, 0.1)) : 80 * charge * Math.min(0.85, 0.8 / Math.pow(m.hol
+const speed = m.throwSpeed(charge, m.holdingTarget.mass)
@@ -52 +52 @@
-if (tech.isBlockRestitution) {
+if (tech.isBlockRestitution && !m.holdingTarget.isImmutable) {
@@ -56,11 +56 @@
-const solid = function (that) {
-const dx = that.position.x - player.position.x;
-const dy = that.position.y - player.position.y;
-if (dx * dx + dy * dy > 10000 && that !== m.holdingTarget) {
-that.collisionFilter.category = cat.body;
-that.collisionFilter.mask = cat.player | cat.map | cat.body | cat.bullet | cat.mob | cat.mobBullet;
-} else {
-setTimeout(solid, 40, that);
-}
-};
-setTimeout(solid, 200, m.holdingTarget);
+m.solidifyThrownBlock(m.holdingTarget)
@@ -68 +58 @@
-let speed = (tech.isPrinter ? 5 + 80 * charge * Math.min(0.85, 0.8 / Math.pow(m.holdingTarget.mass, 0.1)) : 80 * charge * Math.min(0.85, 0.8 / Math.pow(m.holdi
+const speed = m.throwSpeed(charge, m.holdingTarget.mass)
@@ -80,10 +70 @@
-if (tech.isAddBlockMass && !m.holdingTarget.isInvulnerable) {
-const expand = function (that, massLimit) {
-if (that.mass < massLimit) {
-const scale = 1.04;
-Matter.Body.scale(that, scale, scale);
-setTimeout(expand, 20, that, massLimit);
-}
... (4 more)
```

### level:setConstraints  (29 lines; C: levelsetConstraints())
```diff
@@ -2,2 +2 @@
-level.constraintDescription1 = level.constraintDescription2 = ""
-const possible = []
+level.constraintDescription1 = ""
@@ -6 +4,0 @@
-possible.push(i)
@@ -8,2 +6,2 @@
-if (level.levels[level.onLevel] !== "final" && level.levels[level.onLevel] !== "null" && level.levels[level.onLevel] !== "initial" && !simulation.isTraining &&
-if (simulation.difficultyMode > 4 && possible.length) {
+if (level.levels[level.onLevel] !== "final" && level.levels[level.onLevel] !== "null" && level.levels[level.onLevel] !== "initial" && !simulation.isTraining &&
+if (simulation.difficultyOptions.isConstraint && level.constraint.length) {
@@ -11 +8,0 @@
-possible.splice(level.constraintIndex, 1)
@@ -15,7 +11,0 @@
-if (simulation.difficultyMode > 6 && possible.length) {
-level.constraint[level.constraintIndex].effect()
-possible.splice(level.constraintIndex, 1)
-level.constraintDescription2 += level.constraint[level.constraintIndex].description
-level.constraintIndex++
-if (level.constraintIndex > level.constraint.length - 1) level.constraintIndex = 0
-}
@@ -27 +17 @@
-document.getElementById("right-HUD-constraint").style.top = simulation.difficultyMode > 6 ? "6px" : "9px"
+document.getElementById("right-HUD-constraint").style.top = "9px"
@@ -43 +32,0 @@
-let text = `${level.constraintDescription1}`
@@ -45,5 +34 @@
-if (simulation.difficultyMode > 6 && level.constraintDescription2) {
-text += `<br>${level.constraintDescription2}`
-if (level.constraintDescription2) simulation.inGameConsole(`level<span class='color-symbol'>.</span>constraint<span class='color-symbol'>.</span>description<sp
... (9 more)
```

### level:turbine  (28 lines; C: levelturbine())
```diff
@@ -1,0 +2 @@
+let bossPlace, checkCounter, inhiddenroom, intoHiddenRoom, leverX, leverY, randList1, randList2, randList3, randList4, randListCount, turbineSwitchOption, wind
@@ -9,0 +11,3 @@
+let playerCycledThruTracker = 0;
+let isInWindBox = false
+let playerCycleTracker = 0;
@@ -10,0 +15 @@
+simulation.inGameConsole(`<em>
@@ -22 +27 @@
-turbineSwitchOption = Math.random();
+turbineSwitchOption = (Math.seed % Math.PI) / Math.PI
@@ -76,0 +82 @@
+let rand1, rand2, rand3, rand4, rand5
@@ -85 +91 @@
-y: 400
+y: -400
@@ -86,0 +93 @@
+playerCycledThruTracker++
@@ -91 +98 @@
-y: 400
+y: -400
@@ -94 +101 @@
-if (checkCounter = 1) {
+if (checkCounter === 1) {
@@ -99 +106 @@
-Matter.Body.setPosition(ent, { x: 6000, y: 400 });
+Matter.Body.setPosition(ent, { x: 6000, y: -400 });
@@ -236,0 +244,6 @@
+if (m.pos.y > -550.0 && m.pos.y < -320.0 && windBoxState == 1) {
+isInWindBox = true;
... (12 more)
```

### spawn:powerUpBossBaby  (27 lines; C: spawnpowerUpBossBaby())
```diff
@@ -8 +8 @@
-me.accelMag = 0.0004 + 0.0003 * simulation.accelScale;
+me.accelMag = (0.0004 + 0.0003 * simulation.accelScale) * spawn.fasterBoss(1.2);
@@ -22,4 +22 @@
-me.isInvulnerable = true
-me.startingDamageReduction = me.damageReduction
-me.damageReduction = 0
-me.invulnerabilityCountDown = 30 + simulation.difficulty
+mobs.statusInvincible(me, 30 + simulation.difficulty)
@@ -29,2 +26,2 @@
-this.accelMag *= 1.4
-Matter.Body.setDensity(this, this.density * 1.4);
+this.accelMag *= 1.2
+Matter.Body.setDensity(this, this.density * 1.3);
@@ -44,16 +40,0 @@
-if (this.isInvulnerable) {
-if (this.invulnerabilityCountDown > 0) {
-this.invulnerabilityCountDown--
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
-} else {
-this.isInvulnerable = false
-this.damageReduction = this.startingDamageReduction
-}
... (1 more)
```

### spawn:powerUpBoss  (27 lines; C: spawnpowerUpBoss())
```diff
@@ -8 +8 @@
-me.accelMag = 0.0002 + 0.0004 * simulation.accelScale;
+me.accelMag = (0.0002 + 0.0004 * simulation.accelScale) * spawn.fasterBoss(1.2);
@@ -24,4 +24 @@
-me.isInvulnerable = true
-me.startingDamageReduction = me.damageReduction
-me.damageReduction = 0
-me.invulnerabilityCountDown = 30 + simulation.difficulty
+mobs.statusInvincible(me, 30 + simulation.difficulty)
@@ -31,2 +28,2 @@
-this.accelMag *= 1.4
-Matter.Body.setDensity(this, this.density * 1.4);
+this.accelMag *= 1.2
+Matter.Body.setDensity(this, this.density * 1.3);
@@ -60,16 +56,0 @@
-if (this.isInvulnerable) {
-if (this.invulnerabilityCountDown > 0) {
-this.invulnerabilityCountDown--
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
-} else {
-this.isInvulnerable = false
-this.damageReduction = this.startingDamageReduction
-}
... (1 more)
```

### index:if#13  (26 lines; C: if())
```diff
@@ -1,2 +1,3 @@
-if (localSettings.key && localSettings.key.fullscreen) {
-input.key = localSettings.key
+if (!simulation.paused) {
+if (e.deltaY > 0) {
+simulation.nextGun();
@@ -4 +5 @@
-input.setDefault()
+simulation.previousGun();
@@ -5,0 +7,19 @@
+}
+}, {
+passive: true
+});
+let localSettings
+function localStorageCheck() {
+try {
+return 'localStorage' in window && window['localStorage'] !== null;
+} catch (e) {
+return false;
+}
+}
+if (localStorageCheck()) {
+try {
+localSettings = JSON.parse(localStorage.getItem("localSettings"))
+} catch (error) {
+console.warn("Ignoring invalid localSettings data", error)
+localSettings = null
+}
```

### index:if#14  (26 lines; C: if())
```diff
@@ -1,3 +1,9 @@
-if (localSettings.loreCount === undefined) {
-localSettings.loreCount = 0
-localStorage.setItem("localSettings", JSON.stringify(localSettings));
+if (localSettings) {
+console.log('localStorage is enabled')
+localSettings.isAllowed = true
+localSettings.isEmpty = false
+} else {
+console.log('localStorage is enabled, local settings empty')
+localSettings = {
+isAllowed: true,
+isEmpty: true
@@ -5,4 +11,10 @@
-simulation.isCommunityMaps = localSettings.isCommunityMaps
-document.getElementById("community-maps").checked = localSettings.isCommunityMaps
-if (localSettings.fpsCapDefault === undefined) localSettings.fpsCapDefault = 'max'
-if (localSettings.personalSeeds === undefined) localSettings.personalSeeds = [];
+}
+} else {
+console.log("localStorage is disabled")
+localSettings = {
+isAllowed: false
+}
+}
+const hadSavedFpsPreference = localSettings.fpsPreferenceIsExplicit ?? (localSettings.fpsCapDefault !== undefined)
+if (localSettings.isAllowed && !localSettings.isEmpty) {
+console.log('restoring previous settings')
```

### spawn:randomMob  (25 lines; C: spawnrandomMob())
```diff
@@ -11,24 +11 @@
-randomSmallMob(x, y,
-num = Math.max(Math.min(Math.round(Math.random() * simulation.difficulty * 0.2), 4), 0),
-size = 16 + Math.ceil(Math.random() * 15),
-chance = 1) {
-if (spawn.spawnChance(chance)) {
-for (let i = 0; i < num; ++i) {
-const pick = spawn.pickList[Math.floor(Math.random() * spawn.pickList.length)];
-spawn[pick](x + Math.round((Math.random() - 0.5) * 20) + i * size * 2.5, y + Math.round((Math.random() - 0.5) * 20), size);
-}
-}
-if (tech.isDuplicateMobs && Math.random() < tech.duplicationChance()) {
-for (let i = 0; i < num; ++i) {
-const pick = spawn.pickList[Math.floor(Math.random() * spawn.pickList.length)];
-spawn[pick](x + Math.round((Math.random() - 0.5) * 20) + i * size * 2.5, y + Math.round((Math.random() - 0.5) * 20), size);
-}
-}
-},
-allowedGroupList: [
-["starter"],
-["laser", "pitcher", "beamer", "shooter", "launcher", "grenadier"],
-["focuser", "pulsar", "pitcher", "shooter", "launcher", "grenadier"],
-["launcherOne", "sniper", "laserLayer", "freezer", "pulsar", "pitcher3"],
-["launcherOne", "sniper", "laserLayer", "quadLaser", "launchPusher", "mortar", "freezer", "pitcher4"],
-],
+randomMobPositions: [],
```

### spawn:flutter  (24 lines; C: spawnflutter())
```diff
@@ -8 +8,2 @@
-me.accelMag = 0.0007
+const speed = spawn.fasterMobs(1.2)
+me.accelMag = 0.0007 * speed
@@ -23,20 +24 @@
-this.force.x += Math.cos(this.angle) * this.accelMag * this.mass
-this.force.y += Math.sin(this.angle) * this.accelMag * this.mass
-if (!(simulation.cycle % this.seePlayerFreq)) {
-this.fireDir = Vector.normalise(Vector.sub(this.seePlayer.position, this.position));
-const mod = (a, n) => {
-return a - Math.floor(a / n) * n
-}
-const sub = Vector.sub(m.pos, this.position)
-const diff = mod(Math.atan2(sub.y, sub.x) - this.angle + Math.PI, 2 * Math.PI) - Math.PI
-if (Math.abs(diff) > 2.8) this.torque += 0.0002 * this.inertia * Math.random();
-}
-const angle = this.angle + Math.PI / 2;
-c = Math.cos(angle) * this.fireDir.x + Math.sin(angle) * this.fireDir.y;
-const threshold = 0.4;
-const turn = 0.000025 * this.inertia
-if (c > threshold) {
-this.torque += turn;
-} else if (c < -threshold) {
-this.torque -= turn;
-}
+this.flyTowardPlayer(0.000025 * speed)
```

### b:fireWithAmmo  (24 lines; C: bfireWithAmmo())
```diff
@@ -1,0 +2 @@
+m.lastFireFieldCycle = m.cycle
@@ -3,4 +4 @@
-if (tech.crouchAmmoCount && m.crouch) {
-if (tech.crouchAmmoCount % 2) {
-b.guns[b.activeGun].ammo--;
-if (level.is2xAmmo && b.guns[b.activeGun].ammo > 0 && (b.guns[b.activeGun].name !== "harpoon" || tech.isRailGun)) b.guns[b.activeGun].ammo--;
+b.spendAmmo()
@@ -8,7 +5,0 @@
-}
-tech.crouchAmmoCount++
-} else {
-b.guns[b.activeGun].ammo--;
-if (level.is2xAmmo && b.guns[b.activeGun].ammo > 0 && (b.guns[b.activeGun].name !== "harpoon" || tech.isRailGun)) b.guns[b.activeGun].ammo--;
-simulation.updateGunHUD();
-}
@@ -25,10 +16 @@
-if (tech.crouchAmmoCount && m.crouch) {
-if (tech.crouchAmmoCount % 2) {
-b.guns[b.activeGun].ammo--;
-if (level.is2xAmmo && b.guns[b.activeGun].ammo > 0 && (b.guns[b.activeGun].name !== "harpoon" || tech.isRailGun)) b.guns[b.activeGun].ammo--;
-}
-tech.crouchAmmoCount++
-} else {
-b.guns[b.activeGun].ammo--;
-if (level.is2xAmmo && b.guns[b.activeGun].ammo > 0 && (b.guns[b.activeGun].name !== "harpoon" || tech.isRailGun)) b.guns[b.activeGun].ammo--;
-}
+b.spendAmmo()
```

### index:populateGrid  (24 lines; C: none found)
```diff
@@ -5 +5 @@
-<button onclick="build.sortTech('PAUSE', true)" class='color-paused' style="border: 1px #333 solid;border-radius: 0.3em;font-size: 0.5em;">PAUSE</button>
+<button onclick="build.sortTech('PAUSE', true)" class='color-paused' data-help='pause' style="border: 1px #333 solid;border-radius: 0.3em;font-size: 0.5em;">PA
@@ -8,6 +8,6 @@
-<button onclick="build.sortTech('damage', true)" class='sort-button'><strong class='color-d'>dmg</strong></button>
-<button onclick="build.sortTech('damage taken', true)" class='sort-button'><strong style="font-weight: 100;">dmg</strong></button>
-<button onclick="build.sortTech('energy', true)" class='sort-button'><strong class='color-f'>energy</strong></button>
-<button onclick="build.sortTech('heal', true)" class='sort-button'><strong class='color-h'>heal</strong></button>
-<button onclick="build.sortTech('bot', true)" class='sort-button color-bot' style="border-radius: 0px;">bot</button>
-<button onclick="build.sortTech('duplic', true)" class='sort-button'><strong class='color-dup'>dup</strong></button>
+<button onclick="build.sortTech('damage', true)" class='sort-button'><strong class='color-d' data-help='damage'>dmg</strong></button>
+<button onclick="build.sortTech('damage taken', true)" class='sort-button'><strong data-help='defense' style="font-weight: 100;">dmg</strong></button>
+<button onclick="build.sortTech('energy', true)" class='sort-button'><strong class='energy' data-help='energy'>energy</strong></button>
+<button onclick="build.sortTech('heal', true)" class='sort-button'><strong class='color-h' data-help='health'>heal</strong></button>
+<button onclick="build.sortTech('bot', true)" class='sort-button color-bot' data-help='bot' style="border-radius: 0px;">bot</button>
+<button onclick="build.sortTech('duplic', true)" class='sort-button'><strong class='color-dup' data-help='duplicate'>dup</strong></button>
@@ -33,7 +32,0 @@
-<div style="grid-column: 2;grid-row: 3/4;">
-<svg class="SVG-button" onclick="build.shareURL(true)" width="52" height="25">
-<g stroke='none' fill='#333' stroke-width="2" font-size="17px" font-family="Ariel, sans-serif">
-<text x="5" y="18">share</text>
-</g>
-</svg>
-</div>
@@ -44,0 +38 @@
+if (m.fieldUpgrades[i].isLoreField && localSettings.loreCount === 0) continue
@@ -48 +42 @@
-${m.fieldUpgrades[i].description}</div> </div>`
+${m.fieldUpgrades[i].descriptionFunction()}</div> </div>`
```

### mob:damage  (24 lines; C: mobdamage())
```diff
@@ -2,0 +3 @@
+if (dmg !== Infinity && simulation.cycle < this.statusImmuneUntilCycle) return;
@@ -3,0 +5,9 @@
+if (
+tech.aperiodicTiling > 0 && !this.hasBlockedFirstHit &&
+(this.isDropPowerUp || this.isBoss) && !this.shield && !this.isMobBullet &&
+!this.isInvulnerable && this.damageReduction > 0 && dmg > 0 && Number.isFinite(dmg)
+) {
+this.hasBlockedFirstHit = true;
+mobs.statusInvincible(this, tech.aperiodicTiling);
+return;
+}
@@ -102,2 +112,2 @@
-if (tech.isNegAura && m.fieldMode === 3 && this.health < 0.6 && Vector.magnitude(Vector.sub(m.pos, this.position)) < (m.fieldDrawRadius + 2 * this.radius + 20)
-dmg *= 8
+if (tech.isNegAura && m.fieldMode === 3 && this.health < 0.6 && Vector.magnitude(Vector.sub(m.pos, this.position)) < m.fieldUpgrades[3].range() + 2 * this.radi
+dmg *= 10
@@ -124,2 +134,2 @@
-if (tech.isFarAwayDmg) dmg *= 1 + Math.sqrt(Math.max(500, Math.min(3000, this.distanceToPlayer())) - 500) * 0.0067
-if (tech.energySiphon && this.isDropPowerUp && m.immuneCycle < m.cycle) {
+if (tech.isFarAwayDmg && this.isOffScreen()) dmg *= 1 + 0.7 * tech.isFarAwayDmg
+if (tech.energySiphon && this.isDropPowerUp) {
@@ -128 +138 @@
-m.energy += regen
+m.addEnergy(regen)
@@ -152,0 +163,4 @@
+if (level.mobRegenCycles && dmg > 0 && dmg !== Infinity) {
+this.regenPool += 0.8 * dmg
+this.regenRate = this.regenPool / level.mobRegenCycles
+}
```

### gun:missiles  (23 lines; C: b.guns "missiles")
```diff
@@ -3 +3 @@
-return `launch <strong>homing</strong> missiles that target mobs<br>missiles <strong class='color-e'>explode</strong> on contact with mobs<br><strong>${0.5 * t
+return `launch <strong>homing</strong> missiles that target mobs<br>missiles can <strong class='explode' data-help='explode'>explode</strong> after targeting<b
@@ -56,4 +56,8 @@
-const cycle = () => {
-if ((simulation.paused) && m.alive) {
-requestAnimationFrame(cycle)
-} else {
+const onLevel = level.onLevel
+simulation.ephemera.push({
+do() {
+if (!m.alive || onLevel !== level.onLevel) {
+simulation.removeEphemera(this)
+return
+}
+if (m.isTimeDilated) return
@@ -61,2 +65,2 @@
-if (!(count % launchDelay)) {
-fireMissile()
+if (!(count % launchDelay)) fireMissile()
+if (totalMissiles < 1 || !m.alive) simulation.removeEphemera(this)
@@ -64,4 +68 @@
-if (totalMissiles > 0 && m.alive) requestAnimationFrame(cycle);
-}
-}
-requestAnimationFrame(cycle);
+})
```

### b:missile  (23 lines; C: bmissile())
```diff
@@ -27,0 +28,4 @@
+if (this.endCycle !== 0 && !this.lockedOn?.alive) {
+b.explosionKnockback(this.position, this.explodeRad * size);
+return;
+}
@@ -61,5 +65 @@
-if (
-mob[i].alive && !mob[i].isBadTarget &&
-Matter.Query.ray(map, this.position, mob[i].position).length === 0 &&
-!mob[i].isInvulnerable
-) {
+if (mob[i].alive && !mob[i].isBadTarget && !mob[i].isInvulnerable) {
@@ -67 +67 @@
-if (futureDist < closeDist) {
+if (futureDist < closeDist && !Matter.Query.rayAny(map, this.position, mob[i].position)) {
@@ -70,4 +69,0 @@
-}
-if (Vector.magnitude(Vector.sub(this.position, mob[i].position) < this.explodeRad)) {
-this.endCycle = 0;
-mob[i].lockedOn.damage(2 * size);
@@ -142 +138 @@
-if (this.count < 0 || !this.who) {
+if (this.count < 0 || !bullet.includes(this.who)) {
@@ -168,5 +163,0 @@
-lastAngle: 0,
-wasExtruderOn: false,
-isExtruderOn: false,
-didExtruderDrain: false,
-canExtruderFire: true,
```

### b:flea  (23 lines; C: bflea())
```diff
@@ -35 +35 @@
-for (let i = 0; i < 2; i++) {
+for (let i = 0, len = tech.isMobDeathRepeat ? 4 : 2; i < len; i++) {
@@ -53,10 +53 @@
-if (tech.isMutualism && this.isMutualismActive) {
-if (tech.isEnergyHealth) {
-m.energy += 0.02
-simulation.energyGenGraphic()
-} else {
-m.health += 0.02
-if (m.health > m.maxHealth) m.health = m.maxHealth;
-m.displayHealth();
-}
-}
+b.refundMutualism(this)
@@ -78,2 +69,2 @@
-Matter.Query.ray(map, this.position, mob[i].position).length === 0 &&
-Matter.Query.ray(body, this.position, mob[i].position).length === 0
+!Matter.Query.rayAny(map, this.position, mob[i].position) &&
+!Matter.Query.rayAny(body, this.position, mob[i].position)
@@ -89 +80 @@
-if (tech.isSporeFollow && !this.lockedOn && Matter.Query.ray(map, this.position, m.pos).length === 0) {
+if (tech.isSporeFollow && !this.lockedOn && !Matter.Query.rayAny(map, this.position, m.pos)) {
@@ -123 +114 @@
-if (m.energy > 0.1) {
+if (m.energy > 0.5) {
@@ -127 +118 @@
-} else if (m.health > 0.1) {
+} else if (m.health > 0.5) {
```

### b:needle  (23 lines; C: bneedle())
```diff
@@ -1,0 +2 @@
+let who
@@ -34 +35 @@
-mobs.statusDoT(who, 2 * tech.bulletSize, tech.isLongRadiation ? 715392000 : 180)
+mobs.statusDoT(who, 2 * tech.bulletSize, tech.isLongRadiation ? 715392000 : 180, tech.isShieldPierce)
@@ -38,0 +40 @@
+if (this.isIceNeedle) mobs.statusSlow(who, b.guns[0].iceFreezeTime())
@@ -91 +93 @@
-mobs.statusDoT(who, 2 * tech.bulletSize, tech.isLongRadiation ? 715392000 : 180)
+mobs.statusDoT(who, 2 * tech.bulletSize, tech.isLongRadiation ? 715392000 : 180, tech.isShieldPierce)
@@ -95,0 +98 @@
+if (this.isIceNeedle) mobs.statusSlow(who, b.guns[0].iceFreezeTime())
@@ -127,0 +131,15 @@
+if (tech.isIncendiary) {
+bullet[me].endCycle = simulation.cycle + 20 * (0.7 + 0.6 * Math.random()) * tech.bulletsLastLonger
+bullet[me].onEnd = function () {
+b.explosion(this.position, 130 + 20 * (Math.random() - 0.5));
+}
+bullet[me].beforeDmg = function () {
+this.endCycle = 0
+}
+const needleDo = bullet[me].do
+bullet[me].do = function () {
+const hits = this.immuneList.length
+needleDo.call(this)
+if (this.immuneList.length > hits || (!tech.needleTunnel && Matter.Query.collides(this, map).length)) this.endCycle = 0
+}
+}
@@ -133,0 +152 @@
+return bullet[me];
```

### index:nameLink  (23 lines; C: none found)
```diff
@@ -3,0 +4,23 @@
+async reset() {
+build.isExperimentSelection = true;
+build.isExperimentRun = true;
+await simulation.startGame(true);
+build.isExperimentSelection = true;
+build.isExperimentRun = true;
+simulation.paused = true;
+powerUps.totalUsed = 0
+b.inventory = [];
+for (let i = 0, len = b.guns.length; i < len; ++i) {
+b.guns[i].count = 0;
+b.guns[i].have = false;
+if (b.guns[i].ammo != Infinity) b.guns[i].ammo = 0;
+}
+b.activeGun = null;
+b.inventoryGun = 0;
+simulation.makeGunHUD();
+tech.resetAllTech();
+build.populateGrid();
+document.getElementById("field-0").classList.add("build-field-selected");
+document.getElementById("experiment-grid").style.display = "grid"
+},
+hasExperimentalMode: false,
```

### index:if#12  (23 lines; C: if())
```diff
@@ -1,4 +1,2 @@
-if (localSettings) {
-console.log('localStorage is enabled')
-localSettings.isAllowed = true
-localSettings.isEmpty = false
+if (e.button === 1) {
+input.fire = true;
@@ -6,4 +4 @@
-console.log('localStorage is enabled, local settings empty')
-localSettings = {
-isAllowed: true,
-isEmpty: true
+input.fire = false;
@@ -11,9 +6,3 @@
-}
-} else {
-console.log("localStorage is disabled")
-localSettings = {
-isAllowed: false
-}
-}
-if (localSettings.isAllowed && !localSettings.isEmpty) {
-console.log('restoring previous settings')
+mouseMove.isMouseInWindow = false
+});
+document.body.addEventListener("wheel", (e) => {
```

### index:if#11  (22 lines; C: if())
```diff
@@ -1,3 +1,2 @@
-if (!simulation.paused) {
-if (e.deltaY > 0) {
-simulation.nextGun();
+if (e.button === 1) {
+input.fire = true;
@@ -5 +4 @@
-simulation.previousGun();
+input.fire = false;
@@ -7,3 +6 @@
-}
-}, {
-passive: true
+mouseMove.isMouseInWindow = true
@@ -11,10 +8 @@
-let localSettings
-function localStorageCheck() {
-try {
-return 'localStorage' in window && window['localStorage'] !== null;
-} catch (e) {
-return false;
-}
-}
-if (localStorageCheck()) {
-localSettings = JSON.parse(localStorage.getItem("localSettings"))
+document.body.addEventListener("mouseleave", (e) => {
```

### tech:orbital-bot upgrade  (21 lines; C: techList "orbital-bot upgrade")
```diff
@@ -15 +15,6 @@
-const range = 190 + 120 * tech.isOrbitBotUpgrade
+this.setOrbits(true)
+tech.setBotTechFrequency()
+tech.setTechFrequency("orbital-bot", 5)
+},
+setOrbits(isUpgraded) {
+const range = 160 + 170 * isUpgraded
@@ -18 +23 @@
-bullet[i].isUpgraded = true
+bullet[i].isUpgraded = isUpgraded
@@ -23,2 +27,0 @@
-tech.setBotTechFrequency()
-tech.setTechFrequency("orbital-bot", 5)
@@ -26,0 +30 @@
+tech.isOrbitBotUpgrade = false
@@ -28,7 +32 @@
-const range = 190 + 100 * tech.isOrbitBotUpgrade
-for (let i = 0; i < bullet.length; i++) {
-if (bullet[i].botType === 'orbit') {
-bullet[i].range = range
-bullet[i].orbitalSpeed = Math.sqrt(0.25 / range)
-}
-}
+this.setOrbits(false)
@@ -37 +34,0 @@
-tech.isOrbitBotUpgrade = false
```

### index:if#17  (21 lines; C: if())
```diff
@@ -1,4 +1,5 @@
-if (!localSettings.isLoreDoesNotNeedReset) {
-localSettings.isLoreDoesNotNeedReset = true
-localSettings.loreCount = 0;
-if (localSettings.isAllowed) localStorage.setItem("localSettings", JSON.stringify(localSettings));
+if (localSettings.levelPool === undefined) {
+const banned = String(localSettings.banList || "").replace(/[^\w\s,]/g, '').split(/[\s,]+/)
+localSettings.levelPool = {
+banned: level.playableLevels.filter(name => banned.includes(name)),
+added: localSettings.isCommunityMaps ? level.communityLevels.filter(name => !banned.includes(name)) : []
@@ -6,4 +7,8 @@
-if (localSettings.isHideHUD === undefined) localSettings.isHideHUD = false
-document.getElementById("hide-hud").checked = localSettings.isHideHUD
-if (localSettings.showDmgNumbers === undefined) localSettings.showDmgNumbers = false
-document.getElementById("show-num").checked = localSettings.showDmgNumbers
+delete localSettings.banList
+localStorage.setItem("localSettings", JSON.stringify(localSettings));
+}
+if (localSettings.isLevelPoolThumbnails === undefined) localSettings.isLevelPoolThumbnails = true
+localSettings.isCommunityMaps = localSettings.levelPool.added.some(name => level.communityLevels.includes(name))
+simulation.isCommunityMaps = localSettings.isCommunityMaps
+if (localSettings.fpsCapDefault === undefined) localSettings.fpsCapDefault = 'max'
+if (localSettings.personalSeeds === undefined) localSettings.personalSeeds = [];
```

### spawn:randomLevelBoss  (20 lines; C: spawnrandomLevelBoss())
```diff
@@ -1,3 +1,5 @@
-randomLevelBoss(x, y, options = []) {
-if (level.levelsCleared > 13) {
-const pick = spawn.randomBossList[Math.floor(Math.random() * spawn.randomBossList.length)]
+randomLevelBoss(x, y, options = [], veto = []) {
+const isAllowed = name => !veto.includes(name)
+const randomBossList = spawn.randomBossList.filter(isAllowed).length ? spawn.randomBossList.filter(isAllowed) : spawn.randomBossList
+if (level.levelsCleared > 13 && simulation.difficultyOptions.isMobTier23) {
+const pick = randomBossList[Math.floor(Math.random() * randomBossList.length)]
@@ -8,2 +10,6 @@
-const t = spawn.mobTierSpawnOrder[level.levelsCleared]
-const name = spawn.bossTier[t][spawn.bossTierIndex[t]]
+const t = spawn.mobTierSpawnOrder[Math.min(level.levelsCleared, 13)]
+const list = spawn.bossTier[t]
+const index = spawn.bossTierIndex[t]
+const swap = list.findIndex((name, i) => i > index && isAllowed(name))
+if (!isAllowed(list[index]) && swap !== -1) [list[index], list[swap]] = [list[swap], list[index]]
+const name = isAllowed(list[index]) ? list[index] : undefined
@@ -11 +17,3 @@
-const pick = spawn.randomBossList[Math.floor(Math.random() * spawn.randomBossList.length)]
+const allowedTier = list.filter(isAllowed)
+const pickFrom = veto.length && allowedTier.length ? allowedTier : randomBossList
+const pick = pickFrom[Math.floor(Math.random() * pickFrom.length)]
```

### m:couplingDescription  (20 lines; C: none found)
```diff
@@ -6 +6 @@
-return `+${(couple * 5).toFixed(0)} maximum <strong class='color-f'>energy</strong>`
+return `+${(couple * 5).toFixed(0)} max <strong class='energy' data-help='energy'>energy</strong>`
@@ -8 +8 @@
-return `<span style = 'font-size:95%;'><strong>deflecting</strong> condenses ${(0.1 * couple).toFixed(2)} <strong class='color-s'>ice IX</strong></span>`
+return `<span style = 'font-size:95%;'><strong>deflecting</strong> condenses ${(0.1 * couple).toFixed(2)} <strong class='color-s' data-help='slow'>ice IX</stro
@@ -10 +10 @@
-return `<strong>${(0.977 ** couple).toFixed(3)}x</strong> <strong class='color-defense'>damage taken</strong>`
+return `<strong>${(0.977 ** couple).toFixed(3)}x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong>`
@@ -12 +12 @@
-return `<strong>+${(1 * couple).toFixed(1)}</strong> <strong class='color-f'>energy</strong> per second`
+return `<strong>+${(1 * couple).toFixed(1)}</strong> <strong class='energy' data-help='energy'>energy</strong> per second`
@@ -14 +14 @@
-return `<strong>${(1 + 0.02 * couple).toFixed(2)}x</strong> <strong class='color-d'>damage</strong>`
+return `<strong>${(1 + 0.02 * couple).toFixed(2)}x</strong> <strong class='color-d' data-help='damage'>damage</strong>`
@@ -16 +16 @@
-return `<strong>+${(1 + 0.05 * couple).toFixed(2)}x</strong> longer <strong style='letter-spacing: 2px;'>stopped time</strong>`
+return `<strong>${(1 + 0.05 * couple).toFixed(2)}x</strong> longer <strong style='letter-spacing: 2px;'>stopped time</strong>`
@@ -18 +18 @@
-return `<strong>${(1 + 0.06 * couple).toFixed(3)}x</strong> ambush <strong class='color-d'>damage</strong>`
+return `<strong>${(1 + 0.06 * couple).toFixed(3)}x</strong> ambush <strong class='color-d' data-help='damage'>damage</strong>`
@@ -20 +20 @@
-return `<strong>${(1 + 0.05 * couple).toFixed(2)}x</strong> <strong class='color-block'>block</strong> collision <strong class='color-d'>damage</strong>`
+return `<strong>${(1 + 0.05 * couple).toFixed(2)}x</strong> <strong class='block' data-help='block'>block</strong> collision <strong class='color-d' data-help=
@@ -22 +22 @@
-return `<span style = 'font-size:89%;'>after eating <strong class='color-block'>blocks</strong> <strong>+${(3 * couple).toFixed(0)}</strong> <strong class='col
+return `<span style = 'font-size:89%;'>after eating <strong class='block' data-help='block'>blocks</strong> <strong>+${(3 * couple).toFixed(0)}</strong> <stron
@@ -24,0 +25,2 @@
+case 11:
+return `<span style = 'font-size:89%;'>after going through a ${m.fieldUpgrades[11].text()} <strong>+${couple.toFixed(0)}</strong> <strong class='energy' data-h
```

### powerUps:spawnRandomPowerUp  (20 lines; C: powerupsspawnRandomPowerUp())
```diff
@@ -1,9 +1,5 @@
-spawnRandomPowerUp(x, y) {
-if (tech.coupling && Math.random() < tech.coupling) {
-powerUps.spawn(x + 10, y - 1, "coupling");
-}
-if (tech.Casimir && Math.random() < tech.Casimir) {
-powerUps.spawn(x - 10, y + 1, "Casimir");
-}
-if (!tech.isEnergyHealth && (Math.random() * Math.random() - 0.3 > Math.sqrt(m.health)) || Math.random() < 0.04) {
-powerUps.spawn(x, y, "heal");
+spawnRandomPowerUp(x, y, isAmmoHealAllowed = true) {
+const dropScale = tech.isCrystallography && powerUp.length === 0 ? 3 : 1;
+powerUps.spawnTechPowerUps(x, y)
+if (!tech.isEnergyHealth && (Math.random() * Math.random() - 0.3 > Math.sqrt(m.health)) || Math.random() < 0.04 * dropScale) {
+if (isAmmoHealAllowed) powerUps.spawn(x, y, "heal");
@@ -20 +16,2 @@
-if ((Math.random() < 0.15 + 0.002 * level.levelsCleared) && b.inventory.length > 0) {
+if ((Math.random() < (0.15 + 0.002 * level.levelsCleared) * dropScale) && b.inventory.length > 0) {
+if (isAmmoHealAllowed) {
@@ -22,0 +20 @@
+}
@@ -25 +23 @@
-if (tech.isBoostPowerUps && Math.random() < 0.14) {
+if (tech.isBoostPowerUps && Math.random() < 0.14 * dropScale) {
```

### level:hazard  (20 lines; C: levelhazard())
```diff
@@ -28,0 +29 @@
+let powerUpCollide
@@ -67,0 +69 @@
+let hotBlocks
@@ -81 +83 @@
-if (this.height > 0 && Matter.Query.region([player], this).length && !(m.isCloak)) {
+if (this.height > 0 && Matter.Query.region([player], this).length) {
@@ -94,14 +96,2 @@
-levelRise(growRate = 1) {
-if (this.height < this.maxHeight && !m.isTimeDilated) {
-this.height += growRate
-this.min.y -= growRate
-this.max.y = this.min.y + this.height
-}
-},
-levelFall(fallRate = 1) {
-if (this.height > 0 && !m.isTimeDilated) {
-this.height -= fallRate
-this.min.y += fallRate
-this.max.y = this.min.y + this.height
-}
-},
+levelRise(growRate = 1) { this.level(true, growRate) },
+levelFall(fallRate = 1) { this.level(false, fallRate) },
```

### b:worm  (19 lines; C: bworm())
```diff
@@ -33 +33 @@
-for (let i = 0; i < 3; i++) {
+for (let i = 0, len = tech.isMobDeathRepeat ? 6 : 3; i < len; i++) {
@@ -47,10 +47 @@
-if (tech.isMutualism && this.isMutualismActive) {
-if (tech.isEnergyHealth) {
-m.energy += 0.02
-simulation.energyGenGraphic()
-} else {
-m.health += 0.02
-if (m.health > m.maxHealth) m.health = m.maxHealth;
-m.displayHealth();
-}
-}
+b.refundMutualism(this)
@@ -79 +70 @@
-if (!mob[i].isBadTarget && Matter.Query.ray(map, this.position, mob[i].position).length === 0 && !mob[i].isInvulnerable) {
+if (!mob[i].isBadTarget && !Matter.Query.rayAny(map, this.position, mob[i].position) && !mob[i].isInvulnerable) {
@@ -115 +106 @@
-if (m.energy > 0.1) {
+if (m.energy > 0.5) {
@@ -119 +110 @@
-} else if (m.health > 0.1) {
+} else if (m.health > 0.5) {
```

### powerUps:spawnDelay  (19 lines; C: powerupsspawnDelay())
```diff
@@ -2,15 +2,4 @@
-count *= delay
-const cap = (200 * (localSettings.isHideHUD ? 0.5 : 1))
-let cycle = () => {
-if (count > 0) {
-if (m.alive) requestAnimationFrame(cycle);
-if (!simulation.paused && !simulation.isChoosing && powerUp.length < cap) {
-count--
-if (!(count % delay)) {
-const where = { x: location.x + 50 * (Math.random() - 0.5), y: location.y + 50 * (Math.random() - 0.5) }
-powerUps.spawn(where.x, where.y, type);
-}
-}
-}
-}
-requestAnimationFrame(cycle);
+if (count <= 0) return
+const job = { type, count: count * delay, delay, location: location === m.pos ? null : { x: location.x, y: location.y } }
+powerUps.pendingSpawns.push(job)
+powerUps.runDelayedSpawn(job)
```

### tech:needle gun  (18 lines; C: techList "needle gun")
```diff
@@ -8 +8 @@
-return ((tech.haveGunCheck("nail gun") && !tech.nailInstantFireRate && !tech.nailRecoil && !tech.isRicochet) || (tech.haveGunCheck("shotgun") && !tech.isNailSh
+return ((tech.haveGunCheck("nail gun") && !tech.nailInstantFireRate && !tech.nailRecoil && !tech.isRicochet) || (tech.haveGunCheck("shotgun") && !tech.isNailSh
@@ -10 +10 @@
-requires: "nail gun, shotgun, not ice crystal, rivets, rotary cannon, pneumatic, incendiary, nail-shot, foam-shot, worm-shot, ice-shot, photonic crystal",
+requires: "nail gun, shotgun, not rivets, rotary cannon, pneumatic, ricochet, nail-shot, foam-shot, worm-shot, flea-shot, ice-shot, photonic crystal",
@@ -11,0 +12 @@
+let i, len
@@ -16 +17,6 @@
-b.guns[i].ammoPack = b.guns[i].defaultAmmoPack / this.ammoScale;
+if (tech.isIceCrystals) {
+b.guns[i].recordedAmmo = Math.ceil(b.guns[i].recordedAmmo / this.ammoScale);
+b.guns[i].recordedAmmoPack = b.guns[i].recordedAmmoPack / this.ammoScale;
+} else {
+b.guns[i].ammoPack = b.guns[i].ammoPack / this.ammoScale;
+}
@@ -24,0 +31 @@
+let i, len
@@ -29,0 +37,4 @@
+if (tech.isIceCrystals) {
+b.guns[i].recordedAmmo = Math.ceil(b.guns[i].recordedAmmo * this.ammoScale);
+b.guns[i].recordedAmmoPack = b.guns[i].recordedAmmoPack * this.ammoScale;
+} else {
@@ -30,0 +42 @@
+}
```

### gun:super balls  (18 lines; C: b.guns "super balls")
```diff
@@ -3 +3 @@
-return `fire <strong>3</strong> balls that retain<br><strong>momentum</strong> and <strong>kinetic energy</strong> after <strong>collisions</strong><br><strong
+return `fire <strong>3</strong> balls that retain<br><strong>momentum</strong> and <strong>kinetic energy</strong> after <strong>collisions</strong><br><strong
@@ -52 +51,0 @@
-m.fireCDcycle = m.cycle + Math.floor((m.crouch ? 23 : 15) * b.fireCDscale);
@@ -57,14 +56 @@
-function cycle() {
-count++
-b.superBall({
-x: m.pos.x + 30 * Math.cos(m.angle),
-y: m.pos.y + 30 * Math.sin(m.angle)
-}, {
-x: speed * Math.cos(m.angle),
-y: speed * Math.sin(m.angle)
-}, 11 * tech.bulletSize)
-if (count < num && m.alive) requestAnimationFrame(cycle);
-m.fireCDcycle = m.cycle + delay;
-}
-let count = 0
-requestAnimationFrame(cycle);
+b.queueSuperBalls({ count: 0, num, speed, delay })
```

### spawn:pulsarBoss  (18 lines; C: spawnpulsarBoss())
```diff
@@ -6,12 +6 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: {
-x: me.position.x,
-y: me.position.y
-},
-bodyB: me,
-stiffness: 0.0001,
-damping: 0.3
-});
-Composite.add(engine.world, me.constraint);
-}, 2000);
+spawn.fixInPlace(me, 0.0001, 0.3, 120)
@@ -26 +15 @@
-me.fireDelay = Math.max(60, 150 - simulation.difficulty * 2)
+me.fireDelay = Math.max(60, 150 - simulation.difficulty * 2) * spawn.fasterBoss(0.5)
@@ -40,0 +30 @@
+let unit
@@ -49 +39 @@
-if (Matter.Query.ray([player], this.fireTarget, this.position).length) {
+if (Matter.Query.rayAny([player], this.fireTarget, this.position)) {
```

### spawn:trainBoss  (18 lines; C: spawntrainBoss())
```diff
@@ -13 +13,2 @@
-me.accelMag = 0.023
+me.speedScale = spawn.fasterBoss(1.2)
+me.accelMag = 0.023 * me.speedScale
@@ -165,2 +166,2 @@
-me.accelMag = 0.023
-if ((Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0) && !m.isCloak) this.foundPlayer();
+me.accelMag = 0.023 * this.speedScale
+if ((!Matter.Query.rayAny(map, this.position, this.playerPosRandomY())) && !m.isCloak) this.foundPlayer();
@@ -171 +172 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -177,8 +178 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
+this.drawPhaseOutline()
```

### b:starburst  (18 lines; C: bstarburst())
```diff
@@ -3,5 +3,3 @@
-const cycle = () => {
-if (m.alive) {
-if (simulation.paused || m.isTimeDilated) {
-requestAnimationFrame(cycle)
-} else {
+const off = 6 * Math.random()
+const curl = Math.random() < 0.5 ? -1 : 1;
+b.delayedExplosions(count => {
@@ -9 +6,0 @@
-if (count < 29) requestAnimationFrame(cycle);
@@ -14,7 +11,2 @@
-}
-}
-}
-const off = 6 * Math.random()
-const curl = Math.random() < 0.5 ? -1 : 1;
-let count = 0
-requestAnimationFrame(cycle);
+return count < 29
+})
```

### index:if#22  (18 lines; C: if())
```diff
@@ -1,8 +1,7 @@
-if (elapsed > simulation.fpsInterval) {
-simulation.then = now - (elapsed % simulation.fpsInterval);
-simulation.cycle++;
-m.cycle++;
-if (simulation.clearNow) {
-simulation.clearNow = false;
-simulation.clearMap();
-level.start();
+if (localSettings.pauseMenuDetailsOpen === undefined) {
+localSettings.pauseMenuDetailsOpen = [true, false, false, true, false, false]
+localStorage.setItem("localSettings", JSON.stringify(localSettings));
+} else if (localSettings.pauseMenuDetailsOpen[5] === undefined) {
+if (localSettings.pauseMenuDetailsOpen[4] === undefined) localSettings.pauseMenuDetailsOpen[4] = false
+localSettings.pauseMenuDetailsOpen[5] = false
+localStorage.setItem("localSettings", JSON.stringify(localSettings));
@@ -10,3 +8,0 @@
-simulation.loop();
-}
-}
```

### level:boost  (18 lines; C: levelboost())
```diff
@@ -1 +1,2 @@
-boost(x, y, speed = 1000, angle = Math.PI / 2) {
+boost(x, y, launchHeight = 1000, angle = Math.PI / 2) {
+let query, who
@@ -14 +15 @@
-Matter.Body.setVelocity(list[0].bodyA, Vector.rotate({ x: 1.21 * Math.sqrt(Math.abs(speed)), y: 0 }, angle));
+Matter.Body.setVelocity(list[0].bodyA, Vector.rotate({ x: 1.21 * Math.sqrt(Math.abs(launchHeight)), y: 0 }, angle));
@@ -21,3 +22,2 @@
-const list = Matter.Query.ray([player], this.position, rayVector, 100)
-if (list.length > 0) {
-Matter.Body.setVelocity(player, Vector.rotate({ x: 1.21 * Math.sqrt(Math.abs(speed)), y: 0 }, angle));
+if (Matter.Query.rayAny([player], this.position, rayVector, 100)) {
+Matter.Body.setVelocity(player, Vector.rotate({ x: 1.21 * Math.sqrt(Math.abs(launchHeight)), y: 0 }, angle));
@@ -71,2 +71,2 @@
-if (Matter.Query.region(who, this.boostBounds).length > 0) {
-list = Matter.Query.region(who, this.boostBounds)
+const list = Matter.Query.region(who, this.boostBounds)
+if (list.length > 0 && !list[0].isDarkMatter) {
@@ -75 +75 @@
-y: -1.21 * Math.sqrt(Math.abs(speed))
+y: -1.21 * Math.sqrt(Math.abs(launchHeight))
@@ -94 +94 @@
-y: -1.21 * Math.sqrt(Math.abs(speed))
+y: -1.21 * Math.sqrt(Math.abs(launchHeight))
```

### level:throw  (18 lines; C: levelthrow())
```diff
@@ -16 +16 @@
-level.trainingText(`pick up the <strong class='color-block'>block</strong> with your <strong class='color-f'>field</strong>`)
+level.trainingText(`pick up the <strong class='block' data-help='block'>block</strong> with your <strong class='energy' data-help='energy'>field</strong>`)
@@ -21,2 +21,2 @@
-level.trainingText(`<s>pick up the <strong class='color-block'>block</strong> with your <strong class='color-f'>field</strong></s>
-<br>hold your <strong class='color-f'>field</strong> down to charge up then release to throw a <strong class='color-block'>block</strong>`)
+level.trainingText(`<s>pick up the <strong class='block' data-help='block'>block</strong> with your <strong class='energy' data-help='energy'>field</strong></s
+<br>hold your <strong class='energy' data-help='energy'>field</strong> down to charge up then release to throw a <strong class='block' data-help='block'>block<
@@ -26,3 +26,3 @@
-level.trainingText(`<s>pick up the <strong class='color-block'>block</strong> with your <strong class='color-f'>field</strong>
-<br>hold your <strong class='color-f'>field</strong> down to charge up then release to throw a <strong class='color-block'>block</strong></s>
-<br>throw the <strong class='color-block'>block</strong> onto the button`)
+level.trainingText(`<s>pick up the <strong class='block' data-help='block'>block</strong> with your <strong class='energy' data-help='energy'>field</strong>
+<br>hold your <strong class='energy' data-help='energy'>field</strong> down to charge up then release to throw a <strong class='block' data-help='block'>block<
+<br>throw the <strong class='block' data-help='block'>block</strong> onto the button`)
@@ -32,3 +32,3 @@
-level.trainingText(`<s>pick up the <strong class='color-block'>block</strong> with your <strong class='color-f'>field</strong>
-<br>hold your <strong class='color-f'>field</strong> down to charge up then release to throw a <strong class='color-block'>block</strong>
-<br>throw the <strong class='color-block'>block</strong> onto the button</s>`)
+level.trainingText(`<s>pick up the <strong class='block' data-help='block'>block</strong> with your <strong class='energy' data-help='energy'>field</strong>
+<br>hold your <strong class='energy' data-help='energy'>field</strong> down to charge up then release to throw a <strong class='block' data-help='block'>block<
+<br>throw the <strong class='block' data-help='block'>block</strong> onto the button</s>`)
```

### spawn:darkMatter  (17 lines; C: spawndarkMatter())
```diff
@@ -20 +20 @@
-const scale = ((tech.isMoveDarkMatter || tech.isNotDarkMatter) ? 1.6 : 1) * level.isReducedRegen
+const scale = ((tech.isMoveDarkMatter || tech.isNotDarkMatter) ? ((tech.isGalacticHalo && tech.isNotDarkMatter) ? 2.2 : 1.6) : 1) * level.isReducedRegen
@@ -34,0 +35,4 @@
+if (tech.isGalacticHalo) {
+m.energy -= 0.2 / 60
+if (m.energy < 0) m.energy = 0
+}
@@ -43 +47 @@
-m.energy += 0.00255 * scale
+m.addEnergy(0.00255 * scale)
@@ -56 +60 @@
-m.energy += 0.00255 * scale
+m.addEnergy(0.00255 * scale)
@@ -144,3 +148,4 @@
-setTimeout(() => {
-this.do = this.awake;
-}, 1000 * Math.random());
+if (!this.isWaking) {
+this.isWaking = true
+spawn.afterDelay(Math.ceil(60 * Math.random()), () => { this.do = this.awake })
+}
```

### spawn:shooterBoss  (17 lines; C: spawnshooterBoss())
```diff
@@ -5,12 +5 @@
-setTimeout(() => {
-me.constraint = Constraint.create({
-pointA: {
-x: me.position.x,
-y: me.position.y
-},
-bodyB: me,
-stiffness: 0.00004,
-damping: 0.2
-});
-Composite.add(engine.world, me.constraint);
-}, 2000);
+spawn.fixInPlace(me, 0.00004, 0.2, 120)
@@ -23 +12 @@
-me.fireFreq = 0.01 + 0.0005 * Math.min(40, simulation.difficulty);
+me.fireFreq = (0.01 + 0.0005 * Math.min(40, simulation.difficulty)) / spawn.fasterBoss(0.6);
@@ -30 +18,0 @@
-setTimeout(() => {
@@ -32 +19,0 @@
-}, 100);
```

### spawn:tubeWormBoss  (17 lines; C: spawntubeWormBoss())
```diff
@@ -12 +12 @@
-me.accelMag = 0.00018
+me.accelMag = 0.00018 * spawn.fasterBoss(1.2)
@@ -75 +75 @@
-if (Matter.Query.ray([player], this.segments[i], this.segments[i + 1], radius).length > 0) {
+if (Matter.Query.rayAny([player], this.segments[i], this.segments[i + 1], 2 * radius)) {
@@ -82 +82 @@
-color: color,
+color: "rgba(255, 0, 98, 0.5)",
@@ -123 +123 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -131,8 +131 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
+this.drawPhaseOutline()
```

### b:spore  (17 lines; C: bspore())
```diff
@@ -33,10 +33 @@
-if (tech.isMutualism && this.isMutualismActive) {
-if (tech.isEnergyHealth) {
-m.energy += 0.01
-simulation.energyGenGraphic()
-} else {
-m.health += 0.01
-if (m.health > m.maxHealth) m.health = m.maxHealth;
-m.displayHealth();
-}
-}
+b.refundMutualism(this)
@@ -53 +44 @@
-if (!mob[i].isBadTarget && Matter.Query.ray(map, this.position, mob[i].position).length === 0 && !mob[i].isInvulnerable) {
+if (!mob[i].isBadTarget && !Matter.Query.rayAny(map, this.position, mob[i].position) && !mob[i].isInvulnerable) {
@@ -90 +81 @@
-if (m.energy > 0.05) {
+if (m.energy > 0.5) {
@@ -94 +85 @@
-} else if (m.health > 0.05) {
+} else if (m.health > 0.5) {
```

### lore:speech  (17 lines; C: none found)
```diff
@@ -2 +2 @@
-if (this.voices.length === 0) this.voices = window.speechSynthesis.getVoices();
+if (!window.speechSynthesis) return
@@ -6,14 +6 @@
-const library = {
-'us': { lang: 'en-US', names: ['Jenny', 'Aria', 'Guy', 'Google US English', 'Samantha'] },
-'uk': { lang: 'en-GB', names: ['Sonia', 'Libby', 'Ryan', 'Google UK English', 'Serena'] },
-'au': { lang: 'en-AU', names: ['Natasha', 'William', 'Google Australian English', 'Karen'] },
-'in': { lang: 'en-IN', names: ['Neerja', 'Prabhat', 'Google India English', 'Rishi', 'Veena'] },
-'ca': { lang: 'en-CA', names: ['Clara', 'Liam', 'Google Canada English', 'Linda', 'Moira'] },
-};
-const config = library[type] || library['uk'];
-let selectedVoice = null;
-for (let name of config.names) {
-selectedVoice = this.voices.find(v => v.name.includes(name));
-if (selectedVoice) break;
-}
-utterance.voice = selectedVoice || this.voices.find(v => v.lang.startsWith(config.lang));
+utterance.voice = this.pickVoice(type)
```

### level:announceText  (17 lines; C: levelannounceText())
```diff
@@ -19,17 +18,0 @@
-if (level.constraintDescription2) {
-simulation.draw.font.word = new Path2D()
-if (isCentered) xAdjusted = x - level.constraintDescription2.length * 29 / 2
-simulation.draw.font.drawString(level.constraintDescription2, xAdjusted, y)
-simulation.ephemera.push({
-count: 300,
-do() {
-const a = this.count > 280 ? Math.min((300 - this.count) * 0.05, 1) : Math.min(this.count / 20, 1)
-ctx.strokeStyle = `rgba(255, 83, 177,${a})`
-ctx.lineWidth = 3
-ctx.beginPath()
-ctx.stroke(simulation.draw.font.word)
-this.count--
-if (this.count < 0) simulation.removeEphemera(this)
-},
-})
-}
```

### tech:filament  (16 lines; C: techList "filament")
```diff
@@ -7,3 +7,3 @@
-return !localSettings.isHideHUD
-},
-requires: "not performance mode",
+return !localSettings.isHideHUD && (powerUps.research.count > 1 || build.isExperimentSelection)
+},
+requires: "2 research, not performance mode",
@@ -137 +137 @@
-if (Matter.Query.ray([...map, ...body], exit, ultimate).length === 0) {
+if (!Matter.Query.rayAny([...map, ...body], exit, ultimate)) {
@@ -249,0 +250 @@
+powerUps.research.expend(2)
@@ -253 +254 @@
-playerTail: new Wire(),
+saveType: "filament",
@@ -263 +264,4 @@
-if (this.count) simulation.removeEphemera("filament", true)
+if (this.count) {
+simulation.removeEphemera("filament", true)
+powerUps.research.changeRerolls(2)
+}
```

### spawn:revolutionBoss  (16 lines; C: spawnrevolutionBoss())
```diff
@@ -9 +9 @@
-me.accelMag = 0.00018 + 0.00018 * Math.sqrt(simulation.accelScale);
+me.accelMag = (0.00018 + 0.00018 * Math.sqrt(simulation.accelScale)) * spawn.fasterBoss(1.2);
@@ -32 +32 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -35,8 +35 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
+this.drawPhaseOutline()
@@ -55 +48 @@
-this.laserAngle += this.isInvulnerable ? 0.025 : 0.006
+this.laserAngle += (this.isPhaseInvulnerable ? 0.025 : 0.006) / spawn.fasterBoss(0.6)
@@ -62,0 +56 @@
+let best
```

### spawn:bounceBoss  (16 lines; C: spawnbounceBoss())
```diff
@@ -5,0 +6 @@
+me.speedScale = spawn.fasterBoss(1.2)
@@ -38,2 +39,2 @@
-if (Math.abs(this.velocity.y) < 15) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.03 });
-if (Math.abs(this.velocity.x) < 11) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.03, y: this.velocity.y });
+if (Math.abs(this.velocity.y) < 15 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.03 });
+if (Math.abs(this.velocity.x) < 11 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.03, y: this.velocity.y });
@@ -41 +42 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -50,8 +51 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
+this.drawPhaseOutline()
```

### spawn:laserScanBoss  (16 lines; C: spawnlaserScanBoss())
```diff
@@ -5,0 +6 @@
+me.speedScale = spawn.fasterBoss(1.2)
@@ -48,2 +49,2 @@
-if (Math.abs(this.velocity.y) < 15) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.03 });
-if (Math.abs(this.velocity.x) < 11) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.03, y: this.velocity.y });
+if (Math.abs(this.velocity.y) < 15 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.03 });
+if (Math.abs(this.velocity.x) < 11 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.03, y: this.velocity.y });
@@ -51 +52 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
@@ -57,8 +58 @@
-ctx.beginPath();
-let vertices = this.vertices;
-ctx.moveTo(vertices[0].x, vertices[0].y);
-for (let j = 1; j < vertices.length; j++) ctx.lineTo(vertices[j].x, vertices[j].y);
-ctx.lineTo(vertices[0].x, vertices[0].y);
-ctx.lineWidth = 13 + 5 * Math.random();
-ctx.strokeStyle = `rgba(255,255,255,${0.5 + 0.2 * Math.random()})`;
-ctx.stroke();
+this.drawPhaseOutline()
```

### spawn:grenadierBoss  (16 lines; C: spawngrenadierBoss())
```diff
@@ -6 +6 @@
-me.accelMag = 0.0001 * simulation.accelScale;
+me.accelMag = 0.0001 * simulation.accelScale * spawn.fasterBoss(1.2);
@@ -18 +18,2 @@
-setTimeout(() => {
+const where = { x: this.position.x, y: this.position.y }
+spawn.afterDelay(12, () => {
@@ -22,6 +23,2 @@
-spawn.grenade(this.position.x, this.position.y, this.tier, 170 * simulation.CDScale);
-const who = mob[mob.length - 1]
-Matter.Body.setVelocity(who, {
-x: speed * Math.cos(angle),
-y: speed * Math.sin(angle)
-});
+spawn.grenade(where.x, where.y, this.tier, 170 * simulation.CDScale);
+Matter.Body.setVelocity(mob[mob.length - 1], { x: speed * Math.cos(angle), y: speed * Math.sin(angle) });
@@ -29 +26 @@
-}, 200);
+})
@@ -33,0 +31 @@
+let who
```

### m:death  (16 lines; C: mdeath())
```diff
@@ -1,0 +2 @@
+if (levelEditor.isActive) return levelEditor.respawn()
@@ -13,0 +15,13 @@
+for (let i = 0; i < tech.tech.length; i++) {
+if (tech.tech[i].name === "optimization") {
+powerUps.ejectTech(i, true)
+break
+}
+}
+} else if (tech.isImmortal && tech.isImmortalRewind && saveGame.isRewindable()) {
+m.health = 1
+m.displayHealth()
+saveGame.rewind(save => {
+tech.isImmortalRewind = false
+saveGame.pendingMessage = `<span class='color-var'>saveGame</span>.rewind() <em>
+})
@@ -53,0 +68,2 @@
+saveGame.clearAutosave()
+level.pendingTransfers = null;
```

### m:timeStop  (16 lines; C: mtimeStop())
```diff
@@ -7,14 +7 @@
-m.isTimeDilated = true;
-function sleep(who) {
-for (let i = 0, len = who.length; i < len; ++i) {
-if (!who[i].isSleeping) {
-who[i].storeVelocity = who[i].velocity
-who[i].storeAngularVelocity = who[i].angularVelocity
-}
-Matter.Sleeping.set(who[i], true)
-}
-}
-sleep(mob);
-sleep(body);
-sleep(bullet);
-simulation.cycle--;
+m.freezeTime()
@@ -22 +8,0 @@
-collisionImmuneCycles: 30,
```

### b:clusterExplode  (16 lines; C: bclusterExplode())
```diff
@@ -2,7 +2,2 @@
-const cycle = () => {
-if (m.alive) {
-if (simulation.paused || m.isTimeDilated) {
-requestAnimationFrame(cycle)
-} else {
-count++
-if (count < 160) requestAnimationFrame(cycle);
+b.delayedExplosions(count => {
+count += 8
@@ -13,5 +8,2 @@
-}
-}
-}
-let count = 7
-requestAnimationFrame(cycle);
+return count < 160
+})
```

### level:door  (16 lines; C: leveldoor())
```diff
@@ -24,5 +24 @@
-const position = {
-x: this.position.x,
-y: this.position.y + speed
-}
-Matter.Body.setPosition(this, position)
+Matter.Body.setPosition(this, { x: this.position.x, y: Math.min(y, this.position.y + speed) })
@@ -31,8 +27,2 @@
-} else {
-if (this.position.y > y - distance) {
-const position = {
-x: this.position.x,
-y: this.position.y - speed
-}
-Matter.Body.setPosition(this, position)
-}
+} else if (this.position.y > y - distance) {
+Matter.Body.setPosition(this, { x: this.position.x, y: Math.max(y - distance, this.position.y - speed) })
```

### tech:incendiary ammunition  (15 lines; C: techList "incendiary ammunition")
```diff
@@ -8,3 +8,5 @@
-return (tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isIceShot && !tech.isLaserShot && !tech.isRivets && !tech.isFoamShot && !tech.isSporeWorm && 
-|| ((tech.haveGunCheck("super balls") || tech.isSuperMine) && !tech.isSuperBounce && !tech.isSlime)
-|| (tech.isRivets && !tech.isNailCrit)
+return ((tech.haveGunCheck("shotgun") && !tech.isRivets)
+|| tech.haveGunCheck("nail gun")
+|| (m.fieldMode === 4 && simulation.molecularMode === 4)
+|| ((tech.haveGunCheck("super balls") || tech.isSuperMine) && !tech.isSuperBounce && !tech.isSlime && !tech.isRicochet)
+|| tech.isRivets
@@ -12 +14,2 @@
-|| (tech.haveGunCheck("drones") && !tech.isForeverDrones && !tech.isDroneRadioactive && !tech.isDroneTeleport)
+|| (tech.haveGunCheck("drones") && !tech.isForeverDrones && !tech.isDroneRadioactive && !tech.isDroneTeleport))
+&& !tech.isNailCrit && !(tech.isRicochet && (tech.haveGunCheck("nail gun") || tech.isNailShot)) && (build.isExperimentSelection || powerUps.research.count > 1)
@@ -14 +17 @@
-requires: "shotgun, super balls, rivets, drones, not irradiated drones, burst drones, polyurethane, slime, photonic crystal",
+requires: "nail gun, shotgun, needles, super balls, drones, not supercritical fission, ricochet, irradiated drones, burst drones, polyurethane, slime",
@@ -16,0 +20 @@
+powerUps.research.expend(2)
@@ -19,0 +24 @@
+if (this.count > 0) powerUps.research.changeRerolls(2)
```

### tech:working mass  (15 lines; C: techList "working mass")
```diff
@@ -13,0 +14 @@
+saveType: "block jump",
@@ -33,0 +35 @@
+lastTouchedBlock = block
@@ -49,10 +51 @@
-if (tech.isAddBlockMass) {
-const expand = function (that, massLimit) {
-if (that.mass < massLimit) {
-const scale = 1.04;
-Matter.Body.scale(that, scale, scale);
-setTimeout(expand, 20, that, massLimit);
-}
-};
-expand(block, Math.min(20, block.mass * 3))
-}
+if (tech.isAddBlockMass) m.growThrownBlock(block)
@@ -69 +62 @@
-if (this.count) simulation.removeEphemera("blockJump", true)
+if (this.count) simulation.ephemera = simulation.ephemera.filter(effect => effect.name !== "blockJump")
```

### m:shipMode  (15 lines; C: mshipMode())
```diff
@@ -218 +218 @@
-if (tech.isRewindAvoidDeath && (m.energy + 0.05) > Math.min(0.95, m.maxEnergy) && dmg > 0.01) {
+if (m.canRewindDamage(dmg)) {
@@ -224 +224 @@
-m.energy += 20.48 * level.isReducedRegen;
+m.addEnergy(20.48 * level.isReducedRegen);
@@ -229,0 +230 @@
+if (tech.isExplodeContact) b.explosion(player.position, 300);
@@ -239 +240 @@
-if (tech.isAnnihilation && !mob[k].shield && !mob[k].isShielded && !mob[k].isBoss && mob[k].isDropPowerUp && m.energy > 0.08) {
+if (tech.isAnnihilation && !mob[k].shield && !mob[k].isShielded && !mob[k].isBoss && mob[k].isDropPowerUp && m.energy > 0.08 && mob[k].damageReduction > 0) {
@@ -241 +242 @@
-m.immuneCycle = 0;
+if (m.immuneCycle === m.cycle + m.collisionImmuneCycles) m.immuneCycle = 0;
@@ -284 +285,3 @@
-if (tech.isBlockPowerUps && !mob[k].alive && mob[k].isDropPowerUp && Math.random() < 0.5) {
+if (tech.isBlockPowerUps && !mob[k].alive && mob[k].isDropPowerUp) {
+for (let i = 0, len = tech.isMobDeathRepeat ? 2 : 1; i < len; i++) {
+if (Math.random() < 0.5) {
@@ -291,0 +295,2 @@
+}
+}
```

### b:fireFlower  (15 lines; C: bfireFlower())
```diff
@@ -3,6 +3 @@
-const cycle = () => {
-if (m.alive) {
-if (simulation.paused || m.isTimeDilated) {
-requestAnimationFrame(cycle)
-} else {
-if (count < 30 && m.alive) requestAnimationFrame(cycle);
+b.delayedExplosions(count => {
@@ -27,6 +22,2 @@
-count++
-}
-}
-}
-let count = 0
-requestAnimationFrame(cycle);
+return count < 16
+})
```

### powerUps:skinTechUpgradeText  (15 lines; C: none found)
```diff
@@ -2,5 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title">
-<span style="position:relative;">
+return powerUps.techCard(choose, click, `<span style="position:relative;">
@@ -8,4 +4 @@
-<span style="position:relative;">
-<div class="circle-grid-skin"></div>
-<div class="circle-grid-skin-eye"></div>
-</span>
+<span style="position:relative;"><div class="circle-grid-skin"></div><div class="circle-grid-skin-eye"></div></span>
@@ -14,3 +7 @@
-</span>
-&nbsp; &nbsp; &nbsp; &nbsp; &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+</span>`, "&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;")
```

### powerUps:spawnBossPowerUp  (15 lines; C: powerupsspawnBossPowerUp())
```diff
@@ -3 +3 @@
-if (!powerUps.isFieldSpawned) {
+if (!powerUps.isFieldSpawned && (level.levelsCleared >= 1 + powerUps.difficulty.equipmentDelay())) {
@@ -13 +13 @@
-if (simulation.difficultyMode < 3) {
+if (!simulation.difficultyOptions.isSecondBoss) {
@@ -21 +21,2 @@
-if (simulation.difficultyMode > 5) powerUps.spawn(x - 25, y - 50, "ammo", false);
+if (simulation.difficultyMode > 6) powerUps.spawn(x - 25, y - 50, "ammo", false);
+const repeat = tech.isMobDeathRepeat ? 2 : 1
@@ -22,0 +24 @@
+for (let i = 0; i < repeat; i++) {
@@ -30,3 +32,4 @@
-if (tech.isResearchReality) powerUps.spawnDelay("research", 6, 2, { x: x, y: y })
-if (tech.isBanish) powerUps.spawnDelay("research", simulation.difficultyMode > 2 ? 2 : 4, 2, { x: x, y: y })
-if (tech.isCouplingNoHit) powerUps.spawnDelay("coupling", 9, 2, { x: x, y: y })
+}
+if (tech.isResearchReality) powerUps.spawnDelay("research", 6 * repeat, 2, { x: x, y: y })
+if (tech.isBanish) powerUps.spawnDelay("research", (simulation.difficultyOptions.isSecondBoss ? 2 : 4) * repeat, 2, { x: x, y: y })
+if (tech.isCouplingNoHit) powerUps.spawnDelay("coupling", 9 * repeat, 2, { x: x, y: y })
```

### index:if#19  (15 lines; C: if())
```diff
@@ -1,3 +1,4 @@
-if (localSettings.pauseMenuDetailsOpen === undefined) {
-localSettings.pauseMenuDetailsOpen = [true, false, false, true]
-localStorage.setItem("localSettings", JSON.stringify(localSettings));
+if (!localSettings.isLoreDoesNotNeedReset) {
+localSettings.isLoreDoesNotNeedReset = true
+localSettings.loreCount = 0;
+if (localSettings.isAllowed) localStorage.setItem("localSettings", JSON.stringify(localSettings));
@@ -4,0 +6,8 @@
+if (localSettings.isHideHUD === undefined) localSettings.isHideHUD = false
+document.getElementById("hide-hud").checked = localSettings.isHideHUD
+if (localSettings.showDmgNumbers === undefined) localSettings.showDmgNumbers = true
+document.getElementById("show-num").checked = localSettings.showDmgNumbers
+if (localSettings.isLineOfSight === undefined) localSettings.isLineOfSight = false
+document.getElementById("line-of-sight").checked = localSettings.isLineOfSight
+if (localSettings.isAutoFullscreen === undefined) localSettings.isAutoFullscreen = false
+document.getElementById("auto-fullscreen").checked = localSettings.isAutoFullscreen
```

### tech:tungsten carbide  (14 lines; C: techList "tungsten carbide")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin)
@@ -10,0 +11,10 @@
+warmUp() {
+const immuneCycle = m.immuneCycle
+const walkCycle = m.walk_cycle
+m.immuneCycle = 0
+m.draw()
+m.immuneCycle = Infinity
+m.draw()
+m.immuneCycle = immuneCycle
+m.walk_cycle = walkCycle
+},
```

### tech:marginal utility  (14 lines; C: techList "marginal utility")
```diff
@@ -1,0 +2,7 @@
+chooseGun() {
+const options = []
+for (let i = 0; i < b.guns.length; i++) {
+if (b.guns[i].ammoPack !== Infinity) options.push(i)
+}
+this.gun = options[Math.floor(Math.random() * options.length)]
+},
@@ -10 +17 @@
-if (this.gun === undefined) this.gun = Math.floor(Math.random() * (b.guns.length - 1))
+if (this.gun === undefined || b.guns[this.gun].ammoPack === Infinity) this.chooseGun()
@@ -12 +19 @@
-b.guns[this.gun].ammoPack *= 2
+this.onAmmoPackReset()
@@ -17,0 +25,3 @@
+},
+onAmmoPackReset() {
+b.guns[this.gun].ammoPack *= 2
```

### tech:surface tension  (14 lines; C: techList "surface tension")
```diff
@@ -3 +3 @@
-maxCount: 9,
+maxCount: 1,
@@ -5,2 +5,2 @@
-frequency: 2,
-frequencyDefault: 2,
+frequency: 3,
+frequencyDefault: 3,
@@ -8 +8 @@
-return tech.haveGunCheck("foam") || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine
+return tech.hasFoamSourceCheck() && !tech.isLaminarFoam
@@ -10 +10 @@
-requires: "foam",
+requires: "foam, not laminar flow",
@@ -12 +12 @@
-tech.foamDamage += 0.01 * 0.4
+tech.isFoamBubble = true
@@ -15 +15 @@
-tech.foamDamage = 0.01;
+tech.isFoamBubble = false
```

### tech:railgun  (14 lines; C: techList "railgun")
```diff
@@ -14,5 +14 @@
-tech.harpoonDensity = tech.isRailGun ? 0.007 : 0.004
-b.guns[9].chooseFireMethod()
-b.guns[9].ammoPack *= 3;
-b.guns[9].ammo = b.guns[9].ammo * 6;
-simulation.updateGunHUD();
+b.guns[9].setMode("railgun")
@@ -22,7 +18 @@
-if (this.count > 0) {
-tech.harpoonDensity = tech.isRailGun ? 0.007 : 0.004
-b.guns[9].chooseFireMethod()
-b.guns[9].ammoPack /= 3;
-b.guns[9].ammo = Math.ceil(b.guns[9].ammo / 6);
-simulation.updateGunHUD();
-}
+if (this.count > 0) b.guns[9].setMode(b.guns[9].mode)
```

### tech:quasiparticles  (14 lines; C: techList "quasiparticles")
```diff
@@ -1,0 +2 @@
+cost: 2,
@@ -5,2 +6,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 3,
+frequencyDefault: 3,
@@ -9 +10 @@
-return ((tech.haveGunCheck("wave") && tech.isInfiniteWaveAmmo) || tech.haveGunCheck("laser") || (tech.haveGunCheck("harpoon") && !tech.isRailGun))
+return (tech.haveGunCheck("wave") || tech.haveGunCheck("laser") || (tech.haveGunCheck("harpoon") && !tech.isRailGun)) && powerUps.research.count > 1
@@ -11 +12 @@
-requires: "harpoon, laser, wave, frequency, not railgun, non-renewables",
+requires: "harpoon, laser, wave, not railgun, non-renewables",
@@ -12,0 +14 @@
+powerUps.research.expend(this.cost)
@@ -16 +18,2 @@
-powerUps.spawn(powerUp[i].position.x + 50 * (Math.random() - 0.5), powerUp[i].position.y + 50 * (Math.random() - 0.5), "boost");
+const items = ["coupling", "boost", "Casimir", "research", "heal", "qubit"]
+powerUps.spawn(powerUp[i].position.x + 50 * (Math.random() - 0.5), powerUp[i].position.y + 50 * (Math.random() - 0.5), items[Math.floor(Math.random() * items.l
@@ -23,0 +27 @@
+if (this.count > 0) powerUps.research.changeRerolls(this.cost)
```

### index:generatePauseRight  (14 lines; C: none found)
```diff
@@ -3 +3 @@
-<button onclick="build.sortTech('PAUSE')" class='color-paused' style="border: 1px #333 solid;border-radius: 0.3em;font-size: 0.5em;">PAUSE</button>
+<button onclick="build.sortTech('PAUSE')" class='color-paused' data-help='pause' style="border: 1px #333 solid;border-radius: 0.3em;font-size: 0.5em;">PAUSE</b
@@ -6,6 +6,6 @@
-<button onclick="build.sortTech('damage')" class='sort-button'><strong class='color-d'>dmg</strong></button>
-<button onclick="build.sortTech('damage taken')" class='sort-button'><strong style="font-weight: 100;">dmg</strong></button>
-<button onclick="build.sortTech('energy')" class='sort-button'><strong class='color-f'>nrg</strong></button>
-<button onclick="build.sortTech('heal')" class='sort-button'><strong class='color-h'>heal</strong></button>
-<button onclick="build.sortTech('bot')" class='sort-button color-bot' style="border-radius: 0px;">bot</button>
-<button onclick="build.sortTech('duplic')" class='sort-button'><strong class='color-dup'>dup</strong></button>
+<button onclick="build.sortTech('damage')" class='sort-button'><strong class='color-d' data-help='damage'>dmg</strong></button>
+<button onclick="build.sortTech('damage taken')" class='sort-button'><strong data-help='defense' style="font-weight: 100;">dmg</strong></button>
+<button onclick="build.sortTech('energy')" class='sort-button'><strong class='energy' data-help='energy'>nrg</strong></button>
+<button onclick="build.sortTech('heal')" class='sort-button'><strong class='color-h' data-help='health'>heal</strong></button>
+<button onclick="build.sortTech('bot')" class='sort-button color-bot' data-help='bot' style="border-radius: 0px;">bot</button>
+<button onclick="build.sortTech('duplic')" class='sort-button'><strong class='color-dup' data-help='duplicate'>dup</strong></button>
```

### level:fire  (14 lines; C: levelfire())
```diff
@@ -14 +14 @@
-level.trainingText(`use your <strong class='color-f'>field</strong> to pick up ${powerUps.orb.gun()}`)
+level.trainingText(`use your <strong class='energy' data-help='energy'>field</strong> to pick up ${powerUps.orb.gun()}`)
@@ -19 +19 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up ${powerUps.orb.gun()}</s>
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up ${powerUps.orb.gun()}</s>
@@ -24 +24 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up ${powerUps.orb.gun()}
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up ${powerUps.orb.gun()}
@@ -30 +30 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up ${powerUps.orb.gun()}
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up ${powerUps.orb.gun()}
@@ -33 +33 @@
-<br>drop a <strong class='color-block'>block</strong> on the red button to open the door`)
+<br>drop a <strong class='block' data-help='block'>block</strong> on the red button to open the door`)
@@ -37 +37 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up ${powerUps.orb.gun()}
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up ${powerUps.orb.gun()}
@@ -40 +40 @@
-<br>put a <strong class='color-block'>block</strong> on the red button to open the door</s>`)
+<br>put a <strong class='block' data-help='block'>block</strong> on the red button to open the door</s>`)
```

### spawn:hopEgg  (13 lines; C: spawnhopEgg())
```diff
@@ -19 +19 @@
-me.hatchTimer = 440 + Math.floor(120 * Math.random())
+me.hatchTimer = (440 + Math.floor(120 * Math.random())) * spawn.fasterMobs(0.5)
@@ -25,0 +26,3 @@
+const hatchling = mob[mob.length - 1]
+hatchling.delay *= spawn.fasterMobs(0.5)
+hatchling.hopLift = Math.sqrt(spawn.fasterMobs(1.3))
@@ -64,0 +68 @@
+me.hopLift = 1
@@ -77,0 +82 @@
+this.alwaysSeePlayer();
@@ -81 +86 @@
-if (this.isRandomMove || Math.random() < 0.2) {
+if (this.isRandomMove || !this.seePlayer.recall || Math.random() < 0.2) {
@@ -84 +89 @@
-this.force.x += (0.01 + 0.03 * Math.random()) * this.mass * (player.position.x > this.position.x ? 1 : -1);
+this.force.x += (0.01 + 0.03 * Math.random()) * this.mass * (this.seePlayer.position.x > this.position.x ? 1 : -1);
@@ -86 +91 @@
-this.force.y -= (0.04 + 0.04 * Math.random()) * this.mass
+this.force.y -= (0.04 + 0.04 * Math.random()) * this.mass * this.hopLift
```

### spawn:spawnStairs  (13 lines; C: spawnspawnStairs())
```diff
@@ -72,0 +73,13 @@
+for (const name of new Set([...spawn.fullPickList, ...spawn.tier.flat()])) {
+const spawnMob = spawn[name]
+spawn[name] = function (x, y, ...args) {
+const before = new Set(mob)
+const result = spawnMob.call(spawn, x, y, ...args)
+const who = mob.find(w => !before.has(w) && !w.shield)
+if (who) {
+who.spawnName = name
+who.spawnArgs = args
+}
+return result
+}
+}
```

### m:airControl  (13 lines; C: mairControl())
```diff
@@ -1,0 +2,4 @@
+if (m.crouch && m.cycle % 5 === 0 && m.checkHeadClear()) {
+m.undoCrouch();
+m.yOffGoal = m.yOffWhen.jump;
+}
@@ -6 +10 @@
-Matter.Body.setVelocity(player, { x: player.velocity.x, y: player.velocity.y * 0.94 });
+Matter.Body.setVelocity(player, { x: player.velocity.x, y: player.velocity.y * m.shortJumpDamp });
@@ -7,0 +12,3 @@
+if (input.up && m.buttonCD_jump + 60 > m.cycle && Math.abs(player.velocity.y) < m.apexSpeed) player.force.y -= player.mass * simulation.g * (1 - m.apexGravity)
+m.ceilingCornerSlide()
+m.ledgeAssist()
@@ -9 +16 @@
-if (player.velocity.x > -m.airSpeedLimit / player.mass / player.mass) player.force.x -= m.FxAir;
+if (player.velocity.x > -m.airSpeedLimit / player.mass) player.force.x -= m.FxAir * (player.velocity.x > 0 ? m.airTurnFx : 1);
@@ -12 +19 @@
-if (player.velocity.x < m.airSpeedLimit / player.mass / player.mass) player.force.x += m.FxAir;
+if (player.velocity.x < m.airSpeedLimit / player.mass) player.force.x += m.FxAir * (player.velocity.x < 0 ? m.airTurnFx : 1);
```

### m:takeDamage  (13 lines; C: mtakeDamage())
```diff
@@ -2 +2,2 @@
-if (tech.isRewindAvoidDeath && (m.energy + 0.05) > Math.min(0.95, m.maxEnergy) && dmg > 0.01) {
+if (levelEditor.isActive && levelEditor.isInvincible) return
+if (m.canRewindDamage(dmg)) {
@@ -9 +10 @@
-if (tech.isDroneOnDamage && bullet.length < 180) {
+if (tech.isDroneOnDamage && b.shotCount() < 180) {
@@ -46 +47 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r'>research</span><span class='color-symbol'>--</span><br>${powerUps.research.cou
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r' data-help='research'>research</span><span class='color-symbol'>--</span><br>${
@@ -94 +95 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r'>research</span><span class='color-symbol'>--</span><br>${powerUps.research.cou
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r' data-help='research'>research</span><span class='color-symbol'>--</span><br>${
@@ -102 +103 @@
-if (m.health > Math.min(0.7 * m.maxHealth, 99) || this.levelsCleared !== level.levelsCleared) {
+if (m.health > Math.min(0.7 * m.maxHealth, 0.7) || this.levelsCleared !== level.levelsCleared) {
@@ -169 +170 @@
-mob[i].health += dmg * 7
+mob[i].health += dmg * (simulation.difficultyOptions.isStrongerConstraints ? 10 : 5)
```

### index:startExperiment  (13 lines; C: none found)
```diff
@@ -34,0 +35 @@
+mouseMove.lock()
@@ -37 +38 @@
-function openExperimentMenu() {
+async function openExperimentMenu() {
@@ -40,0 +42 @@
+document.getElementById("level-editor-splash-button").style.display = "none";
@@ -46 +48,2 @@
-build.reset();
+levelPoolMenu.close()
+await build.reset();
@@ -48,2 +51,2 @@
-document.getElementById("experiment-button").addEventListener("click", () => {
-openExperimentMenu();
+document.getElementById("experiment-button").addEventListener("click", async () => {
+await openExperimentMenu();
@@ -54,0 +58 @@
+upPressCycle: -Infinity,
@@ -58,0 +63 @@
+isMenuKeyFocus: false,
```

### tech:ionization energy  (12 lines; C: techList "ionization energy")
```diff
@@ -13,3 +13,6 @@
-const healPositions = [];
-for (let i = 0; i < powerUp.length; i++) {
-if (powerUp[i].name === "heal") healPositions.push({ x: powerUp[i].position.x, y: powerUp[i].position.y });
+for (let i = powerUp.length - 1; i >= 0; i--) {
+if (powerUp[i].name === "heal") {
+const where = { x: powerUp[i].position.x, y: powerUp[i].position.y }
+Matter.Composite.remove(engine.world, powerUp[i]);
+powerUp.splice(i, 1);
+powerUps.spawn(where.x, where.y, "Casimir");
@@ -17,2 +19,0 @@
-for (let i = powerUp.length - 1; i >= 0; i--) {
-if (powerUp[i].name === "heal") powerUp.splice(i, 1);
@@ -20 +20,0 @@
-for (const pos of healPositions) powerUps.spawn(pos.x, pos.y, "Casimir");
```

### tech:quintessence  (12 lines; C: techList "quintessence")
```diff
@@ -14,11 +14 @@
-let cycle = () => {
-if (powerUps.research.count > 0 && powerUps.research.count !== Infinity) {
-if (m.alive) requestAnimationFrame(cycle);
-if (!simulation.paused && !simulation.isChoosing) {
-powerUps.research.changeRerolls(-1)
-this.researchUsed++
-powerUps.spawnDelay("coupling", this.couplingToResearch)
-}
-}
-}
-requestAnimationFrame(cycle);
+simulation.queueAction({ type: "quintessence" })
```

### techDesc:Meissner effect  (12 lines; C: none found)
```diff
@@ -1 +1,11 @@
-description: "<strong>1.55x</strong> perfect diamagnetism <strong>radius</strong><br><strong>+22°</strong> perfect diamagnetism circular <strong>arc</strong>",
+descriptionFunction() {
+const field = m.fieldUpgrades[2]
+if (tech.isRay) {
+const stacks = Array.from({ length: this.maxCount }, (_, i) => i + 1)
+const lengths = stacks.map(count => Number((field.rayScale(count) / field.rayScale(0)).toFixed(2)))
+const length = field.rayLength ? `<em style ="float: right;">(${Math.round(field.rayLength(this.count))})</em>` : ""
+return `<strong>${stacks.join(" / ")}</strong> stacks give <strong>perfect diamagnetism</strong><br><strong>${lengths.join("x / ")}x</strong> total length${len
+}
+const radius = Number((field.membraneRange(1) / field.membraneRange(0)).toFixed(2))
+const arc = Math.round(360 * (field.membraneArc(1) - field.membraneArc(0)))
+return `<strong>perfect diamagnetism</strong> is more <strong>aerostatic</strong><br><strong>${radius}x</strong> <strong>radius</strong> and <strong>+${arc}°</
```

### tech:plasma ball  (12 lines; C: techList "plasma ball")
```diff
@@ -8 +8 @@
-return m.fieldMode === 5 && !tech.isExtruder
+return m.fieldMode === 5 && tech.extruderRange === 15 && !tech.isElectricPotential
@@ -10 +10,9 @@
-requires: "plasma torch, not extruder",
+requires: "plasma torch, not refractory metal, electric potential",
+warmUp() {
+if (m.plasmaBall) {
+m.draw()
+const ring = radius => m.plasmaBall.ring.map(p => ({ x: m.pos.x + radius * p.ux, y: m.pos.y + radius * p.uy }))
+m.plasmaBall.drawBlob(ring(60), m.pos.x, m.pos.y, 0.7)
+for (const alpha of [1, 0.5, 0.1]) m.plasmaBall.drawBlob(ring(300), m.pos.x, m.pos.y, alpha)
+}
+},
```

### gun:spores  (12 lines; C: b.guns "spores")
```diff
@@ -3 +3 @@
-return `toss <strong class='color-p' style='letter-spacing: 2px;'>sporangium</strong> that discharges ${b.guns[6].nameString("s")}<br>${b.guns[6].nameString("s
+return `toss <strong class='spore' data-help='spore' style='letter-spacing: 2px;'>sporangium</strong> that discharges ${b.guns[6].nameString("s")}<br>${b.guns[
@@ -11 +11 @@
-return `<strong class='color-p' style='letter-spacing: -0.8px;'>flea${suffix}</strong>`
+return `<strong class='spore' data-help='spore' style='letter-spacing: -0.8px;'>flea${suffix}</strong>`
@@ -13,3 +13,3 @@
-return `<strong class='color-p' style='letter-spacing: -0.8px;'>worm${suffix}</strong>`
-} else {
-return `<strong class='color-p' style='letter-spacing: 2px;'>spore${suffix}</strong>`
+return `<strong class='spore' data-help='spore' style='letter-spacing: -0.8px;'>worm${suffix}</strong>`
+} else {
+return `<strong class='spore' data-help='spore' style='letter-spacing: 2px;'>spore${suffix}</strong>`
@@ -104 +103,0 @@
-simulation.mouseInGame.x
@@ -152,0 +152 @@
+let len
```

### m:setMovement  (12 lines; C: msetMovement())
```diff
@@ -10 +10,2 @@
-coyoteCycles: 5,
+coyoteCycles: 8,
+jumpBufferCycles: 7,
@@ -38 +39,8 @@
-airSpeedLimit: 125,
+airSpeedLimit: 25,
+airTurnFx: 1.5,
+shortJumpDamp: 0.85,
+apexGravity: 0.6,
+apexSpeed: 3,
+ceilingSlide: 14,
+ledgeStep: 30,
+ledgeClimbSpeed: 3,
```

### powerUps:spawnStartingPowerUps  (12 lines; C: powerupsspawnStartingPowerUps())
```diff
@@ -2,3 +2,3 @@
-if (level.levelsCleared < 4 || simulation.difficultyMode < 2) {
-if (level.levelsCleared > 1 && simulation.difficultyMode < 7) powerUps.spawn(x, y, "tech")
-if (b.inventory.length === 0) {
+if (level.levelsCleared <= 4 || simulation.difficultyMode < 2) {
+if (level.levelsCleared > 1 && level.levelsCleared <= 4 && !simulation.difficultyOptions.isFewerTech) powerUps.spawn(x, y, "tech")
+if (b.inventory.length === 0 && level.levelsCleared >= powerUps.difficulty.equipmentDelay()) {
@@ -7 +7 @@
-powerUps.spawn(x - 22, y - 50, "ammo", false);
+if (!simulation.difficultyOptions.isLateEquipment || level.levelsCleared > 0) powerUps.spawn(x - 22, y - 50, "ammo", false);
@@ -9 +9 @@
-} else if (b.inventory.length === 1) {
+} else if (b.inventory.length === 1 && level.levelsCleared >= powerUps.difficulty.equipmentDelay()) {
@@ -19 +19 @@
-for (let i = 0; i < 3; i++) powerUps.spawnRandomPowerUp(x, y);
+for (let i = 0; i < 3; i++) powerUps.spawnRandomPowerUp(x, y, !simulation.difficultyOptions.isFewerAmmoHeal || i === 0);
```

### lore:init  (12 lines; C: none found)
```diff
@@ -1,0 +2 @@
+if (!window.speechSynthesis) return
@@ -6,4 +7,7 @@
-/**
-* @param {string} say - The text to speak
-* @param {string} type - us, uk, au, in, ca, ie
-*/
+library: {
+'us': { lang: 'en-US', names: ['Jenny', 'Aria', 'Guy', 'Google US English', 'Samantha'] },
+'uk': { lang: 'en-GB', names: ['Sonia', 'Libby', 'Ryan', 'Google UK English', 'Serena'] },
+'au': { lang: 'en-AU', names: ['Natasha', 'William', 'Google Australian English', 'Karen'] },
+'in': { lang: 'en-IN', names: ['Neerja', 'Prabhat', 'Google India English', 'Rishi', 'Veena'] },
+'ca': { lang: 'en-CA', names: ['Clara', 'Liam', 'Google Canada English', 'Linda', 'Moira'] },
+},
```

### level:arena  (12 lines; C: levelarena())
```diff
@@ -83,2 +83,2 @@
-g.Fx = tech.baseFx * g.fieldFx * tech.squirrelFx * tech.fastTime / genisis.mass
-g.jumpForce = tech.baseJumpForce * g.fieldJump * tech.squirrelJump * tech.fastTimeJump / genisis.mass / genisis.mass
+g.Fx = tech.baseFx * g.fieldFx * m.squirrelFx * tech.fastTime / genisis.mass
+g.jumpForce = tech.baseJumpForce * g.fieldJump * m.squirrelJump * tech.fastTimeJump / genisis.mass / genisis.mass
@@ -845 +845 @@
-sword.collisionFilter.mask = cat.mobBullet | cat.powerup | cat.mob;
+sword.collisionFilter.mask = cat.mobBullet | cat.powerUp | cat.mob;
@@ -914 +914 @@
-m.energy += 0.04;
+m.addEnergy(0.04);
@@ -921 +921 @@
-m.energy += 0.04;
+m.addEnergy(0.04);
@@ -1653 +1653 @@
-sword.collisionFilter.mask = cat.mobBullet | cat.powerup | cat.mob;
+sword.collisionFilter.mask = cat.mobBullet | cat.powerUp | cat.mob;
```

### m:setMaxHealth  (11 lines; C: msetMaxHealth())
```diff
@@ -5,2 +5,3 @@
-level.reducedHealthLost = Math.max(0, m.health - m.maxHealth * 0.5)
-m.maxHealth *= 0.5
+const scale = (simulation.difficultyOptions.isStrongerConstraints) ? 0.3 : 0.6
+level.reducedHealthLost = Math.max(0, m.health - m.maxHealth * scale)
+m.maxHealth *= scale
@@ -8,3 +9,3 @@
-document.getElementById("health-bg").style.width = `${Math.floor(300 * m.maxHealth)}px`
-document.getElementById("defense-bar").style.width = Math.max(0, Math.floor(300 * m.maxHealth * (1 - m.defense()))) + "px";
-if (isMessage) simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-h'>maxHealth</span> <span class='color-symbol'>=</span> ${m.maxHea
+document.getElementById("health-bg").style.width = `${Math.floor(m.healthBarWidth(m.maxHealth))}px`
+document.getElementById("defense-bar").style.width = Math.max(0, Math.floor(m.healthBarWidth(m.maxHealth) * (1 - m.defense()))) + "px";
+if (isMessage) simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-h' data-help='health'>maxHealth</span> <span class='color-symbol'>
```

### m:holding  (11 lines; C: mholding())
```diff
@@ -5,0 +6,10 @@
+const vertices = m.holdingTarget.vertices;
+let chargeVertices = m.holdingTarget.throwChargeVertices;
+if (!chargeVertices || chargeVertices.length !== vertices.length) {
+chargeVertices = m.holdingTarget.throwChargeVertices = vertices.map(v => ({ x: v.x, y: v.y }));
+} else {
+for (let i = 0; i < vertices.length; i++) {
+chargeVertices[i].x = vertices[i].x;
+chargeVertices[i].y = vertices[i].y;
+}
+}
@@ -12,0 +23 @@
+let fieldBlockCost
```

### powerUps:skinTechText  (11 lines; C: none found)
```diff
@@ -2,10 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title">
-<span style="position:relative;">
-<div class="circle-grid-skin"></div>
-<div class="circle-grid-skin-eye"></div>
-</span>
-&nbsp; &nbsp; &nbsp; &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+return powerUps.techCard(choose, click, `<span style="position:relative;"><div class="circle-grid-skin"></div><div class="circle-grid-skin-eye"></div></span>`,
```

### index:if#18  (11 lines; C: if())
```diff
@@ -1,3 +1,4 @@
-if (localSettings.difficultyCompleted === undefined) {
-localSettings.difficultyCompleted = [null, false, false, false, false, false, false, false]
-localStorage.setItem("localSettings", JSON.stringify(localSettings));
+if (localSettings.fpsCapDefault === 'max') {
+simulation.fpsCapDefault = 999999999;
+} else {
+simulation.fpsCapDefault = Number(localSettings.fpsCapDefault)
@@ -5,3 +6 @@
-if (localSettings.difficultyMode === undefined) localSettings.difficultyMode = "2"
-simulation.difficultyMode = localSettings.difficultyMode
-lore.setTechGoal()
+document.getElementById("fps-select").value = localSettings.fpsCapDefault
```

### level:dungeon  (11 lines; C: leveldungeon())
```diff
@@ -1,0 +2 @@
+let best, dong
@@ -932 +933 @@
-text += `<div class="choose-grid-module" onclick="powerUps.loadOut.choose(4)"><div class="grid-title"><div class="circle-grid tech" style="background-image: ra
+text += `<div class="choose-grid-module" onclick="powerUps.loadOut.choose(4)"><div class="grid-title"><div class="circle-grid tech" style="background-image: ra
@@ -969,0 +971 @@
+let results, sides
@@ -1523 +1525 @@
-ctx.lineWidth = 2 * tech.wavePacketDamage
+ctx.lineWidth = 2
@@ -1975,3 +1977 @@
-ctx.strokeStyle = randomColor({
-hue: "#FF00FF"
-});
+ctx.strokeStyle = `hsl(${300 + 30 * (Math.random() - 0.5)}, 100%, ${40 + 30 * Math.random()}%)`;
@@ -2115,0 +2116 @@
+/* Retired at the map author's request; keep the level here for a possible revision.
```

### tech:Meissner effect  (10 lines; C: techList "Meissner effect")
```diff
@@ -3 +3 @@
-maxCount: 1,
+maxCount: 3,
@@ -5,2 +5,2 @@
-frequency: 2,
-frequencyDefault: 2,
+frequency: 3,
+frequencyDefault: 3,
@@ -12 +12 @@
-tech.isBigField = true;
+tech.meissnerCount++
@@ -15 +15 @@
-tech.isBigField = false;
+tech.meissnerCount = 0
```

### tech:time crystals  (10 lines; C: techList "time crystals")
```diff
@@ -8 +8 @@
-return !tech.isGroundState && (m.fieldMode === 6 || m.fieldMode === 8)
+return !tech.isGroundState && (m.fieldMode === 6 || m.fieldMode === 8 || m.fieldMode === 11)
@@ -10 +10 @@
-requires: "time dilation or pilot wave, not ground state",
+requires: "time dilation, pilot wave, or portal, not ground state",
@@ -14,3 +13,0 @@
-this.descriptionFunction = function () {
-return `<strong>2.5x</strong> passive <strong class='color-f'>energy</strong> generation<br><em style ="float: right;">(+${(60 * m.fieldRegen * 60).toFixed(1)}
-}
@@ -21,3 +17,0 @@
-this.descriptionFunction = function () {
-return `<strong>2.5x</strong> passive <strong class='color-f'>energy</strong> generation<br><em style ="float: right;">(+${(150 * m.fieldRegen * 60).toFixed(1)
-}
```

### spawn:randomGroup  (10 lines; C: spawnrandomGroup())
```diff
@@ -3 +3,7 @@
-if (level.levelsCleared > 13) {
+if (spawn.isPacifistStarters()) {
+if (Math.random() < 0.55) {
+spawn.nodeGroup(x, y, "starter");
+} else {
+spawn.lineGroup(x, y, "starter");
+}
+} else if (level.levelsCleared > 13 && simulation.difficultyOptions.isMobTier23) {
@@ -15 +21 @@
-const t = spawn.mobTierSpawnOrder[level.levelsCleared]
+const t = spawn.mobTierSpawnOrder[Math.min(level.levelsCleared, 13)]
```

### spawn:laserTargetingBoss  (10 lines; C: spawnlaserTargetingBoss())
```diff
@@ -11 +11 @@
-me.accelMag = 0.00018 * Math.sqrt(simulation.accelScale);
+me.accelMag = 0.00018 * Math.sqrt(simulation.accelScale) * spawn.fasterBoss(1.3);
@@ -25,0 +26 @@
+me.cycleSpeed = spawn.fasterBoss(1.5)
@@ -26,0 +28 @@
+let best, c
@@ -41 +43 @@
-if (simulation.cycle % this.laserInterval > this.laserInterval / 2) {
+if (simulation.cycle * this.cycleSpeed % this.laserInterval > this.laserInterval / 2) {
@@ -71 +73 @@
-ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (this.laserInterval - simulation.cycle % this.laserInterval), 0, 2 * Math.PI);
+ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (this.laserInterval - simulation.cycle * this.cycleSpeed % this.laserInterval), 0, 2 * Math.PI);
@@ -76 +78 @@
-ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (simulation.cycle % this.laserInterval), 0, 2 * Math.PI);
+ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (simulation.cycle * this.cycleSpeed % this.laserInterval), 0, 2 * Math.PI);
```

### spawn:laser  (10 lines; C: spawnlaser())
```diff
@@ -8 +8 @@
-me.accelMag = 0.0001 * simulation.accelScale;
+me.accelMag = 0.0001 * simulation.accelScale * spawn.fasterMobs(1.3);
@@ -9,0 +10 @@
+me.cycleSpeed = spawn.fasterMobs(1.5)
@@ -22 +23,2 @@
-if (simulation.cycle % this.laserInterval > this.laserInterval / 2) {
+const time = simulation.cycle * this.cycleSpeed % this.laserInterval
+if (time > this.laserInterval / 2) {
@@ -52 +54 @@
-ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (this.laserInterval - simulation.cycle % this.laserInterval), 0, 2 * Math.PI);
+ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (this.laserInterval - time), 0, 2 * Math.PI);
@@ -57 +59 @@
-ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (simulation.cycle % this.laserInterval), 0, 2 * Math.PI);
+ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * time, 0, 2 * Math.PI);
```

### spawn:bodyRectCorner  (10 lines; C: spawnbodyRectCorner())
```diff
@@ -1,4 +1,6 @@
-bodyRectCorner(x, y, w = 800, h = 400, c = 25, properties) {
-w *= 0.5
-h *= 0.5
-const vector = `${w} -${h - c} ${w} ${h - c} ${w - c} ${h} -${w - c} ${h} -${w} ${h - c} -${w} -${h - c} -${w - c} -${h} ${w - c} -${h}`
+bodyRectCorner(x, y, w = 800, h = 400, c = 25, round = [true, true, true, true], properties) {
+if (round && !Array.isArray(round) && typeof round !== "boolean" && round.topRight === undefined && round.bottomRight === undefined && round.bottomLeft === und
+properties = round
+round = [true, true, true, true]
+}
+const vector = this.bodyRectCornerVector(w, h, c, round)
```

### powerUps:showDraft  (10 lines; C: none found)
```diff
@@ -11,4 +11 @@
-if (level.isNoPause) {
-} else {
-simulation.paused = true;
-}
+if (!level.isNoPause) simulation.paused = true;
@@ -22,0 +20 @@
+mouseMove.unlock()
@@ -24,4 +21,0 @@
-document.body.addEventListener('mousedown', mouseMove.pointerUnlock, { once: true });
-document.exitPointerLock();
-mouseMove.isPointerLocked = false
-mouseMove.reset()
```

### powerUps:fieldTechText  (10 lines; C: none found)
```diff
@@ -2,5 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title">
-<span style="position:relative;">
+return powerUps.techCard(choose, click, `<span style="position:relative;">
@@ -9,3 +5 @@
-</span>
-&nbsp; &nbsp; &nbsp; &nbsp; &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+</span>`, "&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;")
```

### powerUps:gunTechText  (10 lines; C: none found)
```diff
@@ -2,5 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title">
-<span style="position:relative;">
+return powerUps.techCard(choose, click, `<span style="position:relative;">
@@ -9,3 +5 @@
-</span>
-&nbsp; &nbsp; &nbsp; &nbsp; &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+</span>`, "&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;")
```

### powerUps:onPickUp  (10 lines; C: powerupsonPickUp())
```diff
@@ -10 +10 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-f'>energy</span> = ${(100 * m.energy).toFixed(1)} <em>
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='energy' data-help='energy'>energy</span> = ${(100 * m.energy).toFixed(1)} <em>
@@ -20 +20 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-f'>energy</span> <span class='color-symbol'>-=</span> ${(10 * Math.pow(m.defense(
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='energy' data-help='energy'>energy</span> <span class='color-symbol'>-=</span> ${(10 * M
@@ -31 +31 @@
-m.energy += 2 * level.isReducedRegen;
+m.addEnergy(2 * level.isReducedRegen);
@@ -39 +39 @@
-m.energy += 2 * level.isReducedRegen;
+m.addEnergy(2 * level.isReducedRegen);
@@ -43 +43 @@
-if (tech.isMineDrop && bullet.length < 150 && Math.random() < 0.5) {
+if (tech.isMineDrop && b.shotCount() < 150 && Math.random() < 0.5) {
```

### index:if#8  (10 lines; C: if())
```diff
@@ -1,4 +1,4 @@
-if (e.button === 0) {
-input.fire = true;
-} else if (e.button === 2) {
-input.field = true;
+if (document.fullscreenElement) {
+mouseMove.lock()
+} else {
+mouseMove.unlock()
@@ -7 +7 @@
-document.body.addEventListener("mouseenter", (e) => {
+document.body.addEventListener("mouseup", (e) => {
```

### index:if#10  (10 lines; C: if())
```diff
@@ -1 +1 @@
-if (e.button === 1) {
+if (e.button === 0) {
@@ -3,2 +3,2 @@
-} else {
-input.fire = false;
+} else if (e.button === 2) {
+input.field = true;
@@ -6 +6 @@
-mouseMove.isMouseInWindow = false
+mouseMove.lock()
@@ -8 +8 @@
-document.body.addEventListener("wheel", (e) => {
+document.body.addEventListener("mouseenter", (e) => {
```

### level:temple  (10 lines; C: leveltemple())
```diff
@@ -1,0 +2 @@
+let addPartToMap
@@ -637,0 +639 @@
+let powerUpCollide
@@ -723 +725 @@
-m.energy += 0.005;
+m.addEnergy(0.005);
@@ -854 +856 @@
-m.energy += 0.003;
+m.addEnergy(0.003);
@@ -1114 +1116 @@
-level.exitCount + (input.down ? 8 : 2) > 100) {
+level.exitCount + (m.health < 0 ? 0.5 : 3) >= level.exit.chargeThreshold) {
@@ -1124 +1126 @@
-level.exitCount = 99 - (input.down ? 8 : 2);
+level.exitCount = level.exit.chargeThreshold - 1 - (m.health < 0 ? 0.5 : 3);
```

### level:underpass  (10 lines; C: levelunderpass())
```diff
@@ -1,0 +2 @@
+let best, dong, results
@@ -53,0 +55,2 @@
+const omega = new Image();
+omega.src = "https://raw.githubusercontent.com/Whyisthisnotavalable/image-yy/main/MOSHED-2023-4-20-12-55-58-removebg-preview.png";
@@ -232 +234,0 @@
-const omega = new Image();
@@ -235,2 +237 @@
-omega.src = "https://raw.githubusercontent.com/Whyisthisnotavalable/image-yy/main/MOSHED-2023-4-20-12-55-58-removebg-preview.png";
-ctx.drawImage(omega, 2775 + 50 - width, -650 - 50 - length, width * 2, length * 2)
+if (omega.complete && omega.naturalWidth) ctx.drawImage(omega, 2775 + 50 - width, -650 - 50 - length, width * 2, length * 2)
@@ -1009,0 +1011 @@
+let sides
@@ -1665 +1667 @@
-ctx.lineWidth = 2 * tech.wavePacketDamage
+ctx.lineWidth = 2
```

### tech:mass-energy equivalence  (9 lines; C: techList "mass-energy equivalence")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin && !tech.isPiezo && !tech.isRewindAvoidDeath && !tech.isAnnihilation && !tech.isNoDeath && !tech.isOverHeal
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin) && !tech.isPiezo && (isReplacingSkin || !tech.isRewindAvoidDeath) && !tech.isAnnihilation && !tech.isNoDeath && !tech.
@@ -25,4 +25 @@
-if (tech.isEnergyHealth) {
-document.getElementById("health").style.display = "none"
-document.getElementById("health-bg").style.display = "none"
-} else if (!level.isHideHealth) {
+if (!level.isHideHealth) {
```

### tech:exothermic process  (9 lines; C: techList "exothermic process")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -5,0 +6 @@
+isMobDeathTech: true,
@@ -13 +14 @@
-tech.isEnergyLoss = true;
+tech.isEnergyLoss++
@@ -16,2 +17,2 @@
-if (this.count && m.alive) m.damageDone /= this.damage
-tech.isEnergyLoss = false;
+if (this.count && m.alive) m.damageDone /= this.damage ** this.count
+tech.isEnergyLoss = 0;
```

### tech:plasma-bot  (9 lines; C: techList "plasma-bot")
```diff
@@ -11 +11 @@
-return m.fieldMode === 5 && !tech.isPlasmaBall && !tech.isExtruder && (build.isExperimentSelection || powerUps.research.count > 1)
+return m.fieldMode === 5 && !tech.isPlasmaBall && !tech.isPlasmaBoost && tech.extruderRange === 15 && !tech.isElectricPotential && (build.isExperimentSelection
@@ -13 +13 @@
-requires: "plasma torch, not extruder, plasma ball",
+requires: "plasma torch, not plasma ball, refractory metal, electric potential, dielectric",
@@ -22 +22,2 @@
-powerUps.research.expend(2)
+if (!build.isExperimentSelection) powerUps.spawn(m.pos.x, m.pos.y + 30, "field");
+powerUps.research.expend(3)
@@ -36 +37 @@
-powerUps.research.changeRerolls(2)
+powerUps.research.changeRerolls(3)
```

### spawn:laserBaby  (9 lines; C: spawnlaserBaby())
```diff
@@ -6 +6 @@
-me.accelMag = 0.00015 * simulation.accelScale;
+me.accelMag = 0.00015 * simulation.accelScale * spawn.fasterBoss(1.3);
@@ -7,0 +8 @@
+me.cycleSpeed = spawn.fasterBoss(1.5)
@@ -16 +17 @@
-if (simulation.cycle % this.laserInterval > this.laserInterval / 2) {
+if (simulation.cycle * this.cycleSpeed % this.laserInterval > this.laserInterval / 2) {
@@ -46 +47 @@
-ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (this.laserInterval - simulation.cycle % this.laserInterval), 0, 2 * Math.PI);
+ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (this.laserInterval - simulation.cycle * this.cycleSpeed % this.laserInterval), 0, 2 * Math.PI);
@@ -51 +52 @@
-ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (simulation.cycle % this.laserInterval), 0, 2 * Math.PI);
+ctx.arc(this.vertices[1].x, this.vertices[1].y, 1 + 0.3 * (simulation.cycle * this.cycleSpeed % this.laserInterval), 0, 2 * Math.PI);
```

### spawn:sprayBoss  (9 lines; C: spawnsprayBoss())
```diff
@@ -1 +1 @@
-sprayBoss(x, y, radius = 40, isSpawnBossPowerUp = true) {
+sprayBoss(x, y, radius = 40, isSpawnBossPowerUp = false) {
@@ -4,0 +5 @@
+me.speedScale = spawn.fasterBoss(1.2)
@@ -14 +15 @@
-me.damageReduction = 0.25
+me.damageReduction = 0.22
@@ -50,2 +51,2 @@
-if (Math.abs(this.velocity.y) < 9) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.03 });
-if (Math.abs(this.velocity.x) < 7) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.03, y: this.velocity.y });
+if (Math.abs(this.velocity.y) < 9 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.03 });
+if (Math.abs(this.velocity.x) < 7 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.03, y: this.velocity.y });
```

### m:defense  (9 lines; C: mdefense())
```diff
@@ -1,0 +2 @@
+if (tech.isHyperpolarisation || m.skin?.isPolarDefense) m.skin.updatePolarDefense()
@@ -8,2 +9,2 @@
-if (tech.isHarmDarkMatter) dmg *= (tech.isMoveDarkMatter || tech.isNotDarkMatter) ? 0.15625 : 0.3
-if (m.fieldMode === 0) dmg *= 0.99 ** m.coupling
+if (tech.isHarmDarkMatter) dmg *= (tech.isMoveDarkMatter || tech.isNotDarkMatter) ? ((tech.isGalacticHalo && tech.isNotDarkMatter) ? 0.25 / 2.2 : 0.15625) : 0.
+if (m.fieldMode === 0) dmg *= 0.992 ** m.coupling
@@ -18 +19 @@
-if (tech.isNoFireDefense && m.cycle > m.fireCDcycle + 120) dmg *= 0.3
+if (tech.isNoFireDefense && m.cycle > m.lastFireFieldCycle + 120) dmg *= 0.3
@@ -20,0 +22,2 @@
+if (tech.isScaleInvariance && player.scale < 1) dmg *= tech.isBijection ? 0.5 : 0.7
+if (tech.isLargePortal) dmg *= 0.6
```

### m:setHoldDefaults  (9 lines; C: msetHoldDefaults())
```diff
@@ -12,0 +13,5 @@
+m.fieldDrawRadius = 0
+if (m.plasmaBall) {
+Matter.Composite.remove(engine.world, m.plasmaBall);
+m.plasmaBall = null
+}
@@ -18,0 +24 @@
+if (m.isCloak) b.setBotsIntangible(false)
@@ -21 +27 @@
-m.airSpeedLimit = 125
+m.airSpeedLimit = 25
@@ -22,0 +29 @@
+m.FxAir = 0.016
```

### simulation:enableConstructMode  (9 lines; C: none found)
```diff
@@ -10,0 +11 @@
+let len
@@ -20,5 +21 @@
-if (level.isProcedural) {
-simulation.outputMapString(`spawn.randomMob(x+${x}, ${y}, 0);\n`);
-} else {
-simulation.outputMapString(`spawn.randomMob(${x}, ${y}, 0);\n`);
-}
+simulation.outputMapString(`[${x}, ${y}],\n`);
@@ -32 +28,0 @@
-console.log('hi')
@@ -66,0 +63 @@
+if (simulation.paused || simulation.isChoosing || build.isExperimentSelection || simulation.onTitlePage) return
```

### index:while  (9 lines; C: none found)
```diff
@@ -10,2 +10 @@
-function vertexCollision(v1, v1End, domains) {
-let results
+function vertexCollision(v1, v1End, domains, minHitDistance2 = 0) {
@@ -12,0 +12,6 @@
+const rayX = v1End.x - v1.x;
+const rayY = v1End.y - v1.y;
+const rayMinX = v1.x < v1End.x ? v1.x : v1End.x;
+const rayMaxX = v1.x > v1End.x ? v1.x : v1End.x;
+const rayMinY = v1.y < v1End.y ? v1.y : v1End.y;
+const rayMaxY = v1.y > v1End.y ? v1.y : v1End.y;
```

### index:if#9  (9 lines; C: if())
```diff
@@ -1,3 +1 @@
-if (e.button === 1) {
-input.fire = true;
-} else {
+if (e.button === 0) {
@@ -4,0 +3,2 @@
+} else if (e.button === 2) {
+input.field = false;
@@ -6 +5,0 @@
-mouseMove.isMouseInWindow = true
@@ -8 +7 @@
-document.body.addEventListener("mouseleave", (e) => {
+document.body.addEventListener("mousedown", (e) => {
```

### tech:nitinol  (8 lines; C: techList "nitinol")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin)
@@ -12 +12 @@
-m.damageReduction *= 0.5
+m.damageReduction *= 0.4
@@ -20 +20 @@
-m.damageReduction /= 0.5
+m.damageReduction /= 0.4
```

### tech:eigenstate  (8 lines; C: techList "eigenstate")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin) && !tech.isTransposition
@@ -10 +10 @@
-requires: "not skinned",
+requires: "not skinned, not exchange operator",
@@ -18 +18 @@
-window.removeEventListener("keydown", m.eigen.keyListener);
+m.eigen.clear();
```

### tech:microstates  (8 lines; C: techList "microstates")
```diff
@@ -3 +3 @@
-maxCount: 1,
+maxCount: 3,
@@ -12 +12 @@
-tech.isDamageFromBulletCount = true
+tech.isDamageFromBulletCount++
@@ -16 +16 @@
-tech.isDamageFromBulletCount = false
+tech.isDamageFromBulletCount = 0
@@ -18 +18 @@
-powerUps.research.changeRerolls(3)
+powerUps.research.changeRerolls(3 * this.count)
```

### tech:dynamical systems  (8 lines; C: techList "dynamical systems")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -13 +12,0 @@
-tech.isCloakingDamage = true
@@ -17 +15,0 @@
-tech.isCloakingDamage = false
@@ -19,2 +17,2 @@
-m.damageDone /= this.damage
-powerUps.research.changeRerolls(2)
+m.damageDone /= this.damage ** this.count
+powerUps.research.changeRerolls(2 * this.count)
```

### tech:fluoroantimonic acid  (8 lines; C: techList "fluoroantimonic acid")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -9 +9 @@
-requires: "maximum health above 100",
+requires: "max health above 100",
@@ -11 +11 @@
-tech.isAcidDmg = true;
+tech.isAcidDmg++
@@ -14 +14 @@
-tech.isAcidDmg = false;
+tech.isAcidDmg = 0;
```

### tech:propagation  (8 lines; C: techList "propagation")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("wave") || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote
+return tech.haveGunCheck("wave") || tech.isSoundBotUpgrade || (!!tech.isFallWave + !!tech.isNormalMode + !!tech.isEntanglement + !!tech.isCoyote > 1)
@@ -12,2 +12,2 @@
-tech.waveBeamSpeed *= 0.75;
-tech.waveBeamDamage *= 1.4
+tech.waveBeamSpeed *= 0.85;
+tech.waveBeamDamage *= 1.5
@@ -16 +16 @@
-tech.waveBeamSpeed = 11;
+tech.waveBeamSpeed = 10;
```

### tech:isotropic  (8 lines; C: techList "isotropic")
```diff
@@ -5,2 +5,2 @@
-frequency: 3,
-frequencyDefault: 3,
+frequency: 2,
+frequencyDefault: 2,
@@ -8 +8 @@
-return tech.isLongitudinal && tech.haveGunCheck("wave") && !tech.isBulletTeleport
+return !tech.isTransverse && tech.haveGunCheck("wave") && !tech.isPhaseVelocity
@@ -10 +10 @@
-requires: "wave, phonon, not uncertainty principle",
+requires: "wave, not phase velocity, transverse",
```

### tech:specular reflection  (8 lines; C: techList "specular reflection")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
@@ -8 +8 @@
-return (tech.haveGunCheck("laser") || (tech.haveGunCheck("laser") && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField || (tech.isLaserShot && t
+return (tech.haveGunCheck("laser") || (tech.haveGunCheck("mine") && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField || (tech.isLaserShot && te
@@ -10 +10 @@
-requires: "laser, not diffuse beam, pulse, slow light",
+requires: "laser, not diffuse beam, slow light",
```

### spawn:randomHigherTierMob  (8 lines; C: spawnrandomHigherTierMob())
```diff
@@ -2,4 +2,3 @@
-if (simulation.difficultyMode > 3) {
-const t = spawn.mobTierSpawnOrder[level.levelsCleared]
-const pickFrom = spawn.tier[t]
-const pick = pickFrom[Math.floor(Math.random() * pickFrom.length)];
+const pick = spawn.higherTierMobPick()
+if (!pick) return
+spawn.isHigherTierMobSpawned = true
@@ -7 +5,0 @@
-}
```

### spawn:zombie  (8 lines; C: spawnzombie())
```diff
@@ -31,2 +31,2 @@
-Matter.Query.ray(map, this.position, mob[i].position).length === 0 &&
-Matter.Query.ray(body, this.position, mob[i].position).length === 0
+!Matter.Query.rayAny(map, this.position, mob[i].position) &&
+!Matter.Query.rayAny(body, this.position, mob[i].position)
@@ -44 +44 @@
-(!this.target.alive || Matter.Query.ray(map, this.position, this.target.position).length !== 0)
+(!this.target.alive || Matter.Query.rayAny(map, this.position, this.target.position))
@@ -130 +130 @@
-me.accelMag = 0.0002
+me.accelMag = 0.0002 * spawn.fasterMobs(1.2)
```

### spawn:suckerBoss  (8 lines; C: spawnsuckerBoss())
```diff
@@ -8 +8,2 @@
-me.accelMag = 0.00004 * simulation.accelScale;
+me.speedScale = spawn.fasterBoss(1.2)
+me.accelMag = 0.00004 * simulation.accelScale * me.speedScale;
@@ -30,0 +32 @@
+me.seekerRate = Math.round(90 * spawn.fasterBoss(0.6))
@@ -32 +34 @@
-if (this.speed > 1) {
+if (this.speed > this.speedScale) {
@@ -48 +50 @@
-if (!(simulation.cycle % 90)) {
+if (!(simulation.cycle % this.seekerRate)) {
```

### b:respawnBots  (8 lines; C: brespawnBots())
```diff
@@ -33 +33 @@
-})
+}, !level.isSlowBots)
@@ -38,5 +38 @@
-if (tech.isIntangible && m.isCloak) {
-for (let i = 0; i < bullet.length; i++) {
-if (bullet[i].botType) bullet[i].collisionFilter.mask = cat.map | cat.bullet | cat.mobBullet | cat.mobShield
-}
-}
+if (tech.isIntangible && m.isCloak) b.setBotsIntangible(true)
```

### simulation:testingLoop  (8 lines; C: none found)
```diff
@@ -1,0 +2 @@
+level.exit.isDrawPending = false;
@@ -21,5 +21,0 @@
-for (let i = 0, len = mob.length; i < len; i++) {
-if (Vector.magnitudeSquared(Vector.sub(mob[i].position, simulation.mouseInGame)) < mob[i].radius * mob[i].radius) {
-console.log(mob[i])
-}
-}
@@ -31,0 +28 @@
+if (level.exit.isDrawPending) level.exit.drawAndCheck(true);
@@ -36,0 +34 @@
+extraCycles: 0,
```

### index:if  (8 lines; C: if())
```diff
@@ -26,7 +25,0 @@
-function getUrlVars() {
-let vars = {};
-window.location.href.replace(/[?&]+([^=&]+)=([^&]*)/gi, function (m, k, v) {
-vars[k] = v;
-});
-return vars;
-}
@@ -34 +26,0 @@
-const set = getUrlVars()
```

### index:if#7  (8 lines; C: if())
```diff
@@ -1,4 +1,2 @@
-if (e.button === 0) {
-input.fire = false;
-} else if (e.button === 2) {
-input.field = false;
+if (document.hidden && document.fullscreenElement) {
+document.exitFullscreen();
@@ -7 +5 @@
-document.body.addEventListener("mousedown", (e) => {
+const mouseMove = {
```

### index:if#15  (8 lines; C: if())
```diff
@@ -1,2 +1,2 @@
-if (localSettings.fpsCapDefault === 'max') {
-simulation.fpsCapDefault = 999999999;
+if (localSettings.key && localSettings.key.fullscreen) {
+input.key = localSettings.key
@@ -4 +4 @@
-simulation.fpsCapDefault = Number(localSettings.fpsCapDefault)
+input.setDefault()
@@ -6,2 +5,0 @@
-document.getElementById("fps-select").value = localSettings.fpsCapDefault
-if (!localSettings.banList) localSettings.banList = ""
```

### level:perplex  (8 lines; C: levelperplex())
```diff
@@ -15 +15 @@
-}, -Math.PI / 2)
+}, -Math.PI / 2, level.portalExit.launch, level.portalExit.launch)
@@ -22 +22 @@
-}, -Math.PI / 2)
+}, -Math.PI / 2, level.portalExit.launch, level.portalExit.launch)
@@ -109 +109 @@
-spawn.mapRect(800, -4200, 1800, -500);
+spawn.mapRect(800, -4700, 1800, 500);
@@ -119 +119 @@
-spawn.mapRect(350, -3000, 450, -1700);
+spawn.mapRect(350, -4700, 450, 1700);
```

### level:hold  (8 lines; C: levelhold())
```diff
@@ -16 +16 @@
-level.trainingText(`activate your <strong class= 'color-f'> field</strong> with <strong class="key-input-train">${input.key.field.replace('Key', '').replace('D
+level.trainingText(`activate your <strong class= 'energy'> field</strong> with <strong class="key-input-train">${input.key.field.replace('Key', '').replace('Di
@@ -21 +21 @@
-level.trainingText(`<s> activate your <strong class='color-f'> field</strong> with <strong class="key-input-train">${input.key.field.replace('Key', '').replace
+level.trainingText(`<s> activate your <strong class='energy' data-help='energy'> field</strong> with <strong class="key-input-train">${input.key.field.replace(
@@ -25 +25 @@
-level.trainingText(`<s>activate your <strong class='color-f'>field</strong> with <strong class="key-input-train">${input.key.field.replace('Key', '').replace('
+level.trainingText(`<s>activate your <strong class='energy' data-help='energy'>field</strong> with <strong class="key-input-train">${input.key.field.replace('K
@@ -29 +29 @@
-level.trainingText(`<s>activate your <strong class='color-f'>field</strong> with <strong class="key-input-train">${input.key.field.replace('Key', '').replace('
+level.trainingText(`<s>activate your <strong class='energy' data-help='energy'>field</strong> with <strong class="key-input-train">${input.key.field.replace('K
```

### tech:acoustic levitation  (7 lines; C: techList "acoustic levitation")
```diff
@@ -12 +12 @@
-tech.isCoyote = true
+tech.isCoyote = this.count + 1
@@ -18,4 +18 @@
-for (let i = 0; i < this.count; i++) {
-m.coyoteCycles -= 120 * this.count
-}
-if (m.coyoteCycles < 5) m.coyoteCycles = 5
+m.coyoteCycles = Math.max(5, m.coyoteCycles - 120 * this.count)
```

### tech:Gibbs free energy  (7 lines; C: techList "Gibbs free energy")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -11 +11 @@
-tech.isLowEnergyDamage = true;
+tech.isLowEnergyDamage++
@@ -13,0 +14 @@
+refundAmount: 0,
@@ -15 +16 @@
-tech.isLowEnergyDamage = false;
+tech.isLowEnergyDamage = 0;
```

### tech:ice crystal nucleation  (7 lines; C: techList "ice crystal nucleation")
```diff
@@ -9 +9 @@
-return tech.haveGunCheck("nail gun") && !tech.isRivets && !tech.isNeedles
+return tech.haveGunCheck("nail gun")
@@ -11 +11 @@
-requires: "nail gun, not rivets, needles",
+requires: "nail gun",
@@ -13,0 +14 @@
+b.guns[0].recordedAmmoPack = b.guns[0].ammoPack
@@ -22 +23 @@
-b.guns[0].ammoPack = b.guns[0].defaultAmmoPack;
+b.guns[0].ammoPack = b.guns[0].recordedAmmoPack || b.guns[0].defaultAmmoPack;
```

### spawn:secondaryBossChance  (7 lines; C: spawnsecondaryBossChance())
```diff
@@ -1,3 +1,3 @@
-secondaryBossChance(x, y, options = []) {
-if (simulation.difficultyMode > 2) {
-spawn.randomLevelBoss(x, y, options);
+secondaryBossChance(x, y, options = [], veto = []) {
+if (simulation.difficultyOptions.isSecondBoss) {
+spawn.randomLevelBoss(x, y, options, veto);
@@ -9,0 +10 @@
+isHigherTierMobSpawned: false,
```

### spawn:timeBoss  (7 lines; C: spawntimeBoss())
```diff
@@ -5,0 +6 @@
+me.speedScale = spawn.fasterBoss(1.2)
@@ -43,2 +44,2 @@
-if (Math.abs(this.velocity.y) < 10) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.02 });
-if (Math.abs(this.velocity.x) < 7) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.02, y: this.velocity.y });
+if (Math.abs(this.velocity.y) < 10 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x, y: this.velocity.y * 1.02 });
+if (Math.abs(this.velocity.x) < 7 * this.speedScale) Matter.Body.setVelocity(this, { x: this.velocity.x * 1.02, y: this.velocity.y });
@@ -46 +47 @@
-if (this.isInvulnerable) {
+if (this.isPhaseInvulnerable) {
```

### simulation:runEphemera  (7 lines; C: simulationrunEphemera())
```diff
@@ -3 +3 @@
-simulation.ephemera[i].do();
+simulation.ephemera[i]?.do();
@@ -14,0 +15 @@
+gDefault: 0.0024,
@@ -24,0 +26 @@
+isStartingGame: false,
@@ -31,0 +34 @@
+difficultyOptions: {},
@@ -38 +41 @@
-molecularMode: Math.floor(4 * Math.random()),
+molecularMode: Math.floor(5 * Math.random()),
```

### index:choosePowerUp  (7 lines; C: none found)
```diff
@@ -21,0 +22 @@
+if (tech.isOneGun && b.inventory.length > 0) tech.removeTech("integrated armament", false)
@@ -32,3 +33 @@
-simulation.molecularMode++
-if (simulation.molecularMode > i - 1) simulation.molecularMode = 0
-m.fieldUpgrades[i].description = m.fieldUpgrades[i].setDescription()
+m.fieldUpgrades[4].nextMode()
@@ -37 +36 @@
-${m.fieldUpgrades[i].description}</div>`
+${m.fieldUpgrades[i].descriptionFunction()}</div>`
```

### lore:testSpeechAPI  (7 lines; C: none found)
```diff
@@ -2,5 +2 @@
-if ('speechSynthesis' in window) {
-lore.isSpeech = true
-} else {
-lore.isSpeech = false
-}
+lore.isSpeech = 'speechSynthesis' in window
@@ -8 +3,0 @@
-rate: 1,
```

### tech:CPT symmetry  (6 lines; C: techList "CPT symmetry")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin && m.fieldUpgrades[m.fieldMode].name !== "standing wave" && !tech.isEnergyHealth
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin) && m.fieldUpgrades[m.fieldMode].name !== "standing wave" && (isReplacingSkin || !tech.isEnergyHealth)
@@ -10 +10 @@
-requires: "not skinned, standing wave, max energy reduction, mass-energy",
+requires: "not skinned, standing wave, mass-energy",
```

### tech:salvo  (6 lines; C: techList "salvo")
```diff
@@ -6 +6 @@
-allowed: () => b.inventory.length > 1 && !tech.isGunChoice && !tech.isGunCycle && (powerUps.research.count > 2 || build.isExperimentSelection) && !localSetting
+allowed: () => b.inventory.length > 1 && !tech.isGunChoice && !tech.isGunCycle && !localSettings.isHideHUD,
@@ -10 +9,0 @@
-powerUps.research.expend(2)
@@ -14,3 +12,0 @@
-if (this.count && m.alive) {
-powerUps.research.changeRerolls(2)
-}
```

### tech:aerostat  (6 lines; C: techList "aerostat")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -11 +11 @@
-tech.isOffGroundDamage = true
+tech.isOffGroundDamage++
@@ -14 +14 @@
-tech.isOffGroundDamage = false
+tech.isOffGroundDamage = 0
```

### techDesc:aerostat  (6 lines; C: none found)
```diff
@@ -2,3 +2,3 @@
-const damage = (tech.isOffGroundDamage && !m.onGround && (m.cycle - m.lastOnGroundCycle) > 65) ? 2.5 : 1
-const infoText = this.count ? `<em style ="float: right;">(${damage.toFixed(0)}x)</em>` : ""
-return `<strong>2.5x</strong> <strong class='color-d'>damage</strong> while <strong>off</strong> the <strong>ground</strong><br><em>for <strong>></strong> <str
+const damage = (tech.isOffGroundDamage && !m.onGround && (m.cycle - m.lastOnGroundCycle) > 65) ? 1 + 1.5 * tech.isOffGroundDamage : 1
+const infoText = this.count ? `<em style ="float: right;">(${damage.toFixed(1)}x)</em>` : ""
+return `<strong>2.5x</strong> <strong class='color-d' data-help='damage'>damage</strong> while <strong>off</strong> the <strong>ground</strong><br><em>for <str
```

### tech:simulated annealing  (6 lines; C: techList "simulated annealing")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -11 +11 @@
-tech.slowFire = 1.25
+tech.slowFire *= 1.25
@@ -15 +15 @@
-if (this.count && m.alive) m.damageDone /= this.damage
+if (this.count && m.alive) m.damageDone /= this.damage ** this.count
```

### techDesc:inverse  (6 lines; C: none found)
```diff
@@ -2 +2 @@
-let text = `when <span class="color-paused">PAUSED</span> get a slider that balances<br>`
+let text = `when <span class="color-paused" data-help="pause">PAUSED</span> get a slider that balances<br>`
@@ -5,2 +5,2 @@
-text += `<em>(<span class="ammo-label">${(1 / tech.inverseFireRate).toFixed(2)}</span>x maximum <strong class='color-f'>energy</strong>)</em>
-<em style ="float: right;">(<span class="fire-label">${tech.inverseFireRate.toFixed(1)}</span>x fire rate)</em>`
+text += `<em>(<span class="ammo-label">${(1 / tech.inverseFireRate).toFixed(2)}</span>x max <strong class='energy' data-help='energy'>energy</strong>)</em>
+<span class="color-fire-rate" style ="float: right;" data-help="fire-rate">(<span class="fire-label">${tech.inverseFireRate.toFixed(1)}</span>x fire rate)</spa
```

### techDesc:proportional  (6 lines; C: none found)
```diff
@@ -2 +2 @@
-let text = `when <span class="color-paused">PAUSED</span> get a slider that balances<br>`
+let text = `when <span class="color-paused" data-help="pause">PAUSED</span> get a slider that balances<br>`
@@ -6,2 +6,2 @@
-text += `<em>(<span class="prop-damage">${tech.proportionality.toFixed(1)}</span>x <strong class='color-d'>damage</strong>)</em>
-<em style ="float: right;">(<span class="prop-reduction">${Math.pow(tech.proportionality, 1.631).toFixed(2)}</span>x <strong class='color-defense'>damage taken
+text += `<em>(<span class="prop-damage">${tech.proportionality.toFixed(1)}</span>x <strong class='color-d' data-help='damage'>damage</strong>)</em>
+<em style ="float: right;">(<span class="prop-reduction">${Math.pow(tech.proportionality, 1.631).toFixed(2)}</span>x <strong class='color-defense' data-help='d
```

### tech:BEAM robotics  (6 lines; C: techList "BEAM robotics")
```diff
@@ -9 +9 @@
-return b.totalBots() > 5 && powerUps.research.count > 2
+return b.totalBots() > 5 && powerUps.research.count > 2 && !b.hasBotUpgrade()
@@ -11 +11 @@
-requires: "at least 6 bots",
+requires: "at least 6 bots, no bot upgrade",
@@ -63 +63 @@
-simulation.inGameConsole(`tech.isOrbitalBotUpgrade = true`)
+simulation.inGameConsole(`tech.isOrbitBotUpgrade = true`)
```

### tech:control theory  (6 lines; C: techList "control theory")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -11 +11 @@
-tech.isMaxHealthDamage = true;
+tech.isMaxHealthDamage++
@@ -14 +14 @@
-tech.isMaxHealthDamage = false;
+tech.isMaxHealthDamage = 0;
```

### tech:negative feedback  (6 lines; C: techList "negative feedback")
```diff
@@ -2 +2 @@
-maxCount: 1,
+maxCount: 3,
@@ -11 +11 @@
-tech.isLowHealthDmg = true;
+tech.isLowHealthDmg++
@@ -14 +14 @@
-tech.isLowHealthDmg = false;
+tech.isLowHealthDmg = 0;
```

### tech:Lie group  (6 lines; C: techList "Lie group")
```diff
@@ -2 +2 @@
-maxCount: 4,
+maxCount: 5,
@@ -8 +8 @@
-list: ["coupling", "boost", "research", "ammo"],
+list: ["coupling", "boost", "research", "ammo", "qubit"],
@@ -17 +17 @@
-this.list = ["coupling", "boost", "research", "ammo"]
+this.list = ["coupling", "boost", "research", "ammo", "qubit"]
```

### tech:rivet gun  (6 lines; C: techList "rivet gun")
```diff
@@ -8 +8 @@
-return ((tech.haveGunCheck("nail gun") && !tech.nailInstantFireRate && !tech.isRicochet) || (tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isFoamSh
+return ((tech.haveGunCheck("nail gun") && !tech.nailInstantFireRate && !tech.isRicochet) || (tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isFoamSh
@@ -10 +10 @@
-requires: "nail gun, shotgun, not ice crystal, needles, pneumatic actuator, rivet",
+requires: "nail gun, shotgun, not needles, ice-shot, nail-shot, foam-shot, worm-shot, flea-shot, photonic crystal, pneumatic actuator, ricochet",
@@ -11,0 +12 @@
+let i, len
@@ -20,0 +22 @@
+let i, len
```

### tech:bound state  (6 lines; C: techList "bound state")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("wave") && !tech.isLongitudinal
+return tech.haveGunCheck("wave") || tech.isSoundBotUpgrade || (!!tech.isFallWave + !!tech.isNormalMode + !!tech.isEntanglement + !!tech.isCoyote > 1)
@@ -10 +10 @@
-requires: "wave, not phonon",
+requires: "wave",
@@ -12 +12 @@
-tech.waveReflections += 2
+tech.waveReflections++
```

### tech:sympathetic resonance  (6 lines; C: techList "sympathetic resonance")
```diff
@@ -8 +8 @@
-return (tech.isLongitudinal && tech.haveGunCheck("wave")) || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote
+return (tech.haveGunCheck("wave")) || tech.isSoundBotUpgrade || (!!tech.isFallWave + !!tech.isNormalMode + !!tech.isEntanglement + !!tech.isCoyote > 1)
@@ -10 +10 @@
-requires: "wave, phonon",
+requires: "wave",
@@ -12,0 +13 @@
+tech.phononWaveCD = 0
@@ -15,0 +17 @@
+tech.phononWaveCD = 0
```

### tech:siphonaptera  (6 lines; C: techList "siphonaptera")
```diff
@@ -5,2 +5,2 @@
-frequency: 3,
-frequencyDefault: 3,
+frequency: 2,
+frequencyDefault: 2,
@@ -8 +8 @@
-return (tech.haveGunCheck("spores") || tech.sporesOnDeath > 0 || (m.fieldMode === 4 && simulation.molecularMode === 0) || (tech.haveGunCheck("shotgun") && !tec
+return (tech.haveGunCheck("spores") || (m.fieldMode === 4 && simulation.molecularMode === 0) || (tech.haveGunCheck("shotgun") && !tech.isRivets && !tech.isLase
```

### tech:nematodes  (6 lines; C: techList "nematodes")
```diff
@@ -5,2 +5,2 @@
-frequency: 3,
-frequencyDefault: 3,
+frequency: 2,
+frequencyDefault: 2,
@@ -8 +8 @@
-return (tech.haveGunCheck("spores") || tech.sporesOnDeath > 0 || (m.fieldMode === 4 && simulation.molecularMode === 0) || (tech.haveGunCheck("shotgun") && !tec
+return (tech.haveGunCheck("spores") || (m.fieldMode === 4 && simulation.molecularMode === 0) || (tech.haveGunCheck("shotgun") && !tech.isRivets && !tech.isIceS
```

### tech:electrostatic induction  (6 lines; C: techList "electrostatic induction")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
@@ -8 +8 @@
-return tech.haveGunCheck("foam") || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine
+return tech.hasFoamSourceCheck()
```

### tech:nanoparticles  (6 lines; C: techList "nanoparticles")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
@@ -9 +9 @@
-return tech.haveGunCheck("foam") || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine
+return tech.hasFoamSourceCheck()
```

### tech:alternator  (6 lines; C: techList "alternator")
```diff
@@ -5,2 +5,2 @@
-frequency: 2,
-frequencyDefault: 2,
+frequency: 3,
+frequencyDefault: 3,
@@ -12,0 +13 @@
+if (b.guns[9].mode !== "railgun") b.guns[9].setMode("sweep")
@@ -15,0 +17 @@
+if (this.count) b.guns[9].setMode(b.guns[9].mode)
```

### tech:smelting  (6 lines; C: techList "smelting")
```diff
@@ -9 +9 @@
-return (tech.isRailGun ? 5 : 1) * (2 + 2 * this.count)
+return (b.guns[9].mode === "railgun" ? 5 : 1) * (2 + 2 * this.count)
@@ -12 +12 @@
-return tech.haveGunCheck("harpoon") && b.guns[9].ammo >= this.removeAmmo()
+return tech.haveGunCheck("harpoon") && (build.isExperimentSelection || b.guns[9].ammo >= this.removeAmmo())
@@ -15,0 +16 @@
+let i, len
@@ -28,0 +30 @@
+let i, len
```

### tech:infrared diode  (6 lines; C: techList "infrared diode")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("laser") || tech.isLaserBotUpgrade || (tech.haveGunCheck("laser") && tech.isLaserMine) || tech.isLaserField) && !tech.isPulseLaser &&
+return (tech.haveGunCheck("laser") || tech.isLaserBotUpgrade || (tech.haveGunCheck("mine") && tech.isLaserMine) || tech.isLaserField) && !tech.isTunableLaser &
@@ -10 +10 @@
-requires: "laser, not free-electron, pulse",
+requires: "laser, not acousto-optic modulator, free-electron, pulse",
@@ -17 +17 @@
-tech.laserColor = "#f02"
+tech.laserColor = "#f00"
```

### techDesc:plasma jet  (6 lines; C: none found)
```diff
@@ -3 +3,3 @@
-return `<strong>1.5x</strong> <strong class='color-plasma'>plasma</strong> <strong>ball</strong> radius<span style ="float: right;"><span class="underline">exp
+return `<strong>1.2x</strong> <strong class='color-plasma' data-help='plasma'>plasma</strong> <strong>ball</strong> radius<span style ="float: right;"><span cl
+} else if (m.fieldMode === 5) {
+return `<strong>1.5x</strong> <strong class='color-plasma' data-help='plasma'>plasma</strong> stream length<span style ="float: right;"><span class="expend" da
@@ -5 +7 @@
-return `<strong>1.5x</strong> <strong class='color-plasma'>plasma</strong> <strong>torch</strong> range<span style ="float: right;"><span class="underline">exp
+return `<strong>1.5x</strong> <strong class='color-plasma' data-help='plasma'>plasma-bot</strong> range<span style ="float: right;"><span class="expend" data-h
```

### tech:refractory metal  (6 lines; C: techList "refractory metal")
```diff
@@ -8 +8 @@
-return m.fieldMode === 5 && tech.isExtruder
+return m.fieldMode === 5 && !tech.isPlasmaBall
@@ -10 +10 @@
-requires: "extruder",
+requires: "plasma torch, not plasma ball",
@@ -12 +12 @@
-tech.extruderRange += 55
+tech.extruderRange += 45
```

### techDesc:refractory metal  (6 lines; C: none found)
```diff
@@ -1 +1,5 @@
-description: "<strong class='color-plasma'>extrude</strong> metals at a higher <strong class='color-plasma'>temperature</strong><br>increases effective <strong
+descriptionFunction() {
+const radius = width => width / 15
+const damage = width => (30 + width / 2) / 37.5
+const total = text => this.count ? `<em style ="float: right;">(${text})</em>` : ""
+return `<strong>${radius(60).toFixed(1)}x</strong> <strong class='color-plasma' data-help='plasma'>plasma</strong> stream radius${total(radius(tech.extruderRan
```

### tech:Lorentz transformation  (6 lines; C: techList "Lorentz transformation")
```diff
@@ -5 +5 @@
-frequency: 9,
+frequency: 3,
@@ -8 +8 @@
-return (m.fieldMode === 6 || m.fieldMode === 8) && (build.isExperimentSelection || powerUps.research.count > 2)
+return (m.fieldMode === 6 || m.fieldMode === 8 || m.fieldMode === 11) && (build.isExperimentSelection || powerUps.research.count > 2)
@@ -10 +10 @@
-requires: "time dilation or pilot wave",
+requires: "time dilation, pilot wave, or portal",
```

### tech:symbiosis  (6 lines; C: techList "symbiosis")
```diff
@@ -6,0 +7,2 @@
+isMobDeathTech: true,
+isHealTech: true,
@@ -8 +10 @@
-return m.fieldMode === 7
+return m.fieldMode === 7 || m.fieldMode === 6
@@ -10 +12 @@
-requires: "cloaking",
+requires: "time dilation, cloaking",
```

### gun:drones  (6 lines; C: b.guns "drones")
```diff
@@ -3 +3 @@
-return `deploy <strong>drones</strong> that smash into mobs<br>drones <strong>collect</strong> nearby power ups<br><strong>${0.5 * this.ammoPack.toFixed(0)}</s
+return `deploy <strong>drones</strong> that smash into mobs<br>drones <strong>collect</strong> nearby power ups<br><strong>${Number((0.5 * this.ammoPack).toFix
@@ -6,2 +6,2 @@
-ammoPack: 7.8,
-defaultAmmoPack: 7.8,
+ammoPack: 8.2,
+defaultAmmoPack: 8.2,
```

### gun:mine  (6 lines; C: b.guns "mine")
```diff
@@ -3 +3 @@
-return `toss a <strong>proximity</strong> mine that <strong>sticks</strong> to walls<br>refund <strong>undetonated</strong> mines on <strong>exiting</strong> l
+return `toss a <strong>proximity</strong> mine that <strong>sticks</strong> to walls<br>refund <strong>undetonated</strong> mines on <strong>exiting</strong> l
@@ -11 +11 @@
-return `<strong>foam</strong>`
+return `<strong data-help='foam'>foam</strong>`
@@ -21 +21 @@
-const speed = 40
+const speed = 36
```

### spawn:bomberBoss  (6 lines; C: spawnbomberBoss())
```diff
@@ -9 +9 @@
-me.fireFreq = 10 + Math.floor(70 * simulation.CDScale);
+me.fireFreq = Math.round((10 + Math.floor(70 * simulation.CDScale)) * spawn.fasterBoss(0.6));
@@ -13 +13 @@
-me.accelMag = Math.floor(10 * (Math.random() + 4.5)) * 0.00001 * simulation.accelScale;
+me.accelMag = Math.floor(10 * (Math.random() + 4.5)) * 0.00001 * simulation.accelScale * spawn.fasterBoss(1.2);
@@ -49 +49 @@
-me.fireFreq = 0.007 + Math.random() * 0.005;
+me.fireFreq = (0.007 + Math.random() * 0.005) / spawn.fasterMobs(0.6);
```

### m:setFieldRegen  (6 lines; C: msetFieldRegen())
```diff
@@ -4 +4 @@
-m.fieldRegen += 0.00003 * m.coupling
+m.fieldRegen += 0.00002667 * m.coupling
@@ -13 +13 @@
-m.fieldRegen = 0.001667
+m.fieldRegen = m.fieldUpgrades[5].isHighPower ? 0.0005 : 0.001667
@@ -19,0 +20,2 @@
+} else if (m.fieldMode === 11) {
+m.fieldRegen = 0.001334
```

### m:lookForBlock  (6 lines; C: mlookForBlock())
```diff
@@ -7 +7 @@
-if (Matter.Query.ray(map, body[i].position, m.pos).length === 0) {
+if (body[i].isNotHoldable) continue
@@ -9,2 +9 @@
-const looking = m.lookingAt(body[i]);
-if (dist < grabbing.targetRange + 30 && looking && !body[i].isNotHoldable) {
+if (dist < grabbing.targetRange + 30 && m.lookingAt(body[i]) && !Matter.Query.rayAny(map, body[i].position, m.pos)) {
@@ -13 +11,0 @@
-}
```

### powerUps:techText  (6 lines; C: none found)
```diff
@@ -2,5 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title"><div class="circle-grid-title tech"></div> &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+return powerUps.techCard(choose, click, `<div class="circle-grid-title tech"></div>`)
```

### powerUps:instantTechText  (6 lines; C: none found)
```diff
@@ -2,5 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title"> <div class="circle-grid-instant"></div> &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+return powerUps.techCard(choose, click, `<div class="circle-grid-instant"></div>`)
```

### powerUps:junkTechText  (6 lines; C: none found)
```diff
@@ -2,5 +2 @@
-const techCountText = tech.tech[choose].count > 0 ? `(${tech.tech[choose].count + 1}x)` : "";
-return `<div id = "junk-${choose}" class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${cli
-<div class="card-text">
-<div class="grid-title"><div class="circle-grid-title junk"></div> &nbsp; ${tech.tech[choose].name} ${techCountText}</div>
-${tech.tech[choose].descriptionFunction ? tech.tech[choose].descriptionFunction() : tech.tech[choose].description}</div></div>`
+return powerUps.techCard(choose, click, `<div class="circle-grid-title junk"></div>`)
```

### engine:playerOffGroundCheck  (6 lines; C: none found)
```diff
@@ -9,2 +9 @@
-if (m.checkHeadClear()) {
-if (m.crouch) {
+if (m.crouch && m.checkHeadClear()) {
@@ -13 +12 @@
-m.yOffGoal = m.yOffWhen.jump;
+m.yOffGoal = m.crouch ? m.yOffWhen.crouch : m.yOffWhen.jump;
@@ -18 +16,0 @@
-}
```

### level:nailGun  (6 lines; C: levelnailGun())
```diff
@@ -17 +17 @@
-level.trainingText(`use your <strong class='color-f'>field</strong> to pick up <div class="ammo-circle" style="border: none;"></div> for your <strong class='co
+level.trainingText(`use your <strong class='energy' data-help='energy'>field</strong> to pick up <div class="ammo-circle" style="border: none;"></div> for your
@@ -22 +22 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up <div class="ammo-circle" style="border: none;"></div> for your <strong class=
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up <div class="ammo-circle" style="border: none;"></div> for y
@@ -27 +27 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up <div class="ammo-circle" style="border: none;"></div> for your <strong class=
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up <div class="ammo-circle" style="border: none;"></div> for y
```

### level:mine  (6 lines; C: levelmine())
```diff
@@ -22 +22 @@
-level.trainingText(`<s>press the red <strong>button</strong> to spawn a <strong>mob</strong></s><br>turn the <strong>mobs</strong> into <strong class='color-bl
+level.trainingText(`<s>press the red <strong>button</strong> to spawn a <strong>mob</strong></s><br>turn the <strong>mobs</strong> into <strong class='block' d
@@ -26 +26 @@
-level.trainingText(`<s>press the red <strong>button</strong> to spawn a <strong>mob</strong><br>turn the <strong>mobs</strong> into <strong class='color-block'
+level.trainingText(`<s>press the red <strong>button</strong> to spawn a <strong>mob</strong><br>turn the <strong>mobs</strong> into <strong class='block' data-
@@ -30 +30 @@
-level.trainingText(`<s>press the red <strong>button</strong> to spawn a <strong>mob</strong><br>turn the <strong>mobs</strong> into <strong class='color-block'
+level.trainingText(`<s>press the red <strong>button</strong> to spawn a <strong>mob</strong><br>turn the <strong>mobs</strong> into <strong class='block' data-
```

### level:grenades  (6 lines; C: levelgrenades())
```diff
@@ -26 +26 @@
-<br>put a <strong class='color-block'>block</strong> on the <strong>button</strong> to active the <strong>elevator</strong>`)
+<br>put a <strong class='block' data-help='block'>block</strong> on the <strong>button</strong> to active the <strong>elevator</strong>`)
@@ -30 +30 @@
-level.trainingText(`<s>flip the <strong>switch</strong> to turn on the <strong>elevator</strong><br>put a <strong class='color-block'>block</strong> on the <st
+level.trainingText(`<s>flip the <strong>switch</strong> to turn on the <strong>elevator</strong><br>put a <strong class='block' data-help='block'>block</strong
@@ -35 +35 @@
-level.trainingText(`<s>flip the <strong>switch</strong> to turn on the <strong>elevator</strong><br>put a <strong class='color-block'>block</strong> on the <st
+level.trainingText(`<s>flip the <strong>switch</strong> to turn on the <strong>elevator</strong><br>put a <strong class='block' data-help='block'>block</strong
```

### level:diamagnetism  (6 lines; C: leveldiamagnetism())
```diff
@@ -35,0 +36 @@
+powerUps.spawn(level.exit.x + 50, level.exit.y - 40, "tech", false);
@@ -92 +93 @@
-ctx.drawImage(image, 1175 + 1200 - 250, -6650 + (2375 / 2) - 250, 500, 500)
+if (image.complete && image.naturalWidth) ctx.drawImage(image, 1175 + 1200 - 250, -6650 + (2375 / 2) - 250, 500, 500)
@@ -292,0 +294 @@
+let draw, query
@@ -372,0 +375 @@
+collisionFilter: { category: cat.map, mask: 0 },
@@ -378,0 +382 @@
+collisionFilter: { category: cat.map, mask: 0 },
```

### tech:Verlet integration  (5 lines; C: techList "Verlet integration")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
@@ -7,2 +8,2 @@
-allowed() {
-return !m.isAltSkin
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin)
```

### tech:Majorana fermion  (5 lines; C: techList "Majorana fermion")
```diff
@@ -12,0 +13 @@
+saveType: "majorana",
@@ -15 +16 @@
-const immuneTime = 90
+const immuneTime = 120
@@ -20 +21 @@
-this.CDcycle = m.cycle + 230
+this.CDcycle = m.cycle + 240
```

### tech:ergodicity  (5 lines; C: techList "ergodicity")
```diff
@@ -5,0 +6 @@
+isHealTech: true,
@@ -7 +8 @@
-return true
+return !tech.isHealingZone
@@ -9 +10 @@
-requires: "",
+requires: "not Brownian ratchet",
```

### techDesc:dividend  (5 lines; C: none found)
```diff
@@ -1,0 +2 @@
+const rate = tech.interestRateGuns || 0.5
@@ -9 +10 @@
-a *= 0.5 / b.inventory.length / 2
+a *= rate / b.inventory.length / 2
@@ -11 +12 @@
-return `at the start of each <strong>level</strong> spawn ${powerUps.orb.ammo(1)} equal to<br><strong>1.5x</strong> your average <strong class='color-ammo'>amm
+return `at the start of each <strong>level</strong> spawn ${powerUps.orb.ammo(1)} equal to<br><strong>${(rate / 2).toFixed(2)}x</strong> your average <strong c
```

### tech:super ball  (5 lines; C: techList "super ball")
```diff
@@ -11,0 +12 @@
+let i, len
@@ -17,0 +19,2 @@
+let i, len
+const wasOn = tech.oneSuperBall
@@ -19 +22 @@
-if (tech.oneSuperBall) {
+if (wasOn) {
```

### tech:no-cloning theorem  (5 lines; C: techList "no-cloning theorem")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
@@ -8 +9 @@
-return (m.fieldMode === 6 || m.fieldMode === 7)
+return (m.fieldMode === 6 || m.fieldMode === 7 || m.fieldMode === 11)
@@ -10 +11 @@
-requires: "cloaking, time dilation",
+requires: "cloaking, time dilation, portal",
```

### tech:patch  (5 lines; C: techList "patch")
```diff
@@ -7,0 +8 @@
+isHealTech: true,
@@ -9 +10 @@
-return m.fieldMode === 7 && !tech.isEnergyHealth
+return (m.fieldMode === 7 || m.fieldMode === 11) && !tech.isEnergyHealth
@@ -11 +12 @@
-requires: "metamaterial cloaking, not mass-energy",
+requires: "metamaterial cloaking, portal, not mass-energy",
```

### gun:grenades  (5 lines; C: b.guns "grenades")
```diff
@@ -3 +3 @@
-return `lob a single <strong>bouncy</strong> projectile<br><strong class='color-e'>explodes</strong> on <strong>contact</strong> or after <strong>1.5</strong> 
+return `lob a single <strong>bouncy</strong> projectile<br><strong class='explode' data-help='explode'>explodes</strong> on <strong>contact</strong> or after <
@@ -12 +12,2 @@
-m.fireCDcycle = m.cycle + Math.floor((m.crouch ? 35 : 27) * b.fireCDscale / countReduction);
+const cd = tech.isNeutronBomb ? (m.crouch ? 45 : 25) : (m.crouch ? 35 : 27)
+m.fireCDcycle = m.cycle + Math.floor(cd * b.fireCDscale / countReduction);
```

### spawn:laserBombingBoss  (5 lines; C: spawnlaserBombingBoss())
```diff
@@ -9 +9 @@
-me.accelMag = 0.00055 * Math.sqrt(simulation.accelScale);
+me.accelMag = 0.00055 * Math.sqrt(simulation.accelScale) * spawn.fasterBoss(1.2);
@@ -26 +26 @@
-me.targetingTime = 60 - Math.min(58, 3 * simulation.difficulty)
+me.targetingTime = (60 - Math.min(58, 3 * simulation.difficulty)) * spawn.fasterBoss(0.6)
@@ -27,0 +28 @@
+let best
```

### spawn:quadLaser  (5 lines; C: spawnquadLaser())
```diff
@@ -8 +8 @@
-me.accelMag = 0.0003
+me.accelMag = 0.0003 * spawn.fasterMobs(1.3)
@@ -10,0 +11 @@
+me.cycleSpeed = spawn.fasterMobs(1.5)
@@ -23 +24 @@
-this.cycle++
+this.cycle += this.cycleSpeed
```

### spawn:streamBoss  (5 lines; C: spawnstreamBoss())
```diff
@@ -6 +6,2 @@
-me.accelMag = 0.0001
+me.accelMag = 0.0001 * spawn.fasterBoss(1.2)
+me.restEnd = 100 + 170 * spawn.fasterBoss(0.6)
@@ -51 +52 @@
-} else if (this.cycle > 270) {
+} else if (this.cycle > this.restEnd) {
```

### m:wakeCheck  (5 lines; C: mwakeCheck())
```diff
@@ -16,5 +15,0 @@
-for (let i = 0, len = cons.length; i < len; i++) {
-if (cons[i].stiffness === 0) {
-cons[i].stiffness = cons[i].storeStiffness
-}
-}
```

### powerUps:constraintText  (5 lines; C: none found)
```diff
@@ -2,4 +2 @@
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title"><div class="circle-grid field"></div> &nbsp; ${m.fieldUpgrades[choose].name}</div>
-${m.fieldUpgrades[choose].description}</div></div>`
+return powerUps.card(`<div class="circle-grid field"></div> &nbsp; ${m.fieldUpgrades[choose].name}`, m.fieldUpgrades[choose].descriptionFunction(), click)
```

### powerUps:gunText  (5 lines; C: none found)
```diff
@@ -2,4 +2 @@
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title"><div class="circle-grid-title gun"></div> &nbsp; ${b.guns[choose].name}</div>
-${b.guns[choose].descriptionFunction()}</div></div>`
+return powerUps.card(`<div class="circle-grid-title gun"></div> &nbsp; ${b.guns[choose].name}`, b.guns[choose].descriptionFunction(), click)
```

### powerUps:fieldText  (5 lines; C: none found)
```diff
@@ -2,4 +2 @@
-return `<div class="choose-grid-module card-background ${level.blurryChoices && Math.random() < 0.6 ? "blurry-text" : ""}" onclick="${click}" onauxclick="${cli
-<div class="card-text">
-<div class="grid-title"><div class="circle-grid-title field"></div> &nbsp; ${m.fieldUpgrades[choose].name}</div>
-${m.fieldUpgrades[choose].description}</div></div>`
+return powerUps.card(`<div class="circle-grid-title field"></div> &nbsp; ${m.fieldUpgrades[choose].name}`, m.fieldUpgrades[choose].descriptionFunction(), click
```

### powerUps:addResearchToLevel  (5 lines; C: powerupsaddResearchToLevel())
```diff
@@ -2 +2,2 @@
-if ((level.levelsCleared < 17 - simulation.difficultyMode * 3) && mob.length) {
+if (simulation.difficultyOptions.isFewerResearch) return;
+if (mob.length) {
@@ -4,0 +6,2 @@
+} else {
+powerUps.spawn(level.exit.x + 50, level.exit.y - 50, "research", false);
```

### simulation:drawCursorCoolDown  (5 lines; C: none found)
```diff
@@ -4 +4 @@
-ctx.strokeStyle = "#000";
+ctx.strokeStyle = tech.isShotgunTiming && m.cycle < tech.shotgunTimingEndCycle ? "#f03" : "#000";
@@ -7 +6,0 @@
-ctx.strokeStyle = "#000";
@@ -9,2 +7,0 @@
-} else {
-ctx.strokeStyle = "#000";
```

### index:hideHUD  (5 lines; C: none found)
```diff
@@ -8,2 +8 @@
-document.getElementById("hide-hud").checked = localSettings.isHideHUD
-document.getElementById("hide-hud").classList.toggle("ticked")
+build.setSettingCheckbox("hide-hud", localSettings.isHideHUD)
@@ -17 +16 @@
-document.getElementById("defense-bar").style.width = Math.floor(300 * m.maxHealth * (1 - defense)) + "px";
+document.getElementById("defense-bar").style.width = Math.floor(m.healthBarWidth(m.maxHealth) * (1 - defense)) + "px";
```

### index:if#16  (5 lines; C: if())
```diff
@@ -1,2 +1,2 @@
-if (localSettings.banList.length === 0 || localSettings.banList === "undefined") {
-localSettings.banList = ""
+if (localSettings.loreCount === undefined) {
+localSettings.loreCount = 0
@@ -5 +4,0 @@
-document.getElementById("banned").value = localSettings.banList
```

### mob:playerPosRandomY  (5 lines; C: mobplayerPosRandomY())
```diff
@@ -1,0 +2 @@
+const where = this.playerTarget()
@@ -3,2 +4,2 @@
-x: player.position.x,
-y: player.position.y + (Math.random() - 0.5) * 110
+x: where.x,
+y: where.y + (Math.random() - 0.5) * 110
```

### level:vats  (5 lines; C: levelvats())
```diff
@@ -32 +32 @@
-}, -Math.PI / 2)
+}, -Math.PI / 2, level.portalExit.launch, level.portalExit.launch)
@@ -39 +39 @@
-}, -Math.PI / 2)
+}, -Math.PI / 2, level.portalExit.straight, level.portalExit.launch)
@@ -220,0 +221 @@
+let i
```

### level:commandeer  (5 lines; C: levelcommandeer())
```diff
@@ -14,2 +14,2 @@
-const portal = level.portal({ x: 443, y: -1636 }, Math.PI, { x: 21391.9, y: -1806.3 }, -Math.PI)
-const portal2 = level.portal({ x: 16838.3, y: -626.7 }, Math.PI, { x: 16882.8, y: -2566.5 }, -Math.PI)
+const portal = level.portal({ x: 443, y: -1636 }, Math.PI, { x: 21391.9, y: -1806.3 }, -Math.PI, level.portalExit.straight, level.portalExit.launch)
+const portal2 = level.portal({ x: 16838.3, y: -626.7 }, Math.PI, { x: 16882.8, y: -2566.5 }, -Math.PI, level.portalExit.straight, level.portalExit.launch)
@@ -32,0 +33 @@
+let waterFalSmoothlX
```

### tech:Higgs mechanism  (4 lines; C: techList "Higgs mechanism")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin && !m.isShipMode && !tech.isAlwaysFire
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin) && !m.isShipMode && !tech.isAlwaysFire
```

### tech:Hilbert space  (4 lines; C: techList "Hilbert space")
```diff
@@ -8,2 +8,2 @@
-allowed() {
-return !m.isAltSkin && !tech.isResearchReality && !tech.isSwitchReality
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin) && !tech.isResearchReality && !tech.isSwitchReality
```

### tech:depolarization  (4 lines; C: techList "depolarization")
```diff
@@ -7,2 +7,2 @@
-allowed() {
-return !m.isAltSkin
+allowed(isReplacingSkin = false) {
+return (isReplacingSkin || !m.isAltSkin)
```

### techDesc:reserve  (4 lines; C: none found)
```diff
@@ -2 +2 @@
-let text = `when <span class="color-paused">PAUSED</span> click<br>`
+let text = `when <span class="color-paused" data-help="pause">PAUSED</span> click<br>`
@@ -4 +4 @@
-text += `to spawn <button class="" onclick="tech.inputHTML.reserve(this)" type="button"><strong class='color-ammo'>ammo</strong></button> <span id="reserveOrbs
+text += `to spawn <button class="" onclick="tech.inputHTML.reserve(this)" type="button"><strong class='color-ammo'>ammo</strong></button> <span id="reserveOrbs
```

### tech:scrap refit  (4 lines; C: techList "scrap refit")
```diff
@@ -9 +9 @@
-return tech.botSpawner
+return tech.botSpawner || tech.isBarycenter || tech.isRewindBot || bullet.some(who => who.botType && who.endCycle !== Infinity)
@@ -11 +11 @@
-requires: "scrap bots",
+requires: "scrap bots, barycenter, causality bots, or defunct",
```

### tech:MACHO  (4 lines; C: techList "MACHO")
```diff
@@ -7 +7 @@
-return tech.isDarkMatter && !tech.isMoveDarkMatter && !tech.isDarkStar
+return tech.isDarkMatter && !tech.isMoveDarkMatter && !tech.isDarkStar && !tech.isGhostParticle
@@ -9 +9 @@
-requires: "dark matter, not entropic gravity, dark star",
+requires: "dark matter, not entropic gravity, dark star, ghost particle",
```

### tech:inductive charging  (4 lines; C: techList "inductive charging")
```diff
@@ -13,2 +13,2 @@
-if (m.immuneCycle < m.cycle && (m.crouch || m.ledgeCoyote) && m.fieldCDcycle < m.cycle) {
-m.energy += 7 * m.fieldRegen * level.isReducedRegen;
+if ((m.crouch || m.ledgeCoyote) && m.fieldCDcycle < m.cycle) {
+m.addEnergy(7 * m.fieldRegen * level.isReducedRegen);
```

### techDesc:Zenos paradox  (4 lines; C: none found)
```diff
@@ -2,2 +2,2 @@
-return `<strong>–5%</strong> of current ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"} every <s
-<strong>0.3x</strong> <strong class='color-defense'>damage taken</strong><em style ="float: right;">(${(5 * (tech.isEnergyHealth ? m.energy : m.health)).toFixe
+return `<strong>–5%</strong> of current ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h' data-hel
+<strong>0.3x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong><em style ="float: right;">(${(5 * (tech.isEnergyHealth ? m.energy
```

### tech:adiabatic healing  (4 lines; C: techList "adiabatic healing")
```diff
@@ -8 +8 @@
-return ((m.health / m.maxHealth) < 0.7 || build.isExperimentSelection) && tech.junkChance < 1
+return ((m.health / m.maxHealth) < 0.7 || build.isExperimentSelection) && tech.junkChance < 1 && !tech.isHealingZone
@@ -10 +10 @@
-requires: "under 70% health",
+requires: "under 70% health, not Brownian ratchet",
```

### techDesc:preserve  (4 lines; C: none found)
```diff
@@ -2 +2 @@
-let text = `when <span class="color-paused">PAUSED</span> click<br>`
+let text = `when <span class="color-paused" data-help="pause">PAUSED</span> click<br>`
@@ -4 +4 @@
-text += `to spawn <button class="" onclick="tech.inputHTML.preserve(this)" type="button"><strong class='color-h'>heal</strong></button> <span id="preserveOrbs"
+text += `to spawn <button class="" onclick="tech.inputHTML.preserve(this)" type="button"><strong class='color-h' data-help='health'>heal</strong></button> <spa
```

### tech:quenching  (4 lines; C: techList "quenching")
```diff
@@ -8 +8 @@
-return !tech.isEnergyHealth && !powerUps.healGiveMaxEnergy
+return !tech.isHealingZone && !tech.isEnergyHealth && !powerUps.healGiveMaxEnergy
@@ -10 +10 @@
-requires: "not mass-energy, ionization energy",
+requires: "not mass-energy, ionization energy, Brownian ratchet",
```

### techDesc:anthropic principle  (4 lines; C: none found)
```diff
@@ -2,2 +2,2 @@
-return `<span style = 'font-size:93%;'>once per level before you <strong>die</strong>, <span class="underline">expend</span> ${powerUps.orb.research(1)} to spa
-and ${tech.isEnergyHealth ? "gain full <strong class='color-f'>energy</strong>" : "<strong style='letter-spacing: 2px;'>stop time</strong> until <strong class=
+return `<span style = 'font-size:93%;'>once per level before you <strong>die</strong>, <span class="expend" data-help="expend">expend</span> ${powerUps.orb.res
+and ${tech.isEnergyHealth ? "gain full <strong class='energy' data-help='energy'>energy</strong>" : "<strong style='letter-spacing: 2px;'>stop time</strong> un
```

### techDesc:quantum immortality  (4 lines; C: none found)
```diff
@@ -3 +3 @@
-return `after <strong>dying</strong> continue in an <strong class='alt'>alternate reality</strong><br><strong>0.7x</strong> <strong class='color-defense'>damag
+return `after <strong>dying</strong> continue in an <strong class='alt' data-help='alternate-reality'>alternate reality</strong><br><strong>0.7x</strong> <stro
@@ -5 +5 @@
-return `<strong>0.7x</strong> <strong class='color-defense'>damage taken</strong>`
+return `<strong>0.7x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong>`
```

### techDesc:Unified Field Theory  (4 lines; C: none found)
```diff
@@ -20 +20 @@
-return `when <span class="color-paused">PAUSED</span> select your ${powerUps.orb.field()} ${menu}<br><strong>2x</strong> chance to get ${powerUps.orb.fieldTech
+return `when <span class="color-paused" data-help="pause">PAUSED</span> select your ${powerUps.orb.field()} ${menu}<br><strong>2x</strong> chance to get ${powe
@@ -35 +35 @@
-if (this.count > 1) {
+if (this.count > 0) {
```

### tech:vacuum energy  (4 lines; C: techList "vacuum energy")
```diff
@@ -6,2 +6,2 @@
-allowed: () => tech.Casimir,
-requires: "Casimir effect",
+allowed: () => tech.Casimir > 0 || tech.qubit > 0,
+requires: "Casimir effect or qubit",
```

### techDesc:vacuum energy  (4 lines; C: none found)
```diff
@@ -2,2 +2,2 @@
-return `after using ${powerUps.orb.coupling(1)} ${powerUps.orb.ammo(1)} ${powerUps.orb.boost(1)} ${powerUps.orb.heal(1)} ${powerUps.orb.Casimir(1)} ${powerUps.
-set <strong class='color-f'>energy</strong> to <strong>${(400 * m.maxEnergy).toFixed(0)}</strong>, or <strong>25%</strong> of the time set it to <strong>0</str
+return `after using ${powerUps.orb.coupling(1)} ${powerUps.orb.ammo(1)} ${powerUps.orb.boost(1)} ${powerUps.orb.heal(1)} ${powerUps.orb.Casimir(1)} ${powerUps.
+set <strong class='energy' data-help='energy'>energy</strong> to <strong>${(600 * m.maxEnergy).toFixed(0)}</strong>, or <strong>25%</strong> of the time set it
```

### tech:stimulated emission  (4 lines; C: techList "stimulated emission")
```diff
@@ -9 +9 @@
-requires: "below 1% duplication chance",
+requires: "below 100% duplication chance",
@@ -13 +13 @@
-if (!build.isExperimentSelection && !simulation.isTextLogOpen) simulation.circleFlare(0.20);
+if (!build.isExperimentSelection && !simulation.isTextLogOpen) simulation.circleFlare(0.22);
```

### tech:needle ice  (4 lines; C: techList "needle ice")
```diff
@@ -8 +8 @@
-return (tech.isNeedles || tech.isNeedles) && !tech.needleTunnel
+return (tech.isNeedles || (m.fieldMode === 4 && simulation.molecularMode === 4)) && !tech.needleTunnel
@@ -10 +10 @@
-requires: "nail gun, needle gun, not nanowires",
+requires: "needle gun or molecular assembler needles, not nanowires",
```

### tech:nanowires  (4 lines; C: techList "nanowires")
```diff
@@ -8 +8 @@
-return ((tech.haveGunCheck("nail gun") && tech.isNeedles) || (tech.isNeedles && tech.haveGunCheck("shotgun"))) && !tech.isNeedleIce
+return ((tech.haveGunCheck("nail gun") && tech.isNeedles) || (tech.isNeedles && tech.haveGunCheck("shotgun")) || (m.fieldMode === 4 && simulation.molecularMode
@@ -10 +10 @@
-requires: "nail gun, needle gun, not needle ice",
+requires: "needle gun or molecular assembler needles, not needle ice",
```

### tech:ceramics  (4 lines; C: techList "ceramics")
```diff
@@ -8 +8 @@
-return (!tech.isLargeHarpoon && tech.haveGunCheck("harpoon")) || tech.isNeedles || tech.isHookDefense
+return (!tech.isLargeHarpoon && tech.haveGunCheck("harpoon")) || tech.isHookDefense || tech.isNeedles || (m.fieldMode === 4 && simulation.molecularMode === 4)
@@ -10 +10 @@
-requires: "needle gun, harpoon, not Bessemer process",
+requires: "needle gun, molecular assembler needles, harpoon, not Bessemer process",
```

### tech:stress concentration  (4 lines; C: techList "stress concentration")
```diff
@@ -8 +8 @@
-return (tech.isNeedles || tech.isRivets) && !tech.isNailCrit && !tech.isIncendiary
+return (tech.isNeedles || tech.isRivets || (m.fieldMode === 4 && simulation.molecularMode === 4)) && !tech.isNailCrit && !tech.isIncendiary
@@ -10 +10 @@
-requires: "needles, rivets, not incendiary, supercritical fission",
+requires: "needles, molecular assembler needles, rivets, not incendiary, supercritical fission",
```

### tech:gauge  (4 lines; C: techList "gauge")
```diff
@@ -8 +8 @@
-return tech.hookNails + tech.isMineDrop + tech.isNailBotUpgrade + tech.fragments + tech.nailsDeathMob + (tech.haveGunCheck("super balls") + (tech.haveGunCheck(
+return (m.fieldMode === 4 && simulation.molecularMode === 4) || tech.hookNails + tech.isMineDrop + tech.isNailBotUpgrade + tech.fragments + tech.nailsDeathMob 
@@ -10 +10 @@
-requires: "nails, nail gun, rivets, shotgun, super balls, mine",
+requires: "nails, nail gun, rivets, shotgun, super balls, mine, molecular assembler needles",
```

### tech:supercritical fission  (4 lines; C: techList "supercritical fission")
```diff
@@ -8 +8 @@
-return (tech.isNailShot || tech.isNeedles || tech.isNailBotUpgrade || tech.haveGunCheck("nail gun") || tech.isRivets || ((tech.isMineDrop || tech.haveGunCheck(
+return ((m.fieldMode === 4 && simulation.molecularMode === 4) || tech.isNailShot || tech.isNeedles || tech.isNailBotUpgrade || tech.haveGunCheck("nail gun") ||
@@ -10 +10 @@
-requires: "nail gun, mine, needles, nails, rivets, not incendiary, stress concentration",
+requires: "nail gun, mine, needles, nails, rivets, molecular assembler needles, not incendiary, stress concentration",
```

### tech:irradiated  (4 lines; C: techList "irradiated")
```diff
@@ -9 +9 @@
-return tech.isNailBotUpgrade || tech.hookNails || tech.fragments || tech.nailsDeathMob || ((tech.isMineDrop || tech.haveGunCheck("mine")) && !(tech.isFoamMine 
+return (m.fieldMode === 4 && simulation.molecularMode === 4) || tech.isNailBotUpgrade || ((tech.isMineDrop || tech.haveGunCheck("mine")) && !(tech.isFoamMine |
@@ -11 +11 @@
-requires: "nail gun, nails, rivets, mine, ice-IX, blocks, not ceramic needles",
+requires: "nail gun, nails, rivets, mine, ice IX, blocks, molecular assembler needles",
```

### tech:nail-shot  (4 lines; C: techList "nail-shot")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("shotgun") && !tech.isIncendiary && !tech.isRivets && !tech.isIceShot && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea &&
+return tech.haveGunCheck("shotgun") && !tech.isRivets && !tech.isIceShot && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles && !t
@@ -10 +10 @@
-requires: "shotgun, not incendiary, rivets, foam-shot, worm-shot, ice-shot, needles, photonic crystal",
+requires: "shotgun, not rivets, foam-shot, worm-shot, flea-shot, ice-shot, needles, photonic crystal",
```

### tech:foam-shot  (4 lines; C: techList "foam-shot")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isIncendiary && !tech.isRivets && !tech.isIceShot && !tech.isSporeWorm && !tech.isSporeFlea &&
+return tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isRivets && !tech.isIceShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles && !t
@@ -10 +10 @@
-requires: "shotgun, not incendiary, nail-shot, rivet, worm-shot, ice-shot, needle, photonic crystal",
+requires: "shotgun, not nail-shot, rivets, worm-shot, flea-shot, ice-shot, needles, photonic crystal",
```

### tech:photonic crystal  (4 lines; C: techList "photonic crystal")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isIncendiary && !tech.isRivets && !tech.isFoamShot && !tech.isIceShot && !tech.isSporeWorm && 
+return tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isRivets && !tech.isFoamShot && !tech.isIceShot && !tech.isSporeWorm && !tech.isSporeFlea && !
@@ -10 +10 @@
-requires: "shotgun, not incendiary, nail-shot, rivet, foam-shot, worm-shot, ice-shot, needle",
+requires: "shotgun, not nail-shot, rivets, foam-shot, worm-shot, flea-shot, ice-shot, needles",
```

### tech:ice-shot  (4 lines; C: techList "ice-shot")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isIncendiary && !tech.isRivets && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea &
+return tech.haveGunCheck("shotgun") && !tech.isNailShot && !tech.isRivets && !tech.isFoamShot && !tech.isSporeWorm && !tech.isSporeFlea && !tech.isNeedles && !
@@ -10 +10 @@
-requires: "shotgun, not incendiary, nail-shot, rivet, foam-shot, worm-shot, photonic crystal",
+requires: "shotgun, not nail-shot, rivets, foam-shot, worm-shot, flea-shot, needles, photonic crystal",
```

### tech:phase velocity  (4 lines; C: techList "phase velocity")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("wave") && !tech.isLongitudinal
+return tech.haveGunCheck("wave") && !tech.is360Longitudinal
@@ -10 +10 @@
-requires: "wave, not phonon",
+requires: "wave, not isotropic",
```

### tech:amplitude  (4 lines; C: techList "amplitude")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("wave") || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote
+return tech.haveGunCheck("wave") || tech.isSoundBotUpgrade || (!!tech.isFallWave + !!tech.isNormalMode + !!tech.isEntanglement + !!tech.isCoyote > 1)
@@ -11,0 +12 @@
+tech.amplitudeCount++
@@ -17,0 +19 @@
+tech.amplitudeCount = 0
```

### tech:mechanical resonance  (4 lines; C: techList "mechanical resonance")
```diff
@@ -8 +8 @@
-return (tech.isLongitudinal && tech.haveGunCheck("wave")) || tech.isSoundBotUpgrade || tech.isFirstHarmonic || tech.isCoyote
+return (!tech.isTransverse && tech.haveGunCheck("wave")) || tech.isSoundBotUpgrade || (!!tech.isFallWave + !!tech.isNormalMode + !!tech.isEntanglement + !!tech
@@ -10 +10 @@
-requires: "wave, phonon",
+requires: "wave, not transverse",
```

### tech:rocket-propelled grenade  (4 lines; C: techList "rocket-propelled grenade")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("grenades") && !tech.isVacuumBomb && !tech.isSmartRadius && !tech.isEnergyHealth
+return tech.haveGunCheck("grenades") && !tech.isSmartRadius && !tech.isEnergyHealth && !tech.grenadeBounces
@@ -10 +10 @@
-requires: "grenades, not vacuum bomb, shaped charges, mass-energy",
+requires: "grenades, not shaped charges, mass-energy, impulse",
```

### tech:vacuum bomb  (4 lines; C: techList "vacuum bomb")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("grenades") && !tech.isNeutronBomb && !tech.isBlockExplode && !tech.isRPG
+return tech.haveGunCheck("grenades") && !tech.isNeutronBomb && !tech.isBlockExplode && !tech.grenadeBounces
@@ -10 +10 @@
-requires: "grenades, not neutron bomb, chain reaction, RPG",
+requires: "grenades, not neutron bomb, chain reaction, impulse",
```

### tech:neutron bomb  (4 lines; C: techList "neutron bomb")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("grenades") && !tech.fragments && !tech.isVacuumBomb && !tech.isExplodeRadio && !tech.isBlockExplode && !tech.isClusterExplode && !tec
+return tech.haveGunCheck("grenades") && !tech.fragments && !tech.isVacuumBomb && !tech.isExplodeRadio && !tech.isBlockExplode && !tech.isClusterExplode && !tec
@@ -10 +10 @@
-requires: "grenades, not fragmentation, vacuum bomb, iridium-192, pyrotechnics, fireworks, flame test, chain reaction",
+requires: "grenades, not fragmentation, vacuum bomb, iridium-192, pyrotechnics, fireworks, flame test, chain reaction, impulse",
```

### tech:water shielding  (4 lines; C: techList "water shielding")
```diff
@@ -9 +9 @@
-return (tech.isNeutronBomb && tech.haveGunCheck("grenades")) || (tech.isDroneRadioactive && tech.haveGunCheck("drones")) || tech.isExplodeRadio
+return (tech.isNeutronBomb && tech.haveGunCheck("grenades")) || (tech.isDroneRadioactive && tech.haveGunCheck("drones")) || tech.isExplodeRadio || (tech.isWorm
@@ -11 +11 @@
-requires: "neutron bomb, irradiated drones, iridium-192",
+requires: "neutron bomb, irradiated drones, iridium-192, Hawking radiation",
```

### tech:ricochet  (4 lines; C: techList "ricochet")
```diff
@@ -8 +8 @@
-return tech.isNailBotUpgrade || (tech.haveGunCheck("mine") && !(tech.isLaserMine || tech.isFoamMine)) || (tech.haveGunCheck("nail gun") && !tech.isRivets && !t
+return (tech.isNailBotUpgrade || (tech.haveGunCheck("mine") && !tech.isFoamMine) || (tech.haveGunCheck("nail gun") && !tech.isRivets && !tech.isNeedles) || (te
@@ -10 +10 @@
-requires: "super balls, nail gun, not rotary cannon, rivets, or needles",
+requires: "super balls, nail gun, not rotary cannon, rivets, needles, incendiary",
```

### tech:path integration  (4 lines; C: techList "path integration")
```diff
@@ -8 +8 @@
-return (tech.isSporeFollow && (tech.haveGunCheck("spores") || (tech.haveGunCheck("shotgun") && tech.isSporeWorm))) || tech.haveGunCheck("drones") || (m.fieldMo
+return (tech.isSporeFollow && (tech.haveGunCheck("spores") || (tech.haveGunCheck("shotgun") && (tech.isSporeWorm || tech.isSporeFlea)))) || tech.haveGunCheck("
@@ -10 +10 @@
-requires: "spores, worms, flagella, drones",
+requires: "spores, worms, fleas, flagella, drones",
```

### tech:ablative drones  (4 lines; C: techList "ablative drones")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
```

### tech:standardization  (4 lines; C: techList "standardization")
```diff
@@ -12 +12,2 @@
-tech.droneCycleReduction = 0.6
+let i, len
+tech.droneCycleReduction = 0.7
@@ -18,0 +20 @@
+let i, len
```

### techDesc:delivery drone  (4 lines; C: none found)
```diff
@@ -1 +1,3 @@
-description: "after a <strong>drone</strong> picks up a <strong>power up</strong>,<br>it gains <strong>2.25x</strong> <strong>size</strong>, <strong>+50</stron
+descriptionFunction() {
+const cycles = (tech.isDroneRadioactive ? 1000 : 3000 * tech.droneCycleReduction) * tech.bulletsLastLonger
+return `after a <strong>drone</strong> picks up a <strong>power up</strong>,<br>it gains <strong>2.25x</strong> <strong>size</strong>, <strong>+${Math.round(cy
```

### tech:irradiated drones  (4 lines; C: techList "irradiated drones")
```diff
@@ -11 +11 @@
-requires: "drones, not reduced tolerances, incendiary, torque bursts, ablative drones",
+requires: "drones, not standardization, incendiary, brushless motor, ablative drones",
@@ -12,0 +13 @@
+let i, len
@@ -22,0 +24 @@
+let i, len
```

### techDesc:Bitter electromagnet  (4 lines; C: none found)
```diff
@@ -2 +2,3 @@
-return `<strong>0.66x</strong> <strong>railgun</strong> charge rate<br><strong>2x</strong> ${b.guns[9].harpoonName()} density and <strong class='color-d'>damag
+const chargeSpeed = rate => 1 - Math.min(0.998, 0.94 + 0.05 * rate)
+const total = text => this.count ? `<em style ="float: right;">(${text})</em>` : ""
+return `<strong>${(chargeSpeed(0.97 * 1.06) / chargeSpeed(0.97)).toFixed(2)}x</strong> <strong>railgun</strong> charge rate${total((chargeSpeed(tech.railCharge
```

### tech:optical tweezers  (4 lines; C: techList "optical tweezers")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
```

### tech:relativistic momentum  (4 lines; C: techList "relativistic momentum")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("laser") && !tech.isPulseLaser) || tech.isLaserBotUpgrade || tech.isLaserField || (tech.isLaserShot && tech.haveGunCheck("shotgun"))
+return tech.haveGunCheck("laser") || tech.isLaserBotUpgrade || tech.isLaserField || (tech.isLaserShot && tech.haveGunCheck("shotgun"))
@@ -10 +10 @@
-requires: "laser, not pulse",
+requires: "laser",
```

### tech:iridescence  (4 lines; C: techList "iridescence")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("laser") && !tech.isPulseLaser) || tech.isLaserBotUpgrade || (tech.haveGunCheck("laser") && tech.isLaserMine) || (tech.isLaserShot &&
+return tech.haveGunCheck("laser") || tech.isLaserBotUpgrade || (tech.haveGunCheck("mine") && tech.isLaserMine) || (tech.isLaserShot && tech.haveGunCheck("shotg
@@ -10 +10 @@
-requires: "laser, not pulse",
+requires: "laser",
```

### tech:diffraction grating  (4 lines; C: techList "diffraction grating")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
```

### tech:collimator  (4 lines; C: techList "collimator")
```diff
@@ -5,2 +5,2 @@
-frequency: 1,
-frequencyDefault: 1,
+frequency: 2,
+frequencyDefault: 2,
```

### tech:diffuse beam  (4 lines; C: techList "diffuse beam")
```diff
@@ -9 +9 @@
-return tech.haveGunCheck("laser") && tech.laserReflections < 3 && !tech.beamSplitter && !tech.isPulseLaser && !tech.historyLaser
+return tech.haveGunCheck("laser") && tech.laserReflections < 3 && !tech.beamSplitter && !tech.historyLaser
@@ -11 +11 @@
-requires: "laser gun, not specular reflection, diffraction grating, slow light, pulse",
+requires: "laser gun, not specular reflection, diffraction grating, slow light",
```

### tech:output coupler  (4 lines; C: techList "output coupler")
```diff
@@ -5,2 +5,2 @@
-frequency: 2,
-frequencyDefault: 2,
+frequency: 3,
+frequencyDefault: 3,
```

### tech:dye laser  (4 lines; C: techList "dye laser")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("laser") || (tech.haveGunCheck("laser") && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField) && !tech.isPulseLaser &&
+return (tech.haveGunCheck("laser") || (tech.haveGunCheck("mine") && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField) && !tech.isTunableLaser &
@@ -10 +10 @@
-requires: "laser, not pulse, infrared diode",
+requires: "laser, not acousto-optic modulator, pulse, infrared diode",
```

### tech:free-electron laser  (4 lines; C: techList "free-electron laser")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("laser") || (tech.haveGunCheck("laser") && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField) && !tech.isPulseLaser &&
+return (tech.haveGunCheck("laser") || (tech.haveGunCheck("mine") && tech.isLaserMine) || tech.isLaserBotUpgrade || tech.isLaserField) && !tech.isTunableLaser &
@@ -10 +10 @@
-requires: "laser, not pulse, infrared diode",
+requires: "laser, not acousto-optic modulator, pulse, infrared diode",
```

### tech:pulse  (4 lines; C: techList "pulse")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("laser") && tech.laserReflections < 3 && !tech.isWideLaser && tech.laserDrain === 0.003 && !tech.isStuckOn && !tech.beamCollimator && 
+return !tech.isTunableLaser && tech.haveGunCheck("laser") && tech.laserDrain === 0.003 && !tech.isStuckOn && !tech.beamCollimator && !tech.isLaserGrabPowerUp
@@ -10 +10 @@
-requires: "laser gun, not specular reflection, diffuse, free-electron laser, optical amplifier, collimator, tweezers",
+requires: "laser gun, not acousto-optic modulator, free-electron laser, optical amplifier, collimator, tweezers",
```

### techDesc:surface plasmons  (4 lines; C: none found)
```diff
@@ -2,2 +2,2 @@
-return `<span style = 'font-size:95%;'>after <strong>deflecting</strong> a mob drains all your <strong class='color-f'>energy</strong> emit <strong class='colo
-duration proportional to max <strong class='color-f'>energy</strong><em style ="float: right;">(${((20 + Math.floor(m.maxEnergy * 30 * 0.0018 / tech.laserDrain
+return `<span style = 'font-size:95%;'>after <strong>deflecting</strong> a mob drains all your <strong class='energy' data-help='energy'>energy</strong> emit <
+duration proportional to max <strong class='energy' data-help='energy'>energy</strong><em style ="float: right;">(${((20 + Math.floor(m.maxEnergy * 30 * 0.0018
```

### techDesc:flux pinning  (4 lines; C: none found)
```diff
@@ -1 +1,3 @@
-description: `<strong>deflected</strong> mobs are <strong>stunned</strong> for <strong>4</strong> seconds`,
+descriptionFunction() {
+const infoText = this.count ? `<em style ="float: right;">(${Math.round(tech.stunField / 60)} seconds)</em>` : ""
+return `<strong>deflected</strong> mobs are <strong>stunned</strong><br>for <strong>4</strong> seconds${infoText}`
```

### tech:Hall effect  (4 lines; C: techList "Hall effect")
```diff
@@ -8 +8 @@
-return m.fieldMode === 2
+return m.fieldMode === 2 && !tech.isRay
@@ -10 +10 @@
-requires: "perfect diamagnetism",
+requires: "perfect diamagnetism, not ray",
```

### techDesc:electric generator  (4 lines; C: none found)
```diff
@@ -1 +1,3 @@
-description: "<strong>molecular assembler</strong> generates<br><strong>+50</strong> <strong class='color-f'>energy</strong> after <strong>deflecting</strong> 
+descriptionFunction() {
+const infoText = this.count ? `<em style ="float: right;">(+${Math.round(tech.deflectEnergy * 100)} energy)</em>` : ""
+return `<strong>molecular assembler</strong> generates <strong>+50</strong> <strong class='energy' data-help='energy'>energy</strong><br>each time it <strong>d
```

### techDesc:plasma-bot  (4 lines; C: none found)
```diff
@@ -1 +1,3 @@
-description: `trade your ${powerUps.orb.field()} for a<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(2)}</span><br>
+descriptionFunction() {
+const cost = 6 * (tech.isElectronvolt ? b.electronvoltBotScale : 1)
+return `<span class='color-remove' data-help='eject'>eject</span> your ${powerUps.orb.field()} for a<span style ="float: right;"><span class="expend" data-help
```

### tech:dazzler  (4 lines; C: techList "dazzler")
```diff
@@ -9 +9 @@
-return m.fieldMode === 7
+return m.fieldMode === 7 || m.fieldMode === 11
@@ -11 +11 @@
-requires: "metamaterial cloaking",
+requires: "metamaterial cloaking, portal",
```

### tech:vacuum fluctuation  (4 lines; C: techList "vacuum fluctuation")
```diff
@@ -8 +8 @@
-return (m.fieldMode === 8 || m.fieldMode === 9) && (build.isExperimentSelection || powerUps.research.count > 2)
+return (m.fieldMode === 8 || m.fieldMode === 9 || m.fieldMode === 11) && (build.isExperimentSelection || powerUps.research.count > 2)
@@ -10 +10 @@
-requires: "wormhole, pilot wave",
+requires: "wormhole, pilot wave, portal",
```

### tech:holographic principle  (4 lines; C: techList "holographic principle")
```diff
@@ -9 +9 @@
-return m.fieldMode === 9 && (build.isExperimentSelection || powerUps.research.count > this.cost - 1)
+return (m.fieldMode === 9 || m.fieldMode === 11) && (build.isExperimentSelection || powerUps.research.count > this.cost - 1)
@@ -11 +11 @@
-requires: "wormhole",
+requires: "wormhole, portal",
```

### tech:manifold  (4 lines; C: techList "manifold")
```diff
@@ -13 +13 @@
-tech.manifoldCost = 0
+tech.manifoldEnds = []
@@ -17 +17 @@
-tech.manifoldCost = 0
+tech.manifoldEnds = []
```

### techDesc:manifold  (4 lines; C: none found)
```diff
@@ -2,2 +2,2 @@
-return `for <strong>5</strong> seconds after entering a <strong class='color-worm'>wormhole</strong><br>
-<strong>1.5x</strong> <strong class='color-d'>damage</strong> and <strong>+8</strong> <strong class='color-f'>energy</strong> cost for <strong class='color-wor
+return `for <strong>5</strong> seconds after entering a <strong class='color-worm' data-help='wormhole'>wormhole</strong><br>
+<strong>1.5x</strong> <strong class='color-d' data-help='damage'>damage</strong> and <strong>+8</strong> <strong class='energy' data-help='energy'>energy</stro
```

### tech:cosmic string  (4 lines; C: techList "cosmic string")
```diff
@@ -8 +8 @@
-return m.fieldMode === 9
+return m.fieldMode === 9 && !tech.isSpaghettification
@@ -10 +10 @@
-requires: "wormhole",
+requires: "wormhole, not spaghettification",
```

### tech:invariant  (4 lines; C: techList "invariant")
```diff
@@ -9 +9 @@
-return m.fieldMode === 9 && (build.isExperimentSelection || powerUps.research.count > this.cost - 1)
+return (m.fieldMode === 9 || m.fieldMode === 11) && (build.isExperimentSelection || powerUps.research.count > this.cost - 1)
@@ -11 +11 @@
-requires: "wormhole, not eternalism",
+requires: "wormhole, portal",
```

### spawn:spawnerBoss  (4 lines; C: spawnspawnerBoss())
```diff
@@ -8 +8 @@
-me.accelMag = 0.00022 * simulation.accelScale;
+me.accelMag = 0.00022 * simulation.accelScale * spawn.fasterBoss(1.2);
@@ -78 +78 @@
-y: this.velocity.x + (Math.random() - 0.5) * 10
+y: this.velocity.y + (Math.random() - 0.5) * 10
```

### spawn:growBoss  (4 lines; C: spawngrowBoss())
```diff
@@ -16 +16 @@
-me.accelMag = 0.00005
+me.accelMag = 0.00005 * spawn.fasterBoss(1.2)
@@ -19 +19 @@
-this.accelMag += 0.000024
+this.accelMag += 0.000024 * spawn.fasterBoss(1.2)
```

### spawn:blinkBoss  (4 lines; C: spawnblinkBoss())
```diff
@@ -11 +11 @@
-me.memory = 240
+me.memory = Infinity
@@ -21 +21 @@
-me.delay = 55 + 35 * simulation.CDScale;
+me.delay = (55 + 35 * simulation.CDScale) * spawn.fasterBoss(0.6);
```

### spawn:sniperBullet  (4 lines; C: spawnsniperBullet())
```diff
@@ -46 +46 @@
-me.fireFreq = 330
+me.fireFreq = Math.floor(330 * spawn.fasterMobs(0.6))
@@ -75 +75 @@
-me.fireFreq = Math.floor(420 + 90 * Math.random() * simulation.CDScale)
+me.fireFreq = Math.floor((420 + 90 * Math.random() * simulation.CDScale) * spawn.fasterMobs(0.6))
```

### spawn:launchPusher  (4 lines; C: spawnlaunchPusher())
```diff
@@ -7 +7 @@
-me.fireFreq = 240 + Math.floor(30 * Math.random())
+me.fireFreq = Math.floor((240 + Math.floor(30 * Math.random())) * spawn.fasterMobs(0.6))
@@ -12 +11,0 @@
-me.onDamage = function () { };
@@ -37,0 +37 @@
+me.onDamage = function () { };
```

### spawn:launcherBoss  (4 lines; C: spawnlauncherBoss())
```diff
@@ -8,2 +8,2 @@
-me.accelMag = 0.0001 * simulation.accelScale;
-me.fireFreq = Math.floor(330 * simulation.CDScale)
+me.accelMag = 0.0001 * simulation.accelScale * spawn.fasterBoss(1.2);
+me.fireFreq = Math.floor(330 * simulation.CDScale * spawn.fasterBoss(0.6))
```

### spawn:shield  (4 lines; C: spawnshield())
```diff
@@ -9 +9 @@
-me.damageReduction = 0.073
+me.damageReduction = 0.073 * (level.isMobShields && simulation.difficultyOptions.isStrongerConstraints ? 0.5 : 1)
@@ -59,0 +60 @@
+mob.pop()
@@ -60,0 +62 @@
+return me
```

### m:setMaxEnergy  (4 lines; C: msetMaxEnergy())
```diff
@@ -4,2 +4,2 @@
-if (level.isReducedEnergy) m.maxEnergy *= 0.5
-if (isMessage) simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-f'>maxEnergy</span> <span class='color-symbol'>=</span> ${(m.maxEn
+if (level.isReducedEnergy) m.maxEnergy *= (simulation.difficultyOptions.isStrongerConstraints) ? 0.3 : 0.55
+if (isMessage) simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='energy' data-help='energy'>maxEnergy</span> <span class='color-symbol'>=
```

### m:pushMobsFacing  (4 lines; C: mpushMobsFacing())
```diff
@@ -7 +7 @@
-Matter.Query.ray(map, mob[i].position, m.pos).length === 0
+!Matter.Query.rayAny(map, mob[i].position, m.pos)
@@ -12 +12 @@
-m.energy += tech.deflectEnergy * level.isReducedRegen
+m.addEnergy(tech.deflectEnergy * level.isReducedRegen)
```

### m:pickUp  (4 lines; C: mpickUp())
```diff
@@ -1,0 +2 @@
+let totalMomentum
@@ -2,0 +4 @@
+if (!m.holdingTarget.isNotHoldable && !m.holdingTarget.isInvulnerable) lastTouchedBlock = m.holdingTarget
@@ -5 +7 @@
-m.definePlayerMass(m.defaultMass + m.holdingTarget.mass * m.holdingMassScale)
+m.definePlayerMass(m.holdingMass(m.holdingTarget))
```

### b:setFireMethod  (4 lines; C: bsetFireMethod())
```diff
@@ -2 +2,3 @@
-if (tech.isFireMoveLock) {
+if (m.fieldMode === 11) {
+b.fire = b.fireNone
+} else if (tech.isFireMoveLock) {
```

### b:giveGuns  (4 lines; C: bgiveGuns())
```diff
@@ -1,0 +2 @@
+let options
@@ -15,0 +17 @@
+b.guns[i].onAmmoReset?.();
@@ -31,0 +34 @@
+if (!b.guns[gun]) return
@@ -33,0 +37 @@
+b.guns[gun].onAmmoReset?.();
```

### b:setFireCD  (4 lines; C: bsetFireCD())
```diff
@@ -3 +3 @@
-if (level.isSlowFireRate) b.fireCDscale *= 2
+if (level.isSlowFireRate) b.fireCDscale *= (simulation.difficultyOptions.isStrongerConstraints) ? 3 : 2
@@ -6 +6 @@
-if (tech.isFireRateForGuns) b.fireCDscale *= 1 / (1 + 0.35 * Math.max(0, b.inventory.length - 1))
+if (tech.isFireRateForGuns) b.fireCDscale *= 1 / (1 + 0.3 * Math.max(0, b.inventory.length))
```

### b:AoEStunEffect  (4 lines; C: bAoEStunEffect())
```diff
@@ -47,2 +47,2 @@
-Matter.Query.ray(map, this.position, mob[i].position).length === 0 &&
-Matter.Query.ray(body, this.position, mob[i].position).length === 0
+!Matter.Query.rayAny(map, this.position, mob[i].position) &&
+!Matter.Query.rayAny(body, this.position, mob[i].position)
```

### b:targetedBall  (4 lines; C: btargetedBall())
```diff
@@ -9,2 +9,2 @@
-Matter.Query.ray(map, position, mob[i].position).length === 0 &&
-Matter.Query.ray(body, position, mob[i].position).length === 0 &&
+!Matter.Query.rayAny(map, position, mob[i].position) &&
+!Matter.Query.rayAny(body, position, mob[i].position) &&
```

### b:targetedNail  (4 lines; C: btargetedNail())
```diff
@@ -9,2 +9,2 @@
-Matter.Query.ray(map, position, mob[i].position).length === 0 &&
-Matter.Query.ray(body, position, mob[i].position).length === 0 &&
+!Matter.Query.rayAny(map, position, mob[i].position) &&
+!Matter.Query.rayAny(body, position, mob[i].position) &&
```

### b:nail  (4 lines; C: bnail())
```diff
@@ -28,2 +28,2 @@
-Matter.Query.ray(body, this.position, mob[i].position).length === 0 &&
-Matter.Query.ray(map, this.position, mob[i].position).length === 0
+!Matter.Query.rayAny(body, this.position, mob[i].position) &&
+!Matter.Query.rayAny(map, this.position, mob[i].position)
```

### powerUps:pauseEjectTech  (4 lines; C: powerupspauseEjectTech())
```diff
@@ -10 +10 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-f'>energy</span> <span class='color-symbol'>-=</span> ${(100 * dmg).toFixed(1)} <
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='energy' data-help='energy'>energy</span> <span class='color-symbol'>-=</span> ${(100 * 
@@ -21 +21 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-f'>energy</span> = ${(100 * m.energy).toFixed(1)} <em>
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='energy' data-help='energy'>energy</span> = ${(100 * m.energy).toFixed(1)} <em>
```

### mobs:drawDefault  (4 lines; C: none found)
```diff
@@ -10,0 +11,2 @@
+ctx.fill();
+if (mob[i].stroke !== "transparent") {
@@ -12 +13,0 @@
-ctx.fill();
@@ -14,0 +16 @@
+}
```

### index:unPauseGrid  (4 lines; C: none found)
```diff
@@ -6 +6,2 @@
-if (document.getElementById("constraints-details")) localSettings.pauseMenuDetailsOpen[3] = document.getElementById("constraints-details").open
+if (document.getElementById("pause-music-details")) localSettings.pauseMenuDetailsOpen[4] = document.getElementById("pause-music-details").open
+if (document.getElementById("pause-settings-details")) localSettings.pauseMenuDetailsOpen[5] = document.getElementById("pause-settings-details").open
@@ -25,0 +27 @@
+document.body.classList.remove("pause-open")
```

### mob:seePlayerByHistory  (4 lines; C: mobseePlayerByHistory())
```diff
@@ -3 +3 @@
-if (Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 && !m.isCloak) {
+if (!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) && !m.isCloak) {
@@ -10 +10 @@
-if (Matter.Query.ray(map, this.position, history.position).length === 0) {
+if (!Matter.Query.rayAny(map, this.position, history.position)) {
```

### mob:harmZone  (4 lines; C: mobharmZone())
```diff
@@ -1 +1 @@
-harmZone() {
+harmZone(zapDelay = 15) {
@@ -5 +5 @@
-if (m.immuneCycle < m.cycle && !(m.cycle % 15)) {
+if (m.immuneCycle < m.cycle && !(m.cycle % zapDelay)) {
```

### mob:searchSpring  (4 lines; C: mobsearchSpring())
```diff
@@ -19,2 +19,2 @@
-Matter.Query.ray(map, this.position, player.position).length === 0 &&
-Matter.Query.ray(body, this.position, player.position).length === 0 &&
+!Matter.Query.rayAny(map, this.position, player.position) &&
+!Matter.Query.rayAny(body, this.position, player.position) &&
```

### mob:bomb  (4 lines; C: mobbomb())
```diff
@@ -5,2 +5,2 @@
-Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 &&
-Matter.Query.ray(body, this.position, this.playerPosRandomY()).length === 0
+!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) &&
+!Matter.Query.rayAny(body, this.position, this.playerPosRandomY())
```

### engine:playerOnGroundCheck  (4 lines; C: none found)
```diff
@@ -25 +25 @@
-b.isoWave360Solo(this.where, 400 * Math.sqrt(tech.bulletsLastLonger))
+b.isoWave360Solo(this.where, 39 * Math.sqrt(tech.bulletsLastLonger), tech.waveBeamSpeed, true)
@@ -42 +42 @@
-b.isoWave360Solo(this.where, 4000 * Math.sqrt(tech.bulletsLastLonger))
+b.isoWave360Solo(this.where, 333 * Math.sqrt(tech.bulletsLastLonger), tech.waveBeamSpeed, true)
```

### level:fizzler  (4 lines; C: levelfizzler())
```diff
@@ -12 +12 @@
-if (!what.isInvulnerable && !what.isNotHoldable) {
+if (!what.isInvulnerable && !what.isNotHoldable && !what.isImmutable) {
@@ -42 +42 @@
-isHazardRise: false,
+oneWaySurfaces: new Map(),
```

### level:islands  (4 lines; C: levelislands())
```diff
@@ -207 +207 @@
-2 * Math.PI
+2 * Math.PI, level.portalExit.launch, level.portalExit.launch
@@ -217 +217 @@
-2.5 * Math.PI
+2.5 * Math.PI, level.portalExit.launch, level.portalExit.launch
```

### level:yingYang  (4 lines; C: levelyingYang())
```diff
@@ -183 +183 @@
-}, -Math.PI)
+}, -Math.PI, level.portalExit.launch, level.portalExit.launch)
@@ -193 +193 @@
-ctx.drawImage(yy, 0 - 500, 0 - 500, 1000, 1000)
+if (yy.complete && yy.naturalWidth) ctx.drawImage(yy, 0 - 500, 0 - 500, 1000, 1000)
```

### level:clock  (4 lines; C: levelclock())
```diff
@@ -1,0 +2 @@
+let pendulum1
@@ -112,0 +114 @@
+let distanceToCenter, gearToothSlope
@@ -548,0 +551 @@
+let results
@@ -560,0 +564 @@
+let test
```

### level:map  (4 lines; C: levelmap())
```diff
@@ -11,2 +11,2 @@
-const portal = level.portal({ x: 443, y: -1636 }, Math.PI, { x: 21391.9, y: -1806.3 }, -Math.PI)
-const portal2 = level.portal({ x: 16838.3, y: -626.7 }, Math.PI, { x: 16882.8, y: -2566.5 }, -Math.PI)
+const portal = level.portal({ x: 443, y: -1636 }, Math.PI, { x: 21391.9, y: -1806.3 }, -Math.PI, level.portalExit.straight, level.portalExit.launch)
+const portal2 = level.portal({ x: 16838.3, y: -626.7 }, Math.PI, { x: 16882.8, y: -2566.5 }, -Math.PI, level.portalExit.straight, level.portalExit.launch)
```

### level:throwAt  (4 lines; C: levelthrowAt())
```diff
@@ -14 +14 @@
-level.trainingText(`throw the <strong class='color-block'>block</strong> at the <strong>mobs</strong> to open the door`)
+level.trainingText(`throw the <strong class='block' data-help='block'>block</strong> at the <strong>mobs</strong> to open the door`)
@@ -19 +19 @@
-level.trainingText(`<s>throw the <strong class='color-block'>block</strong> at the <strong>mobs</strong> to open the door</s>`)
+level.trainingText(`<s>throw the <strong class='block' data-help='block'>block</strong> at the <strong>mobs</strong> to open the door</s>`)
```

### level:deflect  (4 lines; C: leveldeflect())
```diff
@@ -13 +13 @@
-level.trainingText(`use your <strong class='color-f'>field</strong> to <strong>deflect</strong> the <strong style="color:rgb(215,0,145);">mobs</strong>`)
+level.trainingText(`use your <strong class='energy' data-help='energy'>field</strong> to <strong>deflect</strong> the <strong style="color:rgb(215,0,145);">mob
@@ -18 +18 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to <strong>deflect</strong> the <strong style="color:rgb(215,0,145);">mobs</strong></s>`
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to <strong>deflect</strong> the <strong style="color:rgb(215,0,145);">
```

### level:heal  (4 lines; C: levelheal())
```diff
@@ -21 +21 @@
-<br>use your <strong class='color-f'>field</strong> to pick up <div class="heal-circle" style="border: none;"></div> until your <strong>health</strong> is full
+<br>use your <strong class='energy' data-help='energy'>field</strong> to pick up <div class="heal-circle" style="border: none;"></div> until your <strong>healt
@@ -26 +26 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to pick up <div class="heal-circle" style="border: none;"></div> until your <strong>heal
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to pick up <div class="heal-circle" style="border: none;"></div> until
```

### level:missile  (4 lines; C: levelmissile())
```diff
@@ -18 +18 @@
-level.trainingText(`use <strong class='color-g'>missiles</strong> to drop a <strong class='color-block'>block</strong> on the button`)
+level.trainingText(`use <strong class='color-g'>missiles</strong> to drop a <strong class='block' data-help='block'>block</strong> on the button`)
@@ -23 +23 @@
-level.trainingText(`<s>use <strong class='color-g'>missiles</strong> to drop a <strong class='color-block'>block</strong> on the button</s>`)
+level.trainingText(`<s>use <strong class='color-g'>missiles</strong> to drop a <strong class='block' data-help='block'>block</strong> on the button</s>`)
```

### level:stack  (4 lines; C: levelstack())
```diff
@@ -13 +13 @@
-level.trainingText(`use your <strong class='color-f'>field</strong> to stack the <strong class='color-block'>blocks</strong>`)
+level.trainingText(`use your <strong class='energy' data-help='energy'>field</strong> to stack the <strong class='block' data-help='block'>blocks</strong>`)
@@ -18 +18 @@
-level.trainingText(`<s>use your <strong class='color-f'>field</strong> to stack the <strong class='color-block'>blocks</strong></s>`)
+level.trainingText(`<s>use your <strong class='energy' data-help='energy'>field</strong> to stack the <strong class='block' data-help='block'>blocks</strong></
```

### tech:aperture  (3 lines; C: techList "aperture")
```diff
@@ -12 +11,0 @@
-if (!localSettings.isHideHUD) {
@@ -16,0 +16 @@
+if (localSettings.isHideHUD) return;
@@ -56 +55,0 @@
-}
```

### techDesc:anti-shear topology  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "your bullets last <strong>1.3x</strong> <strong>longer</strong>",
+descriptionFunction() {
+return `your bullets, waves, and <strong class='color-plasma' data-help='plasma'>plasma</strong><br>last <strong>1.3x</strong> <strong>longer</strong>${this.co
```

### techDesc:band gap  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `${powerUps.orb.boost(1)} give an additional <strong>${(1 + 0.75).toFixed(2)}x</strong> <strong class='color-d'>damage</strong><br>but their <strong>dur
+const total = text => this.count ? `<em style ="float: right;">(${text})</em>` : ""
+return `${powerUps.orb.boost(1)} give <strong>+0.75x</strong> <strong class='color-d' data-help='damage'>damage</strong>${total((1 + powerUps.boost.damage).toF
```

### techDesc:enthalpy  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `<strong>8%</strong> chance to spawn ${powerUps.orb.heal(1)} after mobs <strong>die</strong>`
+const scale = tech.isCrystallography && powerUp.length === 0 ? 3 : 1
+return `<strong>${8 * scale}%</strong> chance to spawn ${powerUps.orb.heal(1)} after mobs <strong>die</strong>${this.count ? `<em style ="float: right;">(${Mat
```

### tech:buckling  (3 lines; C: techList "buckling")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
@@ -9 +10 @@
-requires: "mass driver, additive manufacturing, not pilot wave, tokamak",
+requires: "mass driver, additive manufacturing, not tokamak",
```

### techDesc:dark matter  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `<strong class='color-dark-matter'>dark matter</strong> slowly gravitates <strong>towards</strong> you<br><strong>0.25x</strong> <strong class='color-de
+const scale = (tech.isMoveDarkMatter || tech.isNotDarkMatter) ? ((tech.isGalacticHalo && tech.isNotDarkMatter) ? 2.2 : 1.6) : 1
+return `<strong class='color-dark-matter' data-help='dark-matter'>dark matter</strong> slowly gravitates <strong>towards</strong> you<br><strong>${(0.25 / scal
```

### techDesc:axion  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `while <strong>${tech.isNotDarkMatter ? "outside" : "inside"}</strong> <strong class='color-dark-matter'>dark matter</strong><br> <strong>2x</strong> <s
+const scale = (tech.isMoveDarkMatter || tech.isNotDarkMatter) ? ((tech.isGalacticHalo && tech.isNotDarkMatter) ? 2.2 : 1.6) : 1
+return `while <strong>${tech.isNotDarkMatter ? "outside" : "inside"}</strong> <strong class='color-dark-matter' data-help='dark-matter'>dark matter</strong><br
```

### techDesc:dark energy  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `while <strong>${tech.isNotDarkMatter ? "outside" : "inside"}</strong> <strong class='color-dark-matter'>dark matter</strong><br>generate <strong>15</st
+const scale = (tech.isMoveDarkMatter || tech.isNotDarkMatter) ? ((tech.isGalacticHalo && tech.isNotDarkMatter) ? 2.2 : 1.6) : 1
+return `while <strong>${tech.isNotDarkMatter ? "outside" : "inside"}</strong> <strong class='color-dark-matter' data-help='dark-matter'>dark matter</strong><br
```

### techDesc:MACHO  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "<span style = 'font-size:93%;'><strong class='color-dark-matter'>dark matter's</strong> is only active <strong>outside</strong> it's range<br><st
+descriptionFunction() {
+return `<span style = 'font-size:93%;'><strong class='color-dark-matter' data-help='dark-matter'>dark matter</strong> is only active <strong>outside</strong> i
```

### techDesc:non-Newtonian  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "after mob <strong>collisions</strong><br><strong>0.5x</strong> <strong class='color-defense'>damage taken</strong> for <strong>10</strong> second
+descriptionFunction() {
+return `after losing ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong> from collisions" : "<strong class='color-h' data-help='
```

### tech:decoherence  (3 lines; C: techList "decoherence")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
@@ -9 +10 @@
-requires: "not, superdeterminism",
+requires: "not superdeterminism",
```

### tech:dark patterns  (3 lines; C: techList "dark patterns")
```diff
@@ -18 +18 @@
-m.damageDone /= this.damage
+m.damageDone /= this.damage ** this.count
@@ -20,0 +21 @@
+this.refundAmount = 0
```

### tech:virtual particles  (3 lines; C: techList "virtual particles")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
@@ -9 +10 @@
-tech.coupling = 0.15
+tech.coupling += 0.15
```

### techDesc:virtual particles  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `<strong>15%</strong> chance after mobs <strong>die</strong> to spawn ${powerUps.orb.coupling(1)}<br><em>${m.couplingDescription(1)} per ${powerUps.orb.
+const scale = tech.isCrystallography && powerUp.length === 0 ? 3 : 1
+return `<strong>${15 * scale}%</strong> chance after mobs <strong>die</strong> to spawn ${powerUps.orb.coupling(1)}${this.count ? `<em style ="float: right;">(
```

### techDesc:Casimir effect  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `<strong>10%</strong> chance after mobs <strong>die</strong> to spawn ${powerUps.orb.Casimir(1)}<br><em>${powerUps.Casimir.descriptionFunction()}</em>`
+const scale = tech.isCrystallography && powerUp.length === 0 ? 3 : 1
+return `<strong>${10 * scale}%</strong> chance after mobs <strong>die</strong> to spawn ${powerUps.orb.Casimir(1)}${this.count ? `<em style ="float: right;">($
```

### techDesc:rifling  (3 lines; C: none found)
```diff
@@ -2 +2 @@
-let text = `when <span class="color-paused">PAUSED</span> get a slider that balances <strong>shotgun</strong><br>`
+let text = `when <span class="color-paused" data-help="pause">PAUSED</span> get a slider that balances <strong>shotgun</strong><br>`
@@ -4,0 +5 @@
+}
```

### tech:crystallizer  (3 lines; C: techList "crystallizer")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
@@ -8 +9 @@
-return (tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling 
+return (tech.isIceCrystals || tech.isSporeFreeze || tech.isPlasmaFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNe
```

### tech:thermoelectric effect  (3 lines; C: techList "thermoelectric effect")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
@@ -8 +9 @@
-return (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isNeedleIce || (m.coupling && (m.fieldMode === 2 || m.fieldMode === 0)) || tech.iceIXOnDea
+return (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isNeedleIce || (m.coupling > 10 && (m.fieldMode === 2 || m.fieldMode === 0)) || tech.iceIX
```

### techDesc:amplitude  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "<strong>1.4x</strong> wave <strong class='color-d'>damage</strong><br><strong>1.4x</strong> wave bullet <strong>amplitude</strong>",
+descriptionFunction() {
+return `<strong>1.4x</strong> wave <strong class='color-d' data-help='damage'>damage</strong><br><strong>1.4x</strong> wave <strong>${(tech.isTransverse || tec
```

### techDesc:mutualism  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `<strong>3x</strong> ${b.guns[6].nameString()} <strong class='color-d'>damage</strong><br>${b.guns[6].nameString('s')} borrow <strong>${1 + (tech.isSpor
+const resource = tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h' data-help='health'>health</strong
+return `if your ${resource} <strong>&gt; 50</strong> ${b.guns[6].nameString('s')} borrow <strong>${1 + (tech.isSporeWorm || tech.isSporeFlea)}</strong> ${resou
```

### tech:necrophage  (3 lines; C: techList "necrophage")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
@@ -8 +9 @@
-return tech.haveGunCheck("foam") || tech.isFoamBall || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isSporeWorm || tech.isSporeFlea || tech.isFoamMine
+return tech.hasFoamSourceCheck() || tech.isSporeWorm || tech.isSporeFlea
```

### techDesc:Bessemer process  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `<strong>${(1 + 0.1 * Math.sqrt(b.guns[9].ammo)).toFixed(2)}x</strong> ${b.guns[9].harpoonName()} size and <strong class='color-d'>damage</strong><br><e
+const scale = b.guns[9].mode === "railgun" ? 0.07 : 0.1
+return `<strong>${(1 + scale * Math.sqrt(b.guns[9].ammo)).toFixed(2)}x</strong> ${b.guns[9].harpoonName()} size and <strong class='color-d' data-help='damage'>
```

### techDesc:iridescence  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "if <strong class='color-laser'>laser</strong> beams hit mobs near their <strong>center</strong><br><strong>2x</strong> <strong class='color-laser
+descriptionFunction() {
+return `if <strong class='color-laser' data-help='laser'>laser</strong> beams hit mobs near their <strong>center</strong><br>${tech.isPulseLaser ? "<strong>2x<
```

### techDesc:specular reflection  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "<strong>+2</strong> <strong class='color-laser'>laser</strong> beam reflections",
+descriptionFunction() {
+return tech.isPulseLaser ? "<strong>+2</strong> pulse reflections<br><strong>3</strong> explosions initially, <strong>2</strong> on the first bounce, then <str
```

### techDesc:diffuse beam  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "your <strong class='color-laser'>laser</strong> beam is <strong>wider</strong>, but it doesn't <strong>reflect</strong><br><strong>3.2x</strong> 
+descriptionFunction() {
+return tech.isPulseLaser ? "fire <strong>10</strong> parallel <strong class='color-laser' data-help='laser'>pulse</strong> beams with no reflections<br><strong
```

### techDesc:pulse  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "charge your <strong class='color-f'>energy</strong> and release it as a<br><strong class='color-laser'>laser</strong> pulse that initiates <stron
+descriptionFunction() {
+return `charge your <strong class='energy' data-help='energy'>energy</strong> and release it as a<br><strong class='color-laser' data-help='laser'>laser</stron
```

### techDesc:patch  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "after <strong class='color-cloaked'>cloaking</strong> recover <strong>0.75x</strong><br>of your last <strong class='color-h'>health</strong> lost
+descriptionFunction() {
+return `after ${m.fieldMode === 11 ? `going through a ${m.fieldUpgrades[11].text()}` : "<strong class='color-cloaked' data-help='cloaking'>cloaking</strong>"} 
```

### techDesc:dazzler  (3 lines; C: none found)
```diff
@@ -1 +1,2 @@
-description: "after <strong class='color-cloaked'>decloaking</strong><br><strong>stun</strong> nearby mobs for 2 seconds",
+descriptionFunction() {
+return `after ${m.fieldMode === 11 ? `coming out of a ${m.fieldUpgrades[11].text()}` : "<strong class='color-cloaked' data-help='cloaking'>decloaking</strong>"
```

### techDesc:holographic principle  (3 lines; C: none found)
```diff
@@ -2 +2,2 @@
-return `entering a <strong class='color-worm'>wormhole</strong> costs <strong>2</strong> <strong class='color-f'>energy</strong><br><em style ="float: right;">
+if (m.fieldMode === 11) return `placing a ${m.fieldUpgrades[11].text()} costs <strong>2</strong> <strong class='energy' data-help='energy'>energy</strong><br><
+return `entering a <strong class='color-worm' data-help='wormhole'>wormhole</strong> costs <strong>2</strong> <strong class='energy' data-help='energy'>energy<
```

### spawn:ball  (3 lines; C: spawnball())
```diff
@@ -23,3 +22,0 @@
-if (this.leaveBody && this.speed < 0.1) {
-this.timeLeft -= 20
-}
```

### spawn:seeker  (3 lines; C: spawnseeker())
```diff
@@ -31,0 +32 @@
+me.accelMag = 0.001 * simulation.accelScale * spawn.fasterMobs(1.2);
@@ -36 +37 @@
-Matter.Body.setVelocity(mob[mob.length - 1], { x: this.velocity.x + (Math.random() - 0.5) * 15, y: this.velocity.x + (Math.random() - 0.5) * 15 });
+Matter.Body.setVelocity(mob[mob.length - 1], { x: this.velocity.x + (Math.random() - 0.5) * 15, y: this.velocity.y + (Math.random() - 0.5) * 15 });
```

### spawn:spawns  (3 lines; C: spawnspawns())
```diff
@@ -10 +10 @@
-me.accelMag = 0.00012 * simulation.accelScale;
+me.accelMag = 0.00012 * simulation.accelScale * spawn.fasterMobs(1.2);
@@ -30,0 +31 @@
+me.accelMag = 0.001 * simulation.accelScale * spawn.fasterMobs(1.2);
```

### m:printBlock  (3 lines; C: none found)
```diff
@@ -13,0 +14 @@
+lastTouchedBlock = who
@@ -18,2 +18,0 @@
-alive: false,
-isSwitchingWorlds: false,
```

### m:displayHealth  (3 lines; C: none found)
```diff
@@ -1,0 +2 @@
+let id
@@ -3 +4 @@
-id.style.width = Math.floor(300 * m.maxHealth * Math.pow(Math.max(0, m.health) / m.maxHealth, 1.4)) + "px";
+id.style.width = Math.floor(m.healthBarWidth(m.maxHealth) * Math.pow(Math.max(0, m.health) / m.maxHealth, 1.4)) + "px";
```

### b:resetAllGuns  (3 lines; C: bresetAllGuns())
```diff
@@ -6 +6 @@
-b.guns[i].ammoPack = b.guns[i].defaultAmmoPack;
+b.guns[i].onAmmoReset?.();
@@ -8,0 +9 @@
+b.resetAmmoPacks()
```

### b:targetedFoam  (3 lines; C: btargetedFoam())
```diff
@@ -9 +9 @@
-Matter.Query.ray(map, position, mob[i].position).length === 0 &&
+!Matter.Query.rayAny(map, position, mob[i].position) &&
@@ -32,0 +33 @@
+laminarGravity: 0.001,
```

### simulation:switchGun  (3 lines; C: simulationswitchGun())
```diff
@@ -2 +2 @@
-if (tech.isLongitudinal && b.activeGun === 3) b.guns[3].waves = [];
+if (!tech.isTransverse && b.activeGun === 3) b.guns[3].waves = [];
@@ -5 +4,0 @@
-b.guns[8].charge = 0;
```

### index:if#2  (3 lines; C: if())
```diff
@@ -8,0 +9,3 @@
+document.getElementById("health-bg").style.width = `${Math.floor(m.healthBarWidth(m.maxHealth))}px`
+m.displayHealth()
+m.lastCalculatedDefense = 0
```

### index:showDmgNumbers  (3 lines; C: none found)
```diff
@@ -4,2 +4 @@
-document.getElementById("show-num").checked = localSettings.showDmgNumbers
-document.getElementById("show-num").classList.toggle("ticked")
+build.setSettingCheckbox("show-num", localSettings.showDmgNumbers)
```

### index:sortTech  (3 lines; C: none found)
```diff
@@ -1,0 +2 @@
+if (find === 'input') find = document.getElementById("sort-input").value.trim()
@@ -64,0 +66,2 @@
+} else if (find !== '') {
+tech.tech.sort(sortKeyword);
```

### index:switch  (3 lines; C: none found)
```diff
@@ -25,0 +26,3 @@
+window.addEventListener("pointerdown", function () {
+input.isMenuKeyFocus = false
+}, true);
```

### mob:wing  (3 lines; C: mobwing())
```diff
@@ -8,2 +8 @@
-const hitPlayer = Matter.Query.ray([player], this.position, Vector.add(this.position, Vector.mult(perp, radius * 2.05)), minorRadius)
-if (hitPlayer.length && m.immuneCycle < m.cycle) {
+if (Matter.Query.rayAny([player], this.position, Vector.add(this.position, Vector.mult(perp, radius * 2.05)), minorRadius) && m.immuneCycle < m.cycle) {
```

### mob:springAttack  (3 lines; C: mobspringAttack())
```diff
@@ -1,0 +2 @@
+let best
@@ -3 +4 @@
-if (this.seePlayer.recall && Matter.Query.ray(map, this.position, this.seePlayer.position).length === 0) {
+if (this.seePlayer.recall && !Matter.Query.rayAny(map, this.position, this.seePlayer.position)) {
```

### level:movers  (3 lines; C: levelmovers())
```diff
@@ -1,0 +2 @@
+let bosses
@@ -63 +64 @@
-}, 2 * Math.PI)
+}, 2 * Math.PI, level.portalExit.launch, level.portalExit.launch)
```

### level:archipelago  (3 lines; C: levelarchipelago())
```diff
@@ -39,0 +40 @@
+let powerUpCollide
@@ -92 +93 @@
-}, Math.PI / 2
+}, Math.PI / 2, level.portalExit.straight, level.portalExit.launch
```

### techDesc:tungsten carbide  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>+600</strong> maximum <strong class='color-h'>health</strong><br>lose <strong>1</strong> to <strong>${(80 * m.defense()).toFixed(0)}</strong> <
+return `<strong>+600</strong> max <strong class='color-h' data-help='health'>health</strong><br>lose <strong>${(28 * m.defense()).toFixed(0)}</strong> to <stro
```

### techDesc:seismic wave  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>tungsten's</strong> hard <strong>landings</strong> generate isotropic<br><strong>phonon</strong> waves that <strong>stun</strong> and <strong c
+return `<strong>tungsten's</strong> hard <strong>landings</strong> generate isotropic<br><strong>phonon</strong> waves that <strong>stun</strong> and <strong c
```

### techDesc:nitinol  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span style='font-size:92%;'><strong>wall grab</strong>, <strong>1.3x</strong> <strong class="color-speed">movement</strong>, <strong>0.5x</stron
+description: `<strong>0.4x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong>, <strong>1.4x</strong> <strong class="color-speed" 
```

### techDesc:shape-memory  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `generate <strong>40</strong> <strong class='color-f'>energy</strong> per second<br>while <strong>wall grabbing</strong> with <strong>nitinol</strong>`
+return `generate <strong>40</strong> <strong class='energy' data-help='energy'>energy</strong> per second<br>while <strong>wall grabbing</strong> with <strong>
```

### techDesc:pseudoelasticity  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>4x</strong> <em>fire rate</em> while <strong>wall grabbing</strong> with <strong>nitinol</strong>`
+return `<strong>4x</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span> while <strong>wall grabbing</strong> with <strong>nitinol</str
```

### techDesc:scale invariance  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `press <strong>down</strong> to scale your <strong>size</strong> between<br><span style ="font-size:80%;"><strong>small</strong> (<strong>${tech.isBijec
+return `press <strong>down</strong> to scale your <strong>size</strong> between<br><span style ="font-size:80%;"><strong>small</strong> (<strong>${tech.isBijec
```

### techDesc:bijection  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `extend the effect of <span style ="float: right;font-size:75%;"><strong>small</strong> (0.7x to <strong>0.5x</strong> <strong class='color-defense'>dam
+return `extend the effect of <span style ="float: right;font-size:75%;"><strong>small</strong> (0.7x to <strong>0.5x</strong> <strong class='color-defense' dat
```

### techDesc:Higgs mechanism  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>3x</strong> <em>fire rate</em>, but you can't <strong class="color-speed">move</strong> while <em>firing</em><br><strong>1.2x</strong> <s
+description: `<strong>3x</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span>, but you can't <strong class="color-speed" data-help="mo
```

### techDesc:Verlet integration  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>3x</strong> <strong class='color-d'>damage</strong><br>after mobs <strong>die</strong> advance <strong>time</strong> <strong>0.5</strong>
+description: "<strong>3x</strong> <strong class='color-d' data-help='damage'>damage</strong><br>after mobs <strong>die</strong> advance <strong>time</strong> <
```

### techDesc:barycenter  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after <strong>Verlet integration</strong> advances <strong>time</strong><br>construct a scrap <strong class='color-bot'>orbital-bot</strong> that
+description: "after <strong>Verlet integration</strong> advances <strong>time</strong><br>construct a scrap <strong class='color-bot' data-help='bot'>orbital-b
```

### techDesc:Hilbert space  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>3x</strong> <strong class='color-d'>damage</strong><br>after a <strong>collision</strong> enter an <strong class='alt'>alternate reality<
+description: "<strong>3x</strong> <strong class='color-d' data-help='damage'>damage</strong><br>after a <strong>collision</strong> enter an <strong class='alt'
```

### techDesc:Banach space  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `when you enter an <strong class='alt'>alternate reality</strong> spawn<br> ${powerUps.orb.boost(1)} ${powerUps.orb.coupling(1)} ${powerUps.orb.am
+description: `when you enter an <strong class='alt' data-help='alternate-reality'>alternate reality</strong> spawn<br> ${powerUps.orb.boost(1)} ${powerUps.orb.
```

### techDesc:mass-energy equivalence  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.15x</strong> <strong class="color-speed">movement</strong> and <strong>1.15x</strong> <strong>jump</strong> height<br><strong class='co
+description: `<strong>1.2x</strong> <strong class="color-speed" data-help="movement">movement</strong> and <strong>1.15x</strong> <strong>jump</strong> height<
```

### techDesc:depolarization  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>4x</strong> <strong class='color-d'>damage</strong>, but if a mob <strong>dies</strong><br><strong>0.4x</strong> <strong class='color-d'>damage
+return `<strong>4x</strong> <strong class='color-d' data-help='damage'>damage</strong>, but if a mob <strong>dies</strong><br><strong>0.4x</strong> <strong cla
```

### techDesc:eigenstate  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `quickly tap <strong>down</strong> <strong>3</strong> times to swap <strong class='color-block'>eigenstates</strong><br><strong>4x</strong> <strong clas
+return `quickly tap <strong>down</strong> <strong>3</strong> times to swap <strong class='block' data-help='block' style="border-radius: 0.35em;">eigenstates</
```

### techDesc:entanglement  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after <strong>throwing</strong> <strong class='color-block'>eigenstate</strong> it seeks out a <strong>mob</strong><br>and generates isotropic <strong>
+return `after <strong>throwing</strong> <strong class='block' data-help='block' style="border-radius: 0.35em;">eigenstate</strong> it seeks out a <strong>mob</
```

### techDesc:normal mode  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `when near your other <strong class='color-block'>eigenstate</strong><br>both states generate isotropic <strong>phonon</strong> waves`
+return `when near your other <strong class='block' data-help='block' style="border-radius: 0.35em;">eigenstate</strong><br>both states generate isotropic <stro
```

### techDesc:CPT symmetry  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after losing <strong class='color-h'>health</strong> use all your <strong class='color-f'>energy</strong><br>to <strong>rewind</strong> time if you hav
+return `after losing <strong class='color-h' data-help='health'>health</strong> use all your <strong class='energy' data-help='energy'>energy</strong><br>to <s
```

### techDesc:causality bots  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "when CPT <strong>rewinds</strong> build scrap <strong class='color-bot'>bots</strong><br>that protect you for about <strong>9</strong> seconds",
+description: "when CPT <strong>rewinds</strong> build scrap <strong class='color-bot' data-help='bot'>bots</strong><br>that protect you for about <strong>9</st
```

### techDesc:ternary  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2x</strong> <strong class='color-d'>damage</strong> while your <strong class='color-ammo'>ammo</strong><br>is evenly <strong>divisible</strong>
+return `<strong>2x</strong> <strong class='color-d' data-help='damage'>damage</strong> while your <strong class='color-ammo'>ammo</strong><br>is evenly <strong
```

### techDesc:integrated armament  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span style='font-size:95%;'><strong>1.3x</strong> <strong class='color-d'>damage</strong>, but new ${powerUps.orb.gun()} replace<br>current ${po
+description: `<span style='font-size:95%;'><strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong>, but new ${powerUps.orb.gun()} repl
```

### techDesc:arsenal  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `for each inactive ${powerUps.orb.gun()} in your inventory<br><strong>1.25x</strong> <strong class='color-d'>damage</strong> <em style ="float: right;">
+return `for each ${powerUps.orb.gun()} in your inventory<br><strong>1.2x</strong> <strong class='color-d' data-help='damage'>damage</strong> <em style ="float:
```

### techDesc:salvo  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `you <strong>fire</strong> all available ${powerUps.orb.gun()} in your <strong>inventory</strong> at once<br><em>(only longest <strong>cooldown</strong>
+return `you <strong>fire</strong> all available ${powerUps.orb.gun()} in your <strong>inventory</strong> at once<br><em>(only longest <strong>cooldown</strong>
```

### techDesc:active cooling  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `for each inactive ${powerUps.orb.gun()} in your inventory<br><strong>1.35x</strong> <em>fire rate</em> <em style ="float: right;">(${((1 + 0.35 * Math.
+return `for each ${powerUps.orb.gun()} in your inventory<br><strong>1.3x</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span> <em styl
```

### techDesc:pigeonhole principle  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.4x</strong> <strong class='color-d'>damage</strong> per ${powerUps.orb.gun()}, but your active ${powerUps.orb.gun()}<br>cycles each level and
+return `<strong>1.4x</strong> <strong class='color-d' data-help='damage'>damage</strong> per ${powerUps.orb.gun()}, but your active ${powerUps.orb.gun()}<br>cy
```

### tech:generalist  (2 lines; C: techList "generalist")
```diff
@@ -9 +9 @@
-return (b.inventory.length < b.guns.length - 5) && b.inventory.length > 1 && !tech.isSecondShot
+return (b.inventory.length <= b.guns.length - 5) && b.inventory.length > 1 && !tech.isSecondShot
```

### techDesc:austerity  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.4x</strong> <strong class='color-d'>damage</strong> on entering a new <strong>level</strong><br>if you don't have a ${powerUps.orb.gun(
+description: `<strong>1.4x</strong> <strong class='color-d' data-help='damage'>damage</strong> on entering a new <strong>level</strong><br>if you don't have a 
```

### techDesc:amalgamation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span class='color-remove'>remove</span> your most recent ${powerUps.orb.gun()} and build<br><strong>3</strong> <strong class='color-bot'>bots</s
+description: `<span class='color-remove' data-help='remove'>remove</span> your most recent ${powerUps.orb.gun()}<br>and build <strong>3</strong> <strong class=
```

### techDesc:sintering  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span class='color-remove'>remove</span> your most recent ${powerUps.orb.gun()} and get<br><strong>1.3x</strong> <strong class='color-d'>damage</
+description: `<span class='color-remove' data-help='remove'>remove</span> your most recently acquired ${powerUps.orb.gun()} and get<br><strong>1.3x</strong> <s
```

### techDesc:ordnance  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>2x</strong> <em class='flicker'>chance</em> for ${powerUps.orb.gunTech()} <strong class='color-choice'><span>ch</span><span>oi</span><spa
+description: `<strong>2x</strong> <em class='flicker'>chance</em> for ${powerUps.orb.gunTech()} <strong class='color-choice' data-help='choice'><span>ch</span>
```

### techDesc:cargo  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `spawn ${powerUps.orb.gun()}${powerUps.orb.gun()}<br><span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(2)
+description: `spawn ${powerUps.orb.gun()}${powerUps.orb.gun()}<br><span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${powerUps
```

### techDesc:marginal utility  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-if (this.count === 0) this.gun = Math.floor(Math.random() * (b.guns.length - 1))
+if (this.count === 0) this.chooseGun()
```

### techDesc:Pareto efficiency  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `all your ${powerUps.orb.gun()} randomly get<br><strong>5x</strong> or <strong>0.2x</strong> <strong class='color-ammo'>ammo</strong> per ${powerUps.orb
+return `all your ${powerUps.orb.gun()} randomly get<br><strong>4x</strong> or <strong>0.25x</strong> <strong class='color-ammo'>ammo</strong> per ${powerUps.or
```

### techDesc:catabolism  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `if you fire while <strong>out</strong> of <strong class='color-ammo'>ammo</strong><br>spawn ${powerUps.orb.ammo(4)} and ${tech.isEnergyHealth ? "<stron
+return `if you fire while <strong>out</strong> of <strong class='color-ammo'>ammo</strong><br>spawn ${powerUps.orb.ammo(4)} and ${tech.isEnergyHealth ? "<stron
```

### techDesc:non-renewables  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2.5x</strong> <strong class='color-d'>damage</strong>, but you can't pickup ${powerUps.orb.ammo()}<br><span class='color-remove'>eject</span> t
+return `<strong>2.5x</strong> <strong class='color-d' data-help='damage'>damage</strong>, but you can't pickup ${powerUps.orb.ammo()}<br><span class='color-rem
```

### techDesc:desublimated ammunition  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `if <strong>crouched</strong> alternating shots cost <strong>0</strong> <strong class='color-ammo'>ammo</strong><br><span class='color-remove'>eject</sp
+return `if <strong>crouched</strong> alternating shots cost <strong>0</strong> <strong class='color-ammo'>ammo</strong><br><span class='color-remove' data-help
```

### techDesc:gun turret  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if <strong>crouching</strong><br><strong>0.3x</strong> <strong class='color-defense'>damage taken</strong>",
+description: "if <strong>crouching</strong><br><strong>0.3x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong>",
```

### tech:dead reckoning  (2 lines; C: techList "dead reckoning")
```diff
@@ -2 +2 @@
-maxCount: 9,
+maxCount: 3,
```

### techDesc:dead reckoning  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `if your <strong class="color-speed">speed</strong> is 0<br><strong>1.5x</strong> <strong class='color-d'>damage</strong>`,
+description: `if your <strong class="color-speed" data-help="movement">speed</strong> is 0<br><strong>1.5x</strong> <strong class='color-d' data-help='damage'>
```

### techDesc:microstates  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.01x</strong> <strong class='color-d'>damage</strong><span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.researc
+return `<strong>1.01x</strong> <strong class='color-d' data-help='damage'>damage</strong><span style ="float: right;"><span class="expend" data-help="expend">e
```

### techDesc:regression  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "bullet <strong>collisions</strong> increase <strong>vulnerability</strong><br>to <strong class='color-d'>damage</strong> by <strong>1.05x</strong
+description: "bullet <strong>collisions</strong> increase <strong>vulnerability</strong><br>to <strong class='color-d' data-help='damage'>damage</strong> by <s
```

### techDesc:conchoidal  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.04x</strong> <strong class='color-d'>damage</strong> after <strong>killing</strong> a mob<em style ="float: right;">(${(tech.conchoidalDamage
+return `<strong>1.04x</strong> <strong class='color-d' data-help='damage'>damage</strong> after <strong>killing</strong> a mob<em style ="float: right;">(${(te
```

### techDesc:simulated annealing  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.3x</strong> <strong class='color-d'>damage</strong><br><strong>0.8x</strong> <em>fire rate</em>",
+description: "<strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><strong>0.8x</strong> <span class='color-fire-rate' data-help
```

### techDesc:combinatorial optimization  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.4x</strong> <strong class='color-d'>damage</strong><span style="float:right;"><span class="underline">expend</span> ${powerUps.orb.rese
+description: `<strong>1.4x</strong> <strong class='color-d' data-help='damage'>damage</strong><span style="float:right;"><span class="expend" data-help="expend
```

### techDesc:heuristics  (2 lines; C: none found)
```diff
@@ -6 +6 @@
-return `randomly gain between <strong>1x</strong> and <strong>2x</strong> <em>fire rate</em><br><strong>+5%</strong> chance to get <strong class='color-junk'>J
+return `randomly gain between <strong>1x</strong> and <strong>2x</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span><br><strong>+5%</
```

### tech:mechatronics  (2 lines; C: techList "mechatronics")
```diff
@@ -13 +13 @@
-simulation.inGameConsole(`<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= ${damage}
+simulation.inGameConsole(`<span class='color-var'>tech</span>.<strong class='color-d' data-help='damage'>damage</strong> *= ${damage}
```

### techDesc:mechatronics  (2 lines; C: none found)
```diff
@@ -6 +6 @@
-return `randomly gain up to <strong>1.3x</strong> <strong class='color-d'>damage</strong>` + currentDamage
+return `randomly gain up to <strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong>` + currentDamage
```

### techDesc:aperture  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong class='color-d'>damage</strong> oscillates between <strong>0.5x</strong> and <strong>3x</strong><br><em style ="float: right;">(${(1.75 + 1.25 
+return `<strong class='color-d' data-help='damage'>damage</strong> oscillates between <strong>0.5x</strong> and <strong>3x</strong><br><em style ="float: right
```

### techDesc:diaphragm  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong class='color-defense'>damage taken</strong> oscillates between <strong>0.2x</strong> and <strong>1x</strong><br><em style ="float: right;">(${(
+return `<strong class='color-defense' data-help='defense'>damage taken</strong> oscillates between <strong>0.2x</strong> and <strong>1x</strong><br><em style =
```

### techDesc:dynamical systems  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.3x</strong> <strong class='color-d'>damage</strong> <span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.r
+description: `<strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong> <span style ="float: right;"><span class="expend" data-help="exp
```

### techDesc:fracture analysis  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if a mob is <strong>stunned</strong> it takes<br><strong>5x</strong> <strong class='color-d'>damage</strong> from bullet impacts",
+description: "if a mob is <strong>stunned</strong> it takes<br><strong>5x</strong> <strong class='color-d' data-help='damage'>damage</strong> from bullet impac
```

### techDesc:remineralization  (2 lines; C: none found)
```diff
@@ -5 +5 @@
-return `after mobs <strong>die</strong> gain <strong>0.85x</strong> <strong class='color-defense'>damage taken</strong><br>effects stack, but fade <strong>10%<
+return `after mobs <strong>die</strong> gain <strong>0.85x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong><br>effects stack, b
```

### techDesc:demineralization  (2 lines; C: none found)
```diff
@@ -5 +5 @@
-return `after mobs <strong>die</strong> gain <strong>1.08x</strong> <strong class='color-d'>damage</strong><br>effects fade by <strong>0.9x</strong> per second
+return `after mobs <strong>die</strong> gain <strong>1.08x</strong> <strong class='color-d' data-help='damage'>damage</strong><br>effects fade by <strong>0.9x<
```

### techDesc:thermal runaway  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after mobs <strong>die</strong> they <strong class='color-e'>explode</strong>",
+description: "after mobs <strong>die</strong> they <strong class='explode' data-help='explode'>explode</strong>",
```

### techDesc:exciton  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<span style = 'font-size:94%;'><strong>+14%</strong> chance to spawn ${powerUps.orb.boost(1)} after mobs <strong>die</strong><br>${powerUps.orb.boost(1
+return `<span style = 'font-size:94%;'><strong>+${tech.isCrystallography && powerUp.length === 0 ? 42 : 14}%</strong> chance to spawn ${powerUps.orb.boost(1)} 
```

### tech:band gap  (2 lines; C: techList "band gap")
```diff
@@ -3 +3 @@
-count: 1,
+count: 0,
```

### tech:polariton  (2 lines; C: techList "polariton")
```diff
@@ -3 +3 @@
-count: 1,
+count: 0,
```

### techDesc:polariton  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `${powerUps.orb.boost(1)} also give <strong>0.3x</strong> <strong class='color-defense'>damage taken</strong><br>for <strong>${(powerUps.boost.duration 
+return `${powerUps.orb.boost(1)} also give <strong>0.3x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong><br>for <strong>${(powe
```

### techDesc:cascading failure  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>3x</strong> <strong class='color-d'>damage</strong> to mobs below <strong>25%</strong> <strong>durability</strong>",
+description: "<strong>3x</strong> <strong class='color-d' data-help='damage'>damage</strong> to mobs below <strong>25%</strong> <strong>durability</strong>",
```

### tech:reaction inhibitor  (2 lines; C: techList "reaction inhibitor")
```diff
@@ -14 +14 @@
-if (mob.health > mobs.mobSpawnWithHealth) mob.health = mobs.mobSpawnWithHealth
+if (mob[i].health > mobs.mobSpawnWithHealth) mob[i].health = mobs.mobSpawnWithHealth
```

### techDesc:scrap bots  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after mobs <strong>die</strong> you have a <strong>33%</strong> chance to<br>construct scrap <strong class='color-bot'>bots</strong> that last <s
+description: "after mobs <strong>die</strong> you have a <strong>33%</strong> chance to<br>construct scrap <strong class='color-bot' data-help='bot'>bots</stro
```

### techDesc:scrap refit  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after mobs <strong>die</strong> reset scrap <strong class='color-bot'>bots</strong><br>to <strong>15</strong> seconds of operation",
+description: "after mobs <strong>die</strong> reset scrap <strong class='color-bot' data-help='bot'>bots</strong><br>to <strong>15</strong> seconds of operatio
```

### techDesc:nail-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> that fires <strong>nails</strong> at mobs",
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> that fires <strong>nails</strong> at mobs",
```

### techDesc:nail-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>nail-bots</strong><br><strong>4x</strong> <em>
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>nail-bots</str
```

### techDesc:foam-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> that sprays sticky <strong>foam</strong> at mobs",
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> that sprays sticky <strong data-help='foam'>foam</strong> at mobs",
```

### techDesc:foam-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>foam-bots</strong><br><strong>2.5x</strong> fo
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>foam-bots</str
```

### techDesc:sound-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> that emits expanding<br>arcs of <strong>sound</strong> aimed towards nearby mobs",
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> that emits expanding<br>arcs of <strong>sound</strong> aimed towards nearby mo
```

### techDesc:sound-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>sound-bots</strong><br><strong>6x</strong> wav
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>sound-bots</st
```

### techDesc:boom-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> that <strong class='color-e'>explodes</strong> nearby mobs",
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> that <strong class='explode' data-help='explode'>explodes</strong> nearby mobs
```

### techDesc:boom-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>boom-bots</strong><br><strong>4x</strong> <str
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>boom-bots</str
```

### tech:laser-bot  (2 lines; C: techList "laser-bot")
```diff
@@ -12 +12 @@
-requires: "maximum energy above 50",
+requires: "max energy above 50",
```

### techDesc:laser-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> that uses <strong class='color-f'>energy</strong> to emit<br>a <strong class='color-laser'>las
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> that uses <strong class='energy' data-help='energy'>energy</strong> to emit<br
```

### techDesc:laser-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>laser-bots</strong><br><strong>2x</strong> <st
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>laser-bots</st
```

### techDesc:orbital-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> locked in <strong>orbit</strong> around you<br>that <strong>stuns</strong> and <strong class='
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> locked in <strong>orbit</strong> around you<br>that <strong>stuns</strong> and
```

### techDesc:orbital-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>orbital-bots</strong><br><strong>4x</strong> o
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>orbital-bots</
```

### techDesc:dynamo-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "construct a <strong class='color-bot'>bot</strong> that <strong class='color-d'>damages</strong> mobs and<br>generates <strong>+8</strong> <stron
+description: "construct a <strong class='color-bot' data-help='bot'>bot</strong> that <strong class='color-d' data-help='damage'>damages</strong> mobs and<br>g
```

### techDesc:dynamo-bot upgrade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>convert</strong> your <strong class='color-bot'>bots</strong> to <strong class='color-bot'>dynamo-bots</strong><br><strong>+24</strong> <
+description: "<strong>convert</strong> your <strong class='color-bot' data-help='bot'>bots</strong> to <strong class='color-bot' data-help='bot'>dynamo-bots</s
```

### techDesc:perimeter defense  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `for each permanent <strong class='color-bot'>bot</strong><br><strong>0.96x</strong> <strong class='color-defense'>damage taken</strong><em style ="floa
+return `for each permanent <strong class='color-bot' data-help='bot'>bot</strong><br><strong>0.96x</strong> <strong class='color-defense' data-help='defense'>d
```

### techDesc:network effect  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `for each permanent <strong class='color-bot'>bot</strong><br><strong>1.04x</strong> <strong class='color-d'>damage</strong><em style ="float: right;">(
+return `for each permanent <strong class='color-bot' data-help='bot'>bot</strong><br><strong>1.04x</strong> <strong class='color-d' data-help='damage'>damage</
```

### tech:fabrication  (2 lines; C: techList "fabrication")
```diff
@@ -13 +13 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r'>research</span> <span class='color-symbol'>=</span> 0`)
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r' data-help='research'>research</span> <span class='color-symbol'>=</span> 0`)
```

### techDesc:fabrication  (2 lines; C: none found)
```diff
@@ -3 +3 @@
-return `after you collect ${powerUps.orb.research(cost)}<span class="underline">expend</span> them<br>to construct a random <strong class='color-bot'>bot</stro
+return `after you collect ${powerUps.orb.research(cost)}<span class="expend" data-help="expend">expend</span> them<br>to construct a random <strong class='colo
```

### tech:open-source  (2 lines; C: techList "open-source")
```diff
@@ -10 +10 @@
-requires: "at least 2 bots",
+requires: "at least 2 bots, not determinism",
```

### techDesc:open-source  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `${powerUps.orb.tech()} ${powerUps.orb.field()} ${powerUps.orb.gun()} have <strong>+1</strong> <strong class='color-bot'>bot</strong> <strong clas
+description: `${powerUps.orb.tech()} ${powerUps.orb.field()} ${powerUps.orb.gun()} have <strong>+1</strong> <strong class='color-bot' data-help='bot'>bot</stro
```

### techDesc:ersatz  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>double</strong> your <strong class='color-bot'>bots</strong><br>remove <strong>all</strong> ${powerUps.orb.gun()} in your inventory`,
+description: `<strong>double</strong> your <strong class='color-bot' data-help='bot'>bots</strong><br>remove <strong>all</strong> ${powerUps.orb.gun()} in your
```

### techDesc:robotics  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `construct <strong>2</strong> random <strong class='color-bot'>bots</strong>`,
+description: `construct <strong>2</strong> random <strong class='color-bot' data-help='bot'>bots</strong>`,
```

### tech:Klemperer rosette  (2 lines; C: techList "Klemperer rosette")
```diff
@@ -2 +2 @@
-maxCount: 3,
+maxCount: 1,
```

### techDesc:Klemperer rosette  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `construct <strong>3</strong> <strong class='color-bot'>orbital-bots</strong><br><span style ="float: right;"><span class="underline">expend</span
+description: `construct <strong>3</strong> <strong class='color-bot' data-help='bot'>orbital-bots</strong><br><span style ="float: right;"><span class="expend"
```

### techDesc:manufacturing  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `construct <strong>3</strong> random <strong class='color-bot'>bots</strong> <span style ="float: right;"><span class="underline">expend</span> ${
+description: `construct <strong>3</strong> random <strong class='color-bot' data-help='bot'>bots</strong> <span style ="float: right;"><span class="expend" dat
```

### techDesc:BEAM robotics  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `build <strong>2</strong> random <strong class='color-bot'>bots</strong><span style ="float: right;"><span class="underline">expend</span> ${power
+description: `build <strong>2</strong> random <strong class='color-bot' data-help='bot'>bots</strong><span style ="float: right;"><span class="expend" data-hel
```

### techDesc:prototypes  (2 lines; C: none found)
```diff
@@ -33 +33 @@
-return `when <span class="color-paused">PAUSED</span> you can select<br>your <strong class='color-bot'>bot</strong> <strong>upgrade</strong> type${menu}`;
+return `when <span class="color-paused" data-help="pause">PAUSED</span> you can select<br>your <strong class='color-bot' data-help='bot'>bot</strong> <strong>u
```

### techDesc:decorrelation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>0.3x</strong> <strong class='color-defense'>damage taken</strong> if the ${powerUps.orb.gun()} and ${powerUps.orb.field()} keys<br>are <s
+description: `<strong>0.3x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong> if the ${powerUps.orb.gun()} and ${powerUps.orb.fie
```

### techDesc:anticorrelation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>2x</strong> <strong class='color-d'>damage</strong> if the ${powerUps.orb.gun()} and ${powerUps.orb.field()} keys<br>are <strong>not pres
+description: `<strong>2x</strong> <strong class='color-d' data-help='damage'>damage</strong> if the ${powerUps.orb.gun()} and ${powerUps.orb.field()} keys<br>a
```

### techDesc:mass driver  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>4x</strong> <strong class='color-block'>block</strong> collision <strong class='color-d'>damage</strong>",
+description: "<strong>4x</strong> <strong class='block' data-help='block'>block</strong> collision <strong class='color-d' data-help='damage'>damage</strong>",
```

### techDesc:Halbach array  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `throwing a <strong class='color-block'>block</strong> will<br>${tech.isTokamak ? "<strong class='color-e'>explode</strong>" : "throw"} other nearby <st
+return `throwing a <strong class='block' data-help='block'>block</strong> will<br>${tech.isTokamak ? "<strong class='explode' data-help='explode'>explode</stro
```

### techDesc:inflation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if <strong>holding</strong> a <strong class='color-block'>block</strong> <strong>0.1x</strong> <strong class='color-defense'>damage taken</strong
+description: "if <strong>holding</strong> a <strong class='block' data-help='block'>block</strong> <strong>0.1x</strong> <strong class='color-defense' data-hel
```

### techDesc:restitution  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>2.5x</strong> <strong class='color-block'>block</strong> collision <strong class='color-d'>damage</strong><br>after <strong>throwing</str
+description: "<strong>2.5x</strong> <strong class='block' data-help='block'>block</strong> collision <strong class='color-d' data-help='damage'>damage</strong>
```

### techDesc:flywheel  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>2.5x</strong> <strong class='color-block'>block</strong> collision <strong class='color-d'>damage</strong><br>after a mob <strong>dies</s
+description: "<strong>2.5x</strong> <strong class='block' data-help='block'>block</strong> collision <strong class='color-d' data-help='damage'>damage</strong>
```

### techDesc:buckling  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `if a <strong class='color-block'>block</strong> kills a mob there's a <strong>50%</strong> chance to<br>randomly spawn one of [${powerUps.orb.coupling(
+return `if a <strong class='block' data-help='block'>block</strong> kills a mob there's a <strong>${tech.isCrystallography && powerUp.length === 0 ? 100 : 50}%
```

### techDesc:first derivative  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>0.85x</strong> <strong class='color-defense'>damage taken</strong> per ${powerUps.orb.gun()} in inventory<br>while the <strong>1st</strong> ${p
+return `<strong>0.85x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong> per ${powerUps.orb.gun()} in inventory<br>while the <str
```

### tech:tessellation  (2 lines; C: techList "tessellation")
```diff
@@ -11 +10,0 @@
-tech.isFieldHarmReduction = true
@@ -16 +14,0 @@
-tech.isFieldHarmReduction = false
```

### techDesc:tessellation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>0.6x</strong> <strong class='color-defense'>damage taken</strong><span style ="float: right;"><span class="underline">expend</span> ${pow
+description: `<strong>0.6x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong><span style ="float: right;"><span class="expend" da
```

### techDesc:entropic gravity  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>crouching</strong> pulls <strong class='color-dark-matter'>dark matter</strong> towards you<br><strong>1.6x</strong> to all <strong class
+description: "<strong>crouching</strong> pulls <strong class='color-dark-matter' data-help='dark-matter'>dark matter</strong> towards you<br><strong>1.6x</stro
```

### techDesc:dark star  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `mobs <strong>inside</strong> <strong class='color-dark-matter'>dark matter</strong> are <strong class='color-d'>damaged</strong><br><strong>1.4x<
+description: `mobs <strong>inside</strong> <strong class='color-dark-matter' data-help='dark-matter'>dark matter</strong> are <strong class='color-d' data-help
```

### techDesc:contact explosive  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong class='color-e'>explode</strong> after mob <strong>collisions</strong><br><em>exploding doesn't reduce your health</em>`,
+description: `<strong class='explode' data-help='explode'>explode</strong> after mob <strong>collisions</strong><br><em>exploding doesn't reduce your health</e
```

### techDesc:Pauli exclusion  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `for <strong>7</strong> seconds after mob <strong>collisions</strong> gain<br><strong class="color-invulnerable">invulnerability</strong> and <em 
+description: `for <strong>7</strong> seconds after mob <strong>collisions</strong> gain<br><strong class="color-invulnerable" data-help="invulnerability">invul
```

### techDesc:spin-statistics theorem  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `for <strong>1.9</strong> seconds out of every <strong>7</strong> seconds gain<br><strong class="color-invulnerable">invulnerability</strong> and 
+description: `for <strong>1.9</strong> seconds out of every <strong>7</strong> seconds gain<br><strong class="color-invulnerable" data-help="invulnerability">i
```

### techDesc:fermion  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `if a mob has <strong>died</strong> in the last <strong>5</strong> seconds gain<br><strong class="color-invulnerable">invulnerability</strong> and
+description: `if a mob has <strong>died</strong> in the last <strong>5</strong> seconds gain<br><strong class="color-invulnerable" data-help="invulnerability">
```

### techDesc:Majorana fermion  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `gain <strong class="color-invulnerable">invulnerability</strong> and <em style="opacity: 0.3;">blocked <strong class='color-f'>energy</strong> re
+description: `gain <strong class="color-invulnerable" data-help="invulnerability">invulnerability</strong> and <em style="opacity: 0.3;">blocked <strong class=
```

### techDesc:abelian group  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>3x</strong> <strong class='color-d'>damage</strong> while <strong class="color-invulnerable">invulnerable</strong>`,
+description: `<strong>3x</strong> <strong class='color-d' data-help='damage'>damage</strong> while <strong class="color-invulnerable" data-help="invulnerabilit
```

### techDesc:refrigerant  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after losing at least <strong>5</strong> ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"}
+return `after losing at least <strong>5</strong> ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h'
```

### techDesc:piezoelectricity  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if you <strong>collide</strong> with a mob<br>generate <strong>+2048</strong> <strong class='color-f'>energy</strong>",
+description: "if you <strong>collide</strong> with a mob<br>generate <strong>+2048</strong> <strong class='energy' data-help='energy'>energy</strong>",
```

### techDesc:ground state  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>+300</strong> maximum <strong class='color-f'>energy</strong><br><strong>0.66x</strong> passive <strong class='color-f'>energy</strong> g
+description: "<strong>+300</strong> max <strong class='energy' data-help='energy'>energy</strong><br><strong>0.66x</strong> passive <strong class='energy' data
```

### tech:heat engine  (2 lines; C: techList "heat engine")
```diff
@@ -7 +7 @@
-requires: "not CPT",
+requires: "",
```

### techDesc:heat engine  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.4x</strong> <strong class='color-d'>damage</strong><br><strong>–50</strong> maximum <strong class='color-f'>energy</strong>`,
+description: `<strong>1.4x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><strong>–50</strong> max <strong class='energy' data-help='en
```

### techDesc:exothermic process  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.6x</strong> <strong class='color-d'>damage</strong><br><strong>–5</strong> <strong class='color-f'>energy</strong> after mobs <strong>d
+description: "<strong>1.6x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><strong>–5</strong> <strong class='energy' data-help='energy'
```

### techDesc:Gibbs free energy  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.007x</strong> <strong class='color-d'>damage</strong> for each missing <strong class='color-f'>energy</strong><br><strong>+6%</strong> chance
+return `<strong>1.007x</strong> <strong class='color-d' data-help='damage'>damage</strong> for each missing <strong class='energy' data-help='energy'>energy</s
```

### techDesc:overcharge  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>+100</strong> maximum <strong class='color-f'>energy</strong><br><strong>+5%</strong> chance to get <strong class='color-junk'>JUNK</stro
+description: "<strong>+100</strong> max <strong class='energy' data-help='energy'>energy</strong><br><strong>+5%</strong> chance to get <strong class='color-ju
```

### techDesc:Maxwells demon  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-f'>energy</strong> above maximum decays <strong>30x</strong> slower<br><strong>+5%</strong> chance to get <strong class='col
+description: "<strong class='energy' data-help='energy'>energy</strong> above max decays <strong>30x</strong> slower<br><strong>+5%</strong> chance to get <str
```

### techDesc:inductive charging  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if <strong>crouched</strong> <strong>7x</strong> passive <strong class='color-f'>energy</strong> generation<br>otherwise <strong>0x</strong> pass
+description: "if <strong>crouched</strong> <strong>7x</strong> passive <strong class='energy' data-help='energy'>energy</strong> generation<br>otherwise <stron
```

### techDesc:energy conservation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "doing <strong class='color-d'>damage</strong> to mobs generates <strong class='color-f'>energy</strong>",
+description: "doing <strong class='color-d' data-help='damage'>damage</strong> to mobs generates <strong class='energy' data-help='energy'>energy</strong>",
```

### tech:waste heat recovery  (2 lines; C: techList "waste heat recovery")
```diff
@@ -9 +9 @@
-requires: "maximum energy above 100",
+requires: "max energy above 100",
```

### techDesc:waste heat recovery  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if a mob has <strong>died</strong> in the last <strong>5</strong> seconds<br>generate <strong>0.05x</strong> maximum <strong class='color-f'>ener
+description: "if a mob has <strong>died</strong> in the last <strong>5</strong> seconds<br>generate <strong>0.05x</strong> max <strong class='energy' data-help
```

### tech:recycling  (2 lines; C: techList "recycling")
```diff
@@ -10 +10 @@
-requires: "maximum health above 100",
+requires: "max health above 100",
```

### techDesc:recycling  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `recover <strong>0.005x</strong> maximum ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"} 
+return `recover <strong>0.005x</strong> max ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h' data
```

### techDesc:fluoroantimonic acid  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `if your ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"} is above <strong>100</strong><br
+return `if your ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h' data-help='health'>health</stron
```

### techDesc:control theory  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2x</strong> <strong class='color-d'>damage</strong><br>while your ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong 
+return `<strong>2x</strong> <strong class='color-d' data-help='damage'>damage</strong><br>while your ${tech.isEnergyHealth ? "<strong class='energy' data-help=
```

### techDesc:stability  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>0.1x</strong> <strong class='color-defense'>damage taken</strong><br>while your ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong
+return `<strong>0.1x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong><br>while your ${tech.isEnergyHealth ? "<strong class='ene
```

### techDesc:instability  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2.5x</strong> <strong class='color-d'>damage</strong> while your <strong class='color-defense'>damage taken</strong> is <strong>1.00x</strong><
+return `<strong>2.5x</strong> <strong class='color-d' data-help='damage'>damage</strong> while your <strong class='color-defense' data-help='defense'>damage ta
```

### techDesc:torpor  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if a mob has <strong>not died</strong> in the last <strong>5</strong> seconds<br><strong>0.3x</strong> <strong class='color-defense'>damage taken
+description: "if a mob has <strong>not died</strong> in the last <strong>5</strong> seconds<br><strong>0.3x</strong> <strong class='color-defense' data-help='d
```

### tech:homeostasis  (2 lines; C: techList "homeostasis")
```diff
@@ -9 +9 @@
-requires: "health below 60",
+requires: "health below 90",
```

### techDesc:homeostasis  (2 lines; C: none found)
```diff
@@ -3 +3 @@
-return `missing ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"} reduces <strong class='color-def
+return `missing ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h' data-help='health'>health</stron
```

### techDesc:negative feedback  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.006x</strong> <strong class='color-d'>damage</strong> for each missing ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<
+return `<strong>1.06x</strong> <strong class='color-d' data-help='damage'>damage</strong> for each missing 10 ${tech.isEnergyHealth ? "<strong class='energy' d
```

### techDesc:quantum Zeno effect  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `you can only <strong>die</strong> if you <strong>exit</strong> level with <strong class='color-h'>health</strong> < <strong>0</strong><br><strong>3x</s
+return `you can only <strong>die</strong> if you <strong>exit</strong> level with <strong class='color-h' data-help='health'>health</strong> < <strong>0</stron
```

### techDesc:quantum Darwinism  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `once per level if <strong class='color-h'>health</strong> < <strong>0</strong><br>spawn ${powerUps.orb.tech()} and <strong>+2%</strong> chance to get <
+return `once per level if <strong class='color-h' data-help='health'>health</strong> < <strong>0</strong><br>spawn ${powerUps.orb.tech()} and <strong>+2%</stro
```

### techDesc:antiscience  (2 lines; C: none found)
```diff
@@ -4 +4 @@
-return `<strong>–10</strong> ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"} after picking up ${
+return `<strong>${this.damage}x</strong> <strong class='color-d' data-help='damage'>damage</strong>, but <strong>–10</strong> ${tech.isEnergyHealth ? "<strong 
```

### techDesc:ergodicity  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `${powerUps.orb.heal()} give <strong>0.5x</strong> ${powerUps.healGiveMaxEnergy ? "max <strong class='color-f'>energy</strong>" : "<strong class='color-
+return `${powerUps.orb.heal()} give <strong>0.5x</strong> ${powerUps.healGiveMaxEnergy ? "max <strong class='energy' data-help='energy'>energy</strong>" : "<st
```

### techDesc:induction brake  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after using ${powerUps.orb.heal()}<br><strong class='color-s'>slow</strong> nearby mobs for <strong>17</strong> seconds`
+return `after using ${powerUps.orb.heal()}<br><strong class='color-s' data-help='slow'>slow</strong> nearby mobs for <strong>17</strong> seconds`
```

### techDesc:adiabatic healing  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `${powerUps.orb.heal()} give <strong>2x</strong> ${powerUps.healGiveMaxEnergy ? "max <strong class='color-f'>energy</strong>" : "<strong class='color-h'
+return `${powerUps.orb.heal()} give <strong>2x</strong> ${powerUps.healGiveMaxEnergy ? "max <strong class='energy' data-help='energy'>energy</strong>" : "<stro
```

### techDesc:quenching  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>0.6x</strong> of ${powerUps.orb.heal()} over<strong class='color-h'>healing</strong><br>is added to <strong>maximum</strong> <strong class='col
+return `<strong>0.6x</strong> of ${powerUps.orb.heal()} over<strong class='color-h' data-help='health'>healing</strong><br>is added to <strong>max</strong> <st
```

### techDesc:accretion  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<div class="heal-circle"></div> follow you, even between levels<br><strong>+5%</strong> chance to <strong class='color-dup'>duplicate</strong> new <str
+return `<div class="heal-circle"></div> follow you, even between levels<br><strong>+5%</strong> chance to <strong class='color-dup' data-help='duplicate'>dupli
```

### techDesc:accretion disk  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.08x</strong> <strong class='color-d'>damage</strong> per <strong>power up</strong> on this <strong>level</strong><br><strong>+5%</strong> cha
+return `<strong>1.08x</strong> <strong class='color-d' data-help='damage'>damage</strong> per <strong>power up</strong> on this <strong>level</strong><br><stro
```

### techDesc:maintenance  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2x</strong> <em class='flicker'>chance</em> for ${powerUps.orb.tech()} <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</sp
+return `<strong>2x</strong> <em class='flicker'>chance</em> for ${powerUps.orb.tech()} <strong class='color-choice' data-help='choice'><span>ch</span><span>oi<
```

### techDesc:self-assembly  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `at the start of each <strong>level</strong><br>for every <strong>20</strong> missing ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" 
+return `at the start of each <strong>level</strong><br>spawn ${powerUps.orb.heal()} for every <strong>20</strong> missing ${tech.isEnergyHealth ? "<strong clas
```

### techDesc:weak anthropic principle  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after <strong>anthropic principle</strong> prevents <strong>death</strong><br><strong>+60%</strong> <strong class='color-dup'>duplication</strong
+description: "after <strong>anthropic principle</strong> prevents <strong>death</strong><br><strong>+60%</strong> <strong class='color-dup' data-help='duplicat
```

### techDesc:strong anthropic principle  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after <strong>anthropic principle</strong> prevents <strong>death</strong><br><strong>2.71828x</strong> <strong class='color-d'>damage</strong> f
+description: "after <strong>anthropic principle</strong> prevents <strong>death</strong><br><strong>2.71828x</strong> <strong class='color-d' data-help='damage
```

### techDesc:many-worlds  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `at the start of each <strong>level</strong> spawn ${powerUps.orb.tech()}<br>and enter an <strong class='alt'>alternate reality</strong>`,
+description: `at the start of each <strong>level</strong> spawn ${powerUps.orb.tech()}<br>and enter an <strong class='alt' data-help='alternate-reality'>altern
```

### techDesc:Ψ(t) collapse  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after a <strong>boss</strong> <strong>dies</strong> spawn ${powerUps.orb.research(4)}<br>if you <strong class='color-r'>research</strong> enter a
+description: `after a <strong>boss</strong> <strong>dies</strong> spawn ${powerUps.orb.research(6)}<br>if you <strong class='color-r' data-help='research'>rese
```

### techDesc:decoherence  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after a <strong>boss</strong> <strong>dies</strong> spawn ${simulation.difficultyMode > 2 ? powerUps.orb.research(2) : powerUps.orb.research(4)}<br>${p
+return `after a <strong>boss</strong> <strong>dies</strong> spawn ${simulation.difficultyOptions.isSecondBoss ? powerUps.orb.research(2) : powerUps.orb.researc
```

### techDesc:coherence  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after observing a ${powerUps.orb.tech()} <strong class='color-choice'><span>ch</span><span>oi</span><span>ce</span></strong><br>that <strong clas
+description: `after observing a ${powerUps.orb.tech()} <strong class='color-choice' data-help='choice'><span>ch</span><span>oi</span><span>ce</span></strong><b
```

### techDesc:counterfactual  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>randomize</strong> ${powerUps.orb.tech()} <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</span></strong><br><em sty
+description: `<strong>randomize</strong> ${powerUps.orb.tech()} <strong class='color-choice' data-help='choice'><span>ch</span><span>oi</span><span>ces</span><
```

### techDesc:peer review  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after <strong class='color-r'>researching</strong> or <span class="underline">expending</span> ${powerUps.orb.research(1)}<br>gain <strong>1.02x<
+description: `after <strong class='color-r' data-help='research'>researching</strong> or <span class="expend" data-help="expend">expending</span> ${powerUps.or
```

### techDesc:clinical peer review  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after <strong class='color-r'>researching</strong> or <span class="underline">expending</span> ${powerUps.orb.research(1)}<br>spawn ${powerUps.orb.heal
+return `after <strong class='color-r' data-help='research'>researching</strong> or <span class="expend" data-help="expend">expending</span> ${powerUps.orb.rese
```

### techDesc:pseudoscience  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `when <strong class='color-choice'><span>ch</span><span>oos</span><span>ing</span></strong> <strong class='color-r'>research</strong> <strong>2</s
+description: `when <strong class='color-choice' data-help='choice'><span>ch</span><span>oos</span><span>ing</span></strong> <strong class='color-r' data-help='
```

### tech:perturbation theory  (2 lines; C: techList "perturbation theory")
```diff
@@ -9 +9 @@
-requires: "no research",
+requires: "at most 1 research",
```

### techDesc:perturbation theory  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>3x</strong> <em>fire rate</em><br><span class='color-remove'>eject</span> this if you have more than one ${powerUps.orb.research(1)}`,
+description: `<strong>3x</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span><br><span class='color-remove' data-help='eject'>eject</s
```

### techDesc:frequentist  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>47%</strong> chance to spawn ${powerUps.orb.research(1)} after <span class="underline">expending</span> ${powerUps.orb.research(1)}<br><s
+description: `<strong>47%</strong> chance to spawn ${powerUps.orb.research(1)} after <span class="expend" data-help="expend">expending</span> ${powerUps.orb.re
```

### techDesc:Bayesian  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.06x</strong> <strong class='color-d'>damage</strong> per ${powerUps.orb.research(1)} in your inventory<br><em style ="float: right;">(${(1 + 
+return `<strong>1.06x</strong> <strong class='color-d' data-help='damage'>damage</strong> per ${powerUps.orb.research(1)} in your inventory<br><em style ="floa
```

### techDesc:ansatz  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after <strong class='color-choice'><span>ch</span><span>oos</span><span>ing</span></strong> ${powerUps.orb.field()} ${powerUps.orb.tech()} ${powe
+description: `after <strong class='color-choice' data-help='choice'><span>ch</span><span>oos</span><span>ing</span></strong> ${powerUps.orb.field()} ${powerUps
```

### techDesc:Grand Unified Theory  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `${powerUps.orb.coupling()} is <strong class='color-dup'>duplicated</strong> when it spawns, but when<br>${powerUps.orb.field()} or ${powerUps.orb
+description: `${powerUps.orb.coupling()} is <strong class='color-dup' data-help='duplicate'>duplicated</strong> when it spawns, but when<br>${powerUps.orb.fiel
```

### techDesc:brainstorming  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `every <strong>1.5</strong> seconds use <strong>25</strong> <strong class='color-f'>energy</strong><br>to <strong>randomize</strong> ${powerUps.orb.tech
+return `every <strong>${((2000 - simulation.difficultyMode * 100) / 1000).toFixed(1)}</strong> seconds use <strong>25</strong> <strong class='energy' data-help
```

### techDesc:cross-disciplinary  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `${powerUps.orb.tech()} have an extra ${powerUps.orb.field()} or ${powerUps.orb.gun()} <strong class='color-choice'><span>ch</span><span>oi</span>
+description: `${powerUps.orb.tech()} have an extra ${powerUps.orb.field()} or ${powerUps.orb.gun()} <strong class='color-choice' data-help='choice'><span>ch</s
```

### techDesc:a priori  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after <strong class='color-choice'><span>ch</span><span>oos</span><span>ing</span></strong> a ${powerUps.orb.field()} or ${powerUps.orb.gun()}<br
+description: `after <strong class='color-choice' data-help='choice'><span>ch</span><span>oos</span><span>ing</span></strong> ${powerUps.orb.field()} &nbsp;&nbs
```

### techDesc:emergence  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `${powerUps.orb.field()} ${powerUps.orb.tech()} ${powerUps.orb.gun()} have <strong>+1</strong> <strong class='color-choice'><span>ch</span><span>o
+description: `${powerUps.orb.field()} ${powerUps.orb.tech()} ${powerUps.orb.gun()} have <strong>+1</strong> <strong class='color-choice' data-help='choice'><sp
```

### techDesc:path integral  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `your next ${powerUps.orb.tech()} has all possible <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</span></strong><br><strong
+description: `your next ${powerUps.orb.tech()} has all possible <strong class='color-choice' data-help='choice'><span>ch</span><span>oi</span><span>ces</span><
```

### tech:determinism  (2 lines; C: techList "determinism")
```diff
@@ -11 +11 @@
-requires: "not emergence, cross-disciplinary, integrated circuit",
+requires: "not emergence, cross-disciplinary, open-source",
```

### techDesc:determinism  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `spawn ${powerUps.orb.tech()}${powerUps.orb.tech()}${powerUps.orb.tech()}${powerUps.orb.tech()}<br>${powerUps.orb.field()} ${powerUps.orb.tech()} 
+description: `spawn ${powerUps.orb.tech()}${powerUps.orb.tech()}${powerUps.orb.tech()}${powerUps.orb.tech()}<br>${powerUps.orb.field()} ${powerUps.orb.tech()} 
```

### techDesc:archetype  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>4x</strong> chance to get your <strong>top ${this.num}</strong> ${powerUps.orb.tech()} <strong class='color-choice'><span>ch</span><span>oi</sp
+return `<strong>4x</strong> chance to get your <strong>top ${this.num}</strong> ${powerUps.orb.tech()} <strong class='color-choice' data-help='choice'><span>ch
```

### tech:aberration  (2 lines; C: techList "aberration")
```diff
@@ -10 +10 @@
-return localSettings.isAllowed && localSettings.techHistory && localSettings.techHistory.length > 200 && !tech.isArchetype
+return localSettings.isAllowed && localSettings.techHistory && localSettings.techHistory.length > 200
```

### techDesc:aberration  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>0</strong> chance to get your <strong>top ${this.num}</strong> ${powerUps.orb.tech()} <strong class='color-choice'><span>ch</span><span>oi</spa
+return `<strong>0</strong> chance to get your <strong>top ${this.num}</strong> ${powerUps.orb.tech()} <strong class='color-choice' data-help='choice'><span>ch<
```

### techDesc:technical debt  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `increase <strong class='color-d'>damage</strong> by <strong>4x</strong>, but reduce <strong class='color-d'>damage</strong><br>by <strong>0.15x</strong
+return `increase <strong class='color-d' data-help='damage'>damage</strong> by <strong>4x</strong>, but reduce <strong class='color-d' data-help='damage'>damag
```

### techDesc:meta-analysis  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `if you <strong class='color-choice'><span>ch</span><span>oo</span><span>se</span></strong> <strong class='color-junk'>JUNK</strong><br>you get a 
+description: `if you <strong class='color-choice' data-help='choice'><span>ch</span><span>oo</span><span>se</span></strong> <strong class='color-junk' data-hel
```

### techDesc:dark patterns  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.3x</strong> <strong class='color-d'>damage</strong><br><strong>+15%</strong> chance to get <strong class='color-junk'>JUNK</strong> <st
+description: "<strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><strong>+15%</strong> chance to get <strong class='color-junk
```

### techDesc:junk DNA  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `increase <strong class='color-d'>damage</strong> by twice your<br><strong class='color-junk'>JUNK</strong> chance <em style ="float: right;">(${(1 + 2 
+return `increase <strong class='color-d' data-help='damage'>damage</strong> by twice your<br><strong class='color-junk' data-help='junk'>JUNK</strong> chance <
```

### techDesc:mass production  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>+3%</strong> chance to <strong class='color-dup'>duplicate</strong> new <strong>power ups</strong><br>${powerUps.orb.tech()} gain <strong class
+return `<strong>+3%</strong> chance to <strong class='color-dup' data-help='duplicate'>duplicate</strong> new <strong>power ups</strong><br>${powerUps.orb.tech
```

### techDesc:Lie group  (2 lines; C: none found)
```diff
@@ -8 +8 @@
-return `randomly <strong>merge</strong> one of [${powerUps.orb.coupling(1)} ${powerUps.orb.boost(1)} ${powerUps.orb.research(1)} ${powerUps.orb.ammo(1)}] into 
+return `randomly <strong>merge</strong> one of [${powerUps.orb.coupling(1)} ${powerUps.orb.boost(1)} ${powerUps.orb.research(1)} ${powerUps.orb.ammo(1)} ${powe
```

### tech:options exchange  (2 lines; C: techList "options exchange")
```diff
@@ -3 +3 @@
-<strong>randomizes</strong> and <strong>3x</strong> <strong class='color-choice'><span>ch</span><span>oi</span><span>ces</span></strong> <em style ="float: rig
+<strong>randomizes</strong> and <strong>3x</strong> <strong class='color-choice' data-help='choice'><span>ch</span><span>oi</span><span>ces</span></strong> <em
```

### techDesc:futures exchange  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `clicking <strong class='color-cancel'>cancel</strong> for ${powerUps.orb.field()} ${powerUps.orb.tech()} ${powerUps.orb.gun()}<br>gives <strong>+
+description: `clicking <strong class='color-cancel'>cancel</strong> for ${powerUps.orb.field()} ${powerUps.orb.tech()} ${powerUps.orb.gun()}<br>gives <strong>+
```

### techDesc:replication  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>+10%</strong> chance to <strong class='color-dup'>duplicate</strong> new <strong>power ups</strong><br><strong>+10%</strong> chance to ge
+description: "<strong>+10%</strong> chance to <strong class='color-dup' data-help='duplicate'>duplicate</strong> new <strong>power ups</strong><br><strong>+10%
```

### techDesc:metastability  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>+13%</strong> chance to <strong class='color-dup'>duplicate</strong> new <strong>power ups</strong><br><strong class='color-dup'>duplicat
+description: "<strong>+13%</strong> chance to <strong class='color-dup' data-help='duplicate'>duplicate</strong> new <strong>power ups</strong><br><strong clas
```

### techDesc:correlated damage  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong class='color-dup'>duplication</strong> increases <strong class='color-d'>damage</strong><br><em style ="float: right;">(${(1 + Math.min(1, tech
+return `<strong class='color-dup' data-help='duplicate'>duplication</strong> increases <strong class='color-d' data-help='damage'>damage</strong><br><em style 
```

### techDesc:parthenogenesis  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>+8%</strong> chance to <strong class='color-dup'>duplicate</strong> new <strong>power ups</strong><br><strong class='color-dup'>duplicati
+description: "<strong>+8%</strong> chance to <strong class='color-dup' data-help='duplicate'>duplicate</strong> new <strong>power ups</strong><br><strong class
```

### techDesc:filament  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>power ups</strong> grow <strong class="color-wire">filament</strong> by <strong>+1</strong>, mobs <strong>cut</strong> it<br><strong>+1%</stron
+return `getting <strong>power ups</strong> grows <strong class="color-wire" data-help="wire">filament</strong> by <strong>+1</strong>, mobs <strong>cut</strong
```

### techDesc:chitin  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after mobs <strong>die</strong> grow <strong class="color-wire">filament</strong> by <strong>+2</strong> segments<br>if <strong class="color-wire
+description: `after mobs <strong>die</strong> grow <strong class="color-wire" data-help="wire">filament</strong> by <strong>+2</strong> segments<br>if <strong 
```

### techDesc:mycelium  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `regrow <strong class="color-wire">filament</strong> if it has fewer than <strong>10</strong> segments<br>release a <strong class='color-p' style=
+description: `regrow <strong class="color-wire" data-help="wire">filament</strong> if it has fewer than <strong>10</strong> segments<br>release a <strong class
```

### techDesc:fiber optics  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong class="color-wire">filament</strong> emits a <strong class='color-laser'>laser</strong> for <strong>0</strong> <strong class='color-f'>energy</
+return `<strong class="color-wire" data-help="wire">filament</strong> emits a <strong class='color-laser' data-help='laser'>laser</strong> for <strong>0</stron
```

### techDesc:world line  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `if <strong class="color-wire">filament</strong> is cut <strong style='letter-spacing: 2px;'>stop time</strong> for a moment<br><strong>power ups<
+description: `if <strong class="color-wire" data-help="wire">filament</strong> is cut <strong style='letter-spacing: 2px;'>stop time</strong> for a moment<br><
```

### techDesc:stimulated emission  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>+20%</strong> chance to <strong class='color-dup'>duplicate</strong> new <strong>power ups</strong>,<br><strong>collisions</strong> <span
+description: `<strong>+22%</strong> chance to <strong class='color-dup' data-help='duplicate'>duplicate</strong> new <strong>power ups</strong>,<br><strong>col
```

### techDesc:strange attractor  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.1x</strong> <strong class='color-d'>damage</strong><br><span class='color-remove'>removing</span> this increases <strong class='color-dup'>du
+return `<strong>1.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><span class='color-remove' data-help='remove'>removing</span> this 
```

### techDesc:strange loop  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.1x</strong> <strong class='color-d'>damage</strong><br><span class='color-remove'>removing</span> this gives a ${powerUps.orb.tech()} w
+description: `<strong>1.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><span class='color-remove' data-help='remove'>removing</span>
```

### techDesc:null hypothesis  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.1x</strong> <strong class='color-d'>damage</strong><span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.re
+description: `<strong>1.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><span style ="float: right;"><span class="expend" data-help="expe
```

### techDesc:martingale  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<span style = 'font-size:95%;'><strong>${(1 + this.damage).toFixed(1)}x</strong> <strong class='color-d'>damage</strong>. <span class='color-remove'>re
+return `<span style = 'font-size:95%;'><strong>${(1 + this.damage).toFixed(1)}x</strong> <strong class='color-d' data-help='damage'>damage</strong>. <span clas
```

### techDesc:arms trade  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.1x</strong> <strong class='color-d'>damage</strong><br><span class='color-remove'>removing</span> this spawns ${powerUps.orb.gun()}${powerUps
+return `<strong>1.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><span class='color-remove' data-help='remove'>removing</span> this 
```

### techDesc:externality  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.1x</strong> <strong class='color-d'>damage</strong><br><span class='color-remove'>removing</span> this spawns <strong>${this.ammo}</strong> $
+return `<strong>1.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><span class='color-remove' data-help='remove'>removing</span> this 
```

### techDesc:ectomy  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.1x</strong> <strong class='color-d'>damage</strong><br><span class='color-remove'>removing</span> this spawns <strong>${this.heals}</strong> 
+return `<strong>1.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><br><span class='color-remove' data-help='remove'>removing</span> this 
```

### techDesc:planned obsolescence  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `on entering a new <strong>level</strong> <span class='color-remove'>eject</span> your oldest ${powerUps.orb.tech()}<br>and gain <strong>1.1x</strong> <
+return `on entering a new <strong>level</strong> <span class='color-remove' data-help='eject'>eject</span> your oldest ${powerUps.orb.tech()}<br>and gain <stro
```

### techDesc:zeitgeist  (2 lines; C: none found)
```diff
@@ -16 +16 @@
-return `when <span class="color-paused">PAUSED</span> select a ${powerUps.orb.tech()} that will be <span class='color-remove'>ejected</span> at
+return `when <span class="color-paused" data-help="pause">PAUSED</span> select a ${powerUps.orb.tech()} that will be <span class='color-remove' data-help='ejec
```

### techDesc:paradigm shift  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `when <span class="color-paused">PAUSED</span> clicking your ${powerUps.orb.tech()} <span class='color-remove'>ejects</span> them<br>costs <strong id="p
+return `when <span class="color-paused" data-help="pause">PAUSED</span> clicking your ${powerUps.orb.tech()} <span class='color-remove' data-help='eject'>eject
```

### techDesc:Born rule  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span class='color-remove'>eject</span> all your ${powerUps.orb.tech()}`,
+description: `<span class='color-remove' data-help='eject'>eject</span> all your ${powerUps.orb.tech()}`,
```

### tech:Occams razor  (2 lines; C: techList "Occams razor")
```diff
@@ -24 +24 @@
-simulation.inGameConsole(`<span class='color-var'>tech</span>.<strong class='color-d'>damage</strong> *= ${(1 + this.damage).toFixed(2)} <em>
+simulation.inGameConsole(`<span class='color-var'>tech</span>.<strong class='color-d' data-help='damage'>damage</strong> *= ${(1 + this.damage).toFixed(2)} <em
```

### techDesc:Occams razor  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `randomly <span class='color-remove'>remove</span> <strong>half</strong> your ${powerUps.orb.tech()}<br>for each removed <strong>${(1 + this.damagePerRe
+return `randomly <span class='color-remove' data-help='remove'>remove</span> <strong>half</strong> your ${powerUps.orb.tech()}<br>for each removed <strong>${(1
```

### techDesc:exchange symmetry  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span class='color-remove'>remove</span> a random ${powerUps.orb.tech()}<br>spawn ${powerUps.orb.gun()}${powerUps.orb.gun()}${powerUps.orb.gun()}
+description: `<span class='color-remove' data-help='remove'>remove</span> a random ${powerUps.orb.tech()}<br>spawn ${powerUps.orb.gun()}${powerUps.orb.gun()}${
```

### techDesc:indistinguishable particles  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span class='color-remove'>remove</span> a random ${powerUps.orb.tech()}<br>spawn ${powerUps.orb.field()}${powerUps.orb.field()}${powerUps.orb.fi
+description: `<span class='color-remove' data-help='remove'>remove</span> a random ${powerUps.orb.tech()}<br>spawn ${powerUps.orb.field()}${powerUps.orb.field(
```

### techDesc:Monte Carlo method  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span class='color-remove'>remove</span> a random ${powerUps.orb.tech()}<br>spawn ${powerUps.orb.tech()}${powerUps.orb.tech()}`,
+description: `<span class='color-remove' data-help='remove'>remove</span> a random ${powerUps.orb.tech()}<br>spawn ${powerUps.orb.tech()}${powerUps.orb.tech()}
```

### techDesc:needle ice  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after <strong>needles</strong> impact walls<br>they chip off <strong>1-2</strong> freezing <strong class='color-s'>ice IX</strong> crystals`,
+description: `after <strong>needles</strong> impact walls<br>they chip off <strong>1-2</strong> freezing <strong class='color-s' data-help='slow'>ice IX</stron
```

### techDesc:nanowires  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>needles</strong> tunnel through <strong class='color-block'>blocks</strong> and <strong>map</strong><br><strong>1.2x</strong> needle <str
+description: `<strong>needles</strong> tunnel through <strong class='block' data-help='block'>blocks</strong> and <strong>map</strong><br><strong>1.2x</strong>
```

### techDesc:ceramics  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>needles</strong> and ${b.guns[9].harpoonName()} pierce <strong>shields</strong><br>directly <strong class='color-d'>damaging</strong> shielded 
+return `<strong>needles</strong> and ${b.guns[9].harpoonName()} pierce <strong>shields</strong><br>directly <strong class='color-d' data-help='damage'>damaging
```

### tech:pneumatic actuator  (2 lines; C: techList "pneumatic actuator")
```diff
@@ -11,0 +12 @@
+let i, len
@@ -17,0 +19 @@
+let i, len
```

### techDesc:pneumatic actuator  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>nail gun</strong> takes <strong>no</strong> time to ramp up<br>to its fastest <em>fire rate</em>",
+description: "<strong>nail gun</strong> takes <strong>no</strong> time to ramp up<br>to its fastest <span class='color-fire-rate' data-help='fire-rate'>fire ra
```

### techDesc:ice crystal nucleation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>nail gun</strong> uses <strong class='color-f'>energy</strong> instead of <strong class='color-ammo'>ammo</strong><br>to condense <strong
+description: "<strong>nail gun</strong> uses <strong class='energy' data-help='energy'>energy</strong> instead of <strong class='color-ammo'>ammo</strong><br>t
```

### tech:rotary cannon  (2 lines; C: techList "rotary cannon")
```diff
@@ -11,0 +12 @@
+let i, len
@@ -17,0 +19 @@
+let i, len
```

### techDesc:rotary cannon  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>nail gun</strong> has increased muzzle <strong class="color-speed">speed</strong>,<br>maximum <em>fire rate</em>, <strong>accuracy</stron
+description: `<strong>nail gun</strong> has increased muzzle <strong class="color-speed" data-help="movement">speed</strong>,<br>max <span class='color-fire-ra
```

### techDesc:gauge  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>rivets</strong>, <strong>needles</strong>, <strong>super balls</strong>, and <strong>nails</strong><br>have <strong>1.3x</strong> mass an
+description: `<strong>rivets</strong>, <strong>needles</strong>, <strong>super balls</strong>, and <strong>nails</strong><br>have <strong>1.3x</strong> mass an
```

### techDesc:supercritical fission  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if <strong>nails</strong>, <strong>needles</strong>, or <strong>rivets</strong> strike mobs<br>near their <strong>center</strong> they trigger an
+description: "if <strong>nails</strong>, <strong>needles</strong>, or <strong>rivets</strong> strike mobs<br>near their <strong>center</strong> they trigger an
```

### techDesc:irradiated  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-p'>radioactive</strong>: <strong>nails</strong>, <strong>needles</strong>, <strong>rivets</strong>, <strong class='color-s'>
+description: "<strong class='color-p' data-help='radioactive'>radioactive</strong>: <strong>nails</strong>, <strong>needles</strong>, <strong>rivets</strong>, 
```

### techDesc:polonium-210  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong class='color-p'>radioactive</strong> <strong class='color-d'>damage</strong> lasts <strong>138</strong> days<br><span style ="float: righ
+description: `<strong class='color-p' data-help='radioactive'>radioactive</strong> <strong class='color-d' data-help='damage'>damage</strong> lasts <strong>138
```

### techDesc:decay chain  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "each <strong>stack</strong> of <strong class='color-p'>radiation</strong><br>increases <strong class='color-p'>radiation</strong> <strong class='
+description: "each <strong>stack</strong> of <strong class='color-p' data-help='radioactive'>radiation</strong><br>increases <strong class='color-p' data-help=
```

### tech:spin-statistics  (2 lines; C: techList "spin-statistics")
```diff
@@ -12,0 +13 @@
+let i, len
@@ -23,0 +25 @@
+let i, len
```

### techDesc:spin-statistics  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after firing the <strong>shotgun</strong> you are <strong class="color-invulnerable">invulnerable</strong><br><strong>shotgun</strong> has <stron
+description: `after firing the <strong>shotgun</strong> you are <strong class="color-invulnerable" data-help="invulnerability">invulnerable</strong><br><strong
```

### techDesc:Newtons 3rd law  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.7x</strong> <strong>shotgun</strong> <em>fire rate</em> and <strong>recoil</strong>",
+description: "<strong>1.7x</strong> <strong>shotgun</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span> and <strong>recoil</strong>",
```

### techDesc:Noether violation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.5x</strong> <strong>shotgun</strong> <strong class='color-d'>damage</strong><br><strong>shotgun</strong> <strong>recoil</strong> is rev
+description: "<strong>1.5x</strong> <strong>shotgun</strong> <strong class='color-d' data-help='damage'>damage</strong><br><strong>shotgun</strong> <strong>rec
```

### tech:repeater  (2 lines; C: techList "repeater")
```diff
@@ -10 +10 @@
-requires: "shotgun, not Newtons 3rd law",
+requires: "shotgun",
```

### techDesc:repeater  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>shotgun</strong> fires again for no <strong class='color-ammo'>ammo</strong><br>reduced <strong>0.5x</strong> <strong>shotgun</strong> <e
+description: "<strong>shotgun</strong> fires again for no <strong class='color-ammo'>ammo</strong><br>reduced <strong>0.5x</strong> <strong>shotgun</strong> <s
```

### techDesc:shotgun shell  (2 lines; C: none found)
```diff
@@ -36 +36 @@
-return `when <span class="color-paused">PAUSED</span> you can select<br>your <strong>shotgun</strong> ${powerUps.orb.tech()} type${menu}`;
+return `when <span class="color-paused" data-help="pause">PAUSED</span> you can select<br>your <strong>shotgun</strong> ${powerUps.orb.tech()} type${menu}`;
```

### tech:rifling  (2 lines; C: techList "rifling")
```diff
@@ -19,2 +18,0 @@
-if (this.count) {
-}
```

### techDesc:foam-shot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>shotgun</strong> sprays sticky <strong>foam</strong> bubbles",
+description: "<strong>shotgun</strong> sprays sticky <strong data-help='foam'>foam</strong> bubbles",
```

### techDesc:photonic crystal  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>shotgun</strong> uses <strong class='color-ammo'>ammo</strong> to grow a <strong>crystal</strong> that<br>emits a <strong class='color-la
+description: "<strong>shotgun</strong> uses <strong class='color-ammo'>ammo</strong> to grow a <strong>crystal</strong> that<br>emits a <strong class='color-la
```

### techDesc:ice-shot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>shotgun</strong> condenses <strong class='color-s'>ice IX</strong> crystals<br>that <strong class='color-s'>freeze</strong> mobs",
+description: "<strong>shotgun</strong> condenses <strong class='color-s' data-help='slow'>ice IX</strong> crystals<br>that <strong class='color-s' data-help='s
```

### tech:freezer burn  (2 lines; C: techList "freezer burn")
```diff
@@ -8 +8 @@
-return tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling >
+return tech.isIceCrystals || tech.isSporeFreeze || tech.isPlasmaFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNee
```

### techDesc:freezer burn  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "mobs <strong class='color-s'>frozen</strong> with durability < <strong>33%</strong> <strong>die</strong>",
+description: "mobs <strong class='color-s' data-help='slow'>frozen</strong> with durability < <strong>33%</strong> <strong>die</strong>",
```

### tech:flash freeze  (2 lines; C: techList "flash freeze")
```diff
@@ -8 +8 @@
-return tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling &
+return tech.isIceCrystals || tech.isSporeFreeze || tech.isPlasmaFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNee
```

### techDesc:flash freeze  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "mobs <strong class='color-s'>frozen</strong> with durability > <strong>66%</strong> <br>have their durability reduced to <strong>66%</strong>",
+description: "mobs <strong class='color-s' data-help='slow'>frozen</strong> with durability > <strong>66%</strong> <br>have their durability reduced to <strong
```

### techDesc:crystallizer  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after <strong class='color-s'>frozen</strong> mobs <strong>die</strong> they<br>shatter into <strong class='color-s'>ice IX</strong> crystals",
+description: "after <strong class='color-s' data-help='slow'>frozen</strong> mobs <strong>die</strong> they<br>shatter into <strong class='color-s' data-help='
```

### techDesc:thermoelectric effect  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after <strong>killing</strong> mobs with <strong class='color-s'>ice IX</strong><br><strong>+100</strong> <strong class='color-f'>energy</strong>
+description: "after <strong>killing</strong> mobs with <strong class='color-s' data-help='slow'>ice IX</strong><br><strong>+100</strong> <strong class='energy'
```

### tech:superfluidity  (2 lines; C: techList "superfluidity")
```diff
@@ -8 +8 @@
-return tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isNeedleIce || (m.coupling && (m.fieldMode ===
+return tech.isIceCrystals || tech.isSporeFreeze || tech.isPlasmaFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isNeedleIce || (m.coupl
```

### techDesc:superfluidity  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-s'>freeze</strong> effects are applied<br>to a small <strong>area</strong> around the target",
+description: "<strong class='color-s' data-help='slow'>freeze</strong> effects are applied<br>to a small <strong>area</strong> around the target",
```

### tech:triple point  (2 lines; C: techList "triple point")
```diff
@@ -8 +8 @@
-return (tech.isIceCrystals || tech.isSporeFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNeedleIce || (m.coupling 
+return (tech.isIceCrystals || tech.isSporeFreeze || tech.isPlasmaFreeze || (m.fieldMode === 4 && simulation.molecularMode === 2) || tech.isIceShot || tech.isNe
```

### techDesc:triple point  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>+6</strong> second <strong class='color-s'>freeze</strong> duration`
+return `<strong>+6</strong> second <strong class='color-s' data-help='slow'>freeze</strong> duration`
```

### techDesc:incendiary ammunition  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>shotgun</strong>, <strong>rivets</strong>, <strong>super balls</strong>, and <strong>drones</strong><br>are loaded with <strong class='co
+description: `<strong>nail gun</strong>, <strong>shotgun</strong>, <strong>needles</strong>, <strong>super balls</strong>, <strong>drones</strong><br>are loade
```

### tech:rebound  (2 lines; C: techList "rebound")
```diff
@@ -10 +10 @@
-requires: "super balls, not incendiary",
+requires: "super balls, not incendiary, polyurethane foam",
```

### techDesc:rebound  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `after they collide with a mob, <strong>super balls</strong><br>gain <strong class="color-speed">speed</strong>, <strong>duration</strong>, and <s
+description: `after they collide with a mob, <strong>super balls</strong><br>gain <strong class="color-speed" data-help="movement">speed</strong>, <strong>dura
```

### techDesc:slime  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>2x</strong> <strong>super ball</strong> <strong class='color-d'>damage</strong>, but<br>remove <strong>super balls</strong> after you col
+description: `<strong>2x</strong> <strong>super ball</strong> <strong class='color-d' data-help='damage'>damage</strong>, but<br>remove <strong>super balls</st
```

### tech:polyurethane foam  (2 lines; C: techList "polyurethane foam")
```diff
@@ -10 +10 @@
-requires: "super balls, harpoon, not fragmentation",
+requires: "super balls, harpoon, not fragmentation, rebound",
```

### techDesc:polyurethane foam  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>super balls</strong> and ${b.guns[9].harpoonName()} colliding with mobs<br>catalyzes a reaction that yields <strong>foam</strong> bubbles`
+return `<strong>super balls</strong> and ${b.guns[9].harpoonName()} colliding with mobs<br>catalyzes a reaction that yields <strong data-help='foam'>foam</stro
```

### tech:autocannon  (2 lines; C: techList "autocannon")
```diff
@@ -11,0 +12 @@
+let i, len
@@ -17,0 +19 @@
+let i, len
```

### techDesc:phase velocity  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "wave particles <strong>propagate</strong> faster as <strong>solids</strong><br><strong>1.5x</strong> wave <strong class='color-d'>damage</strong>
+description: `waves <strong>propagate</strong> faster in <strong>solids</strong><br><strong>1.5x</strong> wave <strong class='color-d' data-help='damage'>damag
```

### techDesc:propagation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>0.75x</strong> wave propagation <strong class="color-speed">speed</strong><br><strong>1.4x</strong> wave <strong class='color-d'>damage</
+description: `<strong>0.85x</strong> wave propagation <strong class="color-speed" data-help="movement">speed</strong><br><strong>1.5x</strong> wave <strong cla
```

### techDesc:bound state  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "wave packets <strong>reflect</strong> backwards <strong>2</strong> times<br><strong>0.7x</strong> wave <strong>range</strong>",
+description: "wave packets <strong>reflect</strong> backwards <strong>+1</strong> time<br><strong>0.7x</strong> wave <strong>range</strong>",
```

### techDesc:isotropic  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>waves</strong> expand in <strong>all</strong> directions<br><strong>0.6x</strong> <strong>range</strong> and <strong>1.5x</strong> <stron
+description: "<strong>waves</strong> expand in a <strong>360°</strong> arc at a constant <strong>speed</strong><br><strong>0.8x</strong> <strong>range</strong>
```

### techDesc:mechanical resonance  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after a <strong class='color-block'>block</strong> is vibrated by a <strong>phonon</strong><br>it's <strong>flung</strong> at nearby mobs",
+description: "after a <strong class='block' data-help='block'>block</strong> is vibrated by a <strong>longitudinal</strong> wave<br>it's <strong>flung</strong>
```

### techDesc:sympathetic resonance  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after a mob gets vibrated by a <strong>phonon</strong><br>a new <strong>resonance wave</strong> expands",
+description: "after a <strong>mob</strong> gets vibrated by a <strong>wave</strong><br>they emit a <strong>longitudinal wave</strong>",
```

### techDesc:missile-bot  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `construct a <strong class='color-bot'>bot</strong> that fires <strong>missiles</strong>`,
+description: `construct a <strong class='color-bot' data-help='bot'>bot</strong> that fires <strong>missiles</strong>`,
```

### techDesc:UAV  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `trade your <strong>missile</strong> ${powerUps.orb.gun()}<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.resear
+description: `trade your <strong>missile</strong> ${powerUps.orb.gun()}<span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${pow
```

### techDesc:UAV swarm  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `convert your <strong class='color-bot'>bots</strong> into <strong class='color-bot'>missile bots</strong><br><span style ="float: right;"><span c
+description: `convert your <strong class='color-bot' data-help='bot'>bots</strong> into <strong class='color-bot' data-help='bot'>missile bots</strong><br><spa
```

### tech:liquid-propellant  (2 lines; C: techList "liquid-propellant")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("missiles") || (m.fieldMode === 4 && simulation.molecularMode === 1) || tech.missileBotCount) && !tech.isMissileBig
+return tech.hasMissileSourceCheck() && !tech.isMissileBig
```

### techDesc:liquid-propellant  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<span style = 'font-size: 88%'>after <strong>1</strong> second, <strong>missiles</strong> rapidly accelerate<br><strong>missiles</strong> <strong
+description: "<span style = 'font-size: 88%'>after <strong>1</strong> second, <strong>missiles</strong> rapidly accelerate<br><strong>missiles</strong> <strong
```

### tech:hypergolic propellant  (2 lines; C: techList "hypergolic propellant")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("missiles") || (m.fieldMode === 4 && simulation.molecularMode === 1) || tech.missileBotCount) && tech.isMissileFast
+return tech.hasMissileSourceCheck() && tech.isMissileFast
```

### techDesc:hypergolic propellant  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `the 2nd <strong class='color-e'>explosion</strong> from <strong>liquid-propellant</strong><br>increases from <strong style="text-decoration: line
+description: `the 2nd <strong class='explode' data-help='explode'>explosion</strong> from <strong>liquid-propellant</strong><br>increases from <strong style="t
```

### tech:cruise missile  (2 lines; C: techList "cruise missile")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("missiles") || (m.fieldMode === 4 && simulation.molecularMode === 1) || tech.missileBotCount) && !tech.isMissileFast
+return tech.hasMissileSourceCheck() && !tech.isMissileFast
```

### techDesc:cruise missile  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.75x</strong> <strong>missile</strong> <strong class='color-e'>explosive</strong> <strong class='color-d'>damage</strong>, radius<br><st
+description: "<strong>1.5x</strong> <strong>missile</strong> <strong class='explode' data-help='explode'>explosive</strong> <strong class='color-d' data-help='
```

### tech:ICBM  (2 lines; C: techList "ICBM")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("missiles") || (m.fieldMode === 4 && simulation.molecularMode === 1)) && tech.isMissileBig
+return tech.hasMissileSourceCheck() && tech.isMissileBig
```

### techDesc:ICBM  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.75x</strong> <strong>missile</strong> <strong class='color-e'>explosive</strong> <strong class='color-d'>damage</strong>, radius<br><st
+description: "<strong>1.5x</strong> <strong>missile</strong> <strong class='explode' data-help='explode'>explosive</strong> <strong class='color-d' data-help='
```

### tech:AIM-9 Sidewinder  (2 lines; C: techList "AIM-9 Sidewinder")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("missiles") || (m.fieldMode === 4 && simulation.molecularMode === 1))
+return tech.hasMissileSourceCheck()
```

### tech:launch system  (2 lines; C: techList "launch system")
```diff
@@ -12,0 +13 @@
+let i, len
@@ -23,0 +25 @@
+let i, len
```

### techDesc:launch system  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>5x</strong> <strong>missile</strong> <em>fire rate</em><br><strong>1.3x</strong> missile <strong class='color-ammo'>ammo</strong> per ${p
+description: `<strong>5x</strong> <strong>missile</strong> <span class='color-fire-rate' data-help='fire-rate'>fire rate</span><br><strong>1.3x</strong> missil
```

### tech:missile guidance  (2 lines; C: techList "missile guidance")
```diff
@@ -12,0 +13 @@
+let i, len
@@ -23,0 +25 @@
+let i, len
```

### tech:iridium-192  (2 lines; C: techList "iridium-192")
```diff
@@ -8 +8 @@
-return !tech.isImmuneExplosion && tech.explosiveRadius === 1 && !tech.isSmallExplosion && !tech.isBlockExplode && !tech.fragments && (tech.haveGunCheck("missil
+return !tech.isImmuneExplosion && tech.explosiveRadius === 1 && !tech.isSmallExplosion && !tech.isBlockExplode && !tech.fragments && tech.hasExplosiveDamageChe
```

### techDesc:iridium-192  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-e'>explosions</strong> release <strong class='color-p'>gamma radiation</strong><br><strong>2x</strong> <strong class='color-
+description: "<strong class='explode' data-help='explode'>explosions</strong> release <strong class='color-p' data-help='radioactive'>gamma radiation</strong><
```

### tech:fragmentation  (2 lines; C: techList "fragmentation")
```diff
@@ -8 +8 @@
-return !tech.isExplodeRadio && ((tech.haveGunCheck("harpoon") && !tech.isFoamBall) || (tech.haveGunCheck("grenades") && !tech.isNeutronBomb) || tech.haveGunChe
+return !tech.isExplodeRadio && ((tech.haveGunCheck("harpoon") && !tech.isFoamBall) || (tech.haveGunCheck("grenades") && !tech.isNeutronBomb) || tech.hasMissile
```

### techDesc:fragmentation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "some <strong class='color-e'>detonations</strong> and collisions eject <strong>nails</strong><br><em style = 'font-size: 90%'>blocks, grenades, m
+description: "some <strong class='explode' data-help='explode'>detonations</strong> and collisions eject <strong>nails</strong><br><em style = 'font-size: 90%'
```

### techDesc:ammonium nitrate  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.25x</strong> <strong class='color-e'>explosive</strong> <strong class='color-d'>damage</strong>, radius",
+description: "<strong>1.25x</strong> <strong class='explode' data-help='explode'>explosive</strong> <strong class='color-d' data-help='damage'>damage</strong>,
```

### techDesc:nitroglycerin  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.7x</strong> <strong class='color-e'>explosive</strong> <strong class='color-d'>damage</strong><br><strong>0.7x</strong> smaller <strong
+description: "<strong>1.7x</strong> <strong class='explode' data-help='explode'>explosive</strong> <strong class='color-d' data-help='damage'>damage</strong><b
```

### techDesc:acetone peroxide  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.7x</strong> <strong class='color-e'>explosive</strong> <strong>radius</strong><br><strong>1.4x</strong> <strong class='color-e'>explosi
+description: "<strong>1.7x</strong> <strong class='explode' data-help='explode'>explosive</strong> <strong>radius</strong><br><strong>1.4x</strong> <strong cla
```

### techDesc:shock wave  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>mines</strong>, <strong class='color-p' style='letter-spacing: 2px;'>sporangium</strong> <strong>stun</strong> for <strong>3-5</strong> s
+description: "<strong>mines</strong>, <strong class='spore' data-help='spore' style='letter-spacing: 2px;'>sporangium</strong> <strong>stun</strong> for <stron
```

### tech:shaped charge  (2 lines; C: techList "shaped charge")
```diff
@@ -8 +8 @@
-return !tech.isImmuneExplosion && (build.isExperimentSelection || powerUps.research.count > 1) && (tech.haveGunCheck("missiles") || (m.fieldMode === 4 && simul
+return !tech.isImmuneExplosion && (build.isExperimentSelection || powerUps.research.count > 1) && (tech.hasMissileSourceCheck() || tech.isIncendiary || tech.is
```

### techDesc:shaped charge  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `prevent <strong class='color-h'>health</strong> loss by<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research
+description: `prevent <strong class='color-h' data-help='health'>health</strong> loss by<span style ="float: right;"><span class="expend" data-help="expend">ex
```

### techDesc:MIRV  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "fire <strong>+1</strong> <strong>missile</strong> or <strong>grenade</strong> per shot<br><strong>0.88x</strong> <strong class='color-e'>explosio
+description: "fire <strong>+1</strong> <strong>missile</strong> or <strong>grenade</strong> per shot<br><strong>0.93x</strong> <strong class='explode' data-hel
```

### techDesc:rocket-propelled grenade  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grenades</strong> <strong class='color-e'>explode</strong> on map <strong>collisions</strong><br><strong class='color-e'>explosions</stro
+description: "<strong>grenades</strong> <strong class='explode' data-help='explode'>explode</strong> on map <strong>collisions</strong><br><strong class='explo
```

### techDesc:vacuum bomb  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grenades</strong> fire slower, <strong class='color-e'>explode</strong> bigger,<br>and <strong>suck</strong> everything towards them",
+description: "<strong>grenades</strong> <strong class='explode' data-help='explode'>explode</strong> bigger<br>and <strong>suck</strong> everything towards the
```

### tech:precision bombing  (2 lines; C: techList "precision bombing")
```diff
@@ -12,0 +13 @@
+let i, len
@@ -23,0 +25 @@
+let i, len
```

### techDesc:chain reaction  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.3x</strong> <strong>grenade</strong> radius and <strong class='color-d'>damage</strong><br><strong class='color-block'>blocks</strong> 
+description: "<strong>1.3x</strong> <strong>grenade</strong> radius and <strong class='color-d' data-help='damage'>damage</strong><br><strong class='block' dat
```

### techDesc:flame test  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grenades</strong> detonate in a random <strong>cluster</strong> of<br><strong>sixteen</strong> 0.7x <strong class='color-e'>explosions</s
+description: "<strong>grenades</strong> detonate in a random <strong>cluster</strong> of<br><strong>sixteen</strong> 0.7x <strong class='explode' data-help='ex
```

### techDesc:pyrotechnics  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grenades</strong> detonate in a <strong>ring</strong> of<br><strong>nine</strong> 0.65x <strong class='color-e'>explosions</strong>",
+description: "<strong>grenades</strong> detonate in a <strong>ring</strong> of<br><strong>nine</strong> 0.65x <strong class='explode' data-help='explode'>explo
```

### techDesc:fireworks  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grenades</strong> detonate as <strong>flower petal</strong> of<br><strong class='color-e'>explosions</strong> (<strong>one</strong> 1x, <
+description: "<strong>grenades</strong> detonate as <strong>flower petal</strong> of<br><strong class='explode' data-help='explode'>explosions</strong> (<stron
```

### techDesc:neutron bomb  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grenades</strong> are <strong class='color-p'>irradiated</strong> with <strong class='color-p'>Cf-252</strong><br>does <strong class='col
+description: "<strong>grenades</strong> are <strong class='color-p' data-help='radioactive'>irradiated</strong> with <strong class='color-p' data-help='radioac
```

### techDesc:vacuum permittivity  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.2x</strong> <strong class='color-p'>radioactive</strong> range<br>objects in range of the bomb are <strong>slowed</strong>",
+description: "<strong>1.3x</strong> <strong class='color-p' data-help='radioactive'>radioactive</strong> range<br>objects in range of the bomb are <strong>slow
```

### techDesc:radioactive contamination  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after a mob or shield <strong>dies</strong>,<br>leftover <strong class='color-p'>radiation</strong> <strong>spreads</strong> to a nearby mob",
+description: "after a mob or shield <strong>dies</strong>,<br>leftover <strong class='color-p' data-help='radioactive'>radiation</strong> <strong>spreads</stro
```

### tech:nuclear transmutation  (2 lines; C: techList "nuclear transmutation")
```diff
@@ -8 +8 @@
-return tech.isIrradiated || tech.isWormholeDamage || tech.isNeutronBomb || tech.isExplodeRadio || tech.isBlockRadiation || tech.isDroneRadioactive
+return tech.isIrradiated || tech.isWormholeDamage || tech.isNeutronBomb || tech.isExplodeRadio || tech.isBlockRadiation || tech.isDroneRadioactive || tech.isWo
```

### techDesc:nuclear transmutation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.5x</strong> <strong class='color-p'>radiation</strong> <strong class='color-d'>damage</strong><em style ="font-size:88%;float: right;">
+description: `<strong>1.5x</strong> <strong class='color-p' data-help='radioactive'>radiation</strong> <strong class='color-d' data-help='damage'>damage</stron
```

### techDesc:water shielding  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "you take <strong>0.2x</strong> <strong class='color-p'>radioactive</strong> damage <br><em>from neutron bomb, drones, explosions, slime</em>",
+description: "you take <strong>0.2x</strong> <strong class='color-p' data-help='radioactive'>radioactive</strong> damage <br><em>from neutron bomb, drones, exp
```

### techDesc:ricochet  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after <strong>nails</strong> or <strong>super balls</strong> hit mobs they<br><strong>rebound</strong> towards a mob with <strong>2x</strong> <st
+description: "after <strong>nails</strong> or <strong>super balls</strong> hit mobs they<br><strong>rebound</strong> towards a mob with <strong>2x</strong> <st
```

### tech:booby trap  (2 lines; C: techList "booby trap")
```diff
@@ -14 +14 @@
-this.refundAmount += tech.addJunkTechToPool(0.15)
+this.refundAmount += tech.addJunkTechToPool(0.3)
```

### techDesc:booby trap  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>50%</strong> chance to drop a <strong>mine</strong> from <strong>power ups</strong><br><strong>+15%</strong> chance to get <strong class=
+description: "<strong>50%</strong> chance to drop a <strong>mine</strong> from <strong>power ups</strong><br><strong>+30%</strong> chance to get <strong class=
```

### techDesc:elephants toothpaste  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "instead of nails <strong>mines</strong> catalyze a reaction<br>that yields <strong>foam</strong> bubbles",
+description: "instead of nails <strong>mines</strong> catalyze a reaction<br>that yields <strong data-help='foam'>foam</strong> bubbles",
```

### tech:blast ball  (2 lines; C: techList "blast ball")
```diff
@@ -10 +10 @@
-requires: "mines, not elephants toothpaste, ricochet, irradiated nails, supercritical fission",
+requires: "mines, not elephants toothpaste, irradiated nails, supercritical fission",
```

### techDesc:laser-mines  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>mines</strong> laid while you are <strong>crouched</strong><br>use <strong class='color-f'>energy</strong> to emit <strong>3</strong> una
+description: "<strong>mines</strong> laid while you are <strong>crouched</strong><br>use <strong class='energy' data-help='energy'>energy</strong> to emit <str
```

### tech:sentry  (2 lines; C: techList "sentry")
```diff
@@ -10 +10 @@
-requires: "mines, not elephants toothpaste",
+requires: "mines",
```

### tech:extended magazine  (2 lines; C: techList "extended magazine")
```diff
@@ -12 +12 @@
-tech.sentryAmmo += 22;
+tech.sentryAmmo += 44;
```

### techDesc:mycelial fragmentation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "during their <strong>growth</strong> phase<br><strong>1.7x</strong> <strong class='color-p' style='letter-spacing: 2px;'>sporangium</strong> disc
+description: "during their <strong>growth</strong> phase<br><strong>1.7x</strong> <strong class='spore' data-help='spore' style='letter-spacing: 2px;'>sporangi
```

### techDesc:cordyceps  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span style ="font-size:90%;"><strong class='color-p' style='letter-spacing: 2px;'>sporangium</strong> <strong>infect</strong> mobs they attach t
+description: `<span style ="font-size:90%;"><strong class='spore' data-help='spore' style='letter-spacing: 2px;'>sporangium</strong> <strong>infect</strong> mo
```

### techDesc:colony  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.6x</strong> <strong class='color-p' style='letter-spacing: 2px;'>sporangium</strong> discharge<br><strong>33%</strong> chance to discha
+description: "<strong>1.6x</strong> <strong class='spore' data-help='spore' style='letter-spacing: 2px;'>sporangium</strong> discharge<br><strong>33%</strong> 
```

### tech:cryodesiccation  (2 lines; C: techList "cryodesiccation")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("spores") || tech.sporesOnDeath > 0 || (m.fieldMode === 4 && simulation.molecularMode === 0) || tech.isSporeWorm || tech.isSporeFlea
+return tech.haveGunCheck("spores") || (m.fieldMode === 4 && simulation.molecularMode === 0) || tech.isSporeWorm || tech.isSporeFlea
```

### techDesc:cryodesiccation  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.25x</strong> <strong class='color-p' style='letter-spacing: 2px;'>sporangium</strong> discharge<br> ${b.guns[6].nameString('s')} <strong clas
+return `<strong>1.25x</strong> <strong class='spore' data-help='spore' style='letter-spacing: 2px;'>sporangium</strong> discharge<br> ${b.guns[6].nameString('s
```

### tech:flagella  (2 lines; C: techList "flagella")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("spores") || tech.sporesOnDeath > 0 || (m.fieldMode === 4 && simulation.molecularMode === 0) || tech.isSporeWorm || tech.isSporeFlea
+return tech.haveGunCheck("spores") || (m.fieldMode === 4 && simulation.molecularMode === 0) || tech.isSporeWorm || tech.isSporeFlea
```

### tech:mutualism  (2 lines; C: techList "mutualism")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("spores") || tech.sporesOnDeath > 0 || (m.fieldMode === 4 && simulation.molecularMode === 0)) || tech.isSporeWorm || tech.isSporeFlea
+return (tech.haveGunCheck("spores") || (m.fieldMode === 4 && simulation.molecularMode === 0)) || tech.isSporeWorm || tech.isSporeFlea
```

### techDesc:necrophage  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if <strong>foam</strong>, <strong class='color-p' style='letter-spacing: -0.8px;'>fleas</strong>, or <strong class='color-p' style='letter-spacin
+description: "if <strong data-help='foam'>foam</strong>, <strong class='spore' data-help='spore' style='letter-spacing: -0.8px;'>fleas</strong>, or <strong cla
```

### techDesc:siphonaptera  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-p' style='letter-spacing: 2px;'>spores</strong> metamorphose into <strong class='color-p' style='letter-spacing: -0.8px;'>fl
+description: "<strong class='spore' data-help='spore' style='letter-spacing: 2px;'>spores</strong> metamorphose into <strong class='spore' data-help='spore' st
```

### techDesc:nematodes  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-p' style='letter-spacing: 2px;'>spores</strong> metamorphose into <strong class='color-p' style='letter-spacing: -0.8px;'>wo
+description: "<strong class='spore' data-help='spore' style='letter-spacing: 2px;'>spores</strong> metamorphose into <strong class='spore' data-help='spore' st
```

### techDesc:K-selection  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.37x</strong> <strong class='color-p' style='letter-spacing: -0.8px;'>worm</strong> and <strong class='color-p' style='letter-spacing: -
+description: "<strong>1.3x</strong> <strong class='spore' data-help='spore' style='letter-spacing: -0.8px;'>worm</strong> and <strong class='spore' data-help='
```

### techDesc:exponential growth  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `every second <strong>drones</strong> gain<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(this.cost)}</span><
+return `every second <strong>drones</strong> gain<span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${powerUps.orb.research(thi
```

### tech:fault tolerance  (2 lines; C: techList "fault tolerance")
```diff
@@ -11 +11 @@
-requires: "drones, not exponential growth, drone repair, anti-shear topology, autonomous navigation, ",
+requires: "drones, not exponential growth, von Neumann probe, anti-shear topology, path integration",
```

### techDesc:fault tolerance  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `trade your <strong>drone</strong> ${powerUps.orb.gun()}<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research
+description: `trade your <strong>drone</strong> ${powerUps.orb.gun()}<span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${power
```

### techDesc:ablative drones  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after losing ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong>" : "<strong class='color-h'>health</strong>"} there is a chance<br>to use
+return `after losing ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong>" : "<strong class='color-h' data-help='health'>health</
```

### techDesc:standardization  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>2x</strong> <strong>drones</strong><em style ="float: right;">(from ${powerUps.orb.ammo()} or <strong class='color-print'>printed</strong
+description: `<strong>2x</strong> <strong>drones</strong><em style ="float: right;">(from ${powerUps.orb.ammo()} or <strong class='color-print'>printed</strong
```

### techDesc:von Neumann probe  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after a <strong>drone</strong> expires it will use <strong>-4</strong> <strong class='color-f'>energy</strong><br>and a nearby <strong class='col
+description: "after a <strong>drone</strong> expires it will use <strong>-4</strong> <strong class='energy' data-help='energy'>energy</strong><br>and a nearby 
```

### techDesc:brushless motor  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>drones</strong> rapidly <strong>rush</strong> towards their target<br><strong>1.33x</strong> <strong>drone</strong> collision <strong cla
+description: "<strong>drones</strong> rapidly <strong>rush</strong> towards their target<br><strong>1.33x</strong> <strong>drone</strong> collision <strong cla
```

### techDesc:axial flux motor  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.66x</strong> <strong>drones</strong> <strong>rush</strong> frequency<br><strong>1.44x</strong> <strong>drone</strong> collision <strong
+description: "<strong>1.5x</strong> <strong>drones</strong> <strong>rush</strong> frequency<br><strong>1.44x</strong> <strong>drone</strong> collision <strong 
```

### techDesc:irradiated drones  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>drones</strong> do <strong class='color-p'>area</strong> <strong class='color-d'>damage</strong> to mobs and you<br><strong>0.25x</strong
+description: `<strong>drones</strong> do <strong class='color-p' data-help='radioactive'>area</strong> <strong class='color-d' data-help='damage'>damage</stron
```

### techDesc:beta radiation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>0.5x</strong> <strong>drone</strong> duration<br><strong>2x</strong> <strong>drone</strong> <strong class='color-p'>radiation</strong> <s
+description: "<strong>0.5x</strong> <strong>drone</strong> duration<br><strong>2x</strong> <strong>drone</strong> <strong class='color-p' data-help='radioactiv
```

### techDesc:orthocyclic winding  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.66x</strong> <strong>drone</strong> acceleration<br><strong>1.33x</strong> <strong class='color-p'>radiation</strong> <strong class='co
+description: "<strong>2.5x</strong> <strong>drone</strong> acceleration<br><strong>1.33x</strong> <strong class='color-p' data-help='radioactive'>radiation</st
```

### techDesc:electrostatic induction  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>foam</strong> bubbles are electrically charged<br>causing <strong>attraction</strong> to nearby mobs",
+description: "<strong data-help='foam'>foam</strong> bubbles are electrically charged<br>causing <strong>attraction</strong> to nearby mobs",
```

### tech:uncertainty principle  (2 lines; C: techList "uncertainty principle")
```diff
@@ -8 +8 @@
-return (tech.haveGunCheck("foam") || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine) || (tech.haveGunCheck("wave") && !tech.is3
+return tech.hasFoamSourceCheck() || (tech.haveGunCheck("wave") && !tech.is360Longitudinal) || (tech.haveGunCheck("super balls") && !tech.isSlime) || tech.isSou
```

### techDesc:uncertainty principle  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>foam</strong>, <strong>wave</strong>, <strong>super ball</strong> positions are erratic<br><strong>1.5x</strong> <strong>foam</strong>, <
+description: "<strong data-help='foam'>foam</strong>, <strong>wave</strong>, <strong>super ball</strong> positions are erratic<br><strong>1.5x</strong> <strong
```

### techDesc:surfactant  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `trade your <strong>foam</strong> ${powerUps.orb.gun()}<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(
+description: `trade your <strong data-help='foam'>foam</strong> ${powerUps.orb.gun()}<span style ="float: right;"><span class="expend" data-help="expend">expen
```

### techDesc:surface tension  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.4x</strong> <strong>foam</strong> <strong class='color-d'>damage</strong>",
+description: "<strong data-help='foam'>foam</strong> forms <strong>bubbles</strong> that <strong>merge</strong> on mobs<br>and catch more <strong data-help='fo
```

### tech:aerogel  (2 lines; C: techList "aerogel")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("foam") || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine
+return tech.hasFoamSourceCheck()
```

### techDesc:aerogel  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>foam</strong> bubbles <strong>float</strong> with <strong>0.5x</strong> <strong>foam</strong> duration<br><strong>2.8x</strong> <strong>f
+description: "<strong data-help='foam'>foam</strong> bubbles <strong>float</strong> with <strong>0.5x</strong> <strong data-help='foam'>foam</strong> duration<
```

### techDesc:nanoparticles  (2 lines; C: none found)
```diff
@@ -18 +18 @@
-return `when <span class="color-paused">PAUSED</span> you can select a <strong>foam</strong> <strong>effect</strong><br>${menu}`;
+return `when <span class="color-paused" data-help="pause">PAUSED</span> you can select a <strong data-help='foam'>foam</strong> <strong>effect</strong><br>${me
```

### tech:cavitation  (2 lines; C: techList "cavitation")
```diff
@@ -8 +8 @@
-return tech.haveGunCheck("foam") || tech.isFoamBotUpgrade || tech.isFoamShot || tech.isFoamBall || tech.isFoamMine
+return tech.hasFoamSourceCheck()
```

### techDesc:cavitation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>25%</strong> chance to discharge a huge <strong>foam</strong> bubble<br><strong>2x</strong> <strong>foam</strong> gun <strong>recoil</str
+description: "<strong>25%</strong> chance to discharge a huge <strong data-help='foam'>foam</strong> bubble<br><strong>2x</strong> <strong data-help='foam'>foa
```

### techDesc:foam fractionation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "if you have below <strong>300</strong> <strong class='color-ammo'>ammo</strong><br><strong>2x</strong> <strong>foam</strong> bubble <strong>size<
+description: "if you have below <strong>300</strong> <strong class='color-ammo'>ammo</strong><br><strong>2x</strong> <strong data-help='foam'>foam</strong> bub
```

### tech:ideal gas law  (2 lines; C: techList "ideal gas law")
```diff
@@ -17 +17 @@
-b.guns[8].ammoPack /= 8
+b.guns[8].ammoPack /= 6
```

### techDesc:ideal gas law  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>6x</strong> <strong>foam</strong> <strong class='color-ammo'>ammo</strong> per ${powerUps.orb.ammo(1)}`,
+description: `<strong>6x</strong> <strong data-help='foam'>foam</strong> <strong class='color-ammo'>ammo</strong> per ${powerUps.orb.ammo(1)}`,
```

### techDesc:pressure vessel  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "build up <strong>charge</strong> while firing <strong>foam</strong><br>after firing <strong>discharge</strong> <strong>foam</strong> bubbles",
+description: "build up <strong>charge</strong> while firing <strong data-help='foam'>foam</strong><br>after firing <strong>discharge</strong> <strong data-help
```

### techDesc:capacitor bank  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>charge</strong> effects build up almost <strong>instantly</strong><br><em style='font-size:85%;'><strong class='color-block'>blocks</strong>, $
+return `<strong>charge</strong> effects build up almost <strong>instantly</strong><br><em style='font-size:85%;'><strong class='block' data-help='block'>blocks
```

### tech:Bitter electromagnet  (2 lines; C: techList "Bitter electromagnet")
```diff
@@ -17 +17 @@
-tech.harpoonDensity = tech.isRailGun ? 0.007 : 0.004
+tech.harpoonDensity = b.guns[9].mode === "railgun" ? 0.007 : 0.004
```

### techDesc:alternator  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>0.05x</strong> ${b.guns[9].harpoonName()} <strong class='color-f'>energy</strong> cost`
+return `your ${b.guns[9].harpoonName()} <strong>swings</strong> in an <strong>arc</strong><br><strong>0.05x</strong> ${b.guns[9].harpoonName()} <strong class='
```

### tech:rebar  (2 lines; C: techList "rebar")
```diff
@@ -12,0 +13 @@
+let i, len
@@ -23,0 +25 @@
+let i, len
```

### techDesc:rebar  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `use ${this.removeAmmo} <strong class='color-ammo'>ammo</strong> to forge <strong>harpoon</strong> into <strong>rebar</strong><br><strong>2x</strong> <s
+return `use ${this.removeAmmo} <strong class='color-ammo'>ammo</strong> to forge <strong>harpoon</strong> into <strong>rebar</strong><br><strong>2x</strong> <s
```

### tech:maul  (2 lines; C: techList "maul")
```diff
@@ -12,0 +13 @@
+let i, len
@@ -23,0 +25 @@
+let i, len
```

### techDesc:maul  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `use ${this.removeAmmo} <strong class='color-ammo'>ammo</strong> to forge <strong>rebar</strong> into a <strong>maul</strong><br><strong>2x</strong> <st
+return `use ${this.removeAmmo} <strong class='color-ammo'>ammo</strong> to forge <strong>rebar</strong> into a <strong>maul</strong><br><strong>2x</strong> <st
```

### techDesc:wear  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2x</strong> ${b.guns[9].harpoonName()} <em>fire rate</em><br><strong>10%</strong> chance to <strong>break</strong> on mobs, <strong>-1</strong>
+return `<strong>2x</strong> ${b.guns[9].harpoonName()} <span class='color-fire-rate' data-help='fire-rate'>fire rate</span><br><strong>10%</strong> chance to <
```

### techDesc:UHMWPE  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>${(1 + b.guns[9].ammo * 0.0125).toFixed(2)}x</strong> ${b.guns[9].harpoonName()} rope length<br><em>(effect scales by 1/80 of <strong class='co
+return `<strong>${(1 + 0.013 * Math.min(110, b.guns[9].ammo)).toFixed(2)}x</strong> ${b.guns[9].harpoonName()} rope length<br><em>(effect scales with <strong c
```

### techDesc:induction furnace  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.8x</strong> ${b.guns[9].harpoonName()}/<strong>grapple</strong> <strong class='color-d'>damage</strong> for <strong>8</strong> seconds<br>aft
+return `<strong>1.8x</strong> ${b.guns[9].harpoonName()}/<strong>grapple</strong> <strong class='color-d' data-help='damage'>damage</strong> for <strong>8</str
```

### techDesc:brittle  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2.2x</strong> ${b.guns[9].harpoonName()}/<strong>grapple</strong> <strong class='color-d'>damage</strong><br>to mobs at maximum <strong>durabil
+return `<strong>2.2x</strong> ${b.guns[9].harpoonName()}/<strong>grapple</strong> <strong class='color-d' data-help='damage'>damage</strong><br>to mobs at max 
```

### techDesc:quasiparticles  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `convert current and future ${powerUps.orb.ammo(1)} into ${powerUps.orb.boost(1)}<br>that give <strong>${(1 + powerUps.boost.damage).toFixed(2)}x</stron
+return `convert current and future ${powerUps.orb.ammo(1)}<br>into one of [${powerUps.orb.coupling(1)} ${powerUps.orb.boost(1)} ${powerUps.orb.Casimir(1)} ${po
```

### techDesc:optical tweezers  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `collect <strong>power ups</strong> hit by your <strong class='color-laser'>laser</strong><br>and generate <strong>+80</strong> <strong class='color-f'>
+return `collect <strong>power ups</strong> hit by your <strong class='color-laser' data-help='laser'>laser</strong><br>and generate <strong>+80</strong> <stron
```

### tech:optical amplifier  (2 lines; C: techList "optical amplifier")
```diff
@@ -15 +15 @@
-const names = ["lens", "compound lens", "arc length", "infrared diode", "free-electron laser", "dye laser", "relativistic momentum", "specular reflection", "di
+const names = ["lens", "compound lens", "arc length", "acousto-optic modulator", "infrared diode", "free-electron laser", "dye laser", "relativistic momentum",
```

### techDesc:optical amplifier  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `gain <strong>3</strong> random <strong class='color-laser'>laser</strong> ${powerUps.orb.gunTech()}<br><strong class='color-laser'>laser</strong>
+description: `gain <strong>3</strong> random <strong class='color-laser' data-help='laser'>laser</strong> ${powerUps.orb.gunTech()}<br><strong class='color-las
```

### techDesc:relativistic momentum  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-laser'>lasers</strong> push mobs and <strong class='color-block'>blocks</strong>",
+description: "<strong class='color-laser' data-help='laser'>lasers</strong> push mobs and <strong class='block' data-help='block'>blocks</strong><br><strong>0.
```

### techDesc:lens  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>${(b.guns[11].lensDamageOn).toFixed(1)}x</strong> <strong class='color-laser'>laser</strong> <strong class='color-d'>damage</strong> if it pass
+return `<strong>${(b.guns[11].lensDamageOn).toFixed(1)}x</strong> <strong class='color-laser' data-help='laser'>laser</strong> <strong class='color-d' data-hel
```

### techDesc:compound lens  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.25x</strong> <strong class='color-laser'>laser</strong> lens <strong class='color-d'>damage</strong><br><strong>+45°</strong> lens arc <em st
+return `<strong>1.25x</strong> <strong class='color-laser' data-help='laser'>laser</strong> lens <strong class='color-d' data-help='damage'>damage</strong><br>
```

### techDesc:diffraction grating  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>+1</strong> diverging <strong class='color-laser'>laser</strong> beam`,
+description: `<strong>+1</strong> diverging <strong class='color-laser' data-help='laser'>laser</strong> beam`,
```

### techDesc:collimator  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>+1</strong> <strong class='color-laser'>laser</strong> beam<br>align diverging <strong class='color-laser'>laser</strong> beams to be <st
+description: `<strong>+1</strong> <strong class='color-laser' data-help='laser'>laser</strong> beam<br>align diverging <strong class='color-laser' data-help='l
```

### techDesc:output coupler  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>1.3x</strong> <strong class='color-laser'>laser</strong> beam <strong>width</strong><br><strong>1.3x</strong> <strong class='color-laser'
+description: "<strong>1.5x</strong> <strong class='color-laser' data-help='laser'>laser</strong> beam <strong>width</strong><br><strong>1.5x</strong> <strong c
```

### techDesc:delayed-choice  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "your <strong class='color-laser'>laser</strong> fires a <strong>0.4</strong> second <strong>delayed</strong> beam<br>that does <strong>0.7x</stro
+description: "your <strong class='color-laser' data-help='laser'>laser</strong> fires a <strong>0.4</strong> second <strong>delayed</strong> beam<br>that does 
```

### techDesc:infrared diode  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>0.4x</strong> <strong class='color-laser'>laser</strong> <strong class='color-f'>energy</strong> cost<br><em>infrared light is outside vi
+description: "<strong>0.4x</strong> <strong class='color-laser' data-help='laser'>laser</strong> <strong class='energy' data-help='energy'>energy</strong> cost
```

### techDesc:dye laser  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>0.75x</strong> <strong class='color-laser'>laser</strong> <strong class='color-f'>energy</strong> cost<br><strong>1.25x</strong> <strong 
+description: "<strong>0.75x</strong> <strong class='color-laser' data-help='laser'>laser</strong> <strong class='energy' data-help='energy'>energy</strong> cos
```

### techDesc:free-electron laser  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>3x</strong> <strong class='color-laser'>laser</strong> <strong class='color-f'>energy</strong> cost<br><strong>3x</strong> <strong class=
+description: "<strong>3x</strong> <strong class='color-laser' data-help='laser'>laser</strong> <strong class='energy' data-help='energy'>energy</strong> cost<b
```

### tech:spherical harmonics  (2 lines; C: techList "spherical harmonics")
```diff
@@ -17,0 +18 @@
+if (m.fieldMode === 1) {
@@ -20,0 +22 @@
+}
```

### techDesc:spherical harmonics  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>standing wave</strong> shield <strong>radius</strong> is stable<br><strong>1.5x</strong> deflection <strong class='color-f'>energy</stron
+description: "<strong>standing wave</strong> shield <strong>radius</strong> is stable<br><strong>2x</strong> deflection <strong class='energy' data-help='energ
```

### techDesc:superposition  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>0.1x</strong> <strong class='color-defense'>damage taken</strong><br>while you have above <strong>200</strong> <strong class='color-f'>energy</
+return `<strong>0.1x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong><br>while you have above <strong>200</strong> <strong clas
```

### techDesc:zero point energy  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>+166</strong> maximum <strong class='color-f'>energy</strong><span style ="float: right;"><span class="underline">expend</span> ${powerUp
+description: `<strong>+166</strong> max <strong class='energy' data-help='energy'>energy</strong><span style ="float: right;"><span class="expend" data-help="e
```

### techDesc:expansion  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "using standing wave <strong>expands</strong> its <strong>radius</strong><br><strong>+100</strong> maximum <strong class='color-f'>energy</strong>
+description: "using standing wave <strong>expands</strong> its <strong>radius</strong><br><strong>+100</strong> max <strong class='energy' data-help='energy'>e
```

### techDesc:electronegativity  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>1.2x</strong> <strong class='color-d'>damage</strong> per <strong>100</strong> <strong class='color-f'>energy</strong><br><em style ="float: ri
+return `<strong>1.2x</strong> <strong class='color-d' data-help='damage'>damage</strong> per <strong>100</strong> <strong class='energy' data-help='energy'>ene
```

### techDesc:bremsstrahlung  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>deflecting</strong> with your <strong class='color-f'>field</strong><br>does <strong class='color-d'>damage</strong> to mobs",
+description: "<strong>deflecting</strong> with your <strong>field</strong><br>does <strong class='color-d' data-help='damage'>damage</strong> to mobs",
```

### tech:cherenkov radiation  (2 lines; C: techList "cherenkov radiation")
```diff
@@ -8 +8 @@
-return (m.fieldMode === 1 || m.fieldMode === 2 || m.fieldMode === 8) && tech.deflectDmg
+return (m.fieldMode === 1 || m.fieldMode === 2) && tech.deflectDmg
```

### techDesc:cherenkov radiation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "bremsstrahlung's effects are <strong class='color-p'>radioactive</strong><br><strong>3.5x</strong> <strong class='color-d'>damage</strong> over <
+description: "bremsstrahlung's effects are <strong class='color-p' data-help='radioactive'>radioactive</strong><br><strong>2.5x</strong> <strong class='color-d
```

### techDesc:paramagnetism  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `activate <strong>perfect diamagnetism</strong><br>and hold <strong>down</strong> to attract distant <strong class='color-block'>blocks</strong>`,
+description: `activate <strong>perfect diamagnetism</strong> and<br>hold <strong>down</strong> to attract distant <strong class='block' data-help='block'>block
```

### techDesc:Hall effect  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>12x</strong> passive <strong class='color-f'>energy</strong> generation while<br><strong>falling</strong> and <strong>perfect diamagnetis
+description: "<strong>12x</strong> passive <strong class='energy' data-help='energy'>energy</strong> generation while<br><strong>falling</strong> and <strong>p
```

### techDesc:eddy current  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>perfect diamagnetism</strong> pushes <strong>you</strong> and it<br><strong class='color-s'>slows</strong> nearby mobs, <strong>radius</s
+description: "<strong>perfect diamagnetism</strong> pushes <strong>you</strong> and<br><strong class='color-s' data-help='slow'>slows</strong> nearby mobs, <st
```

### techDesc:radiative equilibrium  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after losing ${tech.isEnergyHealth ? "<strong class='color-f'>energy</strong> from collisions" : "<strong class='color-h'>health</strong>"}<br><strong>
+return `after losing ${tech.isEnergyHealth ? "<strong class='energy' data-help='energy'>energy</strong> from collisions" : "<strong class='color-h' data-help='
```

### techDesc:dynamic equilibrium  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `increase <strong class='color-d'>damage</strong> by <strong>8x</strong> your<br>most recent ${tech.isEnergyHealth ? "<strong class='color-f'>energy</st
+return `increase <strong class='color-d' data-help='damage'>damage</strong> by <strong>8x</strong> your<br>most recent ${tech.isEnergyHealth ? "<strong class='
```

### tech:neutronium  (2 lines; C: techList "neutronium")
```diff
@@ -19 +18,0 @@
-if (!tech.isFreeWormHole) {
@@ -24 +22,0 @@
-}
```

### techDesc:neutronium  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>0.8x</strong> <strong class="color-speed">movement</strong> and <strong>jump</strong> height, but <br>while ${powerUps.orb.field()} is ac
+description: `<strong>0.8x</strong> <strong class="color-speed" data-help="movement">movement</strong> and <strong>jump</strong> height, but <br>while ${powerU
```

### techDesc:equivalence principle  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `using <strong>negative mass</strong> doesn't cost <strong class='color-f'>energy</strong><br>`,
+description: `using <strong>negative mass</strong> doesn't cost <strong class='energy' data-help='energy'>energy</strong><br>`,
```

### techDesc:negative pressure  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>nearby</strong> mobs with <strong>durability</strong> < <strong>60%</strong> take <strong>10x</strong> <strong class='color-d'>damage</st
+description: `<strong>nearby</strong> mobs with <strong>durability</strong> < <strong>60%</strong> take <strong>10x</strong> <strong class='color-d' data-help=
```

### techDesc:annihilation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "mobs you <strong>collide</strong> with are <strong>annihilated</strong><br><strong>–8</strong> <strong class='color-f'>energy</strong> each time"
+description: "mobs you <strong>collide</strong> with are <strong>annihilated</strong><br><strong>–8</strong> <strong class='energy' data-help='energy'>energy</
```

### techDesc:Newtons 1st law  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong class='color-defense'>damage taken</strong> scales with your <strong class="color-speed">speed</strong><br>up to <strong>0.05x</strong> <strong
+return `<strong class='color-defense' data-help='defense'>damage taken</strong> scales with your <strong class="color-speed" data-help="movement">speed</strong
```

### techDesc:Newtons 2nd law  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong class='color-d'>damage</strong> scales with your <strong class="color-speed">speed</strong><br>up to <strong>3x</strong> <strong class='color-d
+return `<strong class='color-d' data-help='damage'>damage</strong> scales with your <strong class="color-speed" data-help="movement">speed</strong><br>up to <s
```

### techDesc:MOND  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `your <strong class="color-speed">speed</strong> counts as <strong>+20</strong> higher<br><em>(for Newton's 1st and 2nd laws)</em>`
+return `your <strong class="color-speed" data-help="movement">speed</strong> counts as <strong>+20</strong> higher<br><em>(for Newton's 1st and 2nd laws)</em>`
```

### techDesc:additive manufacturing  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `hold <strong>crouch</strong> and use your ${powerUps.orb.field()}<br>to <strong class='color-print'>print</strong> a <strong class='color-block'>
+description: `hold <strong>crouch</strong> and use your ${powerUps.orb.field()}<br>to <strong class='color-print'>print</strong> a <strong class='block' data-h
```

### techDesc:working mass  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `pressing <strong>jump</strong> in <strong>midair</strong><br>will <strong class='color-print'>print</strong> a <strong class='color-block'>block</stron
+return `pressing <strong>jump</strong> in <strong>midair</strong><br>will <strong class='color-print'>print</strong> a <strong class='block' data-help='block'>
```

### tech:pair production  (2 lines; C: techList "pair production")
```diff
@@ -13 +13 @@
-m.energy += 2 * level.isReducedRegen
+m.addEnergy(2 * level.isReducedRegen)
```

### techDesc:pair production  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after picking up a <strong>power up</strong><br><strong>+200</strong> <strong class='color-f'>energy</strong> and advance <strong>time</strong> <
+description: "after picking up a <strong>power up</strong><br><strong>+200</strong> <strong class='energy' data-help='energy'>energy</strong> and advance <stro
```

### techDesc:endothermic  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `each time you <strong class='color-print'>print</strong> something also<br><strong class='color-print'>print</strong> <strong class='color-s'>ice
+description: `each time you <strong class='color-print'>print</strong> something also<br><strong class='color-print'>print</strong> <strong class='color-s' dat
```

### techDesc:technical intelligence  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.4x</strong> <strong class='color-d'>damage</strong> after you <strong class='color-choice'><span>ch</span><span>oo</span><span>se</span
+description: `<strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong> after you <strong class='color-choice' data-help='choice'><span>
```

### techDesc:tokamak  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-tokamak'>tokamak</strong> converts thrown <strong class='color-block'>blocks</strong> into <strong class='color-f'>energy</s
+description: "<strong class='color-tokamak' data-help='tokamak'>tokamak</strong> converts thrown <strong class='block' data-help='block'>blocks</strong> into <
```

### techDesc:stellarator  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `the first <strong>5</strong> <strong class='color-block'>blocks</strong> detonated by <strong class='color-tokamak'>tokamak</strong><br>spawn ${powerUp
+return `the first <strong>5</strong> <strong class='block' data-help='block'>blocks</strong> detonated by <strong class='color-tokamak' data-help='tokamak'>tok
```

### techDesc:inertial confinement  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "while holding a <strong class='color-block'>block</strong> charged with <strong class='color-tokamak'>tokamak</strong><br>you can use <strong cla
+description: "while holding a <strong class='block' data-help='block'>block</strong> charged with <strong class='color-tokamak' data-help='tokamak'>tokamak</st
```

### techDesc:degenerate matter  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `if your ${powerUps.orb.field()} is active<br><strong>0.1x</strong> <strong class='color-defense'>damage taken</strong>`,
+description: `if your ${powerUps.orb.field()} is active<br><strong>0.1x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong>`,
```

### techDesc:dielectric  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `while <strong class='color-plasma'>plasma</strong> ${powerUps.orb.field()} is active<span style ="float: right;"><span class="underline">expend</span> 
+return `while <strong class='color-plasma' data-help='plasma'>plasma</strong> ${powerUps.orb.field()} is active<br>activate ${powerUps.orb.boost(1)} for <stron
```

### techDesc:plasma ball  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>grow</strong> an expanding <strong>ball</strong> of <strong class='color-plasma'>plasma</strong>",
+description: "<strong>grow</strong> a squishy <strong>ball</strong> of <strong class='color-plasma' data-help='plasma'>plasma</strong><br>it <strong>pushes</st
```

### techDesc:corona discharge  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "increase the <strong>range</strong> and <strong>frequency</strong><br>of <strong class='color-plasma'>plasma</strong> ball's <strong>electric arc
+description: "increase the <strong>range</strong> and <strong>frequency</strong><br>of <strong class='color-plasma' data-help='plasma'>plasma</strong> ball's <
```

### techDesc:cyclotron  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong class='color-plasma'>plasma</strong> ball curves towards your mouse<br><strong>2x</strong> <strong class='color-plasma'>plasma</strong> b
+description: "<strong class='color-plasma' data-help='plasma'>plasma</strong> ball curves towards your mouse<br><strong>2x</strong> <strong class='color-plasma
```

### tech:frame-dragging  (2 lines; C: techList "frame-dragging")
```diff
@@ -13 +13 @@
-m.fieldHarmReduction = 0.66;
+if (m.fieldMode === 6) m.fieldHarmReduction = 0.6
```

### techDesc:frame-dragging  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: " time dilation <strong>stops time</strong> when not <strong>moving</strong><br><strong>0.6x</strong> <strong class='color-defense'>damage taken</
+description: " time dilation <strong>stops time</strong> when not <strong>moving</strong><br><strong>0.6x</strong> <strong class='color-defense' data-help='def
```

### techDesc:Lorentz transformation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(3)}</span><strong>1.5x</strong> <strong class="color-s
+description: `<span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${powerUps.orb.research(3)}</span><strong>1.5x</strong> <stron
```

### techDesc:time crystals  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>2.5x</strong> passive <strong class='color-f'>energy</strong> generation<br><em style ="float: right;">(+${(150 * m.fieldRegen * 60).toFixed(1)
+return `<strong>2.5x</strong> passive <strong class='energy' data-help='energy'>energy</strong> generation<br><em style ="float: right;">(+${((tech.isTimeCryst
```

### techDesc:no-cloning theorem  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>+40%</strong> chance to <strong class='color-dup'>duplicate</strong> new <strong>power ups</strong><br>after a mob <strong>dies</strong> 
+description: `<strong>+40%</strong> chance to <strong class='color-dup' data-help='duplicate'>duplicate</strong> new <strong>power ups</strong><br>after a mob 
```

### techDesc:symbiosis  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `after a <strong>boss</strong> <strong>dies</strong> spawn ${powerUps.orb.research(2)}${powerUps.orb.heal(3)}${powerUps.orb.tech()}<br>after a mob <stro
+return `after a <strong>boss</strong> <strong>dies</strong> spawn ${powerUps.orb.research(2)}${powerUps.orb.heal(3)}${powerUps.orb.tech()}<br>after a mob <stro
```

### techDesc:boson composite  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "while <strong class='color-cloaked'>cloaked</strong> you are <strong>intangible</strong> to<br><strong class='color-block'>blocks</strong> and mo
+description: "while <strong class='color-cloaked' data-help='cloaking'>cloaked</strong> you are <strong>intangible</strong> to<br><strong class='block' data-he
```

### techDesc:topological defect  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>2.1x</strong> <strong class='color-d'>damage</strong><br>to mobs at maximum <strong>durability</strong>",
+description: "<strong>2.1x</strong> <strong class='color-d' data-help='damage'>damage</strong><br>to mobs at max <strong>durability</strong>",
```

### techDesc:hidden-variable theory  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>1.3x</strong> <strong class='color-d'>damage</strong> after you <strong class='color-choice'><span>ch</span><span>oo</span><span>se</span
+description: `<strong>1.3x</strong> <strong class='color-d' data-help='damage'>damage</strong> after you <strong class='color-choice' data-help='choice'><span>
```

### tech:Bells theorem  (2 lines; C: techList "Bells theorem")
```diff
@@ -14 +13,0 @@
-if (m.fieldMode === 8) m.fieldFire = true;
@@ -19 +17,0 @@
-if (m.fieldMode === 8) m.fieldFire = false
```

### techDesc:Bells theorem  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>pilot wave</strong> is always <strong>on</strong><br>and has no <strong class='color-f'>energy</strong> cost`,
+description: `<strong>pilot wave</strong> is always <strong>on</strong><br>and has no <strong class='energy' data-help='energy'>energy</strong> cost`,
```

### techDesc:principle of locality  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>0.25x</strong> <strong class='color-defense'>damage taken</strong> inside <strong>pilot wave</strong><br><div class="circle-grid tech"></
+description: `<strong>0.25x</strong> <strong class='color-defense' data-help='defense'>damage taken</strong> inside <strong>pilot wave</strong><br><div class="
```

### techDesc:vacuum fluctuation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(2)}</span><strong>+11%</strong> chance to <strong clas
+description: `<span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${powerUps.orb.research(2)}</span><strong>+11%</strong> chance
```

### techDesc:anyon  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>+2%</strong> <strong class='color-dup'>duplication</strong> on this <strong>level</strong><br>after a <strong class='color-block'>block</strong
+return `<strong>+2%</strong> <strong class='color-dup' data-help='duplicate'>duplication</strong> on this <strong>level</strong><br>after a <strong class='bloc
```

### techDesc:transdimensional worms  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "after a <strong class='color-block'>block</strong> falls into a <strong class='color-worm'>wormhole</strong><br>spawn <strong>1-4</strong> <stron
+description: "after a <strong class='block' data-help='block'>block</strong> falls into a <strong class='color-worm' data-help='wormhole'>wormhole</strong><br>
```

### techDesc:Penrose process  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<span style = 'font-size:90%;'><strong>2x</strong> current <strong class='color-f'>energy</strong> after <strong class='color-dup'>duplicating</strong>
+return `<span style = 'font-size:90%;'><strong>2x</strong> current <strong class='energy' data-help='energy'>energy</strong> after <strong class='color-dup' da
```

### techDesc:geodesics  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `your <strong>bullets</strong> can traverse <strong class='color-worm'>wormholes</strong><br><strong>1.5x</strong> <strong class='color-d'>damage<
+description: `your <strong>bullets</strong> can traverse <strong class='color-worm' data-help='wormhole'>wormholes</strong><br><strong>1.5x</strong> <strong cl
```

### techDesc:cosmic string  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>tunneling</strong> through mobs with a <strong class='color-worm'>wormhole</strong><br><strong>stuns</strong> them and does <strong class
+description: "<strong>tunneling</strong> through mobs with a <strong class='color-worm' data-help='wormhole'>wormhole</strong><br><strong>stuns</strong> them a
```

### techDesc:invariant  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>pause</strong> time while<span style ="float: right;"><span class="underline">expend</span> ${powerUps.orb.research(this.cost)}</span><br>placi
+return `<strong>pause</strong> time while<span style ="float: right;"><span class="expend" data-help="expend">expend</span> ${powerUps.orb.research(this.cost)}
```

### techDesc:affine connection  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<span style="word-spacing: 100%;"><strong class='color-worm'>wormholes</strong> can tunnel through <strong>anything</strong></span><br><span style ="fl
+return `<span style="word-spacing: 100%;"><strong class='color-worm' data-help='wormhole'>wormholes</strong> can tunnel through <strong>anything</strong></span
```

### techDesc:CIWS  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `<strong>grappling hook</strong> uses <strong>10</strong> <strong class='color-f'>energy</strong><br> to fire ${b.guns[9].harpoonName()}<strong>s</stron
+return `<strong>grappling hook</strong> uses <strong>10</strong> <strong class='energy' data-help='energy'>energy</strong><br> to fire ${b.guns[9].harpoonName(
```

### techDesc:reel  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>5x</strong> <strong class='color-block'>block</strong> collision <strong class='color-d'>damage</strong><br>up to <strong>+100</strong> <
+description: "<strong>5x</strong> <strong class='block' data-help='block'>block</strong> collision <strong class='color-d' data-help='damage'>damage</strong><b
```

### techDesc:swap meet  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `normal ${powerUps.orb.tech()} become <strong class='color-junk'>JUNK</strong><br>and <strong class='color-junk'>JUNK</strong> become normal`,
+description: `normal ${powerUps.orb.tech()} become <strong class='color-junk' data-help='junk'>JUNK</strong><br>and <strong class='color-junk' data-help='junk'
```

### techDesc:random  (2 lines; C: none found)
```diff
@@ -6 +6 @@
-this.text = `<strong style = "font-family: 'Courier New', monospace;">+${(1 + dmg).toFixed(2).padStart(2, '0')}x</strong> <strong class='color-d'>damage</stron
+this.text = `<strong style = "font-family: 'Courier New', monospace;">+${(1 + dmg).toFixed(2).padStart(2, '0')}x</strong> <strong class='color-d' data-help='da
```

### techDesc:boost  (2 lines; C: none found)
```diff
@@ -8 +8 @@
-this.text = `spawn <strong style = "font-family: 'Courier New', monospace;">${this.spawnCount.toLocaleString(undefined, { minimumIntegerDigits: 3 })}</strong> 
+this.text = `spawn <strong style = "font-family: 'Courier New', monospace;">${this.spawnCount.toLocaleString(undefined, { minimumIntegerDigits: 3 })}</strong> 
```

### techDesc:placebo  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>7.77x</strong> <strong class='color-d'>damage</strong>",
+description: "<strong>7.77x</strong> <strong class='color-d' data-help='damage'>damage</strong>",
```

### techDesc:universal healthcare  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "make your <strong class='color-d'>damage</strong> negative",
+description: "make your <strong class='color-d' data-help='damage'>damage</strong> negative",
```

### techDesc:defunct  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "build <strong>100</strong> scrap <strong class='color-bot'>bots</strong><br><strong class='color-bot'>bots</strong> break after about <strong>30<
+description: "build <strong>100</strong> scrap <strong class='color-bot' data-help='bot'>bots</strong><br><strong class='color-bot' data-help='bot'>bots</stron
```

### tech:panpsychism  (2 lines; C: techList "panpsychism")
```diff
@@ -12 +12 @@
-if (!body[i].isNotHoldable) {
+if (!body[i].isNotHoldable && !body[i].isImmutable) {
```

### techDesc:panpsychism  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "awaken all <strong class='color-block'>blocks</strong><br><strong class='color-block'>blocks</strong> have a chance to spawn power ups",
+description: "awaken all <strong class='block' data-help='block'>blocks</strong><br><strong class='block' data-help='block'>blocks</strong> have a chance to sp
```

### tech:closed timelike curve  (2 lines; C: techList "closed timelike curve")
```diff
@@ -17 +17 @@
-m.energy += 0.4 * level.isReducedRegen
+m.addEnergy(0.4 * level.isReducedRegen)
```

### techDesc:discount  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `get 3 random <strong class='color-junk'>JUNK</strong>${powerUps.orb.tech()} for the price of 1!`,
+description: `get 3 random <strong class='color-junk' data-help='junk'>JUNK</strong>${powerUps.orb.tech()} for the price of 1!`,
```

### techDesc:brainstorm  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `every <strong>0.5</strong> seconds use <strong>25</strong> <strong class='color-f'>energy</strong><br>to <strong>randomize</strong> ${powerUps.or
+description: `every <strong>0.5</strong> seconds use <strong>25</strong> <strong class='energy' data-help='energy'>energy</strong><br>to <strong>randomize</str
```

### techDesc:catabolysis  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `set your maximum <strong class='color-h'>health</strong> to <strong>1</strong><br><strong>double</strong> your current <strong class='color-ammo'
+description: `set your max <strong class='color-h' data-help='health'>health</strong> to <strong>1</strong><br><strong>double</strong> your current <strong cla
```

### techDesc:hidden variable  (2 lines; C: none found)
```diff
@@ -2 +2 @@
-return `spawn ${powerUps.orb.heal(20)}<br>but hide your <strong class='color-h'>health</strong> bar`
+return `spawn ${powerUps.orb.heal(20)}<br>but hide your <strong class='color-h' data-help='health'>health</strong> bar`
```

### techDesc:what the block?  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "throwing a <strong class='color-block'>block</strong> throws <strong>you</strong> instead",
+description: "throwing a <strong class='block' data-help='block'>block</strong> throws <strong>you</strong> instead",
```

### techDesc:stationary  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "thrown <strong class='color-block'>blocks</strong> can't move,<br>but somehow they still have momentum...",
+description: "thrown <strong class='block' data-help='block'>blocks</strong> can't move,<br>but somehow they still have momentum...",
```

### techDesc:p-zombie  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "set your <strong class='color-h'>health</strong> to <strong>1</strong><br>all mobs, not bosses, die and <strong>resurrect</strong> as zombies",
+description: "set your <strong class='color-h' data-help='health'>health</strong> to <strong>1</strong><br>all mobs, not bosses, die and <strong>resurrect</str
```

### techDesc:quantum leap  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "become an <strong class='alt'>alternate</strong> version of yourself<br>every <strong>20</strong> seconds",
+description: "become an <strong class='alt' data-help='alternate-reality'>alternate</strong> version of yourself<br>every <strong>20</strong> seconds",
```

### techDesc:repartitioning  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `set the <strong class='color-junk'>JUNK</strong> chance to <strong>100%</strong><br>spawn ${powerUps.orb.tech()}${powerUps.orb.tech()}${powerUps.
+description: `set the <strong class='color-junk' data-help='junk'>JUNK</strong> chance to <strong>100%</strong><br>spawn ${powerUps.orb.tech()}${powerUps.orb.t
```

### techDesc:defragment  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "set the <em class='flicker'>chance</em> of finding <strong class='color-junk'>JUNK</strong> to zero",
+description: "set the <em class='flicker'>chance</em> of finding <strong class='color-junk' data-help='junk'>JUNK</strong> to zero",
```

### techDesc:the upside down  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `Flip the universe until the end of the level.<br>I'll give you 1.1x <strong class='color-d'>damage</strong> as well.`,
+description: `Flip the universe until the end of the level.<br>I'll give you 1.1x <strong class='color-d' data-help='damage'>damage</strong> as well.`,
```

### tech:rewind  (2 lines; C: techList "rewind")
```diff
@@ -14 +14 @@
-m.energy += 0.4 * level.isReducedRegen
+m.addEnergy(0.4 * level.isReducedRegen)
```

### tech:undo  (2 lines; C: techList "undo")
```diff
@@ -14 +14 @@
-m.energy += 0.2 * level.isReducedRegen
+m.addEnergy(0.2 * level.isReducedRegen)
```

### techDesc:energy to mass conversion  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "convert your <strong class='color-f'>energy</strong> into <strong class='color-block'>blocks</strong>",
+description: "convert your <strong class='energy' data-help='energy'>energy</strong> into <strong class='block' data-help='block'>blocks</strong>",
```

### techDesc:expert system  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `spawn ${powerUps.orb.tech()}<br><strong>+50%</strong> chance to get <strong class='color-junk'>JUNK</strong> <strong class='color-choice'><span>c
+description: `spawn ${powerUps.orb.tech()}<br><strong>+50%</strong> chance to get <strong class='color-junk' data-help='junk'>JUNK</strong> <strong class='colo
```

### tech:energy investment  (2 lines; C: techList "energy investment")
```diff
@@ -17 +17 @@
-m.energy += 2 * energy
+m.addEnergy(2 * energy)
```

### techDesc:energy investment  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "every 10 seconds drain your <strong class='color-f'>energy</strong><br>return it doubled 5 seconds later",
+description: "every 10 seconds drain your <strong class='energy' data-help='energy'>energy</strong><br>return it doubled 5 seconds later",
```

### techDesc:diegesis  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "indicate fire cooldown</strong><br>through a rotation of your head",
+description: "indicate <span class='color-fire-rate' data-help='fire-rate'>fire cooldown</span><br>through a rotation of your head",
```

### techDesc:circular symmetry  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "turning the ship rotates the universe instead<br><strong>2x</strong> <strong class='color-d'>damage</strong>",
+description: "turning the ship rotates the universe instead<br><strong>2x</strong> <strong class='color-d' data-help='damage'>damage</strong>",
```

### techDesc:pet bots  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "pet your <strong class='color-bot'>bots</strong>",
+description: "pet your <strong class='color-bot' data-help='bot'>bots</strong>",
```

### techDesc:assimilation  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "all your <strong class='color-bot'>bots</strong> are converted to the <strong>same</strong> random model",
+description: "all your <strong class='color-bot' data-help='bot'>bots</strong> are converted to the <strong>same</strong> random model",
```

### techDesc:translucent  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `spawn ${powerUps.orb.gun()}${powerUps.orb.gun()}${powerUps.orb.gun()}<br>your <strong class='color-g'>bullets</strong> and <strong class='color-b
+description: `spawn ${powerUps.orb.gun()}${powerUps.orb.gun()}${powerUps.orb.gun()}<br>your <strong class='color-g'>bullets</strong> and <strong class='color-b
```

### tech:black hole  (2 lines; C: techList "black hole")
```diff
@@ -15 +15 @@
-simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r'>research</span> <span class='color-symbol'>--</span><br>${powerUps.research.co
+simulation.inGameConsole(`<span class='color-var'>m</span>.<span class='color-r' data-help='research'>research</span> <span class='color-symbol'>--</span><br>$
```

### techDesc:black hole  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `use your <strong class='color-f'>energy</strong> and ${powerUps.orb.research(4)} to <strong>spawn</strong><br>inside the event horizon of a huge 
+description: `use your <strong class='energy' data-help='energy'>energy</strong> and ${powerUps.orb.research(4)} to <strong>spawn</strong><br>inside the event 
```

### techDesc:beforeunload  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: "<strong>75%</strong> of the time when you attempt to <strong>exit</strong> n-gon<br>you are prompted to <strong>cancel</strong> or continue.<br>E
+description: "<strong>75%</strong> of the time when you attempt to <strong>exit</strong> n-gon<br>you are prompted to <strong>cancel</strong> or continue.<br>E
```

### techDesc:tinker  (2 lines; C: none found)
```diff
@@ -1 +1 @@
-description: `<strong>permanently</strong> unlock <strong class='color-junk'>JUNK</strong>${powerUps.orb.tech()} in experiment mode<br><em>this effect is store
+description: `<strong>permanently</strong> unlock <strong class='color-junk' data-help='junk'>JUNK</strong>${powerUps.orb.tech()} in experiment mode<br><em>thi
```

### tech:undefined  (2 lines; C: techList "undefined")
```diff
@@ -33 +33 @@
-this.description = `<strong class="lore-text">null</strong> is open at level.final() <br> &nbsp;`
+this.description = `<strong class="lore-text">null</strong> is open at level.maps.final() <br> &nbsp;`
```

### spawn:setSpawnList  (2 lines; C: spawnsetSpawnList())
```diff
@@ -3 +3 @@
-if (level.levelsCleared > 13) {
+if (level.levelsCleared > 13 && simulation.difficultyOptions.isMobTier23) {
```

### spawn:randomizeSpawnList  (2 lines; C: spawnrandomizeSpawnList())
```diff
@@ -3 +3 @@
-if (level.levelsCleared > 13) {
+if (level.levelsCleared > 13 && simulation.difficultyOptions.isMobTier23) {
```

### spawn:cellBoss  (2 lines; C: spawncellBoss())
```diff
@@ -9 +9 @@
-me.accelMag = 0.000165 * simulation.accelScale;
+me.accelMag = 0.000165 * simulation.accelScale * spawn.fasterBoss(1.2);
```

### spawn:bomb  (2 lines; C: spawnbomb())
```diff
@@ -66 +66 @@
-me.fireFreq = 0.01 + Math.random() * 0.002
+me.fireFreq = (0.01 + Math.random() * 0.002) / spawn.fasterMobs(0.6)
```

### spawn:conductorBoss  (2 lines; C: spawnconductorBoss())
```diff
@@ -11 +11 @@
-me.maxCycles = 300 - 15 * simulation.difficultyMode;
+me.maxCycles = (300 - 15 * simulation.difficultyMode) * spawn.fasterBoss(0.6);
```

### spawn:timeSkipBoss  (2 lines; C: spawntimeSkipBoss())
```diff
@@ -10 +10 @@
-me.accelMag = 0.00008 + 0.00002 * simulation.accelScale
+me.accelMag = (0.00008 + 0.00002 * simulation.accelScale) * spawn.fasterBoss(1.2)
```

### spawn:snakeBody  (2 lines; C: spawnsnakeBody())
```diff
@@ -14 +14 @@
-setTimeout(() => {
+spawn.afterDelay(30, () => {
```

### spawn:orbitalBoss  (2 lines; C: spawnorbitalBoss())
```diff
@@ -15 +15 @@
-me.accelMag = 0.0002 + 0.00015 * simulation.accelScale
+me.accelMag = (0.0002 + 0.00015 * simulation.accelScale) * spawn.fasterBoss(1.2)
```

### m:spawn  (2 lines; C: mspawn())
```diff
@@ -29,0 +30 @@
+m.skin.floorDrop = 0
@@ -33,0 +35 @@
+lastFireFieldCycle: 0,
```

### m:groundControl  (2 lines; C: mgroundControl())
```diff
@@ -7 +7 @@
-} else if (input.up && m.buttonCD_jump + 20 < m.cycle) {
+} else if ((input.up || m.isJumpBuffered()) && m.buttonCD_jump + 20 < m.cycle) {
```

### m:addHealth  (2 lines; C: maddHealth())
```diff
@@ -3 +3 @@
-heal *= simulation.healScale * (level.isLowHeal ? 0.5 : 1);
+heal *= simulation.healScale * (level.isLowHeal ? (simulation.difficultyOptions.isStrongerConstraints ? 0.3 : 0.5) : 1);
```

### m:regenEnergy  (2 lines; C: mregenEnergy())
```diff
@@ -2 +2 @@
-if (m.immuneCycle < m.cycle && m.fieldCDcycle < m.cycle) m.energy += m.fieldRegen * level.isReducedRegen;
+if (m.fieldCDcycle < m.cycle) m.addEnergy(m.fieldRegen * level.isReducedRegen);
```

### m:regenEnergyDefault  (2 lines; C: mregenEnergyDefault())
```diff
@@ -2 +2 @@
-if (m.immuneCycle < m.cycle && m.fieldCDcycle < m.cycle) m.energy += m.fieldRegen * level.isReducedRegen;
+if (m.fieldCDcycle < m.cycle) m.addEnergy(m.fieldRegen * level.isReducedRegen);
```

### b:targetedBlock  (2 lines; C: btargetedBlock())
```diff
@@ -6 +6 @@
-if (dist < range && Matter.Query.ray(map, who.position, mob[i].position).length === 0) {
+if (dist < range && !Matter.Query.rayAny(map, who.position, mob[i].position)) {
```

### powerUps:drawDup  (2 lines; C: none found)
```diff
@@ -14 +14 @@
-ctx.arc(powerUp[i].position.x, powerUp[i].position.y, powerUp[i].size, 0, 2 * Math.PI);
+ctx.arc(powerUp[i].position.x, powerUp[i].position.y, Math.min(powerUp[i].cycle, powerUp[i].size), 0, 2 * Math.PI);
```

### powerUps:endDraft  (2 lines; C: powerupsendDraft())
```diff
@@ -34,0 +35,2 @@
+if (m.fieldMode === 11) m.fieldUpgrades[11].cancelPresses()
+mouseMove.lock()
```

### powerUps:researchText  (2 lines; C: none found)
```diff
@@ -8 +8 @@
-text += `<div class="circle-grid junk" style="position:absolute; top:0; left:${15 * i}px ;opacity:0.8; border: 1px #fff solid;width: 1.15em;height: 1.15em;"></
+text += `<div class="circle-grid junk" style="position:absolute; top:0; left:0px ;opacity:0.8; border: 1px #fff solid;width: 1.15em;height: 1.15em;"></div>`
```

### powerUps:researchAndCancelText  (2 lines; C: none found)
```diff
@@ -10 +10 @@
-text += `<div class="circle-grid junk" style="position:absolute; top:0; left:${15 * i}px ;opacity:0.8; border: 1px #fff solid;width: 1.15em;height: 1.15em;"></
+text += `<div class="circle-grid junk" style="position:absolute; top:0; left:0px ;opacity:0.8; border: 1px #fff solid;width: 1.15em;height: 1.15em;"></div>`
```

### powerUps:ejectTech  (2 lines; C: powerupsejectTech())
```diff
@@ -17,0 +18 @@
+if (tech.zeitgeistRemoveName === tech.tech[choose].name) tech.zeitgeistRemoveName = null
@@ -33,0 +35 @@
+if (tech.zeitgeistRemoveName === tech.tech[choose].name) tech.zeitgeistRemoveName = null
```

### powerUps:directSpawn  (2 lines; C: powerupsdirectSpawn())
```diff
@@ -40,0 +41,2 @@
+if (name === "field") powerUps.isFieldSpawned = true;
+return powerUp[index]
```

### simulation:normalLoop  (2 lines; C: simulationnormalLoop())
```diff
@@ -1,0 +2 @@
+level.exit.isDrawPending = false;
@@ -28,0 +30 @@
+if (level.exit.isDrawPending) level.exit.drawAndCheck(true);
```

### mobs:statusSlow  (2 lines; C: mobsstatusSlow())
```diff
@@ -17 +17 @@
-if (!whom.shield && !whom.isShielded && whom.alive) {
+if (!whom.shield && !whom.isShielded && !whom.isInvulnerable && whom.alive) {
```

### mobs:statusStun  (2 lines; C: mobsstatusStun())
```diff
@@ -2 +2 @@
-if (!who.shield && !who.isShielded) {
+if (!who.shield && !who.isShielded && !who.isInvulnerable) {
```

### index:skinTechUpgradeText  (2 lines; C: none found)
```diff
@@ -3 +3 @@
-<span style="position:relative;">
+<span style="position:relative;" onclick="speechHandler.speech('${tech.tech[i].name}')">
```

### mob:seePlayerCheck  (2 lines; C: mobseePlayerCheck())
```diff
@@ -5 +5 @@
-Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 &&
+!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) &&
```

### mob:seePlayerByDistOrLOS  (2 lines; C: mobseePlayerByDistOrLOS())
```diff
@@ -4 +4 @@
-(this.distanceToPlayer2() < this.seeAtDistance2 || (Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0)) &&
+(this.distanceToPlayer2() < this.seeAtDistance2 || (!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()))) &&
```

### mob:seePlayerByLookingAt  (2 lines; C: mobseePlayerByLookingAt())
```diff
@@ -5 +5 @@
-Matter.Query.ray(map, this.position, this.playerPosRandomY()).length === 0 &&
+!Matter.Query.rayAny(map, this.position, this.playerPosRandomY()) &&
```

### mob:onDeath  (2 lines; C: none found)
```diff
@@ -3,0 +4,2 @@
+regenPool: 0,
+regenRate: 0,
```

### mob:removeConsBB  (2 lines; C: mobremoveConsBB())
```diff
@@ -7,0 +8 @@
+Composite.remove(engine.world, consBB[i]);
@@ -15,0 +17 @@
+Composite.remove(engine.world, consBB[i]);
```

### mob:removeCons  (2 lines; C: mobremoveCons())
```diff
@@ -4,0 +5 @@
+Composite.remove(engine.world, cons[i]);
@@ -9,0 +11 @@
+Composite.remove(engine.world, cons[i]);
```

### level:constraintPopUp  (2 lines; C: none found)
```diff
@@ -13 +12,0 @@
-if (level.constraintDescription2) text += `<div class="constraint-module metallic-sparkle"><span>${level.constraintDescription2}</div>`
@@ -24,0 +24 @@
+mouseMove.unlock()
```

### level:unPause  (2 lines; C: none found)
```diff
@@ -8,0 +9 @@
+mouseMove.lock()
@@ -9,0 +11 @@
+localMaps: {},
```

### level:addToWorld  (2 lines; C: leveladdToWorld())
```diff
@@ -4 +4 @@
-map[i].collisionFilter.mask = cat.player | cat.map | cat.body | cat.bullet | cat.powerUp | cat.mob | cat.mobBullet;
+map[i].collisionFilter.mask = map[i].collisionMask ?? (cat.player | cat.map | cat.body | cat.bullet | cat.powerUp | cat.mob | cat.mobBullet);
```

### level:spinner  (2 lines; C: levelspinner())
```diff
@@ -19 +19 @@
-who.classType = "body"
+who.classType = "map"
```

### level:rotor  (2 lines; C: levelrotor())
```diff
@@ -48 +48 @@
-who.classType = "body"
+who.classType = "map"
```

### level:gauntlet  (2 lines; C: levelgauntlet())
```diff
@@ -37 +37 @@
-if (mobs.mobDeaths < level.levelsCleared && !simulation.isCheating) {
+if (mobs.isPacifist() && !simulation.isCheating) {
```

### level:basement  (2 lines; C: levelbasement())
```diff
@@ -18 +18 @@
-}, -Math.PI / 2)
+}, -Math.PI / 2, level.portalExit.launch, level.portalExit.launch)
```

### level:run  (2 lines; C: levelrun())
```diff
@@ -1,0 +2 @@
+let addPartToMap, anotherBoss
@@ -33,0 +35 @@
+let i
```

### level:dripp  (2 lines; C: leveldripp())
```diff
@@ -25 +25 @@
-}, -Math.PI / 100)
+}, -Math.PI / 100, level.portalExit.launch, level.portalExit.launch)
```

### level:biohazard  (2 lines; C: levelbiohazard())
```diff
@@ -771 +771 @@
-spawn.mapRect(5800, -110, -100, 10)
+spawn.mapRect(5700, -110, 100, 10)
```

### level:buttonbutton  (2 lines; C: levelbuttonbutton())
```diff
@@ -11 +11 @@
-}, 90)
+}, 90, level.portalExit.launch, level.portalExit.launch)
```

### level:ruins  (2 lines; C: levelruins())
```diff
@@ -1,0 +2 @@
+let bigpool, mover, mover1, mover2, pool, pooldunker, thirdpool, wastepool
@@ -1049,0 +1051 @@
+let i
```

### level:zenith  (2 lines; C: levelzenith())
```diff
@@ -915 +915 @@
-spear.collisionFilter.mask = cat.mobBullet | cat.powerup | cat.body | cat.player | cat.bullet;
+spear.collisionFilter.mask = cat.mobBullet | cat.powerUp | cat.body | cat.player | cat.bullet;
```

### level:intervals  (2 lines; C: levelintervals())
```diff
@@ -6 +6 @@
-simulation.inGameConsole(`Use your <strong class="color-f">field</strong> to select your answer.`);
+simulation.inGameConsole(`Use your <strong class="energy" data-help="energy">field</strong> to select your answer.`);
```

### level:trainingTemplate  (2 lines; C: none found)
```diff
@@ -46 +46 @@
-};
+})
```

### tech:barycenter  (1 lines; C: techList "barycenter")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:Pareto efficiency  (1 lines; C: techList "Pareto efficiency")
```diff
@@ -5,0 +6 @@
+isInstant: true,
```

### tech:conchoidal  (1 lines; C: techList "conchoidal")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
```

### tech:remineralization  (1 lines; C: techList "remineralization")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:demineralization  (1 lines; C: techList "demineralization")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:shear stress  (1 lines; C: techList "shear stress")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:thermal runaway  (1 lines; C: techList "thermal runaway")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:zoospore vector  (1 lines; C: techList "zoospore vector")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
```

### tech:exciton  (1 lines; C: techList "exciton")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:enthalpy  (1 lines; C: techList "enthalpy")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:scrap bots  (1 lines; C: techList "scrap bots")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
```

### tech:induction brake  (1 lines; C: techList "induction brake")
```diff
@@ -5,0 +6 @@
+isHealTech: true,
```

### tech:preserve  (1 lines; C: techList "preserve")
```diff
@@ -6,0 +7 @@
+isHealTech: true,
```

### tech:maintenance  (1 lines; C: techList "maintenance")
```diff
@@ -5,0 +6 @@
+isHealTech: true,
```

### tech:Ψ(t) collapse  (1 lines; C: techList "Ψ(t) collapse")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
```

### tech:clinical peer review  (1 lines; C: techList "clinical peer review")
```diff
@@ -5,0 +6 @@
+isHealTech: true,
```

### tech:a priori  (1 lines; C: techList "a priori")
```diff
@@ -1,0 +2 @@
+<br>get a matching ${powerUps.orb.fieldTech()} &nbsp;${powerUps.orb.gunTech()} &nbsp; ${powerUps.orb.skinUpgrade()}`,
```

### tech:heals  (1 lines; C: techList "heals")
```diff
@@ -5,0 +6 @@
+isHealTech: true,
```

### techDesc:quintessence  (1 lines; C: none found)
```diff
@@ -1,0 +2 @@
+let converted
```

### tech:Casimir effect  (1 lines; C: techList "Casimir effect")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:fine-structure constant  (1 lines; C: techList "fine-structure constant")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:chitin  (1 lines; C: techList "chitin")
```diff
@@ -5,0 +6 @@
+isMobDeathTech: true,
```

### tech:exchange symmetry  (1 lines; C: techList "exchange symmetry")
```diff
@@ -16,0 +17 @@
+if (!have.length) return
```

### tech:indistinguishable particles  (1 lines; C: techList "indistinguishable particles")
```diff
@@ -16,0 +17 @@
+if (!have.length) return
```

### tech:radioactive contamination  (1 lines; C: techList "radioactive contamination")
```diff
@@ -6,0 +7 @@
+isMobDeathTech: true,
```

### tech:stellarator  (1 lines; C: techList "stellarator")
```diff
@@ -6,0 +7 @@
+isHealTech: true,
```

### tech:boson composite  (1 lines; C: techList "boson composite")
```diff
@@ -17,0 +18 @@
+b.setBotsIntangible(false)
```

### tech:meteor shower  (1 lines; C: techList "meteor shower")
```diff
@@ -10,0 +11 @@
+let fireBlock
```

### tech:emergency broadcasting  (1 lines; C: techList "emergency broadcasting")
```diff
@@ -11,0 +12 @@
+let delay
```

### tech:energy to mass conversion  (1 lines; C: techList "energy to mass conversion")
```diff
@@ -13,0 +14 @@
+let where
```

### tech:wall jump  (1 lines; C: techList "wall jump")
```diff
@@ -10 +9,0 @@
-requires: "",
```

### spawn:spawnChance  (1 lines; C: spawnspawnChance())
```diff
@@ -2 +1,0 @@
-if (Math.random() < 0.1 + mob.length) false
```

### spawn:orbital  (1 lines; C: spawnorbital())
```diff
@@ -10,0 +11 @@
+speed *= spawn.fasterBoss(1.2)
```

### m:checkHeadClear  (1 lines; C: mcheckHeadClear())
```diff
@@ -8 +7,0 @@
-buttonCD_jump: 0,
```

### m:jump  (1 lines; C: mjump())
```diff
@@ -2,0 +3 @@
+input.upPressCycle = -Infinity
```

### m:storeTech  (1 lines; C: mstoreTech())
```diff
@@ -1,0 +2 @@
+let i, len
```

### b:bulletDraw  (1 lines; C: none found)
```diff
@@ -3,0 +4 @@
+if (bullet[i].isFollowingNeedle) bullet[i].followPlayer();
```

### b:fireProps  (1 lines; C: fireProps())
```diff
@@ -9 +8,0 @@
-fireCDscale: 1,
```

### simulation:timeSkip  (1 lines; C: simulationtimeSkip())
```diff
@@ -23,0 +24 @@
+simulation.draw.flushMapPathRebuild();
```

### simulation:timePlayerSkip  (1 lines; C: simulationtimePlayerSkip())
```diff
@@ -15,0 +16 @@
+pendingActions: [],
```

### simulation:circleFlare  (1 lines; C: none found)
```diff
@@ -1,0 +2 @@
+let boltNum, colors, loop
```

### simulation:updateTechHUD  (1 lines; C: none found)
```diff
@@ -21,0 +22 @@
+let pos
```

### simulation:restoreCamera  (1 lines; C: none found)
```diff
@@ -4,0 +5 @@
+if (m.immuneCycle >= m.cycle || m.isTimeDilated) return
```

### simulation:wipe  (1 lines; C: none found)
```diff
@@ -1,0 +2 @@
+warmedShaders: new Set(),
```

### index:pauseGrid  (1 lines; C: pauseGrid())
```diff
@@ -9,0 +10 @@
+document.body.classList.add("pause-open")
```

### mob:healthBar4  (1 lines; C: none found)
```diff
@@ -21 +20,0 @@
-status: [],
```

### mob:curl  (1 lines; C: mobcurl())
```diff
@@ -1,0 +2 @@
+let applyCurl
```

### mob:turnToFacePlayer  (1 lines; C: none found)
```diff
@@ -1,0 +2 @@
+let c
```

### mob:replace  (1 lines; C: mobreplace())
```diff
@@ -78,0 +79 @@
+mobs.initializeInvulnerability(mob[i]);
```

### level:nextLevel  (1 lines; C: levelnextLevel())
```diff
@@ -1,0 +2 @@
+let countMax
```

### level:toggle  (1 lines; C: leveltoggle())
```diff
@@ -64,0 +65 @@
+keyColors: ["#FEF8A4", "#d688a8", "#3fb0a1"],
```

### level:house  (1 lines; C: levelhouse())
```diff
@@ -1,0 +2 @@
+let chair, chair2
```

### level:tunnel  (1 lines; C: leveltunnel())
```diff
@@ -337,0 +338 @@
+let randLen
```

### level:superNgonBros  (1 lines; C: levelsuperNgonBros())
```diff
@@ -442,0 +443 @@
+*/
```

### level:ace  (1 lines; C: levelace())
```diff
@@ -1,0 +2 @@
+let best, results, wasd
```

## NEW (681)

### gun:outlier  (2307 lines; C: b.guns "outlier")

### gun:harpoon swing  (2131 lines; C: b.guns "harpoon swing")

### gun:bubbles  (1818 lines; C: b.guns "bubbles")

### gun:wave#1  (1221 lines; C: b.guns "wave")

### lore:repeatOnLoreLevel  (994 lines; C: none found)

### level:voltage  (736 lines; C: none found)

### b:coldPlasma  (685 lines; C: none found)

### spawn:jellyBoss  (674 lines; C: none found)

### level:surfacePortal  (490 lines; C: none found)

### b:harpoonSwing  (488 lines; C: none found)

### level:terminal  (416 lines; C: none found)

### level:ballast  (411 lines; C: none found)

### level:decorationRandom  (368 lines; C: none found)

### spawn:flockBossChaos  (365 lines; C: none found)

### b:lightning  (349 lines; C: none found)

### level:conduit  (325 lines; C: none found)

### b:bubble  (273 lines; C: none found)

### mob:endEffect  (268 lines; C: none found)

### spawn:pulsar5  (254 lines; C: none found)

### tech:exchange operator  (240 lines; C: none found)

### spawn:floodFillBoss  (236 lines; C: none found)

### level:sawTeeth  (222 lines; C: none found)

### gun:wave#2  (204 lines; C: b.guns "wave")

### level:lake  (203 lines; C: none found)

### spawn:snakeSetup  (188 lines; C: none found)

### localLevel:runtimeContains  (182 lines; C: none found)

### index:close  (179 lines; C: none found)

### mob:deathTech  (135 lines; C: none found)

### b:phononWaveSolo  (132 lines; C: none found)

### level:build#41  (127 lines; C: none found)

### index:if#23  (113 lines; C: if())

### level:code#14  (104 lines; C: none found)

### localLevel:analyzeCode  (102 lines; C: none found)

### spawn:blockBossSetup  (100 lines; C: none found)

### save:isValid  (100 lines; C: none found)

### b:followingNeedle  (94 lines; C: none found)

### level:oneWay  (93 lines; C: none found)

### localLevel:codeNames  (93 lines; C: none found)

### spawn:hydraSetup  (92 lines; C: none found)

### level:breakable  (92 lines; C: none found)

### level:keyButton  (90 lines; C: none found)

### level:code#13  (90 lines; C: none found)

### level:code#18  (89 lines; C: none found)

### level:buzzsaw  (84 lines; C: none found)

### spawn:wormSetup  (83 lines; C: none found)

### level:mirrorExperimental  (81 lines; C: none found)

### level:vanish  (79 lines; C: levelvanish())

### level:effectZone  (79 lines; C: none found)

### level:code#26  (75 lines; C: none found)

### level:mirrorPixel  (73 lines; C: none found)

### b:bubbleEphemera  (72 lines; C: none found)

### spawn:winRun  (68 lines; C: none found)

### index:for#1  (68 lines; C: for())

### level:mirror  (68 lines; C: none found)

### level:dispenser  (67 lines; C: none found)

### level:scale  (66 lines; C: none found)

### localLevel:runCode  (64 lines; C: none found)

### spawn:shieldCycleSetup  (62 lines; C: none found)

### b:harpoonShape  (61 lines; C: none found)

### level:deliverTransfers  (61 lines; C: none found)

### b:outlierEphemera  (59 lines; C: none found)

### localLevel:normalize  (57 lines; C: none found)

### b:cleaveBlock  (54 lines; C: none found)

### level:nest  (53 lines; C: none found)

### spawn:tendrilSetup  (51 lines; C: none found)

### level:key  (50 lines; C: none found)

### simulation:stepPendingAction  (48 lines; C: none found)

### level:gravityZone  (48 lines; C: none found)

### level:code#1  (48 lines; C: none found)

### tech:acousto-optic modulator  (45 lines; C: none found)

### save:exportHTML  (45 lines; C: none found)

### level:code  (43 lines; C: none found)

### save:restoreRuntime  (43 lines; C: none found)

### tech:8-bit  (42 lines; C: none found)

### b:for#1  (42 lines; C: for())

### save:create  (42 lines; C: none found)

### level:for  (41 lines; C: for())

### localLevel:sharedSource  (41 lines; C: none found)

### localLevel:programLines  (41 lines; C: none found)

### level:for#4  (40 lines; C: for())

### spawn:bodyRectCornerVector  (39 lines; C: none found)

### level:build#21  (39 lines; C: none found)

### b:droneReprint  (38 lines; C: none found)

### level:for#2  (38 lines; C: for())

### b:sympatheticPhonon  (37 lines; C: none found)

### m:pullPowerUps  (36 lines; C: none found)

### b:foamAdhesion  (36 lines; C: none found)

### level:checkPoints  (36 lines; C: none found)

### localLevel:play  (36 lines; C: none found)

### lore:say  (35 lines; C: none found)

### save:rewind  (35 lines; C: none found)

### spawn:softSegmentDeath  (34 lines; C: none found)

### b:clearProjectiles  (34 lines; C: none found)

### index:drawThumbnail  (34 lines; C: none found)

### m:ceilingCornerSlide  (33 lines; C: none found)

### mob:eventHorizonPull  (33 lines; C: none found)

### engine:trackLastTouchedBlock  (33 lines; C: none found)

### level:overlay#2  (33 lines; C: none found)

### spawn:randomMobFromArray  (32 lines; C: none found)

### level:build#18  (32 lines; C: none found)

### level:overlay#16  (32 lines; C: none found)

### spawn:iceZone  (31 lines; C: none found)

### m:deflectDamage  (31 lines; C: none found)

### mobs:statusInvincible  (31 lines; C: none found)

### level:code#11  (31 lines; C: none found)

### level:if#1  (31 lines; C: if())

### level:build#42  (31 lines; C: none found)

### mob:laserSpear  (30 lines; C: moblaserSpear())

### level:code#2  (30 lines; C: none found)

### level:overlay#7  (30 lines; C: none found)

### level:code#12  (29 lines; C: none found)

### level:overlay#13  (29 lines; C: none found)

### b:dronePickUp  (28 lines; C: none found)

### mob:aimNose  (28 lines; C: none found)

### mob:laserSword  (28 lines; C: none found)

### mob:spawnBabies  (28 lines; C: none found)

### engine:stopTunneling  (28 lines; C: none found)

### level:build#1  (28 lines; C: none found)

### level:code#23  (28 lines; C: none found)

### localLevel:rebuild  (28 lines; C: none found)

### save:copy  (28 lines; C: none found)

### b:solitonSparks  (27 lines; C: none found)

### level:code#19  (27 lines; C: none found)

### index:render  (26 lines; C: none found)

### mob:sneakDraw  (26 lines; C: none found)

### level:watchOneWay  (26 lines; C: none found)

### level:pushRiders  (26 lines; C: none found)

### level:code#10  (26 lines; C: none found)

### level:build#19  (26 lines; C: none found)

### level:code#17  (26 lines; C: none found)

### level:code#24  (26 lines; C: none found)

### localLevel:program  (26 lines; C: none found)

### localLevel:readOnly  (26 lines; C: none found)

### m:unstuck  (25 lines; C: none found)

### level:stretch  (25 lines; C: none found)

### level:overlay#8  (25 lines; C: none found)

### level:code#6  (25 lines; C: none found)

### level:code#7  (25 lines; C: none found)

### level:linkCode  (25 lines; C: none found)

### level:overlay#20  (25 lines; C: none found)

### tech:aperiodic tiling  (24 lines; C: none found)

### tech:Brownian ratchet  (24 lines; C: none found)

### spawn:softBossGrid  (24 lines; C: none found)

### b:circleContact  (24 lines; C: none found)

### level:build#10  (24 lines; C: none found)

### level:code#9  (24 lines; C: none found)

### level:build#20  (24 lines; C: none found)

### level:overlay#14  (24 lines; C: none found)

### level:code#15  (24 lines; C: none found)

### tech:regular tiling  (23 lines; C: none found)

### spawn:mobAtPosition  (23 lines; C: none found)

### b:precisionStrike  (23 lines; C: none found)

### simulation:warmShaders  (23 lines; C: none found)

### index:if#24  (23 lines; C: if())

### level:build  (23 lines; C: none found)

### level:build#28  (23 lines; C: none found)

### localLevel:build  (23 lines; C: none found)

### tech:plasma ring  (22 lines; C: none found)

### b:if  (22 lines; C: if())

### level:loadMoreLevels  (22 lines; C: none found)

### level:build#8  (22 lines; C: none found)

### level:code#20  (22 lines; C: none found)

### level:code#22  (22 lines; C: none found)

### tech:stress-energy tensor  (21 lines; C: none found)

### tech:mass hyperboloid  (21 lines; C: none found)

### tech:flechettes  (21 lines; C: none found)

### spawn:snakeTail  (21 lines; C: none found)

### b:queueHarpoons  (21 lines; C: none found)

### powerUps:runDelayedSpawn  (21 lines; C: none found)

### mob:dodgeAround  (21 lines; C: none found)

### mob:swordWaiting  (21 lines; C: none found)

### mob:stingerBeam  (21 lines; C: none found)

### level:collectTransfers  (21 lines; C: none found)

### level:dragHandle  (21 lines; C: none found)

### level:setPoints  (21 lines; C: none found)

### level:for#3  (21 lines; C: for())

### level:overlay#18  (21 lines; C: none found)

### tech:hyperpolarisation  (20 lines; C: none found)

### tech:double beta decay  (20 lines; C: none found)

### tech:self-locating uncertainty  (20 lines; C: none found)

### tech:localization  (20 lines; C: none found)

### tech:semi-automatic  (20 lines; C: none found)

### tech:transverse  (20 lines; C: none found)

### tech:cold plasma  (20 lines; C: none found)

### tech:ground wire  (20 lines; C: none found)

### tech:beam splitter  (20 lines; C: none found)

### m:groupThrowGather  (20 lines; C: none found)

### mob:hop  (20 lines; C: none found)

### level:code#8  (20 lines; C: none found)

### localLevel:loadFiles  (20 lines; C: none found)

### tech:fatigue  (19 lines; C: none found)

### tech:soliton  (19 lines; C: none found)

### tech:electronvolt  (19 lines; C: none found)

### tech:Hawking radiation  (19 lines; C: none found)

### tech:Stereo Madness  (19 lines; C: none found)

### tech:diamagnetism  (19 lines; C: none found)

### b:droneSeekPowerUps  (19 lines; C: none found)

### mob:flyTowardPlayer  (19 lines; C: none found)

### level:build#5  (19 lines; C: none found)

### level:code#16  (19 lines; C: none found)

### localLevel:unbuild  (19 lines; C: none found)

### tech:ghost particle  (18 lines; C: none found)

### tech:baryon  (18 lines; C: none found)

### tech:impulse  (18 lines; C: none found)

### tech:adhesive  (18 lines; C: none found)

### tech:Marangoni effect  (18 lines; C: none found)

### tech:laminar flow  (18 lines; C: none found)

### tech:ray  (18 lines; C: none found)

### tech:electric potential  (18 lines; C: none found)

### tech:commensalism  (18 lines; C: none found)

### tech:spaghettification  (18 lines; C: none found)

### tech:Einstein-Rosen bridge  (18 lines; C: none found)

### tech:quantum foam  (18 lines; C: none found)

### tech:rotation matrix  (18 lines; C: none found)

### m:growPrintedBlock  (18 lines; C: none found)

### mob:thrustTowardPlayer  (18 lines; C: none found)

### level:delay  (18 lines; C: none found)

### localLevel:layerElement  (18 lines; C: none found)

### localLevel:withTyped  (18 lines; C: none found)

### tech:observer effect  (17 lines; C: none found)

### tech:outlier  (17 lines; C: none found)

### tech:galactic halo  (17 lines; C: none found)

### tech:positive feedback  (17 lines; C: none found)

### tech:fine-tuned universe  (17 lines; C: none found)

### spawn:connectSoftGrid  (17 lines; C: none found)

### m:freezeTime  (17 lines; C: none found)

### m:solidifyThrownBlock  (17 lines; C: none found)

### powerUps:spawnTechPowerUps  (17 lines; C: none found)

### level:marker  (17 lines; C: none found)

### level:overlay#12  (17 lines; C: none found)

### level:build#22  (17 lines; C: none found)

### level:code#25  (17 lines; C: none found)

### localLevel:runCodeLayer  (17 lines; C: none found)

### save:diff  (17 lines; C: none found)

### tech:crystal lattice  (16 lines; C: none found)

### techDesc:localization  (16 lines; C: none found)

### tech:van der Waals force  (16 lines; C: none found)

### tech:qubit  (16 lines; C: none found)

### b:queueSuperBalls  (16 lines; C: none found)

### b:droneLockOnMob  (16 lines; C: none found)

### index:move  (16 lines; C: none found)

### level:pushBody  (16 lines; C: none found)

### level:build#3  (16 lines; C: none found)

### level:build#6  (16 lines; C: none found)

### level:build#14  (16 lines; C: none found)

### localLevel:applySettings  (16 lines; C: none found)

### localLevel:codeGlobals  (16 lines; C: none found)

### save:runtimeState  (16 lines; C: none found)

### save:state  (16 lines; C: none found)

### tech:optimization  (15 lines; C: none found)

### tech:quantum state  (15 lines; C: none found)

### tech:interference  (15 lines; C: none found)

### tech:crystallography  (15 lines; C: none found)

### b:for  (15 lines; C: for())

### level:decoration  (15 lines; C: none found)

### level:centroid  (15 lines; C: none found)

### level:build#4  (15 lines; C: none found)

### level:code#4  (15 lines; C: none found)

### level:build#12  (15 lines; C: none found)

### level:contains#5  (15 lines; C: none found)

### localLevel:codeParts  (15 lines; C: none found)

### localLevel:renameCode  (15 lines; C: none found)

### localLevel:communityLevel  (15 lines; C: none found)

### save:autosave  (15 lines; C: none found)

### matter:edgeFraction  (15 lines; C: none found)

### b:incendiaryFlea  (14 lines; C: none found)

### b:incendiaryNail  (14 lines; C: none found)

### simulation:runPendingAction  (14 lines; C: none found)

### mob:healthBar5  (14 lines; C: none found)

### mob:pushAway  (14 lines; C: none found)

### level:portalExtent  (14 lines; C: none found)

### level:rect  (14 lines; C: none found)

### level:summary  (14 lines; C: none found)

### level:code#3  (14 lines; C: none found)

### level:build#11  (14 lines; C: none found)

### level:overlay#11  (14 lines; C: none found)

### level:setCircle  (14 lines; C: none found)

### level:build#40  (14 lines; C: none found)

### localLevel:made  (14 lines; C: none found)

### localLevel:if  (14 lines; C: if())

### b:setBotsIntangible  (13 lines; C: none found)

### index:setFpsCap  (13 lines; C: none found)

### index:place  (13 lines; C: none found)

### lore:pickVoice  (13 lines; C: none found)

### mob:swordGrow  (13 lines; C: none found)

### level:setMapPart  (13 lines; C: none found)

### level:portalExitSettings  (13 lines; C: none found)

### level:area  (13 lines; C: none found)

### level:build#7  (13 lines; C: none found)

### level:overlay#5  (13 lines; C: none found)

### level:build#39  (13 lines; C: none found)

### localLevel:withoutCode  (13 lines; C: none found)

### localLevel:exportLines  (13 lines; C: none found)

### save:renameTech  (13 lines; C: none found)

### save:nestedProps  (13 lines; C: none found)

### save:updateContinueButton  (13 lines; C: none found)

### techDesc:soliton  (12 lines; C: none found)

### m:growThrownBlock  (12 lines; C: none found)

### b:refundMutualism  (12 lines; C: none found)

### b:solitonReady  (12 lines; C: none found)

### powerUps:anyTechText  (12 lines; C: none found)

### mobs:initializeInvulnerability  (12 lines; C: none found)

### level:cleared  (12 lines; C: none found)

### level:portalExitVelocity  (12 lines; C: none found)

### level:overlay#9  (12 lines; C: none found)

### level:dragHandle#3  (12 lines; C: none found)

### level:dragHandle#5  (12 lines; C: none found)

### localLevel:finishElements  (12 lines; C: none found)

### localLevel:codeProblem  (12 lines; C: none found)

### localLevel:removeSpawned  (12 lines; C: none found)

### localLevel:linkInputs  (12 lines; C: none found)

### spawn:afterDelay  (11 lines; C: none found)

### m:ledgeAssist  (11 lines; C: none found)

### b:spendAmmo  (11 lines; C: none found)

### b:enlarge  (11 lines; C: none found)

### b:incendiaryWorm  (11 lines; C: none found)

### index:thumbnail  (11 lines; C: none found)

### mob:effect  (11 lines; C: none found)

### mob:seePlayerForStrike  (11 lines; C: none found)

### level:handles  (11 lines; C: none found)

### level:build#2  (11 lines; C: none found)

### level:build#17  (11 lines; C: none found)

### level:effectOptions  (11 lines; C: none found)

### level:build#23  (11 lines; C: none found)

### level:build#25  (11 lines; C: none found)

### level:build#37  (11 lines; C: none found)

### localLevel:writtenRuntime  (11 lines; C: none found)

### localLevel:typeCode  (11 lines; C: none found)

### localLevel:editedRefs  (11 lines; C: none found)

### save:assign  (11 lines; C: none found)

### matter:tolerance  (11 lines; C: none found)

### spawn:springLegs  (10 lines; C: none found)

### m:mapDepth  (10 lines; C: none found)

### b:delayedExplosions  (10 lines; C: none found)

### mob:sneakVanish  (10 lines; C: none found)

### mob:sneakRecover  (10 lines; C: none found)

### mob:drawPhaseOutline  (10 lines; C: none found)

### level:boundsOf  (10 lines; C: none found)

### level:regularPoints  (10 lines; C: none found)

### level:dragHandle#1  (10 lines; C: none found)

### level:build#15  (10 lines; C: none found)

### level:build#24  (10 lines; C: none found)

### level:move#4  (10 lines; C: none found)

### level:dragHandle#6  (10 lines; C: none found)

### level:overlay#17  (10 lines; C: none found)

### level:build#30  (10 lines; C: none found)

### level:code#21  (10 lines; C: none found)

### level:contains#7  (10 lines; C: none found)

### level:dragHandle#12  (10 lines; C: none found)

### localLevel:blank  (10 lines; C: none found)

### localLevel:bezierToPath  (10 lines; C: none found)

### localLevel:sectionsOf  (10 lines; C: none found)

### localLevel:sectionsText  (10 lines; C: none found)

### save:revive  (10 lines; C: none found)

### save:props  (10 lines; C: none found)

### spawn:higherTierMobAtLevelStart  (9 lines; C: none found)

### level:portalBringDarkMatter  (9 lines; C: none found)

### level:rotate  (9 lines; C: none found)

### level:fillDefaults  (9 lines; C: none found)

### level:isInside  (9 lines; C: none found)

### level:polygonArea  (9 lines; C: none found)

### level:overlay  (9 lines; C: none found)

### level:code#5  (9 lines; C: none found)

### level:build#13  (9 lines; C: none found)

### level:build#16  (9 lines; C: none found)

### level:setPoints#1  (9 lines; C: none found)

### level:build#31  (9 lines; C: none found)

### level:build#32  (9 lines; C: none found)

### level:build#33  (9 lines; C: none found)

### level:overlay#21  (9 lines; C: none found)

### localLevel:normalizeTyped  (9 lines; C: none found)

### localLevel:normalizeEdited  (9 lines; C: none found)

### localLevel:trackEphemera  (9 lines; C: none found)

### localLevel:linkState  (9 lines; C: none found)

### localLevel:inBuildOrder  (9 lines; C: none found)

### matter:installRayAny  (9 lines; C: none found)

### matter:part#2  (9 lines; C: none found)

### techDesc:optimization  (8 lines; C: none found)

### spawn:fixInPlace  (8 lines; C: none found)

### b:muzzleCheck  (8 lines; C: none found)

### powerUps:extraBotChoice  (8 lines; C: none found)

### mob:sneakCloak  (8 lines; C: none found)

### level:parsePath  (8 lines; C: none found)

### level:move#3  (8 lines; C: none found)

### level:overlay#10  (8 lines; C: none found)

### level:rotate#6  (8 lines; C: none found)

### level:build#26  (8 lines; C: none found)

### level:rotate#8  (8 lines; C: none found)

### level:dragHandle#10  (8 lines; C: none found)

### localLevel:fallHeight  (8 lines; C: none found)

### localLevel:freeName  (8 lines; C: none found)

### localLevel:pieceProblem  (8 lines; C: none found)

### save:storedSave  (8 lines; C: none found)

### save:importFromBox  (8 lines; C: none found)

### save:timeAgo  (8 lines; C: none found)

### spawn:allowedPickList  (7 lines; C: none found)

### b:followingNeedleSlot  (7 lines; C: none found)

### index:lineOfSight  (7 lines; C: none found)

### index:update  (7 lines; C: none found)

### level:randomLevelPool  (7 lines; C: none found)

### level:tidyLinks  (7 lines; C: none found)

### level:bounds  (7 lines; C: none found)

### level:contains  (7 lines; C: none found)

### level:rotatePoint  (7 lines; C: none found)

### level:pivot  (7 lines; C: none found)

### level:flip  (7 lines; C: none found)

### level:flipEnds  (7 lines; C: none found)

### level:define  (7 lines; C: none found)

### level:outlineShape  (7 lines; C: none found)

### level:outlinePoints#1  (7 lines; C: none found)

### level:dragHandle#4  (7 lines; C: none found)

### level:overlay#15  (7 lines; C: none found)

### level:build#27  (7 lines; C: none found)

### level:checkPoints#1  (7 lines; C: none found)

### level:textBox  (7 lines; C: none found)

### level:flip#12  (7 lines; C: none found)

### level:bounds#7  (7 lines; C: none found)

### localLevel:exportElement  (7 lines; C: none found)

### localLevel:levelCodeLines  (7 lines; C: none found)

### matter:length  (7 lines; C: none found)

### matter:ray  (7 lines; C: none found)

### techDesc:self-locating uncertainty  (6 lines; C: none found)

### techDesc:electronvolt  (6 lines; C: none found)

### techDesc:cold plasma  (6 lines; C: none found)

### spawn:higherTierMobPick  (6 lines; C: none found)

### m:healthBarWidth  (6 lines; C: none found)

### b:laminarPush  (6 lines; C: none found)

### powerUps:card  (6 lines; C: none found)

### index:lock  (6 lines; C: none found)

### index:chip  (6 lines; C: none found)

### index:zoneUnder  (6 lines; C: none found)

### level:load  (6 lines; C: none found)

### level:unionBounds  (6 lines; C: none found)

### level:move  (6 lines; C: none found)

### level:orbit  (6 lines; C: none found)

### level:matterBody  (6 lines; C: none found)

### level:contains#1  (6 lines; C: none found)

### level:flip#9  (6 lines; C: none found)

### level:rotate#7  (6 lines; C: none found)

### level:preset  (6 lines; C: none found)

### level:bounds#5  (6 lines; C: none found)

### level:contains#6  (6 lines; C: none found)

### level:flip#13  (6 lines; C: none found)

### level:pointA  (6 lines; C: none found)

### level:move#5  (6 lines; C: none found)

### level:build#38  (6 lines; C: none found)

### localLevel:add  (6 lines; C: none found)

### localLevel:nameProblem  (6 lines; C: none found)

### localLevel:unbuildAll  (6 lines; C: none found)

### localLevel:updateSplashButton  (6 lines; C: none found)

### localLevel:exportAnnouncements  (6 lines; C: none found)

### localLevel:codeFunction  (6 lines; C: none found)

### save:clearAutosave  (6 lines; C: none found)

### save:fromBase64  (6 lines; C: none found)

### techDesc:acousto-optic modulator  (5 lines; C: none found)

### spawn:tier5Mob  (5 lines; C: none found)

### spawn:removeBlock  (5 lines; C: none found)

### b:shotgunCooldown  (5 lines; C: shotgunCooldown())

### b:droneSkipsPowerUp  (5 lines; C: none found)

### powerUps:techCard  (5 lines; C: none found)

### index:setSettingCheckbox  (5 lines; C: none found)

### index:origin  (5 lines; C: none found)

### mob:isOffScreen  (5 lines; C: none found)

### level:points  (5 lines; C: none found)

### level:flipPosition  (5 lines; C: none found)

### level:pathText  (5 lines; C: none found)

### level:rotate#3  (5 lines; C: none found)

### level:rotate#4  (5 lines; C: none found)

### level:outlinePoints  (5 lines; C: none found)

### level:handles#1  (5 lines; C: none found)

### level:contains#4  (5 lines; C: none found)

### level:flip#10  (5 lines; C: none found)

### level:flip#11  (5 lines; C: none found)

### level:build#29  (5 lines; C: none found)

### level:dragHandle#9  (5 lines; C: none found)

### level:rotate#9  (5 lines; C: none found)

### localLevel:layersCode  (5 lines; C: none found)

### localLevel:constraintText  (5 lines; C: none found)

### localLevel:linkOn  (5 lines; C: none found)

### localLevel:codeLines  (5 lines; C: none found)

### localLevel:lineKey  (5 lines; C: none found)

### save:byName  (5 lines; C: none found)

### save:toBase64  (5 lines; C: none found)

### matter:part  (5 lines; C: none found)

### techDesc:positive feedback  (4 lines; C: none found)

### m:isInsideMap  (4 lines; C: none found)

### m:isJumpBuffered  (4 lines; C: none found)

### b:resetAmmoPacks  (4 lines; C: none found)

### simulation:queueAction  (4 lines; C: none found)

### index:isInPool  (4 lines; C: none found)

### index:thumbnailOfData  (4 lines; C: none found)

### mob:recoil  (4 lines; C: none found)

### level:refKeys  (4 lines; C: none found)

### level:isRefTo  (4 lines; C: none found)

### level:isRotatable  (4 lines; C: none found)

### level:canFlip  (4 lines; C: none found)

### level:create  (4 lines; C: none found)

### level:isVertexEditable  (4 lines; C: none found)

### level:isOpen  (4 lines; C: none found)

### level:overlay#1  (4 lines; C: none found)

### level:rotate#2  (4 lines; C: none found)

### level:flip#5  (4 lines; C: none found)

### level:flip#6  (4 lines; C: none found)

### level:build#9  (4 lines; C: none found)

### level:bounds#2  (4 lines; C: none found)

### level:flip#7  (4 lines; C: none found)

### level:turned  (4 lines; C: none found)

### level:rotate#5  (4 lines; C: none found)

### level:flip#8  (4 lines; C: none found)

### level:axes  (4 lines; C: none found)

### level:handles#2  (4 lines; C: none found)

### level:if  (4 lines; C: if())

### level:handles#3  (4 lines; C: none found)

### level:build#34  (4 lines; C: none found)

### level:grabHandle  (4 lines; C: none found)

### level:dragHandle#11  (4 lines; C: none found)

### localLevel:isWrittenLevel  (4 lines; C: none found)

### localLevel:indexElements  (4 lines; C: none found)

### localLevel:editedFunction  (4 lines; C: none found)

### localLevel:analysisText  (4 lines; C: none found)

### save:captureBaseline  (4 lines; C: none found)

### save:continueRun  (4 lines; C: none found)

### save:isRewindable  (4 lines; C: none found)

### matter:partBounds  (4 lines; C: none found)

### techDesc:observer effect  (3 lines; C: none found)

### techDesc:qubit  (3 lines; C: none found)

### techDesc:semi-automatic  (3 lines; C: none found)

### spawn:fasterMobs  (3 lines; C: none found)

### spawn:fasterBoss  (3 lines; C: none found)

### spawn:isPacifistStarters  (3 lines; C: none found)

### spawn:randomMobAt  (3 lines; C: none found)

### spawn:jellyBoss2  (3 lines; C: none found)

### spawn:jellyBoss4  (3 lines; C: none found)

### m:isMapAt  (3 lines; C: none found)

### m:canRewindDamage  (3 lines; C: none found)

### m:addEnergy  (3 lines; C: none found)

### m:holdingMass  (3 lines; C: none found)

### m:throwSpeed  (3 lines; C: none found)

### b:isFreeShot  (3 lines; C: none found)

### b:explosionKnockback  (3 lines; C: none found)

### b:bubbles  (3 lines; C: none found)

### b:shotCount  (3 lines; C: none found)

### b:slowBotScale  (3 lines; C: none found)

### powerUps:blurClass  (3 lines; C: none found)

### powerUps:botTechText  (3 lines; C: none found)

### powerUps:resumeDelayedSpawns  (3 lines; C: none found)

### simulation:resumePendingActions  (3 lines; C: none found)

### mobs:isPacifist  (3 lines; C: none found)

### index:wantsLock  (3 lines; C: none found)

### index:unlock  (3 lines; C: none found)

### index:zone  (3 lines; C: none found)

### index:header  (3 lines; C: none found)

### index:clearTargets  (3 lines; C: none found)

### mob:playerTarget  (3 lines; C: none found)

### mob:isOnGround  (3 lines; C: none found)

### level:localLevels  (3 lines; C: none found)

### level:decorationWrap  (3 lines; C: none found)

### level:orLinkProp  (3 lines; C: none found)

### level:position  (3 lines; C: none found)

### level:nameOf  (3 lines; C: none found)

### level:shapeGeometry  (3 lines; C: none found)

### level:unfinished  (3 lines; C: none found)

### level:isHeld  (3 lines; C: none found)

### level:center  (3 lines; C: none found)

### level:args  (3 lines; C: none found)

### level:overlay#3  (3 lines; C: none found)

### level:overlay#4  (3 lines; C: none found)

### level:overlay#6  (3 lines; C: none found)

### level:build#35  (3 lines; C: none found)

### level:build#36  (3 lines; C: none found)

### localLevel:find  (3 lines; C: none found)

### localLevel:copy  (3 lines; C: none found)

### localLevel:isValidName  (3 lines; C: none found)

### localLevel:isNameFree  (3 lines; C: none found)

### localLevel:isShared  (3 lines; C: none found)

### localLevel:addsResearch  (3 lines; C: none found)

### localLevel:hasCode  (3 lines; C: none found)

### localLevel:codeText  (3 lines; C: none found)

### localLevel:codeHas  (3 lines; C: none found)

### localLevel:codeDraws  (3 lines; C: none found)

### localLevel:codeFlags  (3 lines; C: none found)

### localLevel:mark  (3 lines; C: none found)

### localLevel:safeHtml  (3 lines; C: none found)

### localLevel:layer  (3 lines; C: none found)

### localLevel:functionName  (3 lines; C: none found)

### localLevel:dataLine  (3 lines; C: none found)

### save:pick  (3 lines; C: none found)

### save:fileName  (3 lines; C: none found)

### matter:vertices  (3 lines; C: none found)

### matter:bounds  (3 lines; C: none found)

### matter:vertices#1  (3 lines; C: none found)

### matter:edgeMaxY  (3 lines; C: none found)

### techDesc:hyperpolarisation  (2 lines; C: none found)

### techDesc:regular tiling  (2 lines; C: none found)

### techDesc:aperiodic tiling  (2 lines; C: none found)

### techDesc:crystal lattice  (2 lines; C: none found)

### techDesc:ghost particle  (2 lines; C: none found)

### techDesc:baryon  (2 lines; C: none found)

### techDesc:stress-energy tensor  (2 lines; C: none found)

### techDesc:mass hyperboloid  (2 lines; C: none found)

### techDesc:Brownian ratchet  (2 lines; C: none found)

### techDesc:quantum state  (2 lines; C: none found)

### techDesc:van der Waals force  (2 lines; C: none found)

### techDesc:interference  (2 lines; C: none found)

### techDesc:crystallography  (2 lines; C: none found)

### techDesc:flechettes  (2 lines; C: none found)

### techDesc:transverse  (2 lines; C: none found)

### techDesc:commensalism  (2 lines; C: none found)

### techDesc:beam splitter  (2 lines; C: none found)

### techDesc:Einstein-Rosen bridge  (2 lines; C: none found)

### techDesc:quantum foam  (2 lines; C: none found)

### level:dragHandle#8  (2 lines; C: none found)

### level:move#6  (2 lines; C: none found)

### matter:bodyContainsPoint  (2 lines; C: none found)

### matter:startPart  (2 lines; C: none found)

### matter:partContainsPointStrict  (2 lines; C: none found)

### matter:rayBounds  (2 lines; C: none found)

### matter:body  (2 lines; C: none found)

### matter:startPart#1  (2 lines; C: none found)

### matter:rayDy  (2 lines; C: none found)

### matter:startPart#2  (2 lines; C: none found)

### matter:denominator  (2 lines; C: none found)

### techDesc:outlier  (1 lines; C: none found)

### techDesc:double beta decay  (1 lines; C: none found)

### techDesc:galactic halo  (1 lines; C: none found)

### techDesc:fine-tuned universe  (1 lines; C: none found)

### techDesc:fatigue  (1 lines; C: none found)

### techDesc:impulse  (1 lines; C: none found)

### techDesc:adhesive  (1 lines; C: none found)

### techDesc:Marangoni effect  (1 lines; C: none found)

### techDesc:laminar flow  (1 lines; C: none found)

### techDesc:ray  (1 lines; C: none found)

### techDesc:exchange operator  (1 lines; C: none found)

### techDesc:electric potential  (1 lines; C: none found)

### techDesc:plasma ring  (1 lines; C: none found)

### techDesc:spaghettification  (1 lines; C: none found)

### techDesc:Hawking radiation  (1 lines; C: none found)

### techDesc:ground wire  (1 lines; C: none found)

### techDesc:8-bit  (1 lines; C: none found)

### techDesc:Stereo Madness  (1 lines; C: none found)

### techDesc:diamagnetism  (1 lines; C: none found)

### techDesc:rotation matrix  (1 lines; C: none found)

### b:fireNone  (1 lines; C: none found)

### level:dragHandle#2  (1 lines; C: none found)

### level:bounds#3  (1 lines; C: none found)

### level:contains#2  (1 lines; C: none found)

### level:bounds#4  (1 lines; C: none found)

### level:contains#3  (1 lines; C: none found)

### level:dragHandle#7  (1 lines; C: none found)

### level:bounds#6  (1 lines; C: none found)

### level:contains#8  (1 lines; C: none found)

### level:overlay#19  (1 lines; C: none found)

### localLevel:close  (1 lines; C: none found)

### matter:Bounds  (1 lines; C: none found)

### matter:Bodies  (1 lines; C: none found)

### matter:Collision  (1 lines; C: none found)

### matter:Vertices  (1 lines; C: none found)

### matter:b  (1 lines; C: none found)

### matter:edgeDx  (1 lines; C: none found)

### matter:edgeDy  (1 lines; C: none found)

### matter:pointDx  (1 lines; C: none found)

### matter:pointDy  (1 lines; C: none found)

### matter:cross  (1 lines; C: none found)

### matter:dx  (1 lines; C: none found)

### matter:dy  (1 lines; C: none found)

### matter:rayMinX  (1 lines; C: none found)

### matter:rayMaxX  (1 lines; C: none found)

### matter:rayMinY  (1 lines; C: none found)

### matter:rayMaxY  (1 lines; C: none found)

### matter:rayDx  (1 lines; C: none found)

### matter:body#2  (1 lines; C: none found)

### matter:part#3  (1 lines; C: none found)

### matter:b#5  (1 lines; C: none found)

### matter:edgeMinX  (1 lines; C: none found)

### matter:edgeMaxX  (1 lines; C: none found)

### matter:edgeMinY  (1 lines; C: none found)

### matter:edgeDx#1  (1 lines; C: none found)

### matter:edgeDy#1  (1 lines; C: none found)

### matter:offsetY  (1 lines; C: none found)

### matter:offsetX  (1 lines; C: none found)

### matter:rayFraction  (1 lines; C: none found)

## REMOVED (50)

### b:extruder  (80 lines; C: bextruder())

### b:fireNotMove  (13 lines; C: bfireNotMove())

### b:plasma  (224 lines; C: bplasma())

### b:removeConsBB  (13 lines; C: bremoveConsBB())

### index:pointerUnlock  (9 lines; C: none found)

### index:reset#2  (21 lines; C: techreset())

### index:shareURL  (46 lines; C: none found)

### level:HVAC  (44 lines; C: levelHVAC())

### level:aerie  (214 lines; C: levelaerie())

### level:corridor  (219 lines; C: levelcorridor())

### level:factory  (252 lines; C: levelfactory())

### level:final  (85 lines; C: levelfinal())

### level:flocculation  (221 lines; C: levelflocculation())

### level:furnace  (232 lines; C: levelfurnace())

### level:gravitron  (306 lines; C: levelgravitron())

### level:highrise  (226 lines; C: levelhighrise())

### level:initial  (212 lines; C: levelinitial())

### level:interferometer  (439 lines; C: levelinterferometer())

### level:labs  (985 lines; C: levellabs())

### level:lock  (186 lines; C: levellock())

### level:null  (90 lines; C: levelnull())

### level:office  (183 lines; C: leveloffice())

### level:pavilion  (139 lines; C: levelpavilion())

### level:reactor  (129 lines; C: levelreactor())

### level:reservoir  (264 lines; C: levelreservoir())

### level:rooftops  (182 lines; C: levelrooftops())

### level:satellite  (151 lines; C: levelsatellite())

### level:sewers  (161 lines; C: levelsewers())

### level:skyscrapers  (135 lines; C: levelskyscrapers())

### level:substructure  (169 lines; C: levelsubstructure())

### level:subway  (869 lines; C: levelsubway())

### level:superstructure  (194 lines; C: levelsuperstructure())

### level:template  (18 lines; C: none found)

### level:testChamber  (225 lines; C: leveltestChamber())

### level:testing  (76 lines; C: leveltesting())

### level:towers  (265 lines; C: leveltowers())

### level:warehouse  (310 lines; C: levelwarehouse())

### simulation:startGame  (342 lines; C: simulationstartGame())

### tech:extruder  (24 lines; C: techList "extruder")

### tech:frequency  (26 lines; C: techList "frequency")

### tech:kinetic bombardment  (17 lines; C: techList "kinetic bombardment")

### tech:metamaterial absorber  (18 lines; C: techList "metamaterial absorber")

### tech:phonon  (37 lines; C: techList "phonon")

### tech:van der Waals  (15 lines; C: techList "van der Waals")

### techDesc:extruder  (1 lines; C: none found)

### techDesc:frequency  (1 lines; C: none found)

### techDesc:kinetic bombardment  (1 lines; C: none found)

### techDesc:metamaterial absorber  (2 lines; C: none found)

### techDesc:phonon  (1 lines; C: none found)

### techDesc:van der Waals  (2 lines; C: none found)
