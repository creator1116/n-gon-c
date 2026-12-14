#!/bin/bash
# turn 454: rl.sh LEVEL SEED [N] [FROMFRAME]: the first N Math.random draws on the seeded sequence, both sides, with the
# frame and the caller (JS: the stack's top two frames; C: addr2line of the return address, debug build /tmp/cmp/ngon_dbg
# from /tmp/cmp/build_dbg.sh). Printed side by side from FROMFRAME; the values always agree, the callers are the check.
L=$1; SD=$2; N=${3:-3000}; FROM=${4:-0}; cd /home/claude/n-gon-c
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=s$SD#$L&every=301&prec=1&allst=40${MOBAT:+&mobat=$MOBAT}${BOTS:+&bots=$BOTS}&rlog=$N" /tmp/t454/p.png 40000 "JSON.stringify(RL)" 2>&1 | tail -1 > /tmp/t454/rlJ.json) &
NGON_SEQ_RANDOM=$SD RLOG=$N ALLST=40 CMP_EVERY=301 NGON_CONST_RANDOM=s$SD NGON_LEVELCMP=$L timeout 200 /tmp/cmp/ngon_dbg 2>&1 >/dev/null | grep "^RL" > /tmp/t454/rlC.txt; wait
python3 - $FROM <<'P'
import json, subprocess, re, sys
FROM = int(sys.argv[1])
J = json.loads(json.loads(open('/tmp/t454/rlJ.json').read())); C = [l.split() for l in open('/tmp/t454/rlC.txt')]
out = subprocess.run(['addr2line', '-f', '-s', '-e', '/tmp/cmp/ngon_dbg'] + [c[3] for c in C], capture_output=True, text=True).stdout.split('\n')
j0 = J[0][1] if J else 0
print('draws JS', len(J), 'C', len(C))
WILD = ('srnd', 'mrnd', 'pu_rnd', 'level_rnd', 'b_rnd', 'p_rnd', 'cosmetic_rnd', 't_rnd', 'rnd')
def match(k):   # a loose check: the JS function's name inside the C function's, unless the C side is a draw wrapper
    js = re.findall(r'(\w+) \(?js/', J[k][2]); cf = out[2 * k]
    if not js or cf in WILD or cf.endswith('_rnd'): return True
    return any(n.lower() in cf.lower().replace('_', '') for n in js[:2])
bad = next((k for k in range(min(len(J), len(C))) if not match(k)), None)
print('first caller mismatch at draw', bad)
if FROM < 0 and bad is not None: FROM = -1; lo, hi = max(0, bad - 12), bad + 8
else: lo, hi = 0, min(len(J), len(C))
for k in range(lo, min(hi, len(J), len(C))):
    jt = J[k][1] - 601; ct = int(C[k][2]) + 1
    if FROM >= 0 and jt < FROM and ct < FROM: continue
    if jt < FROM and ct < FROM: continue
    jf = ' < '.join(a + '@' + b for a, b in re.findall(r'(\w+) \(?js/(\w+\.js:\d+)', J[k][2])[:2])
    print(k, 'f', jt, ct, jf[:95].ljust(95), '|', out[2 * k], out[2 * k + 1].replace(' (discriminator', ''))
P
