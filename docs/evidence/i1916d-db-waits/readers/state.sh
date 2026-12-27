#!/bin/bash
# state.sh OUT : the bots' stored state, one file per table
mkdir -p $1; q(){ docker exec -i -e MYSQL_PWD=trinitycore wow-i1916d-db mysql -uroot characters -N -e "$2" > $1; }
q $1/route.txt "SELECT guid,guide_key,step,step_order,chained,goal,giveups,step_attempts,fail_step FROM character_bot_route ORDER BY guid"
q $1/stopped.txt "SELECT guid,kind,guide_key,step,quest_id,reason,detail,attempts,build,stopped_at FROM bot_stopped ORDER BY guid"
q $1/problems.txt "SELECT quest_id,reason,race,class,occurrences,fixed,decision FROM bot_problematic_quests ORDER BY 1,2,3,4"
q $1/seats.txt "SELECT * FROM bot_lfg_seat_restore ORDER BY guid"
q $1/roster.txt "SELECT guid,account_id,enabled,mode,gear_pinned,avg_item_level FROM character_bot_roster ORDER BY guid"
q $1/goal.txt "SELECT * FROM character_bot_goal ORDER BY guid"
q $1/level.txt "SELECT guid,level,played_s FROM bot_level_history ORDER BY guid,level"
q $1/rotation.txt "SELECT * FROM character_bot_rotation ORDER BY guid"
q $1/history.txt "SELECT guid,route_key,exit_reason,deaths,level_exit FROM bot_route_history ORDER BY id"
wc -l $1/*.txt
