#!/bin/bash
# wave.sh MAXSEC NAME STAIRS NALORAKK: stages NAME.stage on i1903yf's server, samples it, puts members beside Echoes (touch.py), and ends when every party's window is over:
# NALORAKK of his fights ended, the stairs' pack with a Stormbound Mystic killed (STAIRS parties z?, begun.py of i1903xt-stops).
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903yf-work; cd $R; S=$R/stacks/active/i1903yf; E=$S/tree/docs/evidence/i1903yf-lasting
DB=$S/logs/worldserver/bots-events.sqlite; STOP=$W/$2.stop; rm -f $STOP
( while [ ! -e $STOP ]; do d=$(tools/observe/observe i1903yf console 'server info' 2>/dev/null | grep -oiE 'time diff: *[0-9]+' | grep -oE '[0-9]+$'); echo "$(date +%s) $d $(cut -d' ' -f1 /proc/loadavg)" >> $W/$2-tick.txt; sleep 4; done ) 9>&- & A=$!
python3 -I $E/readers/touch.py i1903yf $S/logs/worldserver/Server.log $STOP $W/$2-touches.txt 9>&- & P=$!
echo "begin $(date +%T) load $(cut -d' ' -f1 /proc/loadavg)"
./stack.sh stage i1903yf $E/$2.stage --timeout 1200 > $W/$2-stage.log 2>&1 9>&-; x=$?; echo "staged exit $x $(date +%T)"; tail -2 $W/$2-stage.log
[ $x = 0 ] || { touch $STOP; exit 1; }
B=$(date +%s)
while :; do
  s=$(python3 -I $S/tree/docs/evidence/i1903xt-stops/readers/begun.py $DB ${5:-z}); read -r k d a rest <<< "$s"; d=${d:-0}
  n=$(sqlite3 "file:$DB?mode=ro" "select count(distinct instance_id) from encounter where encounter_id=3209 and result<>'' and result is not null and run_id=(select max(run_id) from run)")
  [ "$d" -ge $3 ] && [ "$n" -ge $4 ] && break; [ $(( $(date +%s) - B )) -gt $1 ] && break; sleep 5; done
echo "ends $(date +%T): nalorakk $n stairs $s"; touch $STOP; wait $A $P; echo "done $(date +%T)"
