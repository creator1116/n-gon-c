#!/bin/bash
# run.sh level every [R]  -> /tmp/t422/J_$L.json and C_$L.txt
L=$1; E=$2; R=${3:-0.99}
cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$R#$L&every=$E&prec=1" /tmp/t422/J_$L.png 20000 "JSON.stringify(window.S)" > /tmp/t422/J_$L.json &
CMP_EVERY=$E NGON_CONST_RANDOM=$R NGON_LEVELCMP=$L timeout 120 /tmp/cmp/ngon_cmp > /tmp/t422/C_$L.txt 2>/dev/null
wait
