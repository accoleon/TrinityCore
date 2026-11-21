#!/usr/bin/env bash
# Item 1160 acceptance, per finder party, from a bots-events.sqlite (read-only).
# acceptance.sh <bots-events.sqlite> <per-pull.sh> <group>...
# 1  member rows at map 33 with y > 2163 before Baron Ashbury's kill; areatrigger 5572 entries before it
# 2  Travel.door.cut rows on door spawn 224824 (Courtyard Door) before the kill, by unit
# 3  Travel.door.formation_skip rows before the kill, by formation
# 4  distinct creatures damaging the party per pull (per-pull.sh)
# 5  Courtyard Door cut rows after the kill; first areatrigger 5572 entry after it
set -euo pipefail
db="$1"; perpull="$2"; shift 2
q() { sqlite3 -readonly -separator ' | ' "$db" "$1"; }
for g in "$@"; do
  M="select distinct guid from event where feature='run' and type='enter' and json_extract(payload,'\$.group')='$g' and guid is not null"
  E=$(q "select min(t) from event where feature='run' and type='enter' and json_extract(payload,'\$.group')='$g'")
  K=$(q "select coalesce(min(t),0) from event where t>=$E and type='kill' and payload like '%Baron Ashbury%' and payload like '%$g%'")
  KE=$K; [ "$K" = 0 ] && KE=$(q "select max(t) from event")
  echo "== $g"
  echo "members: $(q "select group_concat(b.name, ',') from bot b where b.guid in ($M)")"
  echo "roles: $(q "select group_concat(name || '=' || role, ',') from (select b.name name, json_extract(e.payload,'\$.role') role from event e join bot b on b.guid=e.guid where e.feature='finder' and e.type='queue' and json_extract(e.payload,'\$.result')='queued' and e.guid in ($M) and e.t<=$E group by e.guid having max(e.t))")"
  echo "entered: $(q "select datetime($E/1000,'unixepoch')")Z  ashbury_kill: $( [ "$K" = 0 ] && echo none || q "select datetime($K/1000,'unixepoch')")Z"
  echo "1 rows_y_gt_2163_before_kill: $(q "select count(*) from event where map=33 and y>2163 and t>=$E and t<$KE and guid in ($M)")"
  echo "1 at5572_enter_before_kill: $(q "select count(*) from event where feature='navlink' and type='areatrigger' and json_extract(payload,'\$.trigger')=5572 and json_extract(payload,'\$.what')='enter' and t>=$E and t<$KE and guid in ($M)")"
  echo "2 door_cut_224824_before_kill (unit, via, path_type, n, max cut_y):"
  q "select json_extract(payload,'\$.name'), json_extract(payload,'\$.entry'), json_extract(payload,'\$.via'), json_extract(payload,'\$.path_type'), count(*), round(max(json_extract(payload,'\$.cut_y')),1) from event where feature='door' and type='cut' and json_extract(payload,'\$.door_spawn')=224824 and t>=$E and t<$KE and guid in ($M) group by 1,2,3,4" | sed 's/^/   /'
  echo "2 door_cut_other_doors_before_kill: $(q "select group_concat(d || ':' || n) from (select json_extract(payload,'\$.door_spawn') d, count(*) n from event where feature='door' and type='cut' and json_extract(payload,'\$.door_spawn')!=224824 and t>=$E and t<$KE and guid in ($M) group by 1)")"
  echo "3 formation_skip_before_kill: $(q "select count(*) from event where feature='door' and type='formation_skip' and t>=$E and t<$KE and guid in ($M)")"
  q "select json_extract(payload,'\$.formation'), json_extract(payload,'\$.name'), count(*) from event where feature='door' and type='formation_skip' and t>=$E and t<$KE and guid in ($M) group by 1,2" | sed 's/^/   /'
  echo "4 per_pull: $(bash "$perpull" "$db" "$g")"
  echo "5 door_cut_224824_after_kill: $( [ "$K" = 0 ] && echo n/a || q "select count(*) from event where feature='door' and type='cut' and json_extract(payload,'\$.door_spawn')=224824 and t>=$K and guid in ($M)")"
  echo "5 first_at5572_enter_after_kill: $( [ "$K" = 0 ] && echo n/a || q "select datetime(min(t)/1000,'unixepoch') from event where feature='navlink' and type='areatrigger' and json_extract(payload,'\$.trigger')=5572 and json_extract(payload,'\$.what')='enter' and t>=$K and guid in ($M)")"
done
