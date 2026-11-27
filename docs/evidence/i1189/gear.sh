#!/usr/bin/env bash
# Level-90 gear, item 1235 gear9.sh lists for tanks and mages; Mistweaver = the item level 219 leather intellect pieces ItemSparse
# holds (Veilshroud Grips 280033, Vestment of the Awakening 268235, Fetid Reliquary Treads 280039) plus the healer list's
# non-armor pieces (neck 277886, ring 281029, cloak 271460, one-hand mace 268210).
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
TANK="281239 271454 284219 271453 277898 277881 271452 280036 271451 268206 268196"
HEAL="280033 268235 280039 277886 281029 271460 268210"
MAGE="271874 271434 277895 271561 281235 280040 271560 277894 271559 268199 277886 281029"
for k in $(seq 1 12); do
  for b in $TANKS; do i=$(echo $TANK | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  for b in $HEALS; do i=$(echo $HEAL | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  for b in $MAGES; do i=$(echo $MAGE | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1189 wait --for 2 >/dev/null 2>&1; cd - >/dev/null
done
