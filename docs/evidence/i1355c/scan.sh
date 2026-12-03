#!/usr/bin/env bash
# Item 1355: `.bots eyes` from a tank spot to points on rings around it (12 bearings, radii given), the follower on the
# highest standable surface under the tank's z + 4; prints the raw and EyeZ meets at eye height x1.0 and x1.3.
# usage: scan.sh <tx> <ty> <tz> <radius>... ; probe bot $BOT (default Zeyet) must be on map 2825.
cd /home/accoleon/wowmidnight || exit 1
BOT=${BOT:-Zeyet}
tx=$1; ty=$2; tz=$3; shift 3
con() { tools/observe/observe slice-i1355b console "$1" 2>&1; }
for r in "$@"; do
  for b in 0 30 60 90 120 150 180 210 240 270 300 330; do
    read fx fy < <(awk -v x="$tx" -v y="$ty" -v r="$r" -v b="$b" 'BEGIN{a=b*3.14159265/180; printf "%.2f %.2f\n", x+r*cos(a), y+r*sin(a)}')
    fz=$(con "bots floors 2825 $fx $fy $BOT" | awk -v top="$(awk -v a="$tz" 'BEGIN{print a+4}')" 'BEGIN{best=-1e9} $1=="z" && $3=="gap_above" { z=$2+0; if ($0 ~ /headroom 1/ && z <= top && z > best) best=z } END{print best}')
    [ "$fz" = "-1000000000" ] && { echo "r=$r b=$b ($fx,$fy) no floor"; continue; }
    out=$(con "bots eyes 2825 $tx $ty $tz $fx $fy $fz $BOT")
    echo "r=$r b=$b ($fx,$fy,$fz) $(echo "$out" | grep -E '^  height' | sed -E 's/^  height ([0-9.]+) \(x([0-9.]+)\): raw eyes z ([0-9.]+) \/ ([0-9.]+) meet ([01]); EyeZ ([0-9.]+) \/ ([0-9.]+) meet ([01])/x\2 raw \5 eyez \8 (A \6 B \7)/' | tr '\n' ' ')"
  done
done
