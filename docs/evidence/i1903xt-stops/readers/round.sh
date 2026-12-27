#!/bin/bash
# round.sh NAME LETTERS PARTIES MAXSEC: stages NAME.stage on i1903xt's server after a restart, samples it, ends when every party is done or MAXSEC after the keys began. NAME is used once: its stop file stays.
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903xt-work; cd $R; S=$R/stacks/active/i1903xt; E=$S/tree/docs/evidence/i1903xt-stops
N=$1; LET=$2; PARTIES=$3; MAX=$4
[ -e $W/$N.stop ] && { echo "round $N was played"; exit 1; }
DB=$S/logs/worldserver/bots-events.sqlite
docker restart -t 60 wow-i1903xt-worldserver > /dev/null 9>&-
tools/observe/observe i1903xt wait --console 'server info' --grep 'uptime' --timeout 170 9>&- | tail -1
( while [ ! -e $W/$N.stop ]; do d=$(tools/observe/observe i1903xt console 'server info' 2>/dev/null | grep -oiE 'time diff: *[0-9]+' | grep -oE '[0-9]+$'); echo "$N $(date +%s) $d $(cut -d' ' -f1 /proc/loadavg)" >> $W/tick.txt; sleep 4; done ) 9>&- & A=$!
( while [ ! -e $W/$N.stop ]; do n=$(date +%s); tools/observe/observe i1903xt console 'bots perf' 2>/dev/null | grep BOTPERF | sed "s/^ */$n /" >> $W/perf.txt; for i in $(seq 6); do [ -e $W/$N.stop ] || sleep 5; done; done ) 9>&- & P=$!
echo "round $N begins $(date +%T) load $(cut -d' ' -f1 /proc/loadavg)"
./stack.sh stage i1903xt $E/$N.stage --timeout 1200 > $W/$N.stage.log 2>&1 9>&-; x=$?; echo "staged exit $x $(date +%T)"
[ $x = 0 ] || { tail -5 $W/$N.stage.log; touch $W/$N.stop; exit 1; }
while :; do s=$(python3 -I $E/readers/begun.py $DB $LET); read -r k d a rest <<< "$s"; [ "$d" = $PARTIES ] && break; [ "${a:-0}" -gt $MAX ] && break; sleep 5; done
echo "round $N ends $(date +%T): $s"
touch $W/$N.stop; wait $A $P; echo "round $N done $(date +%T)"
