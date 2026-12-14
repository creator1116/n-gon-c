#!/usr/bin/env node
/* gen_level_decor.js (turn 335): the levels' STATIC decorations -> src/level_decor_gen.h (+ tools/level_decor.json).
 *
 * For every level function in level.js, each `level.custom = () => {...}` / `level.customTopLayer = () => {...}`
 * assignment that runs when the level is built (top level of the function, or inside `if (simulation.isHorizontalFlipped)`
 * and its else) is read statement by statement. A canvas call is STATIC when every argument is a constant: literals,
 * arithmetic, template strings, Math.<fn> (not random), and consts of the level function that are never reassigned.
 * Constants are computed with JavaScript itself (new Function over the validated source), so values match n-gon exactly.
 *
 * A fill / stroke is kept only when its whole path (from beginPath) and the styles it uses are static and known at that
 * point; any other statement that may draw resets that knowledge. Each kept drawing op carries its own style, width,
 * alpha and dash, so the C side needs no canvas state. (turn 365) The ops are split into segments at each statement that
 * may draw (a dynamic canvas call, a device method whose body draws, anything unknown; a device method with no canvas
 * calls, Matter / spawn / power-up calls do not split). LEVEL_DECOR_BOUNDS names those statements, LEVEL_DEV_SLOTS
 * says at which one each level device's logic and draw() run; level.c's runner interleaves them. A level's own drawing
 * code calls level_decor_seg() at its statement (tools/decor_order_report.js lists the layers that may need it).
 *
 * Usage: node tools/gen_level_decor.js [level.js]      (default reference/ngon-baseline/level.js)
 * Verify with: node tools/check_level_decor.js (runs n-gon's own closures and matches every op in order). */
'use strict';
const fs = require('fs'), path = require('path');
const acorn = require('/opt/node-tools/node_modules/acorn');
const ROOT = path.join(__dirname, '..');
const SRC_FILE = process.argv[2] || path.join(ROOT, 'reference/ngon-baseline/level.js');
const SRC = fs.readFileSync(SRC_FILE, 'utf8').replace(/\r/g, '');
const AST = acorn.parse(SRC, { ecmaVersion: 'latest', sourceType: 'script' });

function walk(node, fn, parent) {                       // pre-order; fn returns false to skip children
    if (!node || typeof node.type !== 'string') return;
    if (fn(node, parent) === false) return;
    for (const k of Object.keys(node)) {
        const v = node[k];
        if (Array.isArray(v)) v.forEach(c => c && typeof c.type === 'string' && walk(c, fn, node));
        else if (v && typeof v.type === 'string') walk(v, fn, node);
    }
}
const src = n => SRC.slice(n.start, n.end);
const isMember = (n, obj, prop) => n && n.type === 'MemberExpression' && !n.computed && n.object.type === 'Identifier' &&
    n.object.name === obj && (prop === undefined || n.property.name === prop);

/* ---- constants ---- */
const MATH_FNS = new Set(['sqrt', 'sin', 'cos', 'tan', 'atan', 'atan2', 'asin', 'acos', 'abs', 'min', 'max', 'floor', 'ceil',
    'round', 'pow', 'hypot', 'sign', 'trunc', 'log', 'exp']);
function isConst(n, env) {
    switch (n.type) {
        case 'Literal': return !(n.regex);
        case 'TemplateLiteral': return n.expressions.every(e => isConst(e, env));
        case 'UnaryExpression': return ['-', '+', '!', '~'].includes(n.operator) && isConst(n.argument, env);
        case 'BinaryExpression': case 'LogicalExpression': return isConst(n.left, env) && isConst(n.right, env);
        case 'ConditionalExpression': return isConst(n.test, env) && isConst(n.consequent, env) && isConst(n.alternate, env);
        case 'Identifier': return env.has(n.name);
        case 'MemberExpression': return isMember(n, 'Math') && (n.property.name === 'PI' || n.property.name === 'E');
        case 'CallExpression': return isMember(n.callee, 'Math') && MATH_FNS.has(n.callee.property.name) && n.arguments.every(a => isConst(a, env));
        case 'ArrayExpression': return n.elements.every(e => e && isConst(e, env));
        case 'ParenthesizedExpression': return isConst(n.expression, env);
        default: return false;
    }
}
function evalConst(n, env) {
    const names = [...env.keys()], vals = names.map(k => env.get(k));
    return new Function(...names, '"use strict"; return (' + src(n) + ');')(...vals);
}

/* ---- the level functions ---- */
let levelObj = null;
walk(AST, n => { if (n.type === 'VariableDeclarator' && n.id.name === 'level' && n.init && n.init.type === 'ObjectExpression') levelObj = n.init; });
const levelFns = [];
for (const p of levelObj.properties) {
    if (p.type !== 'Property' || !p.key || p.key.type !== 'Identifier') continue;
    const f = p.value;
    if (!f || (f.type !== 'FunctionExpression' && f.type !== 'ArrowFunctionExpression') || f.params.length || f.body.type !== 'BlockStatement') continue;
    if (!/level\.setPosToSpawn\(/.test(src(f.body))) continue;
    levelFns.push({ name: p.key.name, fn: f });
}

const cssOk = v => /^#([0-9a-f]{3,4}|[0-9a-f]{6}|[0-9a-f]{8})$/i.test(v.trim()) || /^(rgba?|hsla?)\([^()]*\)$/i.test(v.trim()) || /^[a-z]+$/i.test(v.trim());   // ponytail: shape check, not a full CSS parser
const CTX_PATH = new Set(['moveTo', 'lineTo', 'closePath', 'rect', 'arc']);   // ponytail: ellipse/quadratic/bezier/arcTo never appear in a static closure; add to CMD + level.c decor_path when one does
const DRAWS = new Set(['fill', 'stroke', 'fillRect', 'strokeRect', 'fillText', 'strokeText', 'drawImage', 'clearRect', 'putImageData']);
const CTX_TRANSFORM = new Set(['translate', 'rotate', 'scale', 'setTransform', 'transform', 'clip', 'save', 'restore', 'resetTransform']);
const report = { levels: {}, totals: { ctxSites: 0, staticSites: 0, drawOps: 0, blocks: 0 } };
const blocks = [];

function ctxSitesIn(node) { let k = 0; walk(node, x => { if (isMember(x, 'ctx')) k++; }); return k; }
function hasCtx(node, props) { let f = false; walk(node, x => { if (isMember(x, 'ctx') && (!props || props.includes(x.property.name))) f = true; }); return f; }
/* (turn 365) a statement that cannot draw: no ctx, and every call is one of these (n-gon's device methods with no
 * canvas calls in their bodies, Matter / spawn / power-up calls). Anything else is a boundary: the C may draw there. */
const LOGIC_METHODS = new Set(['openClose', 'isClosed', 'move', 'off', 'addConstraint', 'removeConstraint', 'levelRise', 'levelFall', 'level',
    'changeDirection', 'trainStop', 'shrinkVertices', 'push', 'splice', 'pop', 'shift', 'unshift', 'includes', 'indexOf', 'filter', 'random',
    'setPosition', 'setVelocity', 'setAngle', 'setAngularVelocity', 'applyForce', 'setStatic', 'scale', 'rotate', 'translate', 'collides', 'point',
    'ray', 'region', 'inGameConsole', 'setDensity', 'setMass', 'setInertia', 'removeAll', 'remove', 'add', 'clear', 'min', 'max', 'abs']);
const LOGIC_OBJECTS = /^(Matter\.|Composite\.|Body\.|Bodies\.|Vector\.|Query\.|spawn\.|powerUps\.|Math\.|mobs\.|World\.)/;
/* each device constructor's methods (level.button, level.portal, ...): does the method (or a this.method it calls) draw? */
const DEVICE_METHODS = {};
for (const p of levelObj.properties) {
    if (p.type !== 'Property' || !p.key || p.key.type !== 'Identifier' || !p.value || p.value.type !== 'FunctionExpression') continue;
    const meth = {};
    walk(p.value.body, (x, par) => {
        let name = null, fn = null;
        if (x.type === 'Property' && x.key && x.key.type === 'Identifier' && x.value && (x.value.type === 'FunctionExpression' || x.value.type === 'ArrowFunctionExpression')) { name = x.key.name; fn = x.value; }
        if (x.type === 'AssignmentExpression' && x.left.type === 'MemberExpression' && !x.left.computed && (x.right.type === 'FunctionExpression' || x.right.type === 'ArrowFunctionExpression')) { name = x.left.property.name; fn = x.right; }
        if (x.type === 'AssignmentExpression' && x.left.type === 'Identifier' && (x.right.type === 'FunctionExpression' || x.right.type === 'ArrowFunctionExpression')) { name = x.left.name; fn = x.right; }   // portal: draw = function () {...}
        if (x.type === 'VariableDeclarator' && x.id.type === 'Identifier' && x.init && (x.init.type === 'FunctionExpression' || x.init.type === 'ArrowFunctionExpression')) { name = x.id.name; fn = x.init; }
        if (name) { const calls = new Set(); walk(fn, y => { if (y.type === 'CallExpression' && y.callee.type === 'MemberExpression' && y.callee.object.type === 'ThisExpression') calls.add(y.callee.property.name); });
            meth[name] = { ctx: hasCtx(fn), calls }; }
    });
    if (Object.keys(meth).length) {
        let changed = true; while (changed) { changed = false; for (const m of Object.values(meth)) if (!m.ctx) for (const c of m.calls) if (meth[c] && meth[c].ctx) { m.ctx = true; changed = true; } }
        DEVICE_METHODS[p.key.name] = meth;
    }
}
let DEVICE_VARS = new Map();   // the current level function's device variables -> constructor
function bindDevices(body) {
    DEVICE_VARS = new Map();
    const ctorOf = n => n && n.type === 'CallExpression' && isMember(n.callee, 'level') && DEVICE_METHODS[n.callee.property.name] ? n.callee.property.name : null;
    walk(body, x => {
        if (x.type === 'VariableDeclarator' && x.id.type === 'Identifier' && x.init) {
            const c = ctorOf(x.init) || (x.init.type === 'ArrayExpression' && x.init.elements.length && x.init.elements.every(e => ctorOf(e) === ctorOf(x.init.elements[0])) ? ctorOf(x.init.elements[0]) : null);
            if (c) DEVICE_VARS.set(x.id.name, DEVICE_VARS.has(x.id.name) && DEVICE_VARS.get(x.id.name) !== c ? null : c);
        }
        if (x.type === 'AssignmentExpression' && x.left.type === 'Identifier' && ctorOf(x.right)) DEVICE_VARS.set(x.left.name, DEVICE_VARS.has(x.left.name) && DEVICE_VARS.get(x.left.name) !== ctorOf(x.right) ? null : ctorOf(x.right));
        if (x.type === 'CallExpression' && x.callee.type === 'MemberExpression' && x.callee.property.name === 'push' && x.callee.object.type === 'Identifier' && x.arguments.length === 1 && ctorOf(x.arguments[0])) {
            const v = x.callee.object.name, c = ctorOf(x.arguments[0]); DEVICE_VARS.set(v, DEVICE_VARS.has(v) && DEVICE_VARS.get(v) !== c ? null : c);
        }
    });
}
const baseName = n => { while (n.type === 'MemberExpression') n = n.object; return n.type === 'Identifier' ? n.name : null; };
function cannotDraw(node) {
    if (hasCtx(node)) return false;
    let ok = true;
    walk(node, x => {
        if (x.type === 'FunctionExpression' || x.type === 'ArrowFunctionExpression') return false;
        if (x.type === 'NewExpression') ok = false;
        if (x.type === 'CallExpression') {
            const c = x.callee;
            if (c.type !== 'MemberExpression' || c.computed) { ok = false; return; }
            const dev = DEVICE_VARS.get(baseName(c.object)), dm = dev && DEVICE_METHODS[dev][c.property.name];
            if (dm) { if (dm.ctx) ok = false; return; }                       // a device's own method: draws iff its body does
            if (!(LOGIC_METHODS.has(c.property.name) || LOGIC_OBJECTS.test(src(c)))) ok = false;
        }
    });
    return ok;
}
function hasNonMathCall(node) {
    let f = false;
    walk(node, x => {
        if (x.type === 'NewExpression') f = true;
        if (x.type === 'CallExpression' && !(isMember(x.callee, 'Math') && x.callee.property.name !== 'random')) f = true;
        if (x.type === 'FunctionExpression' || x.type === 'ArrowFunctionExpression') return false;   // a closure that is only defined does not run
    });
    return f;
}

/* (turn 365) the level's devices in tools/gen_level_layers.py's order (its regex over the comment-stripped body), so
 * (type, ordinal) names the same C field that level_dev_register sees */
const DEV_TYPES = ['door', 'doorMap', 'hazard', 'button', 'elevator', 'boost', 'toggle', 'laser', 'portal', 'mover', 'wind', 'fizzler', 'transport', 'drip', 'spinner', 'vanish'];   // vanish (turn 466): its slot and in-slot order
const DEV_RE = new RegExp('(?:(?:const|let|var)\\s+)?([A-Za-z_]\\w*)(?:\\s*\\[[^\\]]*\\])?\\s*=\\s*level\\.(' + DEV_TYPES.join('|') + ')\\(|([A-Za-z_]\\w*)\\.push\\(\\s*level\\.(' + DEV_TYPES.join('|') + ')\\(', 'g');
const DEV_LOGIC = /^(openClose|query|move\w*|levelRise|levelFall|lineOfSight|opening|push|do|motionQuery|opticalQuery|heatQuery|level)$/;
const devSlots = [];
function levelDevices(fn) {
    const body = src(fn.body).slice(1, -1).replace(/\/\/[^\n]*/g, '');
    const ord = {}, out = [];
    for (const m of body.matchAll(DEV_RE)) { const v = m[2] ? m[1] : m[3], t = m[2] || m[4]; out.push({ v, t, ord: (ord[t] = (ord[t] || 0) + 1) - 1 }); }
    return out;
}
for (const { name, fn } of levelFns) {
    bindDevices(fn.body);
    const devices = levelDevices(fn);
    const rep = report.levels[name] = { ctxSites: 0, staticSites: 0, skipped: [] };
    /* names (re)assigned anywhere in the level function: not constant */
    const reassigned = new Set();
    walk(fn.body, x => {
        if (x.type === 'AssignmentExpression' && x.left.type === 'Identifier') reassigned.add(x.left.name);
        if (x.type === 'UpdateExpression' && x.argument.type === 'Identifier') reassigned.add(x.argument.name);
    });
    /* find the assignments, with their ancestor chain */
    const found = [];
    (function rec(node, chain) {
        if (!node || typeof node.type !== 'string') return;
        if (node.type === 'AssignmentExpression' && isMember(node.left, 'level') && (node.left.property.name === 'custom' || node.left.property.name === 'customTopLayer'))
            found.push({ node, chain: chain.slice() });
        for (const k of Object.keys(node)) {
            const v = node[k];
            const next = chain.concat([{ node, key: k }]);
            if (Array.isArray(v)) v.forEach(c => c && typeof c.type === 'string' && rec(c, next));
            else if (v && typeof v.type === 'string') rec(v, next);
        }
    })(fn.body, []);
    const byLayer = { 0: [], 1: [] };
    for (const { node, chain } of found) {
        const layer = node.left.property.name === 'custom' ? 0 : 1;
        rep.ctxSites += ctxSitesIn(node.right);
        /* context: only blocks / expression statements / flip ifs between the function body and the assignment */
        let flip = 2, ok = true, scopes = [fn.body];
        for (const { node: a, key } of chain) {
            if (a === fn.body || a.type === 'ExpressionStatement') continue;
            if (a.type === 'BlockStatement') { scopes.push(a); continue; }
            if (a.type === 'IfStatement' && (key === 'consequent' || key === 'alternate')) {
                let t = a.test, neg = false;
                if (t.type === 'UnaryExpression' && t.operator === '!') { t = t.argument; neg = true; }
                if (isMember(t, 'simulation', 'isHorizontalFlipped')) {
                    const want = (key === 'consequent') !== neg ? 1 : 0;
                    if (flip !== 2 && flip !== want) ok = false;
                    flip = want; continue;
                }
            }
            ok = false; break;
        }
        const r = node.right;
        if (!ok || !(r.type === 'ArrowFunctionExpression' || r.type === 'FunctionExpression') || r.body.type !== 'BlockStatement') {
            byLayer[layer].push({ dynamicOnly: true });   // a reassignment we cannot follow: this layer gets no decorations
            rep.skipped.push(`${layer ? 'customTopLayer' : 'custom'}: assigned in a nested / conditional context`);
            continue;
        }
        byLayer[layer].push({ fn: r, flip, scopes });
    }
    for (const layer of [0, 1]) {
        const list = byLayer[layer];
        if (list.some(e => e.dynamicOnly)) continue;
        for (const flipState of [0, 1]) {
            const eff = list.filter(e => e.flip === 2 || e.flip === flipState).pop();   // the last that runs for this flip
            if (!eff) continue;
            const both = list.filter(e => e.flip === 2 || e.flip === 0).pop() === eff && list.filter(e => e.flip === 2 || e.flip === 1).pop() === eff;
            if (both && flipState === 1) continue;            // the same closure either way: emitted once, flip 2
            /* constants visible to the closure: declarations in its enclosing blocks, constant, never reassigned, not shadowed */
            const shadow = new Set();
            walk(eff.fn, x => {
                if (x.type === 'VariableDeclarator' && x.id.type === 'Identifier') shadow.add(x.id.name);
                if ((x.type === 'FunctionExpression' || x.type === 'ArrowFunctionExpression' || x.type === 'FunctionDeclaration'))
                    x.params.forEach(pp => pp.type === 'Identifier' && shadow.add(pp.name));
            });
            const env = new Map();
            for (const sc of eff.scopes) for (const st of sc.body) {
                if (st.start > eff.fn.start) break;
                if (st.type !== 'VariableDeclaration') continue;
                for (const d of st.declarations) {
                    if (d.id.type !== 'Identifier' || !d.init || reassigned.has(d.id.name) || shadow.has(d.id.name)) continue;
                    if (isConst(d.init, env)) env.set(d.id.name, evalConst(d.init, env));
                }
            }
            const blk = { level: name, layer, flip: both ? 2 : flipState, src: eff.fn, ops: [[]] };
            /* walk the statements */
            const st = { fill: null, stroke: null, width: null, alpha: 1, dash: [0, 0], dashOff: 0, path: false, dirtyT: false, butt: 0 };   // (turn 394) butt: ctx.lineCap, "round" at a closure's start (setupCanvas)
            let when = 0; blk.bounds = [];
            const boundary = s => { when++; blk.ops[when] = []; blk.bounds.push(src(s).replace(/\s+/g, ' ').slice(0, 70)); };   // (turn 365) a statement the C may draw at: a new segment
            const dirtyAll = (x) => {
                st.fill = st.stroke = st.width = null; st.path = false;
                if (hasCtx(x, ['globalAlpha'])) st.alpha = null;
                if (hasCtx(x, ['setLineDash', 'lineDashOffset'])) st.dash = null;
                let tr = false, rs = false; walk(x, y => { if (isMember(y, 'ctx') && CTX_TRANSFORM.has(y.property.name)) { tr = true; if (y.property.name === 'restore') rs = true; } });
                if (tr && !rs) st.dirtyT = true;
            };
            const stmtSlots = [];   // per statement: [statement, slot] (a boundary's k; else the boundaries before it + 1)
            for (const s of eff.fn.body.body) {
                stmtSlots.push({ s, k0: when });
                const e = s.type === 'ExpressionStatement' ? s.expression : null;
                const call = e && e.type === 'CallExpression' && isMember(e.callee, 'ctx') ? e : null;
                const asg = e && e.type === 'AssignmentExpression' && e.operator === '=' && isMember(e.left, 'ctx') ? e : null;
                const ops = blk.ops[when];
                if (call) {
                    const m = call.callee.property.name, c = call.arguments.every(a => isConst(a, env));
                    const A = c ? call.arguments.map(a => evalConst(a, env)) : null;
                    let kept = false;
                    if (CTX_TRANSFORM.has(m)) { st.dirtyT = true; boundary(s); continue; }
                    if (m === 'beginPath') { if (c) { st.path = []; kept = true; } else st.path = false; }
                    else if (CTX_PATH.has(m)) {
                        if (c && st.path && !(m === 'arc' && A.length > 5 && typeof A[5] !== 'boolean')) { st.path.push([m, ...A]); kept = true; }
                        else st.path = false;
                    } else if (m === 'fill') {
                        if (c && !A.length && st.path && typeof st.fill === 'string' && st.alpha !== null) { ops.push({ op: 'path', cmds: st.path.slice() }, { op: 'fill', style: st.fill, alpha: st.alpha }); kept = true; }
                    } else if (m === 'stroke') {
                        if (c && !A.length && st.path && typeof st.stroke === 'string' && st.width !== null && st.alpha !== null && st.dash) { ops.push({ op: 'path', cmds: st.path.slice() }, { op: 'stroke', style: st.stroke, width: st.width, alpha: st.alpha, dash: st.dash, dashOff: st.dashOff, butt: st.butt }); kept = true; }
                    } else if (m === 'fillRect') {
                        if (c && A.length === 4 && typeof st.fill === 'string' && st.alpha !== null) { ops.push({ op: 'fillRect', r: A, style: st.fill, alpha: st.alpha }); kept = true; }
                    } else if (m === 'strokeRect') {
                        if (c && A.length === 4 && typeof st.stroke === 'string' && st.width !== null && st.alpha !== null && st.dash) { ops.push({ op: 'strokeRect', r: A, style: st.stroke, width: st.width, alpha: st.alpha, dash: st.dash, dashOff: st.dashOff }); kept = true; }
                    } else if (m === 'setLineDash') {
                        if (c && Array.isArray(A[0]) && (A[0].length === 0 || A[0].length === 2)) { st.dash = A[0].length ? A[0] : [0, 0]; kept = true; }
                        else st.dash = null;
                    } else if (m === 'beginPath' || m === 'fillText' || m === 'strokeText' || m === 'clearRect' || m === 'drawImage' || m === 'measureText') { /* draws, but changes no state */ }
                    else { dirtyAll(s); }
                    if (kept && st.dirtyT) kept = false;
                    if (kept) rep.staticSites++;
                    else if (DRAWS.has(m)) { boundary(s); }              // a drawing call we do not reproduce: later ops go after the devices
                    continue;
                }
                if (asg) {
                    const p = asg.left.property.name, c = isConst(asg.right, env), v = c ? evalConst(asg.right, env) : undefined;
                    // canvas ignores an assignment it cannot parse (vats: "rgba(0, 0, 0, 0.3" keeps the #444 before it)
                    if (p === 'fillStyle') st.fill = !c || typeof v !== 'string' ? null : cssOk(v) ? v : st.fill;
                    else if (p === 'strokeStyle') st.stroke = !c || typeof v !== 'string' ? null : cssOk(v) ? v : st.stroke;
                    else if (p === 'lineWidth') st.width = !c || typeof v !== 'number' ? null : v > 0 && isFinite(v) ? v : st.width;
                    else if (p === 'globalAlpha') st.alpha = !c || typeof v !== 'number' ? null : v >= 0 && v <= 1 ? v : st.alpha;
                    else if (p === 'lineCap') { if (c && (v === 'butt' || v === 'round' || v === 'square')) st.butt = v === 'butt' ? 1 : 0; else dirtyAll(s); }
                    else if (p === 'lineDashOffset') { if (c && typeof v === 'number') st.dashOff = v; else st.dash = null; }
                    else if (p === 'globalCompositeOperation') { if (!(c && v === 'source-over')) st.dirtyT = true; }
                    if (c && ['fillStyle', 'strokeStyle', 'lineWidth', 'globalAlpha', 'lineDashOffset'].includes(p)) rep.staticSites++;
                    continue;
                }
                if (e && e.type === 'CallExpression' && /^level\.(exit\.drawAndCheck|enter\.draw)$/.test(src(e.callee))) {   // (turn 357) the doors, in order with the decor
                    ops.push({ op: 'door', which: src(e.callee) === 'level.enter.draw' ? 'enter' : 'exit' }); rep.staticSites++;
                }
                const pure = !hasNonMathCall(s) && !hasCtx(s);
                if (pure) continue;
                dirtyAll(s);
                if (!(e && e.type === 'CallExpression' && /^level\.(exit\.drawAndCheck|enter\.draw|exit\.draw|playerExitCheck)$/.test(src(e.callee))) && !cannotDraw(s)) boundary(s);   // (the C draws / checks those at the layer's start)
            }
            if (blk.ops.some(o => o.length)) { blocks.push(blk); }
            /* (turn 365) each device's first logic / draw() call in this closure: the slot its C field runs at */
            const slots = stmtSlots.map((o, i) => { const k1 = i + 1 < stmtSlots.length ? stmtSlots[i + 1].k0 : when; return [o.s, k1 > o.k0 ? k1 : o.k0 + 1]; });
            for (const d of devices) {
                const nEl = d.t === 'portal' ? 4 : 1;   // the C's portal is 2 fields: e draws JS [e] and queries JS [e + 2]; el 2 / 3 (turn 367) are the map pieces' draw(): JS [2] / [3], read as the field's mapSeq
                for (let el = 0; el < nEl; el++) {
                    let seq = -1, drawSeq = -1, sub = 0;   // sub (turn 466): where the first logic call stands in the closure, so devices sharing a slot run in call order
                    for (const [st0, k] of slots) walk(st0, x => {
                        if (x.type !== 'CallExpression' || x.callee.type !== 'MemberExpression' || x.callee.computed) return;
                        let o = x.callee.object, idx = null;
                        if (o.type === 'MemberExpression' && o.computed) { idx = o.property.type === 'Literal' ? o.property.value : 'any'; o = o.object; }
                        if (o.type !== 'Identifier' || o.name !== d.v) return;
                        const m = x.callee.property.name, isDraw = m === 'draw';
                        if (d.t === 'portal' && el >= 2) { if (!isDraw || idx === null || (idx !== 'any' && idx !== el)) return; }   // the map pieces: draw() only
                        else if (d.t === 'portal' && idx !== null && idx !== 'any' && idx !== (isDraw ? el : el + 2)) return;
                        if (isDraw) { if (drawSeq < 0) drawSeq = k; } else if (DEV_LOGIC.test(m)) { if (seq < 0) { seq = k; sub = x.start + 1; } }
                    });
                    if (seq > 0 || drawSeq > 1 || (el >= 2 && drawSeq > 0)) devSlots.push({ level: name, layer, flip: blk.flip, type: d.t, ord: d.ord, el, seq, drawSeq, sub });
                }
            }
        }
    }
    report.totals.ctxSites += rep.ctxSites; report.totals.staticSites += rep.staticSites;
}

/* ---- emit ---- */
const out = blocks.map(b => ({ level: b.level, layer: b.layer, flip: b.flip, segs: b.ops, bounds: b.bounds }));
for (const b of out) for (const o of b.segs.flat()) if (o.op !== 'path' && o.op !== 'door') report.totals.drawOps++;
report.totals.blocks = out.length;
fs.writeFileSync(path.join(__dirname, 'level_decor.json'), JSON.stringify(out));
const num = v => { if (!Number.isFinite(v)) throw new Error('non-finite ' + v); return (Object.is(v, -0) ? '-0.0' : String(v)); };
const str = s => JSON.stringify(s);
const CMD = { moveTo: 'DC_M', lineTo: 'DC_L', closePath: 'DC_Z', rect: 'DC_R', arc: 'DC_A' };
let h = '/* level_decor_gen.h -- GENERATED by tools/gen_level_decor.js from level.js (turn 335). Do not edit.\n' +
    ' * The levels\' static decorations: canvas calls in level.custom / customTopLayer whose arguments are constants.\n' +
    ' * Checked against n-gon\'s own closures by tools/check_level_decor.js. */\n';
let k = 0; const rows = [];
for (const b of out) for (const [when, ops] of b.segs.entries()) {
    if (!ops.length) continue;
    const lines = [];
    for (const o of ops) {
        if (o.op === 'path') { lines.push('    { DC_BEGIN, {0}, NULL },'); for (const c of o.cmds) { const [m, ...a] = c; lines.push(`    { ${CMD[m]}, { ${a.map(x => num(typeof x === 'boolean' ? (x ? 1 : 0) : x)).join(', ') || '0'} }, NULL },`); } }
        else if (o.op === 'fill') lines.push(`    { DC_FILL, { ${num(o.alpha)} }, ${str(o.style)} },`);
        else if (o.op === 'stroke') lines.push(`    { DC_STROKE, { ${num(o.width)}, ${num(o.alpha)}, ${num(o.dash[0])}, ${num(o.dash[1])}, ${num(o.dashOff)}${o.butt ? ', 1' : ''} }, ${str(o.style)} },`);
        else if (o.op === 'fillRect') lines.push(`    { DC_FILLRECT, { ${o.r.map(num).join(', ')}, ${num(o.alpha)} }, ${str(o.style)} },`);
        else if (o.op === 'door') lines.push(`    { ${o.which === 'enter' ? 'DC_DOOR_ENTER' : 'DC_DOOR_EXIT'}, {0}, NULL },`);
        else if (o.op === 'strokeRect') lines.push(`    { DC_STROKERECT, { ${o.r.map(num).join(', ')}, ${num(o.width)}, ${num(o.alpha)}, ${num(o.dash[0])}, ${num(o.dash[1])} }, ${str(o.style)} },`);
    }
    h += `static const DecorOp DECOR_${k}[] = {   /* ${b.level} ${b.layer ? 'customTopLayer' : 'custom'}${b.flip === 2 ? '' : b.flip ? ' (flipped)' : ' (not flipped)'}${when ? `, segment ${when} of ${b.segs.length - 1}: after \`${b.bounds[when - 1].replace(/\*\//g, '* /')}\`` : ', segment 0'} */\n${lines.join('\n')}\n};\n`;
    rows.push(`    { ${str(b.level)}, ${b.layer}, ${b.flip}, ${when}, DECOR_${k}, ${lines.length} },`);
    k++;
}
h += 'static const struct { const char *level; int layer, flip, when; const DecorOp *ops; int n; } LEVEL_DECOR[] = {\n' + rows.join('\n') + '\n    { NULL, 0, 0, 0, NULL, 0 }\n};\n';
/* (turn 365) the boundaries: statement k of a layer's closure that may draw, for level_decor_slot() */
const brows = [];
for (const b of out) b.bounds.forEach((t, i) => brows.push(`    { ${str(b.level)}, ${b.layer}, ${b.flip}, ${i + 1}, ${str(t)} },`));
h += 'static const struct { const char *level; int layer, flip, k; const char *stmt; } LEVEL_DECOR_BOUNDS[] = {\n' + brows.join('\n') + '\n    { NULL, 0, 0, 0, NULL }\n};\n';
/* (turn 365) the devices' slots: { level, layer, flip, type, ordinal, C element, seq, drawSeq, sub } (-1: not called; sub, turn 466: the
 * first logic call's source offset + 1, the order within a slot) */
h += 'static const struct { const char *level; int layer, flip; const char *type; int ord, el, seq, drawSeq, sub; } LEVEL_DEV_SLOTS[] = {\n' +
    devSlots.map(d => `    { ${str(d.level)}, ${d.layer}, ${d.flip}, ${str(d.type)}, ${d.ord}, ${d.el}, ${d.seq}, ${d.drawSeq}, ${d.sub} },`).join('\n') + '\n    { NULL, 0, 0, NULL, 0, 0, 0, 0, 0 }\n};\n';
console.log('devices placed past boundary 1:', devSlots.length);
fs.writeFileSync(path.join(ROOT, 'src/level_decor_gen.h'), h);
const t = report.totals;
console.log(`levels ${levelFns.length} | ctx sites in custom/top closures ${t.ctxSites} | static ${t.staticSites} (${(100 * t.staticSites / t.ctxSites).toFixed(1)}%) | draw ops ${t.drawOps} | tables ${k}`);
fs.writeFileSync(path.join(__dirname, 'level_decor_report.json'), JSON.stringify(report, null, 1));
