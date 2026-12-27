#!/bin/bash
# lock.sh SECONDS : holds the row locks of the bots' own tables in the slice's database
date +"lock asked %T.%N"; docker exec -i -e MYSQL_PWD=trinitycore wow-i1916d-db mysql -uroot characters -N <<E
START TRANSACTION;
SELECT 'locked', NOW(6), (SELECT COUNT(*) FROM (SELECT guid FROM bot_stopped FOR UPDATE) a), (SELECT COUNT(*) FROM (SELECT guid FROM character_bot_roster FOR UPDATE) b),
 (SELECT COUNT(*) FROM (SELECT guid FROM character_bot_route FOR UPDATE) c), (SELECT COUNT(*) FROM (SELECT guid FROM character_bot_goal FOR UPDATE) d),
 (SELECT COUNT(*) FROM (SELECT guid FROM bot_level_history FOR UPDATE) e), (SELECT COUNT(*) FROM (SELECT guid FROM bot_lfg_seat_restore FOR UPDATE) g);
DO SLEEP($1);
ROLLBACK;
SELECT 'released', NOW(6);
E
