getUrlVars = () => ({});   // the harness params (?r=, &every=) must not open the experiment menu: build.reset runs startGame and leaves a second player in the world
window.S = { done: false };
const TIER0 = JSON.parse(JSON.stringify(spawn.tier)), BOSS0 = JSON.parse(JSON.stringify(spawn.bossTier));   // before anything shuffles them
const LV = location.hash.slice(1).split('&')[0] || 'factory'; window.EVERY = +((location.hash.match(/&every=(\d+)/) || [])[1] || 0); window.PAIRIDS = (location.hash.split('&ids=')[1] || '').split('&')[0].split(',').filter(Boolean).map(Number); if (!PAIRIDS.length) window.PAIRIDS = null;
window.PREC = +((location.hash.match(/&prec=(\d+)/) || [])[1] || 0); const r = (v, d = 3) => PREC ? v : +v.toFixed(d);
setTimeout(() => {
  if (LV !== 'initial') level.initial = () => { level.setPosToSpawn(0, -50); spawn.mapRect(-1000, 0, 2000, 100); };   // an empty first level: no timers left over
  simulation.startGame();
  setTimeout(() => {
    S.diff = [simulation.difficultyMode, simulation.difficulty, level.levelsCleared, simulation.cycle, m.cycle];
    simulation.isHorizontalFlipped = false; simulation.cycle = 600; m.cycle = 600;   // as if the level were the first frame
    spawn.tier = JSON.parse(JSON.stringify(TIER0)); spawn.bossTier = JSON.parse(JSON.stringify(BOSS0));
    Math.initialSeed = "probe413"; Math.seed = Math.abs(Math.hash(Math.initialSeed)); spawn.setMobTypeSpawnOrder();   // one seed, as the C probe
    S.pick = spawn.pickList.slice(); S.order = spawn.mobTypeSpawnOrder.slice();
    const orig = level[LV]; S.built = false; level[LV] = function () { Matter.Composite.remove(engine.world, player); m.spawn(); /* a fresh player: its parts carry no rounding from the empty first level (turn 416) */ S.buildCycle = simulation.cycle; cmpReseed(); m.transX = 0; m.transY = 0; simulation.edgeZoomOutSmooth = 1; simulation.mouseInGame.x = 0; simulation.mouseInGame.y = 0; /* the camera from a known state: the empty first level's frames moved them (turn 452) */ simulation.ephemera = simulation.ephemera.filter(e => e.name !== 'zoom'); /* turn 468: the first level's own zoomTransition ephemera (initial: the real one, 1000 to 1600) is still running after a wall-clock number of frames; the C probe has none, and the camera (so mouseInGame, the drones' target) differed run to run */ const r = orig.apply(this, arguments); S.built = true; { const HK = (location.hash.match(/&hook=([A-Za-z0-9+\/=_-]+)/) || [])[1]; if (HK) (0, eval)(atob(HK.replace(/-/g, '+').replace(/_/g, '/'))); }   /* turn 468: &hook=<base64url JS>, run once after the build (a debugging probe) */ { const CP = +((location.hash.match(/&cpart=(\d+)/) || [])[1] || 0); if (CP) { const q = Matter.Composite.allBodies(engine.world).find(b => b.id === CP); S.cpart = q && { pos: [q.position.x, q.position.y], angle: q.angle, parts: q.parts.slice(1).map(p => [p.position.x, p.position.y, p.mass, p.area, p.vertices.map(v => [v.x, v.y])]) }; } } return r; };
    level.levelsCleared = 1; level.updateDifficulty(); S.boss = []; for (const t of spawn.bossTier) for (const n of t) { const f = spawn[n]; spawn[n] = function () { S.boss.push(n); return f.apply(this, arguments); }; } level.levels = Array(20).fill(LV); level.onLevel = 0;
    if (!/&rtime=1/.test(location.hash)) {   /* (turn 423) timers on game time, as the C runs them: the clock gains 1000/60 ms
         before each frame, then every due timer fires, earliest first, ties by order; headless frames are far slower than
         real time, so wall-clock timers fired after a few frames (warehouse's orbitals at frame 2 instead of 6) */
      const RT = window.setTimeout, RC = window.clearTimeout; let clock = 0, seq = 0; const Q = new Map();
      window.setTimeout = (fn, ms = 0, ...a) => { const id = ++seq; Q.set(id, { fn, at: clock + (+ms || 0), seq: id, a }); return id; };
      window.clearTimeout = id => { Q.delete(id); };
      window.__realSetTimeout = RT; window.__realClearTimeout = RC;
      const C0 = window.cycle;
      window.cycle = function () {
        /* turn 468: one Date.now() for this wrapper and index.js's cycle(): they read it apart, and when only the second saw
         * the frame due, a game frame ran without the timers (initial's first sneaker at frame 121 once in six runs) */
        const NOW = Date.now(), DN = Date.now; Date.now = () => NOW; try {
        const elapsed = NOW - simulation.then;
        if (!simulation.paused && elapsed > simulation.fpsInterval) {
          clock += 1000 / 60;
          if (S.built) { S.fr = (S.fr || 0) + 1; const MT = +((location.hash.match(/&mine=(\d+)/) || [])[1] || -1);   /* turn 430: the boss's laserMine before step MT */
            if (S.fr === MT) mob.find(x => x.laserMine).laserMine(player.position.x + 300, player.position.y - 300);
            { const BT = (location.hash.match(/&bots=([\w,-]+)/) || [])[1], BA = +((location.hash.match(/&botat=(\d+)/) || [])[1] || 1);   /* turn 451: tech.giveTech(each) before step BA */
              if (BT && S.fr === BA) { const MB = (location.hash.match(/&mobat=(\w+)/) || [])[1]; if (MB) spawn[MB](player.position.x + 350, player.position.y - 100); for (const n of BT.split(',')) if (n !== 'none') tech.giveTech(n); } }   /* (m.angle pinned: the camera is not exact before frame 300) */
            { const GN = (location.hash.match(/&gun=(-?\d+)/) || [])[1], GA = +((location.hash.match(/&gunat=(\d+)/) || [])[1] || 1);   /* turn 467: &gun=G&gunat=T: b.giveGuns(G, 1000), a mob 350 right and 100 up (&mobat), fire held and the aim pinned before step T */
              if (GN !== undefined && S.fr === GA) { const MB = (location.hash.match(/&mobat=(\w+)/) || [])[1]; if (MB) spawn[MB](player.position.x + 350, player.position.y - 100); b.giveGuns(+GN, 1000); input.fire = true; const PIN = Math.atan2(-100, 350), ol = m.look; m.look = function () { const r = ol.apply(this, arguments); m.angle = PIN; return r; }; } }
            const SA = +((location.hash.match(/&snapat=(\d+)/) || [])[1] || -1);   /* turn 432: the mobs' AI state and m.pos before step SA */
            if (S.fr === SA) window.SNAPAT = { cyc: simulation.cycle, mpos: [m.pos.x, m.pos.y], pl: [m.yOff, m.yOffGoal, m.crouch, m.onGround, m.lastOnGroundCycle, m.hardLandCD, m.yOffWhen.stand, m.yOffWhen.crouch, m.cycle, m.hardLanding, player.velocity.y, player.force.x, player.force.y, player.position.x, player.position.y, player.positionPrev.x, player.positionPrev.y, player.frictionAir, player.mass, simulation.g], pus: powerUp.map(q => [q.id, q.name, q.frictionAir, q.timeScale, q.mass, q.force.x, q.force.y, q.position.x, q.position.y, q.positionPrev.x, q.positionPrev.y, q.isSleeping, q.collisionFilter.mask, q.cycle]), mobs: mob.map(q => [q.id, q.angle, q.seePlayerFreq, q.seePlayer.recall, q.fireDir ? [q.fireDir.x, q.fireDir.y] : null, q.seePlayer.position ? [q.seePlayer.position.x, q.seePlayer.position.y] : null, q.inertia, q.anglePrev, q.torque, q.angularVelocity, q.isShielded ? 1 : 0, q.shield ? 1 : 0, q.frictionAir]) }; }
          for (;;) { let b = null; for (const q of Q.values()) if (q.at <= clock && (!b || q.at < b.at || (q.at === b.at && q.seq < b.seq))) b = q;
            if (!b) break; Q.delete(b.seq); b.fn(...b.a); }
        }
        return C0.apply(this, arguments);
        } finally { Date.now = DN; }
      };
    }
    m.alive = true; m.health = 1;   // turn 424: the C harness starts alive at full health (the page starts dead, and level code reads m.health: training heals)
    m.yOff = m.yOffGoal = 70; m.crouch = false;   // turn 432: the empty first level left the page standing (yOffGoal 49, yOff easing to it); the C starts from m.spawn()'s player.js:93-94 values, as the game's first level does
    simulation.clearNow = true;
    let t = -1, dedup = false;
    if (window.PAIRIDS) { const C0 = Matter.Collision.collides; S.clog = []; const PT = +((location.hash.match(/&pairt=(\d+)/) || [])[1] || 0);
      Matter.Collision.collides = function (e, tt, n) { const c = C0.apply(this, arguments);
        if (c && S.built && t + 1 === PT && ((PAIRIDS.includes(-1) && (e.parent === player || tt.parent === player)) || PAIRIDS.includes(e.parent.id) || PAIRIDS.includes(tt.parent.id)) && S.clog.length < 40) S.clog.push([t, c.bodyA.id, c.bodyB.id, c.normal.x, c.normal.y, c.depth, c.supports.map(v => [v.x, v.y, v.index]), c.bodyB.position.x, c.bodyB.position.y, c.bodyB.angle, c.bodyB.vertices.map(v => [v.x, v.y]), c.bodyB.positionImpulse.x, c.bodyB.positionImpulse.y, c.bodyB.velocity.x, c.bodyB.velocity.y, c.bodyB.angularVelocity, c.bodyA.axes.map(v => [v.x, v.y]), c.bodyB.axes.map(v => [v.x, v.y]), c.bodyA.angle, c.bodyA.position.x, c.bodyA.position.y, c.bodyA.vertices.map(v => [v.x, v.y])]);
        return c; }; }
    if (window.PAIRIDS) { const CS0 = Matter.Constraint.solve; S.ctr = []; const PT2 = +((location.hash.match(/&pairt=(\d+)/) || [])[1] || 0);
      Matter.Constraint.solve = function (c, ts) { const hit = S.built && t + 1 === PT2 && ((c.bodyA && PAIRIDS.includes(c.bodyA.id)) || (c.bodyB && PAIRIDS.includes(c.bodyB.id)));
        const r0 = CS0.apply(this, arguments);
        if (hit && S.ctr.length < 400) { const q = PAIRIDS.includes(c.bodyA && c.bodyA.id) ? c.bodyA : c.bodyB; S.ctr.push([c.id, c.bodyA ? c.bodyA.id : -1, c.bodyB ? c.bodyB.id : -1, q.position.x, q.position.y, q.positionPrev.x, q.positionPrev.y]); }
        return r0; }; }
    Matter.Events.on(engine, 'beforeUpdate', () => {   // the harness's own step: lift each body that sits exactly on an earlier one
      if (dedup || !S.built) return; dedup = true;   // the same object twice in body[] (house) is not two bodies
      const P = body.map(q => ({ x: q.position.x, y: q.position.y }));
      for (let i = 0; i < body.length; i++) { let k = 0;
        for (let j = 0; j < i; j++) if (body[j] !== body[i] && body.indexOf(body[j]) === j && P[j].x === P[i].x && P[j].y === P[i].y) k++;
        if (k) { const h = body[i].bounds.max.y - body[i].bounds.min.y; Matter.Body.setPosition(body[i], { x: body[i].position.x, y: body[i].position.y - k * (h + 3) }); } }
      window.PPRE = [player.position.x, player.position.y, player.positionPrev.x, player.positionPrev.y, player.velocity.x, player.velocity.y, player.force.x, player.force.y];
      S.pre = { body: body.map(b => [r(b.position.x), r(b.position.y), r(b.angle, 4), b.id, r(b.mass, 5), b.vertices.length]), mob: mob.map(b => [r(b.position.x), r(b.position.y), r(b.angle, 4), b.id, b.alive ? 1 : 0, r(b.radius, 2), r(b.mass, 5), b.vertices.length]), player: [r(player.position.x), r(player.position.y)], pv: player.parts.slice(1).map(q => q.vertices.map(v => [v.x, v.y])), ppos: [player.position.x, player.position.y] };
    });
    Matter.Events.on(engine, 'afterUpdate', () => {
      if (!S.built || S.done) return;
      t++;
      const snap = () => ({ t, player: [r(player.position.x), r(player.position.y)],
        body: body.map(b => [r(b.position.x), r(b.position.y), r(b.angle, 4), b.id, r(b.mass, 5), b.vertices.length]),
        mob: mob.map(b => [r(b.position.x), r(b.position.y), r(b.angle, 4), b.id, b.alive ? 1 : 0, r(b.radius, 2), r(b.mass, 5), b.vertices.length]),
        pu: powerUp.map(b => [r(b.position.x), r(b.position.y), r(b.angle, 4), b.id]), map: map.length, maps: t === 0 ? map.map(q => [r(q.bounds.min.x,1), r(q.bounds.min.y,1), r(q.bounds.max.x,1), r(q.bounds.max.y,1)]) : 0, cycle: simulation.cycle, diff: [simulation.difficultyMode, simulation.difficulty, level.levelsCleared] });
      if (window.PAIRIDS) { S.be = S.be || []; for (const q of Matter.Composite.allBodies(engine.world)) if (PAIRIDS.includes(q.id)) S.be.push([t, q.position.x, q.position.y, q.positionPrev.x, q.positionPrev.y, q.velocity.x, q.velocity.y, q.constraintImpulse.x, q.constraintImpulse.y, q.force.x, q.force.y, q.frictionAir, q.mass, q.speed, q.vertices.map(v => [v.x, v.y]), q.angle, q.anglePrev, q.angularVelocity, q.speed, q.angularSpeed, q.positionImpulse.x, q.positionImpulse.y]); }
      { const PL = +((location.hash.match(/&plist=(\d+)/) || [])[1] || -9); if (t === PL) S.plist = engine.pairs.list.map(p => [p.bodyA.id, p.bodyB.id, p.isActive ? 1 : 0, p.activeContacts.length]); }
      if (t === 0 && /&mapv=1/.test(location.hash)) S.mapv = map.map(q => [q.id, q.vertices.map(v => [v.x, v.y])]);
      if (t === 0) { S.t0 = snap(); window.T0 = S.t0; }
      if (t === (+((location.hash.match(/&pairt=(\d+)/) || [])[1] || 0)) && window.PAIRIDS) S.pairs0 = engine.pairs.list.filter(p => PAIRIDS.includes(p.bodyA.parent.id) || PAIRIDS.includes(p.bodyB.parent.id) || (PAIRIDS.includes(-1) && (p.bodyA.parent === player || p.bodyB.parent === player))).map(p => [p.bodyA.id, p.bodyB.id, p.bodyA.parent.id, p.bodyB.parent.id, r(p.collision.normal.x, 4), r(p.collision.normal.y, 4), r(p.collision.depth, 4), p.collision.supports.map(v => [r(v.x), r(v.y)]), r(p.separation, 4), p.isActive ? 1 : 0, p.contactCount === undefined ? -1 : p.contactCount, p.bodyA === player || p.bodyB === player ? 'P' : (p.bodyA.parent === player ? 'A' + player.parts.indexOf(p.bodyA) : p.bodyB.parent === player ? 'B' + player.parts.indexOf(p.bodyB) : ''), p.friction, p.frictionStatic, p.restitution, p.slop, p.bodyA.friction, p.bodyB.friction, p.activeContacts.map(c => [c.vertex.x, c.vertex.y, c.normalImpulse, c.tangentImpulse, c.vertex.index, c.vertex.body.id])]); if (t === 0 && window.PAIRIDS) S.pl0 = { pos: [player.position.x, player.position.y], vel: [player.velocity.x, player.velocity.y], prev: [player.positionPrev.x, player.positionPrev.y], parts: player.parts.map(q => q.vertices.length), mass: player.mass, pre: window.PPRE };
      if (window.EVERY && t <= EVERY && t > 1 && t !== 60) S['t' + t] = snap();
      if (t === 1) S.t1 = snap();
      if (t === 60) S.t60 = snap();
      if (t === +((location.hash.match(/&frames=(\d+)/) || [])[1] || 300)) { S.t300 = snap(); S.done = true; }   /* turn 467: &frames=N lifts the 300-frame stop */
    });
  }, 800);
}, 500);
// turn 422: spy on one body: every Body.update / setVelocity / setPosition / mob do, with velocity and speed
(() => { const SPY = +((location.hash.match(/&spy=(\d+)/) || [])[1] || 0); if (!SPY) return; window.SPYLOG = [];
  const SW = ((location.hash.match(/&spyc=(\d+),(\d+)/) || []).slice(1).map(Number)); const C0 = SW.length ? SW[0] : 608, C1 = SW.length ? SW[1] : 614;   /* &spyc=a,b: the cycle window (turn 434; was 608-614) */
  const lg = (tag, b) => { if (SPYLOG.length < 400) SPYLOG.push([tag, simulation.cycle, b.position.x, b.position.y, b.positionPrev.x, b.positionPrev.y, b.velocity.x, b.velocity.y, b.speed]); };
  { const fu = Matter.Body.update; Matter.Body.update = function (b) { if (b && b.id === SPY && simulation.cycle >= C0 && simulation.cycle <= C1 && SPYLOG.length < 400) SPYLOG.push(['force<', simulation.cycle, b.force.x, b.force.y, b.position.x, b.positionPrev.x, b.mass, b.frictionAir, arguments[1], arguments[2], arguments[3]]); return fu.apply(this, arguments); }; }   /* turn 465: the force and the arguments Body.update gets */
  for (const k of ['update', 'setVelocity', 'setPosition', 'setAngularVelocity', 'applyForce']) { const f = Matter.Body[k]; Matter.Body[k] = function (b) { const r = f.apply(this, arguments); if (b && b.id === SPY && simulation.cycle >= C0 && simulation.cycle <= C1) lg(k, b); return r; }; }
  const T0 = setInterval(() => { const q = typeof mob !== 'undefined' && mob.find(x => x.id === SPY); if (!q || q.__spy) return; q.__spy = 1; const d = q.do; q.do = function () { if (simulation.cycle >= C0 && simulation.cycle <= C1) lg('do<', this); const r = d.apply(this, arguments); if (simulation.cycle >= C0 && simulation.cycle <= C1) lg('do>', this); return r; }; }, 1);
})();

// turn 422: per-iteration velocity-solve log for the PAIRIDS bodies at step pairt
(() => { const SV = (location.hash.match(/&vlog=(\d+)/) || [])[1]; if (!SV) return; const IDS = (location.hash.split('&vlog=')[1].split('&')[0]).split(',').map(Number); const PT = IDS.shift(); window.VLOG = []; let it = 0, lastT = -2;
  const R0 = Matter.Resolver.solveVelocity; Matter.Resolver.solveVelocity = function (pairs, ts) {
    const tt = (window.__T || 0); const on = S.built && tt === PT;
    if (on && lastT !== tt) { lastT = tt; it = 0; for (const q of Matter.Composite.allBodies(engine.world)) if (IDS.includes(q.id)) VLOG.push(['B', q.id, q.position.x, q.position.y, q.positionPrev.x, q.positionPrev.y, q.angle, q.anglePrev]); }
    const r = R0.apply(this, arguments);
    if (on) { it++; for (const p of pairs) if (p.isActive && (IDS.includes(p.bodyA.parent.id) || IDS.includes(p.bodyB.parent.id))) VLOG.push(['I', it, p.bodyA.id, p.bodyB.id, p.activeContacts.map(c => [c.vertex.x, c.vertex.y, c.normalImpulse, c.tangentImpulse])]); }
    return r; };
  const P0 = Matter.Resolver.preSolveVelocity; Matter.Resolver.preSolveVelocity = function (pairs) { if (S.built && (window.__T || 0) === PT) for (const p of pairs) if (p.isActive && (IDS.includes(p.bodyA.parent.id) || IDS.includes(p.bodyB.parent.id))) VLOG.push(['W', p.bodyA.id, p.bodyB.id, p.activeContacts.map(c => [c.vertex.body.id, c.vertex.index, c.normalImpulse, c.tangentImpulse])]); return P0.apply(this, arguments); };
  Matter.Events.on(engine, 'afterUpdate', () => { if (S.built) window.__T = (window.__T || 0) + 1; });
})();
// turn 422: Matter's own solveVelocity, rebuilt from its source with one log line: every contact of the pairs whose
// parent ids are in &clog2=step,idA,idB
(() => { const m = (location.hash.match(/&clog2=([\d,]+)/) || [])[1]; if (!m) return; const [ST, IA, IB] = m.split(',').map(Number); window.CL2 = [];
  let src = Matter.Resolver.solveVelocity.toString();
  src = src.replace(/\bi\._/g, 'Matter.Resolver._');
  const k = src.indexOf('var G = I * b - T * h') >= 0 ? 'var G = I * b - T * h' : 'var G=I*b-T*h';
  if (src.indexOf(k) < 0) { window.CL2 = ['NOHOOK']; return; }
  src = src.replace(k, "if ((window.__T||0) === " + ST + " && y.id === " + IA + " && m.id === " + IB + ") CL2.push([window.__IT||0, _.index, _.body.id, _.x, _.y, F, H, j, W, n, o, g.x, g.y, x.x, x.y, y.angularVelocity, m.angularVelocity, k.normalImpulse, k.tangentImpulse, y.position.x, y.position.y, m.position.x, m.position.y]); " + k);
  const f = eval('(' + src.replace(/^function\s*\(/, 'function (') + ')');
  Matter.Resolver.solveVelocity = function (pairs, ts) { if ((window.__T||0) === ST) window.__IT = (window.__IT||0) + 1; return f.call(Matter.Resolver, pairs, ts); };
  Matter.Events.on(engine, 'afterUpdate', () => { if (S.built) window.__T = (window.__T || 0) + 1; });
})();
// turn 422: &plog=step,id: the body's positionImpulse and its pairs' separations after each position pass
(() => { const m = (location.hash.match(/&plog=([\d,]+)/) || [])[1]; if (!m) return; const [ST, ID] = m.split(',').map(Number); window.PLOG = []; let T = 0, it = 0;
  Matter.Events.on(engine, 'afterUpdate', () => { if (S.built) T++; });
  const lg = (pairs) => { const b = Matter.Composite.allBodies(engine.world).find(q => q.id === ID); if (b) PLOG.push(['PI', it, b.positionImpulse.x, b.positionImpulse.y, b.totalContacts]); for (const p of pairs) if (p.isActive && (p.bodyA.parent.id === ID || p.bodyB.parent.id === ID)) PLOG.push(['PS', it, p.bodyA.id, p.bodyB.id, p.separation, p.collision.penetration.x, p.collision.penetration.y, p.collision.normal.x, p.collision.depth]); };
  const P0 = Matter.Resolver.preSolvePosition; Matter.Resolver.preSolvePosition = function (pairs) { const r = P0.apply(this, arguments); if (T === ST) { it = 0; lg(pairs); } return r; };
  const S0 = Matter.Resolver.solvePosition; Matter.Resolver.solvePosition = function (pairs, ts) { const r = S0.apply(this, arguments); if (T === ST) { it++; lg(pairs); } return r; };
})();
// turn 422: &allst=N: every non-static world body's full state after each step through N (id order)
(() => { const N = +((location.hash.match(/&allst=(\d+)/) || [])[1] || 0); if (!N) return; window.ALLST = []; let T = -1;
  Matter.Events.on(engine, 'afterUpdate', () => { if (!S.built) return; T++; if (T > N) return;
    const L = Matter.Composite.allBodies(engine.world).filter(q => !q.isStatic && q !== player).sort((a, b) => a.id - b.id);
    { const V = +((location.hash.match(/&vd=(\d+)/) || [])[1] || 0); if (V) { const q = Matter.Composite.allBodies(engine.world).find(q => q.id === V); if (q) (window.VD = window.VD || []).push([T, q.position.x, q.position.y, q.angle].concat(...q.vertices.map(v => [v.x, v.y]))); } }   /* turn 465: any body, static too */
    { const W = +((location.hash.match(/&wv=(\d+)/) || [])[1] || 0); if (W) { const q = L.find(q => q.id === W); if (q) (window.WV = window.WV || []).push([T, q.position.x, q.position.y, q.velocity.x, q.velocity.y, q.slow, q.cycle, q.dmgCoolDown, q.reflectCycle]); } }   /* turn 468: a wave packet's state */
    { const D = +((location.hash.match(/&dbgid=(\d+)/) || [])[1] || 0); if (D) { const q = L.find(q => q.id === D); if (q) (window.BV = window.BV || []).push([T, q.mass, q.inertia, q.inverseInertia, q.inverseMass, q.area, q.velocity.x, q.velocity.y, q.angularVelocity].concat(...q.vertices.map(v => [v.x, v.y]))); (window.BA = window.BA || []).push([T, q.angle, q.anglePrev].concat(...q.axes.map(v => [v.x, v.y]))); } }
    ALLST.push([T, [[0, player.position.x, player.position.y, player.positionPrev.x, player.positionPrev.y, 0, 0, 0, 0]].concat(L.map(q => [q.id, q.position.x, q.position.y, q.positionPrev.x, q.positionPrev.y, q.angle, q.anglePrev, q.positionImpulse.x, q.positionImpulse.y, q.constraintImpulse.x, q.constraintImpulse.y, q.constraintImpulse.angle]))]); });
})();

(() => { const D = +((location.hash.match(/&dbgid=(\d+)/) || [])[1] || 0); if (!D) return; window.PS = [];
  const R = Matter.Resolver, f0 = R.postSolvePosition, f1 = R.solvePosition, f2 = R.preSolvePosition;
  R.postSolvePosition = function (bodies) { const q = bodies.find(b => b.id === D); if (q) PS.push(['post', engine.timing.timestamp, q.positionImpulse.x, q.positionImpulse.y, q.position.x, q.position.y, q.vertices[0].x, q.vertices[0].y, q.velocity.x, q.velocity.y]); return f0.apply(this, arguments); };
  R.solvePosition = function (pairs) { const q = body.find(b => b.id === D); if (q && !q.__d) { const pr = pairs.find(p => p.isActive && (p.bodyA.id === D || p.bodyB.id === D)); if (pr) { q.__d = 1; PS.push(['pair', pr.bodyA.id, pr.bodyB.id, pr.collision.depth, pr.collision.normal.x, pr.collision.normal.y, pr.separation, pr.slop, q.totalContacts].concat(...q.vertices.map(v => [v.x, v.y])).concat(...pr.bodyA.vertices.map(v => [v.x, v.y])).concat(['axesA'], ...pr.bodyA.axes.map(v=>[v.x,v.y])).concat(['axesB'], ...pr.bodyB.axes.map(v=>[v.x,v.y]))); } } const r = f1.apply(this, arguments); if (q && (q.positionImpulse.x || q.positionImpulse.y)) PS.push(['solve', q.positionImpulse.x, q.positionImpulse.y]); return r; };
})();

(() => { if (!/&camlog/.test(location.hash)) return; window.CL = []; const f = simulation.camera;
  simulation.camera = function () { const r = f.apply(this, arguments); if (S.built && CL.length < 400) CL.push([simulation.cycle, m.angle, m.transX, m.transY, simulation.edgeZoomOutSmooth, simulation.mouseInGame.x, simulation.mouseInGame.y, m.pos.x, m.pos.y, simulation.mouse.x, simulation.mouse.y, simulation.zoom, canvas.width2, canvas.height2, window.innerWidth, window.innerHeight, m.transSmoothX, m.lookSmoothing]); return r; };
})();

(() => { const T = +((location.hash.match(/&pairlog=(\d+)/) || [])[1] || 0); if (!T) return; window.PL = [];   /* every active pair's solver inputs after the solve on cycle T (turn 453) */
  const R = Matter.Resolver, f = R.solveVelocity;
  R.solveVelocity = function (pairs, timeScale) { if (simulation.cycle === T) for (const p of pairs) if (p.isActive && !p.isSensor && p.collision.parentB.id === 98 && !p.__pre) { p.__pre = 1; const a = p.collision.parentA, b = p.collision.parentB; (window.PRE = window.PRE || []).push([a.id, b.id, a.position.x - a.positionPrev.x, a.position.y - a.positionPrev.y, b.position.x - b.positionPrev.x, b.position.y - b.positionPrev.y, a.angle - a.anglePrev, b.angle - b.anglePrev, a.inverseMass, b.inverseMass, a.inverseInertia, b.inverseInertia, a.position.x, b.position.x, p.activeContacts.length].concat(...p.activeContacts.map(c => [c.vertex.index, c.vertex.body.id, c.normalImpulse, c.tangentImpulse])).concat(Object.keys(p.contacts))); } const r = f.apply(this, arguments); (window.PLC = window.PLC || []).push(simulation.cycle); if (simulation.cycle === T) for (const p of pairs) if (p.isActive && !p.isSensor) PL.push([p.bodyA.id, p.bodyB.id, p.collision.parentA.id, p.collision.parentB.id, p.friction, p.frictionStatic, p.restitution, p.separation, p.collision.normal.x, p.collision.normal.y, p.activeContacts.length].concat(...p.activeContacts.map(c => [c.vertex.x, c.vertex.y, c.normalImpulse, c.tangentImpulse]))); return r; };
})();

(() => { const M = location.hash.match(/&poslog=(\d+),(\d+)/); if (!M) return; const T = +M[1], D = +M[2]; window.PO = [];   /* one body's positionImpulse and its pairs after each position pass on cycle T (turn 454) */
  const R = Matter.Resolver, f = R.solvePosition, g = R.preSolvePosition, h = R.postSolvePosition; let it = 0;
  const dump = (pairs) => { const q = Matter.Composite.allBodies(engine.world).find(b => b.id === D); if (q) PO.push(['PI', it, q.positionImpulse.x, q.positionImpulse.y, q.totalContacts, q.position.x, q.position.y]);
    for (const p of pairs) if (p.isActive && (p.bodyA.id === D || p.bodyB.id === D || p.collision.parentA.id === D || p.collision.parentB.id === D)) PO.push(['PS', it, p.bodyA.id, p.bodyB.id, p.separation, p.collision.penetration.x, p.collision.penetration.y, p.collision.normal.x, p.collision.normal.y, p.collision.depth, p.collision.parentA.positionImpulse.x, p.collision.parentA.positionImpulse.y, p.collision.parentB.positionImpulse.x, p.collision.parentB.positionImpulse.y]); };
  R.preSolvePosition = function (pairs) { const r = g.apply(this, arguments); if (simulation.cycle === T) { it = 0; dump(pairs); for (const p of pairs) if (p.isActive && (p.bodyA.id === D || p.bodyB.id === D)) for (const b of [p.bodyA, p.bodyB]) { PO.push(['AX', b.id].concat(...b.axes.map(v => [v.x, v.y]))); PO.push(['VX', b.id, b.angle, b.anglePrev].concat(...b.vertices.map(v => [v.x, v.y]))); } } return r; };
  R.solvePosition = function (pairs) { const r = f.apply(this, arguments); if (simulation.cycle === T) { it++; dump(pairs); } return r; };
  R.postSolvePosition = function (bodies) { const r = h.apply(this, arguments); if (simulation.cycle === T) { const q = bodies.find(b => b.id === D); if (q) PO.push(['POST', q.position.x, q.position.y, q.positionPrev.x, q.positionPrev.y, q.positionImpulse.x, q.positionImpulse.y, q.velocity.x, q.velocity.y]); } return r; };
})();

// turn 463: &qreg=F1,F2: every Matter.Query.region call in frames F1..F2 (S.fr), with each body whose bounds lie within
// 60 px of the region (id, bounds, velocity): window.QR. The C side: QREG=F1,F2 (level.c boost_do) prints QR lines.
(() => { const m_ = location.hash.match(/&qreg=(\d+),(\d+)/); if (!m_) return; const F1 = +m_[1], F2 = +m_[2]; window.QR = [];
  const f0 = Matter.Query.region;
  Matter.Query.region = function (bodies, b, outside) {
    const fr = S.fr || 0;
    if (S.built && fr >= F1 && fr <= F2 && bodies && bodies.length > 1) {
      const near = bodies.filter(q => q.bounds.max.x > b.min.x - 60 && q.bounds.min.x < b.max.x + 60 && q.bounds.max.y > b.min.y - 60 && q.bounds.min.y < b.max.y + 60)
        .map(q => [q.id, q.bounds.min.x, q.bounds.min.y, q.bounds.max.x, q.bounds.max.y, q.velocity.x, q.velocity.y, q.position.x, q.position.y]);
      QR.push([fr, b.min.x, b.min.y, b.max.x, b.max.y, near]);
    }
    return f0.apply(this, arguments);
  };
})();

// turn 465: &cslog=id,id&spyc=a,b: every Constraint.solve touching those bodies, before and after (bodyA, bodyB position / prev / constraintImpulse)
(() => { const m = location.hash.match(/&cslog=([\d,]+)/); if (!m) return; const IDS = m[1].split(',').map(Number); window.CSLOG = [];
  const SW = ((location.hash.match(/&spyc=(\d+),(\d+)/) || []).slice(1).map(Number)); const C0 = SW[0] || 0, C1 = SW[1] || 1e9;
  const st = b => b ? [b.id, b.position.x, b.position.y, b.positionPrev.x, b.positionPrev.y, b.constraintImpulse.x, b.constraintImpulse.y, b.angle] : [0];
  const S0 = Matter.Constraint.solve; Matter.Constraint.solve = function (c) { const a = c.bodyA, b = c.bodyB;
    const on = simulation.cycle >= C0 && simulation.cycle <= C1 && ((a && IDS.includes(a.id)) || (b && IDS.includes(b.id))) && CSLOG.length < 400;
    if (on) CSLOG.push(['<', simulation.cycle, c.length, c.stiffness, c.damping, c.pointA.x, c.pointA.y, c.pointB.x, c.pointB.y, ...st(a), ...st(b)]);
    const r = S0.apply(this, arguments); if (on) CSLOG.push(['>', simulation.cycle, ...st(a), ...st(b)]); return r; };
})();

// turn 466: &devlog=C0,C1 (simulation.cycle): every device method call (level.boost / mover / transport / elevator / button / door / doorMap / portal /
// wind / hazard / laser / fizzler / toggle / vanish / drip / spinner / rotor / chain) in cycles C0..C1, in call order: window.DEV
// [cycle, kind, the kind's creation index (portal: index * 4 + part), method]. Draw methods are left out.
(() => { const M = location.hash.match(/&devlog=(\d+),(\d+)/); if (!M) return; const F0 = +M[1], F1 = +M[2]; window.DEV = [];
  const KINDS = ['boost', 'mover', 'transport', 'elevator', 'button', 'door', 'doorMap', 'portal', 'wind', 'hazard', 'laser', 'fizzler', 'toggle', 'vanish', 'drip', 'spinner', 'rotor', 'chain'];
  const SKIP = /^draw|^isClosed$|^constructor$/; const cnt = {};
  const wrap = (o, kind, id) => { if (!o || typeof o !== 'object') return; for (const k of Object.keys(o)) { const f = o[k]; if (typeof f !== 'function' || SKIP.test(k)) continue;
      o[k] = function () { const fr = simulation.cycle; if (S.built && fr >= F0 && fr <= F1 && DEV.length < 20000) DEV.push([fr, kind, id, k]); return f.apply(this, arguments); }; } };
  for (const K of KINDS) { const g = level[K]; if (typeof g !== 'function') continue;
    level[K] = function () { const r = g.apply(this, arguments); const i = cnt[K] = (cnt[K] || 0) + 1;
      if (Array.isArray(r)) r.forEach((q, j) => wrap(q, K, (i - 1) * 4 + j)); else wrap(r, K, i - 1); return r; }; }
  const L0 = level[LV]; level[LV] = function () { for (const K of KINDS) cnt[K] = 0; return L0.apply(this, arguments); };   /* count from the level's build */
})();

// turn 466: &mat: the moving bodies' materials at frame 0 (window.MAT: id, friction, frictionStatic, frictionAir, restitution, mass,
// category, mask), the ALLST set and order; the C prints MT lines with MATDUMP=1
(() => { const MM = /&mat(?:=(\d+))?\b/.exec(location.hash); if (!MM) return; const MF = MM[1] ? +MM[1] : 0; let T = -1;   /* turn 467: &mat=F, any frame */
  Matter.Events.on(engine, 'afterUpdate', () => { if (!S.built) return; T++; if (T !== MF) return;
    window.MAT = Matter.Composite.allBodies(engine.world).filter(q => !q.isStatic && q !== player).sort((a, b) => a.id - b.id)
      .map(q => [q.id, q.friction, q.frictionStatic, q.frictionAir, q.restitution, q.mass, q.collisionFilter.category, q.collisionFilter.mask, q.inertia]); });
})();
