#!/usr/bin/env bash
# Part 1: a questing bot staged on Darnassus Fishing Dailies step 4 (click Teldrassil Clam, quest 29321, Rut'theran) at the
# fishing trainer in Darnassus, 220 yd outside trigger 527; the trip crosses edge 46 (trigger 527 -> Rut'theran).
# usage: part1.sh <bot> <rounds>
set -u
cd /home/accoleon/wowmidnight
O=(tools/observe/observe slice-868)
bot=$1; n=$2
for i in $(seq 1 "$n"); do
  echo "== part1 round $i $(date -u +%T)"
  "${O[@]}" console "bots goal $bot none" 2>&1 | tail -1
  "${O[@]}" console "bots teleport $bot 9838.5 2431.6 1315.8 1" 2>&1 | tail -1
  "${O[@]}" wait --log Bots.log --grep "$bot' teleported to \(9838" --from now --timeout 5 >/dev/null 2>&1
  "${O[@]}" console "bots goal $bot questing" 2>&1 | tail -1
  "${O[@]}" console "bots quest $bot add 29321" 2>&1 | tail -1
  "${O[@]}" console "bots guide stage $bot 4 Daily Guides\\Classic Dailies\\Darnassus\\Darnassus Fishing Dailies" 2>&1 | tail -1
  "${O[@]}" wait --log Bots.log --grep "$bot' leaves area trigger 527" --from now --timeout 90 2>&1 | tail -1
  "${O[@]}" wait --log Bots.log --grep "$bot' looted gameobject 'Teldrassil Clam'" --from now --timeout 30 2>&1 | tail -1
  "${O[@]}" console "bots position $bot" 2>&1 | grep "is online at"
done
