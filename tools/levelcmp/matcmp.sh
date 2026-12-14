#!/bin/bash
# turn 466: the audit of blocks built with no options. Every moving body's material at frame 0 (friction, frictionStatic,
# frictionAir, restitution, mass, collision category and mask), n-gon (probeL.js &mat) against the C (MATDUMP=1), zipped in
# id order as allst2.sh zips the state. Usage: matcmp.sh [levels...]   BIN: the -DNGON_CMP binary.
cd /home/claude/n-gon-c; BIN=${BIN:-/tmp/cmp/ngon_cmp2}; mkdir -p /tmp/t466
F=${F:-0}   # frame to dump (turn 467)
LV=${*:-$(cat /tmp/t423/levels.txt)}
for L in $LV; do [ "$L" = door ] && continue; [ "$L" = template ] && continue
  R=${SEED:-0.99}; [ -z "$SEED" ] && case $L in labs|final|tlinat) R=s7;; esac
  case $R in s*) export NGON_SEQ_RANDOM=${R#s};; *) unset NGON_SEQ_RANDOM;; esac
  (cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$R#$L&every=$((F+2))&prec=1&allst=$((F+1))&mat=$F&frames=$((F+3))${GUN:+&gun=$GUN}${GUNAT:+&gunat=$GUNAT}${MOBAT:+&mobat=$MOBAT}${BOTS:+&bots=$BOTS}${BOTAT:+&botat=$BOTAT}" /tmp/t466/m_$L.png ${TMO:-30000} "JSON.stringify(window.MAT)" 2>/dev/null | tail -1 > /tmp/t466/JM_$L.json)
  CMP_FRAMES=$((F+3)) MATDUMP=$F ALLST=$((F+1)) CMP_EVERY=$((F+2)) NGON_CONST_RANDOM=$R NGON_LEVELCMP=$L timeout 200 $BIN 2>/dev/null | grep "^MT " > /tmp/t466/CM_$L.txt
  python3 - $L <<'PY'
import json, sys
L = sys.argv[1]
try: J = json.loads(json.loads(open(f'/tmp/t466/JM_{L}.json').read()))
except Exception: print(L, 'NO DATA'); sys.exit()
C = sorted([[int(w[1])] + [float(x) for x in w[2:7]] + [int(w[7]), int(w[8]), float(w[9])] for w in (l.split() for l in open(f'/tmp/t466/CM_{L}.txt'))], key=lambda r: r[0])
if len(J) != len(C): print(L, 'COUNT', len(J), len(C))
names = ['friction', 'frictionStatic', 'frictionAir', 'restitution', 'mass', 'category', 'mask', 'inertia']
JC = [(0x1, 1), (0x10, 2), (0x100, 4), (0x100000, 8), (0x1000000, 16), (0x10000000, 32), (0x1000, 64), (0x10000, 128)]   # n-gon's cat -> the C's
def jcat(v):
    if v is None: return 0
    v = int(v) & 0xffffffff
    return sum(c for j, c in JC if v & j)
for a in J: a[6], a[7] = jcat(a[6]), jcat(a[7])
for b in C: b[6], b[7] = b[6] & 0xff, b[7] & 0xff
bad = []
for a, b in zip(J, C):
    for k, n in enumerate(names):
        x, y = a[k + 1], b[k + 1]
        if x is None: x = float('inf')
        if n == 'inertia' and x == float('inf') and y == 0: continue   # inertia: Infinity is the C's 0 (inv_inertia_v)
        if x != y: bad.append((a[0], b[0], n, x, y))   # exact since turn 467 (mass had a 1e-9 relative slack)
print(L, 'same' if not bad else 'DIFF', len(J), bad[:6])
PY
done
