#!/usr/bin/env bash
# stage.sh RUN TRIP BOT GUID MAP X Y Z STEP KEY - one staged trip: stage the step where the bot stands, goal none
# (closes that trip, keeps the cursor), GM teleport to the start, mark the event/trip ids, goal questing (the trip plans
# from the start point).
set -euo pipefail
cd /home/accoleon/wowmidnight
run=$1 trip=$2 bot=$3 guid=$4 map=$5 x=$6 y=$7 z=$8 step=$9 key=${10}
O=tools/observe/observe
DB=stacks/active/slice-843/logs/worldserver/bots-events.sqlite
$O slice-843 console "bots goal $bot questing"
$O slice-843 console "bots guide stage $bot $step $key"
$O slice-843 console "bots goal $bot none"
$O slice-843 console "bots teleport $bot $x $y $z $map"
$O slice-843 wait --console "bots position $bot" --grep "map $map," --timeout 60
mark=$(sqlite3 -readonly $DB 'SELECT coalesce(max(id),0) FROM event')
tmark=$(sqlite3 -readonly $DB 'SELECT coalesce(max(id),0) FROM trip')
echo "$run $trip $guid $mark $tmark" >> stacks/active/slice-843/ab/marks
$O slice-843 console "bots goal $bot questing"
echo "marked $run $trip guid=$guid event>$mark trip>$tmark"
