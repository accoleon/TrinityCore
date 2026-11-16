#!/usr/bin/env bash
# One staged pull (item 1032 run 2): pull.sh <healer> <label> <tx> <ty> <tz> [mobs=3]
# Tank Halsey at (tx,ty,tz); the healer 4 yd behind-left, Waylen 4 yd behind-right (same z);
# full health and mana; <mobs> x Frantic Geist (47131, 30 s despawn) on Halsey; Halsey hurt 3%/s for 25 s.
H=$1; L=$2; X=$3; Y=$4; Z=$5; N=${6:-3}
C=/home/accoleon/wowmidnight/stacks/active/slice-i1032/tree/docs/evidence/healer-idle-1032/con.sh
cmds=("revive Halsey" "revive $H" "revive Waylen"
  "bots place Halsey 33 $X $Y $Z"
  "bots place $H 33 $(awk "BEGIN{print $X-3}") $(awk "BEGIN{print $Y-3}") $Z"
  "bots place Waylen 33 $(awk "BEGIN{print $X+3}") $(awk "BEGIN{print $Y-3}") $Z"
  "bots set Halsey hp 100" "bots set $H hp 100" "bots set Waylen hp 100"
  "bots set $H power 0 100000" "bots set Waylen power 0 100000"
  "bots eventlog label $L")
for i in $(seq 1 "$N"); do cmds+=("bots enemycast Halsey 47131 0"); done
cmds+=("bots hurt Halsey 3 25")
$C "${cmds[@]}"
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1032 wait --for 33 >/dev/null 2>&1
$C "bots position $H" | head -2
