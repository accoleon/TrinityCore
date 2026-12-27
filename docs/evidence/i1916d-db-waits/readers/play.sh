#!/bin/bash
# play.sh OUT : the stage file, ten minutes of play, a normal stop and a start. Second 345: the six Stopgora bots start on a step without
# a route and stop 75 s later, inside the row locks held from second 420 to 425. The MySQL recorder runs over all of it.
set -o pipefail; W=/home/accoleon/wowmidnight-runtime/i1916d-work; O=$W/$1; mkdir -p $O; cd /home/accoleon/wowmidnight; L=stacks/active/i1916d/logs/worldserver
docker pause wow-i1916d-builder 2>/dev/null; trap "docker unpause wow-i1916d-builder" EXIT
docker exec wow-i1916d-worldserver /usr/local/bin/worldserver --version | tee $O/version.txt; grep '^MapUpdate.Threads' stacks/active/i1916d/configs/worldserver.conf | tee -a $O/version.txt
docker exec -e MYSQL_PWD=trinitycore wow-i1916d-db mysql -uroot -Ne 'select concat("performance_schema ",@@performance_schema)' | tee -a $O/version.txt
python3 -I $W/dbwatch.py wow-i1916d-db 2400 $O/dbwatch.jsonl & D=$!
./stack.sh stage i1916d $W/play.stage --timeout 1000 2>&1 | tee $O/stage.log | tail -1
wc -l < $L/Server.log > $O/line.from; T=$(date +%s); echo "play from $(date '+%F %T') $(uptime)" | tee $O/times.txt
tools/observe/observe i1916d wait --for 345 | tail -1
S=$(date +%s)
for b in a b c d e f; do tools/observe/observe i1916d console "bots guide stage Stopgora${b}i 3 Leveling Guides\\Midnight (80-90)\\Full Zones (Story + Side Quests)\\The Coiled Isle/Ula'tek Campaign" 2>&1 | tail -1 | tee -a $O/lock.txt & P="$P $!"; done; wait $P
tools/observe/observe i1916d wait --for $((S+75-$(date +%s))) | tail -1
$W/lock.sh 5 2>&1 | tee -a $O/lock.txt
tools/observe/observe i1916d wait --for $((T+600-$(date +%s))) | tail -1
wc -l < $L/Server.log > $O/line.to; echo "play to $(date '+%F %T') $(uptime)" | tee -a $O/times.txt
$W/state.sh $O/before-stop >/dev/null; echo "stop $(date '+%F %T')" | tee -a $O/times.txt; docker stop -t 240 wow-i1916d-worldserver; echo "stopped $(date '+%F %T')" | tee -a $O/times.txt
$W/state.sh $O/stopped | tail -1; mkdir -p $O/logs; cp $L/bots-events.sqlite* $L/Server.log $L/Bots.log* $L/DBErrors.log $O/logs/
docker start wow-i1916d-worldserver; tools/observe/observe i1916d wait --log Server.log --grep 'ready\.\.\.|World initialized' --from boot --timeout 240 | tail -1
tools/observe/observe i1916d wait --for 60 | tail -1; $W/state.sh $O/started | tail -1; kill $D
mkdir -p $O/logs2; cp $L/bots-events.sqlite* $L/Server.log $O/logs2/; echo "PLAY DONE $(date '+%F %T')" | tee -a $O/times.txt
