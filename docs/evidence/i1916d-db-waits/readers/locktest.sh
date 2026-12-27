#!/bin/bash
# locktest.sh OUT : on the server left up by play.sh, all its bots in play: the row locks are held 5 s and the idle bots of cal.stage are
# put on a step without a route meanwhile, which stops each of them at once.
W=/home/accoleon/wowmidnight-runtime/i1916d-work; O=$W/$1/locktest; mkdir -p $O; cd /home/accoleon/wowmidnight; L=stacks/active/i1916d/logs/worldserver
docker exec wow-i1916d-worldserver /usr/local/bin/worldserver --version | tee $O/version.txt
tools/observe/observe i1916d wait --for 85 | tail -1; N=$(wc -l < $L/Server.log)
python3 -I $W/dbwatch.py wow-i1916d-db 16 $O/dbwatch.jsonl & sleep 2
$W/lock.sh 5 > $O/lock.txt 2>&1 & sleep 0.7
for b in a b c d; do tools/observe/observe i1916d console "bots guide stage Calgora${b}i 3 Leveling Guides\\Midnight (80-90)\\Full Zones (Story + Side Quests)\\The Coiled Isle/Ula'tek Campaign" 2>&1 | tail -1 & done; wait
sleep 2; cat $O/lock.txt; tail -n +$((N+1)) $L/Server.log | grep -a 'BOTPERF_STALL' > $O/stalls.txt; cut -c1-300 $O/stalls.txt
sqlite3 -readonly $L/bots-events.sqlite "select time(t/1000.0,'unixepoch','localtime','subsec'),b.name,type from event_row e join bot b on b.guid=e.guid where b.name like 'Calgora%' and (feature='park' or type='staged') order by e.id" | tee $O/bots.txt
docker exec -e MYSQL_PWD=trinitycore wow-i1916d-db mysql -uroot characters -e "select c.name,s.reason,s.stopped_at from bot_stopped s join characters c on c.guid=s.guid where c.name like 'Calgora%'" | tee $O/rows.txt
