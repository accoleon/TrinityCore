#!/usr/bin/env bash
# Party C (item 1219): a second dungeon-finder party, because party B is a GM group (no console command removes a bot
# from a group, and the all-bot queue skips grouped bots). Same recipe as create.sh + gear90.sh.
D=$(dirname "$0"); C=$D/con.sh
TANKS="Rctank"; HEALS="Rcheal"; MAGES="Rcmagea Rcmageb Rcmagec"; ALL="$TANKS $HEALS $MAGES"
$C "bots create Rctank 1 1 0" "bots create Rcheal 1 2 1" "bots create Rcmagea 1 8 0" "bots create Rcmageb 1 8 1" "bots create Rcmagec 1 8 0"
for b in $ALL; do $C "bots mode $b staged" "bots login $b"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1219 wait --online $(echo $ALL | tr ' ' ',') --timeout 120 || exit 1; cd - >/dev/null
for b in $ALL; do $C "bots goal $b none" "character level $b 90"; done
cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1219 wait --for 5 >/dev/null; cd - >/dev/null
$C "bots spec Rctank 73" "bots spec Rcheal 65" "bots spec Rcmagea 64" "bots spec Rcmageb 64" "bots spec Rcmagec 64"
TANK="281239 271454 284219 271453 277898 277881 271452 280036 271451 268206 268196"
HEAL="281239 271454 284219 271453 277898 280038 271452 280036 277886 281029 271460 268210 268262 271444 271462 277881 271461"
MAGE="271874 271434 277895 271561 281235 280040 271560 277894 271559 268199 277886 281029"
for k in $(seq 1 17); do
  for b in $TANKS; do i=$(echo $TANK | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  for b in $HEALS; do i=$(echo $HEAL | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  for b in $MAGES; do i=$(echo $MAGE | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1219 wait --for 4 >/dev/null 2>&1; cd - >/dev/null
done
