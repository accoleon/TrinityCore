#!/bin/sh
# events.sh SECONDS_BACK [EXTRA_SQL_FILTER]: the phase C events of the last SECONDS_BACK seconds of the slice's event log
# (seconds before the newest row, bot guid, feature.type, payload). Casts of the rows and the hits are included.
D=/home/accoleon/wowmidnight/stacks/active/slice-i1033/logs/worldserver/bots-events.sqlite
sqlite3 -readonly $D "select printf('%.2f',(t-(select max(t) from event))/1000.0), guid, feature||'.'||type, substr(payload,1,${W:-420}) from event where t > (select max(t) from event)-$1*1000 and ((feature='timeline' and type in ('external','external_release','defensive','group_cooldown','followup','deadly','kick_assign')) or (feature='rotation' and type='cast' and payload like '%\"spell\"%' and (payload like '%33206%' or payload like '%871%' or payload like '%62618%' or payload like '%\"spell\":17,%' or payload like '%139%')) or (feature='spellhit')) $2 order by t"
