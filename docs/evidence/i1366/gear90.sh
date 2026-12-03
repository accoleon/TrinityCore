#!/usr/bin/env bash
# Level-90 ilvl-219 pieces through `.bots give` (the item 1219 lists: tank = Protection Warrior, plate = Holy Paladin,
# cloth = Frost Mage, also the two priests), one piece per bot per round and a wait for the gear scan to equip it.
# Leather (druid, monk) and mail (shaman, evoker) have only these ilvl-219 int pieces in ItemSparse: feet, hands
# (leather also a robe), plus the shared neck, ring, cloak and staff; their other slots stay on what the bot wears.
D=$(dirname "$0"); C=$D/con.sh; . $D/parties.sh
TANK="281239 271454 284219 271453 277898 277881 271452 280036 271451 268206 268196"
PLATE="281239 271454 284219 271453 277898 280038 271452 280036 277886 281029 271460 268210 268262 271444 271462 277881 271461"
CLOTH="271874 271434 277895 271561 281235 280040 271560 277894 271559 268199 277886 281029"
LEATHER="268235 280039 280033 277886 281029 271460 268199"
MAIL="280038 281238 277886 281029 271460 268199"
listfor() { case $1 in Qaheal) echo "$PLATE";; Qbheal|Qfheal) echo "$LEATHER";; Qcheal|Qdheal) echo "$CLOTH";; Qeheal|Qgheal) echo "$MAIL";; *tank) echo "$TANK";; *) echo "$CLOTH";; esac; }
for k in $(seq 1 17); do
  for b in $ALL; do i=$(listfor $b | cut -d' ' -f$k); [ -n "$i" ] && $C "bots give $b $i" | tail -1; done
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1366 wait --for 4 >/dev/null 2>&1; cd - >/dev/null
done
