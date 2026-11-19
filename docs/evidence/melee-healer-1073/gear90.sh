#!/usr/bin/env bash
# Level-90 sets (item 1073), picked from client data (ItemSparse ExpansionID 11, RequiredLevel 90, ItemLevel 219,
# Material per armor type, the class's own cloak by AllowableClass, Item.SubclassID per weapon), handed to each bot
# with `.bots give` (the bag path `.additem` uses; `.additem` itself is in-game only); BotGearMgr equips them.
C=/home/accoleon/wowmidnight/stacks/active/slice-i1073/tree/docs/evidence/melee-healer-1073/con.sh
PLATE="281239 271454 284219 271453 277898 280038 271452 280036 277886 281029"
LEATHER="277888 277890 281236 271516 271518 271521 271515 271520 277886 281029"
CLOTH="271874 271562 277895 271561 281235 280040 271560 280033 277886 281029"
give() { b=$1; shift; for i in "$@"; do $C "bots give $b $i" | tail -1; done; }
give Halsey $PLATE 271451 268206 268196
give Wgwarr $PLATE 271451 268206 268196
give Lumira $PLATE 271460 268210 268262
give Jayson $LEATHER 271514 277882
give Waylen $CLOTH 271559 268199
give Wgmage $CLOTH 271559 273783
# Second pass, Item.SubclassID-checked and set pieces by AllowableClass: 280038 is mail and 280033 leather
# (ItemSparse Material does not tell), the Jade Warlord pieces are Warrior-only.
give Halsey 277881; give Wgwarr 277881
give Lumira 271444 271462 277881 271461
give Jayson 268225 280039 280033
give Waylen 271434 277894; give Wgmage 271434 277894
