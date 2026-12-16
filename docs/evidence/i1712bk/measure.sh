#!/bin/bash
# usage: measure.sh <label> <bots-events.sqlite> <Server.log> <telemetry dir> <encounter ids, comma separated>
# Per Twin Fangs pull: the kill time, deaths, Concentrated Spittle / Clotted Bolt casts, slams on no one, the Stone
# Breaker 1310371 and Deadly Venom rows against the reference, each Stone Breaker hit (stacks before it, outcome,
# amount + absorbed), tank swaps, the taunt orders of the first 8 s and the still-home orders. The telemetry dir holds <label>-pull<N>.txt
# (`telemetry <slice> encounter N --ref`).
L=$1; D=$2; S=$3; T=$4; IDS=$5
for n in ${IDS//,/ }; do
  inst=$(sqlite3 -readonly "$D" "select instance_id from encounter where id=$n")
  o=$(sqlite3 -readonly "$D" "select opened_ms from encounter where id=$n")
  e=$(sqlite3 -readonly "$D" "select ended_ms from encounter where id=$n")
  echo "== $L pull $n (instance $inst)"
  grep -E 'kill time' "$T/$L-pull$n.txt"
  grep -E '^1310371|^1297338' "$T/$L-pull$n.txt" | sed -E 's/ {2,}/  /g; s/\(review[^)]*\)//' | cut -c1-150
  echo "deaths $(sqlite3 -readonly "$D" "select count(*) from encounter_death where encounter=$n")"
  echo "spittle $(grep -cE "\[3421 t=[0-9.]+s i$inst\].*1295107 Concentrated Spittle" "$S") clotted_bolt $(grep -cE "\[3421 t=[0-9.]+s i$inst\].*1295115 Clotted Bolt" "$S") slam_on_none $(grep -cE "\[3421 t=[0-9.]+s i$inst\].*1289153 Stone Breaker" "$S")"
  grep -E "\[3421 t=[0-9.]+s i$inst\].*(1295107 Concentrated Spittle|1295115 Clotted Bolt|1289153 Stone Breaker)" "$S" | sed -E 's/.*\[3421/  [3421/' | cut -c1-110
  sqlite3 -readonly "$D" "SELECT '  hit', printf('%.1f',(v.t-$o)/1000.0), b.name, json_extract(v.payload,'\$.outcome'), json_extract(v.payload,'\$.original'), json_extract(v.payload,'\$.absorbed') FROM event v JOIN bot b ON b.guid=v.guid JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n WHERE v.t BETWEEN $o AND $e AND v.type='taken' AND json_extract(v.payload,'\$.spell')=1310371 ORDER BY v.t"
  sqlite3 -readonly "$D" "SELECT '  tank_swap', json_extract(v.payload,'\$.why'), json_extract(v.payload,'\$.boss'), json_extract(v.payload,'\$.from_stacks'), json_extract(v.payload,'\$.result'), COUNT(*) FROM event v JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n WHERE v.t BETWEEN $o AND $e AND v.type='tank_swap' GROUP BY 2,3,4,5"
  sqlite3 -readonly "$D" "SELECT '  taunt (first 8 s)', b.name, json_extract(v.payload,'\$.boss'), json_extract(v.payload,'\$.why'), json_extract(v.payload,'\$.state'), json_extract(v.payload,'\$.reason'), printf('%.2f',(v.t-$o)/1000.0) FROM event v JOIN bot b ON b.guid=v.guid JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n WHERE v.t BETWEEN $o AND $o+8000 AND v.type='order' AND json_extract(v.payload,'\$.kind')='tank' AND json_extract(v.payload,'\$.role')='taunt' ORDER BY v.t"
  sqlite3 -readonly "$D" "SELECT '  home order', b.name, json_extract(v.payload,'\$.state'), json_extract(v.payload,'\$.reason'), printf('%.2f',(v.t-$o)/1000.0) FROM event v JOIN bot b ON b.guid=v.guid JOIN encounter_player p ON p.guid=v.guid AND p.encounter=$n WHERE v.t BETWEEN $o AND $e AND v.type='order' AND json_extract(v.payload,'\$.kind')='tank' AND json_extract(v.payload,'\$.role')='home' ORDER BY v.t"
done
