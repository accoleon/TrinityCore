#!/usr/bin/env bash
# Re-gear after a level change sold the level-90 sets (item 1073 run 3): one piece per bot per round, a wait for the
# gear scan to equip it, so a nearly full backpack (one free slot) takes the whole set. Items as gear90.sh, corrected.
C=/home/accoleon/wowmidnight/stacks/active/slice-i1073/tree/docs/evidence/melee-healer-1073/con.sh
declare -A SET
SET[Halsey]="281239 271454 284219 271453 277898 277881 271452 280036 268206 268196"
SET[Wgwarr]="281239 271454 284219 271453 277898 277881 271452 280036 268206 268196"
SET[Lumira]="271462 271461 280036 268262"
SET[Jayson]="277888 277890 281236 271516 268225 280039 271515 271520 277882"
SET[Waylen]="271874 271434 277895 271561 281235 280040 271560 277894 268199"
SET[Wgmage]="271874 271434 277895 271561 281235 280040 271560 277894 273783"
for k in $(seq 1 10); do
  for b in Halsey Wgwarr Lumira Jayson Waylen Wgmage; do
    i=$(echo ${SET[$b]} | cut -d' ' -f$k)
    [ -n "$i" ] && $C "bots give $b $i" | tail -1
  done
  cd /home/accoleon/wowmidnight && tools/observe/observe slice-i1073 wait --for 6 >/dev/null 2>&1
done
