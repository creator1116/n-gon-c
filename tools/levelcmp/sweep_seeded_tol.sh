#!/bin/bash
# turn 454: the seeded sweep. Every level on the mulberry32 sequence (?r=s<seed> / NGON_SEQ_RANDOM), TOL 1e-6, 300 frames,
# frame 0 included (no SKIP0): it checks the order of every Math.random draw, which a constant random cannot see.
# Usage: sweep_seeded.sh SEED [levels...]
cd /home/claude/n-gon-c
S=${1:-11}; shift
pgrep -f "http.server 8765" >/dev/null || (cd /tmp/brw/ng && python3 -m http.server 8765 >/dev/null 2>&1 &)
sleep 1
LV=${*:-$(cat /tmp/t423/levels.txt)}
for L in $LV; do [ "$L" = door ] && continue; [ "$L" = template ] && continue
  for try in 1 2 3; do
    out=$(TOL=${TOL:-1e-6} timeout 300 bash tools/levelcmp/allst2.sh $L 300 s$S 2>&1 | tail -3 | tr '\n' ' ')
    case "$out" in *"NO DATA"*|"") continue;; esac
    break
  done
  echo "$L [s$S]: $out"
done
echo SWEEPDONE
