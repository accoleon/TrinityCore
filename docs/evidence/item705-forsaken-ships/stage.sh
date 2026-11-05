#!/usr/bin/env bash
# Item 705 run 12 staging: a Worgen bot at L8 with the Worgen Starter chain rewarded through 14367 (and 14375),
# 14382 in its log and 14368/14369 complete in it, placed on map 654 and put on a guide step.
#   stage.sh <slice> <bot> <step_order> <x> <y> <z>
# ship 1: stage.sh slice-i705 Wsone 63 -2112.0 2692.8 19.7   (cursor 159, the ship-1 landing)
# ship 2: stage.sh slice-i705 Wstwo 66 -2206.1 2585.1 18.6   (cursor 164, the ship-2 deck)
set -euo pipefail
slice=$1 bot=$2 order=$3 x=$4 y=$5 z=$6
root=${WOW_ROOT:-$HOME/wowmidnight}
c() { "$root/tools/observe/observe" "$slice" console "$1" | tail -1; }
c ".bots goal $bot none"
for q in 14078 14091 14094 14093 14098 14099 14265 14269 14273 14275 14277 14278 14280 14285 14291 14289 14288 14290 \
         14287 14286 14157 28850 14154 24930 26129 14159 14204 14214 14293 14294 14212 14218 14221 14222 14375 14313 \
         14320 14321 14336 14348 14347 14366 14367; do
    c ".bots quest $bot reward $q" >/dev/null
done
c ".character level $bot 8"   # after the rewards: their XP levels the bot past 8
for q in 14382 14368 14369; do c ".bots quest $bot remove $q" >/dev/null || true; c ".bots quest $bot add $q"; done
# 14368 (talk steps 60-61) and 14369 (8 Forsaken kills, earned on the way) are complete when a bot reaches the ships:
# an open 14369 makes the bot chase the deck's sailors and fall into the hold in combat, not by its walk.
for q in 14368 14369; do c ".bots quest $bot complete $q"; done
c ".bots place $bot 654 $x $y $z"
c ".bots goal $bot questing"
c ".bots guide stage $bot $order Leveling Guides\\Starter Guides\\Worgen Starter"
c ".bots position $bot"
