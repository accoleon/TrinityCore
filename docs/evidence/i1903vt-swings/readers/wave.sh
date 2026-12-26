#!/bin/bash
# wave.sh ROUND STAGEFILE SECONDS [BOSS]: restarts the server, stages one round, samples the world update from the first second, checks after 60 s that every party has begun, ends
# SECONDS after the staging, or with BOSS once every party has fought that creature for 60 s (at most SECONDS)
set -o pipefail
R=/home/accoleon/wowmidnight; W=/home/accoleon/wowmidnight-runtime/i1903vt-work; cd $R
DB=$(find $R/stacks/active/i1903vt/logs -name bots-events.sqlite | head -1)
echo "begin $1 $(date +%T) load $(cut -d' ' -f1 /proc/loadavg)"
docker restart -t 60 wow-i1903vt-worldserver >/dev/null 9>&-
tools/observe/observe i1903vt wait --console 'server info' --grep 'uptime' --timeout 170 9>&- | tail -1
rm -f $W/$1.stop
( while [ ! -e $W/$1.stop ]; do d=$(tools/observe/observe i1903vt console 'server info' 2>/dev/null | grep -oiE 'time diff: *[0-9]+' | grep -oE '[0-9]+$'); echo "$1 $(date +%s.%N | cut -c1-14) $d $(cut -d' ' -f1 /proc/loadavg)" >> $W/tick.txt; sleep 3; done ) 9>&- &
S=$!
( while [ ! -e $W/$1.stop ]; do echo "$1 $(date +%s) $(tools/observe/observe i1903vt console 'bots perf' 2>/dev/null | grep 'BOTPERF world_tick')" >> $W/updates.txt; sleep 15; done ) 9>&- &
U=$!
./stack.sh stage i1903vt "$2" > $W/$1.stage.log 2>&1 9>&-; echo "staged exit $? $(date +%T)"; tail -2 $W/$1.stage.log | cut -c1-300
python3 - "$DB" "$1" "$3" "${4:-0}" 9>&- <<'P'
import sqlite3,sys,time
db,rnd,secs,boss=sys.argv[1],sys.argv[2],float(sys.argv[3]),int(sys.argv[4]); t0=time.time(); told=False
c=sqlite3.connect(f'file:{db}?mode=ro',uri=True,timeout=20)
while time.time()-t0<secs:
    time.sleep(5); el=time.time()-t0
    if not told and el>60:
        told=True; k=c.execute("select count(distinct k.id) from keystone_run k join keystone_member m on m.keystone_run=k.id where m.name like ?",(f'%{rnd}_',)).fetchone()[0]
        f=c.execute("select count(distinct m.keystone_run) from keystone_member m where m.name like ? and exists(select 1 from damage_done d where d.guid=m.guid and d.t>?)",(f'%{rnd}_',(t0-30)*1000)).fetchone()[0]
        print('after 60 s: keys',k,'fighting',f,flush=True)
    if boss and told:
        n=c.execute("select count(*) from (select m.keystone_run,min(d.t) a from keystone_member m join damage_done d on d.guid=m.guid join unit u on u.id=d.target where m.name like ? and u.entry=? and d.t>? group by 1) where a<?",(f'%{rnd}_',boss,(t0-60)*1000,(time.time()-62)*1000)).fetchone()[0]
        if n>=14: print('every party fought it for 60 s'); break
print(f'ended {time.time()-t0:.0f} s after the staging')
P
touch $W/$1.stop; wait $S $U; echo "end $1 $(date +%T)"
