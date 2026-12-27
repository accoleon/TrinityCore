#!/bin/bash
# round.sh NAME STAGE PARTIES MAXSEC: restarts the slice's server, stages STAGE.stage, runs place.py beside it and ends when PARTIES parties have both Warbringers dead or MAXSEC after the staging.
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903yc-work; cd $R; S=$R/stacks/active/i1903yc; E=$S/tree/docs/evidence/i1903yc-spear; N=$1; DB=$S/logs/worldserver/bots-events.sqlite
docker restart -t 60 wow-i1903yc-worldserver > /dev/null 9>&-
tools/observe/observe i1903yc wait --console 'server info' --grep 'uptime' --timeout 170 9>&- | tail -1
( while [ ! -e $W/$N.stop ]; do n=$(date +%s); { tools/observe/observe i1903yc console 'server info' | grep -oiE 'time diff: *[0-9]+'; tools/observe/observe i1903yc console 'bots perf' | grep BOTPERF; } 2>/dev/null | sed "s/^ */$n /" >> $W/$N.perf.txt; sleep 10; done ) 9>&- & P=$!
echo "round $N begins $(date +%T) load $(cut -d' ' -f1 /proc/loadavg)"
( sleep 25; exec python3 -I $E/readers/place.py i1903yc $DB $W/$N.places.jsonl $4 $3 ) 9>&- & Q=$!
./stack.sh stage i1903yc $E/$2.stage --timeout 900 > $W/$N.stage.log 2>&1 9>&-; echo "staged exit $? $(date +%T): $(tail -1 $W/$N.stage.log)"
wait $Q; touch $W/$N.stop; wait $P
sqlite3 "file:$DB?mode=ro" 'select run_id,build from run order by 1 desc limit 1'; echo "round $N done $(date +%T)"
