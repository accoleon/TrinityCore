#!/usr/bin/env bash
# Item 942 staging: a fresh Worgen bot (race 22, warrior) with the Worgen Starter chain rewarded through 14466/14467
# (phase 186 via spell_area 69484: 14466 rewarded .. 24676 rewarded), 24438 Exodus accepted, guide cursor at
# step_order 102 (index 248: talk 44928 + objective 24438).
#   stage.sh <slice> <bot> floor|carriage
#   floor    : placed on the manor's south room floor (-1603, 2536, 128); the trigger is its own walk to 44928.
#   carriage : placed within 5 yd of carriage 44928 (spawn 99275106, -1666.21 2533.58 97.8); the trigger is the click.
set -euo pipefail
S=$1 N=$2 MODE=$3
O=${WOW_ROOT:-$HOME/wowmidnight}/tools/observe/observe
c() { "$O" "$S" console "$1" | tail -1; }
c ".bots create $N 22 1"
c ".bots mode $N staged"      # a staged bot is outside Bot.AutoLogin.Max: the pool logs it in while its row is enabled
c ".bots login $N"
"$O" "$S" wait --log Bots.log --grep "Bot '$N'.*selects guide" --from boot --timeout 90 | tail -1
for q in 14078 14091 14094 14093 14098 14099 14265 14269 14273 14275 14277 14278 14280 14286 14285 14287 14290 14288 \
         14289 14291 14157 28850 14154 24930 26129 14159 14204 14214 14293 14294 14212 14218 14221 14222 14375 14313 \
         14320 14321 14336 14347 14348 14366 14367 14369 14382 14368 14386 14396 14395 14397 14406 14416 14398 14399 \
         14400 14401 14403 14404 14412 14405 14465 14466 14467; do
    c ".bots quest $N reward $q" >/dev/null
done
c ".bots quest $N add 24438"
# The cursor is staged before the teleport: a bot set next to the carriage clicks it on its next tick, and a later
# `guide stage` would rewind its cursor to the click step mid-ride.
c ".bots guide stage $N 102"
case $MODE in
    floor)    c ".bots teleport $N -1603.0 2536.0 127.7 654" ;;
    carriage) c ".bots teleport $N -1662.0 2531.0 97.9 654" ;;
    *) echo "mode must be floor|carriage" >&2; exit 2 ;;
esac
c ".bots position $N"
