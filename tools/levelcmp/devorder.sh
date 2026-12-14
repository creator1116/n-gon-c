#!/bin/bash
# turn 466: the device-order audit. Every level's device method calls (boost.query, mover.push, button.query, door.openClose, ...)
# in cycles C0..C1, n-gon (probeL.js &devlog) against the C (DEVLOG, built with tools/levelcmp's -DNGON_CMP binary BIN).
# Usage: devorder.sh [C0 C1 [levels...]]   prints one line per level: "same" or the first differing call.
cd /home/claude/n-gon-c
C0=${1:-604}; C1=${2:-606}; shift 2 2>/dev/null; BIN=${BIN:-/tmp/cmp/ngon_cmp3}
LV=${*:-$(cat /tmp/t423/levels.txt)}
for L in $LV; do [ "$L" = door ] && continue; [ "$L" = template ] && continue
  R=${SEED:-0.99}; [ -z "$SEED" ] && case $L in labs|final|tlinat) R=s7;; esac
  case $R in s*) export NGON_SEQ_RANDOM=${R#s};; *) unset NGON_SEQ_RANDOM;; esac
  N=$((C1 - 600))
  (cd /tmp/brw/ng && node /tmp/brwtool/shot4.mjs "http://127.0.0.1:8765/indexL.html?r=$R#$L&every=$((N+1))&prec=1&allst=$N&devlog=$C0,$C1&frames=$((N+3))" /tmp/t466/q_$L.png ${TMO:-30000} "JSON.stringify(window.DEV)" 2>/dev/null | tail -1 > /tmp/t466/J_$L.json)
  CMP_FRAMES=$((N+3)) DEVLOG=$C0,$C1 ALLST=$N CMP_EVERY=$((N+1)) NGON_CONST_RANDOM=$R NGON_LEVELCMP=$L timeout 200 $BIN 2>&1 >/dev/null | grep "^DV " > /tmp/t466/C_$L.txt
  python3 tools/levelcmp/devorder_cmp.py $L
done