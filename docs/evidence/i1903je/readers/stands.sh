#!/bin/bash
# how many parties of the newest run have reached the first gather's stand, and the oldest and newest age (s)
L=/home/accoleon/wowmidnight/stacks/active/i1903je/logs/worldserver/bots-events.sqlite
sqlite3 -readonly $L "select count(*), (strftime('%s','now')-max(t)/1000) from event where run_id=(select max(run_id) from event) and feature='pull' and type='chain' and json_extract(payload,'\$.chain')=12 and json_extract(payload,'\$.result')='stand'"
