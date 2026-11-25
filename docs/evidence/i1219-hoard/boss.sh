#!/usr/bin/env bash
# Place one party at a boss: boss.sh "<tank> <healer> <dps> <dps> <dps>" <x> <y> <z> <dx> <dy>
# The tank stands at the boss point + (dx, dy), the others at + 2*(dx, dy) spread 3 yd; full health and mana.
D=$(dirname "$0"); C=$D/con.sh
set -- $1 "${@:2}"; T=$1; H=$2; M1=$3; M2=$4; M3=$5; X=$6; Y=$7; Z=$8; DX=$9; DY=${10}
at() { awk "BEGIN{printf \"%.2f %.2f\", $X+$1*$DX+$2, $Y+$1*$DY+$3}"; }
cmds=()
for b in $T $H $M1 $M2 $M3; do cmds+=("revive $b"); done
for b in $T $H $M1 $M2 $M3; do cmds+=("bots set $b hp 100"); done
for b in $H $M1 $M2 $M3; do cmds+=("bots set $b power 0 1000000"); done
cmds+=("bots place $H 2825 $(at 2 0 0) $Z" "bots place $M1 2825 $(at 2 3 0) $Z"
  "bots place $M2 2825 $(at 2 0 3) $Z" "bots place $M3 2825 $(at 2 -3 -3) $Z")  # the tank last: its pull makes the zone "in combat" and the core refuses the others' transfer
cmds+=("bots place $T 2825 $(at 1 0 0) $Z")
$C "${cmds[@]}" | grep -v "^>" | grep -iv "revived\|is not dead\|set to" 
