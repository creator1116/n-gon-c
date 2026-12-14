#!/bin/bash
# vlog.sh level step "Jids" "Cids" : per-iteration velocity solve diff
L=$1; T=$2; J=$3; C=$4; R=${5:-0.99}
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$R#$L&every=$((T+2))&prec=1&vlog=$T,$J" /tmp/t422/Jp.png 25000 "JSON.stringify(window.VLOG)" > /tmp/t422/Jvl.json) & VLOG=$T,$C CMP_EVERY=$((T+2)) NGON_CONST_RANDOM=$R NGON_LEVELCMP=$L timeout 120 /tmp/cmp/ngon_cmp 2>/dev/null | grep "^V[BIW] " > /tmp/t422/Cvl.txt; wait
python3 - <<'PY'
import json
J=json.loads(json.loads(open('/tmp/t422/Jvl.json').read()))
C=[l.split() for l in open('/tmp/t422/Cvl.txt')]
jw=[x for x in J if x[0]=='W']; cw=[x for x in C if x[0]=='VW']
for a,c in zip(jw,cw):
    jv=[v for ct in a[3] for v in ct[2:]]; import re; cv=[float(v) for v in re.findall(r'(-?[\d.e+-]+)\]|(?<=\d )(-?[\d.e+-]+)(?= )', ' '.join(c[3:])) if v] if False else None
for a in jw: print('JW',a[1],a[2],[(ct[0],ct[1],ct[2],ct[3]) for ct in a[3]])
for c in cw: print('CW',' '.join(c[1:]))
jb=[x for x in J if x[0]=='B']; cb=[x for x in C if x[0]=='VB']
for a in jb:
    for c in cb:
        pass
print('JB',[(a[1],a[2:]) for a in jb]); print('CB',[c[1:] for c in cb])
ji=[x for x in J if x[0]=='I']; ci=[x for x in C if x[0]=='VI']
for a,c in zip(ji,ci):
    jv=[v for ct in a[4] for v in ct[2:]]; cv=[float(v) for v in c[4:]]
    d=[(p,q) for p,q in zip(jv,cv) if p!=q]
    print('iter',a[1],a[2],a[3],'C',c[1:4], 'DIFF' if d else 'same', d[:2])
PY
