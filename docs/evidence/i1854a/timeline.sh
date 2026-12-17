#!/bin/bash
# usage: q.sh DB  -> timeline of the self-bot party from its run.enter entrance row
DB=$1
G=$(sqlite3 "$DB" "select json_extract(payload,'$.group') from event e join bot b on b.guid=e.guid where b.name='Andra' and feature='run' and type='enter' order by t desc limit 1")
T0=$(sqlite3 "$DB" "select max(t) from event where feature='run' and type='enter' and json_extract(payload,'$.what')='entrance' and json_extract(payload,'$.group')='$G'")
echo "group=$G t0=$T0"
sqlite3 "$DB" "select (e.t-$T0)/1000.0, b.name, e.feature||'.'||e.type, substr(e.payload,1,${W:-330}) from event e left join bot b on b.guid=e.guid where e.t>=$T0-1000 and json_extract(e.payload,'$.group')='$G' and e.subsystem='Group' and e.feature not in ('follow','finder','conjure') and not (e.feature='pull' and e.type='open_refused') and not (e.feature='run' and e.type in ('enter','sync')) order by e.t limit ${N:-60}"
sqlite3 "$DB" "select 'open_refused', count(*) from event where t>=$T0 and feature='pull' and type='open_refused' and json_extract(payload,'$.group')='$G'"
sqlite3 "$DB" "select 'first_kill_s', (min(t)-$T0)/1000.0 from event where t>=$T0 and json_extract(payload,'$.group')='$G' and ((feature='pull' and type='cleared') or type='kill' )"
