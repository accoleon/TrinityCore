#!/usr/bin/env bash
# Item 1162 Phase A readout (read-only): phase-a.sh <bots-events.sqlite> <group Party-0-...> [since epoch ms] [until epoch ms]
# Per party: the guide copy loaded (faction, rows per copy), every Guide.step.point_z row (order, waypoint, x, y, z,
# rule, terrain_z), the Travel.steer.path_waypoint[_skipped] rows in order, the boss kills and the step outcomes.
set -euo pipefail
db="$1"; grp="$2"; since="${3:-0}"; until="${4:-99999999999999}"   # [since, until): epoch ms of one boot (group ids restart per boot)
q() { sqlite3 -readonly -separator ' | ' "$db" "$1"; }
j() { echo "json_extract(payload,'\$.$1')"; }
E=$(q "select min(t) from event where t >= $since and t < $until and feature='run' and type='enter' and $(j group)='$grp'")
m() { echo "round(($1-$E)/60000.0,1)"; }
echo "== $grp"
echo "-- guide resolved (run.enter what=guide): guide steps faction only_false heroic"
q "select $(j guide), $(j steps), $(j faction), $(j only_false), $(j heroic) from event where t >= $since and t < $until and feature='run' and type='enter' and $(j what)='guide' and $(j group)='$grp'"
echo "-- Guide.route.dungeon_loaded nearest the run start: faction steps both_rows faction_rows other_faction_rows path_steps path_points"
q "select $(j faction), $(j steps), $(j both_rows), $(j faction_rows), $(j other_faction_rows), $(j path_steps), $(j path_points) from event where t >= $since and t < $until and feature='route' and type='dungeon_loaded' and t <= $E + 5000 order by abs(t-$E) limit 1"
echo "-- Guide.step.point_z (order waypoint action npc x y z rule has_z terrain_z uimap minute)"
q "select $(j step), $(j waypoint), $(j action), coalesce(nullif($(j npc_name),''),'-'), round($(j x),1), round($(j y),1), round($(j z),2), $(j rule), $(j has_z), round($(j terrain_z),2), $(j uimap), $(m t) from event where t >= $since and t < $until and type='point_z' and $(j group)='$grp' order by t"
echo "-- Travel.steer.path_waypoint[_skipped] (type order idx/points x y z rule d2 dz s reason minute)"
q "select type, $(j step), $(j idx)||'/'||$(j points), round($(j x),1), round($(j y),1), round($(j z),2), $(j rule), round($(j d2),1), round($(j dz),2), round($(j s),1), coalesce($(j reason),'-'), $(m t) from event where t >= $since and t < $until and feature='steer' and type like 'path_waypoint%' and $(j group)='$grp' order by t"
echo "-- waypoint rows per order (order reached skipped points)"
q "select $(j step), sum(type='path_waypoint'), sum(type='path_waypoint_skipped'), max($(j points)) from event where t >= $since and t < $until and feature='steer' and type like 'path_waypoint%' and $(j group)='$grp' group by 1 order by 1"
echo "-- boss kills (name minute)"
q "select $(j name), $(m 'min(t)') from event where t >= $since and t < $until and feature='pull' and type='kill' and $(j group)='$grp' and $(j name) in ('Baron Ashbury','Baron Silverlaine','Commander Springvale','Lord Walden','Lord Godfrey') group by 1 order by min(t)"
echo "-- guide steps done / failed other than quest rows and only_false (type order action npc reason minute)"
q "select type, $(j step), $(j action), coalesce(nullif($(j npc_name),''),'-'), coalesce($(j reason),'-'), $(m t) from event where t >= $since and t < $until and feature='step' and type in ('done','failed') and $(j group)='$grp' and coalesce($(j reason),'') not in ('quest_row','only_false') order by t"
echo "-- only_false rows (order step_id failing)"
q "select $(j step), $(j step_id), $(j failing) from event where t >= $since and t < $until and feature='step' and type='failed' and $(j reason)='only_false' and $(j group)='$grp' order by t"
echo "-- deaths, run end"
q "select 'deaths', count(*) from event where t >= $since and t < $until and subsystem='Combat' and feature='death' and $(j group)='$grp'"
q "select 'end', $(j ended_by), $(m t) from event where t >= $since and t < $until and feature='run' and type='end' and $(j group)='$grp'"
