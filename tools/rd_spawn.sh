#!/bin/bash
# tools/rd_spawn.sh NAME [JSFILE]: n-gon's method NAME (spawn.js by default), logic only (no drawing)
f=${2:-/mnt/project/spawn.js}
s=$(grep -nE "^    $1\(" "$f" | head -1 | cut -d: -f1); e=$(awk -v N=$s 'NR>N && /^    [a-zA-Z0-9_]+\(/ {print NR; exit}' "$f")
echo "== $1 $s-$e"
sed -n "${s},${e}p" "$f" | tr -d '\r' | grep -vE "^\s*$|^\s*//|^\s*ctx\.|drawList\.push|^\s*(x|y|radius|color|time): |^\s*\}\);?$" | sed 's/^        //' | sed -E 's/ +\/\/.*$//' | cut -c1-140
