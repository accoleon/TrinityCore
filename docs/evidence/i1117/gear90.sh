#!/usr/bin/env bash
# Level-90 sets, item 1073's gear90.sh / regear90.sh lists (tank = Halsey's, healer = Lumira's, mage = Waylen's),
# one piece per bot per round and a wait for the gear scan to equip it.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
TANK="281239 271454 284219 271453 277898 277881 271452 280036 271451 268206 268196"
HEAL="281239 271454 284219 271453 277898 280038 271452 280036 277886 281029 271460 268210 268262 271444 271462 277881 271461"
MAGE="271874 271434 277895 271561 281235 280040 271560 277894 271559 268199 277886 281029"
for k in $(seq 1 17); do
  for b in $TANKS; do i=$(echo $TANK | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  for b in $HEALS; do i=$(echo $HEAL | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  for b in $MAGES; do i=$(echo $MAGE | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1117 wait --for 4 >/dev/null 2>&1; cd - >/dev/null
done
