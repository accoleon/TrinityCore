#!/bin/sh
# events.sh SECONDS_BACK: the kick lines of the last SECONDS_BACK seconds of the slice's event log (relative seconds, guid, feature.type, payload)
D=/home/accoleon/wowmidnight/stacks/active/slice-i1033/logs/worldserver/bots-events.sqlite
sqlite3 -readonly $D "select (t-(select max(t) from event))/1000.0, guid, feature||'.'||type, payload from event where t > (select max(t) from event)-$1*1000 and ((feature='timeline' and type in ('kick_assign','kick_skip','kick_step_in','kick_engage','kick_step_in_return')) or (feature='rotation' and type='interrupt' and payload not like '%band_probe%') or feature='test') order by t"
