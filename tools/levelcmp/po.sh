#!/bin/bash
# po.sh LEVEL FRAME SEED JSID CID: position-pass log both sides
L=$1; F=$2; SD=$3; J=$4; C=$5; cd /home/claude/n-gon-c
(cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$SD#$L&every=$((F+151))&prec=1&allst=$((F+1))${MOBAT:+&mobat=$MOBAT}${BOTS:+&bots=$BOTS}&poslog=$((601+F)),$J" /tmp/t453/p.png 40000 "JSON.stringify(PO)" 2>&1 | tail -1 > /tmp/t453/poJ.json) &
NGON_SEQ_RANDOM=${SD#s} PLOG=$F,$C ALLST=$((F+1)) CMP_EVERY=$((F+151)) NGON_CONST_RANDOM=$SD NGON_LEVELCMP=$L timeout 280 /tmp/cmp/ngon_cmp2 2>/dev/null | grep -E "^(P[IS]|AX|VX) " > /tmp/t453/poC.txt; wait
python3 - <<'P'
import json
J=json.loads(json.loads(open('/tmp/t453/poJ.json').read())); C=[l.split() for l in open('/tmp/t453/poC.txt')]
print('J',len(J),'C',len(C))
for a,b in zip(J,C):
    ja=[str(x) for x in a]; print('J',' '.join(ja)[:400]); print('C',' '.join(b)[:400])
P
