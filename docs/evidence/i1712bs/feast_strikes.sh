#!/bin/bash
# usage: feast_strikes.sh <bots-events.sqlite> <encounter ids, comma separated>
# Per Ravenous Feast strike (1290662 hits of one 0.5 s window) of each pull: the time from the pull, the players hit,
# the sum of original (the damage before absorbs, absorbed included) and the largest original per player.
D=$1
for n in ${2//,/ }; do
  o=$(sqlite3 -readonly "$D" "select opened_ms from encounter where id=$n"); e=$(sqlite3 -readonly "$D" "select ended_ms from encounter where id=$n")
  echo "== pull $n"
  sqlite3 -readonly "$D" "SELECT printf('  t %.1f', MIN(v.t-$o)/1000.0), 'n', COUNT(*), 'taken', SUM(json_extract(v.payload,'\$.original')), 'max per player', MAX(json_extract(v.payload,'\$.original')) FROM event v JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n WHERE v.t BETWEEN $o AND $e AND v.type='taken' AND json_extract(v.payload,'\$.spell')=1290662 GROUP BY (v.t-$o)/500 ORDER BY 1"
done
