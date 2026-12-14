#!/bin/sh
# Bit-for-bit check of jsmath.c's fast path against its slow path (turn 457). Usage: tools/jsmath_fast_check.sh [N]
set -e; cd "$(dirname "$0")/.."
P="-Djs_sin=PFX_sin -Djs_cos=PFX_cos -Djs_tan=PFX_tan -Djs_atan=PFX_atan -Djs_atan2=PFX_atan2 -Djs_asin=PFX_asin -Djs_acos=PFX_acos -Djs_exp=PFX_exp -Djs_log=PFX_log"
cc -std=c99 -O2 -c $(echo $P | sed s/PFX/fast/g) src/jsmath.c -o /tmp/jm_fast.o
cc -std=c99 -O2 -c -DJSMATH_SLOW_ONLY $(echo $P | sed s/PFX/slow/g) src/jsmath.c -o /tmp/jm_slow.o
cc -std=c99 -O2 tools/jsmath_fast_check.c /tmp/jm_fast.o /tmp/jm_slow.o -lm -o /tmp/jm_check
/tmp/jm_check "${1:-1000000}"
