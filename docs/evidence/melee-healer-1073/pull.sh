#!/usr/bin/env bash
# One staged pull for both parties at once (item 1073, item 1032's recipe for two parties):
#   pull.sh <label> <map> <tx> <ty> <tz> <mob entry> [mobs=3]
# Party A: tank Halsey, healer Lumira (Holy Paladin 65), Waylen (Frost Mage 64).
# Party B: tank Wgwarr, healer Jayson (Mistweaver 270), Wgmage (Frost Mage 64).
# Each party is in its own instance copy, so both tanks stand at (tx,ty,tz); the healer 3 yd behind-left,
# the mage 3 yd behind-right (same z); full health and mana; <mobs> x <mob entry> on each tank
# (`.bots enemycast <tank> <entry> 0`, 30 s despawn); each tank hurt 3%/s for 25 s.
echo "pull start ms $(date +%s%3N)"
L=$1; M=$2; X=$3; Y=$4; Z=$5; E=$6; N=${7:-3}
C=/home/accoleon/wowmidnight/stacks/active/slice-i1073/tree/docs/evidence/melee-healer-1073/con.sh
# A grouped bot's leveling route still runs between pulls and stops (logging the bot out) when its step cannot
# progress from inside the instance: log every member in again first (a no-op when online).
$C "bots login Halsey" "bots login Lumira" "bots login Waylen" "bots login Wgwarr" "bots login Jayson" "bots login Wgmage" | grep -v "already"
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1073 wait --online Halsey,Lumira,Waylen,Wgwarr,Jayson,Wgmage --timeout 60 || exit 1
HX=$(awk "BEGIN{print $X-3}"); HY=$(awk "BEGIN{print $Y-3}"); MX=$(awk "BEGIN{print $X+3}")
cmds=()
for p in "Halsey Lumira Waylen" "Wgwarr Jayson Wgmage"; do
  set -- $p; T=$1; H=$2; G=$3
  cmds+=("revive $T" "revive $H" "revive $G"
    "bots place $T $M $X $Y $Z" "bots place $H $M $HX $HY $Z" "bots place $G $M $MX $HY $Z")
done
cmds+=("bots set Halsey hp 100" "bots set Lumira hp 100" "bots set Waylen hp 100"
  "bots set Wgwarr hp 100" "bots set Jayson hp 100" "bots set Wgmage hp 100"
  "bots set Lumira power 0 100000" "bots set Waylen power 0 100000"
  "bots set Jayson power 0 100000" "bots set Wgmage power 0 100000")
$C "${cmds[@]}"
# Let the placements land before the mobs come (a cross-map place is a far teleport).
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1073 wait --for 8 >/dev/null 2>&1
cmds=("bots eventlog label $L")
for i in $(seq 1 "$N"); do cmds+=("bots enemycast Halsey $E 0" "bots enemycast Wgwarr $E 0"); done
cmds+=("bots hurt Halsey 3 25" "bots hurt Wgwarr 3 25")
$C "${cmds[@]}"
tools/observe/observe slice-i1073 wait --for 33 >/dev/null 2>&1
$C "bots position Lumira" "bots position Jayson"
