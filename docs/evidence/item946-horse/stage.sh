#!/usr/bin/env bash
# Item 946 staging: one rider per argument, on the 14212 Sacrifices horse (Crowley's Horse 44427, Gilneas City map 654).
# Usage: stage.sh <slice> <name> [<name> ...]   (bots created with `.bots create <name> 22 <class>`, goal questing and online: `goal none` parks a bot)
set -euo pipefail
slice=$1; shift
# run from the repository root
obs=${OBSERVE:-tools/observe/observe}
for n in "$@"; do
  "$obs" "$slice" console "bots mode $n staged" | tail -1   # outside Bot.AutoLogin.Max: the pool neither caps nor sweeps it
  for c in "bots quest $n reward 14293" "bots quest $n reward 14294" \
           "bots quest $n remove 14212" "bots quest $n add 14212" "character level $n 6" \
           "bots teleport $n -1737.7 1655.1 20.6 654" \
           "bots guide stage $n 36 Leveling Guides\\Starter Guides\\Worgen Starter" \
           "bots resume $n"; do
    echo "> $c"; "$obs" "$slice" console "$c" 2>&1 | tail -2
  done
done
# step_order 36's first row (index 99) is `talk` to Crowley's Horse 44429: the spellclick-credit path walks the bot to
# the nearest 44429 (spawn 377301 at -1539, 1570, the ride's far end; spell 56685, no vehicle kit), where step 100's
# ride click finds 44429 first and gives up after 5 unseated clicks. Once step 100 opens, the rider is put back at
# Crowley's Horse 44427 (spawn 377017), where step 100 boards it.
for n in "$@"; do
  ( "$obs" "$slice" wait --log Bots.log --grep "Bot '$n' step 100 \\(step_order 36" --from now --timeout 300 | tail -1
    "$obs" "$slice" console "bots teleport $n -1737.7 1655.1 20.6 654" | tail -1 ) &
done
wait
