#!/bin/bash
# cl2.sh level step JA JB CA CB: per-contact intermediates diff
L=$1; T=$2
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=0.99#$L&every=$((T+2))&prec=1&clog2=$T,$3,$4" /tmp/t422/Jp.png 25000 "JSON.stringify(window.CL2)" > /tmp/t422/Jcl2x.json) & CLOG2=$T,$5,$6 CMP_EVERY=$((T+2)) NGON_CONST_RANDOM=0.99 NGON_LEVELCMP=$L timeout 120 /tmp/cmp/ngon_cmp 2>/dev/null | grep "^CL2" > /tmp/t422/Ccl2x.txt; wait
python3 - <<'PY'
import json
J=json.loads(json.loads(open('/tmp/t422/Jcl2x.json').read()))
C=[l.split()[1:] for l in open('/tmp/t422/Ccl2x.txt')]
names=['vx','vy','F','H','j','W','n','o','gAx','gAy','gBx','gBy','wA','wB','NI','TI']
print('n',len(J),len(C))
for a,c in zip(J,C):
    cv=[float(x) for x in c[2:18]]
    d=[(nm,repr(p),repr(q)) for nm,p,q in zip(names,a[3:19],cv) if p!=q and not (abs(p)>1e300 and abs(q)>1e300)]
    print('it',a[0],'idx',a[1], d)
PY
