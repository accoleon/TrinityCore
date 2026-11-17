#!/bin/sh
# ev.sh SECONDS_BACK: the phase C events and the casts of the staged members of the last SECONDS_BACK seconds
D=/home/accoleon/wowmidnight/stacks/active/slice-i1033/logs/worldserver/bots-events.sqlite
sqlite3 -readonly $D "select printf('%.2f',(t-(select max(t) from event))/1000.0), guid, feature||'.'||type, substr(payload,1,${W:-650}) from event where t > (select max(t) from event)-$1*1000 and (feature='timeline' and type in ('external','defensive','group_cooldown','followup','deadly','kick_assign','external_release') or feature='test' or type in ('died') or (feature='metrics' and payload like '%\"victim\":\"${V:-Halsey}\"%' and payload not like '%melee%') or (feature='rotation' and type='cast' and guid in (9,13,16,12) and payload not like '%start_attack%')) order by t"
