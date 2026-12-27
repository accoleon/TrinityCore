#!/bin/bash
# arm.sh base|cand : the build and the database of the start, a fresh log directory, a clean boot
set -e; S=/home/accoleon/wowmidnight/stacks/active/i1916d; W=/home/accoleon/wowmidnight-runtime/i1916d-work
$W/snap.sh restore; docker cp $W/bin/worldserver.$1 wow-i1916d-worldserver:/usr/local/bin/worldserver
mkdir -p $W/oldlogs.$1; mv $S/logs/worldserver/* $W/oldlogs.$1/ 
docker start wow-i1916d-db >/dev/null; for i in $(seq 60); do docker exec -e MYSQL_PWD=trinitycore wow-i1916d-db mysql -h127.0.0.1 -uroot -Ne 'select 1' >/dev/null 2>&1 && break; sleep 1; done
docker start wow-i1916d-worldserver; cd /home/accoleon/wowmidnight; tools/observe/observe i1916d wait --log Server.log --grep 'ready\.\.\.|World initialized' --from boot --timeout 100 | tail -1; docker exec wow-i1916d-worldserver /usr/local/bin/worldserver --version
