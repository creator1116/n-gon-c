// check_lore.js (turn 317): n-gon's own lore.conversation run in Node on a virtual clock (timeouts, intervals, frames),
// JUMP held, no mobs; compared line by line with the C's trace. node tools/check_lore.js /tmp/lore_trace.txt
const fs = require("fs");
let Tq = [], now = 0, seq = 0, rafs = [];
global.setTimeout = (f, ms) => { Tq.push({ t: now + (ms || 0), f, s: seq++ }); return seq; };
global.setInterval = (f, ms) => { const tick = () => { f(); global.setTimeout(tick, ms); }; global.setTimeout(tick, ms); return seq; };
global.clearTimeout = () => {}; global.requestAnimationFrame = f => rafs.push(f);
global.window = { speechSynthesis: { getVoices: () => [], speak() {} } }; global.speechSynthesis = window.speechSynthesis;
global.SpeechSynthesisUtterance = function () {}; global.document = { getElementById: () => ({ style: {} }) };
global.navigator = {};                                       // no geolocation (a 3DS)
global.localStorage = { setItem() {} };
global.m = { alive: true, pos: { x: 0, y: 0 }, death() { m.alive = false; } };
global.player = { position: { x: 0, y: 0 } };
global.input = process.argv[3] === "down" ? { up: false, down: true } : { up: true, down: false };
global.mob = []; global.bullet = []; global.mobs = {};
global.simulation = { isCheating: false, inGameConsole() {}, draw: { setPaths() {} } };
global.tech = { isImmortal: false }; global.sound = { portamento() {} };
global.powerUps = { spawn() {} }; global.spawn = new Proxy({ fullPickList: ["a"], mapRect() { map.push({ collisionFilter: {} }); } }, { get: (o, k) => k in o ? o[k] : () => {} });
global.Matter = { World: { remove() {} }, Body: { setVelocity() {}, setPosition() {}, setStatic() {} } };
global.Composite = { add() {} }; global.engine = {}; global.cat = {}; global.map = [];
global.level = { levels: [], onLevel: 0, isHazardRise: false, levelsCleared: 0 };
global.localSettings = { isAllowed: true, loreCount: 0, isHuman: false };
let src = fs.readFileSync("/mnt/project/lore.js", "utf8").replace(/^const lore\s*=/m, "global.lore =").replace(/^const speechHandler\s*=/m, "global.speechHandler =");
eval(src);
const out = [];
for (const who of ["anand", "miriam"]) { const t = lore[who].text; lore[who].text = function (say) { if (level.levels[level.onLevel] === undefined) out.push(curCh + "|" + who + "|" + say); return t.call(this, say); }; }
lore.isSpeech = false;
let curCh = 0;
for (let ch = 0; ch < lore.conversation.length; ch++) {
  curCh = ch; Tq = []; rafs = []; now = 0; m.alive = true;
  lore.chapter = ch; lore.sentence = 0; lore.conversation[ch][0]();
  for (let f = 0; f < 60 * 600 && m.alive; f++) {
    now += 1000 / 60;
    Tq.sort((a, b) => a.t - b.t || a.s - b.s);
    while (Tq.length && Tq[0].t <= now + 1e-9) { const e = Tq.shift(); e.f(); }
    const r = rafs; rafs = []; r.forEach(f => f());
  }
}
const c = fs.readFileSync(process.argv[2], "utf8").trim().split("\n");
let diff = -1; for (let i = 0; i < Math.max(c.length, out.length); i++) if (c[i] !== out[i]) { diff = i; break; }
const per = {}; out.forEach(l => { const k = l.split("|")[0]; per[k] = (per[k] || 0) + 1; });
console.log("n-gon lines", out.length, per, "C lines", c.length, diff < 0 ? "IDENTICAL, in order" : "first difference at " + diff + ":\n  n-gon: " + out[diff] + "\n  C:     " + c[diff]);
