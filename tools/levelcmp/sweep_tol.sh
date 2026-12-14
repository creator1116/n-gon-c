#!/bin/bash
# turn 451: the TOL 1e-6 sweep, 300 frames, one level at a time
cd /home/claude/n-gon-c
pgrep -f "http.server 8765" >/dev/null || (cd /tmp/brw/ng && python3 -m http.server 8765 >/dev/null 2>&1 &)
sleep 1
for L in $(cat /tmp/t423/levels.txt); do [ "$L" = door ] && continue;
  [ "$L" = template ] && continue
  R=0.99; case $L in labs|final|tlinat) R=s7;; esac
  for try in 1 2 3; do
    out=$(TOL=${TOL:-1e-6} SKIP0=1 timeout 300 bash tools/levelcmp/allst2.sh $L 300 $R 2>&1 | tail -3 | tr '\n' ' ')
    case "$out" in *"NO DATA"*|"") continue;; esac
    break
  done
  echo "$L [$R]: $out"
done
echo SWEEPDONE
