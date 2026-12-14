#!/bin/bash
# full.sh level Jid Cid every -> first frame any of x,y,px,py,a,ap differs
L=$1; J=$2; C=$3; E=$4; R=${5:-0.99}
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$R#$L&every=$E&prec=1&ids=$J&pairt=$E" /tmp/t422/Jp.png 25000 "JSON.stringify(S.be)" > /tmp/t422/Jbe$J.json) & CMP_TRACE=$C CMP_EVERY=$E NGON_CONST_RANDOM=$R NGON_LEVELCMP=$L timeout 120 /tmp/cmp/ngon_cmp 2>/dev/null | grep "^TE" > /tmp/t422/Cte$C.txt; wait
python3 - $J $C <<'PY'
import json,sys
Jid,Cid=sys.argv[1:]
J=json.loads(json.loads(open(f'/tmp/t422/Jbe{Jid}.json').read()))
C={int(l.split()[1]):[float(x) for x in l.split()[2:]] for l in open(f'/tmp/t422/Cte{Cid}.txt')}
n=['x','y','px','py','a','ap','pix','piy']
for b in J:
    t=b[0]; c=C.get(t)
    if c is None: continue
    j=[b[1],b[2],b[3],b[4],b[15],b[16],b[20],b[21]]; cc=[c[0],c[1],c[2],c[3],c[8],c[9],c[11],c[12]]
    d=[(k,p,q) for k,p,q in zip(n,j,cc) if p!=q]
    if d: print(Jid,'t',t,d); break
else: print(Jid,'none through', J[-1][0] if J else '-')
PY
