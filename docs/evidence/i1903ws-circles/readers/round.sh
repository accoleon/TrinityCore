#!/bin/bash
# Stages the 28 parties; ends when every party's boss is dead (or 660 s on the first key's clock).
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903ws-work; cd $R; S=$R/stacks/active/i1903ws; E=$S/tree/docs/evidence/i1903ws-circles
DB=$S/logs/worldserver/bots-events.sqlite; rm -f $W/stop
( while [ ! -e $W/stop ]; do d=$(tools/observe/observe i1903ws console 'server info' 2>/dev/null | grep -oiE 'time diff: *[0-9]+' | grep -oE '[0-9]+$'); echo "$(date +%s) $d $(cut -d' ' -f1 /proc/loadavg)" >> $W/tick.txt; sleep 4; done ) & A=$!
echo "round begins $(date +%T) load $(cut -d' ' -f1 /proc/loadavg)"
./stack.sh stage i1903ws $E/set.stage --timeout 1500 >> $W/stage.log 2>&1; x=$?; echo "staged exit $x $(date +%T)"; [ $x = 0 ] || { touch $W/stop; exit 1; }
while :; do s=$(python3 -I $W/readers/ended.py $DB); set -- $s; [ "$2" = 28 ] && break; [ "${3:-0}" -gt 660 ] && break; sleep 5; done
echo "round ends $(date +%T): $s"
touch $W/stop; wait $A; echo "wave done $(date +%T)"
