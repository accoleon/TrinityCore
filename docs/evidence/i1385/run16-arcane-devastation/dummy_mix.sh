#!/bin/sh
# Dummy cast/damage mix of one bot from the slice telemetry: dummy_mix.sh <slice> <bot guid> <since epoch ms>
DB=/home/accoleon/wowmidnight/stacks/active/$1/logs/worldserver/bots-events.sqlite
G=$2; S=$3
sqlite3 -readonly -column -header "$DB" "
with w as (select min(t) t0, max(t) t1 from event where guid=$G and t>=$S and feature='metrics' and type='spellhit')
select 'window_s' k, round((t1-t0)/1000.0,1) v from w;
select json_extract(payload,'$.spell') spell, count(*) hits, sum(json_extract(payload,'$.amount')) dmg,
  round(100.0*sum(json_extract(payload,'$.amount'))/(select sum(json_extract(payload,'$.amount')) from event where guid=$G and t>=$S and feature='metrics' and type='spellhit' and json_extract(payload,'$.kind')!='heal'),1) pct,
  round(avg(json_extract(payload,'$.amount'))) avg
from event where guid=$G and t>=$S and feature='metrics' and type='spellhit' and json_extract(payload,'$.kind')!='heal' group by 1 order by dmg desc;
select json_extract(payload,'$.spell') spell, count(*) casts from event where guid=$G and t>=$S and subsystem='Combat' and feature='rotation' and type='cast' group by 1 order by 2 desc;
select json_extract(payload,'$.spell') spell, json_extract(payload,'$.reason') reason, count(*) n from event where guid=$G and t>=$S and feature='rotation' and type='cast_refused' group by 1,2 order by 3 desc limit 15;
"
