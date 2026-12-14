#!/bin/bash
# pl.sh LEVEL FRAME SEED: first pair whose solver output differs (JS &pairlog vs C CLOG2=F,-2,0), 4 passes
L=$1; F=$2; SD=${3:-s7}; cd /home/claude/n-gon-c
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$SD#$L&every=$((F+151))&prec=1&allst=$((F+1))${MOBAT:+&mobat=$MOBAT}${BOTS:+&bots=$BOTS}&pairlog=$((601+F))" /tmp/t453/p.png 40000 "JSON.stringify(PL)" 2>&1 | tail -1 > /tmp/t453/plJ.json) &
NGON_SEQ_RANDOM=${SD#s} CLOG2=$F,-2,0 ALLST=$((F+1)) CMP_EVERY=$((F+151)) NGON_CONST_RANDOM=$SD NGON_LEVELCMP=$L timeout 280 /tmp/cmp/ngon_cmp2 2>/dev/null | grep "^PL" > /tmp/t453/plC.txt; wait
python3 - <<'P'
import json
J=json.loads(json.loads(open('/tmp/t453/plJ.json').read())); C=[l.split() for l in open('/tmp/t453/plC.txt')]
print(len(J),len(C)); n=len(J)//4 if J else 0
for i in range(min(len(J),len(C))):
    j=J[i]; c=C[i]
    if j[10]!=int(c[9]): print('pass',i//n,'idx',i%n,'contacts',j[10],c[9],j[:4],c[1:3]); break
    jv=j[4:10]+j[11:]; cv=[float(x) for x in c[3:9]+c[10:]]
    d=[(k,a,b) for k,(a,b) in enumerate(zip(jv,cv)) if abs(a-b)>float(__import__("os").environ.get("PT","1e-13"))*max(1,abs(a))]
    if d: print('pass',i//n,'idx',i%n,'JS',j[0],j[1],j[2],j[3],'C',c[1],c[2],d[:4]); break
else: print('pair data equal')
P
