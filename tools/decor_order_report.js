#!/usr/bin/env node
/* decor_order_report.js (turn 365): where the generated decor segments still need the level's own C code.
 * A middle segment (1 <= k < last) is in n-gon's order only if everything at the boundaries after it is drawn at its
 * own slot. Devices get theirs from LEVEL_DEV_SLOTS; any other boundary is the level's own drawing (a custom field, or
 * a draw the C does not have). This lists, per layer, the boundaries after the first middle segment that are not
 * devices: each is either not drawn by the C (fine for order) or needs level_decor_seg / a slot in level.c.
 * Usage: node tools/decor_order_report.js [-v] */
'use strict';
const fs = require('fs'), path = require('path');
const b = JSON.parse(fs.readFileSync(path.join(__dirname, 'level_decor.json'), 'utf8'));
const h = fs.readFileSync(path.join(__dirname, '..', 'src/level_decor_gen.h'), 'utf8');
const rows = [...h.matchAll(/\{ "(\w+)", (\d), (\d), "(\w+)", (\d+), (\d), (-?\d+), (-?\d+) \}/g)]
    .map(m => ({ level: m[1], layer: +m[2], flip: +m[3], seq: +m[7], draw: +m[8] }));
const verbose = process.argv.includes('-v');
let n = 0;
for (const x of b) {
    const D = x.segs.length - 1, mids = [];
    for (let k = 1; k < D; k++) if (x.segs[k].length) mids.push(k);
    if (!mids.length) continue;
    const dev = new Set(rows.filter(r => r.level === x.level && r.layer === x.layer && (r.flip === 2 || x.flip === 2 || r.flip === x.flip))
        .flatMap(r => [r.seq, r.draw]).filter(v => v > 0));
    const own = [];
    for (let k = mids[0] + 1; k <= D; k++) if (!dev.has(k)) own.push(k + ': ' + x.bounds[k - 1].slice(0, 60));
    if (!own.length) continue;
    n++;
    console.log(`${x.level} ${x.layer ? 'customTopLayer' : 'custom'}${x.flip === 2 ? '' : x.flip ? ' (flipped)' : ' (not flipped)'}: middle segments ${mids.join(',')} of ${D}; ${own.length} own boundaries after`);
    if (verbose) for (const o of own) console.log('    ' + o);
}
console.log(`layers to check by hand: ${n}`);
