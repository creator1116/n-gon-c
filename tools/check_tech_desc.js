// check_tech_desc.js (turn 308): n-gon's own description templates evaluated in Node against the C's dumped state,
// compared with the C's generated text. node tools/check_tech_desc.js /tmp/td_c.jsonl /tmp/td_srcs.json
const fs = require('fs');
const states = fs.readFileSync(process.argv[2], 'utf8').trim().split('\n').map(l => JSON.parse(l));
const srcs = JSON.parse(fs.readFileSync(process.argv[3], 'utf8'));
const ENT = { nbsp: '\u00a0', amp: '&', lt: '<', gt: '>', quot: '"', apos: "'", ndash: '\u2013', mdash: '\u2014', times: '\u00d7', deg: '\u00b0', plusmn: '\u00b1', minus: '\u2212', rarr: '\u2192', larr: '\u2190', hellip: '\u2026' };
function convert(s) {                                    // as a browser renders it: raw whitespace collapses, <br> breaks
    s = s.replace(/[ \t\r\n]+/g, ' ');
    s = s.replace(/<br\s*\/?>/g, '\n').replace(/<[^>]*>/g, '');
    s = s.replace(/&#(\d+);/g, (_, d) => String.fromCodePoint(+d)).replace(/&#x([0-9a-f]+);/gi, (_, h) => String.fromCodePoint(parseInt(h, 16))).replace(/&(\w+);/g, (a, n) => ENT[n] !== undefined ? ENT[n] : a);
    return s.replace(/ *\n */g, '\n');
}
function convertMarkup(s) {                              // (turn 474) the same, but strong / em / span stay: what the card draws
    s = s.replace(/[ \t\r\n]+/g, ' ');
    s = s.replace(/<button[^>]*onclick="tech\.inputHTML\.(\w+)\(this\)"[^>]*>\s*<strong class='([\w-]+)'>([^<]*)<\/strong>\s*<\/button>/g, '{btn:$1:$2:$3}');   // (turn 482) tech.inputHTML's controls as the C's markers
    s = s.replace(/<input class="tech-slider" type="range"(?: name="\w+")? min="([\d.]+)" max="([\d.]+)" step="([\d.]+)" value="([^"]*)" oninput="tech\.inputHTML\.(\w+)\(this\)"[^>]*>/g, '{rng:$5:$1:$2:$3:$4}<br>');
    s = s.replace(/<br\s*\/?>/g, '\n').replace(/<(?!\/?(?:strong|em|span)\b)[^>]*>/g, '');
    s = s.replace(/&lt;/g, '\x03').replace(/&gt;/g, '\x04').replace(/&amp;/g, '\x05');
    s = s.replace(/&#(\d+);/g, (_, d) => String.fromCodePoint(+d)).replace(/&#x([0-9a-f]+);/gi, (_, h) => String.fromCodePoint(parseInt(h, 16))).replace(/&(\w+);/g, (a, n) => ENT[n] !== undefined ? ENT[n] : a);
    return s.replace(/\x03/g, '&lt;').replace(/\x04/g, '&gt;').replace(/\x05/g, '&amp;').replace(/ *\n */g, '\n');
}
function stripMarkup(s) { return s.replace(/\{rng:[^}]*\}\n?/g, '').replace(/\{btn:[^}]*:([^:}]*)\}/g, '$1').replace(/<\/?[a-z][^>]*>/g, '').replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&amp;/g, '&').replace(/ *\n */g, '\n'); }
const PJ = fs.readFileSync('reference/ngon-baseline/player.js', 'utf8').replace(/\r/g, '');
const COUPLING = PJ.slice(PJ.indexOf('couplingDescription(couple = m.coupling) {') + 'couplingDescription(couple = m.coupling) {'.length, PJ.indexOf('couplingChange(change = 0)')).replace(/\},\s*$/, '');
const UJ = fs.readFileSync('reference/ngon-baseline/powerup.js', 'utf8').replace(/\r/g, '');
const cs0 = UJ.indexOf('    Casimir: {'); const CAS = UJ.slice(cs0, cs0 + 4000);
const CASIMIR = CAS.slice(CAS.indexOf('amount() {'), CAS.indexOf('random() {'));
const orb = new Proxy({}, { get: (_, k) => (n) => `{orb:${String(k)}:${n === undefined ? 1 : n}}` });
let markupExact = 0, markupBad = [], exact = 0, loose = 0, bad = [], errs = [];
for (const st of states) {
    const tech = st.tech, m = st.m;
    delete tech.wire;                                      // n-gon's tech.wire is undefined (no wire system); the C's int is a stand-in
    const b = { guns: st.guns, inventory: { length: st.inventoryLen } };
    const simulation = {}, level = {};
    for (const [k, v] of Object.entries(st.extra)) { const [o, f] = k.split('.'); if (o === 'simulation') simulation[f] = v; if (o === 'level') level[f] = v; }
    b.guns[9].harpoonName = () => '<strong>' + (tech.isMaul ? 'maul' : (tech.isRebar ? 'rebar' : 'harpoon')) + '</strong>';
    for (const g of [6, 10]) b.guns[g].nameString = (suffix = '') => g === 6 ? (tech.isSporeFlea ? "<strong class='color-p' style='letter-spacing: -0.8px;'>flea" + suffix + "</strong>" : tech.isSporeWorm ? "<strong class='color-p' style='letter-spacing: -0.8px;'>worm" + suffix + "</strong>" : "<strong class='color-p' style='letter-spacing: 2px;'>spore" + suffix + "</strong>") : (tech.isFoamMine ? '<strong>foam</strong>' : '<strong>' + (tech.isSuperMine ? 'super ball' : 'nail') + suffix + '</strong>');   // (turn 474: n-gon's own, tags and all)
    const H = st.helpers;                                  // (turn 309) n-gon's own code where it is code, the C's state where it is state
    m.defense = () => H.defense; b.totalBots = () => H.totalBots; tech.duplicationChance = () => H.dupChance;
    const bullet = { length: H.bulletCount }, powerUp = { length: H.powerUpCount }, player = { speed: H.speed };
    m.couplingDescription = new Function('powerUps', 'return function (couple = m.coupling) {' + COUPLING + '}').call(null, { orb })
        .bind(null); const mm = m; m.couplingDescription = (function (f) { return function (c) { return f.call(mm, c); }; })(new Function('m', 'powerUps', 'return function (couple = m.coupling) {' + COUPLING + '}')(m, { orb }));
    const Casimir = new Function('tech', 'powerUps', 'return {' + CASIMIR + '}')(tech, { orb });
    const powerUpsEnv = { orb, Casimir, research: { count: H.researchCount }, boost: { damage: H.boostDamage, duration: H.boostDuration } };
    const MathEnv = Object.create(Math); MathEnv.initialSeed = H.initialSeed;
    for (const [key, cText] of Object.entries(st.desc)) {
        const src = srcs[key]; if (!src) continue;
        const [kind, idx] = key.split(':');
        let self = kind === 'tech' ? Object.assign({}, Object.fromEntries(Object.entries(src.props).map(([k, v]) => [k, +v])), { count: st.counts[+idx], isLost: !!(st.lost && st.lost[+idx]) || undefined }) : b.guns[+idx];
        if (src.hand) {                                    // (turn 310) the state behind the hand ports
            const Hh = st.hand;
            Object.assign(self, { totalRate: [Hh.totalRate], damageSoFar: [Hh.damageSoFar], researchUsed: Hh.researchUsed, couplingToResearch: 3, damage: +idx === 230 ? Hh.occam : self.damage, damagePerRemoved: 0.5 });
            b.activeGun = Hh.activeGun < 0 ? null : Hh.activeGun; b.inventory = Object.assign(Hh.inventory.slice(), { length: Hh.inventory.length });
            powerUpsEnv.healGiveMaxEnergy = !!Hh.healGiveMaxEnergy; tech.mergedList = Hh.merged;
            tech.haveGunCheck = () => false;               // (capacitor bank: either branch renders "foam")
            self.removeAmmo = function () { return (tech.isRailGun ? 5 : 1) * (2 + 2 * this.count) };   // n-gon's smelting.removeAmmo
        }
        let js, jsm, raw;
        const code = src.body !== undefined ? src.body : 'return `' + src.t + '`';   // (turn 309) whole bodies, in order, side effects included
        try { raw = (new Function('tech', 'm', 'b', 'simulation', 'level', 'powerUps', 'bullet', 'powerUp', 'player', 'Math', 'build', code).call(self, tech, m, b, simulation, level, powerUpsEnv, bullet, powerUp, player, MathEnv, { isExperimentSelection: false })); js = convert(raw); jsm = convertMarkup(raw); }
        catch (e) { errs.push(key + ': ' + e.message); continue; }
        const cPlain = stripMarkup(cText);
        if (jsm === cText) markupExact++; else markupBad.push({ state: st.state, key, js: jsm.slice(0, 200), c: cText.slice(0, 200) });
        if (js === cPlain) exact++;
        else if (js.replace(/\s+/g, ' ').trim() === cPlain.replace(/\s+/g, ' ').trim()) { loose++; if (process.env.SHOWLOOSE) console.log('  LOOSE [' + st.state + '] ' + key + '\n     JS: ' + JSON.stringify(js) + '\n     C : ' + JSON.stringify(cText)); }
        else bad.push({ state: st.state, key, js: js.slice(0, 200), c: cPlain.slice(0, 200) });
    }
}
console.log(`markup: exact ${markupExact}, DIFFERENT ${markupBad.length}`);
for (const x of markupBad.slice(0, 12)) console.log(`  MARKUP [${x.state}] ${x.key}\n     JS: ${JSON.stringify(x.js)}\n     C : ${JSON.stringify(x.c)}`);
console.log(`plain: exact ${exact}, equal up to whitespace ${loose}, DIFFERENT ${bad.length}, JS errors ${errs.length}`);
for (const x of bad.slice(0, 8)) console.log(`  [${x.state}] ${x.key}\n     JS: ${JSON.stringify(x.js)}\n     C : ${JSON.stringify(x.c)}`);
for (const e of errs.slice(0, 5)) console.log('  ERR ' + e);
