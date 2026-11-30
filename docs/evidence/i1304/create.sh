#!/usr/bin/env bash
# Create, stage and level 90 / spec / gear the party (item 1301 create9.sh, level9.sh, gear9.sh recipes).
D=$(dirname "$0"); C=$D/con.sh; . $D/party.sh
case "$1" in
create)
  for b in $TANKS; do $C "bots create $b 1 1 0"; done
  for b in $HEALS; do $C "bots create $b 1 2 1"; done
  g=0; for b in $MAGES; do $C "bots create $b 1 8 $g"; g=$((1-g)); done
  for b in $ALL; do $C "bots mode $b staged" "bots goal $b none"; done ;;
level)
  for b in $ALL; do $C "character level $b 90"; done
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1304 wait --for 5 >/dev/null; cd - >/dev/null
  for b in $TANKS; do $C "bots spec $b 73"; done
  for b in $HEALS; do $C "bots spec $b 65"; done
  for b in $MAGES; do $C "bots spec $b 64"; done ;;
gear)
  TANK="281239 271454 284219 271453 277898 277881 271452 280036 271451 268206 268196"
  HEAL="281239 271454 284219 271453 277898 280038 271452 280036 277886 281029 271460 268210 268262 271444 271462 277881 271461"
  MAGE="271874 271434 277895 271561 281235 280040 271560 277894 271559 268199 277886 281029"
  for k in $(seq 1 17); do
    for b in $TANKS; do i=$(echo $TANK | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
    for b in $HEALS; do i=$(echo $HEAL | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
    for b in $MAGES; do i=$(echo $MAGE | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
    cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1304 wait --for 2 >/dev/null 2>&1; cd - >/dev/null
  done ;;
esac
