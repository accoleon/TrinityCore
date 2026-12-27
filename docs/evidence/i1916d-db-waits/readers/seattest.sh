#!/bin/bash
# seattest.sh OUT : a finder party in its dungeon, a normal stop and a start: the seat rows after the stop and the seats adopted after the start
W=/home/accoleon/wowmidnight-runtime/i1916d-work; O=$W/$1; cd /home/accoleon/wowmidnight; L=stacks/active/i1916d/logs/worldserver; q(){ docker exec -e MYSQL_PWD=trinitycore wow-i1916d-db mysql -uroot characters -e "$1"; }
{ docker exec wow-i1916d-worldserver /usr/local/bin/worldserver --version; tools/observe/observe i1916d wait --for 15 | tail -1
docker stop -t 240 wow-i1916d-worldserver >/dev/null; echo "after the stop:"; q "select s.*,c.name from bot_lfg_seat_restore s join characters c on c.guid=s.guid order by s.guid"
docker start wow-i1916d-worldserver >/dev/null; tools/observe/observe i1916d wait --log Server.log --grep 'ready\.\.\.|World initialized' --from boot --timeout 100 | tail -1; tools/observe/observe i1916d wait --for 45 | tail -1
echo "after the start:"; sqlite3 -readonly $L/bots-events.sqlite "select b.name,json_extract(payload,'\$.result'),json_extract(payload,'\$.dungeon'),json_extract(payload,'\$.role'),json_extract(payload,'\$.lfg_state'),json_extract(payload,'\$.in_group') from event_row e left join bot b on b.guid=e.guid where run_id=(select max(run_id) from run) and payload like '%seat_adopted%'"; q "select count(*) rows_left from bot_lfg_seat_restore"; } 2>&1 | tee $O/seats.txt
