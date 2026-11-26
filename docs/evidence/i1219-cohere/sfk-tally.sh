#!/usr/bin/env bash
# SFK (map 33) spot check tally since a stamp: per instance, pulls, kills, regroup holding/gave_up, wipes, deaths, run end.
cd /home/accoleon/wowmidnight
DB=stacks/active/slice-i1219-cohere/logs/worldserver/bots-events.sqlite; S=$1; U=${2:-99999999999999}
sqlite3 -readonly -header $DB "select json_extract(payload,'\$.instance_id') inst,
  sum(feature='pull' and type='pull' and json_extract(payload,'\$.result')='pulling') pulls,
  sum(feature='pull' and type='kill') kills,
  sum(feature='lead' and json_extract(payload,'\$.result')='holding') holding,
  sum(feature='lead' and json_extract(payload,'\$.result')='gave_up') gave_up,
  sum(feature='wipe' and json_extract(payload,'\$.result')='detected') wipes,
  group_concat(case when feature='run' and type='end' then json_extract(payload,'\$.ended_by')||' '||json_extract(payload,'\$.done')||'/'||json_extract(payload,'\$.total')||' '||json_extract(payload,'\$.seconds')||'s deaths '||json_extract(payload,'\$.deaths') end) run_end,
  time(min(t)/1000,'unixepoch') first, time(max(t)/1000,'unixepoch') last
  from event where t between $S and $U and subsystem='Group' and json_extract(payload,'\$.lfg_dungeon')=8 or (t between $S and $U and map=33 and subsystem='Group') group by 1"
sqlite3 -readonly $DB "select time(t/1000,'unixepoch'), json_extract(payload,'\$.name') from event where t between $S and $U and map=33 and subsystem='Group' and feature='pull' and type='kill' and json_extract(payload,'\$.entry') in (46962,3887,4278,46963,3886,4279,4274,46964)"
