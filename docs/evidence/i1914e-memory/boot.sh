#!/bin/bash
# boot.sh base|cand label : swap the slice's binary and SQL, restart, measure after the world is up
set -e
S=/home/accoleon/wowmidnight/stacks/active/i1914e; W=/home/accoleon/wowmidnight-runtime/i1914e-work; C=wow-i1914e-worldserver
SQL="sql/updates/hotfixes/bots/bots_2_data_arator_journey_talk_durations.sql sql/updates/hotfixes/bots/bots_2_data_zulaman_ani_talk_durations.sql sql/updates/hotfixes/bots/bots_2_data_telogrus_553_teleport_spell.sql"
if [ "$1" = base ]; then R=1f72efd8ec3f; B=$W/deploy-base/worldserver; else R=HEAD; B=$W/deploy-cand/worldserver; fi
git -C $S/tree checkout -q $R -- $SQL
docker stop -t 60 $C >/dev/null; docker cp -q $B $C:/usr/local/bin/worldserver; T0=$(date +%s); docker start $C >/dev/null
for i in $(seq 1 150); do sleep 1; P=$(docker inspect -f '{{.State.Pid}}' $C); if [ $(stat -c %Y $S/logs/worldserver/Server.log) -ge $T0 ] && rg -q "World initialized" $S/logs/worldserver/Server.log; then break; fi; done
UP="$(( $(date +%s) - T0 ))"; CPU=$(awk "{print (\$14+\$15)/100}" /proc/$P/stat); FLT=$(awk "{print \$10}" /proc/$P/stat); sleep 20
echo -e "$1\t$2\tcontainer start to world up $UP s\t$(rg -o 'World initialized in .*' $S/logs/worldserver/Server.log)\t$(grep -E 'VmHWM|RssAnon|VmSwap' /proc/$P/status | tr -s '\t \n' ' ')\tcpu at world up $CPU s, minor faults $FLT\tload $(cut -d' ' -f1 /proc/loadavg)\t$(docker exec $C /usr/local/bin/worldserver --version | rg -o '[0-9a-f]{12}\+?' | head -1)" | tee -a $W/boots.tsv
cp $S/logs/worldserver/Server.log $W/server-$1-$2.log; cp $S/logs/worldserver/DBErrors.log $W/dberrors-$1-$2.log
