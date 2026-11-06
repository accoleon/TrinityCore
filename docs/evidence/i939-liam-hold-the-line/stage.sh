#!/usr/bin/env bash
# Item 939 staging (item 705 pattern): a Worgen bot with the Worgen Starter chain rewarded through 14321,
# 14336 Kill or Be Killed in its log and complete, level 9, placed at Prince Liam Greymane's post
# (spawn 255635, home -1929.63 2313.22 37.84) and put on the guide step that turns 14336 in.
#   stage.sh <slice> <bot>
# Guide cursor 133 = step_order 52 (order != cursor):
#   SELECT MIN(id) FROM bot_guide_step WHERE guide LIKE '%Worgen Starter'      -> 10643
#   SELECT id, step_order, action, quest_id FROM bot_guide_step WHERE id = 10643 + 133
#                                                                            -> 10776 52 turnin 14336
set -euo pipefail
slice=$1 bot=$2
root=${WOW_ROOT:-$HOME/wowmidnight}
c() { "$root/tools/observe/observe" "$slice" console "$1" | tail -1; }
c ".bots goal $bot none"
for q in 14078 14091 14094 14093 14098 14099 14265 14269 14273 14275 14277 14278 14280 14285 14291 14289 14288 14290 \
         14287 14286 14157 28850 14154 24930 26129 14159 14204 14214 14293 14294 14212 14218 14221 14222 14375 14313 \
         14320 14321; do
    c ".bots quest $bot reward $q" >/dev/null
done
c ".character level $bot 9"   # after the rewards: their XP levels the bot
c ".bots quest $bot remove 14336" >/dev/null || true
c ".bots quest $bot add 14336"
c ".bots quest $bot complete 14336"
c ".bots place $bot 654 -1932.0 2316.0 37.8"
c ".bots goal $bot questing"
c ".bots guide stage $bot 52 Leveling Guides\\Starter Guides\\Worgen Starter"
c ".bots position $bot"
