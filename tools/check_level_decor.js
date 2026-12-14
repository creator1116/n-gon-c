#!/usr/bin/env node
/* check_level_decor.js (turn 335): checks tools/level_decor.json against n-gon itself.
 * level.js is run in a sandbox where everything it does not define is a "magic" stand-in (any property, call or number
 * works), and `ctx` records every canvas call with the canvas state it uses. Each level is built (flipped and not), its
 * level.custom / customTopLayer is called once, and the generated ops must appear, in order and with identical values,
 * in what n-gon drew. Usage: node tools/check_level_decor.js [level.js] */
'use strict';
const fs = require('fs'), path = require('path'), vm = require('vm');
const acorn = require('/opt/node-tools/node_modules/acorn');
const SRC_FILE = process.argv[2] || path.join(__dirname, '..', 'reference/ngon-baseline/level.js');
const SRC = fs.readFileSync(SRC_FILE, 'utf8').replace(/\r/g, '');
const blocks = JSON.parse(fs.readFileSync(path.join(__dirname, 'level_decor.json'), 'utf8'));

function magic() {
    const store = new Map();
    return new Proxy(function () {}, {
        get(t, k) {
            if (k === Symbol.toPrimitive) return h => (h === 'string' ? '' : 0);
            if (k === 'valueOf') return () => 0;
            if (k === 'toString') return () => '';
            if (k === Symbol.iterator) return function* () {};
            if (k === 'then') return undefined;
            if (store.has(k)) return store.get(k);
            if (k === 'length') return 0;
            const v = magic(); store.set(k, v); return v;
        },
        set(t, k, v) { store.set(k, v); return true; },
        has() { return true; },
        apply() { return magic(); },
        construct() { return magic(); },
        deleteProperty(t, k) { store.delete(k); return true; },
    });
}
/* the recorder: n-gon's canvas calls, in the generator's format */
let rec = [];
function makeCtx() {
    const st = { fillStyle: undefined, strokeStyle: undefined, lineWidth: undefined, globalAlpha: 1, dash: [0, 0], lineDashOffset: 0, path: [] };
    const prim = v => (typeof v === 'string' || typeof v === 'number' ? v : undefined);
    const api = {
        beginPath() { st.path = []; },
        fill() { rec.push({ op: 'path', cmds: st.path.slice() }, { op: 'fill', style: st.fillStyle, alpha: st.globalAlpha }); },
        stroke() { rec.push({ op: 'path', cmds: st.path.slice() }, { op: 'stroke', style: st.strokeStyle, width: st.lineWidth, alpha: st.globalAlpha, dash: st.dash, dashOff: st.lineDashOffset }); },
        fillRect(...r) { rec.push({ op: 'fillRect', r, style: st.fillStyle, alpha: st.globalAlpha }); },
        strokeRect(...r) { rec.push({ op: 'strokeRect', r, style: st.strokeStyle, width: st.lineWidth, alpha: st.globalAlpha, dash: st.dash, dashOff: st.lineDashOffset }); },
        setLineDash(a) { st.dash = Array.isArray(a) && a.length ? a.slice() : [0, 0]; },
        createLinearGradient() { return magic(); }, createRadialGradient() { return magic(); }, measureText() { return { width: 0 }; },
    };
    for (const m of ['moveTo', 'lineTo', 'closePath', 'rect', 'arc', 'ellipse', 'quadraticCurveTo', 'bezierCurveTo', 'arcTo'])
        api[m] = (...a) => st.path.push([m, ...a]);
    return new Proxy({}, {
        get(t, k) {
            if (k in api) return api[k];
            if (k === 'fillStyle' || k === 'strokeStyle' || k === 'lineWidth' || k === 'globalAlpha' || k === 'lineDashOffset') return st[k];
            return () => {};
        },
        set(t, k, v) {                                       // canvas ignores what it cannot parse
            v = prim(v);
            if (k === 'fillStyle' || k === 'strokeStyle') { if (typeof v === 'string' && CSS_OK(v)) st[k] = v; }
            else if (k === 'lineWidth') { if (typeof v === 'number' && v > 0 && isFinite(v)) st[k] = v; }
            else if (k === 'globalAlpha') { if (typeof v === 'number' && v >= 0 && v <= 1) st[k] = v; }
            else if (k in st) st[k] = v;
            return true;
        },
    });
}
function CSS_OK(v) { v = v.trim(); return /^#([0-9a-f]{3,4}|[0-9a-f]{6}|[0-9a-f]{8})$/i.test(v) || /^(rgba?|hsla?)\([^()]*\)$/i.test(v) || /^[a-z]+$/i.test(v); }
/* globals: every identifier level.js uses that it does not declare at its top level */
const BUILTIN = new Set(['Math', 'JSON', 'Array', 'Object', 'Number', 'String', 'Boolean', 'Infinity', 'NaN', 'undefined', 'parseInt',
    'parseFloat', 'isNaN', 'isFinite', 'Symbol', 'Map', 'Set', 'Date', 'Error', 'Promise', 'console', 'level', 'ctx', 'this']);
const names = new Set();
(function w(n, parent, key) {
    if (!n || typeof n.type !== 'string') return;
    const isProp = parent && !parent.computed && ((parent.type === 'MemberExpression' && key === 'property') || (parent.type === 'Property' && key === 'key') || (parent.type === 'MethodDefinition' && key === 'key'));
    if (n.type === 'Identifier' && !isProp) names.add(n.name);
    for (const k of Object.keys(n)) {
        const v = n[k];
        if (Array.isArray(v)) v.forEach(c => w(c, n, k)); else if (v && typeof v.type === 'string') w(v, n, k);
    }
})(acorn.parse(SRC, { ecmaVersion: 'latest' }));
const sandbox = { console: { log() {}, warn() {}, error() {} }, setTimeout() {}, setInterval() {}, clearTimeout() {}, clearInterval() {}, requestAnimationFrame() {} };
for (const n of names) if (!BUILTIN.has(n) && !(n in sandbox)) sandbox[n] = magic();
sandbox.ctx = makeCtx();
const context = vm.createContext(sandbox);
vm.runInContext(SRC, context, { timeout: 5000 });
/* (turn 357) the doors are ops too: record the calls, then run n-gon's own */
sandbox.__rec = op => rec.push(op);
vm.runInContext(`{ const ex = level.exit.drawAndCheck, en = level.enter.draw;
  level.exit.drawAndCheck = function () { __rec({ op: 'door', which: 'exit' }); return ex.apply(this, arguments); };
  level.enter.draw = function () { __rec({ op: 'door', which: 'enter' }); return en.apply(this, arguments); }; }`, context);

const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
let ok = 0, bad = 0, unverified = 0; const fails = [], done = new Set();
const levelsSeen = new Set(blocks.map(b => b.level));
for (const level of levelsSeen) for (const flip of [false, true]) {
    let built = true;
    try {
        sandbox.simulation.isHorizontalFlipped = flip;
        vm.runInContext(`level.custom = undefined; level.customTopLayer = undefined; level[${JSON.stringify(level)}]();`, context, { timeout: 3000 });
    } catch (e) { built = false; if (process.env.DECOR_DEBUG) console.log('BUILD', level, String(e).slice(0, 200)); }
    for (const layer of [0, 1]) {
        const blk = blocks.find(b => b.level === level && b.layer === layer && (b.flip === 2 || b.flip === (flip ? 1 : 0)));
        if (!blk || done.has(blk)) continue;
        const want = blk.segs.flat();
        rec = [];
        let ran = built;
        if (built) { try { vm.runInContext(`level.${layer ? 'customTopLayer' : 'custom'}()`, context, { timeout: 3000 }); } catch (e) { ran = false; if (process.env.DECOR_DEBUG) console.log(level, layer, String(e).slice(0, 200)); } }
        let j = 0;
        for (const r of rec) if (j < want.length && same(r, want[j])) j++;
        const tag = `${level} ${layer ? 'top' : 'custom'}${blk.flip === 2 ? '' : flip ? ' flipped' : ' unflipped'}`;
        if (j === want.length || ran) done.add(blk);
        if (j === want.length) ok += want.length;
        else if (!ran) { unverified += want.length - j; ok += j; fails.push(`UNVERIFIED (threw) ${tag}: ${j}/${want.length} matched before the throw`); }
        else { bad += want.length - j; ok += j; fails.push(`MISMATCH ${tag}: op ${j} ${JSON.stringify(want[j]).slice(0, 160)}`); }
    }
}
for (const f of fails) console.log(f);
console.log(`ops matched ${ok} | mismatched ${bad} | unverified ${unverified}`);
process.exit(bad ? 1 : 0);
