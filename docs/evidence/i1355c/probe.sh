#!/usr/bin/env bash
# Item 1355: `.bots eyes` at the four shelter-2 tank spots in Den of Nalorakk (map 2825), the follower on the tank's
# own spot and 3/5/7 yd west (+y) and south (-x) of it, on the highest standable surface under the tank's z + 2.
# SPOTS overrides the tank spots (x,y,z separated by spaces). The probe bot (eye height = its collision height, phase, instance) is $1 (default Zeyet).
cd /home/accoleon/wowmidnight || exit 1
BOT=${1:-Zeyet}
con() { tools/observe/observe slice-i1355b console "$1" 2>&1; }
ground() { # x y ztop -> highest surface with headroom under ztop
  con "bots floors 2825 $1 $2 $BOT" | awk -v top="$3" '/ z [0-9.-]+ gap_above/ { z=$2; if ($0 ~ /headroom 1/ && z <= top && z > best) best=z } BEGIN{best=-1e9} END{print best}'
}
SPOTS=${SPOTS:-"4433.99,-5502.09,98.50 4435.1,-5501.9,99.21 4436.4,-5501.5,99.92 4437.3,-5502.8,100.15"}
for spot in $SPOTS; do
  spot=${spot//,/ }
  set -- $spot; tx=$1; ty=$2; tz=$3
  echo "=== tank ($tx, $ty, $tz)"
  con "bots floors 2825 $tx $ty $BOT" | sed 's/^/  /'
  for off in "0 0" "0 3" "0 5" "0 7" "-3 0" "-5 0" "-7 0"; do
    set -- $off
    fx=$(awk -v a="$tx" -v b="$1" "BEGIN{printf \"%.2f\", a+b}"); fy=$(awk -v a="$ty" -v b="$2" "BEGIN{printf \"%.2f\", a+b}")
    fz=$(ground "$fx" "$fy" "$(awk -v a="$tz" "BEGIN{print a+2}")")
    echo "--- follower offset ($1, $2): ($fx, $fy, $fz)"
    con "bots eyes 2825 $tx $ty $tz $fx $fy $fz $BOT"
  done
done
