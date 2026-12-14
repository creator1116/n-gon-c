#!/bin/bash
# allst.sh level N [R]: first frame where any non-static body's full state differs (bodies aligned by id order)
L=$1; N=$2; R=${3:-0.99}
case $R in s*) export NGON_SEQ_RANDOM=${R#s};; esac   # R=s<seed>: the seeded sequence on both sides (turn 427)
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$R#$L&every=$((N+1))&prec=1&allst=$N${MINE:+&mine=$MINE}${BOTS:+&bots=$BOTS}${BOTAT:+&botat=$BOTAT}${MOBAT:+&mobat=$MOBAT}${GUN:+&gun=$GUN}${GUNAT:+&gunat=$GUNAT}" /tmp/t423/x_Jp_$L.png 30000 "JSON.stringify(window.ALLST)" > /tmp/t423/x_Jall_$L.json) & ALLST=$N CMP_EVERY=$((N+1)) NGON_CONST_RANDOM=$R NGON_LEVELCMP=$L timeout 200 ${BIN:-/tmp/cmp/ngon_cmp2} 2>/dev/null | grep "^A[S]\? " > /tmp/t423/x_Call_$L.txt; wait
python3 - $L <<'PY'
import json,sys,os
L=sys.argv[1]
J=json.loads(json.loads(open(f'/tmp/t423/x_Jall_{L}.json').read()))
if not J: print('NO DATA: the page returned no frames (rerun)'); sys.exit(0)   # (turn 428: printed 'all equal through None')
C={}; cur=None
for l in open(f'/tmp/t423/x_Call_{L}.txt'):
    w=l.split()
    if w[0]=='AS': cur=int(w[1]); C[cur]=[]
    else: C[cur].append([int(w[1])]+[float(x) for x in w[2:]])
nm=['x','y','px','py','a','ap','pix','piy']
TOL=float(os.environ.get('TOL','0'))
for t,lst in J:
    c=sorted(C.get(t,[]),key=lambda r:r[0]); j=[r for r in lst]
    if t==0 and os.environ.get('SKIP0') and len(j)!=len(c): print('t0 skipped: count JS',len(j),'C',len(c)); continue
    if len(j)!=len(c): print('t',t,'count JS',len(j),'C',len(c)); 
    bad=[]
    for a,b in zip(j,c):
        d=[(n,p,q) for n,p,q in zip(nm,a[1:9],b[1:9]) if abs(float(p)-float(q))>TOL and not (p!=p and q!=q)]
        if d: bad.append((a[0],b[0],d[:3]))
    if bad or len(j)!=len(c):
        print('t',t,len(bad),'bodies differ'); [print('  J',x[0],'C',x[1],x[2]) for x in bad[:8]]; break
else: print('all equal through',J[-1][0] if J else None)
PY
