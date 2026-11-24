#!/usr/bin/env bash
# One staged pull for all three parties at once (item 1073's pull.sh, three parties):
#   pull.sh <label> <map> <tx> <ty> <tz> <mob entry> [mobs=3] [hurt secs=12] [infusion 0|1]
# Each party is in its own instance copy, so all tanks stand at (tx,ty,tz); the healer 3 yd behind-left, the mage
# 3 yd behind-right; full health and mana; <mobs> x <mob entry> on each tank (`bots enemycast <tank> <entry> 0`);
# each tank hurt 3%/s for <hurt secs>.
SL=/home/accoleon/wowmidnight/stacks/active/slice-i1171/logs/worldserver/Server.log
echo "pull start ms $(date +%s%3N) server_log_line $(wc -l < $SL)"
L=$1; M=$2; X=$3; Y=$4; Z=$5; E=$6; N=${7:-3}; H=${8:-12}; INF=${9:-0}
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
# A staged bot's leveling route can stop on its guide step a few seconds after a login (Pool.logout step_stopped):
# log every member in, let the route settle, and log in again until all nine stay online.
cmds=(); for b in $ALL; do cmds+=("bots login $b"); done
for r in 1 2 3; do
  $C "${cmds[@]}" | grep -v -e "already" -e "^>"
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1171 wait --online $(echo $ALL | tr ' ' ',') --timeout 60 >/dev/null || exit 1
  tools/observe/observe slice-i1171 wait --for 6 >/dev/null 2>&1
  tools/observe/observe slice-i1171 wait --online $(echo $ALL | tr ' ' ',') --timeout 2 >/dev/null 2>&1 && { cd - >/dev/null; break; }
  cd - >/dev/null
done
HX=$(awk "BEGIN{print $X-3}"); HY=$(awk "BEGIN{print $Y-3}"); MX=$(awk "BEGIN{print $X+3}")
cmds=()
for p in "${PARTIES[@]}"; do
  set -- $p; T=$1; HL=$2; G=$3
  cmds+=("revive $T" "revive $HL" "revive $G"
    "bots place $T $M $X $Y $Z" "bots place $HL $M $HX $HY $Z" "bots place $G $M $MX $HY $Z")
done
for b in $ALL; do cmds+=("bots set $b hp 100"); done
for b in $HEALS $MAGES; do cmds+=("bots set $b power 0 1000000"); done
$C "${cmds[@]}" | grep -i -e "refused" -e "not online" -e "error"
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1171 wait --for 8 >/dev/null 2>&1; cd - >/dev/null
cmds=("bots eventlog label $L")
for h in $HEALS; do cmds+=("bots cast $h 31884 self 100"); [ "$INF" = 1 ] && cmds+=("bots aura $h 54149 add"); done
for i in $(seq 1 "$N"); do for t in $TANKS; do cmds+=("bots enemycast $t $E 0"); done; done
for t in $TANKS; do cmds+=("bots hurt $t 3 $H"); done
$C "${cmds[@]}" | grep -i -e "refused" -e "not online" -e "error" -e "no "
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1171 wait --for $((H + 8)) >/dev/null 2>&1; cd - >/dev/null
$C "bots aura Qholya 1241410" "bots aura Qholyb 1241410" "bots aura Qholyc 1241410" "bots position Qholya" "bots position Qholyb" "bots position Qholyc" | grep -v "^>" | cut -c1-200
echo "pull end ms $(date +%s%3N) server_log_line $(wc -l < $SL)"
