#!/bin/bash
# Item 1147: the pass window's events for one bot from the slice's bots-events.sqlite (times PST).
# usage: events.sh <bot> <from HH:MM:SS PST> [to HH:MM:SS PST] [extra SQL filter]
DB=/home/accoleon/wowmidnight/stacks/active/slice-i1147/logs/worldserver/bots-events.sqlite
b=$1 from=$2 to=${3:-23:59:59} extra=${4:-1}
day=$(TZ=America/Los_Angeles date +%Y-%m-%d)
f=$(TZ=America/Los_Angeles date -d "$day $from" +%s) t=$(TZ=America/Los_Angeles date -d "$day $to" +%s)
sqlite3 -readonly "$DB" "SELECT e.id, strftime('%H:%M:%f', e.t/1000.0 - 8*3600, 'unixepoch'), e.subsystem||'.'||e.feature||'.'||e.type,
  printf('(%.1f, %.1f, %.1f)', e.x, e.y, e.z), substr(e.payload, 1, 420)
  FROM event e JOIN bot b ON b.guid = e.guid WHERE b.name = '$b' AND e.t >= $f*1000 AND e.t <= $t*1000 AND ($extra)
  AND (e.subsystem = 'Guide' AND e.feature IN ('step','cursor')
    OR e.subsystem = 'Travel' AND (e.feature IN ('flight','trip','hop','mount') OR e.type IN ('planned','walk_line','launched','landed','begin','end'))
    OR e.subsystem = 'Combat' AND (e.feature = 'death' OR e.type = 'engage')
    OR e.subsystem = 'Guide' AND e.feature = 'interact')
  ORDER BY e.id"
