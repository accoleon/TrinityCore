#!/bin/bash
# wave.sh STAGEFILE SECONDS: restarts the slice's server, stages the parties, samples the world update, ends once every party has cleared the second gather or lies dead, at most SECONDS after the staging
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903xm-work; cd $R
DB=$(find $R/stacks/active/i1903xm/logs -name bots-events.sqlite | head -1)
echo "begin $(date +%T) load $(cut -d' ' -f1 /proc/loadavg)"
docker restart -t 60 wow-i1903xm-worldserver >/dev/null 9>&-
tools/observe/observe i1903xm wait --console 'server info' --grep 'uptime' --timeout 170 9>&- | tail -1
rm -f $W/stop
( while [ ! -e $W/stop ]; do echo "$(date +%s) $(tools/observe/observe i1903xm console 'bots perf' 2>/dev/null | grep 'BOTPERF world_tick')" >> $W/updates.txt; sleep 15; done ) 9>&- &
U=$!
./stack.sh stage i1903xm "$1" > $W/stage.log 2>&1 9>&-; echo "staged exit $? $(date +%T)"; tail -2 $W/stage.log | cut -c1-300
python3 - "$DB" "$2" 9>&- <<'P'
import sqlite3,sys,time
db,secs=sys.argv[1],float(sys.argv[2]); t0=time.time(); told=False
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True,timeout=20)
while time.time()-t0<secs:
    time.sleep(5); el=time.time()-t0
    if not told and el>60:
        told=True; print('after 60 s: keys',c.execute("select count(*) from keystone_run where started_ms>?",((t0-600)*1000,)).fetchone()[0],flush=True)
    if told:
        n=c.execute("select count(distinct instance_id) from event_row where feature='pull' and type='pull' and t>? and json_extract(payload,'$.result')='cleared' and json_extract(payload,'$.pull_n')>=2",((t0-600)*1000,)).fetchone()[0]
        if n>=28: print('every party cleared it'); time.sleep(5); break
print(f'ended {time.time()-t0:.0f} s after the staging, {n if told else 0} parties cleared the second gather')
P
touch $W/stop; wait $U; echo "end $(date +%T)"
